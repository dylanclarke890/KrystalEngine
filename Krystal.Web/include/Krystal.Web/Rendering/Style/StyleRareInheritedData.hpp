/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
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

#pragma once

#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/Css/Break/Computed/Orphans.hpp"
#include "Krystal.Web/Css/Break/Computed/Widows.hpp"
#include "Krystal.Web/Css/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/ColorHDR/Computed/DynamicRangeLimit.hpp"
#include "Krystal.Web/Css/Content/Computed/Quotes.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/FillStroke/Computed/StrokeMiterlimit.hpp"
#include "Krystal.Web/Css/FillStroke/Computed/StrokeWidth.hpp"
#include "Krystal.Web/Css/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/Css/Images/Computed/ImageOrNone.hpp"
#include "Krystal.Web/Css/Inline/Computed/LineFitEdge.hpp"
#include "Krystal.Web/Css/Inline/Computed/TextBoxEdge.hpp"
#include "Krystal.Web/Css/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/Css/MathML/Computed/MathDepth.hpp"
#include "Krystal.Web/Css/Overflow/Computed/BlockEllipsis.hpp"
#include "Krystal.Web/Css/PointerEvents/Computed/TouchAction.hpp"
#include "Krystal.Web/Css/Scrollbars/Computed/ScrollbarColor.hpp"
#include "Krystal.Web/Css/Speech/Computed/SpeakAs.hpp"
#include "Krystal.Web/Css/SVG/Computed/SVGPaintOrder.hpp"
#include "Krystal.Web/Css/Text/Computed/HangingPunctuation.hpp"
#include "Krystal.Web/Css/Text/Computed/HyphenateCharacter.hpp"
#include "Krystal.Web/Css/Text/Computed/HyphenateLimitChars.hpp"
#include "Krystal.Web/Css/Text/Computed/HyphenateLimitLines.hpp"
#include "Krystal.Web/Css/Text/Computed/TabSize.hpp"
#include "Krystal.Web/Css/Text/Computed/TextAlignLast.hpp"
#include "Krystal.Web/Css/Text/Computed/TextIndent.hpp"
#include "Krystal.Web/Css/TextDecoration/Computed/TextEmphasisPosition.hpp"
#include "Krystal.Web/Css/TextDecoration/Computed/TextEmphasisStyle.hpp"
#include "Krystal.Web/Css/TextDecoration/Computed/TextShadow.hpp"
#include "Krystal.Web/Css/TextDecoration/Computed/TextUnderlineOffset.hpp"
#include "Krystal.Web/Css/TextDecoration/Computed/TextUnderlinePosition.hpp"
#include "Krystal.Web/Css/UI/Computed/AccentColor.hpp"
#include "Krystal.Web/Css/UI/Computed/Cursor.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include "Krystal.Web/Rendering/Style/StyleCustomPropertyData.hpp"

#include "Krystal.Web/Css/ColorAdjust/Computed/ColorScheme.hpp"
#include "Krystal.Web/Rendering/Style/LineBoxSizing.hpp"

namespace krys::web
{
  class StyleImage;

  // This struct is for rarely used inherited CSS3, CSS2 and non-standard properties.
  // By grouping them together, we save space, and only allocate this object when someone
  // actually uses one of these properties.
  class StyleRareInheritedData : public RefCounted<StyleRareInheritedData>
  {
  public:
    KRYS_NODISCARD static Ref<StyleRareInheritedData> Create() noexcept
    {
      return AdoptRef(*new StyleRareInheritedData);
    }

    KRYS_NODISCARD Ref<StyleRareInheritedData> Copy() const noexcept;

    ~StyleRareInheritedData() noexcept;

    bool operator==(const StyleRareInheritedData &) const noexcept;

    float UsedZoom;
    float DeviceScaleFactor {1.0f};

    css::computed::Color TextEmphasisColor;
    css::computed::Color CaretColor;

    css::computed::AccentColor AccentColor;

    css::computed::ScrollbarColor ScrollbarColor;

    css::computed::TextEmphasisStyle TextEmphasisStyle;

    css::computed::Quotes Quotes;

    css::computed::Color StrokeColor;

    css::computed::ColorScheme ColorScheme;

    css::computed::Cursor::ImagesType CursorImages;

    css::computed::ListStyleType ListStyleType;
    css::computed::BlockEllipsis BlockEllipsis;

    css::computed::TextIndent TextIndent;

    css::computed::ImageOrNone ListStyleImage;
    css::computed::DynamicRangeLimit DynamicRangeLimit;
    css::computed::TextShadows TextShadow;
    css::computed::HyphenateCharacter HyphenateCharacter;
    DataRef<style::CustomPropertyData> CustomProperties;
    EnumSet<EventListenerRegionType> EventListenerRegionTypes;
    css::computed::StrokeWidth StrokeWidth;
    css::computed::TextUnderlineOffset TextUnderlineOffset;
    css::computed::TabSize TabSize;

    css::computed::StrokeMiterlimit StrokeMiterLimit;

    css::computed::MathDepth MathDepth;

    css::computed::TextBoxEdge TextBoxEdge;
    css::computed::LineFitEdge LineFitEdge;

    css::computed::Widows Widows;
    css::computed::Orphans Orphans;
    css::computed::HyphenateLimitChars HyphenateLimitChars;
    css::computed::HyphenateLimitLines HyphenateLimitLines;

    css::computed::TouchAction UsedTouchAction;

    unsigned TextSecurity : 2;
    unsigned UserModify : 2 {static_cast<unsigned>(css::computed::UserModify::ReadOnly)};
    unsigned WordBreak : 3;
    unsigned OverflowWrap : 2;
    unsigned LineBreak : 3 {static_cast<unsigned>(css::computed::LineBreak::Auto)};
    unsigned UserSelect : 2;
    unsigned SpeakAs : 4;
    unsigned Hyphens : 2 {static_cast<unsigned>(css::computed::Hyphens::Manual)};
    unsigned TextCombine : 1;
    unsigned TextEmphasisPosition : 4;
    unsigned TextUnderlinePosition : 4;
    unsigned LineBoxSizing : EnumBitWidth<web::LineBoxSizing>;
    unsigned ImageOrientation : 1;
    unsigned ImageRendering : 3;
    unsigned TextAlignLast : 3;
    unsigned TextJustify : 2;
    unsigned TextDecorationSkipInk : 2;
    unsigned MathShift : 1;
    unsigned MathStyle : 1;
    unsigned RubyPosition : 2;
    unsigned RubyAlign : 2;
    unsigned RubyOverhang : 1;
    unsigned HangingPunctuation : 4;
    unsigned PaintOrder : 3;
    unsigned CapStyle : 2;
    unsigned JoinStyle : 2;
    unsigned HasExplicitlySetStrokeWidth : 1 {false};
    unsigned HasExplicitlySetStrokeColor : 1 {false};
    unsigned HasAutoCaretColor : 1 {true};
    unsigned EffectiveInert : 1 {false};
    unsigned EffectivelyTransparent : 1 {false};
    unsigned IsInSubtreeWithBlendMode : 1 {false};
    unsigned IsForceHidden : 1 {false};
    unsigned UsedContentVisibility : 2 {static_cast<unsigned>(css::computed::ContentVisibility::Visible)};
    unsigned AutoRevealsWhenFound : 1 {false};
    unsigned InsideSubmitButton : 1 {false};
    unsigned EvaluationTimeZoomEnabled : 1 {false};

  private:
    StyleRareInheritedData() noexcept;

    StyleRareInheritedData(const StyleRareInheritedData &) noexcept;
  };
}
