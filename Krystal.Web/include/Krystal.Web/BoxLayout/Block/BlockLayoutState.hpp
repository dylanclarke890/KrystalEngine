/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Floats/PlacedFloats.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextBoxEdge.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::layout
{
  class Box;
  class FloatingContext;
  struct HorizontalConstraints;

  /// @brief Block level information shared across child inline formatting contexts.
  class BlockLayoutState
  {
  public:
    struct LineClamp
    {
      size_t MaximumLines {0};
      bool ShouldDiscardOverflow {false};
    };

    enum class TextBoxTrimSide : uint8
    {
      Start,
      End,
    };

    using TextBoxTrim = EnumSet<TextBoxTrimSide>;

    struct MarginState
    {
      void ResetBeforeSideOfBlock() noexcept
      {
        krys_debug_assert(AtBeforeSideOfBlock);
        AtBeforeSideOfBlock = {};
      }

      void ResetMarginValues() noexcept
      {
        PositiveMargin = 0_lu;
        NegativeMargin = 0_lu;
        ContentOffsetAfterSelfCollapsingBlock = 0_lu;
      }

      KRYS_NODISCARD LayoutUnit Margin() const noexcept
      {
        return PositiveMargin - NegativeMargin;
      }

      /// @brief How far down the margins push the content after them: not at all if they collapse with the
      /// block container's top margin.
      KRYS_NODISCARD LayoutUnit MarginBeforeContent() const noexcept
      {
        return AtBeforeSideOfBlock && CanCollapseMarginBeforeWithChildren ? 0_lu : Margin();
      }

      // FIXME: This tracks RenderBlockFlow's MarginInfo for now.
      bool CanCollapseWithChildren : 1 {false};
      bool CanCollapseMarginBeforeWithChildren : 1 {false};
      bool CanCollapseMarginAfterWithChildren : 1 {false};
      bool QuirkContainer : 1 {false};
      bool AtBeforeSideOfBlock : 1 {true};
      bool AtAfterSideOfBlock : 1 {false};
      bool HasMarginBeforeQuirk : 1 {false};
      bool HasMarginAfterQuirk : 1 {false};
      bool DeterminedMarginBeforeQuirk : 1 {false};
      LayoutUnit PositiveMargin;
      LayoutUnit NegativeMargin;
      // This tracks the offset initiated by a self collapsing block when "next line top position" diverges
      // from "current line's bottom". See the last paragraph at
      // https://www.w3.org/TR/CSS22/box.html#collapsing-margins
      LayoutUnit ContentOffsetAfterSelfCollapsingBlock;
    };

    /// @brief Where a line has been laid out, with the margins right above it. One with no content can still
    /// have floats.
    struct LineExtent
    {
      LayoutUnit Top;
      LayoutUnit Height;
      LayoutUnit MarginBefore;
      bool HasContent {true};

      /// @brief Whether it's the first with content, and didn't fit beside the floats further up.
      bool IsBelowFloats {false};
    };

    /// @brief Finds where a line goes in the block direction: where it's been laid out, or elsewhere, for it
    /// to be laid out there, or null for it to be laid out again where it is.
    using LinePlacement = Func<Maybe<LayoutUnit>(const LineExtent &)>;

    /// @brief Finds which sides a line that's laid out from an offset on has trimmed, whether or not it's the
    /// first or last formatted line.
    using LineTrim = Func<TextBoxTrim(LayoutUnit)>;

    /// @brief Lays out a float that has been given a position, moving it to where it goes from there.
    using FloatPlacement = Func<void(const Box &, const FloatingContext &, const HorizontalConstraints &)>;

  private:
    PlacedFloats &_placedFloats;
    Maybe<LineClamp> _lineClamp;
    TextBoxTrim _textBoxTrim;
    css::computed::TextBoxEdge _textBoxEdge;
    Maybe<LayoutUnit> _intrusiveInitialLetterLogicalBottom;
    MarginState _marginState;
    LinePlacement _linePlacement;
    LineTrim _lineTrim;
    TextBoxTrim _currentLineTrim;
    FloatPlacement _floatPlacement;

  public:
    BlockLayoutState(PlacedFloats &placedFloats, MarginState marginState, Maybe<LineClamp> lineClamp = null,
                     TextBoxTrim textBoxTrim = {},
                     css::computed::TextBoxEdge textBoxEdge = css::keywords::Auto {},
                     Maybe<LayoutUnit> intrusiveInitialLetterLogicalBottom = null) noexcept
        : _placedFloats(placedFloats), _lineClamp(lineClamp), _textBoxTrim(textBoxTrim),
          _textBoxEdge(textBoxEdge),
          _intrusiveInitialLetterLogicalBottom(intrusiveInitialLetterLogicalBottom), _marginState(marginState)
    {
    }

    KRYS_NODISCARD PlacedFloats &GetPlacedFloats() noexcept
    {
      return _placedFloats;
    }

    KRYS_NODISCARD const PlacedFloats &GetPlacedFloats() const noexcept
    {
      return _placedFloats;
    }

    KRYS_NODISCARD Maybe<LineClamp> GetLineClamp() const noexcept
    {
      return _lineClamp;
    }

    KRYS_NODISCARD TextBoxTrim GetTextBoxTrim() const noexcept
    {
      return _textBoxTrim;
    }

    KRYS_NODISCARD css::computed::TextBoxEdge GetTextBoxEdge() const noexcept
    {
      return _textBoxEdge;
    }

    KRYS_NODISCARD Maybe<LayoutUnit> IntrusiveInitialLetterLogicalBottom() const noexcept
    {
      return _intrusiveInitialLetterLogicalBottom;
    }

    KRYS_NODISCARD MarginState &GetMarginState() noexcept
    {
      return _marginState;
    }

    KRYS_NODISCARD const MarginState &GetMarginState() const noexcept
    {
      return _marginState;
    }

    /// @brief What finds where the lines go, if they don't just follow each other: in a flow that breaks into
    /// columns.
    KRYS_NODISCARD const LinePlacement &GetLinePlacement() const noexcept
    {
      return _linePlacement;
    }

    void SetLinePlacement(LinePlacement linePlacement) noexcept
    {
      _linePlacement = krys::move(linePlacement);
    }

    /// @brief The sides that the line being laid out has trimmed as `SetLineTrim`'s finder has it.
    KRYS_NODISCARD TextBoxTrim CurrentLineTrim() const noexcept
    {
      return _currentLineTrim;
    }

    void SetLineTrim(LineTrim lineTrim) noexcept
    {
      _lineTrim = krys::move(lineTrim);
    }

    /// @brief Starts laying out a line from @p top on.
    void BeginLine(LayoutUnit top) noexcept
    {
      if (_lineTrim)
      {
        _currentLineTrim = _lineTrim(top);
      }
    }

    /// @brief What finds where the floats go, in a flow that breaks into columns.
    KRYS_NODISCARD const FloatPlacement &GetFloatPlacement() const noexcept
    {
      return _floatPlacement;
    }

    void SetFloatPlacement(FloatPlacement floatPlacement) noexcept
    {
      _floatPlacement = krys::move(floatPlacement);
    }
  };
}
