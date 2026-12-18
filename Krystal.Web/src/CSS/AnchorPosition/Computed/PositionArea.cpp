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

#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/Types/PositionAreaValue.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfPosition.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryFallbackTactic.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/PositionArea.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Used/PositionArea.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordVariant.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css
{
  [[maybe_unused]] static bool AxisIsBlockOrX(computed::PositionAreaAxis axis)
  {
    switch (axis)
    {
      case computed::PositionAreaAxis::Horizontal:
      case computed::PositionAreaAxis::X:
      case computed::PositionAreaAxis::Block:      return true;

      default:                                     return false;
    }
  }

  [[maybe_unused]] static bool AxisIsInlineOrY(computed::PositionAreaAxis axis)
  {
    switch (axis)
    {
      case computed::PositionAreaAxis::Vertical:
      case computed::PositionAreaAxis::Y:
      case computed::PositionAreaAxis::Inline:   return true;

      default:                                   return false;
    }
  }

  KRYS_NODISCARD static css::used::SelfPosition Flip(css::used::SelfPosition alignment) noexcept
  {
    return css::used::SelfPosition::Start == alignment ? css::used::SelfPosition::End
                                                       : css::used::SelfPosition::Start;
  }

  KRYS_NODISCARD static KeywordId KeywordForPositionAreaSpan(computed::PositionAreaSpan span) noexcept
  {
    auto axis = span.Axis();
    auto track = span.Track();
    auto self = span.Self();

    switch (axis)
    {
      case computed::PositionAreaAxis::Horizontal:
        krys_debug_assert(self == computed::PositionAreaSelf::No);
        switch (track)
        {
          case computed::PositionAreaTrack::Start:     return KeywordId::Left;
          case computed::PositionAreaTrack::SpanStart: return KeywordId::SpanLeft;
          case computed::PositionAreaTrack::End:       return KeywordId::Right;
          case computed::PositionAreaTrack::SpanEnd:   return KeywordId::SpanRight;
          case computed::PositionAreaTrack::Center:    return KeywordId::Center;
          case computed::PositionAreaTrack::SpanAll:   return KeywordId::SpanAll;
          default:                                     krys_debug_assert_msg(false, "Unreachable"); return KeywordId::Left;
        }

      case computed::PositionAreaAxis::Vertical:
        krys_debug_assert(self == computed::PositionAreaSelf::No);
        switch (track)
        {
          case computed::PositionAreaTrack::Start:     return KeywordId::Top;
          case computed::PositionAreaTrack::SpanStart: return KeywordId::SpanTop;
          case computed::PositionAreaTrack::End:       return KeywordId::Bottom;
          case computed::PositionAreaTrack::SpanEnd:   return KeywordId::SpanBottom;
          case computed::PositionAreaTrack::Center:    return KeywordId::Center;
          case computed::PositionAreaTrack::SpanAll:   return KeywordId::SpanAll;
          default:                                     krys_debug_assert_msg(false, "Unreachable"); return KeywordId::Top;
        }

      case computed::PositionAreaAxis::X:
        switch (track)
        {
          case computed::PositionAreaTrack::Start:
            return self == computed::PositionAreaSelf::No ? KeywordId::XStart : KeywordId::SelfXStart;
          case computed::PositionAreaTrack::SpanStart:
            return self == computed::PositionAreaSelf::No ? KeywordId::SpanXStart : KeywordId::SpanSelfXStart;
          case computed::PositionAreaTrack::End:
            return self == computed::PositionAreaSelf::No ? KeywordId::XEnd : KeywordId::SelfXEnd;
          case computed::PositionAreaTrack::SpanEnd:
            return self == computed::PositionAreaSelf::No ? KeywordId::SpanXEnd : KeywordId::SpanSelfXEnd;
          case computed::PositionAreaTrack::Center:  return KeywordId::Center;
          case computed::PositionAreaTrack::SpanAll: return KeywordId::SpanAll;
          default:                                   krys_debug_assert_msg(false, "Unreachable"); return KeywordId::XStart;
        }

      case computed::PositionAreaAxis::Y:
        switch (track)
        {
          case computed::PositionAreaTrack::Start:
            return self == computed::PositionAreaSelf::No ? KeywordId::YStart : KeywordId::SelfYStart;
          case computed::PositionAreaTrack::SpanStart:
            return self == computed::PositionAreaSelf::No ? KeywordId::SpanYStart : KeywordId::SpanSelfYStart;
          case computed::PositionAreaTrack::End:
            return self == computed::PositionAreaSelf::No ? KeywordId::YEnd : KeywordId::SelfYEnd;
          case computed::PositionAreaTrack::SpanEnd:
            return self == computed::PositionAreaSelf::No ? KeywordId::SpanYEnd : KeywordId::SpanSelfYEnd;
          case computed::PositionAreaTrack::Center:  return KeywordId::Center;
          case computed::PositionAreaTrack::SpanAll: return KeywordId::SpanAll;
          default:                                   krys_debug_assert_msg(false, "Unreachable"); return KeywordId::YStart;
        }

      case computed::PositionAreaAxis::Block:
        switch (track)
        {
          case computed::PositionAreaTrack::Start:
            return self == computed::PositionAreaSelf::No ? KeywordId::BlockStart : KeywordId::SelfBlockStart;
          case computed::PositionAreaTrack::SpanStart:
            return self == computed::PositionAreaSelf::No ? KeywordId::SpanBlockStart
                                                          : KeywordId::SpanSelfBlockStart;
          case computed::PositionAreaTrack::End:
            return self == computed::PositionAreaSelf::No ? KeywordId::BlockEnd : KeywordId::SelfBlockEnd;
          case computed::PositionAreaTrack::SpanEnd:
            return self == computed::PositionAreaSelf::No ? KeywordId::SpanBlockEnd
                                                          : KeywordId::SpanSelfBlockEnd;
          case computed::PositionAreaTrack::Center:  return KeywordId::Center;
          case computed::PositionAreaTrack::SpanAll: return KeywordId::SpanAll;
          default:                                   krys_debug_assert_msg(false, "Unreachable"); return KeywordId::BlockStart;
        }

      case computed::PositionAreaAxis::Inline:
        switch (track)
        {
          case computed::PositionAreaTrack::Start:
            return self == computed::PositionAreaSelf::No ? KeywordId::InlineStart
                                                          : KeywordId::SelfInlineStart;
          case computed::PositionAreaTrack::SpanStart:
            return self == computed::PositionAreaSelf::No ? KeywordId::SpanInlineStart
                                                          : KeywordId::SpanSelfInlineStart;
          case computed::PositionAreaTrack::End:
            return self == computed::PositionAreaSelf::No ? KeywordId::InlineEnd : KeywordId::SelfInlineEnd;
          case computed::PositionAreaTrack::SpanEnd:
            return self == computed::PositionAreaSelf::No ? KeywordId::SpanInlineEnd
                                                          : KeywordId::SpanSelfInlineEnd;
          case computed::PositionAreaTrack::Center:  return KeywordId::Center;
          case computed::PositionAreaTrack::SpanAll: return KeywordId::SpanAll;
          default:                                   krys_debug_assert_msg(false, "Unreachable"); return KeywordId::InlineStart;
        }
    }

    krys_debug_assert_msg(false, "Unreachable");
    return KeywordId::Left;
  }
}

