/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
 * Copyright (C) 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys
{
  class TextStream;
}

namespace krys::web::css
{
  enum class BreakBetween : uint8;
  enum class ImageRendering : uint8;
  enum class TransformBox : uint8;

  TextStream &operator<<(TextStream &ts, ImageRendering imageRendering) noexcept;

  namespace computed
  {
    using BreakBetween = css::BreakBetween;
    using ImageRendering = css::ImageRendering;
    using TransformBox = css::TransformBox;
  }
}

namespace krys::web
{
  /// @brief The pseudo-elements that have their own style (those not backed by an element).
  enum class PseudoElementType : uint8
  {
    FirstLine,
    FirstLetter,
    GrammarError,
    Highlight,
    Marker,
    Before,
    After,
    Selection,
    Backdrop,
    SpellingError,
    TargetText,
    Checkmark,
    PickerIcon,

    HighestEnumValue = PickerIcon,
  };

  consteval PseudoElementType MaxEnumValue(PseudoElementType) noexcept
  {
    return PseudoElementType::HighestEnumValue;
  }

  constexpr EnumSet<PseudoElementType> AllPublicPseudoElementTypes {
    PseudoElementType::FirstLine,     PseudoElementType::FirstLetter, PseudoElementType::GrammarError,
    PseudoElementType::Highlight,     PseudoElementType::Marker,      PseudoElementType::Before,
    PseudoElementType::After,         PseudoElementType::Selection,   PseudoElementType::Backdrop,
    PseudoElementType::SpellingError, PseudoElementType::TargetText,  PseudoElementType::Checkmark,
    PseudoElementType::PickerIcon,
  };

  constexpr EnumSet<PseudoElementType> AllPseudoElementTypes = AllPublicPseudoElementTypes;

  KRYS_NODISCARD constexpr Maybe<PseudoElementType>
    ParentPseudoElement(PseudoElementType pseudoElementType) noexcept
  {
    switch (pseudoElementType)
    {
      case PseudoElementType::FirstLetter: return PseudoElementType::FirstLine;
      default:                             return null;
    }
  }

  enum class BorderPrecedence : uint8
  {
    Off,
    Table,
    ColumnGroup,
    Column,
    RowGroup,
    Row,
    Cell,
  };

  enum class UsedFloat : uint8
  {
    None = 1 << 0,
    Left = 1 << 1,
    Right = 1 << 2,
  };

  enum class UsedClear : uint8
  {
    None,
    Left,
    Right,
    Both,
  };

  constexpr uint32 FillBoxBitWidth = 3;

  enum class FillRepeat : uint8
  {
    Repeat,
    NoRepeat,
    Round,
    Space,
  };

  consteval auto EnumKeywords(FillRepeat) noexcept
  {
    return css::KeywordTable<FillRepeat>({
      {FillRepeat::Repeat, css::ValueId::Repeat},
      {FillRepeat::NoRepeat, css::ValueId::NoRepeat},
      {FillRepeat::Round, css::ValueId::Round},
      {FillRepeat::Space, css::ValueId::Space},
    });
  }

  // CSS3 Background Values
  enum class FillSizeType : uint8
  {
    Contain,
    Cover,
    Size,
    None,
  };

  // CSS3 <position>
  enum class Edge : uint8
  {
    Top,
    Right,
    Bottom,
    Left,
  };

  consteval auto EnumKeywords(Edge) noexcept
  {
    return css::KeywordTable<Edge>({
      {Edge::Top, css::ValueId::Top},
      {Edge::Right, css::ValueId::Right},
      {Edge::Bottom, css::ValueId::Bottom},
      {Edge::Left, css::ValueId::Left},
    });
  }

  enum class ItemPosition : uint8
  {
    Legacy,
    Auto,
    Normal,
    Stretch,
    Baseline,
    LastBaseline,
    Center,
    Start,
    End,
    SelfStart,
    SelfEnd,
    FlexStart,
    FlexEnd,
    Left,
    Right,
    AnchorCenter,
  };

