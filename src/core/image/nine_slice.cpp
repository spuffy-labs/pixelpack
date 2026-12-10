#include "core/image/nine_slice.hpp"
#include "core/image/image.hpp"
#include <cmath>

namespace pixelpack
{
    namespace
    {
        struct Run
        {
            int first {0};
            int last {0};
        };

        [[nodiscard]] int ComputePixelDifference(const std::uint8_t *const lhs, const std::uint8_t *const rhs) noexcept
        {
            const auto coverage {static_cast<int>(std::max(lhs[kAlphaChannel], rhs[kAlphaChannel]))};
            auto color {0};

            for (int channel {0}; channel < kColorChannelCount; ++channel)
            {
                color = std::max(color, std::abs(lhs[channel] - rhs[channel]));
            }

            return std::max(std::abs(lhs[kAlphaChannel] - rhs[kAlphaChannel]), (color * coverage + 127) / 255);
        }

        [[nodiscard]] std::uint8_t RoundChannel(const double value) noexcept
        {
            return static_cast<std::uint8_t>(std::clamp(std::lround(value), 0L, 255L));
        }

        [[nodiscard]] int FitMiddle(const Image &image, const NineSlice &slice, const int tolerance, const bool isSmooth, const bool isHorizontal)
        {
            const auto &borders {slice.borders};
            const auto middle {isHorizontal ? image.w - borders.left - borders.right : image.h - borders.top - borders.bottom};
            auto probe {slice};

            if ((isHorizontal ? slice.fillX : slice.fillY) != SliceFill::stretch || middle <= 1)
            {
                return 0;
            }

            const auto IsAcceptable = [&image, &probe, tolerance, isSmooth, isHorizontal](const int length)
            {
                (isHorizontal ? probe.middleW : probe.middleH) = length;
                return ComputeMaxDifference(image, ExpandNineSlice(CompressNineSlice(image, probe), probe, image.w, image.h, isSmooth)) <= tolerance;
            };

            auto low {1};
            auto high {middle};

            while (low < high)
            {
                const auto mid {low + (high - low) / 2};

                IsAcceptable(mid) ? high = mid : low = mid + 1;
            }

            return low == middle ? 0 : low;
        }

        [[nodiscard]] int ScaleLength(const int value, const int from, const int to) noexcept
        {
            return from == 0 ? 0 : static_cast<int>(std::lround(static_cast<double>(value) * to / from));
        }

        [[nodiscard]] int ScaleMiddle(const int value, const int from, const int to) noexcept
        {
            return value == 0 ? 0 : std::max(1, ScaleLength(value, from, to));
        }

        [[nodiscard]] bool IsSameColumn(const Image &image, const int lhs, const int rhs, const int tolerance) noexcept
        {
            for (int y {0}; y < image.h; ++y)
            {
                if (ComputePixelDifference(image.pixels.data() + ComputePixelOffset(image.w, lhs, y), image.pixels.data() + ComputePixelOffset(image.w, rhs, y)) > tolerance)
                {
                    return false;
                }
            }

            return true;
        }

        [[nodiscard]] bool IsSameRow(const Image &image, const int lhs, const int rhs, const int tolerance) noexcept
        {
            for (int x {0}; x < image.w; ++x)
            {
                if (ComputePixelDifference(image.pixels.data() + ComputePixelOffset(image.w, x, lhs), image.pixels.data() + ComputePixelOffset(image.w, x, rhs)) > tolerance)
                {
                    return false;
                }
            }

            return true;
        }

        [[nodiscard]] bool IsNegative(const Insets &insets) noexcept
        {
            return insets.left < 0 || insets.top < 0 || insets.right < 0 || insets.bottom < 0;
        }

        [[nodiscard]] bool IsOversized(const Insets &insets, const int w, const int h) noexcept
        {
            return insets.left + insets.right > w || insets.top + insets.bottom > h;
        }

