#include "gui/app/document.hpp"
#include "core/pipeline/image_files.hpp"
#include "gui/platform/utf8.hpp"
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
        return packJob.valid();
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

    void Document::Export()
    {
        isExportPending = true;

        if (IsBusy() || shouldPack)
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

        if (!packJob.valid() && !exportJob.valid() && shouldPack)
        {
            StartPack();
        }

        if (isExportPending && !packJob.valid() && !exportJob.valid() && !shouldPack)
        {
            isExportPending = false;
            StartExport();
        }
    }

    void Document::StartPack()
    {
        shouldPack = false;
        fingerprint = FingerprintImages(settings.smartFolders, settings.output);

        if (settings.smartFolders.empty())
        {
            built.reset();
            ++revision;
            return;
        }

        jobEpoch = epoch;
        stop = std::stop_source {};
        packJob = std::async(std::launch::async, [copy = settings, token = stop.get_token()]
        {
            return BuildAtlas(copy, token);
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
        ++revision;
        isExportPending = false;
    }
}
