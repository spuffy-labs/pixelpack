#pragma once

#include "gui/app/export_progress.hpp"
#include <optional>
#include <string>
#include <string_view>

namespace pixelpack::gui
{
    inline constexpr auto kRepositoryUrl {"https://github.com/spuffy-labs/pixelpack"};

    class Popups
    {
    public:

        enum class Kind
        {
            unsaved,
            path,
            about,
            shortcuts,
            waiting,
            exporting,
            removeFolder
        };

        enum class Choice
        {
            none,
            save,
            discard,
            cancel
        };

        struct Result
        {
            bool wasPathClosed {false};
            bool isFolderRemoved {false};
            Choice unsaved {Choice::none};
            std::optional<std::string> path {};
        };

        [[nodiscard]] Result Draw(const std::string &projectName, const bool isWaiting, const ExportProgress &exporting);
        void Open(const Kind kind);
        void AskPath(const std::string &initial);
        void AskRemoveFolder(const std::string &name);

    private:

        bool wasPathOpen {false};
        std::optional<Kind> requested {};
        std::string pathText {};
        std::string folderName {};
    };
}
