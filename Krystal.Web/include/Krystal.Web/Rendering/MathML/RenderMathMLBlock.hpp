/*
 * Copyright (C) 2010 Alex Milowski (alex@milowski.com). All rights reserved.
 * Copyright (C) 2012 David Barton (dbarton@mathscribe.com). All rights reserved.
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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTable.hpp"

namespace krys::web
{
  class MathMLPresentationElement;
  class RenderMathMLOperator;

  /// @brief The base of the MathML renderers: a block whose children are all block-level, laid out by the
  /// layout of its element.
  class RenderMathMLBlock : public RenderBlock
  {
    KRYS_NON_COPY_MOVABLE(RenderMathMLBlock);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(RenderMathMLBlock);

  public:
    RenderMathMLBlock(Type type, web::MathMLPresentationElement &container,
                      css::ComputedStyle &&style) noexcept;

    RenderMathMLBlock(Type type, Document &document, css::ComputedStyle &&style) noexcept;

    ~RenderMathMLBlock() noexcept override;

    KRYS_NODISCARD bool IsChildAllowed(const RenderObject &child,
                                       const css::ComputedStyle &) const noexcept override;

    // MathML defines an "embellished operator" as roughly an <mo> that may have subscripts,
    // superscripts, underscripts, overscripts, or a denominator (as in d/dx, where "d" is some
    // differential operator). The padding, precedence, and stretchiness of the base <mo> should
    // apply to the embellished operator as a whole. unembellishedOperator() checks for being an
    // embellished operator, and omits any embellishments.
    // FIXME: We don't yet handle all the cases in the MathML spec. See
    // https://bugs.webkit.org/show_bug.cgi?id=78617.
    KRYS_NODISCARD virtual RenderMathMLOperator *UnembellishedOperator() const noexcept
    {
      return nullptr;
    }

    KRYS_NODISCARD utf8_stringview RenderName() const noexcept override
    {
      return u8"RenderMathMLBlock";
    }

  protected:
    void StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept override;

    /// @brief The default rule thickness, for fonts without a MATH table.
    /// @see https://w3c.github.io/mathml-core/#dfn-default-rule-thickness
    KRYS_NODISCARD LayoutUnit RuleThicknessFallback() const noexcept;

    KRYS_NODISCARD LayoutUnit MathAxisHeight() const noexcept;

    KRYS_NODISCARD LayoutUnit MirrorIfNeeded(LayoutUnit horizontalOffset,
                                             LayoutUnit boxWidth = 0_lu) const noexcept;

    KRYS_NODISCARD LayoutUnit MirrorIfNeeded(LayoutUnit horizontalOffset,
                                             const RenderBox &child) const noexcept;

    KRYS_NODISCARD static LayoutUnit AscentForChild(const RenderBox &child) noexcept;

    void LayoutBlock(RelayoutChildren relayoutChildren,
                     LayoutUnit pageLogicalHeight = 0_lu) noexcept override;

    void ComputeAndSetBlockDirectionMarginsOfChildren() noexcept;

    void InsertPositionedChildrenIntoContainingBlock() noexcept;

    void LayoutFloatingChildren() noexcept;

    /// @brief Finishes a layout once the in-flow children are placed.
    void LayoutOutOfFlowBoxesAndOverflow(RelayoutChildren relayoutChildren) noexcept;

    void ShiftInFlowChildren(LayoutUnit left, LayoutUnit top) noexcept;

    void AdjustPreferredLogicalWidthsForBorderAndPadding() noexcept;

    void AdjustLayoutForBorderAndPadding() noexcept;

    enum class LayoutPhase : uint8
    {
      CalculatePreferredLogicalWidth,
      Layout,
    };

    struct SizeAppliedToMathContent
    {
      Maybe<LayoutUnit> LogicalWidth;
      Maybe<LayoutUnit> LogicalHeight;
    };

    // Retrieve the specified (and supported) CSS width/height to apply to math
    // content box, if any.
    KRYS_NODISCARD SizeAppliedToMathContent SizeAppliedToMathContentFor(LayoutPhase phase) const noexcept;

    // Whether math content should be centered on the inline axis if a different size is specified by the
    // user.
    KRYS_NODISCARD virtual bool IsMathContentCentered() const noexcept
    {
      return false;
    }

    // Apply the specified CSS width/height to the math content box and return inline shift for further
    // adjustments.
    LayoutUnit ApplySizeToMathContent(LayoutPhase phase, const SizeAppliedToMathContent &sizes) noexcept;

  private:
    KRYS_NODISCARD bool CanDropAnonymousBlockChild() const noexcept final
    {
      return false;
    }

    void LayoutItems(RelayoutChildren relayoutChildren) noexcept;
  };

  /// @brief The renderer of `<mtable>`: a table centred on the math axis.
  class RenderMathMLTable final : public RenderTable
  {
    KRYS_NON_COPY_MOVABLE(RenderMathMLTable);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(RenderMathMLTable);

  public:
    RenderMathMLTable(MathMLElement &element, css::ComputedStyle &&style) noexcept;

    ~RenderMathMLTable() noexcept override;

    KRYS_NODISCARD utf8_stringview RenderName() const noexcept final
    {
      return u8"RenderMathMLTable";
    }

  private:
    KRYS_NODISCARD Maybe<LayoutUnit> FirstLineBaseline() const noexcept final;
  };

  /// @brief Resolves the MathML length @p length against @p style.
  /// @param referenceValue What percentages and unitless values are relative to, and the result if @p length
  /// failed to parse.
  KRYS_NODISCARD LayoutUnit ToUserUnits(const MathMLElement::Length &length, const css::ComputedStyle &style,
                                        LayoutUnit referenceValue) noexcept;
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::RenderMathMLBlock)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsRenderMathMLBlock();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::RenderMathMLTable)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsRenderMathMLTable();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