        [[nodiscard]] Image Transpose(const Image &image)
        {
            Image result {.w = image.h, .h = image.w, .pixels = std::vector<std::uint8_t>(image.pixels.size())};

            for (int y {0}; y < image.h; ++y)
            {
                for (int x {0}; x < image.w; ++x)
                {
                    std::copy_n(image.pixels.data() + ComputePixelOffset(image.w, x, y), kChannelCount, result.pixels.data() + ComputePixelOffset(result.w, y, x));
                }
            }

            return result;
        }

        [[nodiscard]] Image ResizeMiddleColumns(const Image &image, const int first, const int last, const int targetMiddle, const auto &FillMiddle)
        {
            const auto middle {image.w - first - last};

            if (middle == targetMiddle)
            {
                return image;
            }

            Image result {.w = first + targetMiddle + last, .h = image.h};

            result.pixels.resize(ComputePixelOffset(result.w, 0, result.h));

            for (int y {0}; y < image.h; ++y)
            {
                const auto *const row {image.pixels.data() + ComputePixelOffset(image.w, 0, y)};
                auto *const target {result.pixels.data() + ComputePixelOffset(result.w, 0, y)};

                std::copy_n(row, first * kChannelCount, target);
                FillMiddle(row, target + static_cast<std::ptrdiff_t>(first) * kChannelCount);
                std::copy_n(row + ComputePixelOffset(image.w, first + middle, 0), last * kChannelCount, target + ComputePixelOffset(result.w, first + targetMiddle, 0));
            }

            return result;
        }

        [[nodiscard]] Image ResizeRows(const Image &image, const int first, const int last, const int targetMiddle, const auto &ResizeColumns)
        {
            if (image.h - first - last == targetMiddle)
            {
                return image;
            }

            return Transpose(ResizeColumns(Transpose(image), first, last, targetMiddle));
        }

        [[nodiscard]] Insets ScaleInsets(const Insets &insets, const int fromW, const int fromH, const int toW, const int toH) noexcept
        {
            const auto left {std::min(ScaleLength(insets.left, fromW, toW), toW)};
            const auto top {std::min(ScaleLength(insets.top, fromH, toH), toH)};
            const auto right {std::min(ScaleLength(insets.right, fromW, toW), toW - left)};
            const auto bottom {std::min(ScaleLength(insets.bottom, fromH, toH), toH - top)};
            return {.left = left, .top = top, .right = right, .bottom = bottom};
        }

        [[nodiscard]] std::optional<Run> FindLongestRun(const int length, const auto &IsSame)
        {
            std::optional<Run> best {};
            auto start {0};

            for (int idx {1}; idx <= length; ++idx)
            {
                if (idx < length && IsSame(start, idx))
                {
                    continue;
                }

                const auto isInside {start > 0 && idx < length};

                if (isInside && idx - start >= 2 && (!best || idx - start > best->last - best->first))
                {
                    best = Run {.first = start, .last = idx};
                }

                start = idx;
            }

            return best;
        }

        void ResamplePixels(const std::uint8_t *const source, const int sourceLength, std::uint8_t *const target, const int targetLength) noexcept
        {
            for (int idx {0}; idx < targetLength; ++idx)
            {
                const auto from {static_cast<double>(idx) * sourceLength / targetLength};
                const auto to {static_cast<double>(idx + 1) * sourceLength / targetLength};
                std::array<double, kChannelCount> premultiplied {};
                std::array<double, kColorChannelCount> plain {};

                for (auto pixel {static_cast<int>(std::floor(from))}; pixel < static_cast<int>(std::ceil(to)); ++pixel)
                {
                    const auto weight {std::min(to, pixel + 1.0) - std::max(from, static_cast<double>(pixel))};
                    const auto *const color {source + static_cast<std::ptrdiff_t>(pixel) * kChannelCount};
                    const auto alpha {color[kAlphaChannel] * weight};

                    for (int channel {0}; channel < kColorChannelCount; ++channel)
                    {
                        premultiplied[static_cast<std::size_t>(channel)] += color[channel] * alpha;
                        plain[static_cast<std::size_t>(channel)] += color[channel] * weight;
                    }

                    premultiplied[kAlphaChannel] += alpha;
                }

                auto *const pixel {target + static_cast<std::ptrdiff_t>(idx) * kChannelCount};
                const auto coverage {premultiplied[kAlphaChannel]};

                for (int channel {0}; channel < kColorChannelCount; ++channel)
                {
                    const auto channelIdx {static_cast<std::size_t>(channel)};

                    pixel[channel] = RoundChannel(coverage > 0.0 ? premultiplied[channelIdx] / coverage : plain[channelIdx] / (to - from));
                }

                pixel[kAlphaChannel] = RoundChannel(coverage / (to - from));
            }
        }

