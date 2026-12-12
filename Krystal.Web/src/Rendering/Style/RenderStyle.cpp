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
#include "Krystal.Web/Css/Contain/Used/Contain.hpp"
#include "Krystal.Web/Css/CSS2/Used/Clear.hpp"
#include "Krystal.Web/Css/CSS2/Used/Float.hpp"
#include "Krystal.Web/Css/FillStroke/Computed/FillStrokeQueries.hpp"
#include "Krystal.Web/Css/FillStroke/Used/Stroke.hpp"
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
        if (css::computed::HasPositiveStrokeWidth(*this))
        {
          // Prefer stroke color if possible but not if it's fully transparent.
          auto strokeColor = ColorResolvingCurrentColor(css::used::StrokeColorProperty(*this));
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
}
