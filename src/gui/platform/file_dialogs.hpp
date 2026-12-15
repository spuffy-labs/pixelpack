#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

namespace pixelpack::gui
{
    struct Pick
    {
        bool isFinished {false};
        std::optional<std::filesystem::path> path {};
    };

    class FileDialog
    {
    public:

        FileDialog();
        ~FileDialog();
        FileDialog(const FileDialog &) = delete;
        FileDialog &operator = (const FileDialog &) = delete;

        [[nodiscard]] bool IsOpen() const noexcept;
        [[nodiscard]] Pick Poll();
        void PickFolder(const std::string &title, const std::filesystem::path &start);
        void PickProjectToOpen(const std::filesystem::path &start);
        void PickProjectToSave(const std::string &title, const std::filesystem::path &suggested);

    private:

        struct Impl;

        std::unique_ptr<Impl> impl {};
    };

    [[nodiscard]] bool AreDialogsAvailable();
}
