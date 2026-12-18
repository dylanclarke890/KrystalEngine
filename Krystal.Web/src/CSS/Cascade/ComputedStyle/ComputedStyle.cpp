/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/Animation/Timelines/ScrollAxis.hpp"
#include "Krystal.Web/Animation/Timelines/ScrollTimeline.hpp"
#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/InheritedData.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/FillStrokeQueries.hpp"
#include "Krystal.Web/CSS/FillStroke/Used/Stroke.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Properties/PropertyQueries.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Text/Computed/ContentLanguage.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Rendering/MotionPath.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"
#include "Krystal.Web/Rendering/TransformOperationData.hpp"
#include <algorithm>
#include <ranges>
#include <utility>

namespace krys::web::css
{
  ComputedStyle::ComputedStyle(CreateDefaultStyleTag) noexcept : _color(computed::InitialColor())
  {
  }

  ComputedStyle::ComputedStyle(const ComputedStyle &other, CloneTag) noexcept
      : _nonInheritedData(other._nonInheritedData), _inheritedData(other._inheritedData),
        _color(other._color), _nonInheritedFlags(other._nonInheritedFlags),
        _inheritedFlags(other._inheritedFlags)
  {
  }

  // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved): its members are exchanged.
  ComputedStyle::ComputedStyle(ComputedStyle &a, ComputedStyle &&b) noexcept
      : _nonInheritedData(std::exchange(a._nonInheritedData, krys::move(b._nonInheritedData))),
        _inheritedData(std::exchange(a._inheritedData, krys::move(b._inheritedData))),
        _color(std::exchange(a._color, krys::move(b._color))),
        _nonInheritedFlags(std::exchange(a._nonInheritedFlags, b._nonInheritedFlags)),
        _inheritedFlags(std::exchange(a._inheritedFlags, b._inheritedFlags)),
        _cachedPseudoStyles(std::exchange(a._cachedPseudoStyles, krys::move(b._cachedPseudoStyles)))
  {
  }

  ComputedStyle::ComputedStyle(ComputedStyle &&) noexcept = default;

  ComputedStyle &ComputedStyle::operator=(ComputedStyle &&) noexcept = default;