namespace krys::web::css::computed
{
  PositionAreaValue::PositionAreaValue(PositionAreaSpan blockOrXAxis, PositionAreaSpan inlineOrYAxis) noexcept
      : _blockOrXAxis(blockOrXAxis), _inlineOrYAxis(inlineOrYAxis)
  {
    krys_debug_assert(css::AxisIsBlockOrX(_blockOrXAxis.Axis()));
    krys_debug_assert(css::AxisIsInlineOrY(_inlineOrYAxis.Axis()));
  }
}

namespace krys::web::css
{
  KRYS_NODISCARD static Maybe<computed::PositionAreaAxis>
    PositionAreaKeywordToAxis(KeywordId keyword) noexcept
  {
    switch (keyword)
    {
      case KeywordId::Left:
      case KeywordId::SpanLeft:
      case KeywordId::Right:
      case KeywordId::SpanRight:           return computed::PositionAreaAxis::Horizontal;

      case KeywordId::Top:
      case KeywordId::SpanTop:
      case KeywordId::Bottom:
      case KeywordId::SpanBottom:          return computed::PositionAreaAxis::Vertical;

      case KeywordId::XStart:
      case KeywordId::SpanXStart:
      case KeywordId::SelfXStart:
      case KeywordId::SpanSelfXStart:
      case KeywordId::XEnd:
      case KeywordId::SpanXEnd:
      case KeywordId::SelfXEnd:
      case KeywordId::SpanSelfXEnd:        return computed::PositionAreaAxis::X;

      case KeywordId::YStart:
      case KeywordId::SpanYStart:
      case KeywordId::SelfYStart:
      case KeywordId::SpanSelfYStart:
      case KeywordId::YEnd:
      case KeywordId::SpanYEnd:
      case KeywordId::SelfYEnd:
      case KeywordId::SpanSelfYEnd:        return computed::PositionAreaAxis::Y;

      case KeywordId::BlockStart:
      case KeywordId::SpanBlockStart:
      case KeywordId::SelfBlockStart:
      case KeywordId::SpanSelfBlockStart:
      case KeywordId::BlockEnd:
      case KeywordId::SpanBlockEnd:
      case KeywordId::SelfBlockEnd:
      case KeywordId::SpanSelfBlockEnd:    return computed::PositionAreaAxis::Block;

      case KeywordId::InlineStart:
      case KeywordId::SpanInlineStart:
      case KeywordId::SelfInlineStart:
      case KeywordId::SpanSelfInlineStart:
      case KeywordId::InlineEnd:
      case KeywordId::SpanInlineEnd:
      case KeywordId::SelfInlineEnd:
      case KeywordId::SpanSelfInlineEnd:   return computed::PositionAreaAxis::Inline;

      case KeywordId::Start:
      case KeywordId::SpanStart:
      case KeywordId::SelfStart:
      case KeywordId::SpanSelfStart:
      case KeywordId::End:
      case KeywordId::SpanEnd:
      case KeywordId::SelfEnd:
      case KeywordId::SpanSelfEnd:
      case KeywordId::Center:
      case KeywordId::SpanAll:             return {};

      default:                             krys_debug_assert_msg(false, "Unreachable"); return {};
    }
  }

