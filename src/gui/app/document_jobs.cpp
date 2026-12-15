#include "gui/app/document.hpp"
#include "core/utf8.hpp"
#include <chrono>

namespace pixelpack::gui
{
    namespace
    {
        [[nodiscard]] bool IsReady(const auto &future)
        {
            using namespace std::chrono_literals;
            return future.valid() && future.wait_for(0s) == std::future_status::ready;
        }
    }

    bool Document::IsBusy() const noexcept
    {
        return packJob.valid() || (shouldPack && !settings.smartFolders.empty());
    }

    bool Document::IsExporting() const noexcept
    {
        return exportJob.valid();
    }

    ExportProgress Document::GetExportProgress() const
    {
        const std::scoped_lock lock {exportState->mutex};
        auto progress {exportState->progress};
        progress.isActive = exportJob.valid();
        return progress;
    }

    bool Document::IsScanPending() const noexcept
    {
        return shouldScan || scanJob.valid();
    }

    void Document::Export()
    {
        isExportPending = true;

        if (IsBusy() || shouldPack || IsScanPending())
        {
            SetStatus("Generating the atlas, it will be exported when ready", false);
        }
    }

    void Document::Update()
    {
        if (IsReady(exportJob))
        {
            FinishExport(exportJob.get());
        }

        UpdateScan();

        if (packJob.valid() && shouldPack)
        {
            stop.request_stop();
        }

        if (IsReady(packJob))
        {
            const auto isStale {stop.stop_requested()};
            auto result {packJob.get()};

            if (!isStale)
            {
                ApplyPackResult(std::move(result));
            }
        }

        if (!packJob.valid() && !exportJob.valid() && shouldPack && !IsScanPending())
        {
            StartPack();
        }

        if (isExportPending && !packJob.valid() && !exportJob.valid() && !shouldPack && !IsScanPending())
        {
            isExportPending = false;
            StartExport();
        }
    }

    void Document::UpdateScan()
    {
        if (IsReady(scanJob))
        {
            ApplyScan(scanJob.get());
        }

        if (shouldScan && !scanJob.valid())
        {
            StartScan();
        }
    }

    void Document::StartScan()
    {
        shouldScan = false;
        scanStop = std::stop_source {};
        scanJob = std::async(std::launch::async, [folders = settings.smartFolders, output = settings.output, generation = scanGeneration, token = scanStop.get_token()]
        {
            return MakeSnapshot(folders, output, generation, token);
        });
    }

    void Document::ApplyScan(FolderSnapshot snapshot)
    {
        const auto isCurrent {snapshot.generation == scanGeneration};
        const auto isNew {appliedGeneration != scanGeneration};
        const auto hasChanged {snapshot.fingerprint != fingerprint};

        if (!isCurrent || (!isNew && !hasChanged))
        {
            return;
        }

        appliedGeneration = snapshot.generation;
        fingerprint = snapshot.fingerprint;
        scans = std::move(snapshot.scans);
        folders = std::move(snapshot.folders);
        spritePaths = std::move(snapshot.spritePaths);
        shouldPack = shouldPack || hasChanged;
        ++filesRevision;
    }

    void Document::StartPack()
    {
        shouldPack = false;

        if (settings.smartFolders.empty())
        {
            built.reset();
            ++revision;
            return;
        }

        jobEpoch = epoch;
        stop = std::stop_source {};
        packJob = std::async(std::launch::async, [copy = settings, files = scans, cache = imageCache, token = stop.get_token()]
        {
            return BuildAtlas(copy, files, *cache, token);
        });
    }

    void Document::ApplyPackResult(std::expected<BuiltAtlas, std::string> result)
    {
        if (jobEpoch != epoch)
        {
            return;
        }

        ++revision;

        if (!result)
        {
            built.reset();
            isExportPending = false;
            SetStatus(result.error(), true);
            return;
        }

        built = std::make_shared<const BuiltAtlas>(std::move(*result));

        if (status.isError)
        {
            status = Status {};
        }
    }

    void Document::StartExport()
    {
        if (!built)
        {
            return;
        }

        exportState->progress = {.isActive = true, .step = "Preparing"};

        const auto ReportProgress = [state = exportState](const std::size_t done, const std::size_t total, const std::string &step)
        {
            const std::scoped_lock lock {state->mutex};
            state->progress = {.done = done, .total = total, .isActive = true, .step = step};
        };

        exportJob = std::async(std::launch::async, [atlas = built, copy = settings, ReportProgress]
        {
            return WriteAtlas(*atlas, copy, ReportProgress);
        });
    }

    void Document::FinishExport(const std::expected<PackReport, std::string> &report)
    {
        if (!report)
        {
            SetStatus(report.error(), true);
            return;
        }

        const auto &imagePaths {report->imagePaths};
        const auto dir {ConvertToUtf8(imagePaths.front().parent_path())};

        imagePaths.size() == 1
            ? SetStatus(std::format("Exported {} and {} to {}", ConvertToUtf8(imagePaths.front().filename()), ConvertToUtf8(report->dataPaths.front().filename()), dir), false)
            : SetStatus(std::format("Exported {} sheets to {}", imagePaths.size(), dir), false);
    }

    void Document::DiscardAtlas()
    {
        ++epoch;
        built.reset();
        imageCache = std::make_shared<ImageCache>(kImageCacheBudget);
        ++revision;
        isExportPending = false;
    }
}
