#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Web/Animation/Timelines/ScrollTimeline.hpp"
#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleBase+ConstructionInlines.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include <ranges>

namespace krys::web::css
{
#pragma region Inheriting and copying parts

  void ComputedStyle::InheritIgnoringCustomPropertiesFrom(const ComputedStyle &parent) noexcept
  {
    auto customProperties = _rareInheritedData->CustomProperties;
    InheritFrom(parent);
    if (_rareInheritedData->CustomProperties != customProperties)
    {
      _rareInheritedData.Access().CustomProperties = krys::move(customProperties);
    }
  }

  void ComputedStyle::InheritUnicodeBidiFrom(const ComputedStyle &parent) noexcept
  {
    _nonInheritedFlags.UnicodeBidi = parent._nonInheritedFlags.UnicodeBidi;
  }

  void ComputedStyle::CopyContentFrom(const ComputedStyle &other) noexcept
  {
    const auto &content = other._nonInheritedData->MiscData->Content;
    if (content.IsData())
    {
      _nonInheritedData.Access().MiscData.Access().Content = content;
    }
  }

  void ComputedStyle::CopyPseudoElementBitsFrom(const ComputedStyle &other) noexcept
  {
    _nonInheritedFlags.PseudoBits = other._nonInheritedFlags.PseudoBits;
  }

#pragma endregion

#pragma region Comparing parts

  bool
    ComputedStyle::DescendantAffectingNonInheritedPropertiesEqual(const ComputedStyle &other) const noexcept
  {
    const auto &miscData = _nonInheritedData->MiscData;
    const auto &otherMiscData = other._nonInheritedData->MiscData;
    return miscData.get() == otherMiscData.get()
           || (miscData->AlignItems == otherMiscData->AlignItems
               && miscData->JustifyItems == otherMiscData->JustifyItems
               && miscData->UsedAppearance == otherMiscData->UsedAppearance);
  }

  bool ComputedStyle::BorderAndBackgroundEqual(const ComputedStyle &other) const noexcept
  {
    return BorderEqual(other) && BackgroundLayers() == other.BackgroundLayers()
           && BackgroundColor() == other.BackgroundColor();
  }

#pragma endregion

#pragma region Adjusting

  void ComputedStyle::SetPageScaleTransform(float scale) noexcept
  {
    if (scale == 1)
    {
      return;
    }
    SetTransform(computed::Transform {computed::TransformFunction {computed::ScaleFunction {scale, scale, 1},
                                                                   computed::TransformFunctionType::Scale}});
    SetTransformOriginX(0_css_px);
    SetTransformOriginY(0_css_px);
  }

  void ComputedStyle::AdjustAnimations() noexcept
  {
    if (!Animations().IsInitial())
    {
      EnsureAnimations().PrepareForUse();
    }
  }

  void ComputedStyle::AdjustTransitions() noexcept
  {
    if (!Transitions().IsInitial())
    {
      EnsureTransitions().PrepareForUse();
    }
  }

  void ComputedStyle::AdjustBackgroundLayers() noexcept
  {
    if (!BackgroundLayers().IsInitial())
    {
      EnsureBackgroundLayers().PrepareForUse();
    }
  }

  void ComputedStyle::AdjustMaskLayers() noexcept
  {
    if (!MaskLayers().IsInitial())
    {
      EnsureMaskLayers().PrepareForUse();
    }
  }

  void ComputedStyle::AdjustScrollTimelines() noexcept
  {
    const auto &names = ScrollTimelineNames();
    if (names.IsNone() && GetScrollTimelines().empty())
    {
      return;
    }

    // A timeline for each name, with the axes repeated to match.
    const auto &axes = ScrollTimelineAxes();
    krys_debug_assert(axes.size() > 0);
    auto timelines = CommaSeparated<FixedList<Ref<ScrollTimeline>>>(
      std::from_range,
      std::views::iota(0uz, names.size())
        | std::views::transform(
          [&](size_t i) { return ScrollTimeline::Create(names[i].Value.Value, axes[i % axes.size()]); }));
    _nonInheritedData.Access().RareData.Access().ScrollTimelines =
      computed::ScrollTimelines {krys::move(*timelines)};
  }

  void ComputedStyle::AdjustViewTimelines() noexcept
  {
    const auto &names = ViewTimelineNames();
    if (names.IsNone() && GetViewTimelines().empty())
    {
      return;
    }

    // A timeline for each name, with the axes and insets repeated to match.
    const auto &axes = ViewTimelineAxes();
    const auto &insets = ViewTimelineInsets();
    krys_debug_assert(axes.size() > 0 && insets.size() > 0);
    auto timelines = CommaSeparated<FixedList<Ref<ViewTimeline>>>(
      std::from_range, std::views::iota(0uz, names.size())
                         | std::views::transform(
                           [&](size_t i)
                           {
                             return ViewTimeline::Create(names[i].Value.Value, axes[i % axes.size()],
                                                         insets[i % insets.size()]);
                           }));
    _nonInheritedData.Access().RareData.Access().ViewTimelines =
      computed::ViewTimelines {krys::move(*timelines)};
  }

#pragma endregion

#pragma region Line height

  float ComputedStyle::ComputedLineHeight() const noexcept
  {
    return ComputeLineHeight(LineHeight());
  }

  float ComputedStyle::ComputeLineHeight(const computed::LineHeight &lineHeight) const noexcept
  {
    // `normal` is the font's; percentages and calculations are of the font size.
    return krys::SwitchOn(
      lineHeight, [&](const keywords::Normal &) { return MetricsOfPrimaryFont().LineSpacing; },
      [&](const computed::LineHeight::Fixed &fixed)
      { return Evaluate<LayoutUnit>(fixed, UsedZoomForLength()).ToFloat(); },
      [&](const computed::LineHeight::Percentage &percentage)
      { return Evaluate<LayoutUnit>(percentage, LayoutUnit {ComputedFontSize()}).ToFloat(); },
      [&](const computed::LineHeight::Calc &calc)
      { return Evaluate<LayoutUnit>(calc, LayoutUnit {ComputedFontSize()}, UsedZoomForLength()).ToFloat(); });
  }

#pragma endregion
}