  KRYS_NODISCARD static computed::PositionAreaTrack PositionAreaKeywordToTrack(KeywordId keyword) noexcept
  {
    switch (keyword)
    {
      case KeywordId::Left:
      case KeywordId::Top:
      case KeywordId::XStart:
      case KeywordId::SelfXStart:
      case KeywordId::YStart:
      case KeywordId::SelfYStart:
      case KeywordId::BlockStart:
      case KeywordId::SelfBlockStart:
      case KeywordId::InlineStart:
      case KeywordId::SelfInlineStart:
      case KeywordId::Start:
      case KeywordId::SelfStart:           return computed::PositionAreaTrack::Start;

      case KeywordId::SpanLeft:
      case KeywordId::SpanTop:
      case KeywordId::SpanXStart:
      case KeywordId::SpanSelfXStart:
      case KeywordId::SpanYStart:
      case KeywordId::SpanSelfYStart:
      case KeywordId::SpanBlockStart:
      case KeywordId::SpanSelfBlockStart:
      case KeywordId::SpanInlineStart:
      case KeywordId::SpanSelfInlineStart:
      case KeywordId::SpanStart:
      case KeywordId::SpanSelfStart:       return computed::PositionAreaTrack::SpanStart;

      case KeywordId::Right:
      case KeywordId::Bottom:
      case KeywordId::XEnd:
      case KeywordId::SelfXEnd:
      case KeywordId::YEnd:
      case KeywordId::SelfYEnd:
      case KeywordId::BlockEnd:
      case KeywordId::SelfBlockEnd:
      case KeywordId::InlineEnd:
      case KeywordId::SelfInlineEnd:
      case KeywordId::End:
      case KeywordId::SelfEnd:             return computed::PositionAreaTrack::End;

      case KeywordId::SpanRight:
      case KeywordId::SpanBottom:
      case KeywordId::SpanXEnd:
      case KeywordId::SpanSelfXEnd:
      case KeywordId::SpanYEnd:
      case KeywordId::SpanSelfYEnd:
      case KeywordId::SpanBlockEnd:
      case KeywordId::SpanSelfBlockEnd:
      case KeywordId::SpanInlineEnd:
      case KeywordId::SpanSelfInlineEnd:
      case KeywordId::SpanEnd:
      case KeywordId::SpanSelfEnd:         return computed::PositionAreaTrack::SpanEnd;

      case KeywordId::Center:              return computed::PositionAreaTrack::Center;
      case KeywordId::SpanAll:             return computed::PositionAreaTrack::SpanAll;

      default:                             krys_debug_assert_msg(false, "Unreachable"); return computed::PositionAreaTrack::Start;
    }
  }

