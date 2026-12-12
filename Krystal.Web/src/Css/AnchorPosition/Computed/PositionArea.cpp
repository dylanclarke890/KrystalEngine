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

#include "Krystal.Web/Css/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionAreaKeywords.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Align/Computed/ItemPosition.hpp"
#include "Krystal.Web/Css/AnchorPosition/AnchorPositionParsing.hpp"
#include "Krystal.Web/Css/AnchorPosition/Computed/PositionTryFallbackTactic.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionArea.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Rendering/Style/StyleSelfAlignmentData.hpp"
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

  KRYS_NODISCARD static css::computed::ItemPosition Flip(css::computed::ItemPosition alignment) noexcept
  {
    return css::computed::ItemPosition::Start == alignment ? css::computed::ItemPosition::End
                                                           : css::computed::ItemPosition::Start;
  }

  KRYS_NODISCARD static ValueId KeywordForPositionAreaSpan(computed::PositionAreaSpan span) noexcept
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
          case computed::PositionAreaTrack::Start:     return ValueId::Left;
          case computed::PositionAreaTrack::SpanStart: return ValueId::SpanLeft;
          case computed::PositionAreaTrack::End:       return ValueId::Right;
          case computed::PositionAreaTrack::SpanEnd:   return ValueId::SpanRight;
          case computed::PositionAreaTrack::Center:    return ValueId::Center;
          case computed::PositionAreaTrack::SpanAll:   return ValueId::SpanAll;
          default:                                     krys_debug_assert_msg(false, "Unreachable"); return ValueId::Left;
        }

      case computed::PositionAreaAxis::Vertical:
        krys_debug_assert(self == computed::PositionAreaSelf::No);
        switch (track)
        {
          case computed::PositionAreaTrack::Start:     return ValueId::Top;
          case computed::PositionAreaTrack::SpanStart: return ValueId::SpanTop;
          case computed::PositionAreaTrack::End:       return ValueId::Bottom;
          case computed::PositionAreaTrack::SpanEnd:   return ValueId::SpanBottom;
          case computed::PositionAreaTrack::Center:    return ValueId::Center;
          case computed::PositionAreaTrack::SpanAll:   return ValueId::SpanAll;
          default:                                     krys_debug_assert_msg(false, "Unreachable"); return ValueId::Top;
        }

      case computed::PositionAreaAxis::X:
        switch (track)
        {
          case computed::PositionAreaTrack::Start:
            return self == computed::PositionAreaSelf::No ? ValueId::XStart : ValueId::SelfXStart;
          case computed::PositionAreaTrack::SpanStart:
            return self == computed::PositionAreaSelf::No ? ValueId::SpanXStart : ValueId::SpanSelfXStart;
          case computed::PositionAreaTrack::End:
            return self == computed::PositionAreaSelf::No ? ValueId::XEnd : ValueId::SelfXEnd;
          case computed::PositionAreaTrack::SpanEnd:
            return self == computed::PositionAreaSelf::No ? ValueId::SpanXEnd : ValueId::SpanSelfXEnd;
          case computed::PositionAreaTrack::Center:  return ValueId::Center;
          case computed::PositionAreaTrack::SpanAll: return ValueId::SpanAll;
          default:                                   krys_debug_assert_msg(false, "Unreachable"); return ValueId::XStart;
        }

      case computed::PositionAreaAxis::Y:
        switch (track)
        {
          case computed::PositionAreaTrack::Start:
            return self == computed::PositionAreaSelf::No ? ValueId::YStart : ValueId::SelfYStart;
          case computed::PositionAreaTrack::SpanStart:
            return self == computed::PositionAreaSelf::No ? ValueId::SpanYStart : ValueId::SpanSelfYStart;
          case computed::PositionAreaTrack::End:
            return self == computed::PositionAreaSelf::No ? ValueId::YEnd : ValueId::SelfYEnd;
          case computed::PositionAreaTrack::SpanEnd:
            return self == computed::PositionAreaSelf::No ? ValueId::SpanYEnd : ValueId::SpanSelfYEnd;
          case computed::PositionAreaTrack::Center:  return ValueId::Center;
          case computed::PositionAreaTrack::SpanAll: return ValueId::SpanAll;
          default:                                   krys_debug_assert_msg(false, "Unreachable"); return ValueId::YStart;
        }

      case computed::PositionAreaAxis::Block:
        switch (track)
        {
          case computed::PositionAreaTrack::Start:
            return self == computed::PositionAreaSelf::No ? ValueId::BlockStart : ValueId::SelfBlockStart;
          case computed::PositionAreaTrack::SpanStart:
            return self == computed::PositionAreaSelf::No ? ValueId::SpanBlockStart
                                                          : ValueId::SpanSelfBlockStart;
          case computed::PositionAreaTrack::End:
            return self == computed::PositionAreaSelf::No ? ValueId::BlockEnd : ValueId::SelfBlockEnd;
          case computed::PositionAreaTrack::SpanEnd:
            return self == computed::PositionAreaSelf::No ? ValueId::SpanBlockEnd : ValueId::SpanSelfBlockEnd;
          case computed::PositionAreaTrack::Center:  return ValueId::Center;
          case computed::PositionAreaTrack::SpanAll: return ValueId::SpanAll;
          default:                                   krys_debug_assert_msg(false, "Unreachable"); return ValueId::BlockStart;
        }

      case computed::PositionAreaAxis::Inline:
        switch (track)
        {
          case computed::PositionAreaTrack::Start:
            return self == computed::PositionAreaSelf::No ? ValueId::InlineStart : ValueId::SelfInlineStart;
          case computed::PositionAreaTrack::SpanStart:
            return self == computed::PositionAreaSelf::No ? ValueId::SpanInlineStart
                                                          : ValueId::SpanSelfInlineStart;
          case computed::PositionAreaTrack::End:
            return self == computed::PositionAreaSelf::No ? ValueId::InlineEnd : ValueId::SelfInlineEnd;
          case computed::PositionAreaTrack::SpanEnd:
            return self == computed::PositionAreaSelf::No ? ValueId::SpanInlineEnd
                                                          : ValueId::SpanSelfInlineEnd;
          case computed::PositionAreaTrack::Center:  return ValueId::Center;
          case computed::PositionAreaTrack::SpanAll: return ValueId::SpanAll;
          default:                                   krys_debug_assert_msg(false, "Unreachable"); return ValueId::InlineStart;
        }
    }

    krys_debug_assert_msg(false, "Unreachable");
    return ValueId::Left;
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

  PositionAreaSpan PositionAreaValue::SpanForAxis(BoxAxis physicalAxis, WritingMode containerWritingMode,
                                                  WritingMode selfWritingMode) const noexcept
  {
    bool useSelfWritingMode = _blockOrXAxis.Self() == PositionAreaSelf::Yes;
    auto writingMode = useSelfWritingMode ? selfWritingMode : containerWritingMode;
    return physicalAxis == MapPositionAreaAxisToPhysicalAxis(_blockOrXAxis.Axis(), writingMode)
             ? _blockOrXAxis
             : _inlineOrYAxis;
  }

  PositionAreaSpan PositionAreaValue::SpanForAxis(LogicalBoxAxis logicalAxis,
                                                  WritingMode containerWritingMode,
                                                  WritingMode selfWritingMode) const noexcept
  {
    bool useSelfWritingMode = _blockOrXAxis.Self() == PositionAreaSelf::Yes;
    auto writingMode = useSelfWritingMode ? selfWritingMode : containerWritingMode;
    return logicalAxis == MapPositionAreaAxisToLogicalAxis(_blockOrXAxis.Axis(), writingMode)
             ? _blockOrXAxis
             : _inlineOrYAxis;
  }

  PositionAreaTrack PositionAreaValue::CoordMatchedTrackForAxis(BoxAxis physicalAxis,
                                                                WritingMode containerWritingMode,
                                                                WritingMode selfWritingMode) const noexcept
  {
    auto relevantSpan = SpanForAxis(physicalAxis, containerWritingMode, selfWritingMode);
    auto positionAxis = relevantSpan.Axis();
    auto track = relevantSpan.Track();

    bool shouldFlip = false;
    if (LogicalBoxAxis::Inline == MapAxisPhysicalToLogical(containerWritingMode, physicalAxis))
    {
      if (IsPositionAreaDirectionLogical(positionAxis))
      {
        shouldFlip = containerWritingMode.IsInlineFlipped();
        if (relevantSpan.Self() == PositionAreaSelf::Yes
            && !containerWritingMode.IsInlineMatchingAny(selfWritingMode))
        {
          shouldFlip = !shouldFlip;
        }
      }
    }
    else
    {
      shouldFlip = !IsPositionAreaDirectionLogical(positionAxis) && containerWritingMode.IsBlockFlipped();
      if (relevantSpan.Self() == PositionAreaSelf::Yes
          && !containerWritingMode.IsBlockMatchingAny(selfWritingMode))
      {
        shouldFlip = !shouldFlip;
      }
    }

    return shouldFlip ? FlipPositionAreaTrack(track) : track;
  }

  css::computed::ItemPosition
    PositionAreaValue::DefaultAlignmentForAxis(BoxAxis physicalAxis, WritingMode containerWritingMode,
                                               WritingMode selfWritingMode) const noexcept
  {
    auto relevantSpan = SpanForAxis(physicalAxis, containerWritingMode, selfWritingMode);

    css::computed::ItemPosition alignment {css::computed::ItemPosition::Start};
    switch (relevantSpan.Track())
    {
      case PositionAreaTrack::Start:
      case PositionAreaTrack::SpanStart: alignment = css::computed::ItemPosition::End; break;
      case PositionAreaTrack::End:
      case PositionAreaTrack::SpanEnd:   alignment = css::computed::ItemPosition::Start; break;
      case PositionAreaTrack::Center:    return css::computed::ItemPosition::Center;
      case PositionAreaTrack::SpanAll:   return css::computed::ItemPosition::AnchorCenter;
    }

    // Remap for self alignment.
    auto axis = relevantSpan.Axis();
    bool shouldFlip = false;
    if (relevantSpan.Self() == PositionAreaSelf::Yes && containerWritingMode != selfWritingMode)
    {
      auto logicalAxis = MapPositionAreaAxisToLogicalAxis(axis, selfWritingMode);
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

    if (IsPositionAreaDirectionLogical(axis))
    {
      return shouldFlip ? css::Flip(alignment) : alignment;
    }

    krys_debug_assert(PositionAreaAxis::Horizontal == axis || PositionAreaAxis::Vertical == axis);

    if ((PositionAreaAxis::Horizontal == axis) == containerWritingMode.IsHorizontal())
    {
      return containerWritingMode.IsInlineFlipped() ? css::Flip(alignment) : alignment;
    }
    return containerWritingMode.IsBlockFlipped() ? css::Flip(alignment) : alignment;
  }
}

