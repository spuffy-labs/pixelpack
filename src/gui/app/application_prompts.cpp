#include "gui/app/application.hpp"
#include "gui/platform/utf8.hpp"
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        [[nodiscard]] std::filesystem::path AppendProjectExtension(const std::filesystem::path &path)
        {
            return path.extension().empty() ? std::filesystem::path {path}.concat(kProjectExtension) : path;
        }
    }

    std::filesystem::path Application::GetStartDir() const
    {
        return doc.GetDir().empty() ? std::filesystem::current_path() : doc.GetDir();
    }

    void Application::FinishPrompt(const Prompt mode, const std::optional<std::filesystem::path> &path)
    {
        if (mode == Prompt::saveProject)
        {
            FinishSave(path);
            return;
        }

        if (!path)
        {
            return;
        }

        switch (mode)
        {
        case Prompt::addFolder: return doc.AddFolder(*path);
        case Prompt::openProject: return OpenProject(*path);
        default: return;
        }
    }

    void Application::FinishSave(const std::optional<std::filesystem::path> &path)
    {
        const auto then {std::exchange(pendingCommand, Command::none)};
        const auto thenPath {std::exchange(pendingPath, std::filesystem::path {})};

        if (path && doc.SaveTo(AppendProjectExtension(*path)))
        {
            Execute(then, thenPath);
        }
    }

    void Application::ChooseProjectToOpen()
    {
        prompt = Prompt::openProject;
        AreDialogsAvailable() ? dialog.PickProjectToOpen(GetStartDir()) : popups.AskPath({});
    }

    void Application::ChooseFolder()
    {
        prompt = Prompt::addFolder;
        AreDialogsAvailable() ? dialog.PickFolder("Add a smart folder", GetStartDir()) : popups.AskPath({});
    }

    void Application::Save(const Command then, const std::filesystem::path &path)
    {
        if (!doc.GetPath())
        {
            SaveAs(then, path);
            return;
        }

        if (doc.SaveTo(*doc.GetPath()))
        {
            Execute(then, path);
        }
    }

    void Application::SaveAs(const Command then, const std::filesystem::path &path)
    {
        const auto suggested {doc.GetPath() ? *doc.GetPath() : std::filesystem::current_path() / std::string {"untitled"}.append(kProjectExtension)};

        pendingCommand = then;
        pendingPath = path;
        prompt = Prompt::saveProject;
        AreDialogsAvailable() ? dialog.PickProjectToSave(suggested) : popups.AskPath(ConvertToUtf8(suggested));
    }
}
