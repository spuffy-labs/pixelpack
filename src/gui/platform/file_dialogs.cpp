#define NOMINMAX
#include "gui/platform/file_dialogs.hpp"
#include "core/utf8.hpp"
#include <pfd/portable-file-dialogs.h>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        template <typename Dialog>
        [[nodiscard]] bool IsReady(const std::unique_ptr<Dialog> &dialog)
        {
            return dialog && dialog->ready(0);
        }

        [[nodiscard]] Pick MakeFinishedPick(std::filesystem::path path)
        {
            return Pick {.isFinished = true, .path = path.empty() ? std::nullopt : std::optional {std::move(path)}};
        }
    }

    struct FileDialog::Impl
    {
        std::unique_ptr<pfd::select_folder> folder {};
        std::unique_ptr<pfd::open_file> open {};
        std::unique_ptr<pfd::save_file> save {};
    };

    FileDialog::FileDialog()
        : impl {std::make_unique<Impl>()}
    {
    }

    FileDialog::~FileDialog()
    {
        if (impl->folder)
        {
            impl->folder->kill();
        }

        if (impl->open)
        {
            impl->open->kill();
        }

        if (impl->save)
        {
            impl->save->kill();
        }
    }

    bool FileDialog::IsOpen() const noexcept
    {
        return impl->folder || impl->open || impl->save;
    }

    Pick FileDialog::Poll()
    {
        if (IsReady(impl->folder))
        {
            const auto picked {impl->folder->result()};
            impl->folder.reset();
            return MakeFinishedPick(ConvertFromUtf8(picked));
        }

        if (IsReady(impl->open))
        {
            const auto picked {impl->open->result()};
            impl->open.reset();
            return MakeFinishedPick(picked.empty() ? std::filesystem::path {} : ConvertFromUtf8(picked.front()));
        }

        if (IsReady(impl->save))
        {
            const auto picked {impl->save->result()};
            impl->save.reset();
            return MakeFinishedPick(ConvertFromUtf8(picked));
        }

        return Pick {};
    }

    void FileDialog::PickFolder(const std::string &title, const std::filesystem::path &start)
    {
        impl->folder = std::make_unique<pfd::select_folder>(title, ConvertToUtf8(start));
    }

    void FileDialog::PickProjectToOpen(const std::filesystem::path &start)
    {
        impl->open = std::make_unique<pfd::open_file>("Open a project", ConvertToUtf8(start), std::vector<std::string> {"PixelPack projects", "*.pixp", "All files", "*"});
    }

    void FileDialog::PickProjectToSave(const std::string &title, const std::filesystem::path &suggested)
    {
        impl->save = std::make_unique<pfd::save_file>(title, ConvertToUtf8(suggested), std::vector<std::string> {"PixelPack projects", "*.pixp"});
    }

    bool AreDialogsAvailable()
    {
        return pfd::settings::available();
    }
}
