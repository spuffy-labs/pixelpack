#include "gui/app/preferences.hpp"
#include <toml++/toml.hpp>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kFileName {"preferences.toml"};
        constexpr std::string_view kThemeKey {"theme"};
        constexpr std::string_view kMaxSizeLinkKey {"link-max-size"};

        [[nodiscard]] std::filesystem::path FindPreferencesPath()
        {
#ifdef _WIN32
            const auto *const appData {_wgetenv(L"APPDATA")};

            if (!appData || !*appData)
            {
                return {};
            }

            return std::filesystem::path {appData} / "PixelPack" / kFileName;
#else
            if (const auto *const configHome {std::getenv("XDG_CONFIG_HOME")}; configHome && *configHome)
            {
                return std::filesystem::path {configHome} / "pixelpack" / kFileName;
            }

            const auto *const home {std::getenv("HOME")};

            if (!home || !*home)
            {
                return {};
            }

            return std::filesystem::path {home} / ".config" / "pixelpack" / kFileName;
#endif
        }
    }

    Preferences LoadPreferences()
    {
        Preferences preferences {};
        const auto path {FindPreferencesPath()};
        std::ifstream file {path};

        if (path.empty() || !file)
        {
            return preferences;
        }

        std::stringstream text {};
        text << file.rdbuf();

        const auto parsed {toml::parse(text.str())};

        if (!parsed)
        {
            return preferences;
        }

        preferences.isMaxSizeLinked = parsed.table()[kMaxSizeLinkKey].value_or(false);
        preferences.theme = ParseTheme(parsed.table()[kThemeKey].value_or(std::string_view {})).value_or(Theme::light);
        return preferences;
    }

    void SavePreferences(const Preferences &preferences)
    {
        const auto path {FindPreferencesPath()};

        if (path.empty())
        {
            return;
        }

        std::error_code error {};
        std::filesystem::create_directories(path.parent_path(), error);

        if (error)
        {
            return;
        }

        const toml::table table
        {
            {kThemeKey, GetThemeName(preferences.theme)},
            {kMaxSizeLinkKey, preferences.isMaxSizeLinked}
        };
        
        std::ofstream file {path};
        file << table << '\n';
    }
}
