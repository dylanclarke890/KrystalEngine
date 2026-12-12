#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/Animation/Timelines/ScrollTimeline.hpp"
#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleBase+ConstructionInlines.hpp"
#include "Krystal.Web/Css/FillStroke/Computed/FillStrokeQueries.hpp"
#include "Krystal.Web/Css/FillStroke/Used/Stroke.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include <ranges>

namespace krys::web::css
{
  ComputedStyle::ComputedStyle(CreateDefaultStyleTag tag) noexcept : ComputedStyleProperties {tag}
  {
  }

  ComputedStyle::ComputedStyle(const ComputedStyle &other, CloneTag tag) noexcept
      : ComputedStyleProperties {other, tag}
  {
  }

  ComputedStyle::ComputedStyle(ComputedStyle &a, ComputedStyle &&b) noexcept
      : ComputedStyleProperties {a, krys::move(b)}
  {
  }

  ComputedStyle::ComputedStyle(ComputedStyle &&) noexcept = default;

  ComputedStyle &ComputedStyle::operator=(ComputedStyle &&) noexcept = default;

  ComputedStyle &ComputedStyle::DefaultStyleSingleton() noexcept
  {
    static NeverDestroyed<ComputedStyle> style {CreateDefaultStyle};
    return *style;
  }

  ComputedStyle ComputedStyle::Create() noexcept
  {
    return Clone(DefaultStyleSingleton());
  }

  UniquePtr<ComputedStyle> ComputedStyle::CreatePtr() noexcept
  {
    return ClonePtr(DefaultStyleSingleton());
  }

  UniquePtr<ComputedStyle>
    ComputedStyle::CreatePtrWithRegisteredInitialValues(const CustomPropertyRegistry &registry) noexcept
  {
    return ClonePtr(registry.InitialValuePrototypeStyle());
  }

  ComputedStyle ComputedStyle::Clone(const ComputedStyle &style) noexcept
  {
    return {style, CloneTag::Clone};
  }

  ComputedStyle ComputedStyle::CloneIncludingPseudoElements(const ComputedStyle &style) noexcept
  {
    auto clone = Clone(style);
    clone.CopyPseudoElementsFrom(style);
    return clone;
  }

  UniquePtr<ComputedStyle> ComputedStyle::ClonePtr(const ComputedStyle &style) noexcept
  {
    return CreateUnique<ComputedStyle>(style, CloneTag::Clone);
  }

  ComputedStyle ComputedStyle::Replace(ComputedStyle &&newStyle) noexcept
  {
    return {*this, krys::move(newStyle)};
  }

  void ComputedStyle::CopyPseudoElementsFrom(const ComputedStyle &other) noexcept
  {
    if (!other._cachedPseudoStyles)
    {
      return;
    }
    for (const auto &[identifier, style] : other._cachedPseudoStyles->Styles)
    {
      krys_debug_assert(style);
      AddCachedPseudoStyle(CreateUnique<ComputedStyle>(CloneIncludingPseudoElements(*style)));
    }
  }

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

  const computed::BorderSide &ComputedStyle::BorderBefore(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::TopToBottom: return BorderTop();
      case FlowDirection::BottomToTop: return BorderBottom();
      case FlowDirection::LeftToRight: return BorderLeft();
      case FlowDirection::RightToLeft: return BorderRight();
    }
    krys_unreachable();
  }

  const computed::BorderSide &ComputedStyle::BorderAfter(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::TopToBottom: return BorderBottom();
      case FlowDirection::BottomToTop: return BorderTop();
      case FlowDirection::LeftToRight: return BorderRight();
      case FlowDirection::RightToLeft: return BorderLeft();
    }
    krys_unreachable();
  }

  const computed::BorderSide &ComputedStyle::BorderStart(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? BorderLeft() : BorderRight();
    }
    return writingMode.IsInlineTopToBottom() ? BorderTop() : BorderBottom();
  }

  const computed::BorderSide &ComputedStyle::BorderEnd(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? BorderRight() : BorderLeft();
    }
    return writingMode.IsInlineTopToBottom() ? BorderBottom() : BorderTop();
  }

  const computed::Color &ComputedStyle::UnresolvedColorForProperty(PropertyId colorProperty) const noexcept
  {
    switch (colorProperty)
    {
      case PropertyId::AccentColor:         return AccentColor().ColorOrCurrentColor();
      case PropertyId::BackgroundColor:     return BackgroundColor();
      case PropertyId::BorderBottomColor:   return BorderBottomColor();
      case PropertyId::BorderLeftColor:     return BorderLeftColor();
      case PropertyId::BorderRightColor:    return BorderRightColor();
      case PropertyId::BorderTopColor:      return BorderTopColor();
      case PropertyId::CaretColor:          return CaretColor().ColorOrCurrentColor();
      case PropertyId::ColumnRuleColor:     return ColumnRuleColor();
      case PropertyId::Fill:                return Fill().ColorDisregardingType();
      case PropertyId::FloodColor:          return FloodColor();
      case PropertyId::LightingColor:       return LightingColor();
      case PropertyId::OutlineColor:        return OutlineColor();
      case PropertyId::StopColor:           return StopColor();
      case PropertyId::Stroke:              return Stroke().ColorDisregardingType();
      case PropertyId::StrokeColor:         return StrokeColor();
      case PropertyId::TextDecorationColor: return TextDecorationColor();
      case PropertyId::TextEmphasisColor:   return TextEmphasisColor();
      case PropertyId::BorderBlockEndColor:
      case PropertyId::BorderBlockStartColor:
      case PropertyId::BorderInlineEndColor:
      case PropertyId::BorderInlineStartColor:
        return UnresolvedColorForProperty(ResolveDirectionAwareProperty(colorProperty, GetWritingMode()));
      default: break;
    }
    krys_debug_assert_msg(false, "Not a colour property");
    static const NeverDestroyed<computed::Color> none {};
    return *none;
  }

  Colour ComputedStyle::ColorResolvingCurrentColor(PropertyId colorProperty) const noexcept
  {
    if (colorProperty == PropertyId::Color)
    {
      return Color();
    }
    const auto &color = UnresolvedColorForProperty(colorProperty);
    if (!color.IsCurrentColor())
    {
      return ColorResolvingCurrentColor(color);
    }
    // Text decorations take the colour of the text's stroke, when it's visible.
    if (colorProperty == PropertyId::TextDecorationColor && computed::HasPositiveStrokeWidth(*this))
    {
      auto stroke = ColorResolvingCurrentColor(used::StrokeColorProperty(*this));
      if (stroke.IsVisible())
      {
        return stroke;
      }
    }
    return Color();
  }

  Colour ComputedStyle::ColorResolvingCurrentColor(const computed::Color &color) const noexcept
  {
    return color.ResolveColor(Color());
  }
}