  KRYS_NODISCARD static computed::PositionAreaSelf PositionAreaKeywordToSelf(KeywordId keyword) noexcept
  {
    switch (keyword)
    {
      case KeywordId::Left:
      case KeywordId::SpanLeft:
      case KeywordId::Right:
      case KeywordId::SpanRight:
      case KeywordId::Top:
      case KeywordId::SpanTop:
      case KeywordId::Bottom:
      case KeywordId::SpanBottom:
      case KeywordId::XStart:
      case KeywordId::SpanXStart:
      case KeywordId::XEnd:
      case KeywordId::SpanXEnd:
      case KeywordId::YStart:
      case KeywordId::SpanYStart:
      case KeywordId::YEnd:
      case KeywordId::SpanYEnd:
      case KeywordId::BlockStart:
      case KeywordId::SpanBlockStart:
      case KeywordId::BlockEnd:
      case KeywordId::SpanBlockEnd:
      case KeywordId::InlineStart:
      case KeywordId::SpanInlineStart:
      case KeywordId::InlineEnd:
      case KeywordId::SpanInlineEnd:
      case KeywordId::Start:
      case KeywordId::SpanStart:
      case KeywordId::End:
      case KeywordId::SpanEnd:
      case KeywordId::Center:
      case KeywordId::SpanAll:             return computed::PositionAreaSelf::No;

      case KeywordId::SelfXStart:
      case KeywordId::SpanSelfXStart:
      case KeywordId::SelfXEnd:
      case KeywordId::SpanSelfXEnd:
      case KeywordId::SelfYStart:
      case KeywordId::SpanSelfYStart:
      case KeywordId::SelfYEnd:
      case KeywordId::SpanSelfYEnd:
      case KeywordId::SelfBlockStart:
      case KeywordId::SpanSelfBlockStart:
      case KeywordId::SelfBlockEnd:
      case KeywordId::SpanSelfBlockEnd:
      case KeywordId::SelfInlineStart:
      case KeywordId::SpanSelfInlineStart:
      case KeywordId::SelfInlineEnd:
      case KeywordId::SpanSelfInlineEnd:
      case KeywordId::SelfStart:
      case KeywordId::SpanSelfStart:
      case KeywordId::SelfEnd:
      case KeywordId::SpanSelfEnd:         return computed::PositionAreaSelf::Yes;

      default:                             krys_debug_assert_msg(false, "Unreachable"); return computed::PositionAreaSelf::No;
    }
  }

