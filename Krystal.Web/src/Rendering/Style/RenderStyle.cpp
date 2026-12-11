/*
 * Copyright (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2004-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2011 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"
#include "Krystal.Colour/ColourBlending.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/Animation/Timelines/ScrollAxis.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+ConstructionInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/SVGRenderStyle.hpp"
#include "Krystal.Web/Css/Color/Specified/KeywordColor.hpp"
#include "Krystal.Web/Css/CSS2/Computed/Clear.hpp"
#include "Krystal.Web/Css/CSS2/Computed/Float.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/Css/Resolution/StyleResolver.hpp"
#include "Krystal.Web/Css/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/Css/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Css/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Rendering/MotionPath.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleSelfAlignmentData.hpp"
#include "Krystal.Web/Rendering/TransformOperationData.hpp"
#include <algorithm>

namespace krys::web
{
  RenderStyle::RenderStyle(RenderStyle &&) noexcept = default;

  RenderStyle &RenderStyle::operator=(RenderStyle &&) noexcept = default;

  RenderStyle::RenderStyle(CreateDefaultStyleTag tag) noexcept : css::ComputedStyle {tag}
  {
  }

  RenderStyle::RenderStyle(const RenderStyle &other, CloneTag tag) noexcept : css::ComputedStyle {other, tag}
  {
  }

  RenderStyle::RenderStyle(RenderStyle &a, RenderStyle &&b) noexcept : css::ComputedStyle {a, krys::move(b)}
  {
  }

  RenderStyle &RenderStyle::DefaultStyleSingleton() noexcept
  {
    static NeverDestroyed<RenderStyle> style {CreateDefaultStyle};
    return *style;
  }

  RenderStyle RenderStyle::Create() noexcept
  {
    return Clone(DefaultStyleSingleton());
  }

  UniquePtr<RenderStyle> RenderStyle::CreatePtr() noexcept
  {
    return ClonePtr(DefaultStyleSingleton());
  }

  UniquePtr<RenderStyle>
    RenderStyle::CreatePtrWithRegisteredInitialValues(const css::CustomPropertyRegistry &registry) noexcept
  {
    return ClonePtr(registry.InitialValuePrototypeStyle());
  }

  RenderStyle RenderStyle::Clone(const RenderStyle &style) noexcept
  {
    return RenderStyle(style, CloneTag::Clone);
  }

  RenderStyle RenderStyle::CloneIncludingPseudoElements(const RenderStyle &style) noexcept
  {
    auto newStyle = RenderStyle(style, CloneTag::Clone);
    newStyle.CopyPseudoElementsFrom(style);
    return newStyle;
  }

  UniquePtr<RenderStyle> RenderStyle::ClonePtr(const RenderStyle &style) noexcept
  {
    return CreateUnique<RenderStyle>(style, CloneTag::Clone);
  }

  RenderStyle RenderStyle::CreateAnonymousStyleWithDisplay(const RenderStyle &parentStyle,
                                                           css::computed::Display display) noexcept
  {
    auto newStyle = Create();
    newStyle.InheritFrom(parentStyle);
    newStyle.InheritUnicodeBidiFrom(parentStyle);
    newStyle.SetDisplay(display);
    return newStyle;
  }

  RenderStyle RenderStyle::CreateStyleInheritingFromPseudoStyle(const RenderStyle &pseudoStyle) noexcept
  {
    krys_debug_assert(pseudoStyle.GetPseudoElementType() == css::PseudoElementType::Before
                      || pseudoStyle.GetPseudoElementType() == css::PseudoElementType::After);

    auto style = Create();
    style.InheritFrom(pseudoStyle);
    return style;
  }

  RenderStyle RenderStyle::Replace(RenderStyle &&newStyle) noexcept
  {
    return RenderStyle {*this, krys::move(newStyle)};
  }

  void RenderStyle::CopyPseudoElementsFrom(const RenderStyle &other) noexcept
  {
    if (!other._cachedPseudoStyles)
    {
      return;
    }

    for (auto &[key, pseudoElementStyle] : other._cachedPseudoStyles->Styles)
    {
      if (!pseudoElementStyle)
      {
        krys_debug_assert_msg(false, "Unreachable");
        continue;
      }
      AddCachedPseudoStyle(CreateUnique<RenderStyle>(CloneIncludingPseudoElements(*pseudoElementStyle)));
    }
  }

  // MARK: - Specific style change queries

  bool RenderStyle::ScrollAnchoringSuppressionStyleDidChange(const RenderStyle *other) const noexcept
  {
    // https://drafts.csswg.org/css-scroll-anchoring/#suppression-triggers
    // Determine if there are any style changes that should result in an scroll anchoring suppression
    if (!other)
    {
      return false;
    }

    if (_nonInheritedData->BoxData.get() != other->_nonInheritedData->BoxData.get())
    {
      if (_nonInheritedData->BoxData->Width != other->_nonInheritedData->BoxData->Width
          || _nonInheritedData->BoxData->MinWidth != other->_nonInheritedData->BoxData->MinWidth
          || _nonInheritedData->BoxData->MaxWidth != other->_nonInheritedData->BoxData->MaxWidth
          || _nonInheritedData->BoxData->Height != other->_nonInheritedData->BoxData->Height
          || _nonInheritedData->BoxData->MinHeight != other->_nonInheritedData->BoxData->MinHeight
          || _nonInheritedData->BoxData->MaxHeight != other->_nonInheritedData->BoxData->MaxHeight)
      {
        return true;
      }
    }

    if (OverflowAnchor() != other->OverflowAnchor() && OverflowAnchor() == OverflowAnchor::None)
    {
      return true;
    }

    if (Position() != other->Position())
    {
      return true;
    }

    if (_nonInheritedData->SurroundData.get() && other->_nonInheritedData->SurroundData.get()
        && _nonInheritedData->SurroundData != other->_nonInheritedData->SurroundData)
    {
      if (_nonInheritedData->SurroundData->Margin != other->_nonInheritedData->SurroundData->Margin)
      {
        return true;
      }

      if (_nonInheritedData->SurroundData->Padding != other->_nonInheritedData->SurroundData->Padding)
      {
        return true;
      }
    }

    if (Position() != css::computed::PositionType::Static)
    {
      if (_nonInheritedData->SurroundData->Inset != other->_nonInheritedData->SurroundData->Inset)
      {
        return true;
      }
    }

    if (HasTransformRelatedProperty() != other->HasTransformRelatedProperty()
        || Transform() != other->Transform())
    {
      return true;
    }

    return false;
  }

  bool RenderStyle::OutOfFlowPositionStyleDidChange(const RenderStyle *other) const noexcept
  {
    // https://drafts.csswg.org/css-scroll-anchoring/#suppression-triggers
    // Determine if there is a style change that causes an element to become or stop
    // being absolutely or fixed positioned
    return other && HasOutOfFlowPosition() != other->HasOutOfFlowPosition();
  }

  // MARK: - Color

  const css::computed::Color &
    RenderStyle::UnresolvedColorForProperty(css::PropertyId colorProperty) const noexcept
  {
    switch (colorProperty)
    {
      case css::PropertyId::AccentColor:       return AccentColor().ColorOrCurrentColor();
      case css::PropertyId::BackgroundColor:   return BackgroundColor();
      case css::PropertyId::BorderBottomColor: return BorderBottomColor();
      case css::PropertyId::BorderLeftColor:   return BorderLeftColor();
      case css::PropertyId::BorderRightColor:  return BorderRightColor();
      case css::PropertyId::BorderTopColor:    return BorderTopColor();
      case css::PropertyId::Fill:              return Fill().ColorDisregardingType();
      case css::PropertyId::FloodColor:        return FloodColor();
      case css::PropertyId::LightingColor:     return LightingColor();
      case css::PropertyId::OutlineColor:      return OutlineColor();
      case css::PropertyId::StopColor:         return StopColor();
      case css::PropertyId::Stroke:            return Stroke().ColorDisregardingType();
      case css::PropertyId::StrokeColor:       return StrokeColor();
      case css::PropertyId::BorderBlockEndColor:
      case css::PropertyId::BorderBlockStartColor:
      case css::PropertyId::BorderInlineEndColor:
      case css::PropertyId::BorderInlineStartColor:
        return UnresolvedColorForProperty(
          css::ResolveDirectionAwareProperty(colorProperty, GetWritingMode()));
      case css::PropertyId::ColumnRuleColor:     return ColumnRuleColor();
      case css::PropertyId::TextEmphasisColor:   return TextEmphasisColor();
      case css::PropertyId::TextDecorationColor: return TextDecorationColor();
      case css::PropertyId::CaretColor:          return CaretColor().ColorOrCurrentColor();
      default:                                   krys_debug_assert_msg(false, "Unreachable"); break;
    }

    static NeverDestroyed<css::computed::Color> defaultColor {};
    return defaultColor;
  }

  Colour RenderStyle::ColorResolvingCurrentColor(css::PropertyId colorProperty) const noexcept
  {
    if (colorProperty == css::PropertyId::Color)
    {
      return Color();
    }

    auto &result = UnresolvedColorForProperty(colorProperty);
    if (result.IsCurrentColor())
    {
      if (colorProperty == css::PropertyId::TextDecorationColor)
      {
        if (HasPositiveStrokeWidth())
        {
          // Prefer stroke color if possible but not if it's fully transparent.
          auto strokeColor = ColorResolvingCurrentColor(UsedStrokeColorProperty());
          if (strokeColor.IsVisible())
          {
            return strokeColor;
          }
        }
      }

      return Color();
    }

    return ColorResolvingCurrentColor(result);
  }

  Colour RenderStyle::ColorResolvingCurrentColor(const css::computed::Color &color) const noexcept
  {
    return color.ResolveColor(Color());
  }

  // MARK: - Used Values

  float RenderStyle::OutlineSize() const noexcept
  {
    return std::max(0.0f, css::Evaluate<float>(OutlineWidth(), UsedZoomForLength())
                            + css::Evaluate<float>(OutlineOffset(), UsedZoomForLength()));
  }

  CSSOMString RenderStyle::AltFromContent() const noexcept
  {
    if (auto *contentData = Content().TryData())
    {
      return contentData->AltText.value_or(CSSOMString {});
    }
    return {};
  }

  const CSSOMStringAtom &RenderStyle::HyphenString() const noexcept
  {
    krys_debug_assert(Hyphens() != css::computed::Hyphens::None);

    return krys::SwitchOn(
      HyphenateCharacter(),
      [&](const css::keywords::Auto &) -> const CSSOMStringAtom &
      {
        // U+2010 HYPHEN when the primary font has a glyph for it, as Chrome and WebKit hyphenate; otherwise
        // the hyphen-minus.
        // FIXME: This should depend on locale.
        static const NeverDestroyed<const CSSOMStringAtom> hyphenMinusString {u8"-"};
        static const NeverDestroyed<const CSSOMStringAtom> hyphenString {u8"\u2010"};
        return GetFontCascade().PrimaryFont()->GlyphForCharacter(U'\u2010') ? *hyphenString
                                                                            : *hyphenMinusString;
      },
      [](const CSSOMStringAtom &string) -> const CSSOMStringAtom & { return string; });
  }

  float RenderStyle::UsedStrokeWidth(const SizeI &viewportSize) const noexcept
  {
    // Use the stroke-width and stroke-color value combination only if stroke-color has been explicitly
    // specified. Since there will be no visible stroke when stroke-color is not specified (transparent by
    // default), we fall back to the legacy text stroke combination in that case, whose initial width is 0.
    if (!HasExplicitlySetStrokeColor())
    {
      return 0;
    }

    return krys::SwitchOn(
      StrokeWidth(), [&](const css::computed::StrokeWidth::Fixed &fixedStrokeWidth) -> float
      { return css::Evaluate<float>(fixedStrokeWidth, UsedZoomForLength()); },
      [&](const css::computed::StrokeWidth::Percentage &percentageStrokeWidth) -> float
      {
        // According to the spec, https://drafts.csswg.org/fill-stroke-3/#stroke-width, the percentage is relative to
        // the scaled viewport size. The scaled viewport size is the geometric mean of the viewport width and
        // height.
        return percentageStrokeWidth.Value * (viewportSize.Width() + viewportSize.Height()) / 200.0f;
      },
      [&](const css::computed::StrokeWidth::Calc &calcStrokeWidth) -> float
      {
        // FIXME: It is almost certainly wrong that calc and percentage are being handled differently -
        // https://bugs.webkit.org/show_bug.cgi?id=296482
        return css::Evaluate<float>(calcStrokeWidth, static_cast<float>(viewportSize.Width()),
                                    UsedZoomForLength());
      });
  }

  Colour RenderStyle::UsedStrokeColor() const noexcept
  {
    return ColorResolvingCurrentColor(UsedStrokeColorProperty());
  }

  css::PropertyId RenderStyle::UsedStrokeColorProperty() const noexcept
  {
    // The legacy text stroke colour's initial value is `currentcolor`.
    return HasExplicitlySetStrokeColor() ? css::PropertyId::StrokeColor : css::PropertyId::Color;
  }

  css::computed::Contain RenderStyle::UsedContain() const noexcept
  {
    return css::computed::UsedContain(Contain(), ContainerType());
  }

  css::computed::UserSelect RenderStyle::UsedUserSelect() const noexcept
  {
    if (EffectiveInert())
    {
      return css::computed::UserSelect::None;
    }

    auto value = UserSelect();
    if (UserModify() != css::computed::UserModify::ReadOnly && UserDrag() != css::computed::UserDrag::Element)
    {
      return value == css::computed::UserSelect::None ? css::computed::UserSelect::Text : value;
    }

    return value;
  }

  Colour RenderStyle::UsedScrollbarThumbColor() const noexcept
  {
    return krys::SwitchOn(
      ScrollbarColor(), [&](const css::keywords::Auto &) -> Colour { return {}; },
      [&](const auto &parts) -> Colour { return ColorResolvingCurrentColor(parts.Thumb); });
  }

  Colour RenderStyle::UsedScrollbarTrackColor() const noexcept
  {
    return krys::SwitchOn(
      ScrollbarColor(), [&](const css::keywords::Auto &) -> Colour { return {}; },
      [&](const auto &parts) -> Colour { return ColorResolvingCurrentColor(parts.Track); });
  }

  Maybe<ScrollbarColor> RenderStyle::UsedScrollbarColor() const noexcept
  {
    return krys::SwitchOn(
      ScrollbarColor(), [](const css::keywords::Auto &) -> Maybe<web::ScrollbarColor> { return null; },
      [&](const auto &parts) -> Maybe<web::ScrollbarColor>
      {
        return web::ScrollbarColor {.ThumbColor = ColorResolvingCurrentColor(parts.Thumb),
                                    .TrackColor = ColorResolvingCurrentColor(parts.Track)};
      });
  }

  Colour RenderStyle::UsedAccentColor(css::ColorOptions styleColorOptions) const noexcept
  {
    return krys::SwitchOn(
      AccentColor(), [](const css::keywords::Auto &) -> Colour { return {}; },
      [&](const css::computed::Color &color) -> Colour
      {
        auto resolvedAccentColor = ColorResolvingCurrentColor(color);

        if (!resolvedAccentColor.IsOpaque())
        {
          auto computedCanvasColor =
            css::specified::ColorFromKeyword(css::ValueId::Canvas, styleColorOptions);
          resolvedAccentColor = BlendSourceOver(computedCanvasColor, resolvedAccentColor);
        }

        return resolvedAccentColor;
      });
  }

  // MARK: - Derived Values

  template <typename OutsetValue>
  KRYS_NODISCARD static LayoutUnit ComputeOutset(const OutsetValue &outsetValue, LayoutUnit borderWidth,
                                                 css::ZoomFactor zoom) noexcept
  {
    return krys::SwitchOn(
      outsetValue,
      [&](const typename OutsetValue::Number &number) { return LayoutUnit(number.Value * borderWidth); },
      [&](const typename OutsetValue::Length &length) { return LayoutUnit(length.ResolveZoom(zoom)); });
  }

  LayoutBoxExtent RenderStyle::ImageOutsets(const css::computed::BorderImage &image) const noexcept
  {
    return {
      ComputeOutset(image.Outset.Values->Top(),
                    css::Evaluate<LayoutUnit>(BorderTopWidth(), UsedZoomForLength()), UsedZoomForLength()),
      ComputeOutset(image.Outset.Values->Right(),
                    css::Evaluate<LayoutUnit>(BorderRightWidth(), UsedZoomForLength()), UsedZoomForLength()),
      ComputeOutset(image.Outset.Values->Bottom(),
                    css::Evaluate<LayoutUnit>(BorderBottomWidth(), UsedZoomForLength()), UsedZoomForLength()),
      ComputeOutset(image.Outset.Values->Left(),
                    css::Evaluate<LayoutUnit>(BorderLeftWidth(), UsedZoomForLength()), UsedZoomForLength()),
    };
  }

  LayoutBoxExtent RenderStyle::ImageOutsets(const css::computed::MaskBorder &image) const noexcept
  {
    return {
      ComputeOutset(image.Outset.Values->Top(),
                    css::Evaluate<LayoutUnit>(BorderTopWidth(), UsedZoomForLength()), UsedZoomForLength()),
      ComputeOutset(image.Outset.Values->Right(),
                    css::Evaluate<LayoutUnit>(BorderRightWidth(), UsedZoomForLength()), UsedZoomForLength()),
      ComputeOutset(image.Outset.Values->Bottom(),
                    css::Evaluate<LayoutUnit>(BorderBottomWidth(), UsedZoomForLength()), UsedZoomForLength()),
      ComputeOutset(image.Outset.Values->Left(),
                    css::Evaluate<LayoutUnit>(BorderLeftWidth(), UsedZoomForLength()), UsedZoomForLength()),
    };
  }

  LayoutBoxExtent RenderStyle::BorderImageOutsets() const noexcept
  {
    return ImageOutsets(BorderImage());
  }

  LayoutBoxExtent RenderStyle::MaskBorderOutsets() const noexcept
  {
    return ImageOutsets(MaskBorder());
  }

  // MARK: - Logical

  const css::computed::BorderSide &RenderStyle::BorderBefore(const WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::TopToBottom: return BorderTop();
      case FlowDirection::BottomToTop: return BorderBottom();
      case FlowDirection::LeftToRight: return BorderLeft();
      case FlowDirection::RightToLeft: return BorderRight();
    }
    krys_debug_assert_msg(false, "Unreachable");
    return BorderTop();
  }

  const css::computed::BorderSide &RenderStyle::BorderAfter(const WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::TopToBottom: return BorderBottom();
      case FlowDirection::BottomToTop: return BorderTop();
      case FlowDirection::LeftToRight: return BorderRight();
      case FlowDirection::RightToLeft: return BorderLeft();
    }
    krys_debug_assert_msg(false, "Unreachable");
    return BorderBottom();
  }

  const css::computed::BorderSide &RenderStyle::BorderStart(const WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? BorderLeft() : BorderRight();
    }
    return writingMode.IsInlineTopToBottom() ? BorderTop() : BorderBottom();
  }

  const css::computed::BorderSide &RenderStyle::BorderEnd(const WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? BorderRight() : BorderLeft();
    }
    return writingMode.IsInlineTopToBottom() ? BorderBottom() : BorderTop();
  }

  css::computed::UsedClear RenderStyle::GetUsedClear(const RenderElement &renderer) noexcept
  {
    auto computedClear = renderer.Style().Clear();
    auto writingMode = renderer.ContainingBlock()->Style().GetWritingMode();
    switch (computedClear)
    {
      case css::computed::Clear::None: return css::computed::UsedClear::None;
      case css::computed::Clear::Both: return css::computed::UsedClear::Both;
      case css::computed::Clear::Left:
        return writingMode.IsLogicalLeftLineLeft() ? css::computed::UsedClear::Left
                                                   : css::computed::UsedClear::Right;
      case css::computed::Clear::Right:
        return writingMode.IsLogicalLeftLineLeft() ? css::computed::UsedClear::Right
                                                   : css::computed::UsedClear::Left;
      case css::computed::Clear::InlineStart:
        return writingMode.IsLogicalLeftInlineStart() ? css::computed::UsedClear::Left
                                                      : css::computed::UsedClear::Right;
      case css::computed::Clear::InlineEnd:
        return writingMode.IsLogicalLeftInlineStart() ? css::computed::UsedClear::Right
                                                      : css::computed::UsedClear::Left;
    }

    krys_unreachable();
  }

  css::computed::UsedFloat RenderStyle::GetUsedFloat(const RenderElement &renderer) noexcept
  {
    auto computedFloat = renderer.Style().Floating();
    auto writingMode = renderer.ContainingBlock()->Style().GetWritingMode();
    switch (computedFloat)
    {
      case css::computed::Float::None: return css::computed::UsedFloat::None;
      case css::computed::Float::Left:
        return writingMode.IsLogicalLeftLineLeft() ? css::computed::UsedFloat::Left
                                                   : css::computed::UsedFloat::Right;
      case css::computed::Float::Right:
        return writingMode.IsLogicalLeftLineLeft() ? css::computed::UsedFloat::Right
                                                   : css::computed::UsedFloat::Left;
      case css::computed::Float::InlineStart:
        return writingMode.IsLogicalLeftInlineStart() ? css::computed::UsedFloat::Left
                                                      : css::computed::UsedFloat::Right;
      case css::computed::Float::InlineEnd:
        return writingMode.IsLogicalLeftInlineStart() ? css::computed::UsedFloat::Right
                                                      : css::computed::UsedFloat::Left;
    }

    krys_unreachable();
  }
}