        [[nodiscard]] Image CompressColumns(const Image &image, const int first, const int last, const int stored)
        {
            const auto middle {image.w - first - last};
            const auto FillMiddle = [first, middle, stored](const std::uint8_t *const row, std::uint8_t *const target)
            {
                ResamplePixels(row + static_cast<std::ptrdiff_t>(first) * kChannelCount, middle, target, stored);
            };

            return ResizeMiddleColumns(image, first, last, stored, FillMiddle);
        }

        void SamplePixels(const std::uint8_t *const row, const int first, const int stored, std::uint8_t *const target, const int targetLength, const bool isSmooth) noexcept
        {
            for (int idx {0}; idx < targetLength; ++idx)
            {
                const auto texel {(idx + 0.5) * stored / targetLength};
                auto *const pixel {target + static_cast<std::ptrdiff_t>(idx) * kChannelCount};

                if (!isSmooth)
                {
                    std::copy_n(row + static_cast<std::ptrdiff_t>(first + std::min(static_cast<int>(texel), stored - 1)) * kChannelCount, kChannelCount, pixel);
                    continue;
                }

                const auto position {first + texel - 0.5};
                const auto lower {static_cast<int>(std::floor(position))};
                const auto blend {position - lower};
                const auto *const lhs {row + static_cast<std::ptrdiff_t>(std::clamp(lower, first, first + stored - 1)) * kChannelCount};
                const auto *const rhs {row + static_cast<std::ptrdiff_t>(std::clamp(lower + 1, first, first + stored - 1)) * kChannelCount};

                for (int channel {0}; channel < kChannelCount; ++channel)
                {
                    pixel[channel] = RoundChannel(lhs[channel] + (rhs[channel] - lhs[channel]) * blend);
                }
            }
        }

        [[nodiscard]] Image ExpandColumns(const Image &image, const int first, const int last, const int targetW, const bool isSmooth)
        {
            const auto stored {image.w - first - last};
            const auto targetMiddle {targetW - first - last};
            const auto FillMiddle = [first, stored, targetMiddle, isSmooth](const std::uint8_t *const row, std::uint8_t *const target)
            {
                SamplePixels(row, first, stored, target, targetMiddle, isSmooth);
            };

            return ResizeMiddleColumns(image, first, last, targetMiddle, FillMiddle);
        }

        void AppendMiddle(std::vector<SliceSpan> &spans, const SliceSpan &area, const SliceFill fill)
        {
            if (area.length <= 0 || area.sourceLength <= 0)
            {
                return;
            }

            if (fill == SliceFill::stretch)
            {
                spans.push_back(area);
                return;
            }

            if (fill == SliceFill::tile)
            {
                for (int pos {0}; pos < area.length; pos += area.sourceLength)
                {
                    const auto piece {std::min(area.sourceLength, area.length - pos)};

                    spans.push_back({.from = area.from + pos, .length = piece, .sourceFrom = area.sourceFrom, .sourceLength = piece});
                }

                return;
            }

            const auto count {std::max(1, static_cast<int>(std::lround(static_cast<double>(area.length) / area.sourceLength)))};

            for (int idx {0}; idx < count; ++idx)
            {
                const auto start {area.length * idx / count};
                const auto end {area.length * (idx + 1) / count};

                spans.push_back({.from = area.from + start, .length = end - start, .sourceFrom = area.sourceFrom, .sourceLength = area.sourceLength});
            }
        }