  // The keyword for each axis of @p value, the block or X axis's first. An axis left out is span-all beside a
  // keyword explicit about its axis, and otherwise that keyword again.
  KRYS_NODISCARD static Pair<KeywordId, KeywordId>
    PositionAreaKeywordPair(const specified::PositionAreaValue &value) noexcept
  {
    auto [first, second] =
      krys::SwitchOn(value,
                     []<typename TArea>(const TArea &area) -> Pair<Maybe<KeywordId>, Maybe<KeywordId>>
                     {
                       auto keyword = [](const auto &part) -> Maybe<KeywordId>
                       {
                         if (part)
                         {
                           return css::ToKeywordId(*part);
                         }
                         return null;
                       };
                       if constexpr (requires { area.First(); })
                       {
                         return {css::ToKeywordId(area.First()), keyword(area.Second())};
                       }
                       else
                       {
                         return {keyword(area.template Get<0>()), keyword(area.template Get<1>())};
                       }
                     });

    auto otherAxis = [](KeywordId given)
    {
      return PositionAreaKeywordToAxis(given) ? KeywordId::SpanAll : given;
    };
    if (!first)
    {
      return {otherAxis(*second), *second};
    }
    if (!second)
    {
      return {*first, otherAxis(*first)};
    }
    return {*first, *second};
  }

  // @p span's keyword without its axis: start, end, span-start, span-end or their self- forms, center or
  // span-all.
  KRYS_NODISCARD static KeywordId
    AmbiguousKeywordForPositionAreaSpan(computed::PositionAreaSpan span) noexcept
  {
    auto self = span.Self() == computed::PositionAreaSelf::Yes;
    switch (span.Track())
    {
      case computed::PositionAreaTrack::Start: return self ? KeywordId::SelfStart : KeywordId::Start;
      case computed::PositionAreaTrack::SpanStart:
        return self ? KeywordId::SpanSelfStart : KeywordId::SpanStart;
      case computed::PositionAreaTrack::End:     return self ? KeywordId::SelfEnd : KeywordId::End;
      case computed::PositionAreaTrack::SpanEnd: return self ? KeywordId::SpanSelfEnd : KeywordId::SpanEnd;
      case computed::PositionAreaTrack::Center:  return KeywordId::Center;
      case computed::PositionAreaTrack::SpanAll: return KeywordId::SpanAll;
    }
    krys_debug_assert_msg(false, "Unreachable");
    return KeywordId::Center;
  }

  // Flip a PositionAreaValue across a logical axis (block or inline), given the current writing mode.
  KRYS_NODISCARD static computed::PositionAreaValue
    FlipPositionAreaByLogicalAxis(LogicalBoxAxis flipAxis, computed::PositionAreaValue area,
                                  WritingMode writingMode) noexcept
  {
    auto blockOrXSpan = area.BlockOrXAxis();
    auto inlineOrYSpan = area.InlineOrYAxis();

    // blockOrXSpan is on the flip axis, so flip its track and keep inlineOrYSpan intact.
    if (MapPositionAreaAxisToLogicalAxis(blockOrXSpan.Axis(), writingMode) == flipAxis)
    {
      return {{blockOrXSpan.Axis(), FlipPositionAreaTrack(blockOrXSpan.Track()), blockOrXSpan.Self()},
              inlineOrYSpan};
    }

    // The two spans are orthogonal in axis, so if blockOrXSpan isn't on the flip axis,
    // inlineOrYSpan must be. In this case, flip the track of inlineOrYSpan, and
    // keep blockOrXSpan intact.
    return {blockOrXSpan,
            {inlineOrYSpan.Axis(), FlipPositionAreaTrack(inlineOrYSpan.Track()), inlineOrYSpan.Self()}};
  }

