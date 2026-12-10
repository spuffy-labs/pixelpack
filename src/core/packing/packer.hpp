#pragma once

#include "core/geometry.hpp"
#include "core/option.hpp"
#include <array>
#include <cstddef>
#include <expected>
#include <span>
#include <stop_token>
#include <string>
#include <string_view>
#include <vector>

namespace pixelpack
{
    enum class SizeConstraint
    {
        any,
        multipleOf4,
        powerOfTwo
    };

    enum class PlacingMethod
    {
        basic,
        grid,
        maxRects,
        polygon
    };

    enum class PackMode
    {
        fast,
        good,
        best
    };

    enum class Heuristic
    {
        best,
        shortSide,
        longSide,
        area,
        bottomLeft,
        contactPoint
    };

    inline constexpr auto kDefaultMaxAtlasSize {4096};
    inline constexpr auto kMaxSupportedAtlasSize {1 << 16};
    inline constexpr std::string_view kCancelled {"cancelled"};

    inline constexpr std::array kSizeConstraints
    {
        Option<SizeConstraint> {SizeConstraint::any, "any", "Any size", "The atlas can have any width and height"},
        Option<SizeConstraint> {SizeConstraint::multipleOf4, "multiple-of-4", "Multiple of 4", "Width and height are multiples of 4, as block-compressed textures need"},
        Option<SizeConstraint> {SizeConstraint::powerOfTwo, "power-of-2", "Power of 2", "Width and height are powers of 2, for old GPUs and engines that need them"}
    };

    inline constexpr std::array kPlacingMethods
    {
        Option<PlacingMethod> {PlacingMethod::basic, "basic", "Basic", "Fills rows from left to right"},
        Option<PlacingMethod> {PlacingMethod::grid, "grid", "Grid / Strip", "Puts every sprite in a cell as big as the biggest sprite"},
        Option<PlacingMethod> {PlacingMethod::maxRects, "max-rects", "MaxRects", "Tight packing, the best choice for most sprites"},
        Option<PlacingMethod> {PlacingMethod::polygon, "polygon", "Polygon", "Packs the convex outline of each sprite and exports it as a mesh"}
    };

    inline constexpr std::array kPackModes
    {
        Option<PackMode> {PackMode::fast, "fast", "Fast", "Tries a single arrangement"},
        Option<PackMode> {PackMode::good, "good", "Good", "Tries the best of a few arrangements"},
        Option<PackMode> {PackMode::best, "best", "Best", "Tries every arrangement and searches the size thoroughly, can be slow"}
    };

    inline constexpr std::array kHeuristics
    {
        Option<Heuristic> {Heuristic::best, "best", "Best", "Tries every heuristic and keeps the smallest atlas"},
        Option<Heuristic> {Heuristic::shortSide, "short-side-fit", "Short side fit", "Minimises the shorter leftover side of the free space"},
        Option<Heuristic> {Heuristic::longSide, "long-side-fit", "Long side fit", "Minimises the longer leftover side of the free space"},
        Option<Heuristic> {Heuristic::area, "area-fit", "Area fit", "Picks the smallest free space that holds the sprite"},
        Option<Heuristic> {Heuristic::bottomLeft, "bottom-left", "Bottom left", "Places each sprite as low and as far left as possible"},
        Option<Heuristic> {Heuristic::contactPoint, "contact-point", "Contact point", "Maximises the contact with the edges and the other sprites"}
    };

    struct PackSettings
    {
        int maxW {kDefaultMaxAtlasSize};
        int maxH {kDefaultMaxAtlasSize};
        int fixedW {0};
        int fixedH {0};
        int padding {0};
        int borderPadding {0};
        bool shouldForceSquare {false};
        bool canMultipack {false};
        bool canRotate {false};
        SizeConstraint constraint {SizeConstraint::any};
        PlacingMethod method {PlacingMethod::maxRects};
        PackMode mode {PackMode::good};
        Heuristic heuristic {Heuristic::best};
    };

    struct Placement
    {
        std::size_t sheet {0};
        bool isRotated {false};
        Rect rect {};
    };

    struct PackResult
    {
        std::vector<Size> sheets {};
        std::vector<Placement> placements {};
    };

    [[nodiscard]] std::string_view GetSizeConstraintName(const SizeConstraint constraint) noexcept;
    [[nodiscard]] std::string_view GetPlacingMethodName(const PlacingMethod method) noexcept;
    [[nodiscard]] std::string_view GetPackModeName(const PackMode mode) noexcept;
    [[nodiscard]] std::string_view GetHeuristicName(const Heuristic heuristic) noexcept;
    [[nodiscard]] std::expected<SizeConstraint, std::string> ParseSizeConstraint(const std::string_view name);
    [[nodiscard]] std::expected<PlacingMethod, std::string> ParsePlacingMethod(const std::string_view name);
    [[nodiscard]] std::expected<PackMode, std::string> ParsePackMode(const std::string_view name);
    [[nodiscard]] std::expected<Heuristic, std::string> ParseHeuristic(const std::string_view name);
    [[nodiscard]] std::expected<PackResult, std::string> Pack(const std::span<const Size> sizes, const PackSettings &settings, const std::span<const std::vector<Point>> hulls = {}, const std::vector<bool> &upright = {}, const std::stop_token stop = {});
}
