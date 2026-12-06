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

#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/AnchorPositionParsing.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/PositionTryFallbackTactic.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionArea.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Rendering/Style/StyleSelfAlignmentData.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::style
{
  [[maybe_unused]] static bool AxisIsBlockOrX(css::computed::PositionAreaAxis axis)
  {
    switch (axis)
    {
      case css::computed::PositionAreaAxis::Horizontal:
      case css::computed::PositionAreaAxis::X:
      case css::computed::PositionAreaAxis::Block:      return true;

      default:                                          return false;
    }
  }

  [[maybe_unused]] static bool AxisIsInlineOrY(css::computed::PositionAreaAxis axis)
  {
    switch (axis)
    {
      case css::computed::PositionAreaAxis::Vertical:
      case css::computed::PositionAreaAxis::Y:
      case css::computed::PositionAreaAxis::Inline:   return true;

      default:                                        return false;
    }
  }

  KRYS_NODISCARD static ItemPosition Flip(ItemPosition alignment) noexcept
  {
    return ItemPosition::Start == alignment ? ItemPosition::End : ItemPosition::Start;
  }

  // MARK: - Conversion
  KRYS_NODISCARD static Maybe<css::computed::PositionAreaAxis>
    PositionAreaKeywordToAxis(css::ValueId keyword) noexcept
  {
    switch (keyword)
    {
      case css::ValueId::Left:
      case css::ValueId::SpanLeft:
      case css::ValueId::Right:
      case css::ValueId::SpanRight:           return css::computed::PositionAreaAxis::Horizontal;

      case css::ValueId::Top:
      case css::ValueId::SpanTop:
      case css::ValueId::Bottom:
      case css::ValueId::SpanBottom:          return css::computed::PositionAreaAxis::Vertical;

      case css::ValueId::XStart:
      case css::ValueId::SpanXStart:
      case css::ValueId::SelfXStart:
      case css::ValueId::SpanSelfXStart:
      case css::ValueId::XEnd:
      case css::ValueId::SpanXEnd:
      case css::ValueId::SelfXEnd:
      case css::ValueId::SpanSelfXEnd:        return css::computed::PositionAreaAxis::X;

      case css::ValueId::YStart:
      case css::ValueId::SpanYStart:
      case css::ValueId::SelfYStart:
      case css::ValueId::SpanSelfYStart:
      case css::ValueId::YEnd:
      case css::ValueId::SpanYEnd:
      case css::ValueId::SelfYEnd:
      case css::ValueId::SpanSelfYEnd:        return css::computed::PositionAreaAxis::Y;

      case css::ValueId::BlockStart:
      case css::ValueId::SpanBlockStart:
      case css::ValueId::SelfBlockStart:
      case css::ValueId::SpanSelfBlockStart:
      case css::ValueId::BlockEnd:
      case css::ValueId::SpanBlockEnd:
      case css::ValueId::SelfBlockEnd:
      case css::ValueId::SpanSelfBlockEnd:    return css::computed::PositionAreaAxis::Block;

      case css::ValueId::InlineStart:
      case css::ValueId::SpanInlineStart:
      case css::ValueId::SelfInlineStart:
      case css::ValueId::SpanSelfInlineStart:
      case css::ValueId::InlineEnd:
      case css::ValueId::SpanInlineEnd:
      case css::ValueId::SelfInlineEnd:
      case css::ValueId::SpanSelfInlineEnd:   return css::computed::PositionAreaAxis::Inline;

      case css::ValueId::Start:
      case css::ValueId::SpanStart:
      case css::ValueId::SelfStart:
      case css::ValueId::SpanSelfStart:
      case css::ValueId::End:
      case css::ValueId::SpanEnd:
      case css::ValueId::SelfEnd:
      case css::ValueId::SpanSelfEnd:
      case css::ValueId::Center:
      case css::ValueId::SpanAll:             return {};

      default:                                krys_debug_assert_msg(false, "Unreachable"); return {};
    }
  }

  KRYS_NODISCARD static css::computed::PositionAreaTrack
    PositionAreaKeywordToTrack(css::ValueId keyword) noexcept
  {
    switch (keyword)
    {
      case css::ValueId::Left:
      case css::ValueId::Top:
      case css::ValueId::XStart:
      case css::ValueId::SelfXStart:
      case css::ValueId::YStart:
      case css::ValueId::SelfYStart:
      case css::ValueId::BlockStart:
      case css::ValueId::SelfBlockStart:
      case css::ValueId::InlineStart:
      case css::ValueId::SelfInlineStart:
      case css::ValueId::Start:
      case css::ValueId::SelfStart:           return css::computed::PositionAreaTrack::Start;

      case css::ValueId::SpanLeft:
      case css::ValueId::SpanTop:
      case css::ValueId::SpanXStart:
      case css::ValueId::SpanSelfXStart:
      case css::ValueId::SpanYStart:
      case css::ValueId::SpanSelfYStart:
      case css::ValueId::SpanBlockStart:
      case css::ValueId::SpanSelfBlockStart:
      case css::ValueId::SpanInlineStart:
      case css::ValueId::SpanSelfInlineStart:
      case css::ValueId::SpanStart:
      case css::ValueId::SpanSelfStart:       return css::computed::PositionAreaTrack::SpanStart;

      case css::ValueId::Right:
      case css::ValueId::Bottom:
      case css::ValueId::XEnd:
      case css::ValueId::SelfXEnd:
      case css::ValueId::YEnd:
      case css::ValueId::SelfYEnd:
      case css::ValueId::BlockEnd:
      case css::ValueId::SelfBlockEnd:
      case css::ValueId::InlineEnd:
      case css::ValueId::SelfInlineEnd:
      case css::ValueId::End:
      case css::ValueId::SelfEnd:             return css::computed::PositionAreaTrack::End;

      case css::ValueId::SpanRight:
      case css::ValueId::SpanBottom:
      case css::ValueId::SpanXEnd:
      case css::ValueId::SpanSelfXEnd:
      case css::ValueId::SpanYEnd:
      case css::ValueId::SpanSelfYEnd:
      case css::ValueId::SpanBlockEnd:
      case css::ValueId::SpanSelfBlockEnd:
      case css::ValueId::SpanInlineEnd:
      case css::ValueId::SpanSelfInlineEnd:
      case css::ValueId::SpanEnd:
      case css::ValueId::SpanSelfEnd:         return css::computed::PositionAreaTrack::SpanEnd;

      case css::ValueId::Center:              return css::computed::PositionAreaTrack::Center;
      case css::ValueId::SpanAll:             return css::computed::PositionAreaTrack::SpanAll;

      default:                                krys_debug_assert_msg(false, "Unreachable"); return css::computed::PositionAreaTrack::Start;
    }
  }

  KRYS_NODISCARD static css::computed::PositionAreaSelf
    PositionAreaKeywordToSelf(css::ValueId keyword) noexcept
  {
    switch (keyword)
    {
      case css::ValueId::Left:
      case css::ValueId::SpanLeft:
      case css::ValueId::Right:
      case css::ValueId::SpanRight:
      case css::ValueId::Top:
      case css::ValueId::SpanTop:
      case css::ValueId::Bottom:
      case css::ValueId::SpanBottom:
      case css::ValueId::XStart:
      case css::ValueId::SpanXStart:
      case css::ValueId::XEnd:
      case css::ValueId::SpanXEnd:
      case css::ValueId::YStart:
      case css::ValueId::SpanYStart:
      case css::ValueId::YEnd:
      case css::ValueId::SpanYEnd:
      case css::ValueId::BlockStart:
      case css::ValueId::SpanBlockStart:
      case css::ValueId::BlockEnd:
      case css::ValueId::SpanBlockEnd:
      case css::ValueId::InlineStart:
      case css::ValueId::SpanInlineStart:
      case css::ValueId::InlineEnd:
      case css::ValueId::SpanInlineEnd:
      case css::ValueId::Start:
      case css::ValueId::SpanStart:
      case css::ValueId::End:
      case css::ValueId::SpanEnd:
      case css::ValueId::Center:
      case css::ValueId::SpanAll:             return css::computed::PositionAreaSelf::No;

      case css::ValueId::SelfXStart:
      case css::ValueId::SpanSelfXStart:
      case css::ValueId::SelfXEnd:
      case css::ValueId::SpanSelfXEnd:
      case css::ValueId::SelfYStart:
      case css::ValueId::SpanSelfYStart:
      case css::ValueId::SelfYEnd:
      case css::ValueId::SpanSelfYEnd:
      case css::ValueId::SelfBlockStart:
      case css::ValueId::SpanSelfBlockStart:
      case css::ValueId::SelfBlockEnd:
      case css::ValueId::SpanSelfBlockEnd:
      case css::ValueId::SelfInlineStart:
      case css::ValueId::SpanSelfInlineStart:
      case css::ValueId::SelfInlineEnd:
      case css::ValueId::SpanSelfInlineEnd:
      case css::ValueId::SelfStart:
      case css::ValueId::SpanSelfStart:
      case css::ValueId::SelfEnd:
      case css::ValueId::SpanSelfEnd:         return css::computed::PositionAreaSelf::Yes;

      default:                                krys_debug_assert_msg(false, "Unreachable"); return css::computed::PositionAreaSelf::No;
    }
  }

  // Expand a one keyword position-area to the equivalent keyword pair value.
  KRYS_NODISCARD static std::pair<css::ValueId, css::ValueId>
    PositionAreaExpandKeyword(css::ValueId dim) noexcept
  {
    auto maybeAxis = PositionAreaKeywordToAxis(dim);
    if (maybeAxis)
    {
      // Keyword is axis unambiguous, second keyword is span-all.

      // Y/inline axis keyword goes after in the pair.
      auto axis = *maybeAxis;
      if (axis == css::computed::PositionAreaAxis::Vertical || axis == css::computed::PositionAreaAxis::Y
          || axis == css::computed::PositionAreaAxis::Inline)
      {
        return {css::ValueId::SpanAll, dim};
      }

      return {dim, css::ValueId::SpanAll};
    }

    // Keyword is axis ambiguous, it's repeated.
    return {dim, dim};
  }

  // Flip a PositionAreaValue across a logical axis (block or inline), given the current writing mode.
  KRYS_NODISCARD static css::computed::PositionAreaValue
    FlipPositionAreaByLogicalAxis(LogicalBoxAxis flipAxis, css::computed::PositionAreaValue area,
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
  KRYS_NODISCARD static css::computed::PositionAreaValue
    FlipPositionAreaByPhysicalAxis(BoxAxis flipAxis, css::computed::PositionAreaValue area,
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
  KRYS_NODISCARD static css::computed::PositionAreaValue
    MirrorPositionAreaAcrossDiagonal(css::computed::PositionAreaValue area) noexcept
  {
    auto blockOrXSpan = area.BlockOrXAxis();
    auto inlineOrYSpan = area.InlineOrYAxis();

    return {{OppositePositionAreaAxis(inlineOrYSpan.Axis()), inlineOrYSpan.Track(), inlineOrYSpan.Self()},
            {OppositePositionAreaAxis(blockOrXSpan.Axis()), blockOrXSpan.Track(), blockOrXSpan.Self()}};
  }

  css::computed::PositionArea
    CSSValueConversion<css::computed::PositionArea>::operator()(BuilderState &state,
                                                                const css::Value &value) noexcept
  {
    const auto *specified = RequiredDowncast<css::TypedValue<css::specified::PositionArea>>(state, value);
    if (!specified)
    {
      return css::keywords::None {};
    }
    const auto *keywords = std::get_if<css::specified::PositionAreaKeywords>(&specified->Get().Value);
    if (!keywords)
    {
      return css::keywords::None {};
    }

    // The parsing logic guarantees the keyword pair is in the correct order
    // (horizontal/x/block axis before vertical/Y/inline axis)
    auto dimPair = keywords->Second
                     ? Pair<css::ValueId, css::ValueId> {keywords->First.Value, keywords->Second->Value}
                     : PositionAreaExpandKeyword(keywords->First.Value);

    auto dim1Axis = PositionAreaKeywordToAxis(dimPair.first);
    auto dim2Axis = PositionAreaKeywordToAxis(dimPair.second);

    // If both keyword axes are ambiguous, the first one is block axis and second one
    // is inline axis. If only one keyword axis is ambiguous, its axis is the opposite
    // of the other keyword's axis.
    if (!dim1Axis && !dim2Axis)
    {
      dim1Axis = css::computed::PositionAreaAxis::Block;
      dim2Axis = css::computed::PositionAreaAxis::Inline;
    }
    else if (!dim1Axis)
    {
      dim1Axis = OppositePositionAreaAxis(*dim2Axis);
    }
    else if (!dim2Axis)
    {
      dim2Axis = OppositePositionAreaAxis(*dim1Axis);
    }

    css::computed::PositionAreaValue area {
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
          case css::computed::PositionTryFallbackTactic::FlipBlock:
            area = FlipPositionAreaByLogicalAxis(LogicalBoxAxis::Block, area, writingMode);
            break;
          case css::computed::PositionTryFallbackTactic::FlipInline:
            area = FlipPositionAreaByLogicalAxis(LogicalBoxAxis::Inline, area, writingMode);
            break;
          case css::computed::PositionTryFallbackTactic::FlipX:
            area = FlipPositionAreaByPhysicalAxis(BoxAxis::Horizontal, area, writingMode);
            break;
          case css::computed::PositionTryFallbackTactic::FlipY:
            area = FlipPositionAreaByPhysicalAxis(BoxAxis::Vertical, area, writingMode);
            break;
          case css::computed::PositionTryFallbackTactic::FlipStart:
            area = MirrorPositionAreaAcrossDiagonal(area);
            break;
        }
      }
    }

    return area;
  }

  KRYS_NODISCARD static css::ValueId KeywordForPositionAreaSpan(css::computed::PositionAreaSpan span) noexcept
  {
    auto axis = span.Axis();
    auto track = span.Track();
    auto self = span.Self();

    switch (axis)
    {
      case css::computed::PositionAreaAxis::Horizontal:
        krys_debug_assert(self == css::computed::PositionAreaSelf::No);
        switch (track)
        {
          case css::computed::PositionAreaTrack::Start:     return css::ValueId::Left;
          case css::computed::PositionAreaTrack::SpanStart: return css::ValueId::SpanLeft;
          case css::computed::PositionAreaTrack::End:       return css::ValueId::Right;
          case css::computed::PositionAreaTrack::SpanEnd:   return css::ValueId::SpanRight;
          case css::computed::PositionAreaTrack::Center:    return css::ValueId::Center;
          case css::computed::PositionAreaTrack::SpanAll:   return css::ValueId::SpanAll;
          default:                                          krys_debug_assert_msg(false, "Unreachable"); return css::ValueId::Left;
        }

      case css::computed::PositionAreaAxis::Vertical:
        krys_debug_assert(self == css::computed::PositionAreaSelf::No);
        switch (track)
        {
          case css::computed::PositionAreaTrack::Start:     return css::ValueId::Top;
          case css::computed::PositionAreaTrack::SpanStart: return css::ValueId::SpanTop;
          case css::computed::PositionAreaTrack::End:       return css::ValueId::Bottom;
          case css::computed::PositionAreaTrack::SpanEnd:   return css::ValueId::SpanBottom;
          case css::computed::PositionAreaTrack::Center:    return css::ValueId::Center;
          case css::computed::PositionAreaTrack::SpanAll:   return css::ValueId::SpanAll;
          default:                                          krys_debug_assert_msg(false, "Unreachable"); return css::ValueId::Top;
        }

      case css::computed::PositionAreaAxis::X:
        switch (track)
        {
          case css::computed::PositionAreaTrack::Start:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::XStart
                                                               : css::ValueId::SelfXStart;
          case css::computed::PositionAreaTrack::SpanStart:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::SpanXStart
                                                               : css::ValueId::SpanSelfXStart;
          case css::computed::PositionAreaTrack::End:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::XEnd : css::ValueId::SelfXEnd;
          case css::computed::PositionAreaTrack::SpanEnd:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::SpanXEnd
                                                               : css::ValueId::SpanSelfXEnd;
          case css::computed::PositionAreaTrack::Center:  return css::ValueId::Center;
          case css::computed::PositionAreaTrack::SpanAll: return css::ValueId::SpanAll;
          default:                                        krys_debug_assert_msg(false, "Unreachable"); return css::ValueId::XStart;
        }

      case css::computed::PositionAreaAxis::Y:
        switch (track)
        {
          case css::computed::PositionAreaTrack::Start:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::YStart
                                                               : css::ValueId::SelfYStart;
          case css::computed::PositionAreaTrack::SpanStart:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::SpanYStart
                                                               : css::ValueId::SpanSelfYStart;
          case css::computed::PositionAreaTrack::End:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::YEnd : css::ValueId::SelfYEnd;
          case css::computed::PositionAreaTrack::SpanEnd:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::SpanYEnd
                                                               : css::ValueId::SpanSelfYEnd;
          case css::computed::PositionAreaTrack::Center:  return css::ValueId::Center;
          case css::computed::PositionAreaTrack::SpanAll: return css::ValueId::SpanAll;
          default:                                        krys_debug_assert_msg(false, "Unreachable"); return css::ValueId::YStart;
        }

      case css::computed::PositionAreaAxis::Block:
        switch (track)
        {
          case css::computed::PositionAreaTrack::Start:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::BlockStart
                                                               : css::ValueId::SelfBlockStart;
          case css::computed::PositionAreaTrack::SpanStart:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::SpanBlockStart
                                                               : css::ValueId::SpanSelfBlockStart;
          case css::computed::PositionAreaTrack::End:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::BlockEnd
                                                               : css::ValueId::SelfBlockEnd;
          case css::computed::PositionAreaTrack::SpanEnd:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::SpanBlockEnd
                                                               : css::ValueId::SpanSelfBlockEnd;
          case css::computed::PositionAreaTrack::Center:  return css::ValueId::Center;
          case css::computed::PositionAreaTrack::SpanAll: return css::ValueId::SpanAll;
          default:                                        krys_debug_assert_msg(false, "Unreachable"); return css::ValueId::BlockStart;
        }

      case css::computed::PositionAreaAxis::Inline:
        switch (track)
        {
          case css::computed::PositionAreaTrack::Start:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::InlineStart
                                                               : css::ValueId::SelfInlineStart;
          case css::computed::PositionAreaTrack::SpanStart:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::SpanInlineStart
                                                               : css::ValueId::SpanSelfInlineStart;
          case css::computed::PositionAreaTrack::End:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::InlineEnd
                                                               : css::ValueId::SelfInlineEnd;
          case css::computed::PositionAreaTrack::SpanEnd:
            return self == css::computed::PositionAreaSelf::No ? css::ValueId::SpanInlineEnd
                                                               : css::ValueId::SpanSelfInlineEnd;
          case css::computed::PositionAreaTrack::Center:  return css::ValueId::Center;
          case css::computed::PositionAreaTrack::SpanAll: return css::ValueId::SpanAll;
          default:                                        krys_debug_assert_msg(false, "Unreachable"); return css::ValueId::InlineStart;
        }
    }

    krys_debug_assert_msg(false, "Unreachable");
    return css::ValueId::Left;
  }

  Ref<css::Value> CSSValueCreation<css::computed::PositionArea>::operator()(
    css::ValuePool &pool, const RenderStyle &style, const css::computed::PositionArea &value) noexcept
  {
    if (auto area = value.TryValue())
    {
      return CreateCSSValue(pool, style, *area);
    }
    return css::TypedValue<css::specified::PositionArea>::Create(
      css::specified::PositionArea {css::keywords::None {}});
  }

  Ref<css::Value> CSSValueCreation<css::computed::PositionAreaValue>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::PositionAreaValue &value) noexcept
  {
    auto blockOrXAxisKeyword = KeywordForPositionAreaSpan(value.BlockOrXAxis());
    auto inlineOrYAxisKeyword = KeywordForPositionAreaSpan(value.InlineOrYAxis());

    auto keywords = css::parse_property::MinimalPositionAreaKeywords(
      blockOrXAxisKeyword, inlineOrYAxisKeyword, css::parse_property::ValueType::Computed);
    krys_debug_assert(keywords);
    return css::TypedValue<css::specified::PositionArea>::Create(css::specified::PositionArea {*keywords});
  }

  // MARK: - Serialization
  void Serialiser<css::computed::PositionAreaValue>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &,
    const css::computed::PositionAreaValue &value) noexcept
  {
    auto blockOrXAxisKeyword = KeywordForPositionAreaSpan(value.BlockOrXAxis());
    auto inlineOrYAxisKeyword = KeywordForPositionAreaSpan(value.InlineOrYAxis());

    auto keywords = css::parse_property::MinimalPositionAreaKeywords(
      blockOrXAxisKeyword, inlineOrYAxisKeyword, css::parse_property::ValueType::Computed);
    krys_debug_assert(keywords);
    css::Serialise(builder, context, *keywords);
  }
}