  // Flip a PositionAreaValue across a physical axis (x or y), given the current writing mode.
  KRYS_NODISCARD static computed::PositionAreaValue
    FlipPositionAreaByPhysicalAxis(BoxAxis flipAxis, computed::PositionAreaValue area,
                                   WritingMode writingMode) noexcept
  {
    auto blockOrXSpan = area.BlockOrXAxis();
    auto inlineOrYSpan = area.InlineOrYAxis();

    // blockOrXSpan is on the flip axis, so flip its track and keep inlineOrYSpan intact.
    if (MapPositionAreaAxisToPhysicalAxis(blockOrXSpan.Axis(), writingMode) == flipAxis)
    {
      return {{blockOrXSpan.Axis(), FlipPositionAreaTrack(blockOrXSpan.Track()), blockOrXSpan.Self()},
              inlineOrYSpan};
    }

    // The two spans are orthogonal in axis, so if blockOrXSpan isn't on the flip axis,
    // inlineOrYSpan must be. In this case, flip the track of inlineOrYSpan, and
    // keep blockOrXSpan intact.
    return {blockOrXSpan,
            {inlineOrYSpan.Axis(), FlipPositionAreaTrack(inlineOrYSpan.Track()), inlineOrYSpan.Self()}};
  }

  // Flip a PositionAreaValue as specified by flip-start tactic.
  // Intuitively, this mirrors the PositionAreaValue across a diagonal line drawn from the
  // block-start/inline-start corner to the block-end/inline-end corner. This is done
  // by flipping the axes of the spans in the PositionAreaValue, while keeping their track
  // and self properties intact. Because this turns a block/X span into an inline/Y
  // span and vice versa, this function also swaps the order of the spans, so
  // that the block/X span goes before the inline/Y span.
  KRYS_NODISCARD static computed::PositionAreaValue
    MirrorPositionAreaAcrossDiagonal(computed::PositionAreaValue area) noexcept
  {
    auto blockOrXSpan = area.BlockOrXAxis();
    auto inlineOrYSpan = area.InlineOrYAxis();

    return {{OppositePositionAreaAxis(inlineOrYSpan.Axis()), inlineOrYSpan.Track(), inlineOrYSpan.Self()},
            {OppositePositionAreaAxis(blockOrXSpan.Axis()), blockOrXSpan.Track(), blockOrXSpan.Self()}};
  }
}

namespace krys::web::css::traits
{
  computed::PositionArea
    ToComputed<computed::PositionArea>::operator()(const specified::PositionArea &value,
                                                   const ComputationContext &context) noexcept
  {
    const auto *areaValue = std::get_if<specified::PositionAreaValue>(&value);
    if (!areaValue)
    {
      return keywords::None {};
    }

    auto dimPair = PositionAreaKeywordPair(*areaValue);

    auto dim1Axis = PositionAreaKeywordToAxis(dimPair.first);
    auto dim2Axis = PositionAreaKeywordToAxis(dimPair.second);

    // If both keyword axes are ambiguous, the first one is block axis and second one
    // is inline axis. If only one keyword axis is ambiguous, its axis is the opposite
    // of the other keyword's axis.
    if (!dim1Axis && !dim2Axis)
    {
      dim1Axis = computed::PositionAreaAxis::Block;
      dim2Axis = computed::PositionAreaAxis::Inline;
    }
    else if (!dim1Axis)
    {
      dim1Axis = OppositePositionAreaAxis(*dim2Axis);
    }
    else if (!dim2Axis)
    {
      dim2Axis = OppositePositionAreaAxis(*dim1Axis);
    }

    computed::PositionAreaValue area {
      {*dim1Axis, PositionAreaKeywordToTrack(dimPair.first), PositionAreaKeywordToSelf(dimPair.first)},
      {*dim2Axis, PositionAreaKeywordToTrack(dimPair.second), PositionAreaKeywordToSelf(dimPair.second)}};

    // Flip according to `position-try-fallbacks`, if specified.
    if (const auto &positionTryFallback = context.GetPositionTryFallback())
    {
      auto writingMode = context.Style().GetWritingMode();
      for (auto tactic : positionTryFallback->Tactics)
      {
        switch (tactic)
        {
          case computed::PositionTryFallbackTactic::FlipBlock:
            area = FlipPositionAreaByLogicalAxis(LogicalBoxAxis::Block, area, writingMode);
            break;
          case computed::PositionTryFallbackTactic::FlipInline:
            area = FlipPositionAreaByLogicalAxis(LogicalBoxAxis::Inline, area, writingMode);
            break;
          case computed::PositionTryFallbackTactic::FlipX:
            area = FlipPositionAreaByPhysicalAxis(BoxAxis::Horizontal, area, writingMode);
            break;
          case computed::PositionTryFallbackTactic::FlipY:
            area = FlipPositionAreaByPhysicalAxis(BoxAxis::Vertical, area, writingMode);
            break;
          case computed::PositionTryFallbackTactic::FlipStart:
            area = MirrorPositionAreaAcrossDiagonal(area);
            break;
        }
      }
    }

    return area;
  }

