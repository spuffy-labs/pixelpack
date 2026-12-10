#include "core/packing/stacking.hpp"
#include <algorithm>
#include <optional>
#include <unordered_map>

namespace pixelpack
{
    namespace
    {
        constexpr std::uint64_t kFnvOffsetBasis {14695981039346656037ULL};
        constexpr std::uint64_t kFnvPrime {1099511628211};

        struct Candidate
        {
            std::size_t master {0};
            Transform transform {};
        };

        [[nodiscard]] std::uint64_t ComputeHash(const Image &image) noexcept
        {
            std::uint64_t hash {kFnvOffsetBasis};

            const auto Mix = [&hash](const std::uint64_t value)
            {
                hash = (hash ^ value) * kFnvPrime;
            };

            Mix(static_cast<std::uint64_t>(image.w));
            Mix(static_cast<std::uint64_t>(image.h));

            for (std::size_t idx {0}; idx < image.pixels.size(); idx += kChannelCount)
            {
                const auto alpha {image.pixels[idx + kAlphaChannel]};

                Mix(alpha);

                if (alpha > 0)
                {
                    Mix(image.pixels[idx]);
                    Mix(image.pixels[idx + 1]);
                    Mix(image.pixels[idx + 2]);
                }
            }

            return hash;
        }

        [[nodiscard]] bool IsSame(const Image &lhs, const Image &rhs) noexcept
        {
            if (lhs.w != rhs.w || lhs.h != rhs.h)
            {
                return false;
            }

            for (std::size_t idx {0}; idx < lhs.pixels.size(); idx += kChannelCount)
            {
                const auto *const lhsPixel {lhs.pixels.data() + idx};
                const auto *const rhsPixel {rhs.pixels.data() + idx};
                const auto lhsAlpha {lhsPixel[kAlphaChannel]};

                if (lhsAlpha != rhsPixel[kAlphaChannel] || (lhsAlpha > 0 && !std::equal(lhsPixel, lhsPixel + kColorChannelCount, rhsPixel)))
                {
                    return false;
                }
            }

            return true;
        }

        [[nodiscard]] std::optional<Candidate> FindMatch(const Image &image, const std::span<const Sprite> sprites, const std::vector<Candidate> &candidates)
        {
            for (const auto &candidate : candidates)
            {
                if (IsSame(image, ApplyTransform(sprites[candidate.master].image, candidate.transform)))
                {
                    return candidate;
                }
            }

            return std::nullopt;
        }

        [[nodiscard]] std::vector<Transform> CollectAllowedTransforms(const StackSettings &settings)
        {
            std::vector<Transform> allowed {};

            for (const auto &transform : kTransforms)
            {
                const auto isIdentity {!transform.isFlipped && transform.turns == 0};
                const auto isFlipOnly {(transform.isFlipped && transform.turns % 2 == 0) || (!transform.isFlipped && transform.turns == 2)};
                const auto isTurnOnly {!transform.isFlipped && transform.turns != 0};
                const auto isAllowed {isIdentity
                    ? settings.shouldStackIdentical
                    : (settings.shouldStackFlipped && isFlipOnly) || (settings.shouldStackRotated && isTurnOnly) || (settings.shouldStackFlipped && settings.shouldStackRotated)};

                if (isAllowed)
                {
                    allowed.push_back(transform);
                }
            }

            return allowed;
        }
    }

    std::vector<SpriteLink> FindStacks(const std::span<const Sprite> sprites, const StackSettings &settings)
    {
        std::vector<SpriteLink> links(sprites.size());

        for (std::size_t idx {0}; idx < sprites.size(); ++idx)
        {
            links[idx].master = idx;
        }

        const auto allowed {CollectAllowedTransforms(settings)};

        if (allowed.empty())
        {
            return links;
        }

        std::unordered_map<std::uint64_t, std::vector<Candidate>> registry {};

        for (std::size_t idx {0}; idx < sprites.size(); ++idx)
        {
            const auto &image {sprites[idx].image};
            const auto found {registry.find(ComputeHash(image))};
            const auto match {found == registry.end() ? std::nullopt : FindMatch(image, sprites, found->second)};

            if (match)
            {
                links[idx] = {.master = match->master, .transform = match->transform};
                continue;
            }

            for (const auto &transform : allowed)
            {
                registry[ComputeHash(ApplyTransform(image, transform))].push_back({.master = idx, .transform = transform});
            }
        }

        return links;
    }
}
