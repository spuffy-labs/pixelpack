#pragma once

#include "core/exporter/data_format.hpp"
#include "core/exporter/json_export.hpp"
#include "core/image/nine_slice.hpp"
#include "core/image/scale.hpp"
#include "core/image/trim.hpp"
#include "core/packing/packer.hpp"
#include "core/packing/stacking.hpp"
#include "core/pipeline/image_cache.hpp"
#include "core/pipeline/image_files.hpp"
#include "core/pipeline/pipeline.hpp"
#include "core/project/project.hpp"
#include "core/texture/texture.hpp"
#include "gui/app/export_progress.hpp"
#include "gui/app/folder_snapshot.hpp"
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <stop_token>
#include <string>
#include <vector>

namespace pixelpack::gui
{
    inline constexpr auto kMaxPadding {512};

    struct Status
    {
        bool isError {false};
        std::string text {};
    };

    class Document
    {
    public:

        Document() = default;
        ~Document();
        Document(const Document &) = delete;
        Document &operator = (const Document &) = delete;

        [[nodiscard]] std::size_t GetFilesRevision() const noexcept;
        [[nodiscard]] std::size_t GetRevision() const noexcept;
        [[nodiscard]] bool Open(const std::filesystem::path &path);
        [[nodiscard]] bool SaveTo(const std::filesystem::path &path);
        [[nodiscard]] bool IsDirty() const noexcept;
        [[nodiscard]] bool IsBusy() const noexcept;
        [[nodiscard]] bool IsExporting() const noexcept;
        [[nodiscard]] bool CanUndoDisabled() const noexcept;
        [[nodiscard]] const ProjectSettings &GetSettings() const noexcept;
        [[nodiscard]] const Status &GetStatus() const noexcept;
        [[nodiscard]] ExportProgress GetExportProgress() const;
        [[nodiscard]] std::filesystem::path GetDir() const;
        [[nodiscard]] std::string GetName() const;
        [[nodiscard]] const std::optional<std::filesystem::path> &GetPath() const noexcept;
        [[nodiscard]] const std::vector<FolderView> &GetFolders() const noexcept;
        [[nodiscard]] const std::vector<std::filesystem::path> &GetSpritePaths() const noexcept;
        [[nodiscard]] const std::shared_ptr<const BuiltAtlas> &GetBuilt() const noexcept;
        void CreateNew();
        void AddFolder(const std::filesystem::path &path);
        void RemoveFolder(const std::size_t idx);
        void RefreshFolders();
        void CheckDisk();
        void SetStatus(std::string text, const bool isError);
        void SetPacking(const PackSettings &pack);
        void SetTexture(const TextureSettings &texture);
        void SetScaling(const int percent, const ScaleMode mode);
        void SetStacking(const StackSettings &stack);
        void SetTrimming(const TrimSettings &trim, const int extrude);
        void SetLayout(const JsonLayout value);
        void SetDataFormat(const DataFormat format);
        void SetSpriteScale(const std::span<const std::filesystem::path> targets, const double scale);
        void SetSpriteSlice(const std::span<const std::filesystem::path> targets, const std::optional<NineSlice> &slice);
        void SetSpriteDisabled(const std::span<const std::filesystem::path> targets, const bool isDisabled);
        void SetDisabledMode(const DisabledMode mode);
        void UndoDisabled();
        void Export();
        void Update();

    private:

        struct ExportState
        {
            std::mutex mutex {};
            ExportProgress progress {};
        };

        [[nodiscard]] bool IsScanPending() const noexcept;
        void MarkEdited(const bool shouldRepack);
        void ResetFolders();
        void UpdateScan();
        void StartScan();
        void ApplyScan(FolderSnapshot snapshot);
        void StartPack();
        void ApplyPackResult(std::expected<BuiltAtlas, std::string> result);
        void StartExport();
        void FinishExport(const std::expected<PackReport, std::string> &report);
        void DiscardAtlas();

        std::uint64_t fingerprint {0};
        std::uint64_t scanGeneration {0};
        std::uint64_t appliedGeneration {0};
        std::size_t revision {0};
        std::size_t filesRevision {0};
        std::uint64_t epoch {0};
        std::uint64_t jobEpoch {0};
        bool isDirty {false};
        bool shouldPack {false};
        bool shouldScan {false};
        bool isExportPending {false};
        ProjectSettings settings {};
        std::optional<std::filesystem::path> projectPath {};
        std::optional<DisabledSprites> disabledUndo {};
        std::shared_ptr<const BuiltAtlas> built {};
        std::shared_ptr<ImageCache> imageCache {std::make_shared<ImageCache>(kImageCacheBudget)};
        std::vector<FolderView> folders {};
        std::vector<FolderScan> scans {};
        std::vector<std::filesystem::path> spritePaths {};
        Status status {};
        std::future<FolderSnapshot> scanJob {};
        std::future<std::expected<BuiltAtlas, std::string>> packJob {};
        std::future<std::expected<PackReport, std::string>> exportJob {};
        std::stop_source scanStop {};
        std::stop_source stop {};
        std::shared_ptr<ExportState> exportState {std::make_shared<ExportState>()};
    };
}