  consteval auto EnumKeywords(ItemPosition) noexcept
  {
    return css::KeywordTable<ItemPosition>({
      {ItemPosition::Legacy, css::ValueId::Legacy},
      {ItemPosition::Auto, css::ValueId::Auto},
      {ItemPosition::Normal, css::ValueId::Normal},
      {ItemPosition::Stretch, css::ValueId::Stretch},
      {ItemPosition::Baseline, css::ValueId::Baseline},
      {ItemPosition::LastBaseline, css::ValueId::LastBaseline},
      {ItemPosition::Center, css::ValueId::Center},
      {ItemPosition::Start, css::ValueId::Start},
      {ItemPosition::End, css::ValueId::End},
      {ItemPosition::SelfStart, css::ValueId::SelfStart},
      {ItemPosition::SelfEnd, css::ValueId::SelfEnd},
      {ItemPosition::FlexStart, css::ValueId::FlexStart},
      {ItemPosition::FlexEnd, css::ValueId::FlexEnd},
      {ItemPosition::Left, css::ValueId::Left},
      {ItemPosition::Right, css::ValueId::Right},
      {ItemPosition::AnchorCenter, css::ValueId::AnchorCenter},
    });
  }

  enum class OverflowAlignment : uint8
  {
    Default,
    Unsafe,
    Safe,
  };

  consteval auto EnumKeywords(OverflowAlignment) noexcept
  {
    return css::KeywordTable<OverflowAlignment>({
      {OverflowAlignment::Default, css::ValueId::Default},
      {OverflowAlignment::Unsafe, css::ValueId::Unsafe},
      {OverflowAlignment::Safe, css::ValueId::Safe},
    });
  }

  enum class ItemPositionType : bool
  {
    NonLegacy,
    Legacy,
  };

  enum class ContentPosition : uint8
  {
    Normal,
    Baseline,
    LastBaseline,
    Center,
    Start,
    End,
    FlexStart,
    FlexEnd,
    Left,
    Right,
  };

  consteval auto EnumKeywords(ContentPosition) noexcept
  {
    return css::KeywordTable<ContentPosition>({
      {ContentPosition::Normal, css::ValueId::Normal},
      {ContentPosition::Baseline, css::ValueId::Baseline},
      {ContentPosition::LastBaseline, css::ValueId::LastBaseline},
      {ContentPosition::Center, css::ValueId::Center},
      {ContentPosition::Start, css::ValueId::Start},
      {ContentPosition::End, css::ValueId::End},
      {ContentPosition::FlexStart, css::ValueId::FlexStart},
      {ContentPosition::FlexEnd, css::ValueId::FlexEnd},
      {ContentPosition::Left, css::ValueId::Left},
      {ContentPosition::Right, css::ValueId::Right},
    });
  }

  enum class ContentDistribution : uint8
  {
    Default,
    SpaceBetween,
    SpaceAround,
    SpaceEvenly,
    Stretch,
  };

  consteval auto EnumKeywords(ContentDistribution) noexcept
  {
    return css::KeywordTable<ContentDistribution>({
      {ContentDistribution::Default, css::ValueId::Default},
      {ContentDistribution::SpaceBetween, css::ValueId::SpaceBetween},
      {ContentDistribution::SpaceAround, css::ValueId::SpaceAround},
      {ContentDistribution::SpaceEvenly, css::ValueId::SpaceEvenly},
      {ContentDistribution::Stretch, css::ValueId::Stretch},
    });
  }

  enum class QuoteType : uint8
  {
    OpenQuote,
    CloseQuote,
    NoOpenQuote,
    NoCloseQuote,
  };

  consteval auto EnumKeywords(QuoteType) noexcept
  {
    return css::KeywordTable<QuoteType>({
      {QuoteType::OpenQuote, css::ValueId::OpenQuote},
      {QuoteType::CloseQuote, css::ValueId::CloseQuote},
      {QuoteType::NoOpenQuote, css::ValueId::NoOpenQuote},
      {QuoteType::NoCloseQuote, css::ValueId::NoCloseQuote},
    });
  }

