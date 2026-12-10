#include "gui/app/selection.hpp"
#include <imgui.h>
#include <algorithm>
#include <iterator>
#include <utility>

namespace pixelpack::gui
{
    bool Selection::IsEmpty() const noexcept
    {
        return paths.empty();
    }

    bool Selection::Contains(const std::filesystem::path &path) const noexcept
    {
        return std::ranges::contains(paths, path);
    }

    bool Selection::Covers(const std::filesystem::path &path) const
    {
        return std::ranges::any_of(paths, [&path](const auto &selected)
        {
            return IsWithin(path, selected);
        });
    }

    bool Selection::IsShown(const std::filesystem::path &path) const
    {
        return std::ranges::any_of(shown, [&path](const auto &item)
        {
            return IsWithin(path, item);
        });
    }

    std::span<const std::filesystem::path> Selection::GetPaths() const noexcept
    {
        return paths;
    }

    std::span<const std::filesystem::path> Selection::GetShown() const noexcept
    {
        return shown;
    }

    std::optional<std::filesystem::path> Selection::TakeReveal(const Reveal target)
    {
        if (revealTarget != target || !revealPath)
        {
            return std::nullopt;
        }

        revealTarget = Reveal::none;
        return std::exchange(revealPath, std::nullopt);
    }

    void Selection::Click(const std::filesystem::path &path, const std::span<const std::filesystem::path> order, const Reveal reveal)
    {
        const auto &io {ImGui::GetIO()};
        const auto clicked {std::ranges::find(order, path)};
        const auto start {std::ranges::find(order, anchor)};

        if (io.KeyShift && clicked != order.end() && start != order.end())
        {
            const auto [first, last] {std::minmax(clicked, start)};

            SelectRange(std::span<const std::filesystem::path> {first, std::next(last)}, io.KeyCtrl);
        }
        else if (io.KeyCtrl || io.KeyShift)
        {
            TogglePath(path);
        }
        else
        {
            paths.assign(1, path);
            anchor = path;
        }

        revealPath = path;
        revealTarget = reveal;
    }

    void Selection::SelectOnly(const std::filesystem::path &path, const Reveal reveal)
    {
        paths.assign(1, path);
        shown = paths;
        anchor = path;
        revealPath = path;
        revealTarget = reveal;
    }

    void Selection::SelectAll(const std::span<const std::filesystem::path> all)
    {
        paths.assign(all.begin(), all.end());
        anchor = paths.empty() ? std::filesystem::path {} : paths.front();
        Show();
    }

    void Selection::Show()
    {
        const auto IsPathShown = [this](const auto &path)
        {
            return IsShown(path);
        };

        if (!std::ranges::all_of(paths, IsPathShown))
        {
            shown = paths;
        }
    }

    void Selection::Clear()
    {
        paths.clear();
        anchor.clear();
        revealPath.reset();
        revealTarget = Reveal::none;
    }

    void Selection::Reset()
    {
        Clear();
        shown.clear();
    }

    void Selection::SelectRange(const std::span<const std::filesystem::path> range, const bool isAdditive)
    {
        if (!isAdditive)
        {
            paths.clear();
        }

        for (const auto &path : range)
        {
            if (!Contains(path))
            {
                paths.push_back(path);
            }
        }
    }

    void Selection::TogglePath(const std::filesystem::path &path)
    {
        const auto found {std::ranges::find(paths, path)};

        if (found == paths.end())
        {
            paths.push_back(path);
        }
        else
        {
            paths.erase(found);
        }

        anchor = path;
    }

    bool IsWithin(const std::filesystem::path &path, const std::filesystem::path &folder)
    {
        return std::ranges::mismatch(folder, path).in1 == folder.end();
    }
}
