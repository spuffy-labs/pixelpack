#pragma once

#include "core/image/image.hpp"
#include "core/option.hpp"
#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace pixelpack
{
    enum class SliceFill
    {
        stretch,
        tile,
        tileFit
    };

    inline constexpr auto kDetectTolerance {4};
    inline constexpr auto kInvisibleDifference {3};

    inline constexpr std::array kSliceFills
    {
        Option<SliceFill> {SliceFill::stretch, "stretch", "Stretch", "The middle is stretched to the new size"},
        Option<SliceFill> {SliceFill::tile, "tile", "Tile", "The middle repeats at its own size and the last copy is cut"},
        Option<SliceFill> {SliceFill::tileFit, "tile-fit", "Tile to fit", "The middle repeats a whole number of times, slightly stretched to fill the size"}
    };

    struct Insets
    {
        int left {0};
        int top {0};
        int right {0};
        int bottom {0};

        [[nodiscard]] bool operator == (const Insets &) const noexcept = default;
    };

    struct NineSlice
    {
        int middleW {0};
        int middleH {0};
        SliceFill fillX {SliceFill::stretch};
        SliceFill fillY {SliceFill::stretch};
        Insets borders {};
        Insets padding {};

        [[nodiscard]] bool operator == (const NineSlice &) const noexcept = default;
    };

    struct SliceSpan
    {
        int from {0};
        int length {0};
        int sourceFrom {0};
        int sourceLength {0};

        [[nodiscard]] bool operator == (const SliceSpan &) const noexcept = default;
    };

    [[nodiscard]] int ComputeStoredMiddle(const int length, const int first, const int last, const int wanted, const SliceFill fill) noexcept;
    [[nodiscard]] int ComputeMaxDifference(const Image &lhs, const Image &rhs);
    [[nodiscard]] Image CompressNineSlice(const Image &image, const NineSlice &slice);
    [[nodiscard]] Image ExpandNineSlice(const Image &compressed, const NineSlice &slice, const int w, const int h, const bool isSmooth);
    [[nodiscard]] NineSlice ScaleNineSlice(const NineSlice &slice, const int fromW, const int fromH, const int toW, const int toH) noexcept;
    [[nodiscard]] NineSlice FitNineSliceMiddle(const Image &image, const NineSlice &slice, const int tolerance, const bool isSmooth);
    [[nodiscard]] NineSlice MakeDefaultNineSlice(const Image &image);
    [[nodiscard]] std::string_view GetSliceFillName(const SliceFill fill) noexcept;
    [[nodiscard]] std::optional<Insets> DetectNineSlice(const Image &image, const int tolerance = kDetectTolerance);
    [[nodiscard]] std::expected<SliceFill, std::string> ParseSliceFill(const std::string_view name);
    [[nodiscard]] std::expected<void, std::string> ValidateNineSlice(const NineSlice &slice);
    [[nodiscard]] std::expected<void, std::string> ValidateNineSlice(const NineSlice &slice, const int w, const int h);
    [[nodiscard]] std::vector<std::uint8_t> ComputeDifferences(const Image &lhs, const Image &rhs);
    [[nodiscard]] std::vector<SliceSpan> MakeSliceSpans(const int sourceLength, const int first, const int last, const int targetLength, const SliceFill fill);
}