namespace krys::web::css
{
  KRYS_NODISCARD static Maybe<computed::PositionAreaAxis> PositionAreaKeywordToAxis(ValueId keyword) noexcept
  {
    switch (keyword)
    {
      case ValueId::Left:
      case ValueId::SpanLeft:
      case ValueId::Right:
      case ValueId::SpanRight:           return computed::PositionAreaAxis::Horizontal;

      case ValueId::Top:
      case ValueId::SpanTop:
      case ValueId::Bottom:
      case ValueId::SpanBottom:          return computed::PositionAreaAxis::Vertical;

      case ValueId::XStart:
      case ValueId::SpanXStart:
      case ValueId::SelfXStart:
      case ValueId::SpanSelfXStart:
      case ValueId::XEnd:
      case ValueId::SpanXEnd:
      case ValueId::SelfXEnd:
      case ValueId::SpanSelfXEnd:        return computed::PositionAreaAxis::X;

      case ValueId::YStart:
      case ValueId::SpanYStart:
      case ValueId::SelfYStart:
      case ValueId::SpanSelfYStart:
      case ValueId::YEnd:
      case ValueId::SpanYEnd:
      case ValueId::SelfYEnd:
      case ValueId::SpanSelfYEnd:        return computed::PositionAreaAxis::Y;

      case ValueId::BlockStart:
      case ValueId::SpanBlockStart:
      case ValueId::SelfBlockStart:
      case ValueId::SpanSelfBlockStart:
      case ValueId::BlockEnd:
      case ValueId::SpanBlockEnd:
      case ValueId::SelfBlockEnd:
      case ValueId::SpanSelfBlockEnd:    return computed::PositionAreaAxis::Block;

      case ValueId::InlineStart:
      case ValueId::SpanInlineStart:
      case ValueId::SelfInlineStart:
      case ValueId::SpanSelfInlineStart:
      case ValueId::InlineEnd:
      case ValueId::SpanInlineEnd:
      case ValueId::SelfInlineEnd:
      case ValueId::SpanSelfInlineEnd:   return computed::PositionAreaAxis::Inline;

      case ValueId::Start:
      case ValueId::SpanStart:
      case ValueId::SelfStart:
      case ValueId::SpanSelfStart:
      case ValueId::End:
      case ValueId::SpanEnd:
      case ValueId::SelfEnd:
      case ValueId::SpanSelfEnd:
      case ValueId::Center:
      case ValueId::SpanAll:             return {};

      default:                           krys_debug_assert_msg(false, "Unreachable"); return {};
    }
  }

