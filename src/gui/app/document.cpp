#include "gui/app/document.hpp"
#include "core/utf8.hpp"
#include <algorithm>
#include <span>
#include <system_error>

namespace pixelpack::gui
{
    namespace
    {
        [[nodiscard]] bool IsAlreadyListed(const std::span<const std::filesystem::path> folders, const std::filesystem::path &folder)
        {
            return std::ranges::any_of(folders, [&folder](const auto &existing)
            {
                std::error_code ignored {};
                return std::filesystem::equivalent(existing, folder, ignored);
            });
        }

        [[nodiscard]] std::filesystem::path Normalize(const std::filesystem::path &path)
        {
            auto result {std::filesystem::absolute(path).lexically_normal()};
            return result.has_filename() ? result : result.parent_path();
        }

        [[nodiscard]] std::filesystem::path MoveOutput(const std::filesystem::path &output, const std::optional<std::filesystem::path> &previousPath, const std::filesystem::path &target)
        {
            if (output.empty() || !previousPath)
            {
                return target.parent_path() / kOutputName;
            }

            return output.parent_path() == previousPath->parent_path()
                ? target.parent_path() / output.filename()
                : output;
        }
    }

    Document::~Document()
    {
        stop.request_stop();
        scanStop.request_stop();
    }

    std::size_t Document::GetFilesRevision() const noexcept
    {
        return filesRevision;
    }

    std::size_t Document::GetRevision() const noexcept
    {
        return revision;
    }

    bool Document::Open(const std::filesystem::path &path)
    {
        auto loaded {LoadProject(path)};

        if (!loaded)
        {
            SetStatus(loaded.error(), true);
            return false;
        }

        for (auto &folder : loaded->smartFolders)
        {
            folder = Normalize(folder);
        }

        settings = std::move(*loaded);
        settings.output = Normalize(settings.output);
        projectPath = Normalize(path);
        DiscardAtlas();
        isDirty = false;
        shouldPack = true;
        ResetFolders();
        SetStatus(std::format("Opened {}", GetName()), false);
        return true;
    }

    bool Document::SaveTo(const std::filesystem::path &path)
    {
        const auto previousPath {projectPath};
        const auto previousOutput {settings.output};
        const auto target {Normalize(path)};
        projectPath = target;
        settings.output = MoveOutput(previousOutput, previousPath, target);

        if (const auto saved {SaveProject(target, settings)}; !saved) [[unlikely]]
        {
            projectPath = previousPath;
            settings.output = previousOutput;
            SetStatus(saved.error(), true);
            return false;
        }

        isDirty = false;

        if (settings.output != previousOutput)
        {
            RefreshFolders();
        }

        SetStatus(std::format("Saved {}", ConvertToUtf8(target)), false);
        return true;
    }

    bool Document::IsDirty() const noexcept
    {
        return isDirty;
    }

    const ProjectSettings &Document::GetSettings() const noexcept
    {
        return settings;
    }

    const Status &Document::GetStatus() const noexcept
    {
        return status;
    }

    std::filesystem::path Document::GetDir() const
    {
        return projectPath ? projectPath->parent_path() : std::filesystem::path {};
    }

    std::string Document::GetName() const
    {
        return projectPath ? ConvertToUtf8(projectPath->filename()) : "Untitled";
    }

    const std::optional<std::filesystem::path> &Document::GetPath() const noexcept
    {
        return projectPath;
    }

    const std::vector<FolderView> &Document::GetFolders() const noexcept
    {
        return folders;
    }

    const std::vector<std::filesystem::path> &Document::GetSpritePaths() const noexcept
    {
        return spritePaths;
    }

    const std::shared_ptr<const BuiltAtlas> &Document::GetBuilt() const noexcept
    {
        return built;
    }

    void Document::CreateNew()
    {
        settings = ProjectSettings {};
        projectPath.reset();
        ResetFolders();
        isDirty = false;
        shouldPack = true;
        DiscardAtlas();
        SetStatus("New project", false);
    }

    void Document::AddFolder(const std::filesystem::path &path)
    {
        const auto folder {Normalize(path)};

        if (!std::filesystem::is_directory(folder))
        {
            SetStatus(std::format("not a folder: {}", ConvertToUtf8(folder)), true);
            return;
        }

        if (IsAlreadyListed(settings.smartFolders, folder))
        {
            SetStatus(std::format("{} is already a smart folder", ConvertToUtf8(folder)), true);
            return;
        }

        settings.smartFolders.push_back(folder);
        folders.push_back(MakeScanningView(folder));
        ++filesRevision;
        RefreshFolders();
        MarkEdited(true);
    }

    void Document::RemoveFolder(const std::size_t idx)
    {
        settings.smartFolders.erase(settings.smartFolders.begin() + static_cast<std::ptrdiff_t>(idx));
        folders.erase(folders.begin() + static_cast<std::ptrdiff_t>(idx));
        spritePaths = CollectSpritePaths(folders);
        ++filesRevision;
        RefreshFolders();
        MarkEdited(true);
    }

    void Document::ResetFolders()
    {
        folders.clear();
        spritePaths.clear();
        scans.clear();
        fingerprint = 0;
        ++filesRevision;

        for (const auto &path : settings.smartFolders)
        {
            folders.push_back(MakeScanningView(path));
        }

        RefreshFolders();
    }

    void Document::RefreshFolders()
    {
        ++scanGeneration;
        scanStop.request_stop();
        shouldScan = true;
    }

    void Document::CheckDisk()
    {
        shouldScan = true;
    }

    void Document::SetStatus(std::string text, const bool isError)
    {
        status = Status {.isError = isError, .text = std::move(text)};
    }

    void Document::MarkEdited(const bool shouldRepack)
    {
        isDirty = true;
        shouldPack = shouldPack || shouldRepack;
    }
}
