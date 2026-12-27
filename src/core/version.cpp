#include "core/version.hpp"
#include <nlohmann/json.hpp>
#include <array>
#include <charconv>
#include <cstddef>
#include <format>
#include <optional>
#include <system_error>

namespace pixelpack
{
    namespace
    {
        constexpr auto kTagKey {"tag_name"};
        constexpr auto kTagPrefix {'v'};
        constexpr auto kPartSeparator {'.'};
        constexpr auto kUnexpectedAnswer {"GitHub sent an unexpected answer"};

        using VersionParts = std::array<int, 3>;

        [[nodiscard]] std::optional<VersionParts> ParseParts(const std::string_view text) noexcept
        {
            const auto *cursor {text.data()};
            const auto *const end {cursor + text.size()};
            VersionParts parts {};

            for (std::size_t idx {0}; idx < parts.size(); ++idx)
            {
                if (idx > 0)
                {
                    if (cursor == end || *cursor != kPartSeparator)
                    {
                        return std::nullopt;
                    }

                    ++cursor;
                }

                const auto [next, error] {std::from_chars(cursor, end, parts[idx])};

                if (error != std::errc {} || parts[idx] < 0)
                {
                    return std::nullopt;
                }

                cursor = next;
            }

            return cursor == end ? std::optional {parts} : std::nullopt;
        }
    }

    bool IsNewerVersion(const std::string_view candidate, const std::string_view current) noexcept
    {
        const auto candidateParts {ParseParts(candidate)};
        const auto currentParts {ParseParts(current)};
        return candidateParts && currentParts && *candidateParts > *currentParts;
    }

    std::string_view GetVersion() noexcept
    {
        return PIXELPACK_VERSION;
    }

    std::expected<std::string, std::string> ParseReleaseVersion(const std::string_view json)
    {
        const auto release = nlohmann::json::parse(json, nullptr, false);
        const auto tag {release.is_object() ? release.find(kTagKey) : release.end()};

        if (tag == release.end() || !tag->is_string())
        {
            return std::unexpected {kUnexpectedAnswer};
        }

        const std::string_view name {tag->get_ref<const std::string &>()};
        const auto parts {ParseParts(name.starts_with(kTagPrefix) ? name.substr(1) : name)};

        if (!parts)
        {
            return std::unexpected {kUnexpectedAnswer};
        }

        return std::format("{}.{}.{}", (*parts)[0], (*parts)[1], (*parts)[2]);
    }
}