  enum class WhiteSpace : uint8
  {
    Normal,
    Pre,
    PreWrap,
    PreLine,
    NoWrap,
    BreakSpaces,
  };

  enum class TextEdgeOver : uint8
  {
    Text,
    Ideographic,
    IdeographicInk,
    Cap,
    Ex,
  };

  consteval auto EnumKeywords(TextEdgeOver) noexcept
  {
    return css::KeywordTable<TextEdgeOver>({
      {TextEdgeOver::Text, css::ValueId::Text},
      {TextEdgeOver::Ideographic, css::ValueId::Ideographic},
      {TextEdgeOver::IdeographicInk, css::ValueId::IdeographicInk},
      {TextEdgeOver::Cap, css::ValueId::Cap},
      {TextEdgeOver::Ex, css::ValueId::Ex},
    });
  }

  enum class TextEdgeUnder : uint8
  {
    Text,
    Ideographic,
    IdeographicInk,
    Alphabetic,
  };

  consteval auto EnumKeywords(TextEdgeUnder) noexcept
  {
    return css::KeywordTable<TextEdgeUnder>({
      {TextEdgeUnder::Text, css::ValueId::Text},
      {TextEdgeUnder::Ideographic, css::ValueId::Ideographic},
      {TextEdgeUnder::IdeographicInk, css::ValueId::IdeographicInk},
      {TextEdgeUnder::Alphabetic, css::ValueId::Alphabetic},
    });
  }

  KRYS_NODISCARD bool AlwaysPageBreak(css::computed::BreakBetween) noexcept;

  enum class TextEmphasisFill : bool
  {
    Filled,
    Open,
  };

  consteval auto EnumKeywords(TextEmphasisFill) noexcept
  {
    return css::KeywordTable<TextEmphasisFill>({
      {TextEmphasisFill::Filled, css::ValueId::Filled},
      {TextEmphasisFill::Open, css::ValueId::Open},
    });
  }

  enum class TextEmphasisMark : uint8
  {
    Dot,
    Circle,
    DoubleCircle,
    Triangle,
    Sesame,
  };

  consteval auto EnumKeywords(TextEmphasisMark) noexcept
  {
    return css::KeywordTable<TextEmphasisMark>({
      {TextEmphasisMark::Dot, css::ValueId::Dot},
      {TextEmphasisMark::Circle, css::ValueId::Circle},
      {TextEmphasisMark::DoubleCircle, css::ValueId::DoubleCircle},
      {TextEmphasisMark::Triangle, css::ValueId::Triangle},
      {TextEmphasisMark::Sesame, css::ValueId::Sesame},
    });
  }

  enum class ColorScheme : uint8
  {
    Light,
    Dark,
  };

  constexpr size_t ColorSchemeBits = 2;

  enum class AutoRepeatType : uint8
  {
    None,
    Fill,
    Fit,
  };

  // Reasonable maximum to prevent insane font sizes from causing crashes on some platforms (such as Windows).
  constexpr float MaximumAllowedFontSize = 1000000.0f;

  // Fill, Stroke, ViewBox are just used for SVG.
  enum class CSSBoxType : uint8
  {
    BoxMissing = 0,
    MarginBox,
    BorderBox,
    PaddingBox,
    ContentBox,
    FillBox,
    StrokeBox,
    ViewBox,
  };

  consteval auto EnumKeywords(CSSBoxType) noexcept
  {
    return css::KeywordTable<CSSBoxType>({
      {CSSBoxType::MarginBox, css::ValueId::MarginBox},
      {CSSBoxType::BorderBox, css::ValueId::BorderBox},
      {CSSBoxType::PaddingBox, css::ValueId::PaddingBox},
      {CSSBoxType::ContentBox, css::ValueId::ContentBox},
      {CSSBoxType::FillBox, css::ValueId::FillBox},
      {CSSBoxType::StrokeBox, css::ValueId::StrokeBox},
      {CSSBoxType::ViewBox, css::ValueId::ViewBox},
    });
  }