  void Serialise<computed::PositionAreaValue>::operator()(StringBuilder &builder,
                                                          const computed::PositionAreaValue &value) noexcept
  {
    // @see https://drafts.csswg.org/css-anchor-position-1/#position-area-computed
    auto first = value.BlockOrXAxis();
    auto second = value.InlineOrYAxis();
    auto isExplicitAboutAxis = [](computed::PositionAreaSpan span)
    {
      return span.Track() != computed::PositionAreaTrack::Center
             && span.Track() != computed::PositionAreaTrack::SpanAll;
    };

    // span-all beside a keyword explicit about its axis is left out.
    if (first.Track() == computed::PositionAreaTrack::SpanAll && isExplicitAboutAxis(second))
    {
      builder.Append(ToString(css::KeywordForPositionAreaSpan(second)));
      return;
    }
    if (isExplicitAboutAxis(first) && second.Track() == computed::PositionAreaTrack::SpanAll)
    {
      builder.Append(ToString(css::KeywordForPositionAreaSpan(first)));
      return;
    }

    // Logical axes are given by order, as `start end` rather than `block-start inline-end`.
    auto logical =
      computed::IsPositionAreaAxisLogical(first.Axis()) && computed::IsPositionAreaAxisLogical(second.Axis());
    auto firstKeyword =
      logical ? css::AmbiguousKeywordForPositionAreaSpan(first) : css::KeywordForPositionAreaSpan(first);
    auto secondKeyword =
      logical ? css::AmbiguousKeywordForPositionAreaSpan(second) : css::KeywordForPositionAreaSpan(second);
    builder.Append(ToString(firstKeyword));
    if (secondKeyword != firstKeyword)
    {
      builder.Append(u8' ');
      builder.Append(ToString(secondKeyword));
    }
  }
}

namespace krys::web::css::traits
{
  // The span of @p value in @p physicalAxis.
  KRYS_NODISCARD static computed::PositionAreaSpan
    SpanForAxis(const computed::PositionAreaValue &value, BoxAxis physicalAxis,
                const used::PositionAreaContext &context) noexcept
  {
    bool useSelfWritingMode = value.BlockOrXAxis().Self() == computed::PositionAreaSelf::Yes;
    auto writingMode = useSelfWritingMode ? context.SelfWritingMode : context.ContainerWritingMode;
    return physicalAxis
               == computed::MapPositionAreaAxisToPhysicalAxis(value.BlockOrXAxis().Axis(), writingMode)
             ? value.BlockOrXAxis()
             : value.InlineOrYAxis();
  }

  // The track of @p value in @p physicalAxis, its start and end those of the container's coordinates.
  KRYS_NODISCARD static computed::PositionAreaTrack
    CoordMatchedTrackForAxis(const computed::PositionAreaValue &value, BoxAxis physicalAxis,
                             const used::PositionAreaContext &context) noexcept
  {
    const auto &containerWritingMode = context.ContainerWritingMode;
    const auto &selfWritingMode = context.SelfWritingMode;
    auto relevantSpan = SpanForAxis(value, physicalAxis, context);
    auto positionAxis = relevantSpan.Axis();
    auto track = relevantSpan.Track();

    bool shouldFlip = false;
    if (LogicalBoxAxis::Inline == MapAxisPhysicalToLogical(containerWritingMode, physicalAxis))
    {
      if (computed::IsPositionAreaDirectionLogical(positionAxis))
      {
        shouldFlip = containerWritingMode.IsInlineFlipped();
        if (relevantSpan.Self() == computed::PositionAreaSelf::Yes
            && !containerWritingMode.IsInlineMatchingAny(selfWritingMode))
        {
          shouldFlip = !shouldFlip;
        }
      }
    }
    else
    {
      shouldFlip =
        !computed::IsPositionAreaDirectionLogical(positionAxis) && containerWritingMode.IsBlockFlipped();
      if (relevantSpan.Self() == computed::PositionAreaSelf::Yes
          && !containerWritingMode.IsBlockMatchingAny(selfWritingMode))
      {
        shouldFlip = !shouldFlip;
      }
    }

    return shouldFlip ? computed::FlipPositionAreaTrack(track) : track;
  }

