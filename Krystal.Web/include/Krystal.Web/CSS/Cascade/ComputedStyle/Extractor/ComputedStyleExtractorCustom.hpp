/*
 * Copyright (C) 2004 Zack Rusin <zack@kde.org>
 * Copyright (C) 2004-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alexey Proskuryakov <ap@webkit.org>
 * Copyright (C) 2007 Nicholas Shanks <webkit@nickshanks.com>
 * Copyright (C) 2011 Sencha, Inc. All rights reserved.
 * Copyright (C) 2013 Adobe Systems Incorporated. All rights reserved.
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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderRadius.hpp"
#include "Krystal.Web/CSS/Borders/Specified/Types/BorderRadius.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Extractor/ComputedStyleExtractorGenerated.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Extractor/ComputedStyleExtractorState.hpp"
#include "Krystal.Web/CSS/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/CSS/Content/Computed/ContentQueries.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/Fonts/FontSelectionValueInlines.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridTemplateList.hpp"
#include "Krystal.Web/CSS/Grid/OrderedNamedLinesCollector.hpp"
#include "Krystal.Web/CSS/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/CSS/Motion/Computed/MotionQueries.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Properties/PropertyShorthandFunctions.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/CSS/Transforms/TransformResolver.hpp"
#include "Krystal.Web/CSS/Values/Computed/CoordinatedValueListValue.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Painting/Effects/TransformOperationData.hpp"
#include "Krystal.Web/Painting/Placement/UsedValues.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderTransformData.hpp"
#include <algorithm>

namespace krys::web::css
{
  // Custom handling of computed value extraction.
  class ComputedStyleExtractorCustom
  {
  public:
#define KRYS_DECLARE_EXTRACTOR_CUSTOM(name)                                                                  \
  static void Extract##name##Serialisation(ComputedStyleExtractorState &, StringBuilder &) noexcept

    KRYS_DECLARE_EXTRACTOR_CUSTOM(Direction);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(WritingMode);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(Content);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(CaretColor);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(LetterSpacing);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(WordSpacing);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(LineHeight);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(FontSize);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(Top);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(Right);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(Bottom);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(Left);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(MarginTop);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(MarginRight);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(MarginBottom);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(MarginLeft);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(PaddingTop);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(PaddingRight);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(PaddingBottom);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(PaddingLeft);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(Height);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(Width);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(MinHeight);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(MinWidth);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(Transform);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(BorderImageWidth);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(Translate);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(TransformOrigin);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(PerspectiveOrigin);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(Scale);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(Rotate);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(GridAutoFlow);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(GridTemplateColumns);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(GridTemplateRows);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(AnimationDuration);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(Color);

    // MARK: Shorthands

    KRYS_DECLARE_EXTRACTOR_CUSTOM(AnimationShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(AnimationRangeShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(BackgroundShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(BackgroundPositionShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(BlockStepShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(BorderShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(BorderBlockShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(BorderImageShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(BorderInlineShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(BorderRadiusShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(ColumnsShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(ContainerShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(FlexFlowShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(FontShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(FontSynthesisShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(FontVariantShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(LineClampShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(MaskShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(MaskBorderShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(MaskPositionShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(OffsetShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(GlyphOrientationVerticalShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(PageBreakAfterShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(PageBreakBeforeShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(PageBreakInsideShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(PositionTryShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(ScrollTimelineShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(TextBoxShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(TextDecorationSkipShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(TextDecorationShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(TextWrapShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(TransitionShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(ViewTimelineShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(WhiteSpaceShorthand);
    KRYS_DECLARE_EXTRACTOR_CUSTOM(MarkerShorthand);

#undef KRYS_DECLARE_EXTRACTOR_CUSTOM
  };

  // MARK: - Shared functions

  /// @brief @p value, a used length of @p style's element such as a layout one, in its CSS pixels: without
  /// the zoom it's used at.
  KRYS_NODISCARD inline computed::Length<> UsedLengthInCSSPixels(float value,
                                                                 const ComputedStyle &style) noexcept
  {
    return computed::Length<> {value / style.UsedZoomForLength().Value};
  }

  KRYS_NODISCARD inline computed::Length<> UsedLengthInCSSPixels(LayoutUnit value,
                                                                 const ComputedStyle &style) noexcept
  {
    return UsedLengthInCSSPixels(value.ToFloat(), style);
  }

  /// @brief The element whose box's used values @p state serialises, which may be a pseudo-element, or null
  /// if it has none.
  KRYS_NODISCARD inline const web::Element *BoxElementOf(const ComputedStyleExtractorState &state) noexcept
  {
    return state.Renderer ? state.Renderer->GetElement() : nullptr;
  }

  /// @brief The laid out box of what @p state serialises, or null if it has none or box layout isn't in use.
  KRYS_NODISCARD inline const layout::BoxFragment *
    UsedBoxOf(const ComputedStyleExtractorState &state) noexcept
  {
    const auto *element = BoxElementOf(state);
    return element ? painting::PlacedBoxOf(*element) : nullptr;
  }

  /// @brief What the transforms of what @p state serialises are relative to. It has a renderer.
  KRYS_NODISCARD inline RectF UsedTransformBoxOf(const ComputedStyleExtractorState &state) noexcept
  {
    const auto *element = BoxElementOf(state);
    auto box = element ? painting::TransformReferenceBoxOf(*element, state.Style.TransformBox()) : null;
    return box ? *box : state.Renderer->TransformReferenceBoxRect(state.Style);
  }

  /// @brief Serialises an inset @p value: its used value if the element has a box, or else its computed
  /// value.
  inline void SerialiseInsetEdge(ComputedStyleExtractorState &state, StringBuilder &builder,
                                 const computed::InsetEdge &value, BoxSide side) noexcept
  {
    auto serialise = [&](LayoutUnit length)
    {
      Serialise(builder, UsedLengthInCSSPixels(length, state.Style), state.Style);
    };

    // If the element is not displayed; return the "computed value".
    const auto *box = DynamicDowncast<RenderBox>(state.Renderer);
    if (!box)
    {
      Serialise(builder, value, state.Style);
      return;
    }

    if (UsedBoxOf(state))
    {
      if (auto used = painting::UsedInsetOf(*BoxElementOf(state), value, side))
      {
        serialise(*used);
        return;
      }
      Serialise(builder, value, state.Style);
      return;
    }

    const auto *containingBlock = DynamicDowncast<RenderBoxModelObject>(box->Container());

    // Resolve a "computed value" percentage if the element is positioned.
    if (containingBlock && value.IsPercentOrCalculated() && box->IsPositioned())
    {
      const bool isVertical = side == BoxSide::Top || side == BoxSide::Bottom;

      LayoutUnit containingBlockSize;
      if (box->IsStickilyPositioned())
      {
        auto &enclosingClippingBox = box->EnclosingClippingBoxForStickyPosition().first;
        containingBlockSize = isVertical == enclosingClippingBox.IsHorizontalWritingMode()
                                ? enclosingClippingBox.ContentBoxLogicalHeight()
                                : enclosingClippingBox.ContentBoxLogicalWidth();
      }
      else if (box->IsOutOfFlowPositioned())
      {
        containingBlockSize = box
                                ->ContainingBlockRangeForPositioned(
                                  *containingBlock, isVertical ? BoxAxis::Vertical : BoxAxis::Horizontal)
                                .Size();
      }
      else if (isVertical == containingBlock->IsHorizontalWritingMode())
      {
        containingBlockSize =
          box->ContainingBlockLogicalHeightForContent(AvailableLogicalHeightType::ExcludeMarginBorderPadding);
      }
      else
      {
        containingBlockSize = box->ContainingBlockLogicalWidthForContent();
      }
      serialise(css::ToUsed<LayoutUnit>(value, containingBlockSize, state.Style.UsedZoomForLength()));
      return;
    }

    // Return a "computed value" length.
    if (!value.IsAuto())
    {
      Serialise(builder, value, state.Style);
      return;
    }

    // The property won't be over-constrained if its computed value is "auto", so the "used value" can be
    // returned.
    if (box->IsRelativelyPositioned())
    {
      // For relatively positioned boxes, the inset is with respect to the edges of the box itself, so the
      // used values are always left = -right and top = -bottom.
      // @see http://www.w3.org/TR/CSS2/visuren.html#relative-positioning
      const auto offset = box->RelativePositionOffset();
      switch (side)
      {
        case BoxSide::Top:    serialise(offset.Height()); return;
        case BoxSide::Right:  serialise(-offset.Width()); return;
        case BoxSide::Bottom: serialise(-offset.Height()); return;
        case BoxSide::Left:   serialise(offset.Width()); return;
      }
    }

    if (containingBlock && box->IsOutOfFlowPositioned())
    {
      // For out-of-flow positioned boxes, the inset is how far an box's margin
      // edge is inset below the edge of the box's containing block.
      // @see http://www.w3.org/TR/CSS2/visuren.html#position-props
      //
      // Margins are included in offsetTop/offsetLeft so we need to remove them here.
      const auto *block = DynamicDowncast<RenderBlock>(containingBlock);
      const auto *inlineBox = DynamicDowncast<RenderInline>(containingBlock);
      krys_debug_assert_msg(block || inlineBox, "an out-of-flow box's container is a block or an inline box");
      switch (side)
      {
        case BoxSide::Top: serialise(box->OffsetTop() - box->MarginTop()); return;
        case BoxSide::Right:
        {
          LayoutUnit width = block ? block->PaddingBoxWidth() : LayoutUnit {};
          if (inlineBox)
          {
            width = inlineBox->InnerPaddingBoxWidth();
          }
          serialise(width - (box->OffsetLeft() + box->OffsetWidth()) - box->MarginRight());
          return;
        }
        case BoxSide::Bottom:
        {
          LayoutUnit height = block ? block->PaddingBoxHeight() : LayoutUnit {};
          if (inlineBox)
          {
            height = inlineBox->InnerPaddingBoxHeight();
          }
          serialise(height - (box->OffsetTop() + box->OffsetHeight()) - box->MarginBottom());
          return;
        }
        case BoxSide::Left: serialise(box->OffsetLeft() - box->MarginLeft()); return;
      }
    }

    Serialise(builder, keywords::Auto {}, state.Style);
  }

  /// @brief Whether `margin-trim` trimmed the right margin of @p renderer.
  KRYS_NODISCARD inline bool HasTrimmedRightMargin(const RenderBox &renderer) noexcept
  {
    const bool isFlexOrGridItem = renderer.IsFlexItem() || renderer.IsGridItem();
    const RenderElement *container = isFlexOrGridItem ? renderer.Parent() : renderer.ContainingBlock();
    if (!container)
    {
      return false;
    }

    // A renderer will have a specific margin marked as trimmed by setting its rare data bit if:
    // 1.) The layout system the box is in has this logic (setting the rare data bit for this
    // specific margin) implemented
    // 2.) The block container/flexbox/grid has this margin specified in its margin-trim style
    //
    // Even though margin-trim is not inherited, it is possible for nested block level boxes
    // to get placed at the block-start of an containing block ancestor which does have margin-trim.
    // In this case it is not enough to simply check the immediate containing block of the child. It is
    // also probably too expensive to perform an arbitrary walk up the tree to check for the existence
    // of an ancestor containing block with the property, so the rare data bit decides for those.
    const bool canBeTrimmed =
      isFlexOrGridItem ? container->Style().MarginTrim().Contains(computed::MarginTrimSide::InlineEnd)
                       : renderer.IsBlockLevelBox() && container->IsHorizontalWritingMode();
    if (!canBeTrimmed)
    {
      return false;
    }

    switch (MapSidePhysicalToLogical(container->Style().GetWritingMode(), BoxSide::Right))
    {
      case LogicalBoxSide::BlockStart: return renderer.HasTrimmedMargin(computed::MarginTrimSide::BlockStart);
      case LogicalBoxSide::BlockEnd:   return renderer.HasTrimmedMargin(computed::MarginTrimSide::BlockEnd);
      case LogicalBoxSide::InlineStart:
        return renderer.HasTrimmedMargin(computed::MarginTrimSide::InlineStart);
      case LogicalBoxSide::InlineEnd: return renderer.HasTrimmedMargin(computed::MarginTrimSide::InlineEnd);
    }
    krys_unreachable();
  }

  inline void
    ComputedStyleExtractorCustom::ExtractMarginRightSerialisation(ComputedStyleExtractorState &state,
                                                                  StringBuilder &builder) noexcept
  {
    const auto &value = state.Style.MarginRight();
    if (const auto *fragment = UsedBoxOf(state))
    {
      Serialise(
        builder,
        UsedLengthInCSSPixels(painting::UsedMarginOf(*BoxElementOf(state), *fragment, value, BoxSide::Right),
                              state.Style),
        state.Style);
      return;
    }
    const auto *box = DynamicDowncast<RenderBox>(state.Renderer);
    const bool isTrimmed = box && HasTrimmedRightMargin(*box);
    if (!box || (!isTrimmed && value.IsFixed()))
    {
      Serialise(builder, value, state.Style);
      return;
    }

    if (!isTrimmed && value.IsPercentOrCalculated())
    {
      // RenderBox gives a marginRight() that is the distance between the right-edge of the child box
      // and the right-edge of the containing box, when display == Display::Block. Let's calculate the
      // absolute value of the specified margin-right % instead of relying on RenderBox's marginRight()
      // value.
      Serialise(builder,
                UsedLengthInCSSPixels(
                  css::ToUsedKeywordsAsZero<float>(value, box->ContainingBlockLogicalWidthForContent(),
                                                   state.Style.UsedZoomForLength()),
                  state.Style),
                state.Style);
      return;
    }

    Serialise(builder, UsedLengthInCSSPixels(box->MarginRight(), state.Style), state.Style);
  }

  inline void SerialisePreferredSize(ComputedStyleExtractorState &state, StringBuilder &builder,
                                     const computed::PreferredSize &value, BoxAxis axis) noexcept
  {
    // The "height" property does not apply for non-replaced inline elements.
    // @see http://www.w3.org/TR/CSS2/visudet.html#the-height-property
    const auto *renderer = state.Renderer;
    if (!renderer || renderer->IsRenderOrLegacyRenderSVGModelObject()
        || (renderer->IsInline() && !renderer->IsBlockLevelReplacedOrAtomicInline()))
    {
      Serialise(builder, value, state.Style);
      return;
    }

    LayoutRect rect;
    if (const auto *fragment = UsedBoxOf(state))
    {
      auto isContentBox = state.Style.BoxSizing() == computed::BoxSizing::ContentBox;
      rect.SetSize(painting::UsedSizeOf(*fragment, isContentBox));
    }
    else if (const auto *box = DynamicDowncast<RenderBox>(renderer))
    {
      rect = box->Style().BoxSizing() == computed::BoxSizing::BorderBox ? box->BorderBoxRect()
                                                                        : box->ComputedCSSContentBoxRect();
    }
    Serialise(builder,
              UsedLengthInCSSPixels(axis == BoxAxis::Vertical ? rect.Height() : rect.Width(), state.Style),
              state.Style);
  }

  inline void SerialiseMinimumSize(ComputedStyleExtractorState &state, StringBuilder &builder,
                                   const computed::MinimumSize &value) noexcept
  {
    const auto *box = DynamicDowncast<RenderBox>(state.Renderer);
    if (value.IsAuto() && !(box && (box->IsFlexItem() || box->IsGridItem())))
    {
      Serialise(builder, computed::Length<> {0}, state.Style);
      return;
    }
    Serialise(builder, value, state.Style);
  }

  inline void ComputedStyleExtractorCustom::ExtractTopSerialisation(ComputedStyleExtractorState &state,
                                                                    StringBuilder &builder) noexcept
  {
    SerialiseInsetEdge(state, builder, state.Style.Top(), BoxSide::Top);
  }

  inline void ComputedStyleExtractorCustom::ExtractRightSerialisation(ComputedStyleExtractorState &state,
                                                                      StringBuilder &builder) noexcept
  {
    SerialiseInsetEdge(state, builder, state.Style.Right(), BoxSide::Right);
  }

  inline void ComputedStyleExtractorCustom::ExtractBottomSerialisation(ComputedStyleExtractorState &state,
                                                                       StringBuilder &builder) noexcept
  {
    SerialiseInsetEdge(state, builder, state.Style.Bottom(), BoxSide::Bottom);
  }

  inline void ComputedStyleExtractorCustom::ExtractLeftSerialisation(ComputedStyleExtractorState &state,
                                                                     StringBuilder &builder) noexcept
  {
    SerialiseInsetEdge(state, builder, state.Style.Left(), BoxSide::Left);
  }

  inline void ComputedStyleExtractorCustom::ExtractMarginTopSerialisation(ComputedStyleExtractorState &state,
                                                                          StringBuilder &builder) noexcept
  {
    const auto *box = DynamicDowncast<RenderBox>(state.Renderer);
    if (!box)
    {
      Serialise(builder, state.Style.MarginTop(), state.Style);
      return;
    }
    const auto *fragment = UsedBoxOf(state);
    Serialise(builder,
              UsedLengthInCSSPixels(fragment ? painting::UsedMarginOf(*BoxElementOf(state), *fragment,
                                                                      state.Style.MarginTop(), BoxSide::Top)
                                             : box->MarginTop(),
                                    state.Style),
              state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractMarginBottomSerialisation(ComputedStyleExtractorState &state,
                                                                   StringBuilder &builder) noexcept
  {
    const auto *box = DynamicDowncast<RenderBox>(state.Renderer);
    if (!box)
    {
      Serialise(builder, state.Style.MarginBottom(), state.Style);
      return;
    }
    const auto *fragment = UsedBoxOf(state);
    Serialise(builder,
              UsedLengthInCSSPixels(fragment
                                      ? painting::UsedMarginOf(*BoxElementOf(state), *fragment,
                                                               state.Style.MarginBottom(), BoxSide::Bottom)
                                      : box->MarginBottom(),
                                    state.Style),
              state.Style);
  }

  inline void ComputedStyleExtractorCustom::ExtractMarginLeftSerialisation(ComputedStyleExtractorState &state,
                                                                           StringBuilder &builder) noexcept
  {
    const auto *box = DynamicDowncast<RenderBox>(state.Renderer);
    if (!box)
    {
      Serialise(builder, state.Style.MarginLeft(), state.Style);
      return;
    }
    const auto *fragment = UsedBoxOf(state);
    Serialise(builder,
              UsedLengthInCSSPixels(fragment ? painting::UsedMarginOf(*BoxElementOf(state), *fragment,
                                                                      state.Style.MarginLeft(), BoxSide::Left)
                                             : box->MarginLeft(),
                                    state.Style),
              state.Style);
  }

  inline void ComputedStyleExtractorCustom::ExtractPaddingTopSerialisation(ComputedStyleExtractorState &state,
                                                                           StringBuilder &builder) noexcept
  {
    const auto *box = DynamicDowncast<RenderBox>(state.Renderer);
    if (!box || state.Style.PaddingTop().IsFixed())
    {
      Serialise(builder, state.Style.PaddingTop(), state.Style);
      return;
    }
    const auto *fragment = UsedBoxOf(state);
    Serialise(builder,
              UsedLengthInCSSPixels(fragment ? painting::UsedPaddingOf(*fragment).Top()
                                             : box->ComputedCSSPaddingTop(),
                                    state.Style),
              state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractPaddingRightSerialisation(ComputedStyleExtractorState &state,
                                                                   StringBuilder &builder) noexcept
  {
    const auto *box = DynamicDowncast<RenderBox>(state.Renderer);
    if (!box || state.Style.PaddingRight().IsFixed())
    {
      Serialise(builder, state.Style.PaddingRight(), state.Style);
      return;
    }
    const auto *fragment = UsedBoxOf(state);
    Serialise(builder,
              UsedLengthInCSSPixels(fragment ? painting::UsedPaddingOf(*fragment).Right()
                                             : box->ComputedCSSPaddingRight(),
                                    state.Style),
              state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractPaddingBottomSerialisation(ComputedStyleExtractorState &state,
                                                                    StringBuilder &builder) noexcept
  {
    const auto *box = DynamicDowncast<RenderBox>(state.Renderer);
    if (!box || state.Style.PaddingBottom().IsFixed())
    {
      Serialise(builder, state.Style.PaddingBottom(), state.Style);
      return;
    }
    const auto *fragment = UsedBoxOf(state);
    Serialise(builder,
              UsedLengthInCSSPixels(fragment ? painting::UsedPaddingOf(*fragment).Bottom()
                                             : box->ComputedCSSPaddingBottom(),
                                    state.Style),
              state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractPaddingLeftSerialisation(ComputedStyleExtractorState &state,
                                                                  StringBuilder &builder) noexcept
  {
    const auto *box = DynamicDowncast<RenderBox>(state.Renderer);
    if (!box || state.Style.PaddingLeft().IsFixed())
    {
      Serialise(builder, state.Style.PaddingLeft(), state.Style);
      return;
    }
    const auto *fragment = UsedBoxOf(state);
    Serialise(builder,
              UsedLengthInCSSPixels(fragment ? painting::UsedPaddingOf(*fragment).Left()
                                             : box->ComputedCSSPaddingLeft(),
                                    state.Style),
              state.Style);
  }

  inline void ComputedStyleExtractorCustom::ExtractHeightSerialisation(ComputedStyleExtractorState &state,
                                                                       StringBuilder &builder) noexcept
  {
    SerialisePreferredSize(state, builder, state.Style.Height(), BoxAxis::Vertical);
  }

  inline void ComputedStyleExtractorCustom::ExtractWidthSerialisation(ComputedStyleExtractorState &state,
                                                                      StringBuilder &builder) noexcept
  {
    SerialisePreferredSize(state, builder, state.Style.Width(), BoxAxis::Horizontal);
  }

  inline void ComputedStyleExtractorCustom::ExtractMinHeightSerialisation(ComputedStyleExtractorState &state,
                                                                          StringBuilder &builder) noexcept
  {
    SerialiseMinimumSize(state, builder, state.Style.MinHeight());
  }

  inline void ComputedStyleExtractorCustom::ExtractMinWidthSerialisation(ComputedStyleExtractorState &state,
                                                                         StringBuilder &builder) noexcept
  {
    SerialiseMinimumSize(state, builder, state.Style.MinWidth());
  }

  /// @brief Serialises @p value as `page-break-before` or `page-break-after`, if it has a legacy keyword.
  /// @see https://drafts.csswg.org/css-break-3/#page-break-properties
  inline void SerialisePageBreak(ComputedStyleExtractorState &state, StringBuilder &builder,
                                 computed::BreakBetween value) noexcept
  {
    switch (value)
    {
      case computed::BreakBetween::Auto:      Serialise(builder, keywords::Auto {}, state.Style); break;
      case computed::BreakBetween::Avoid:     Serialise(builder, keywords::Avoid {}, state.Style); break;
      case computed::BreakBetween::LeftPage:  Serialise(builder, keywords::Left {}, state.Style); break;
      case computed::BreakBetween::RightPage: Serialise(builder, keywords::Right {}, state.Style); break;
      case computed::BreakBetween::Page:      Serialise(builder, keywords::Always {}, state.Style); break;
      default:                                break;
    }
  }

  // MARK: - Properties

  inline void ComputedStyleExtractorCustom::ExtractDirectionSerialisation(ComputedStyleExtractorState &state,
                                                                          StringBuilder &builder) noexcept
  {
    if (state.Element.get() == state.Element->NodeDocument().DocumentElement()
        && !state.Style.HasExplicitlySetDirection())
    {
      Serialise(builder, css::computed::InitialDirection(), state.Style);
      return;
    }
    Serialise(builder, state.Style.GetWritingMode().ComputedTextDirection(), state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractWritingModeSerialisation(ComputedStyleExtractorState &state,
                                                                  StringBuilder &builder) noexcept
  {
    if (state.Element.get() == state.Element->NodeDocument().DocumentElement()
        && !state.Style.HasExplicitlySetWritingMode())
    {
      Serialise(builder, css::computed::InitialWritingMode(), state.Style);
      return;
    }
    Serialise(builder, state.Style.GetWritingMode().ComputedWritingMode(), state.Style);
  }

  inline void ComputedStyleExtractorCustom::ExtractContentSerialisation(ComputedStyleExtractorState &state,
                                                                        StringBuilder &builder) noexcept
  {
    if (css::computed::HasUsedContentNone(state.Style))
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }
    Serialise(builder, state.Style.Content(), state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractLetterSpacingSerialisation(ComputedStyleExtractorState &state,
                                                                    StringBuilder &builder) noexcept
  {
    // "For legacy reasons, a computed letter-spacing of zero yields a
    //  resolved value (getComputedStyle() return value) of `normal`."
    // @see https://www.w3.org/TR/css-text-4/#letter-spacing-property

    auto &spacing = state.Style.ComputedLetterSpacing();
    if (auto fixedSpacing = spacing.TryFixed(); fixedSpacing && fixedSpacing->IsZero())
    {
      Serialise(builder, keywords::Normal {}, state.Style);
      return;
    }
    Serialise(builder, spacing, state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractWordSpacingSerialisation(ComputedStyleExtractorState &state,
                                                                  StringBuilder &builder) noexcept
  {
    Serialise(builder, state.Style.ComputedWordSpacing(), state.Style);
  }

  inline void ComputedStyleExtractorCustom::ExtractLineHeightSerialisation(ComputedStyleExtractorState &state,
                                                                           StringBuilder &builder) noexcept
  {
    krys::SwitchOn(
      state.Style.LineHeight(),
      [&](const keywords::Normal &keyword) { Serialise(builder, keyword, state.Style); },
      [&](const computed::LineHeight::Fixed &fixed) { Serialise(builder, fixed, state.Style); },
      [&](const computed::LineHeight::Percentage &percentage)
      {
        // traits::ToComputed<computed::LineHeight> will convert a percentage value to a fixed value,
        // and a number value to a percentage value. To be able to roundtrip a number value, we thus
        // look for a percent value and convert it back to a number.
        if (state.ValueType == ComputedStyleExtractorState::PropertyValueType::Computed)
        {
          Serialise(builder, computed::Number<NonNegative> {percentage.Value / 100}, state.Style);
          return;
        }

        // This is imperfect, because it doesn't include the zoom factor and the real computation
        // for how high to be in pixels does include things like minimum font size and the zoom factor.
        // On the other hand, since font-size doesn't include the zoom factor, we really can't do
        // that here either.
        Serialise(builder,
                  computed::Length<NonNegative> {
                    percentage.Value * state.Style.GetFontDescription().UnzoomedComputedSize() / 100},
                  state.Style);
      },
      [&](const computed::LineHeight::Calc &calc)
      {
        // FIXME: We pass 1.0f here to get the unzoomed value but it really is not clear why we are even
        // evaluating calc here. We should probably revisit this and figure out another way to do this.
        Serialise(builder,
                  computed::Length<NonNegative> {css::ToUsed<float>(calc, 0.0f, ZoomFactor {1.0f, 1.0f})},
                  state.Style);
      });
  }

  inline void ComputedStyleExtractorCustom::ExtractFontSizeSerialisation(ComputedStyleExtractorState &state,
                                                                         StringBuilder &builder) noexcept
  {
    Serialise(builder,
              computed::Length<NonNegative> {state.Style.GetFontDescription().UnzoomedComputedSize()},
              state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractGridAutoFlowSerialisation(ComputedStyleExtractorState &state,
                                                                   StringBuilder &builder) noexcept
  {
    // FIXME: Adjust this once CSSWG clarifies exactly how the initial value should compute.
    // For now, this gives the most backwards-compatible behavior.
    auto gridFlow = state.Style.GridAutoFlow();
    switch (gridFlow.GetDirection())
    {
      case computed::GridAutoFlow::Direction::Column:
        switch (gridFlow.GetPacking())
        {
          case computed::GridAutoFlow::Packing::Dense:
            Serialise(builder, css::CreateSpaceSeparated(keywords::Column {}, keywords::Dense {}),
                      state.Style);
            return;
          case computed::GridAutoFlow::Packing::Sparse:
            Serialise(builder, keywords::Column {}, state.Style);
            return;
        }
        [[fallthrough]];
      case computed::GridAutoFlow::Direction::Row:
        switch (gridFlow.GetPacking())
        {
          case computed::GridAutoFlow::Packing::Dense:
            if (!state.Style.GridTemplateRows().IsNone() && state.Style.GridTemplateColumns().IsNone()
                && (state.Style.Display() == computed::Display::GridLanes
                    || state.Style.Display() == computed::Display::InlineGridLanes))
            {
              Serialise(builder, css::CreateSpaceSeparated(keywords::Row {}, keywords::Dense {}),
                        state.Style);
              return;
            }
            Serialise(builder, keywords::Dense {}, state.Style);
            return;
          case computed::GridAutoFlow::Packing::Sparse:
            Serialise(builder, keywords::Row {}, state.Style);
            return;
        }
        [[fallthrough]];
      default:
        krys_debug_assert(state.Style.Display() != computed::Display::GridLanes
                          && state.Style.Display() != computed::Display::InlineGridLanes
                          && state.Style.Display() != computed::Display::Grid
                          && state.Style.Display() != computed::Display::InlineGrid);
        switch (gridFlow.GetPacking())
        {
          case computed::GridAutoFlow::Packing::Dense:
            Serialise(builder, keywords::Dense {}, state.Style);
            return;
          case computed::GridAutoFlow::Packing::Sparse:
            Serialise(builder, keywords::Normal {}, state.Style);
            return;
        }
    }
    krys_unreachable();
  }

  inline void ComputedStyleExtractorCustom::ExtractRotateSerialisation(ComputedStyleExtractorState &state,
                                                                       StringBuilder &builder) noexcept
  {
    if (Is<RenderInline>(state.Renderer))
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }
    Serialise(builder, state.Style.Rotate(), state.Style);
  }

  inline void ComputedStyleExtractorCustom::ExtractScaleSerialisation(ComputedStyleExtractorState &state,
                                                                      StringBuilder &builder) noexcept
  {
    if (Is<RenderInline>(state.Renderer))
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }
    Serialise(builder, state.Style.Scale(), state.Style);
  }

  inline void ComputedStyleExtractorCustom::ExtractTranslateSerialisation(ComputedStyleExtractorState &state,
                                                                          StringBuilder &builder) noexcept
  {
    if (Is<RenderInline>(state.Renderer))
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }
    Serialise(builder, state.Style.Translate(), state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractBlockStepShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                         StringBuilder &builder) noexcept
  {
    auto blockStepSize = state.Style.BlockStepSize();
    bool hasBlockStepSize = blockStepSize != css::computed::InitialBlockStepSize();
    auto blockStepSizeValue = [&]() -> Maybe<computed::BlockStepSize>
    {
      return hasBlockStepSize ? Maybe<computed::BlockStepSize>(blockStepSize) : null;
    };

    auto blockStepInsert = state.Style.BlockStepInsert();
    bool hasBlockStepInsert = blockStepInsert != css::computed::InitialBlockStepInsert();
    auto blockStepInsertValue = [&]() -> Maybe<computed::BlockStepInsert>
    {
      return hasBlockStepInsert ? Maybe<computed::BlockStepInsert>(blockStepInsert) : null;
    };

    auto blockStepAlign = state.Style.BlockStepAlign();
    bool hasBlockStepAlign = blockStepAlign != css::computed::InitialBlockStepAlign();
    auto blockStepAlignValue = [&]() -> Maybe<computed::BlockStepAlign>
    {
      return hasBlockStepAlign ? Maybe<computed::BlockStepAlign>(blockStepAlign) : null;
    };

    auto blockStepRound = state.Style.BlockStepRound();
    bool hasBlockStepRound = blockStepRound != css::computed::InitialBlockStepRound();
    auto blockStepRoundValue = [&]() -> Maybe<computed::BlockStepRound>
    {
      return hasBlockStepRound ? Maybe<computed::BlockStepRound>(blockStepRound) : null;
    };

    if (!hasBlockStepSize && !hasBlockStepInsert && !hasBlockStepAlign && !hasBlockStepRound)
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }

    Serialise(builder,
              css::CreateSpaceSeparated(blockStepSizeValue(), blockStepInsertValue(), blockStepAlignValue(),
                                        blockStepRoundValue()),
              state.Style);
  }

  inline void ComputedStyleExtractorCustom::ExtractFontSynthesisShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    auto &description = state.Style.GetFontDescription();

    bool hasWeight = description.Synthesis.AllowsWeight();
    auto weightValue = [&]() -> Maybe<keywords::Weight>
    {
      return hasWeight ? Maybe<keywords::Weight>(keywords::Weight {}) : null;
    };

    bool hasStyle = description.Synthesis.AllowsStyle();
    auto styleValue = [&]() -> Maybe<keywords::Style>
    {
      return hasStyle ? Maybe<keywords::Style>(keywords::Style {}) : null;
    };

    bool hasSmallCaps = description.Synthesis.AllowsSmallCaps();
    auto smallCapsValue = [&]() -> Maybe<keywords::SmallCaps>
    {
      return hasSmallCaps ? Maybe<keywords::SmallCaps>(keywords::SmallCaps {}) : null;
    };

    if (!hasWeight && !hasStyle && !hasSmallCaps)
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }
    Serialise(builder, css::CreateSpaceSeparated(weightValue(), styleValue(), smallCapsValue()), state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractLineClampShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                         StringBuilder &builder) noexcept
  {
    auto maxLines = state.Style.MaxLines().TryValue();
    if (!maxLines)
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }
    Serialise(builder, css::CreateSpaceSeparated(*maxLines, state.Style.BlockEllipsis()), state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractMaskBorderShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                          StringBuilder &builder) noexcept
  {
    Serialise(builder, state.Style.MaskBorder(), state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractPerspectiveOriginSerialisation(ComputedStyleExtractorState &state,
                                                                        StringBuilder &builder) noexcept
  {
    if (state.Renderer)
    {
      auto box = UsedTransformBoxOf(state);

      auto perspectiveOriginX = UsedLengthInCSSPixels(
        css::ToUsed<float>(state.Style.PerspectiveOrigin().X, box.Width(), state.Style.UsedZoomForLength()),
        state.Style);
      auto perspectiveOriginY = UsedLengthInCSSPixels(
        css::ToUsed<float>(state.Style.PerspectiveOrigin().Y, box.Height(), state.Style.UsedZoomForLength()),
        state.Style);

      Serialise(builder, css::CreateSpaceSeparated(perspectiveOriginX, perspectiveOriginY), state.Style);
      return;
    }

    Serialise(builder,
              css::CreateSpaceSeparated(state.Style.PerspectiveOrigin().X, state.Style.PerspectiveOrigin().Y),
              state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractTextBoxShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                       StringBuilder &builder) noexcept
  {
    auto textBoxTrim = state.Style.TextBoxTrim();
    auto textBoxEdge = state.Style.TextBoxEdge();

    auto hasDefaultTextBoxTrim = textBoxTrim == css::computed::InitialTextBoxTrim();
    auto hasDefaultTextBoxEdge = textBoxEdge == css::computed::InitialTextBoxEdge();

    if (hasDefaultTextBoxTrim && hasDefaultTextBoxEdge)
    {
      Serialise(builder, keywords::Normal {}, state.Style);
      return;
    }
    if (hasDefaultTextBoxEdge)
    {
      Serialise(builder, textBoxTrim, state.Style);
      return;
    }
    if (textBoxTrim == computed::TextBoxTrim::TrimBoth)
    {
      Serialise(builder, textBoxEdge, state.Style);
      return;
    }

    Serialise(builder, css::CreateSpaceSeparated(textBoxTrim, textBoxEdge), state.Style);
  }

  inline void ComputedStyleExtractorCustom::ExtractTextDecorationShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    auto textDecorationLine = state.Style.TextDecorationLine();
    bool hasTextDecorationLine = textDecorationLine != css::computed::InitialTextDecorationLine();
    auto textDecorationLineValue = [&]() -> Maybe<computed::TextDecorationLine>
    {
      return hasTextDecorationLine ? Maybe<computed::TextDecorationLine>(textDecorationLine) : null;
    };

    auto textDecorationThickness = state.Style.TextDecorationThickness();
    bool hasTextDecorationThickness =
      state.Style.TextDecorationThickness() != css::computed::InitialTextDecorationThickness();
    auto textDecorationThicknessValue = [&]() -> Maybe<computed::TextDecorationThickness>
    {
      return hasTextDecorationThickness ? Maybe<computed::TextDecorationThickness>(textDecorationThickness)
                                        : null;
    };

    auto textDecorationStyle = state.Style.TextDecorationStyle();
    bool hasTextDecorationStyle =
      state.Style.TextDecorationStyle() != css::computed::InitialTextDecorationStyle();
    auto textDecorationStyleValue = [&]() -> Maybe<computed::TextDecorationStyle>
    {
      return hasTextDecorationStyle ? Maybe<computed::TextDecorationStyle>(textDecorationStyle) : null;
    };

    auto textDecorationColor = state.Style.TextDecorationColor();
    bool hasTextDecorationColor = !textDecorationColor.IsCurrentColor();
    auto textDecorationColorValue = [&]() -> Maybe<computed::Color>
    {
      return hasTextDecorationColor ? Maybe<computed::Color>(textDecorationColor) : null;
    };

    if (!hasTextDecorationLine && !hasTextDecorationStyle && !hasTextDecorationColor
        && !hasTextDecorationThickness)
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }

    Serialise(builder,
              css::CreateSpaceSeparated(textDecorationLineValue(), textDecorationThicknessValue(),
                                        textDecorationStyleValue(), textDecorationColorValue()),
              state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractTextWrapShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                        StringBuilder &builder) noexcept
  {
    auto textWrapMode = state.Style.TextWrapMode();
    auto textWrapStyle = state.Style.TextWrapStyle();

    // Omit default longhand values.
    if (textWrapStyle == css::computed::InitialTextWrapStyle())
    {
      Serialise(builder, textWrapMode, state.Style);
      return;
    }
    if (textWrapMode == css::computed::InitialTextWrapMode())
    {
      Serialise(builder, textWrapStyle, state.Style);
      return;
    }

    Serialise(builder, css::CreateSpaceSeparated(textWrapMode, textWrapStyle), state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractTransformOriginSerialisation(ComputedStyleExtractorState &state,
                                                                      StringBuilder &builder) noexcept
  {
    if (state.Renderer)
    {
      auto box = UsedTransformBoxOf(state);

      auto transformOriginX = UsedLengthInCSSPixels(
        css::ToUsed<float>(state.Style.TransformOrigin().X, box.Width(), state.Style.UsedZoomForLength()),
        state.Style);
      auto transformOriginY = UsedLengthInCSSPixels(
        css::ToUsed<float>(state.Style.TransformOrigin().Y, box.Height(), state.Style.UsedZoomForLength()),
        state.Style);

      if (auto transformOriginZ = state.Style.TransformOrigin().Z; !transformOriginZ.IsZero())
      {
        Serialise(builder, css::CreateSpaceSeparated(transformOriginX, transformOriginY, transformOriginZ),
                  state.Style);
        return;
      }
      Serialise(builder, css::CreateSpaceSeparated(transformOriginX, transformOriginY), state.Style);
      return;
    }

    if (auto transformOriginZ = state.Style.TransformOrigin().Z; !transformOriginZ.IsZero())
    {
      Serialise(builder,
                css::CreateSpaceSeparated(state.Style.TransformOrigin().X, state.Style.TransformOrigin().Y,
                                          transformOriginZ),
                state.Style);
      return;
    }
    Serialise(builder,
              css::CreateSpaceSeparated(state.Style.TransformOrigin().X, state.Style.TransformOrigin().Y),
              state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractWhiteSpaceShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                          StringBuilder &builder) noexcept
  {
    auto whiteSpaceCollapse = state.Style.WhiteSpaceCollapse();
    auto textWrapMode = state.Style.TextWrapMode();

    // Convert to backwards-compatible keywords if possible.
    if (whiteSpaceCollapse == computed::WhiteSpaceCollapse::Collapse
        && textWrapMode == computed::TextWrapMode::Wrap)
    {
      Serialise(builder, keywords::Normal {}, state.Style);
      return;
    }
    if (whiteSpaceCollapse == computed::WhiteSpaceCollapse::Preserve
        && textWrapMode == computed::TextWrapMode::NoWrap)
    {
      Serialise(builder, keywords::Pre {}, state.Style);
      return;
    }
    if (whiteSpaceCollapse == computed::WhiteSpaceCollapse::Preserve
        && textWrapMode == computed::TextWrapMode::Wrap)
    {
      Serialise(builder, keywords::PreWrap {}, state.Style);
      return;
    }
    if (whiteSpaceCollapse == computed::WhiteSpaceCollapse::PreserveBreaks
        && textWrapMode == computed::TextWrapMode::Wrap)
    {
      Serialise(builder, keywords::PreLine {}, state.Style);
      return;
    }

    // Omit default longhand values.
    if (whiteSpaceCollapse == css::computed::InitialWhiteSpaceCollapse())
    {
      Serialise(builder, textWrapMode, state.Style);
      return;
    }
    if (textWrapMode == css::computed::InitialTextWrapMode())
    {
      Serialise(builder, whiteSpaceCollapse, state.Style);
      return;
    }

    Serialise(builder, css::CreateSpaceSeparated(whiteSpaceCollapse, textWrapMode), state.Style);
  }

  // MARK: - Utilities

  template <PropertyId propertyID, typename TList, typename TMapper>
  void ExtractCoordinatedValueListSerialisation(ComputedStyleExtractorState &state, StringBuilder &builder,
                                                const TList &list, TMapper mapper) noexcept
  {
    using PropertyAccessor = CoordinatedValueListPropertyConstAccessor<propertyID>;

    bool includeComma = false;

    if constexpr (TList::value_type::ComputedValueUsesUsedValues)
    {
      for (auto &value : list.UsedValues())
      {
        if (includeComma)
        {
          builder.Append(u8", ");
        }
        mapper(state, builder, PropertyAccessor {value}.Get(), value, list);
        includeComma = true;
      }
    }
    else
    {
      if (!list.IsInitial())
      {
        for (auto &value : list.ComputedValues())
        {
          if (!PropertyAccessor {value}.IsFilled())
          {
            if (includeComma)
            {
              builder.Append(u8", ");
            }
            mapper(state, builder, PropertyAccessor {value}.Get(), value, list);
            includeComma = true;
          }
        }
      }
      else
      {
        mapper(state, builder, PropertyAccessor::Initial(), null, list);
      }
    }
  }

  template <GridTrackSizingDirection direction>
  void ExtractGridTemplateSerialisation(ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    CSSOMStringView separator = u8"";
    auto append = [&](const auto &value)
    {
      builder.Append(std::exchange(separator, u8" "));
      Serialise(builder, value, state.Style);
    };

    auto toLineNames = [](const List<CSSOMString> &names)
    {
      specified::GridLineNames lineNames;
      for (const auto &name : names)
      {
        lineNames.Names->push_back(specified::GridLineName {{CSSOMStringAtom {name}}});
      }
      return lineNames;
    };

    auto addValuesForNamedGridLinesAtIndex = [&](auto &collector, auto i, auto renderEmpty)
    {
      if (collector.IsEmpty() && !renderEmpty)
      {
        return;
      }

      List<CSSOMString> lineNames;
      collector.CollectLineNamesForIndex(lineNames, static_cast<uint32>(i));
      if (!lineNames.empty() || renderEmpty)
      {
        append(toLineNames(lineNames));
      }
    };

    auto &tracks = state.Style.GridTemplateList(direction);

    // Its tracks as laid out, if it's a grid container.
    auto used = Maybe<layout::GridAxisFragment> {};
    constexpr bool isColumns = direction == GridTrackSizingDirection::Columns;
    const auto *fragment = UsedBoxOf(state);
    if (fragment && fragment->RareData().Grid)
    {
      used = isColumns ? fragment->RareData().Grid->Columns : fragment->RareData().Grid->Rows;
    }
    else if (const auto *renderGrid = DynamicDowncast<RenderGrid>(state.Renderer))
    {
      used = layout::GridAxisFragment {renderGrid->TrackSizesForComputedStyle(direction),
                                       renderGrid->ExplicitGridStartForDirection(direction),
                                       renderGrid->AutoRepeatCountForDirection(direction),
                                       renderGrid->IsSubgrid(direction)};
    }

    auto &trackSizes = tracks.Sizes;
    auto &autoRepeatTrackSizes = tracks.AutoRepeatSizes;

    // Handle the 'none' case.
    bool trackListIsEmpty = trackSizes.empty() && autoRepeatTrackSizes.empty();
    if (used && trackListIsEmpty)
    {
      // For grids we should consider every listed track, whether implicitly or explicitly
      // created. Empty grids have a sole grid line per axis.
      trackListIsEmpty = used->TrackSizes.empty();
    }

    bool isSubgrid = tracks.Subgrid;

    if (trackListIsEmpty && !isSubgrid)
    {
      append(keywords::None {});
      return;
    }

    if (isSubgrid)
    {
      append(keywords::Subgrid {});
    }

    // If the element is a grid container, the resolved value is the used value,
    // specifying track sizes in pixels and expanding the repeat() notation.
    // If subgrid was specified, but the element isn't a subgrid (due to not having
    // an appropriate grid parent), then we fall back to using the specified value.
    if (used && (!isSubgrid || used->IsSubgrid))
    {
      if (isSubgrid)
      {
        OrderedNamedLinesCollectorInSubgridLayout collector(state, tracks,
                                                            static_cast<uint32>(used->TrackSizes.size()));
        for (int32 i = 0; i < collector.NamedGridLineCount(); i++)
        {
          addValuesForNamedGridLinesAtIndex(collector, i, true);
        }
        return;
      }

      OrderedNamedLinesCollectorInGridLayout collector(state, tracks, used->AutoRepeatCount,
                                                       static_cast<uint32>(autoRepeatTrackSizes.size()));
      const auto &computedTrackSizes = used->TrackSizes;
      // Named grid line indices are relative to the explicit grid, but we are including all tracks.
      // So we need to subtract the number of leading implicit tracks in order to get the proper line index.
      auto offset = -static_cast<int32>(used->ExplicitStart);

      int32 start = 0;
      auto end = static_cast<int32>(computedTrackSizes.size());
      krys_debug_assert(start <= end);
      for (int32 i = start; i < end; ++i)
      {
        if (i + offset >= 0)
        {
          addValuesForNamedGridLinesAtIndex(collector, i + offset, false);
        }
        append(computed::Length<NonNegative> {
          UsedLengthInCSSPixels(computedTrackSizes[i], state.Style).UnresolvedValue()});
      }
      if (end + offset >= 0)
      {
        addValuesForNamedGridLinesAtIndex(collector, end + offset, false);
      }
      return;
    }

    // Otherwise, the resolved value is the computed value, preserving repeat().
    auto &computedTracks = tracks.Tracks;

    // Subgrids don't have track sizes specified, so empty line names sets need to be serialised, as they are
    // meaningful placeholders.
    auto appendNames = [&](const List<CSSOMString> &names)
    {
      if (isSubgrid || !names.empty())
      {
        append(toLineNames(names));
      }
    };

    auto appendRepeat = [&](const auto &count, const computed::RepeatTrackList &tracks)
    {
      builder.Append(std::exchange(separator, u8""));
      builder.Append(u8"repeat(");
      Serialise(builder, count, state.Style);
      builder.Append(u8", ");
      for (const auto &entry : tracks)
      {
        krys::SwitchOn(entry, [&](const computed::GridTrackSize &size) { append(size); }, appendNames);
      }
      builder.Append(u8')');
      separator = u8" ";
    };

    for (auto &entry : computedTracks)
    {
      krys::SwitchOn(
        entry, [&](const computed::GridTrackSize &size) { append(size); }, appendNames,
        [&](const computed::GridTrackEntryRepeat &repeat)
        { appendRepeat(computed::Integer<Positive, uint32> {repeat.Repeats}, repeat.Tracks); },
        [&](const computed::GridTrackEntryAutoRepeat &repeat)
        {
          if (repeat.Type == css::computed::AutoRepeatType::Fill)
          {
            appendRepeat(keywords::AutoFill {}, repeat.Tracks);
          }
          else
          {
            appendRepeat(keywords::AutoFit {}, repeat.Tracks);
          }
        },
        [](const computed::GridTrackEntrySubgrid &) {});
    }
  }

  // MARK: Shorthand Utilities

  /// @brief Appends each item to `builder`, separated by `separator`.
  template <typename TRange, typename TFunc>
  void AppendInterleaved(StringBuilder &builder, const TRange &range, TFunc func,
                         CSSOMStringView separator) noexcept
  {
    bool first = true;
    for (const auto &item : range)
    {
      if (!first)
      {
        builder.Append(separator);
      }
      first = false;
      func(builder, item);
    }
  }

  /// @brief Appends each value to `builder`, separating the ones it appends with spaces.
  class SpaceSeparatedAppender
  {
  private:
    ComputedStyleExtractorState &_state;
    StringBuilder &_builder;
    size_t _start;

  public:
    SpaceSeparatedAppender(ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
        : _state(state), _builder(builder), _start(builder.Length())
    {
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return _builder.Length() == _start;
    }

    void AppendSeparator() noexcept
    {
      if (!IsEmpty())
      {
        _builder.Append(u8' ');
      }
    }

    void AppendText(CSSOMStringView text) noexcept
    {
      AppendSeparator();
      _builder.Append(text);
    }

    template <typename T>
    void Append(const T &value) noexcept
    {
      AppendSeparator();
      Serialise(_builder, value, _state.Style);
    }
  };

  /// @brief The text of the computed value of @p property.
  KRYS_NODISCARD inline CSSOMString ExtractText(ComputedStyleExtractorState &state,
                                                PropertyId property) noexcept
  {
    StringBuilder builder;
    ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, property);
    return krys::move(builder).ToString();
  }

  inline void ExtractStandardSpaceSeparatedShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                  StringBuilder &builder,
                                                                  const PropertyShorthand &shorthand) noexcept
  {
    AppendInterleaved(
      builder, shorthand, [&](auto &builder, const auto &longhand)
      { ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, longhand); }, u8" ");
  }

  inline void ExtractStandardSlashSeparatedShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                  StringBuilder &builder,
                                                                  const PropertyShorthand &shorthand) noexcept
  {
    AppendInterleaved(
      builder, shorthand, [&](auto &builder, const auto &longhand)
      { ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, longhand); }, u8" / ");
  }

  inline void ExtractCoalescingPairShorthandSerialisation(ComputedStyleExtractorState &state,
                                                          StringBuilder &builder,
                                                          const PropertyShorthand &shorthand) noexcept
  {
    auto longhands = shorthand.Properties();

    auto offsetBeforeFirst = builder.Length();
    ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, longhands[0]);
    auto offsetAfterFirst = builder.Length();

    if (offsetBeforeFirst == offsetAfterFirst)
    {
      return;
    }

    builder.Append(u8' ');

    auto offsetBeforeSecond = builder.Length();
    ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, longhands[1]);
    auto offsetAfterSecond = builder.Length();

    if (offsetBeforeSecond == offsetAfterSecond)
    {
      builder.Shrink(offsetBeforeFirst);
      return;
    }

    CSSOMStringView stringView = builder;
    auto stringViewFirst = stringView.substr(offsetBeforeFirst, offsetAfterFirst - offsetBeforeFirst);
    auto stringViewSecond = stringView.substr(offsetBeforeSecond, offsetAfterSecond - offsetBeforeSecond);

    // If the two longhands serialised to the same value, shrink the builder to right after the first
    // longhand.
    if (stringViewFirst == stringViewSecond)
    {
      builder.Shrink(offsetAfterFirst);
    }
  }

  inline void ExtractCoalescingQuadShorthandSerialisation(ComputedStyleExtractorState &state,
                                                          StringBuilder &builder,
                                                          const PropertyShorthand &shorthand) noexcept
  {
    auto longhands = shorthand.Properties();

    // All 4 properties must be specified.

    auto offsetBeforeTop = builder.Length();
    ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, longhands[0]);
    auto offsetAfterTop = builder.Length();
    if (offsetBeforeTop == offsetAfterTop)
    {
      return;
    }

    builder.Append(u8' ');

    auto offsetBeforeRight = builder.Length();
    ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, longhands[1]);
    auto offsetAfterRight = builder.Length();
    if (offsetBeforeRight == offsetAfterRight)
    {
      builder.Shrink(offsetBeforeTop);
      return;
    }

    builder.Append(u8' ');

    auto offsetBeforeBottom = builder.Length();
    ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, longhands[2]);
    auto offsetAfterBottom = builder.Length();
    if (offsetBeforeBottom == offsetAfterBottom)
    {
      builder.Shrink(offsetBeforeTop);
      return;
    }

    builder.Append(u8' ');

    auto offsetBeforeLeft = builder.Length();
    ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, longhands[3]);
    auto offsetAfterLeft = builder.Length();
    if (offsetBeforeLeft == offsetAfterLeft)
    {
      builder.Shrink(offsetBeforeTop);
      return;
    }

    CSSOMStringView stringView = builder;
    auto stringViewTop = stringView.substr(offsetBeforeTop, offsetAfterTop - offsetBeforeTop);
    auto stringViewRight = stringView.substr(offsetBeforeRight, offsetAfterRight - offsetBeforeRight);
    auto stringViewBottom = stringView.substr(offsetBeforeBottom, offsetAfterBottom - offsetBeforeBottom);
    auto stringViewLeft = stringView.substr(offsetBeforeLeft, offsetAfterLeft - offsetBeforeLeft);

    // Include everything.
    if (stringViewRight != stringViewLeft)
    {
      return;
    }

    // Shrink to include top, right and bottom.
    if (stringViewBottom != stringViewTop)
    {
      builder.Shrink(offsetAfterBottom);
      return;
    }

    // Shrink to include top and right.
    if (stringViewRight != stringViewTop)
    {
      builder.Shrink(offsetAfterRight);
      return;
    }

    // Shrink to just include top.
    builder.Shrink(offsetAfterTop);
  }

  inline void ExtractBorderShorthandSerialisation(ComputedStyleExtractorState &state, StringBuilder &builder,
                                                  Span<const PropertyId> sections) noexcept
  {
    // Only sides that are the same have a common value.
    auto text = ExtractText(state, sections[0]);
    for (auto section : sections.subspan(1))
    {
      if (ExtractText(state, section) != text)
      {
        return;
      }
    }
    builder.Append(text);
  }

  /// @brief Appends the value each of @p properties has in @p layer.
  template <PropertyId... properties, typename TLayer>
  void AppendLayerProperties(SpaceSeparatedAppender &values, const TLayer &layer) noexcept
  {
    (values.Append(CoordinatedValueListPropertyConstAccessor<properties> {layer}.Get()), ...);
  }

  /// @brief @p duration, with `auto` as zero where it behaves as that.
  KRYS_NODISCARD inline computed::SingleAnimationDuration
    ResolvedAnimationDuration(const computed::SingleAnimationDuration &duration,
                              const Maybe<computed::Animation> &animation,
                              const computed::Animations &animationList) noexcept
  {
    auto animationListHasMultipleExplicitTimelines = [&]
    {
      if (animationList.ComputedLength() <= 1)
      {
        return false;
      }
      auto explicitTimelines = 0;
      for (auto &animation : animationList.ComputedValues())
      {
        if (animation.IsTimelineSet())
        {
          ++explicitTimelines;
        }
        if (explicitTimelines > 1)
        {
          return true;
        }
      }
      return false;
    };

    auto animationHasExplicitNonAutoTimeline = [&]
    {
      if (!animation || !animation->IsTimelineSet())
      {
        return false;
      }
      return !animation->GetTimeline().IsAuto();
    };

    // @see https://drafts.csswg.org/css-animations-2/#animation-duration
    // For backwards-compatibility with Level 1, when the computed value of animation-timeline is auto
    // (i.e. only one list value, and that value being auto), the resolved value of auto for
    // animation-duration is 0s whenever its used value would also be 0s.
    if (duration.IsAuto()
        && (animationListHasMultipleExplicitTimelines() || animationHasExplicitNonAutoTimeline()))
    {
      return keywords::Auto {};
    }
    return duration.TryTime().value_or(computed::SingleAnimationDuration::Time {0});
  }

  inline void AppendSingleAnimation(ComputedStyleExtractorState &state, StringBuilder &builder,
                                    const computed::Animation &animation,
                                    const computed::Animations &animations) noexcept
  {
    static const computed::EasingFunction initialTimingFunction(computed::Animation::InitialTimingFunction());

    // If we have an animation-delay but no animation-duration set, we must serialise
    // the animation-duration because they're both <time> values and animation-delay
    // comes first.
    auto showsDelay = animation.GetDelay() != computed::Animation::InitialDelay();
    auto showsDuration = showsDelay || animation.GetDuration() != computed::Animation::InitialDuration();

    auto name = [&]() -> CSSOMStringView
    {
      if (auto keyframesName = animation.GetName().TryKeyframesName())
      {
        return keyframesName->Name.View();
      }
      return {};
    }();

    auto showsTimingFunction = [&]
    {
      if (animation.GetTimingFunction() != initialTimingFunction)
      {
        return true;
      }
      return name == u8"ease" || name == u8"ease-in" || name == u8"ease-in-out" || name == u8"ease-out"
             || name == u8"linear" || name == u8"step-end" || name == u8"step-start";
    };

    auto showsIterationCount = [&]
    {
      if (animation.GetIterationCount() != computed::Animation::InitialIterationCount())
      {
        return true;
      }
      return name == u8"infinite";
    };

    auto showsDirection = [&]
    {
      if (animation.GetDirection() != computed::Animation::InitialDirection())
      {
        return true;
      }
      return name == u8"normal" || name == u8"reverse" || name == u8"alternate"
             || name == u8"alternate-reverse";
    };

    auto showsFillMode = [&]
    {
      if (animation.GetFillMode() != computed::Animation::InitialFillMode())
      {
        return true;
      }
      return name == u8"forwards" || name == u8"backwards" || name == u8"both";
    };

    auto showsPlaysState = [&]
    {
      if (animation.GetPlayState() != computed::Animation::InitialPlayState())
      {
        return true;
      }
      return name == u8"running" || name == u8"paused";
    };

    SpaceSeparatedAppender list {state, builder};
    if (showsDuration)
    {
      list.Append(ResolvedAnimationDuration(animation.GetDuration(), animation, animations));
    }
    if (showsTimingFunction())
    {
      list.Append(animation.GetTimingFunction());
    }
    if (showsDelay)
    {
      list.Append(animation.GetDelay());
    }
    if (showsIterationCount())
    {
      list.Append(animation.GetIterationCount());
    }
    if (showsDirection())
    {
      list.Append(animation.GetDirection());
    }
    if (showsFillMode())
    {
      list.Append(animation.GetFillMode());
    }
    if (showsPlaysState())
    {
      list.Append(animation.GetPlayState());
    }
    if (animation.GetName() != computed::Animation::InitialName())
    {
      list.Append(animation.GetName());
    }
    if (animation.GetTimeline() != computed::Animation::InitialTimeline())
    {
      list.Append(animation.GetTimeline());
    }
    if (animation.GetComposition() != computed::Animation::InitialComposition())
    {
      list.Append(animation.GetComposition());
    }
    if (list.IsEmpty())
    {
      list.Append(keywords::None {});
    }
  }

  inline void AppendSingleTransition(ComputedStyleExtractorState &state, StringBuilder &builder,
                                     const computed::Transition &transition) noexcept
  {
    static const computed::EasingFunction initialTimingFunction(
      computed::Transition::InitialTimingFunction());

    // If we have a transition-delay but no transition-duration set, we must serialise
    // the transition-duration because they're both <time> values and transition-delay
    // comes first.
    auto showsDelay = transition.GetDelay() != computed::Transition::InitialDelay();
    auto showsDuration = showsDelay || transition.GetDuration() != computed::Transition::InitialDuration();

    SpaceSeparatedAppender list {state, builder};
    if (transition.GetProperty() != computed::Transition::InitialProperty())
    {
      list.Append(transition.GetProperty());
    }
    if (showsDuration)
    {
      list.Append(transition.GetDuration());
    }
    if (transition.GetTimingFunction() != initialTimingFunction)
    {
      list.Append(transition.GetTimingFunction());
    }
    if (showsDelay)
    {
      list.Append(transition.GetDelay());
    }
    if (transition.GetBehavior() != computed::Transition::InitialBehavior())
    {
      list.Append(transition.GetBehavior());
    }
    if (list.IsEmpty())
    {
      list.Append(keywords::All {});
    }
  }

  // MARK: - Custom Extractors

  inline void ComputedStyleExtractorCustom::ExtractCaretColorSerialisation(ComputedStyleExtractorState &state,
                                                                           StringBuilder &builder) noexcept
  {
    // The resolved value is the used one, so `auto` is a colour.
    // @see https://drafts.csswg.org/cssom-1/#resolved-values
    Serialise(builder, state.Style.CaretColor().ColorOrCurrentColor(), state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractBorderImageWidthSerialisation(ComputedStyleExtractorState &state,
                                                                       StringBuilder &builder) noexcept
  {
    Serialise(builder, state.Style.BorderImageWidth(), state.Style);
  }

  inline void ComputedStyleExtractorCustom::ExtractTransformSerialisation(ComputedStyleExtractorState &state,
                                                                          StringBuilder &builder) noexcept
  {
    if (!css::computed::HasTransform(state.Style))
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }

    if (state.Renderer)
    {
      Serialise(builder,
                TransformResolver::ComputeTransform(
                  state.Style, TransformDataForRenderer(UsedTransformBoxOf(state), state.Renderer), {}),
                state.Style);
      return;
    }

    // @see https://w3c.github.io/csswg-drafts/css-transforms-1/#serialization-of-the-computed-value
    // If we don't have a renderer, then the value should be "none" if we're asking for the
    // resolved value (such as when calling getComputedStyle()).
    if (state.ValueType == ComputedStyleExtractorState::PropertyValueType::Resolved)
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }

    Serialise(builder, state.Style.Transform(), state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractGridTemplateColumnsSerialisation(ComputedStyleExtractorState &state,
                                                                          StringBuilder &builder) noexcept
  {
    ExtractGridTemplateSerialisation<GridTrackSizingDirection::Columns>(state, builder);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractGridTemplateRowsSerialisation(ComputedStyleExtractorState &state,
                                                                       StringBuilder &builder) noexcept
  {
    ExtractGridTemplateSerialisation<GridTrackSizingDirection::Rows>(state, builder);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractAnimationDurationSerialisation(ComputedStyleExtractorState &state,
                                                                        StringBuilder &builder) noexcept
  {
    auto mapper = [&](auto &state, auto &builder, const auto &value,
                      const Maybe<computed::Animation> &animation, const auto &animations)
    {
      Serialise(builder, ResolvedAnimationDuration(value, animation, animations), state.Style);
    };
    ExtractCoordinatedValueListSerialisation<PropertyId::AnimationDuration>(state, builder,
                                                                            state.Style.Animations(), mapper);
  }

  inline void ComputedStyleExtractorCustom::ExtractColorSerialisation(ComputedStyleExtractorState &state,
                                                                      StringBuilder &builder) noexcept
  {
    Serialise(builder, computed::Color {state.Style.Color()}, state.Style);
  }

  // MARK: - Shorthands

  inline void
    ComputedStyleExtractorCustom::ExtractAnimationShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                         StringBuilder &builder) noexcept
  {
    auto &animations = state.Style.Animations();
    if (animations.IsInitial())
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }

    for (auto &animation : animations.ComputedValues())
    {
      // If any of the reset-only longhands are set, we cannot serialise this value.
      if (animation.IsTimelineSet() || animation.IsRangeStartSet() || animation.IsRangeEndSet())
      {
        return;
      }
    }

    AppendInterleaved(
      builder, animations.ComputedValues(), [&](auto &builder, const auto &animation)
      { AppendSingleAnimation(state, builder, animation, animations); }, u8", ");
  }

  inline void ComputedStyleExtractorCustom::ExtractAnimationRangeShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    auto mapper =
      [&](auto &state, auto &builder, const auto &value, const Maybe<computed::Animation> &, const auto &)
    {
      auto start = builder.Length();
      Serialise(builder, value.Start, state.Style);
      if (value.End.IsNormal()
          || (value.Start.GetName() == value.End.GetName() && value.End.HasDefaultOffset()))
      {
        return;
      }
      auto end = Serialise(value.End, state.Style);
      if (CSSOMStringView {builder}.substr(start) != end)
      {
        builder.Append(u8' ', end);
      }
    };
    ExtractCoordinatedValueListSerialisation<PropertyId::AnimationRange>(state, builder,
                                                                         state.Style.Animations(), mapper);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractBackgroundShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                          StringBuilder &builder) noexcept
  {
    auto layers = state.Style.BackgroundLayers().UsedValues();
    AppendInterleaved(
      builder, layers,
      [&](auto &builder, const auto &layer)
      {
        SpaceSeparatedAppender before {state, builder};
        // The colour is the last layer's.
        if (&layer == &layers.back())
        {
          before.AppendText(ExtractText(state, PropertyId::BackgroundColor));
        }
        AppendLayerProperties<PropertyId::BackgroundImage, PropertyId::BackgroundRepeat,
                              PropertyId::BackgroundAttachment, PropertyId::BackgroundPosition>(before,
                                                                                                layer);
        builder.Append(u8" / ");
        SpaceSeparatedAppender after {state, builder};
        AppendLayerProperties<PropertyId::BackgroundSize, PropertyId::BackgroundOrigin,
                              PropertyId::BackgroundClip>(after, layer);
      },
      u8", ");
  }

  inline void ComputedStyleExtractorCustom::ExtractBackgroundPositionShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    auto mapper = [](auto &state, auto &builder, const auto &value, const Maybe<computed::BackgroundLayer> &,
                     const auto &)
    {
      Serialise(builder, value, state.Style);
    };
    ExtractCoordinatedValueListSerialisation<PropertyId::BackgroundPosition>(
      state, builder, state.Style.BackgroundLayers(), mapper);
  }

  inline void ComputedStyleExtractorCustom::ExtractGlyphOrientationVerticalShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    switch (state.Style.GetWritingMode().ComputedTextOrientation())
    {
      case TextOrientation::Mixed:    builder.Append(u8"auto"); return;
      case TextOrientation::Upright:  builder.Append(u8"0deg"); return;
      case TextOrientation::Sideways: builder.Append(u8"90deg"); return;
    }
  }

  inline void ComputedStyleExtractorCustom::ExtractPageBreakAfterShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    SerialisePageBreak(state, builder, state.Style.BreakAfter());
  }

  inline void ComputedStyleExtractorCustom::ExtractPageBreakBeforeShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    SerialisePageBreak(state, builder, state.Style.BreakBefore());
  }

  inline void ComputedStyleExtractorCustom::ExtractPageBreakInsideShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    const auto value = state.Style.BreakInside();
    if (value == computed::BreakInside::Auto || value == computed::BreakInside::Avoid)
    {
      Serialise(builder, value, state.Style);
    }
  }

  constexpr inline Array<PropertyId, 4> BorderSections {PropertyId::BorderTop, PropertyId::BorderRight,
                                                        PropertyId::BorderBottom, PropertyId::BorderLeft};
  constexpr inline Array<PropertyId, 2> BorderBlockSections {PropertyId::BorderBlockStart,
                                                             PropertyId::BorderBlockEnd};
  constexpr inline Array<PropertyId, 2> BorderInlineSections {PropertyId::BorderInlineStart,
                                                              PropertyId::BorderInlineEnd};

  inline void
    ComputedStyleExtractorCustom::ExtractBorderShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                      StringBuilder &builder) noexcept
  {
    css::ExtractBorderShorthandSerialisation(state, builder, Span<const PropertyId> {BorderSections});
  }

  inline void
    ComputedStyleExtractorCustom::ExtractBorderBlockShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                           StringBuilder &builder) noexcept
  {
    css::ExtractBorderShorthandSerialisation(state, builder, Span<const PropertyId> {BorderBlockSections});
  }

  inline void
    ComputedStyleExtractorCustom::ExtractBorderImageShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                           StringBuilder &builder) noexcept
  {
    Serialise(builder, state.Style.BorderImage(), state.Style);
  }

  inline void ComputedStyleExtractorCustom::ExtractBorderInlineShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    css::ExtractBorderShorthandSerialisation(state, builder, Span<const PropertyId> {BorderInlineSections});
  }

  inline void ComputedStyleExtractorCustom::ExtractBorderRadiusShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    Serialise(builder, state.Style.BorderRadii(), state.Style);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractColumnsShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                       StringBuilder &builder) noexcept
  {
    if (state.Style.ColumnCount() == css::computed::InitialColumnCount())
    {
      Serialise(builder, state.Style.ColumnWidth(), state.Style);
      return;
    }
    if (state.Style.ColumnWidth() == css::computed::InitialColumnWidth())
    {
      Serialise(builder, state.Style.ColumnCount(), state.Style);
      return;
    }
    ExtractStandardSpaceSeparatedShorthandSerialisation(state, builder, css::ColumnsShorthand());
  }

  inline void
    ComputedStyleExtractorCustom::ExtractContainerShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                         StringBuilder &builder) noexcept
  {
    if (state.Style.ContainerNames().IsNone())
    {
      Serialise(builder, keywords::None {}, state.Style);
    }
    else
    {
      ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, PropertyId::ContainerName);
    }

    if (state.Style.ContainerType() == computed::ContainerType::Normal)
    {
      return;
    }

    builder.Append(u8" / ");
    ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, PropertyId::ContainerType);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractFlexFlowShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                        StringBuilder &builder) noexcept
  {
    if (state.Style.FlexWrap() == css::computed::InitialFlexWrap())
    {
      Serialise(builder, state.Style.FlexDirection(), state.Style);
      return;
    }
    if (state.Style.FlexDirection() == css::computed::InitialFlexDirection())
    {
      Serialise(builder, state.Style.FlexWrap(), state.Style);
      return;
    }
    ExtractStandardSpaceSeparatedShorthandSerialisation(state, builder, css::FlexFlowShorthand());
  }

  inline void
    ComputedStyleExtractorCustom::ExtractFontShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                    StringBuilder &builder) noexcept
  {
    auto &description = state.Style.GetFontDescription();
    auto fontWidth = FontWidthKeyword(description.Selection.Width);
    auto fontStyle = FontStyleKeyword(description.Selection.Slope, description.StyleAxis);

    auto propertiesResetByShorthandAreExpressible = [&]
    {
      // The font shorthand can express "font-variant-caps: small-caps". Overwrite with "normal" so we can use
      // IsAllNormal to check that all the other settings are normal.
      auto variantSettingsOmittingExpressible = description.Variants;
      if (variantSettingsOmittingExpressible.Caps == FontVariantCaps::Small)
      {
        variantSettingsOmittingExpressible.Caps = FontVariantCaps::Normal;
      }

      // When we add font-language-override, also add code to check for non-expressible values for it here.
      return variantSettingsOmittingExpressible.IsAllNormal() && fontWidth && fontStyle
             && description.SizeAdjust.IsNone() && description.FontKerning == Kerning::Auto
             && description.FeatureSettings.empty() && description.OpticalSizing == FontOpticalSizing::Auto
             && description.VariationSettings.empty();
    };

    // `[style] [variant] [weight] [width] size [/ line-height] family`, leaving out the parts that are
    // `normal`; nothing at all if a longhand the shorthand resets has a value it can't express.
    if (!propertiesResetByShorthandAreExpressible())
    {
      return;
    }

    SpaceSeparatedAppender parts {state, builder};
    if (*fontStyle != KeywordId::Normal)
    {
      parts.AppendText(css::ToString(*fontStyle));
    }
    if (description.Variants.Caps == FontVariantCaps::Small)
    {
      parts.Append(keywords::SmallCaps {});
    }
    if (float weight = description.Selection.Weight; weight != 400)
    {
      parts.Append(computed::Number<> {weight});
    }
    if (*fontWidth != KeywordId::Normal)
    {
      parts.AppendText(css::ToString(*fontWidth));
    }

    parts.Append(computed::Length<> {description.UnzoomedComputedSize()});
    if (auto lineHeight = ExtractText(state, PropertyId::LineHeight); lineHeight != u8"normal")
    {
      builder.Append(u8" / ", lineHeight);
    }
    parts.Append(state.Style.FontFamily());
  }

  inline void
    ComputedStyleExtractorCustom::ExtractFontVariantShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                           StringBuilder &builder) noexcept
  {
    SpaceSeparatedAppender values {state, builder};
    for (auto longhand : css::FontVariantShorthand())
    {
      // A longhand that's disabled has no text.
      if (auto text = ExtractText(state, longhand); !text.empty() && text != u8"normal")
      {
        values.AppendText(text);
      }
    }
    if (values.IsEmpty())
    {
      values.Append(keywords::Normal {});
    }
  }

  inline void
    ComputedStyleExtractorCustom::ExtractMaskShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                    StringBuilder &builder) noexcept
  {
    const auto &masks = state.Style.MaskLayers();
    if (masks.UsedLength() == 1 && !masks.UsedFirst().HasImage())
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }

    AppendInterleaved(
      builder, masks.UsedValues(),
      [&](auto &builder, const auto &layer)
      {
        SpaceSeparatedAppender before {state, builder};
        AppendLayerProperties<PropertyId::MaskImage, PropertyId::MaskPosition>(before, layer);
        builder.Append(u8" / ");
        SpaceSeparatedAppender after {state, builder};
        AppendLayerProperties<PropertyId::MaskSize, PropertyId::MaskRepeat, PropertyId::MaskOrigin,
                              PropertyId::MaskClip, PropertyId::MaskComposite, PropertyId::MaskMode>(after,
                                                                                                     layer);
      },
      u8", ");
  }

  inline void ComputedStyleExtractorCustom::ExtractMaskPositionShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    auto mapper =
      [](auto &state, auto &builder, const auto &value, const Maybe<computed::MaskLayer> &, const auto &)
    {
      Serialise(builder, value, state.Style);
    };
    ExtractCoordinatedValueListSerialisation<PropertyId::MaskPosition>(state, builder,
                                                                       state.Style.MaskLayers(), mapper);
  }

  inline void
    ComputedStyleExtractorCustom::ExtractOffsetShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                      StringBuilder &builder) noexcept
  {
    // [ <'offset-position'>? [ <'offset-path'> [ <'offset-distance'> || <'offset-rotate'> ]? ]? ]! [ /
    // <'offset-anchor'> ]?
    SpaceSeparatedAppender values {state, builder};
    if (const auto &position = state.Style.OffsetPosition(); !position.IsAuto() && !position.IsNormal())
    {
      values.Append(position);
    }

    bool nonInitialDistance = state.Style.OffsetDistance() != css::computed::InitialOffsetDistance();
    bool nonInitialRotate = state.Style.OffsetRotate() != css::computed::InitialOffsetRotate();
    if (css::computed::HasOffsetPath(state.Style) || nonInitialDistance || nonInitialRotate)
    {
      values.Append(state.Style.OffsetPath());
    }
    if (nonInitialDistance)
    {
      values.Append(state.Style.OffsetDistance());
    }
    if (nonInitialRotate)
    {
      values.Append(state.Style.OffsetRotate());
    }
    if (values.IsEmpty())
    {
      values.Append(keywords::Auto {});
    }

    if (const auto &anchor = state.Style.OffsetAnchor(); !anchor.IsAuto())
    {
      builder.Append(u8" / ");
      Serialise(builder, anchor, state.Style);
    }
  }

  inline void
    ComputedStyleExtractorCustom::ExtractPositionTryShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                           StringBuilder &builder) noexcept
  {
    if (state.Style.PositionTryOrder() == css::computed::InitialPositionTryOrder())
    {
      ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder,
                                                                 PropertyId::PositionTryFallbacks);
      return;
    }
    ExtractStandardSpaceSeparatedShorthandSerialisation(state, builder, css::PositionTryShorthand());
  }

  inline void ComputedStyleExtractorCustom::ExtractScrollTimelineShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    auto &timelines = state.Style.GetScrollTimelines();
    if (timelines.empty())
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }

    AppendInterleaved(
      builder, timelines,
      [&](auto &builder, auto &timeline)
      {
        krys_debug_assert(!timeline->GetName().View().empty());

        Serialise(builder, CustomIdentifier {timeline->GetName()}, state.Style);
        if (auto axis = timeline->Axis(); axis != ScrollAxis::Block)
        {
          builder.Append(u8' ');
          Serialise(builder, axis, state.Style);
        }
      },
      u8", ");
  }

  inline void ComputedStyleExtractorCustom::ExtractTextDecorationSkipShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    switch (state.Style.TextDecorationSkipInk())
    {
      case computed::TextDecorationSkipInk::None: Serialise(builder, keywords::None {}, state.Style); return;
      case computed::TextDecorationSkipInk::Auto: Serialise(builder, keywords::Auto {}, state.Style); return;
      case computed::TextDecorationSkipInk::All:  return;
    }
    krys_unreachable();
  }

  inline void
    ComputedStyleExtractorCustom::ExtractTransitionShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                          StringBuilder &builder) noexcept
  {
    auto &transitions = state.Style.Transitions();
    if (transitions.IsInitial())
    {
      Serialise(builder, keywords::All {}, state.Style);
      return;
    }

    AppendInterleaved(
      builder, transitions.ComputedValues(),
      [&](auto &builder, auto &transition) { AppendSingleTransition(state, builder, transition); }, u8", ");
  }

  inline void ComputedStyleExtractorCustom::ExtractViewTimelineShorthandSerialisation(
    ComputedStyleExtractorState &state, StringBuilder &builder) noexcept
  {
    auto &timelines = state.Style.GetViewTimelines();
    if (timelines.empty())
    {
      Serialise(builder, keywords::None {}, state.Style);
      return;
    }

    AppendInterleaved(
      builder, timelines,
      [&](auto &builder, auto &timeline)
      {
        krys_debug_assert(!timeline->GetName().View().empty());

        SpaceSeparatedAppender values {state, builder};
        values.Append(CustomIdentifier {timeline->GetName()});
        if (auto axis = timeline->Axis(); axis != ScrollAxis::Block)
        {
          values.Append(axis);
        }
        if (auto &insets = timeline->Insets(); !insets.Start().IsAuto() || !insets.End().IsAuto())
        {
          values.Append(insets);
        }
      },
      u8", ");
  }

  inline void
    ComputedStyleExtractorCustom::ExtractMarkerShorthandSerialisation(ComputedStyleExtractorState &state,
                                                                      StringBuilder &builder) noexcept
  {
    auto markerStart = state.Style.MarkerStart();
    auto markerMid = state.Style.MarkerMid();
    auto markerEnd = state.Style.MarkerEnd();
    if (markerStart == markerMid && markerMid == markerEnd)
    {
      Serialise(builder, markerStart, state.Style);
    }
  }
}