  enum class FontLoadingBehavior : uint8
  {
    Auto,
    Block,
    Swap,
    Fallback,
    Optional,
  };

  consteval auto EnumKeywords(FontLoadingBehavior) noexcept
  {
    return css::KeywordTable<FontLoadingBehavior>({
      {FontLoadingBehavior::Auto, css::ValueId::Auto},
      {FontLoadingBehavior::Block, css::ValueId::Block},
      {FontLoadingBehavior::Swap, css::ValueId::Swap},
      {FontLoadingBehavior::Fallback, css::ValueId::Fallback},
      {FontLoadingBehavior::Optional, css::ValueId::Optional},
    });
  }

  enum class EventListenerRegionType : uint64
  {
    Wheel = 1ull << 0,
    NonPassiveWheel = 1ull << 1,
    MouseClick = 1ull << 2,
    TouchStart = 1ull << 3,
    NonPassiveTouchStart = 1ull << 4,
    TouchEnd = 1ull << 5,
    NonPassiveTouchEnd = 1ull << 6,
    TouchCancel = 1ull << 7,
    TouchMove = 1ull << 8,
    NonPassiveTouchMove = 1ull << 9,
    TouchForceChange = 1ull << 10,
    NonPassiveTouchForceChange = 1ull << 11,
    PointerDown = 1ull << 12,
    NonPassivePointerDown = 1ull << 13,
    PointerEnter = 1ull << 14,
    NonPassivePointerEnter = 1ull << 15,
    PointerLeave = 1ull << 16,
    NonPassivePointerLeave = 1ull << 17,
    PointerMove = 1ull << 18,
    NonPassivePointerMove = 1ull << 19,
    PointerOut = 1ull << 20,
    NonPassivePointerOut = 1ull << 21,
    PointerOver = 1ull << 22,
    NonPassivePointerOver = 1ull << 23,
    PointerUp = 1ull << 24,
    NonPassivePointerUp = 1ull << 25,
    MouseDown = 1ull << 26,
    NonPassiveMouseDown = 1ull << 27,
    MouseUp = 1ull << 28,
    NonPassiveMouseUp = 1ull << 29,
    MouseMove = 1ull << 30,
    NonPassiveMouseMove = 1ull << 31,
    GestureChange = 1ull << 32,
    NonPassiveGestureChange = 1ull << 33,
    GestureEnd = 1ull << 34,
    NonPassiveGestureEnd = 1ull << 35,
    GestureStart = 1ull << 36,
    NonPassiveGestureStart = 1ull << 37,
  };

  enum class NinePieceImageRule : uint8
  {
    Stretch,
    Round,
    Space,
    Repeat,
  };

  consteval auto EnumKeywords(NinePieceImageRule) noexcept
  {
    return css::KeywordTable<NinePieceImageRule>({
      {NinePieceImageRule::Stretch, css::ValueId::Stretch},
      {NinePieceImageRule::Round, css::ValueId::Round},
      {NinePieceImageRule::Space, css::ValueId::Space},
      {NinePieceImageRule::Repeat, css::ValueId::Repeat},
    });
  }

  enum class Scroller : uint8
  {
    Nearest,
    Root,
    Self,
  };

  consteval auto EnumKeywords(Scroller) noexcept
  {
    return css::KeywordTable<Scroller>({
      {Scroller::Nearest, css::ValueId::Nearest},
      {Scroller::Root, css::ValueId::Root},
      {Scroller::Self, css::ValueId::Self},
    });
  }

  KRYS_NODISCARD CSSBoxType TransformBoxToCSSBoxType(css::computed::TransformBox) noexcept;

  constexpr float DefaultMiterLimit = 4;

  enum class UsesSVGZoomRulesForLength : bool
  {
    No,
    Yes,
  };
}