  KRYS_NODISCARD static computed::PositionAreaTrack PositionAreaKeywordToTrack(ValueId keyword) noexcept
  {
    switch (keyword)
    {
      case ValueId::Left:
      case ValueId::Top:
      case ValueId::XStart:
      case ValueId::SelfXStart:
      case ValueId::YStart:
      case ValueId::SelfYStart:
      case ValueId::BlockStart:
      case ValueId::SelfBlockStart:
      case ValueId::InlineStart:
      case ValueId::SelfInlineStart:
      case ValueId::Start:
      case ValueId::SelfStart:           return computed::PositionAreaTrack::Start;

      case ValueId::SpanLeft:
      case ValueId::SpanTop:
      case ValueId::SpanXStart:
      case ValueId::SpanSelfXStart:
      case ValueId::SpanYStart:
      case ValueId::SpanSelfYStart:
      case ValueId::SpanBlockStart:
      case ValueId::SpanSelfBlockStart:
      case ValueId::SpanInlineStart:
      case ValueId::SpanSelfInlineStart:
      case ValueId::SpanStart:
      case ValueId::SpanSelfStart:       return computed::PositionAreaTrack::SpanStart;

      case ValueId::Right:
      case ValueId::Bottom:
      case ValueId::XEnd:
      case ValueId::SelfXEnd:
      case ValueId::YEnd:
      case ValueId::SelfYEnd:
      case ValueId::BlockEnd:
      case ValueId::SelfBlockEnd:
      case ValueId::InlineEnd:
      case ValueId::SelfInlineEnd:
      case ValueId::End:
      case ValueId::SelfEnd:             return computed::PositionAreaTrack::End;

      case ValueId::SpanRight:
      case ValueId::SpanBottom:
      case ValueId::SpanXEnd:
      case ValueId::SpanSelfXEnd:
      case ValueId::SpanYEnd:
      case ValueId::SpanSelfYEnd:
      case ValueId::SpanBlockEnd:
      case ValueId::SpanSelfBlockEnd:
      case ValueId::SpanInlineEnd:
      case ValueId::SpanSelfInlineEnd:
      case ValueId::SpanEnd:
      case ValueId::SpanSelfEnd:         return computed::PositionAreaTrack::SpanEnd;

      case ValueId::Center:              return computed::PositionAreaTrack::Center;
      case ValueId::SpanAll:             return computed::PositionAreaTrack::SpanAll;

      default:                           krys_debug_assert_msg(false, "Unreachable"); return computed::PositionAreaTrack::Start;
    }
  }