        void AppendBorder(std::vector<SliceSpan> &spans, const SliceSpan &span)
        {
            if (span.length > 0 && span.sourceLength > 0)
            {
                spans.push_back(span);
            }
        }
    }

    int ComputeStoredMiddle(const int length, const int first, const int last, const int wanted, const SliceFill fill) noexcept
    {
        const auto middle {std::max(0, length - first - last)};
        return fill == SliceFill::stretch && wanted > 0 && wanted < middle ? wanted : middle;
    }

    int ComputeMaxDifference(const Image &lhs, const Image &rhs)
    {
        const auto differences {ComputeDifferences(lhs, rhs)};
        return differences.empty() ? 0 : *std::ranges::max_element(differences);
    }

    Image CompressNineSlice(const Image &image, const NineSlice &slice)
    {
        const auto &borders {slice.borders};
        const auto storedW {ComputeStoredMiddle(image.w, borders.left, borders.right, slice.middleW, slice.fillX)};
        const auto storedH {ComputeStoredMiddle(image.h, borders.top, borders.bottom, slice.middleH, slice.fillY)};
        const auto columns {CompressColumns(image, borders.left, borders.right, storedW)};
        return ResizeRows(columns, borders.top, borders.bottom, storedH, CompressColumns);
    }

    Image ExpandNineSlice(const Image &compressed, const NineSlice &slice, const int w, const int h, const bool isSmooth)
    {
        const auto &borders {slice.borders};
        const auto ExpandSmooth = [isSmooth](const Image &image, const int first, const int last, const int targetMiddle)
        {
            return ExpandColumns(image, first, last, first + targetMiddle + last, isSmooth);
        };

        const auto columns {ExpandSmooth(compressed, borders.left, borders.right, w - borders.left - borders.right)};
        return ResizeRows(columns, borders.top, borders.bottom, h - borders.top - borders.bottom, ExpandSmooth);
    }

    NineSlice ScaleNineSlice(const NineSlice &slice, const int fromW, const int fromH, const int toW, const int toH) noexcept
    {
        auto result {slice};
        result.borders = ScaleInsets(slice.borders, fromW, fromH, toW, toH);
        result.padding = ScaleInsets(slice.padding, fromW, fromH, toW, toH);
        result.middleW = ScaleMiddle(slice.middleW, fromW, toW);
        result.middleH = ScaleMiddle(slice.middleH, fromH, toH);
        return result;
    }

    NineSlice FitNineSliceMiddle(const Image &image, const NineSlice &slice, const int tolerance, const bool isSmooth)
    {
        const auto &borders {slice.borders};
        const auto Fit = [&image, &slice, tolerance, isSmooth](const bool isHorizontalFirst)
        {
            auto result {slice};
            result.middleW = 0;
            result.middleH = 0;
            (isHorizontalFirst ? result.middleW : result.middleH) = FitMiddle(image, result, tolerance, isSmooth, isHorizontalFirst);
            (isHorizontalFirst ? result.middleH : result.middleW) = FitMiddle(image, result, tolerance, isSmooth, !isHorizontalFirst);
            return result;
        };

        const auto ComputeArea = [&image, &borders](const NineSlice &fitted)
        {
            const auto w {borders.left + borders.right + ComputeStoredMiddle(image.w, borders.left, borders.right, fitted.middleW, fitted.fillX)};
            const auto h {borders.top + borders.bottom + ComputeStoredMiddle(image.h, borders.top, borders.bottom, fitted.middleH, fitted.fillY)};
            return static_cast<long long>(w) * h;
        };

        const auto horizontalFirst {Fit(true)};
        const auto verticalFirst {Fit(false)};
        return ComputeArea(horizontalFirst) <= ComputeArea(verticalFirst) ? horizontalFirst : verticalFirst;
    }

    NineSlice MakeDefaultNineSlice(const Image &image)
    {
        const auto detected {DetectNineSlice(image)};
        const auto thirdW {image.w / 3};
        const auto thirdH {image.h / 3};
        return {.borders = detected.value_or(Insets {.left = thirdW, .top = thirdH, .right = thirdW, .bottom = thirdH})};
    }

