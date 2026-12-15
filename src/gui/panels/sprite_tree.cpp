#include "gui/panels/sprite_tree.hpp"
#include "gui/panels/sprite_search.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include "core/utf8.hpp"
#include <imgui_internal.h>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kEntryBadgeInset {6.0F};
        constexpr auto kBadgeSpacing {8.0F};

        struct RuleBadge
        {
            bool isOwn {false};
            std::string text {};
        };

        [[nodiscard]] ImU32 ComputeBadgeColor(const bool isSelected, const bool isOwn) noexcept
        {
            return isSelected
                ? GetColors().onPink
                : isOwn ? GetColors().pinkInk : GetColors().mutedInk;
        }

        [[nodiscard]] ImU32 ComputeEntryTextColor(const bool isSelected, const bool isFolder) noexcept
        {
            return isSelected
                ? GetColors().onPink
                : isFolder ? GetColors().blue : GetColors().ink;
        }

        [[nodiscard]] ImU32 ComputeLabelColor(const bool isSelected, const bool isDisabled) noexcept
        {
            return isSelected
                ? GetColors().onPink
                : isDisabled ? GetColors().mutedInk : GetColors().ink;
        }

        [[nodiscard]] std::optional<RuleBadge> MakeScaleBadge(const SpriteScales &scales, const std::filesystem::path &path, const bool isFolder)
        {
            const auto rule {FindSpriteRule(scales, path)};

            if (rule == scales.end() || (isFolder && rule->first != path))
            {
                return std::nullopt;
            }

            return RuleBadge {.isOwn = rule->first == path, .text = std::format("\u00d7{:g}", rule->second)};
        }

        [[nodiscard]] std::optional<RuleBadge> MakeSliceBadge(const SpriteSlices &slices, const std::filesystem::path &path, const bool isFolder)
        {
            const auto rule {FindSpriteRule(slices, path)};

            if (rule == slices.end() || !rule->second || (isFolder && rule->first != path))
            {
                return std::nullopt;
            }

            return RuleBadge {.isOwn = rule->first == path, .text = "9-slice"};
        }

        [[nodiscard]] std::optional<RuleBadge> MakeDisabledBadge(const DisabledSprites &disabled, const std::filesystem::path &path, const bool isFolder)
        {
            const auto rule {FindSpriteRule(disabled, path)};

            if (rule == disabled.end() || !rule->second || (isFolder && rule->first != path))
            {
                return std::nullopt;
            }

            return RuleBadge {.isOwn = rule->first == path, .text = "off"};
        }

        [[nodiscard]] std::optional<RuleBadge> MakeCountBadge(const std::size_t count, const bool isCovered, const std::string_view what)
        {
            if (count == 0 || isCovered)
            {
                return std::nullopt;
            }

            return RuleBadge {.text = std::format("{} {}", count, what)};
        }

        [[nodiscard]] std::vector<RuleBadge> MakeRuleBadges(const TreeContext &context, const std::filesystem::path &path, const bool isFolder, const bool isOpen)
        {
            const auto &settings {context.settings};
            std::vector<std::optional<RuleBadge>> candidates
            {
                MakeScaleBadge(settings.spriteScales, path, isFolder),
                MakeSliceBadge(settings.spriteSlices, path, isFolder),
                MakeDisabledBadge(settings.disabledSprites, path, isFolder)
            };

            if (const auto found {context.counts.find(path)}; isFolder && !isOpen && found != context.counts.end())
            {
                const auto &counts {found->second};

                candidates.push_back(MakeCountBadge(counts.scaled, HasProperty(settings, path, SpriteProperty::scaled), "scaled"));
                candidates.push_back(MakeCountBadge(counts.sliced, HasProperty(settings, path, SpriteProperty::nineSlice), "9-slice"));
                candidates.push_back(MakeCountBadge(counts.disabled, HasProperty(settings, path, SpriteProperty::disabled), "off"));
            }

            std::vector<RuleBadge> badges {};

            for (auto &candidate : candidates)
            {
                if (candidate)
                {
                    badges.push_back(std::move(*candidate));
                }
            }

            return badges;
        }

        void HandleEntryClick(const std::filesystem::path &path, const bool isFolder, const bool isOpen, TreeContext &context)
        {
            const auto isDoubleClicked {!isFolder && ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)};

            if (isDoubleClicked && !context.isSelectable)
            {
                context.selection.SelectOnly(path, Reveal::tree);
                context.command = Command::showSprites;
                return;
            }

            if (isDoubleClicked)
            {
                context.selection.SelectOnly(path, Reveal::none);
                return;
            }

            if (context.isSelectable && ImGui::IsItemClicked(ImGuiMouseButton_Left) && !ImGui::IsItemToggledOpen())
            {
                SelectRow(path, isFolder && !isOpen, context);
            }
        }

        void DrawEntryLabel(const char *const label, const std::filesystem::path &path, const bool isFolder, const bool isOpen, const bool isSelected, const TreeContext &context)
        {
            const auto isDisabled {IsSpriteDisabled(context.settings.disabledSprites, path)};

            ImGui::PushStyleColor(ImGuiCol_Text, ComputeLabelColor(isSelected, isDisabled));
            DrawTreeLabel(label, isFolder, ImGui::GetColorU32(isSelected ? GetColors().onPink : GetColors().blue));
            ImGui::PopStyleColor();

            const auto labelEnd {ImGui::GetItemRectMin().x + ImGui::GetTreeNodeToLabelSpacing() + kTreeLabelIndent + ImGui::CalcTextSize(label).x + kBadgeGap};

            DrawRuleBadges(context, path, isFolder, isOpen, isSelected, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), kEntryBadgeInset, labelEnd);
        }

        [[nodiscard]] bool DrawEntry(const char *const label, const std::filesystem::path &path, const bool isFolder, TreeContext &context)
        {
            const auto isSelected {context.isSelectable && context.selection.Contains(path)};
            const auto isRevealed {context.reveal && *context.reveal == path};

            if (isFolder && IsRevealInside(context, path))
            {
                ImGui::SetNextItemOpen(true);
            }

            const auto flags {ImGuiTreeNodeFlags_SpanAvailWidth | (context.isSelectable ? ImGuiTreeNodeFlags_OpenOnArrow : ImGuiTreeNodeFlags_None) | (isSelected ? ImGuiTreeNodeFlags_Selected : ImGuiTreeNodeFlags_None) | (isFolder ? ImGuiTreeNodeFlags_None : ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen)};

            ImGui::PushStyleColor(ImGuiCol_Text, ComputeEntryTextColor(isSelected, isFolder));
            ImGui::PushStyleColor(ImGuiCol_Header, GetColors().pink);
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, isSelected ? GetColors().overprint : GetColors().overprintTint);
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, isSelected ? GetColors().ink : GetColors().pinkTint);

            const auto isOpen {ImGui::TreeNodeEx("##entry", flags)};

            ImGui::PopStyleColor(4);
            HandleEntryClick(path, isFolder, isOpen, context);

            if (!isFolder)
            {
                ImGui::SetItemTooltip(IsSpriteDisabled(context.settings.disabledSprites, path) ? "Disabled: not packed (Ctrl+D to enable it)" : context.isSelectable ? "Double-click to open it on its own" : "Double-click to open it in the Sprites view");
            }

            if (isRevealed)
            {
                ImGui::SetScrollHereY(0.5F);
            }

            DrawEntryLabel(label, path, isFolder, isOpen, isSelected, context);
            context.rows.push_back(path);
            return isOpen;
        }
    }

    bool IsRevealInside(const TreeContext &context, const std::filesystem::path &dir)
    {
        return context.reveal && *context.reveal != dir && IsWithin(*context.reveal, dir);
    }

    void SelectRow(const std::filesystem::path &path, const bool shouldOpen, TreeContext &context)
    {
        context.selection.Click(path, context.order, Reveal::grid);
        context.selection.Show();

        if (shouldOpen && !ImGui::GetIO().KeyCtrl && !ImGui::GetIO().KeyShift)
        {
            ImGui::TreeNodeSetOpen(ImGui::GetItemID(), true);
        }
    }

    void DrawRuleBadges(const TreeContext &context, const std::filesystem::path &path, const bool isFolder, const bool isOpen, const bool isSelected, const ImVec2 rowMin, const ImVec2 rowMax, const float rightInset, const float minX)
    {
        auto x {rowMax.x - rightInset};

        for (const auto &badge : MakeRuleBadges(context, path, isFolder, isOpen))
        {
            ImGui::PushFont(badge.isOwn ? GetFonts().strong : GetFonts().body, kSmallTextSize + 1.0F);

            const auto size {ImGui::CalcTextSize(badge.text.c_str())};
            x -= size.x;

            if (x >= minX)
            {
                ImGui::GetWindowDrawList()->AddText(ImVec2 {x, (rowMin.y + rowMax.y - size.y) / 2.0F}, ImGui::GetColorU32(ComputeBadgeColor(isSelected, badge.isOwn)), badge.text.c_str());
            }

            ImGui::PopFont();

            if (x < minX)
            {
                return;
            }

            x -= kBadgeSpacing;
        }
    }

    void DrawSpriteTree(const FileTree &tree, const std::filesystem::path &dir, TreeContext &context)
    {
        for (const auto &folder : tree.folders)
        {
            ImGui::PushID(folder.name.c_str());

            if (DrawEntry(folder.name.c_str(), dir / ConvertFromUtf8(folder.name), true, context))
            {
                DrawSpriteTree(folder, dir / ConvertFromUtf8(folder.name), context);
                ImGui::TreePop();
            }

            ImGui::PopID();
        }

        for (const auto &file : tree.files)
        {
            ImGui::PushID(file.c_str());
            static_cast<void>(DrawEntry(file.c_str(), dir / ConvertFromUtf8(file), false, context));
            ImGui::PopID();
        }
    }

    void DrawMatches(const FileTree &tree, const std::filesystem::path &dir, const std::string &prefix, TreeContext &context)
    {
        for (const auto &folder : tree.folders)
        {
            DrawMatches(folder, dir / ConvertFromUtf8(folder.name), prefix + folder.name + '/', context);
        }

        for (const auto &file : tree.files)
        {
            const auto relative {prefix + file};

            if (IsMatch(context.filter, dir / ConvertFromUtf8(file), relative))
            {
                ImGui::PushID(relative.c_str());
                static_cast<void>(DrawEntry(relative.c_str(), dir / ConvertFromUtf8(file), false, context));
                ImGui::PopID();
            }
        }
    }
}