namespace krys::web::css::computed
{
  PositionAreaValue::PositionAreaValue(PositionAreaSpan blockOrXAxis, PositionAreaSpan inlineOrYAxis) noexcept
      : _blockOrXAxis(blockOrXAxis), _inlineOrYAxis(inlineOrYAxis)
  {
    krys_debug_assert(style::AxisIsBlockOrX(_blockOrXAxis.Axis()));
    krys_debug_assert(style::AxisIsInlineOrY(_inlineOrYAxis.Axis()));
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

  ItemPosition PositionAreaValue::DefaultAlignmentForAxis(BoxAxis physicalAxis,
                                                          WritingMode containerWritingMode,
                                                          WritingMode selfWritingMode) const noexcept
  {
    auto relevantSpan = SpanForAxis(physicalAxis, containerWritingMode, selfWritingMode);

    ItemPosition alignment {ItemPosition::Start};
    switch (relevantSpan.Track())
    {
      case PositionAreaTrack::Start:
      case PositionAreaTrack::SpanStart: alignment = ItemPosition::End; break;
      case PositionAreaTrack::End:
      case PositionAreaTrack::SpanEnd:   alignment = ItemPosition::Start; break;
      case PositionAreaTrack::Center:    return ItemPosition::Center;
      case PositionAreaTrack::SpanAll:   return ItemPosition::AnchorCenter;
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
      return shouldFlip ? style::Flip(alignment) : alignment;
    }

    krys_debug_assert(PositionAreaAxis::Horizontal == axis || PositionAreaAxis::Vertical == axis);

    if ((PositionAreaAxis::Horizontal == axis) == containerWritingMode.IsHorizontal())
    {
      return containerWritingMode.IsInlineFlipped() ? style::Flip(alignment) : alignment;
    }
    return containerWritingMode.IsBlockFlipped() ? style::Flip(alignment) : alignment;
  }
}