  KRYS_NODISCARD static computed::PositionAreaSelf PositionAreaKeywordToSelf(ValueId keyword) noexcept
  {
    switch (keyword)
    {
      case ValueId::Left:
      case ValueId::SpanLeft:
      case ValueId::Right:
      case ValueId::SpanRight:
      case ValueId::Top:
      case ValueId::SpanTop:
      case ValueId::Bottom:
      case ValueId::SpanBottom:
      case ValueId::XStart:
      case ValueId::SpanXStart:
      case ValueId::XEnd:
      case ValueId::SpanXEnd:
      case ValueId::YStart:
      case ValueId::SpanYStart:
      case ValueId::YEnd:
      case ValueId::SpanYEnd:
      case ValueId::BlockStart:
      case ValueId::SpanBlockStart:
      case ValueId::BlockEnd:
      case ValueId::SpanBlockEnd:
      case ValueId::InlineStart:
      case ValueId::SpanInlineStart:
      case ValueId::InlineEnd:
      case ValueId::SpanInlineEnd:
      case ValueId::Start:
      case ValueId::SpanStart:
      case ValueId::End:
      case ValueId::SpanEnd:
      case ValueId::Center:
      case ValueId::SpanAll:             return computed::PositionAreaSelf::No;

      case ValueId::SelfXStart:
      case ValueId::SpanSelfXStart:
      case ValueId::SelfXEnd:
      case ValueId::SpanSelfXEnd:
      case ValueId::SelfYStart:
      case ValueId::SpanSelfYStart:
      case ValueId::SelfYEnd:
      case ValueId::SpanSelfYEnd:
      case ValueId::SelfBlockStart:
      case ValueId::SpanSelfBlockStart:
      case ValueId::SelfBlockEnd:
      case ValueId::SpanSelfBlockEnd:
      case ValueId::SelfInlineStart:
      case ValueId::SpanSelfInlineStart:
      case ValueId::SelfInlineEnd:
      case ValueId::SpanSelfInlineEnd:
      case ValueId::SelfStart:
      case ValueId::SpanSelfStart:
      case ValueId::SelfEnd:
      case ValueId::SpanSelfEnd:         return computed::PositionAreaSelf::Yes;

      default:                           krys_debug_assert_msg(false, "Unreachable"); return computed::PositionAreaSelf::No;
    }
  }