    std::string_view GetSliceFillName(const SliceFill fill) noexcept
    {
        return FindOption(kSliceFills, fill).name;
    }

    std::optional<Insets> DetectNineSlice(const Image &image, const int tolerance)
    {
        const auto IsSameX = [&image, tolerance](const int lhs, const int rhs)
        {
            return IsSameColumn(image, lhs, rhs, tolerance);
        };

        const auto IsSameY = [&image, tolerance](const int lhs, const int rhs)
        {
            return IsSameRow(image, lhs, rhs, tolerance);
        };

        const auto columns {FindLongestRun(image.w, IsSameX)};
        const auto rows {FindLongestRun(image.h, IsSameY)};

        if (!columns && !rows)
        {
            return std::nullopt;
        }

        const auto spanX {columns.value_or(Run {.first = 0, .last = image.w})};
        const auto spanY {rows.value_or(Run {.first = 0, .last = image.h})};
        return Insets {.left = spanX.first, .top = spanY.first, .right = image.w - spanX.last, .bottom = image.h - spanY.last};
    }

    std::expected<SliceFill, std::string> ParseSliceFill(const std::string_view name)
    {
        return ParseOption(kSliceFills, name, "9-slice fill");
    }

    std::expected<void, std::string> ValidateNineSlice(const NineSlice &slice)
    {
        if (IsNegative(slice.borders) || IsNegative(slice.padding) || slice.middleW < 0 || slice.middleH < 0)
        {
            return std::unexpected("the 9-slice borders, padding and middle cannot be negative");
        }

        return {};
    }

    std::expected<void, std::string> ValidateNineSlice(const NineSlice &slice, const int w, const int h)
    {
        if (const auto valid {ValidateNineSlice(slice)}; !valid)
        {
            return valid;
        }

        if (IsOversized(slice.borders, w, h))
        {
            return std::unexpected(std::format("the 9-slice borders do not fit in the {}x{} image", w, h));
        }

        if (IsOversized(slice.padding, w, h))
        {
            return std::unexpected(std::format("the 9-slice padding does not fit in the {}x{} image", w, h));
        }

        return {};
    }

    std::vector<std::uint8_t> ComputeDifferences(const Image &lhs, const Image &rhs)
    {
        const auto count {static_cast<std::size_t>(lhs.w) * static_cast<std::size_t>(lhs.h)};

        if (lhs.w != rhs.w || lhs.h != rhs.h)
        {
            return std::vector<std::uint8_t>(count, 255);
        }

        std::vector<std::uint8_t> result(count);

        for (std::size_t idx {0}; idx < count; ++idx)
        {
            result[idx] = static_cast<std::uint8_t>(ComputePixelDifference(lhs.pixels.data() + idx * kChannelCount, rhs.pixels.data() + idx * kChannelCount));
        }

        return result;
    }

    std::vector<SliceSpan> MakeSliceSpans(const int sourceLength, const int first, const int last, const int targetLength, const SliceFill fill)
    {
        std::vector<SliceSpan> spans {};
        const auto borders {first + last};

        if (targetLength < borders)
        {
            const auto shownFirst {first * targetLength / borders};

            AppendBorder(spans, {.from = 0, .length = shownFirst, .sourceFrom = 0, .sourceLength = first});
            AppendBorder(spans, {.from = shownFirst, .length = targetLength - shownFirst, .sourceFrom = sourceLength - last, .sourceLength = last});
            return spans;
        }

        AppendBorder(spans, {.from = 0, .length = first, .sourceFrom = 0, .sourceLength = first});
        AppendMiddle(spans, {.from = first, .length = targetLength - borders, .sourceFrom = first, .sourceLength = sourceLength - borders}, fill);
        AppendBorder(spans, {.from = targetLength - last, .length = last, .sourceFrom = sourceLength - last, .sourceLength = last});
        return spans;
    }
}
