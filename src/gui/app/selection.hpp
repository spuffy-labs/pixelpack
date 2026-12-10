#pragma once

#include <filesystem>
#include <optional>
#include <span>
#include <vector>

namespace pixelpack::gui
{
    enum class Reveal
    {
        none,
        tree,
        grid
    };

    class Selection
    {
    public:

        [[nodiscard]] bool IsEmpty() const noexcept;
        [[nodiscard]] bool Contains(const std::filesystem::path &path) const noexcept;
        [[nodiscard]] bool Covers(const std::filesystem::path &path) const;
        [[nodiscard]] bool IsShown(const std::filesystem::path &path) const;
        [[nodiscard]] std::span<const std::filesystem::path> GetPaths() const noexcept;
        [[nodiscard]] std::span<const std::filesystem::path> GetShown() const noexcept;
        [[nodiscard]] std::optional<std::filesystem::path> TakeReveal(const Reveal target);
        void Click(const std::filesystem::path &path, const std::span<const std::filesystem::path> order, const Reveal reveal);
        void SelectOnly(const std::filesystem::path &path, const Reveal reveal);
        void SelectAll(const std::span<const std::filesystem::path> all);
        void Show();
        void Clear();
        void Reset();

    private:

        void SelectRange(const std::span<const std::filesystem::path> range, const bool isAdditive);
        void TogglePath(const std::filesystem::path &path);

        std::vector<std::filesystem::path> paths {};
        std::vector<std::filesystem::path> shown {};
        std::filesystem::path anchor {};
        std::optional<std::filesystem::path> revealPath {};
        Reveal revealTarget {Reveal::none};
    };

    [[nodiscard]] bool IsWithin(const std::filesystem::path &path, const std::filesystem::path &folder);
}
