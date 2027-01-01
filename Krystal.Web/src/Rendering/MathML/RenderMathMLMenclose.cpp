/*
 * Copyright (C) 2014 Gurpreet Kaur (k.gurpreet@samsung.com). All rights reserved.
 * Copyright (C) 2016 Igalia S.L.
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/MathML/RenderMathMLMenclose.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Painting/Math/MathPainter.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include <algorithm>
#include <numbers>

namespace krys::web
{
  using Notation = MathMLMencloseElement::MencloseNotationFlag;

  namespace
  {
    // The MathML in HTML5 implementation note suggests drawing the left part of longdiv with a parenthesis.
    // For now, we use a Bezier curve and this somewhat arbitrary value.
    constexpr uint16 LongDivLeftSpace = 10;
  }

  RenderMathMLMenclose::RenderMathMLMenclose(MathMLMencloseElement &element,
                                             css::ComputedStyle &&style) noexcept
      : RenderMathMLRow(Type::MathMLMenclose, element, krys::move(style))
  {
    krys_debug_assert(IsRenderMathMLMenclose());
  }

  RenderMathMLMenclose::~RenderMathMLMenclose() noexcept = default;

  // This arbitrary thickness value is used for the parameter \xi_8 from the MathML in HTML5 implementation
  // note. For now, we take:
  // - OverbarVerticalGap = UnderbarVerticalGap = 3\xi_8
  // - OverbarRuleThickness = UnderbarRuleThickness = \xi_8
  // - OverbarExtraAscender = UnderbarExtraAscender = \xi_8
  // FIXME: OverBar and UnderBar parameters should be read from the MATH tables.
  // See https://bugs.webkit.org/show_bug.cgi?id=122297
  LayoutUnit RenderMathMLMenclose::RuleThickness() const noexcept
  {
    return LayoutUnit(0.05f * Style().GetFontCascade().Size());
  }

  RenderMathMLMenclose::SpaceAroundContent
    RenderMathMLMenclose::GetSpaceAroundContent(LayoutUnit contentWidth,
                                                LayoutUnit contentHeight) const noexcept
  {
    SpaceAroundContent space;
    space.Right = 0;
    space.Top = 0;
    space.Bottom = 0;
    space.Left = 0;

    LayoutUnit thickness = RuleThickness();
    // In the MathML in HTML5 implementation note, the "left" notation is described as follows:
    // - left side is 3\xi_8 padding + \xi_8 border + \xi_8 margin = 5\xi_8
    // - top space is Overbar Vertical Gap + Overbar Rule Thickness = 3\xi_8 + \xi_8 = 4\xi_8
    // - bottom space is Underbar Vertical Gap + Underbar Rule Thickness = 3\xi_8 + \xi_8 = 4\xi_8
    // The "right" notation is symmetric.
    if (HasNotation(Notation::Left))
    {
      space.Left = std::max(space.Left, 5 * thickness);
    }
    if (HasNotation(Notation::Right))
    {
      space.Right = std::max(space.Right, 5 * thickness);
    }
    if (HasNotation(Notation::Left) || HasNotation(Notation::Right))
    {
      LayoutUnit extraSpace = 4 * thickness;
      space.Top = std::max(space.Top, extraSpace);
      space.Bottom = std::max(space.Bottom, extraSpace);
    }

    // In the MathML in HTML5 implementation note, the "top" notation is described as follows:
    // - left and right space are 4\xi_8
    // - top side is Vertical Gap + Rule Thickness + Extra Ascender = 3\xi_8 + \xi_8 + \xi_8 = 5\xi_8
    // The "bottom" notation is symmetric.
    if (HasNotation(Notation::Top))
    {
      space.Top = std::max(space.Top, 5 * thickness);
    }
    if (HasNotation(Notation::Bottom))
    {
      space.Bottom = std::max(space.Bottom, 5 * thickness);
    }
    if (HasNotation(Notation::Top) || HasNotation(Notation::Bottom))
    {
      LayoutUnit extraSpace = 4 * thickness;
      space.Left = std::max(space.Left, extraSpace);
      space.Right = std::max(space.Right, extraSpace);
    }

    // For longdiv, we use our own rules for now:
    // - top space is like "top" notation
    // - bottom space is like "bottom" notation
    // - right space is like "right" notation
    // - left space is longDivLeftSpace * \xi_8
    if (HasNotation(Notation::LongDiv))
    {
      space.Top = std::max(space.Top, 5 * thickness);
      space.Bottom = std::max(space.Bottom, 5 * thickness);
      space.Left = std::max(space.Left, LongDivLeftSpace * thickness);
      space.Right = std::max(space.Right, 4 * thickness);
    }

    // In the MathML in HTML5 implementation note, the "rounded" notation is described as follows:
    // - top/bottom/left/right side have 3\xi_8 padding + \xi_8 border + \xi_8 margin = 5\xi_8
    if (HasNotation(Notation::RoundedBox))
    {
      LayoutUnit extraSpace = 5 * thickness;
      space.Left = std::max(space.Left, extraSpace);
      space.Right = std::max(space.Right, extraSpace);
      space.Top = std::max(space.Top, extraSpace);
      space.Bottom = std::max(space.Bottom, extraSpace);
    }

    // In the MathML in HTML5 implementation note, the "rounded" notation is described as follows:
    // - top/bottom/left/right spaces are \xi_8/2
    if (HasNotation(Notation::UpDiagonalStrike) || HasNotation(Notation::DownDiagonalStrike))
    {
      LayoutUnit extraSpace = thickness / 2;
      space.Left = std::max(space.Left, extraSpace);
      space.Right = std::max(space.Right, extraSpace);
      space.Top = std::max(space.Top, extraSpace);
      space.Bottom = std::max(space.Bottom, extraSpace);
    }

    // In the MathML in HTML5 implementation note, the "circle" notation is described as follows:
    // - We draw the ellipse of axes the axes of symmetry of this ink box
    // - The radii of the ellipse are \sqrt{2}contentWidth/2 and \sqrt{2}contentHeight/2
    // - The thickness of the ellipse is \xi_8
    // - We add extra margin of \xi_8
    // Then for example the top space is \sqrt{2}contentHeight/2 - contentHeight/2 + \xi_8/2 + \xi_8.
    if (HasNotation(Notation::Circle))
    {
      LayoutUnit extraSpace {(contentWidth * (std::numbers::sqrt2_v<float> - 1) + 3 * thickness) / 2};
      space.Left = std::max(space.Left, extraSpace);
      space.Right = std::max(space.Right, extraSpace);
      extraSpace = (contentHeight * (std::numbers::sqrt2_v<float> - 1) + 3 * thickness) / 2;
      space.Top = std::max(space.Top, extraSpace);
      space.Bottom = std::max(space.Bottom, extraSpace);
    }

    // In the MathML in HTML5 implementation note, the "vertical" and "horizontal" notations do not add space
    // around the content.

    return space;
  }

  void RenderMathMLMenclose::ComputePreferredLogicalWidths() noexcept
  {
    krys_debug_assert(NeedsPreferredLogicalWidthsUpdate());

    LayoutUnit preferredWidth = PreferredLogicalWidthOfRowItems();
    SpaceAroundContent space = GetSpaceAroundContent(preferredWidth, 0);
    preferredWidth += space.Left + space.Right;
    _maxPreferredLogicalWidth = _minPreferredLogicalWidth = preferredWidth;

    auto sizes = SizeAppliedToMathContentFor(LayoutPhase::CalculatePreferredLogicalWidth);
    ApplySizeToMathContent(LayoutPhase::CalculatePreferredLogicalWidth, sizes);

    AdjustPreferredLogicalWidthsForBorderAndPadding();

    ClearNeedsPreferredWidthsUpdate();
  }

  void RenderMathMLMenclose::LayoutBlock(RelayoutChildren relayoutChildren, LayoutUnit) noexcept
  {
    krys_debug_assert(NeedsLayout());

    InsertPositionedChildrenIntoContainingBlock();

    if (relayoutChildren == RelayoutChildren::No && SimplifiedLayout())
    {
      return;
    }

    LayoutFloatingChildren();

    RecomputeLogicalWidth();
    ComputeAndSetBlockDirectionMarginsOfChildren();

    LayoutUnit contentWidth, contentAscent, contentDescent;
    StretchVerticalOperatorsAndLayoutChildren();
    GetContentBoundingBox(contentWidth, contentAscent, contentDescent);
    LayoutRowItems(contentWidth, contentAscent);

    SpaceAroundContent space = GetSpaceAroundContent(contentWidth, contentAscent + contentDescent);
    SetLogicalWidth(space.Left + contentWidth + space.Right);
    SetLogicalHeight(space.Top + contentAscent + contentDescent + space.Bottom);
    ShiftInFlowChildren(space.Left, space.Top);

    _contentRect = LayoutRect(space.Left, space.Top, contentWidth, contentAscent + contentDescent);

    auto sizes = SizeAppliedToMathContentFor(LayoutPhase::Layout);
    auto shift = ApplySizeToMathContent(LayoutPhase::Layout, sizes);
    ShiftInFlowChildren(shift, 0);

    AdjustLayoutForBorderAndPadding();
    _contentRect.MoveBy(LayoutPoint(BorderLeft() + PaddingLeft(), BorderAndPaddingBefore()));

    LayoutOutOfFlowBoxesAndOverflow(relayoutChildren);
  }

  void RenderMathMLMenclose::Paint(PaintInfo &info, const LayoutPoint &paintOffset) noexcept
  {
    RenderMathMLRow::Paint(info, paintOffset);

    if (info.Context().PaintingDisabled() || info.Phase != PaintPhase::Foreground
        || css::used::Visibility(Style()) != css::computed::Visibility::Visible)
    {
      return;
    }

    auto content = _contentRect;
    content.MoveBy(paintOffset + Location());
    painting::PaintMencloseNotations(info.Context(), Downcast<MathMLMencloseElement>(GetElement()), Style(),
                                     content);
  }
}