  ComputedStyle &ComputedStyle::DefaultStyleSingleton() noexcept
  {
    static NeverDestroyed<ComputedStyle> style {CreateDefaultStyleTag::CreateDefaultStyle};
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

  void ComputedStyle::CopyContentFrom(const ComputedStyle &other) noexcept
  {
    const auto &content = other.ContentNonInheritedData().Content;
    if (content.IsData())
    {
      MutableContentNonInheritedData().Content = content;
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
    const auto &data = _nonInheritedData;
    const auto &otherData = other._nonInheritedData;
    return UsedAppearance() == other.UsedAppearance()
           && (data.get() == otherData.get()
               || (data->Align.AlignItems == otherData->Align.AlignItems
                   && data->Align.JustifyItems == otherData->Align.JustifyItems));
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
    SetTransformOrigin({.X = 0_css_px, .Y = 0_css_px, .Z = TransformOrigin().Z});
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
    MutableUsedScrollAnimationsNonInheritedData().ScrollTimelines =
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
    MutableUsedScrollAnimationsNonInheritedData().ViewTimelines =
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
      { return css::ToUsed<LayoutUnit>(fixed, UsedZoomForLength()).ToFloat(); },
      [&](const computed::LineHeight::Percentage &percentage)
      { return css::ToUsed<LayoutUnit>(percentage, LayoutUnit {ComputedFontSize()}).ToFloat(); },
      [&](const computed::LineHeight::Calc &calc)
      {
        return css::ToUsed<LayoutUnit>(calc, LayoutUnit {ComputedFontSize()}, UsedZoomForLength()).ToFloat();
      });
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

  ComputedStyle::~ComputedStyle() noexcept
  {
#if KRYS_DEBUG
    krys_debug_assert(!_deletionHasBegun);
    _deletionHasBegun = true;
#endif
  }

  // MARK: - Pseudo element/style

  Maybe<PseudoElementIdentifier> ComputedStyle::GetPseudoElementIdentifier() const noexcept
  {
    if (!GetPseudoElementType())
    {
      return {};
    }
    return PseudoElementIdentifier {*GetPseudoElementType(), PseudoElementNameArgument()};
  }

  ComputedStyle *
    ComputedStyle::GetCachedPseudoStyle(const PseudoElementIdentifier &pseudoElementIdentifier) const noexcept
  {
    if (!_cachedPseudoStyles)
    {
      return nullptr;
    }

    auto it = _cachedPseudoStyles->Styles.find(pseudoElementIdentifier);
    return it == _cachedPseudoStyles->Styles.end() ? nullptr : it->second.get();
  }

  ComputedStyle *ComputedStyle::AddCachedPseudoStyle(UniquePtr<ComputedStyle> pseudo) noexcept
  {
    if (!pseudo)
    {
      return nullptr;
    }

    krys_debug_assert(pseudo->GetPseudoElementType());

    auto *result = pseudo.get();

    if (!_cachedPseudoStyles)
    {
      _cachedPseudoStyles = CreateUnique<PseudoStyleCache>();
    }

    _cachedPseudoStyles->Styles.emplace(*result->GetPseudoElementIdentifier(), krys::move(pseudo));

    return result;
  }

  // MARK: - Custom properties

  const computed::CustomProperty *
    ComputedStyle::CustomPropertyValue(const CSSOMStringAtom &name) const noexcept
  {
    for (auto *map : {&NonInheritedCustomProperties(), &InheritedCustomProperties()})
    {
      if (const auto *value = map->Get(name))
      {
        return value;
      }
    }
    return nullptr;
  }

  void ComputedStyle::SetCustomPropertyValue(Ref<const computed::CustomProperty> value,
                                             bool isInherited) noexcept
  {
    auto &name = value->GetName();
    if (isInherited)
    {
      if (const auto *existingValue = _inheritedData->CustomProperties.Get(name);
          !existingValue || *existingValue != *value)
      {
        _inheritedData.Access().CustomProperties.Set(name, krys::move(value));
      }
    }
    else
    {
      if (const auto *existingValue = _nonInheritedData->CustomProperties.Get(name);
          !existingValue || *existingValue != *value)
      {
        _nonInheritedData.Access().CustomProperties.Set(name, krys::move(value));
      }
    }
  }

  bool ComputedStyle::CustomPropertyValueEqual(const ComputedStyle &other,
                                               const CSSOMStringAtom &name) const noexcept
  {
    if (&NonInheritedCustomProperties() == &other.NonInheritedCustomProperties()
        && &InheritedCustomProperties() == &other.InheritedCustomProperties())
    {
      return true;
    }

    auto *value = CustomPropertyValue(name);
    auto *otherValue = other.CustomPropertyValue(name);
    if (value == otherValue)
    {
      return true;
    }
    if (!value || !otherValue)
    {
      return false;
    }
    return *value == *otherValue;
  }

  bool ComputedStyle::CustomPropertiesEqual(const ComputedStyle &other) const noexcept
  {
    return _nonInheritedData->CustomProperties == other._nonInheritedData->CustomProperties
           && _inheritedData->CustomProperties == other._inheritedData->CustomProperties;
  }

  void ComputedStyle::DeduplicateCustomProperties(const ComputedStyle &other) noexcept
  {
    auto deduplicate = [&]<typename T>(const DataRef<T> &data, const DataRef<T> &otherData)
    {
      auto &properties = const_cast<computed::CustomPropertyMap &>(data->CustomProperties);
      if (properties == otherData->CustomProperties)
      {
        properties = otherData->CustomProperties;
      }
    };

    deduplicate(_inheritedData, other._inheritedData);
    deduplicate(_nonInheritedData, other._nonInheritedData);
  }

  // MARK: - Custom paint

  void ComputedStyle::AddCustomPaintWatchProperty(const CSSOMStringAtom &name) noexcept
  {
    auto &data = _nonInheritedData.Access();
    data.CustomPaintWatchedProperties.insert(name);
  }

  // MARK: - FontCascade support.

  FontCascade &ComputedStyle::MutableFontCascadeWithoutUpdate() noexcept
  {
    return MutableFontsInheritedData().FontData.Access().FontCascade;
  }

  void ComputedStyle::SetFontCascade(FontCascade fontCascade) noexcept
  {
    if (fontCascade == this->GetFontCascade())
    {
      return;
    }

    MutableFontsInheritedData().FontData.Access().FontCascade = krys::move(fontCascade);
  }

  // MARK: - FontCascadeDescription support.

  const FontCascadeDescription &ComputedStyle::GetFontDescription() const noexcept
  {
    return FontsInheritedData().FontData->FontCascade.GetFontDescription();
  }

  FontCascadeDescription &ComputedStyle::MutableFontDescriptionWithoutUpdate() noexcept
  {
    auto &cascade = MutableFontsInheritedData().FontData.Access().FontCascade;
    return cascade.MutableFontDescription();
  }

  void ComputedStyle::SetFontDescription(FontCascadeDescription description) noexcept
  {
    if (GetFontDescription() == description)
    {
      return;
    }

    auto existingFontCascade = GetFontCascade();
    RefPtr<FontSelector> fontSelector = ShareRefPtr(existingFontCascade.GetFontSelector());

    auto newCascade = FontCascade {krys::move(description), existingFontCascade};
    newCascade.Update(krys::move(fontSelector));
    SetFontCascade(krys::move(newCascade));
  }

  bool ComputedStyle::SetFontDescriptionWithoutUpdate(FontCascadeDescription description) noexcept
  {
    if (GetFontDescription() == description)
    {
      return false;
    }

    auto &cascade = MutableFontsInheritedData().FontData.Access().FontCascade;
    cascade = FontCascade {krys::move(description), cascade};
    return true;
  }

  const FontMetrics &ComputedStyle::MetricsOfPrimaryFont() const noexcept
  {
    return FontsInheritedData().FontData->FontCascade.MetricsOfPrimaryFont();
  }

  std::pair<FontOrientation, NonCJKGlyphOrientation> ComputedStyle::FontAndGlyphOrientation() noexcept
  {
    if (!GetWritingMode().IsVerticalTypographic())
    {
      return {FontOrientation::Horizontal, NonCJKGlyphOrientation::Mixed};
    }

    switch (GetWritingMode().ComputedTextOrientation())
    {
      case TextOrientation::Mixed:    return {FontOrientation::Vertical, NonCJKGlyphOrientation::Mixed};
      case TextOrientation::Upright:  return {FontOrientation::Vertical, NonCJKGlyphOrientation::Upright};
      case TextOrientation::Sideways: return {FontOrientation::Horizontal, NonCJKGlyphOrientation::Mixed};
      default:
        krys_debug_assert_msg(false, "Unreachable");
        return {FontOrientation::Horizontal, NonCJKGlyphOrientation::Mixed};
    }
  }

  float ComputedStyle::ComputedFontSize() const noexcept
  {
    return GetFontDescription().ComputedSize;
  }

  const computed::LineHeight &ComputedStyle::SpecifiedLineHeight() const noexcept
  {
    return InlineInheritedData().LineHeight;
  }

  void ComputedStyle::SetLetterSpacingFromAnimation(computed::LetterSpacing value) noexcept
  {
    if (value != FontsInheritedData().FontData->LetterSpacing)
    {
      MutableFontsInheritedData().FontData.Access().LetterSpacing = krys::move(value);

      SynchronizeLetterSpacingWithFontCascade();
    }
  }

  void ComputedStyle::SetWordSpacingFromAnimation(computed::WordSpacing value) noexcept
  {
    if (value != FontsInheritedData().FontData->WordSpacing)
    {
      MutableFontsInheritedData().FontData.Access().WordSpacing = krys::move(value);

      SynchronizeWordSpacingWithFontCascade();
    }
  }

  void ComputedStyle::SynchronizeLetterSpacingWithFontCascade() noexcept
  {
    auto &fontCascade = MutableFontCascadeWithoutUpdate();
    auto fontSize = fontCascade.Size();

    auto newLetterSpacing =
      css::ToUsed<float>(FontsInheritedData().FontData->LetterSpacing, fontSize, UsedZoomForLength());

    if (newLetterSpacing != fontCascade.LetterSpacing())
    {
      fontCascade.SetLetterSpacing(newLetterSpacing);

      auto oldFontDescription = GetFontDescription();

      bool oldShouldDisableLigatures = oldFontDescription.DisableLigaturesForSpacing;
      bool newShouldDisableLigatures = newLetterSpacing != 0;

      // Switching letter-spacing between zero and non-zero requires updating to enable/disable ligatures.
      if (oldShouldDisableLigatures != newShouldDisableLigatures)
      {
        auto newFontDescription = oldFontDescription;
        newFontDescription.DisableLigaturesForSpacing = newShouldDisableLigatures;
        SetFontDescription(krys::move(newFontDescription));
      }
    }
  }

  void ComputedStyle::SynchronizeLetterSpacingWithFontCascadeWithoutUpdate() noexcept
  {
    auto &fontCascade = MutableFontCascadeWithoutUpdate();
    auto fontSize = fontCascade.Size();

    auto newLetterSpacing =
      css::ToUsed<float>(FontsInheritedData().FontData->LetterSpacing, fontSize, UsedZoomForLength());

    if (newLetterSpacing != fontCascade.LetterSpacing())
    {
      fontCascade.SetLetterSpacing(newLetterSpacing);

      auto oldFontDescription = GetFontDescription();

      bool oldShouldDisableLigatures = oldFontDescription.DisableLigaturesForSpacing;
      bool newShouldDisableLigatures = newLetterSpacing != 0;

      // Switching letter-spacing between zero and non-zero requires updating to enable/disable ligatures.
      if (oldShouldDisableLigatures != newShouldDisableLigatures)
      {
        auto newFontDescription = oldFontDescription;
        newFontDescription.DisableLigaturesForSpacing = newShouldDisableLigatures;
        std::ignore = SetFontDescriptionWithoutUpdate(krys::move(newFontDescription));
      }
    }
  }

  void ComputedStyle::SynchronizeWordSpacingWithFontCascade() noexcept
  {
    auto &fontCascade = MutableFontCascadeWithoutUpdate();
    auto fontSize = fontCascade.Size();

    auto newWordSpacing =
      css::ToUsed<float>(FontsInheritedData().FontData->WordSpacing, fontSize, UsedZoomForLength());

    if (newWordSpacing != fontCascade.WordSpacing())
    {
      fontCascade.SetWordSpacing(newWordSpacing);
    }
  }

  void ComputedStyle::SynchronizeWordSpacingWithFontCascadeWithoutUpdate() noexcept
  {
    SynchronizeWordSpacingWithFontCascade();
  }

  // MARK: - Other property accessors

  const computed::Counters &ComputedStyle::GetCounters() const noexcept
  {
    return ListsNonInheritedData().Counters;
  }

  bool ComputedStyle::operator==(const ComputedStyle &other) const noexcept
  {
    return _inheritedData == other._inheritedData && _inheritedFlags == other._inheritedFlags
           && _nonInheritedData == other._nonInheritedData && _nonInheritedFlags == other._nonInheritedFlags
           && _color == other._color;
  }

  void ComputedStyle::CopyNonInheritedFrom(const ComputedStyle &other) noexcept
  {
    _nonInheritedData = other._nonInheritedData;
    _nonInheritedFlags.CopyNonInheritedFrom(other._nonInheritedFlags);
  }

  bool ComputedStyle::NonInheritedEqual(const ComputedStyle &other) const noexcept
  {
    return _nonInheritedData == other._nonInheritedData && _nonInheritedFlags == other._nonInheritedFlags;
  }

  bool ComputedStyle::InheritedEqualFastPath(const ComputedStyle &other) const noexcept
  {
    return _inheritedFlags.Visibility == other._inheritedFlags.Visibility
           && _inheritedFlags.HasExplicitlySetColor == other._inheritedFlags.HasExplicitlySetColor
           && _color == other._color;
  }

  bool ComputedStyle::InheritedEqual(const ComputedStyle &other) const noexcept
  {
    return _inheritedData == other._inheritedData;
  }

  const Colour &ComputedStyle::Color() const noexcept
  {
    return _color;
  }

  computed::LineWidth ComputedStyle::OutlineWidth() const noexcept
  {
    const auto &ui = UINonInheritedData();
    if (ui.OutlineStyle == computed::OutlineStyle::None)
    {
      return 0_css_px;
    }
    if (ui.OutlineStyle == computed::OutlineStyle::Auto)
    {
      return computed::LineWidth {
        std::max(ui.OutlineWidth.Value.UnresolvedValue(), RenderTheme::PlatformFocusRingWidth())};
    }
    return ui.OutlineWidth;
  }

  computed::Length<> ComputedStyle::OutlineOffset() const noexcept
  {
    const auto &ui = UINonInheritedData();
    if (ui.OutlineStyle == computed::OutlineStyle::Auto)
    {
      return computed::Length<> {
        ui.OutlineOffset.UnresolvedValue()
        + RenderTheme::PlatformFocusRingOffset(ui.OutlineWidth.Value.UnresolvedValue())};
    }
    return ui.OutlineOffset;
  }
}