  // Expand a one keyword position-area to the equivalent keyword pair value.
  KRYS_NODISCARD static std::pair<ValueId, ValueId> PositionAreaExpandKeyword(ValueId dim) noexcept
  {
    auto maybeAxis = PositionAreaKeywordToAxis(dim);
    if (maybeAxis)
    {
      // Keyword is axis unambiguous, second keyword is span-all.

      // Y/inline axis keyword goes after in the pair.
      auto axis = *maybeAxis;
      if (axis == computed::PositionAreaAxis::Vertical || axis == computed::PositionAreaAxis::Y
          || axis == computed::PositionAreaAxis::Inline)
      {
        return {ValueId::SpanAll, dim};
      }

      return {dim, ValueId::SpanAll};
    }

    // Keyword is axis ambiguous, it's repeated.
    return {dim, dim};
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
                                                   const StyleBuilderState &state) noexcept
  {
    const auto *keywords = std::get_if<specified::PositionAreaKeywords>(&value.Value);
    if (!keywords)
    {
      return keywords::None {};
    }

    // The parsing logic guarantees the keyword pair is in the correct order
    // (horizontal/x/block axis before vertical/Y/inline axis)
    auto dimPair = keywords->Second ? Pair<ValueId, ValueId> {keywords->First.Value, keywords->Second->Value}
                                    : PositionAreaExpandKeyword(keywords->First.Value);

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
    if (const auto &positionTryFallback = state.GetPositionTryFallback())
    {
      auto writingMode = state.Style().GetWritingMode();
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
    auto blockOrXAxisKeyword = css::KeywordForPositionAreaSpan(value.BlockOrXAxis());
    auto inlineOrYAxisKeyword = css::KeywordForPositionAreaSpan(value.InlineOrYAxis());

    auto keywords = specified::MinimalPositionAreaKeywords(blockOrXAxisKeyword, inlineOrYAxisKeyword,
                                                           specified::PositionAreaValueType::Computed);
    krys_debug_assert(keywords);
    css::Serialise(builder, *keywords);
  }
}