  // What `normal` self-alignment behaves as in @p physicalAxis.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#position-area-alignment
  KRYS_NODISCARD static used::SelfPosition
    DefaultAlignmentForAxis(const computed::PositionAreaValue &value, BoxAxis physicalAxis,
                            const used::PositionAreaContext &context) noexcept
  {
    const auto &containerWritingMode = context.ContainerWritingMode;
    const auto &selfWritingMode = context.SelfWritingMode;
    auto relevantSpan = SpanForAxis(value, physicalAxis, context);

    css::used::SelfPosition alignment {css::used::SelfPosition::Start};
    switch (relevantSpan.Track())
    {
      case computed::PositionAreaTrack::Start:
      case computed::PositionAreaTrack::SpanStart: alignment = css::used::SelfPosition::End; break;
      case computed::PositionAreaTrack::End:
      case computed::PositionAreaTrack::SpanEnd:   alignment = css::used::SelfPosition::Start; break;
      case computed::PositionAreaTrack::Center:    return css::used::SelfPosition::Center;
      case computed::PositionAreaTrack::SpanAll:   return css::used::SelfPosition::AnchorCenter;
    }

    // Remap for self alignment.
    auto axis = relevantSpan.Axis();
    bool shouldFlip = false;
    if (relevantSpan.Self() == computed::PositionAreaSelf::Yes && containerWritingMode != selfWritingMode)
    {
      auto logicalAxis = computed::MapPositionAreaAxisToLogicalAxis(axis, selfWritingMode);
      if (containerWritingMode.IsOrthogonal(selfWritingMode))
      {
        if (LogicalBoxAxis::Inline == logicalAxis)
        {
          shouldFlip = !selfWritingMode.IsInlineMatchingAny(containerWritingMode);
        }
        else
        {
          shouldFlip = !selfWritingMode.IsBlockMatchingAny(containerWritingMode);
        }
      }
      else if (LogicalBoxAxis::Inline == logicalAxis)
      {
        shouldFlip = selfWritingMode.IsInlineOpposing(containerWritingMode);
      }
      else
      {
        shouldFlip = selfWritingMode.IsBlockOpposing(containerWritingMode);
      }
    }

    if (computed::IsPositionAreaDirectionLogical(axis))
    {
      return shouldFlip ? css::Flip(alignment) : alignment;
    }

    krys_debug_assert(computed::PositionAreaAxis::Horizontal == axis
                      || computed::PositionAreaAxis::Vertical == axis);

    if ((computed::PositionAreaAxis::Horizontal == axis) == containerWritingMode.IsHorizontal())
    {
      return containerWritingMode.IsInlineFlipped() ? css::Flip(alignment) : alignment;
    }
    return containerWritingMode.IsBlockFlipped() ? css::Flip(alignment) : alignment;
  }

  used::PositionArea ToUsed<computed::PositionAreaValue, used::PositionArea>::operator()(
    const computed::PositionAreaValue &value, const used::PositionAreaContext &context) noexcept
  {
    return {CoordMatchedTrackForAxis(value, BoxAxis::Horizontal, context),
            CoordMatchedTrackForAxis(value, BoxAxis::Vertical, context),
            DefaultAlignmentForAxis(value, BoxAxis::Horizontal, context),
            DefaultAlignmentForAxis(value, BoxAxis::Vertical, context)};
  }
}
