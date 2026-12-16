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

#include "Krystal.Web/CSS/Resolution/StyleDifference.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/CSSOM/Extractor/ComputedStyleExtractor.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Used/TransformStyle.hpp"
#include "Krystal.Web/CSS/UI/Used/Outline.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordLookup.hpp"
#include "Krystal.Web/Rendering/Painting/InlineTextBoxStyle.hpp"

namespace krys::web::css
{
  // MARK: StyleDifferenceResult::Layout

  static bool PositionChangeIsMovementOnly(const computed::InsetBox &a, const computed::InsetBox &b,
                                           const computed::PreferredSize &width) noexcept
  {
    // If any unit types are different, then we can't guarantee
    // that this was just a movement.
    if (!a->Left().HasSameType(b->Left()) || !a->Right().HasSameType(b->Right())
        || !a->Top().HasSameType(b->Top()) || !a->Bottom().HasSameType(b->Bottom()))
    {
      return false;
    }

    // Only one unit can be non-auto in the horizontal direction and
    // in the vertical direction.  Otherwise the adjustment of values
    // is changing the size of the box.
    if (!a->Left().IsAuto() && !a->Right().IsAuto())
    {
      return false;
    }
    if (!a->Top().IsAuto() && !a->Bottom().IsAuto())
    {
      return false;
    }
    // If our width is auto and left or right is specified then this
    // is not just a movement - we need to resize to our container.
    if ((!a->Left().IsAuto() || !a->Right().IsAuto()) && width.IsIntrinsicOrAuto())
    {
      return false;
    }

    // One of the units is fixed or percent in both directions and stayed
    // that way in the new style.  Therefore all we are doing is moving.
    return true;
  }

  static bool ChangeAffectsVisualOverflow(const ComputedStyle &a, const ComputedStyle &b) noexcept
  {
    auto nonInheritedDataChangeAffectsVisualOverflow = [&]
    {
      if (&a.NonInheritedData() == &b.NonInheritedData())
      {
        return false;
      }

      if (a.NonInheritedData().MiscData.get() != b.NonInheritedData().MiscData.get()
          && a.NonInheritedData().MiscData->BoxShadow != b.NonInheritedData().MiscData->BoxShadow)
      {
        return true;
      }

      if (a.NonInheritedData().BackgroundData.get() != b.NonInheritedData().BackgroundData.get())
      {
        auto aHasOutlineInVisualOverflow = css::used::HasOutlineInVisualOverflow(a);
        auto bHasOutlineInVisualOverflow = css::used::HasOutlineInVisualOverflow(b);
        if (aHasOutlineInVisualOverflow != bHasOutlineInVisualOverflow
            || (aHasOutlineInVisualOverflow && bHasOutlineInVisualOverflow
                && css::used::OutlineSize(a) != css::used::OutlineSize(b)))
        {
          return true;
        }
      }

      return false;
    };

    auto textDecorationsDiffer = [&]
    {
      if (a.GetInheritedFlags().TextDecorationLineInEffect
          != b.GetInheritedFlags().TextDecorationLineInEffect)
      {
        return true;
      }

      if (&a.NonInheritedData() != &b.NonInheritedData()
          && a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get())
      {
        if (a.NonInheritedData().RareData->TextDecorationStyle
              != b.NonInheritedData().RareData->TextDecorationStyle
            || a.NonInheritedData().RareData->TextDecorationThickness
                 != b.NonInheritedData().RareData->TextDecorationThickness)
        {
          return true;
        }
      }

      if (&a.RareInheritedData() != &b.RareInheritedData())
      {
        if (a.RareInheritedData().TextUnderlineOffset != b.RareInheritedData().TextUnderlineOffset
            || a.RareInheritedData().TextUnderlinePosition != b.RareInheritedData().TextUnderlinePosition)
        {
          return true;
        }
      }

      return false;
    };

    if (nonInheritedDataChangeAffectsVisualOverflow())
    {
      return true;
    }

    if (&a.RareInheritedData() != &b.RareInheritedData()
        && a.RareInheritedData().TextShadow != b.RareInheritedData().TextShadow)
    {
      return true;
    }

    if (textDecorationsDiffer())
    {
      // Underlines are always drawn outside of their textbox bounds when text-underline-position: under;
      // is specified. We can take an early out here.
      if (IsAlignedForUnder(a) || IsAlignedForUnder(b))
      {
        return true;
      }

      if (InkOverflowForDecorations(a).DiffersFrom(InkOverflowForDecorations(b)))
      {
        return true;
      }
    }

    return false;
  }

  static bool SvgDataChangeRequiresLayout(const computed::SVGRenderStyle &a,
                                          const computed::SVGRenderStyle &b) noexcept
  {
    // Markers influence layout, as marker boundaries are cached in RenderSVGPath.
    if (a.InheritedResourceData != b.InheritedResourceData)
    {
      return true;
    }

    // All text related properties influence layout.
    if (a.InheritedFlags.TextAnchor != b.InheritedFlags.TextAnchor
        || a.NonInheritedFlags.AlignmentBaseline != b.NonInheritedFlags.AlignmentBaseline
        || a.NonInheritedFlags.DominantBaseline != b.NonInheritedFlags.DominantBaseline)
    {
      return true;
    }

    // Text related properties influence layout.
    if (a.MiscData->BaselineShift != b.MiscData->BaselineShift)
    {
      return true;
    }

    // The x and y properties influence layout.
    if (a.LayoutData != b.LayoutData)
    {
      return true;
    }

    // Some stroke properties influence layout, as the cached stroke boundaries need to be recalculated.
    if (!a.StrokeData->Stroke.HasSameType(b.StrokeData->Stroke)
        || a.StrokeData->Stroke.UrlDisregardingType() != b.StrokeData->Stroke.UrlDisregardingType()
        || a.StrokeData->StrokeDashArray != b.StrokeData->StrokeDashArray
        || a.StrokeData->StrokeDashOffset != b.StrokeData->StrokeDashOffset)
    {
      return true;
    }

    // vector-effect influences layout.
    if (a.NonInheritedFlags.VectorEffect != b.NonInheritedFlags.VectorEffect)
    {
      return true;
    }

    return false;
  }

  static bool MiscDataChangeRequiresLayout(
    const computed::MiscNonInheritedData &a, const computed::MiscNonInheritedData &b,
    EnumSet<StyleDifferenceContextSensitiveProperty> &changedContextSensitiveProperties) noexcept
  {
    krys_debug_assert(&a != &b);

    if (a.UsedAppearance != b.UsedAppearance || a.TextOverflow != b.TextOverflow)
    {
      return true;
    }

    if (a.FlexibleBox != b.FlexibleBox)
    {
      return true;
    }

    if (a.Order != b.Order || a.AlignItems != b.AlignItems || a.AlignContent != b.AlignContent
        || a.AlignSelf != b.AlignSelf || a.JustifyItems != b.JustifyItems
        || a.JustifyContent != b.JustifyContent || a.JustifySelf != b.JustifySelf)
    {
      return true;
    }

    if (a.MultiCol != b.MultiCol)
    {
      return true;
    }

    if (a.Transform.get() != b.Transform.get())
    {
      if (a.Transform->Transform.IsNone() != b.Transform->Transform.IsNone())
      {
        return true;
      }
      if (*a.Transform != *b.Transform)
      {
        changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::Transform);
        // Don't return; keep looking for another change
      }
    }

    if (a.Opacity.IsOpaque() != b.Opacity.IsOpaque())
    {
      // FIXME: We would like to use SimplifiedLayout here, but we can't quite do that yet.
      // We need to make sure SimplifiedLayout can operate correctly on RenderInlines (we will need
      // to add a selfNeedsSimplifiedLayout bit in order to not get confused and taint every line).
      // In addition we need to solve the floating object issue when layers come and go. Right now
      // a full layout is necessary to keep floating object lists sane.
      return true;
    }

    if (a.HasFilters() != b.HasFilters())
    {
      return true;
    }

    if (a.AspectRatio != b.AspectRatio)
    {
      return true;
    }

    return false;
  }

  static bool RareDataChangeRequiresLayout(
    const computed::RareNonInheritedData &a, const computed::RareNonInheritedData &b,
    EnumSet<StyleDifferenceContextSensitiveProperty> &changedContextSensitiveProperties) noexcept
  {
    krys_debug_assert(&a != &b);

    if (a.InitialLetter != b.InitialLetter)
    {
      return true;
    }

    if (a.ShapeMargin != b.ShapeMargin)
    {
      return true;
    }

    if (a.ColumnGap != b.ColumnGap || a.RowGap != b.RowGap)
    {
      return true;
    }

    // If the counter directives change, trigger a relayout to re-calculate counter values and rebuild the
    // counter node tree.
    if (a.Counters != b.Counters)
    {
      return true;
    }

    if (a.Scale != b.Scale || a.Rotate != b.Rotate || a.Translate != b.Translate)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::Transform);
    }

    if (a.OffsetPath != b.OffsetPath || a.OffsetPosition != b.OffsetPosition
        || a.OffsetDistance != b.OffsetDistance || a.OffsetAnchor != b.OffsetAnchor
        || a.OffsetRotate != b.OffsetRotate)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::Transform);
    }

    if (a.Grid != b.Grid || a.GridItem != b.GridItem)
    {
      return true;
    }

    if (a.WillChange != b.WillChange)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::WillChange);
      // Don't return; keep looking for another change
    }

    if (a.BreakBefore != b.BreakBefore || a.BreakAfter != b.BreakAfter || a.BreakInside != b.BreakInside)
    {
      return true;
    }

    // Whether an element in the top layer is rendered there changes its position and its layer's parent.
    if (a.Overlay != b.Overlay)
    {
      return true;
    }

    if (a.Isolation != b.Isolation)
    {
      // Ideally this would trigger a cheaper layout that just updates layer z-order trees
      // (webkit.org/b/190088).
      return true;
    }

    if (a.BackdropFilter->BackdropFilter.IsNone() != b.BackdropFilter->BackdropFilter.IsNone())
    {
      return true;
    }

    if (a.InputSecurity != b.InputSecurity)
    {
      return true;
    }

    auto usedContainA = css::used::Contain(computed::Contain::FromRaw(a.Contain),
                                           static_cast<computed::ContainerType>(a.ContainerType));
    auto usedContainB = css::used::Contain(computed::Contain::FromRaw(b.Contain),
                                           static_cast<computed::ContainerType>(b.ContainerType));
    if (usedContainA.Contains(computed::ContainValue::Size)
          != usedContainB.Contains(computed::ContainValue::Size)
        || usedContainA.Contains(computed::ContainValue::InlineSize)
             != usedContainB.Contains(computed::ContainValue::InlineSize)
        || usedContainA.Contains(computed::ContainValue::Layout)
             != usedContainB.Contains(computed::ContainValue::Layout))
    {
      return true;
    }

    // content-visibility:hidden turns on contain:size which requires relayout.
    if ((static_cast<computed::ContentVisibility>(a.ContentVisibility) == computed::ContentVisibility::Hidden)
        != (static_cast<computed::ContentVisibility>(b.ContentVisibility)
            == computed::ContentVisibility::Hidden))
    {
      return true;
    }

    if (a.ScrollPadding != b.ScrollPadding)
    {
      return true;
    }

    // These move the snap positions, which are found in layout.
    if (a.ScrollSnapType != b.ScrollSnapType || a.ScrollSnapAlign != b.ScrollSnapAlign
        || a.ScrollSnapStop != b.ScrollSnapStop || a.ScrollMargin != b.ScrollMargin)
    {
      return true;
    }

    if (a.ContainIntrinsicWidth != b.ContainIntrinsicWidth
        || a.ContainIntrinsicHeight != b.ContainIntrinsicHeight)
    {
      return true;
    }

    if (a.MarginTrim != b.MarginTrim)
    {
      return true;
    }

    if (a.ScrollbarGutter != b.ScrollbarGutter)
    {
      return true;
    }

    if (a.ScrollbarWidth != b.ScrollbarWidth)
    {
      return true;
    }

    if (a.TextBoxTrim != b.TextBoxTrim)
    {
      return true;
    }

    if (a.MaxLines != b.MaxLines)
    {
      return true;
    }

    if (a.OverflowContinue != b.OverflowContinue)
    {
      return true;
    }

    // CSS Anchor Positioning.
    if (a.AnchorScope != b.AnchorScope || a.PositionArea != b.PositionArea)
    {
      return true;
    }

    if (a.FieldSizing != b.FieldSizing)
    {
      return true;
    }

    return false;
  }

  static bool RareInheritedDataChangeRequiresLayout(const computed::RareInheritedData &a,
                                                    const computed::RareInheritedData &b) noexcept
  {
    krys_debug_assert(&a != &b);

    if (a.TextIndent != b.TextIndent || a.TextAlignLast != b.TextAlignLast || a.TextJustify != b.TextJustify
        || a.TextBoxEdge != b.TextBoxEdge || a.LineFitEdge != b.LineFitEdge || a.UsedZoom != b.UsedZoom
        || a.WordBreak != b.WordBreak || a.OverflowWrap != b.OverflowWrap || a.LineBreak != b.LineBreak
        || a.TextSecurity != b.TextSecurity || a.Hyphens != b.Hyphens
        || a.HyphenateLimitChars != b.HyphenateLimitChars || a.HyphenateCharacter != b.HyphenateCharacter
        || a.RubyPosition != b.RubyPosition || a.RubyAlign != b.RubyAlign || a.RubyOverhang != b.RubyOverhang
        || a.TextCombine != b.TextCombine || a.TextEmphasisStyle != b.TextEmphasisStyle
        || a.TextEmphasisPosition != b.TextEmphasisPosition || a.TabSize != b.TabSize
        || a.LineBoxSizing != b.LineBoxSizing || a.ImageOrientation != b.ImageOrientation
        || a.HangingPunctuation != b.HangingPunctuation || a.UsedContentVisibility != b.UsedContentVisibility
        || a.ListStyleType != b.ListStyleType || a.ListStyleImage != b.ListStyleImage
        || a.BlockEllipsis != b.BlockEllipsis)
    {
      return true;
    }

    // These properties affect the cached stroke bounding box rects.
    if (a.CapStyle != b.CapStyle || a.JoinStyle != b.JoinStyle || a.StrokeWidth != b.StrokeWidth
        || a.StrokeMiterLimit != b.StrokeMiterLimit)
    {
      return true;
    }

    if (a.Quotes != b.Quotes)
    {
      return true;
    }

    return false;
  }

  static bool ChangeRequiresLayout(
    const ComputedStyle &a, const ComputedStyle &b,
    EnumSet<StyleDifferenceContextSensitiveProperty> &changedContextSensitiveProperties) noexcept
  {
    if (&a.SvgStyle() != &b.SvgStyle() && SvgDataChangeRequiresLayout(a.SvgStyle(), b.SvgStyle()))
    {
      return true;
    }

    if (&a.NonInheritedData() != &b.NonInheritedData())
    {
      if (a.NonInheritedData().BoxData.get() != b.NonInheritedData().BoxData.get())
      {
        if (a.NonInheritedData().BoxData->Width != b.NonInheritedData().BoxData->Width
            || a.NonInheritedData().BoxData->MinWidth != b.NonInheritedData().BoxData->MinWidth
            || a.NonInheritedData().BoxData->MaxWidth != b.NonInheritedData().BoxData->MaxWidth
            || a.NonInheritedData().BoxData->Height != b.NonInheritedData().BoxData->Height
            || a.NonInheritedData().BoxData->MinHeight != b.NonInheritedData().BoxData->MinHeight
            || a.NonInheritedData().BoxData->MaxHeight != b.NonInheritedData().BoxData->MaxHeight)
        {
          return true;
        }

        if (a.NonInheritedData().BoxData->VerticalAlign != b.NonInheritedData().BoxData->VerticalAlign)
        {
          return true;
        }

        if (a.NonInheritedData().BoxData->BoxSizing != b.NonInheritedData().BoxData->BoxSizing)
        {
          return true;
        }

        if (a.NonInheritedData().BoxData->UsedZIndex.IsAuto()
            != b.NonInheritedData().BoxData->UsedZIndex.IsAuto())
        {
          return true;
        }
      }

      if (a.NonInheritedData().SurroundData.get() != b.NonInheritedData().SurroundData.get())
      {
        if (a.NonInheritedData().SurroundData->Margin != b.NonInheritedData().SurroundData->Margin)
        {
          return true;
        }

        if (a.NonInheritedData().SurroundData->Padding != b.NonInheritedData().SurroundData->Padding)
        {
          return true;
        }

        // If our border widths change, then we need to layout. Other changes to borders only necessitate a
        // repaint.
        if (a.BorderLeftWidth() != b.BorderLeftWidth() || a.BorderTopWidth() != b.BorderTopWidth()
            || a.BorderBottomWidth() != b.BorderBottomWidth() || a.BorderRightWidth() != b.BorderRightWidth())
        {
          return true;
        }

        if (a.Position() != computed::PositionType::Static)
        {
          if (a.NonInheritedData().SurroundData->Inset != b.NonInheritedData().SurroundData->Inset)
          {
            // FIXME: We would like to use SimplifiedLayout for relative positioning, but we can't quite do
            // that yet. We need to make sure SimplifiedLayout can operate correctly on RenderInlines (we will
            // need to add a selfNeedsSimplifiedLayout bit in order to not get confused and taint every line).
            if (a.Position() != computed::PositionType::Absolute)
            {
              return true;
            }

            // Optimize for the case where a positioned layer is moving but not changing size.
            if (!PositionChangeIsMovementOnly(a.NonInheritedData().SurroundData->Inset,
                                              b.NonInheritedData().SurroundData->Inset,
                                              a.NonInheritedData().BoxData->Width))
            {
              return true;
            }
          }
        }
      }
    }

    // FIXME: We should add an optimized form of layout that just recomputes visual overflow.
    if (ChangeAffectsVisualOverflow(a, b))
    {
      return true;
    }

    if (&a.NonInheritedData() != &b.NonInheritedData())
    {
      if (a.NonInheritedData().MiscData.get() != b.NonInheritedData().MiscData.get()
          && MiscDataChangeRequiresLayout(*a.NonInheritedData().MiscData, *b.NonInheritedData().MiscData,
                                          changedContextSensitiveProperties))
      {
        return true;
      }

      if (a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get()
          && RareDataChangeRequiresLayout(*a.NonInheritedData().RareData, *b.NonInheritedData().RareData,
                                          changedContextSensitiveProperties))
      {
        return true;
      }
    }

    if (&a.RareInheritedData() != &b.RareInheritedData()
        && RareInheritedDataChangeRequiresLayout(a.RareInheritedData(), b.RareInheritedData()))
    {
      return true;
    }

    if (&a.InheritedData() != &b.InheritedData())
    {
      if (a.InheritedData().LineHeight != b.InheritedData().LineHeight
          || a.InheritedData().BorderSpacing != b.InheritedData().BorderSpacing)
      {
        return true;
      }

      if (a.InheritedData().FontData != b.InheritedData().FontData)
      {
        return true;
      }
    }

    if (a.GetNonInheritedFlags().Position != b.GetNonInheritedFlags().Position
        || a.GetNonInheritedFlags().Floating != b.GetNonInheritedFlags().Floating
        || a.GetNonInheritedFlags().OriginalDisplay != b.GetNonInheritedFlags().OriginalDisplay)
    {
      return true;
    }

    if (static_cast<computed::Display>(a.GetNonInheritedFlags().EffectiveDisplay) >= computed::Display::Table)
    {
      if (a.GetInheritedFlags().BorderCollapse != b.GetInheritedFlags().BorderCollapse
          || a.GetInheritedFlags().EmptyCells != b.GetInheritedFlags().EmptyCells
          || a.GetInheritedFlags().CaptionSide != b.GetInheritedFlags().CaptionSide
          || a.TableLayout() != b.TableLayout())
      {
        return true;
      }

      // In the collapsing border model, 'hidden' suppresses other borders, while 'none'
      // does not, so these style differences can be width differences.
      if (a.GetInheritedFlags().BorderCollapse
          && ((a.BorderTopStyle() == computed::BorderStyle::Hidden
               && b.BorderTopStyle() == computed::BorderStyle::None)
              || (a.BorderTopStyle() == computed::BorderStyle::None
                  && b.BorderTopStyle() == computed::BorderStyle::Hidden)
              || (a.BorderBottomStyle() == computed::BorderStyle::Hidden
                  && b.BorderBottomStyle() == computed::BorderStyle::None)
              || (a.BorderBottomStyle() == computed::BorderStyle::None
                  && b.BorderBottomStyle() == computed::BorderStyle::Hidden)
              || (a.BorderLeftStyle() == computed::BorderStyle::Hidden
                  && b.BorderLeftStyle() == computed::BorderStyle::None)
              || (a.BorderLeftStyle() == computed::BorderStyle::None
                  && b.BorderLeftStyle() == computed::BorderStyle::Hidden)
              || (a.BorderRightStyle() == computed::BorderStyle::Hidden
                  && b.BorderRightStyle() == computed::BorderStyle::None)
              || (a.BorderRightStyle() == computed::BorderStyle::None
                  && b.BorderRightStyle() == computed::BorderStyle::Hidden)))
      {
        return true;
      }
    }

    if (static_cast<computed::Display>(a.GetNonInheritedFlags().EffectiveDisplay)
        == computed::Display::ListItem)
    {
      if (a.GetInheritedFlags().ListStylePosition != b.GetInheritedFlags().ListStylePosition
          || a.RareInheritedData().ListStyleType != b.RareInheritedData().ListStyleType)
      {
        return true;
      }
    }

    if (a.GetInheritedFlags().TextAlign != b.GetInheritedFlags().TextAlign
        || a.GetInheritedFlags().TextTransform != b.GetInheritedFlags().TextTransform
        || a.GetInheritedFlags().WhiteSpaceCollapse != b.GetInheritedFlags().WhiteSpaceCollapse
        || a.GetInheritedFlags().TextWrapMode != b.GetInheritedFlags().TextWrapMode
        || a.GetInheritedFlags().TextWrapStyle != b.GetInheritedFlags().TextWrapStyle
        || a.GetNonInheritedFlags().Clear != b.GetNonInheritedFlags().Clear
        || a.GetNonInheritedFlags().UnicodeBidi != b.GetNonInheritedFlags().UnicodeBidi)
    {
      return true;
    }

    if (a.GetWritingMode() != b.GetWritingMode())
    {
      return true;
    }

    // Overflow returns a layout hint.
    if (a.GetNonInheritedFlags().OverflowX != b.GetNonInheritedFlags().OverflowX
        || a.GetNonInheritedFlags().OverflowY != b.GetNonInheritedFlags().OverflowY)
    {
      return true;
    }

    if ((css::used::Visibility(a) == computed::Visibility::Collapse)
        != (css::used::Visibility(b) == computed::Visibility::Collapse))
    {
      return true;
    }

    bool aHasFirstLineStyle = a.HasPseudoStyle(css::PseudoElementType::FirstLine);
    if (aHasFirstLineStyle != b.HasPseudoStyle(css::PseudoElementType::FirstLine))
    {
      return true;
    }

    if (aHasFirstLineStyle)
    {
      auto *aFirstLineStyle = a.GetCachedPseudoStyle({css::PseudoElementType::FirstLine});
      if (!aFirstLineStyle)
      {
        return true;
      }
      auto *bFirstLineStyle = b.GetCachedPseudoStyle({css::PseudoElementType::FirstLine});
      if (!bFirstLineStyle)
      {
        return true;
      }
      // FIXME: Not all first line style changes actually need layout.
      if (*aFirstLineStyle != *bFirstLineStyle)
      {
        return true;
      }
    }

    return false;
  }

  // MARK: StyleDifferenceResult::LayoutOutOfFlowMovementOnly

  static bool
    ChangeRequiresOutOfFlowMovementLayoutOnly(const ComputedStyle &a, const ComputedStyle &b,
                                              EnumSet<StyleDifferenceContextSensitiveProperty> &) noexcept
  {
    if (a.Position() != computed::PositionType::Absolute)
    {
      return false;
    }

    // Optimize for the case where a out-of-flow box is moving but not changing size.
    return a.NonInheritedData().SurroundData->Inset != b.NonInheritedData().SurroundData->Inset
           && PositionChangeIsMovementOnly(a.NonInheritedData().SurroundData->Inset,
                                           b.NonInheritedData().SurroundData->Inset,
                                           a.NonInheritedData().BoxData->Width);
  }

  // MARK: StyleDifferenceResult::RepaintLayer

  static bool MiscDataChangeRequiresLayerRepaint(
    const computed::MiscNonInheritedData &a, const computed::MiscNonInheritedData &b,
    EnumSet<StyleDifferenceContextSensitiveProperty> &changedContextSensitiveProperties) noexcept
  {
    if (a.Opacity != b.Opacity)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::Opacity);
      // Don't return true; keep looking for another change.
    }

    if (a.Filter != b.Filter)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::Filter);
      // Don't return true; keep looking for another change.
    }

    // FIXME: In SVG this needs to trigger a layout.
    if (a.Mask != b.Mask)
    {
      return true;
    }

    return false;
  }

  static bool RareDataChangeRequiresLayerRepaint(
    const computed::RareNonInheritedData &a, const computed::RareNonInheritedData &b,
    EnumSet<StyleDifferenceContextSensitiveProperty> &changedContextSensitiveProperties) noexcept
  {
    if (a.EffectiveBlendMode != b.EffectiveBlendMode)
    {
      return true;
    }

    if (a.BackdropFilter != b.BackdropFilter)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::Filter);
      // Don't return true; keep looking for another change.
    }

    // FIXME: In SVG this needs to trigger a layout.
    if (a.MaskBorder != b.MaskBorder)
    {
      return true;
    }

    return false;
  }

  static bool ChangeRequiresLayerRepaint(
    const ComputedStyle &a, const ComputedStyle &b,
    EnumSet<StyleDifferenceContextSensitiveProperty> &changedContextSensitiveProperties) noexcept
  {
    // Style::Resolver has ensured that zIndex is non-auto only if it's applicable.

    if (&a.NonInheritedData() != &b.NonInheritedData())
    {
      if (a.NonInheritedData().BoxData.get() != b.NonInheritedData().BoxData.get())
      {
        if (a.NonInheritedData().BoxData->UsedZIndex != b.NonInheritedData().BoxData->UsedZIndex)
        {
          return true;
        }
      }

      if (a.Position() != computed::PositionType::Static)
      {
        if (a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get())
        {
          if (a.NonInheritedData().RareData->Clip != b.NonInheritedData().RareData->Clip)
          {
            changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::ClipRect);
            return true;
          }
        }
      }

      if (a.NonInheritedData().MiscData.get() != b.NonInheritedData().MiscData.get()
          && MiscDataChangeRequiresLayerRepaint(*a.NonInheritedData().MiscData,
                                                *b.NonInheritedData().MiscData,
                                                changedContextSensitiveProperties))
      {
        return true;
      }

      if (a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get()
          && RareDataChangeRequiresLayerRepaint(*a.NonInheritedData().RareData,
                                                *b.NonInheritedData().RareData,
                                                changedContextSensitiveProperties))
      {
        return true;
      }
    }

    if (&a.RareInheritedData() != &b.RareInheritedData()
        && a.RareInheritedData().DynamicRangeLimit != b.RareInheritedData().DynamicRangeLimit)
    {
      return true;
    }

    bool currentColorDiffers = a.InheritedData().Color != b.InheritedData().Color;
    if (currentColorDiffers)
    {
      if (a.Filter().HasFilterThatRequiresRepaintForCurrentColorChange()
          || a.BackdropFilter().HasFilterThatRequiresRepaintForCurrentColorChange())
      {
        return true;
      }
    }

    return false;
  }

  // MARK: StyleDifferenceResult::Repaint

  static bool RequiresPainting(const ComputedStyle &style) noexcept
  {
    if (css::used::Visibility(style) == computed::Visibility::Hidden)
    {
      return false;
    }
    if (style.Opacity().IsTransparent())
    {
      return false;
    }
    return true;
  }

  static bool OutlineIsVisible(const computed::BackgroundData::OutlineValues &outline) noexcept
  {
    if (!outline.OutlineWidth
        || static_cast<computed::OutlineStyle>(outline.OutlineStyle) == computed::OutlineStyle::None)
    {
      return false;
    }
    const auto &color = outline.OutlineColor;
    return !(color.IsResolvedColor() && color.GetResolvedColor().IsValid()
             && !color.GetResolvedColor().IsVisible());
  }

  static bool IsEquivalentForPainting(const computed::BackgroundData &a, const computed::BackgroundData &b,
                                      bool currentColorDiffers) noexcept
  {
    if (&a == &b)
    {
      krys_debug_assert(currentColorDiffers);
      return !a.BackgroundColor.ContainsCurrentColor() && !a.Outline.OutlineColor.ContainsCurrentColor();
    }

    if (a.Background != b.Background || a.BackgroundColor != b.BackgroundColor)
    {
      return false;
    }
    if (currentColorDiffers && a.BackgroundColor.ContainsCurrentColor())
    {
      return false;
    }
    if (!OutlineIsVisible(a.Outline) && !OutlineIsVisible(b.Outline))
    {
      return true;
    }
    if (currentColorDiffers && a.Outline.OutlineColor.ContainsCurrentColor())
    {
      return false;
    }
    return a.Outline == b.Outline;
  }

  static bool BorderContainsCurrentColor(const ComputedStyle &style) noexcept
  {
    for (const auto *side :
         {&style.BorderTop(), &style.BorderRight(), &style.BorderBottom(), &style.BorderLeft()})
    {
      if (side->IsVisible() && side->Color.ContainsCurrentColor())
      {
        return true;
      }
    }
    return false;
  }

  static bool BorderIsEquivalentForPainting(const ComputedStyle &a, const ComputedStyle &b,
                                            bool currentColorDiffers) noexcept
  {
    if (a.NonInheritedData().SurroundData.get() == b.NonInheritedData().SurroundData.get())
    {
      krys_debug_assert(currentColorDiffers);
      return !BorderContainsCurrentColor(a);
    }

    if (!a.BorderEqual(b))
    {
      return false;
    }

    if (!currentColorDiffers)
    {
      return true;
    }

    return !BorderContainsCurrentColor(a);
  }

  static bool ColorChangeRequiresRepaint(const computed::Color &a, const computed::Color &b,
                                         bool currentColorDiffers) noexcept
  {
    if (a != b)
    {
      return true;
    }

    if (a.ContainsCurrentColor())
    {
      krys_debug_assert(b.ContainsCurrentColor());
      return currentColorDiffers;
    }

    return false;
  }

  static bool SvgDataChangeRequiresRepaint(const computed::SVGRenderStyle &a,
                                           const computed::SVGRenderStyle &b,
                                           bool currentColorDiffers) noexcept
  {
    if (&a == &b)
    {
      krys_debug_assert(currentColorDiffers);
      return ContainsCurrentColor(a.StrokeData->Stroke) || a.MiscData->FloodColor.ContainsCurrentColor()
             || a.MiscData->LightingColor.ContainsCurrentColor() || ContainsCurrentColor(a.FillData->Fill);
    }

    if (a.StrokeData->StrokeOpacity != b.StrokeData->StrokeOpacity
        || ColorChangeRequiresRepaint(a.StrokeData->Stroke.ColorDisregardingType(),
                                      b.StrokeData->Stroke.ColorDisregardingType(), currentColorDiffers))
    {
      return true;
    }

    // Painting related properties only need repaints.
    if (ColorChangeRequiresRepaint(a.MiscData->FloodColor, b.MiscData->FloodColor, currentColorDiffers)
        || a.MiscData->FloodOpacity != b.MiscData->FloodOpacity
        || ColorChangeRequiresRepaint(a.MiscData->LightingColor, b.MiscData->LightingColor,
                                      currentColorDiffers))
    {
      return true;
    }

    // If fill data changes, we just need to repaint. Fill boundaries are not influenced by this, only by the
    // Path, that RenderSVGPath contains.
    if (!a.FillData->Fill.HasSameType(b.FillData->Fill)
        || ColorChangeRequiresRepaint(a.FillData->Fill.ColorDisregardingType(),
                                      b.FillData->Fill.ColorDisregardingType(), currentColorDiffers)
        || a.FillData->Fill.UrlDisregardingType() != b.FillData->Fill.UrlDisregardingType()
        || a.FillData->FillOpacity != b.FillData->FillOpacity)
    {
      return true;
    }

    // If gradient stops change, we just need to repaint. Style updates are already handled through
    // RenderSVGGradientStop.
    if (a.StopData != b.StopData)
    {
      return true;
    }

    // Changes of these flags only cause repaints.
    if (a.InheritedFlags.ShapeRendering != b.InheritedFlags.ShapeRendering
        || a.InheritedFlags.ClipRule != b.InheritedFlags.ClipRule
        || a.InheritedFlags.FillRule != b.InheritedFlags.FillRule
        || a.InheritedFlags.ColorInterpolation != b.InheritedFlags.ColorInterpolation
        || a.InheritedFlags.ColorInterpolationFilters != b.InheritedFlags.ColorInterpolationFilters)
    {
      return true;
    }

    if (a.NonInheritedFlags.MaskType != b.NonInheritedFlags.MaskType)
    {
      return true;
    }

    return false;
  }

  static bool MiscDataChangeRequiresRepaint(const computed::MiscNonInheritedData &a,
                                            const computed::MiscNonInheritedData &b,
                                            EnumSet<StyleDifferenceContextSensitiveProperty> &) noexcept
  {
    if (a.UserDrag != b.UserDrag || a.ObjectFit != b.ObjectFit || a.ObjectPosition != b.ObjectPosition)
    {
      return true;
    }

    return false;
  }

  static bool RareDataChangeRequiresRepaint(
    const computed::RareNonInheritedData &a, const computed::RareNonInheritedData &b,
    EnumSet<StyleDifferenceContextSensitiveProperty> &changedContextSensitiveProperties) noexcept
  {
    if (a.ShapeOutside != b.ShapeOutside)
    {
      return true;
    }

    // FIXME: this should probably be moved to changeRequiresLayerRepaint().
    if (a.ClipPath != b.ClipPath)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::ClipPath);
      // Don't return true; keep looking for another change.
    }

    if (a.TextDecorationStyle != b.TextDecorationStyle || a.TextDecorationColor != b.TextDecorationColor
        || a.TextDecorationThickness != b.TextDecorationThickness)
    {
      return true;
    }

    return false;
  }

  static bool RareInheritedDataChangeRequiresRepaint(const computed::RareInheritedData &a,
                                                     const computed::RareInheritedData &b) noexcept
  {
    return a.EffectiveInert != b.EffectiveInert || a.UserModify != b.UserModify
           || a.UserSelect != b.UserSelect || a.ImageRendering != b.ImageRendering
           || a.AccentColor != b.AccentColor || a.ScrollbarColor != b.ScrollbarColor
           || a.InsideSubmitButton != b.InsideSubmitButton || a.ColorScheme != b.ColorScheme;
  }

  static bool ChangedCustomPaintWatchedProperty(const ComputedStyle &a,
                                                const computed::RareNonInheritedData &aData,
                                                const ComputedStyle &b,
                                                const computed::RareNonInheritedData &bData) noexcept
  {
    auto &propertiesA = aData.CustomPaintWatchedProperties;
    auto &propertiesB = bData.CustomPaintWatchedProperties;

    if (!propertiesA.empty() || !propertiesB.empty()) KRYS_UNLIKELY
    {
      // FIXME: We should not need to use Style::Extractor here.
      ComputedStyleExtractor extractor(static_cast<Element *>(nullptr));

      for (auto *watchPropertiesMap : {&propertiesA, &propertiesB})
      {
        for (auto &name : *watchPropertiesMap)
        {
          if (css::IsCustomPropertyName(name.View()))
          {
            auto *valueA = a.CustomPropertyValue(name);
            auto *valueB = b.CustomPropertyValue(name);

            if (valueA != valueB && (!valueA || !valueB || *valueA != *valueB))
            {
              return true;
            }
          }
          else if (auto propertyId = css::PropertyIdFromName(name.View()); propertyId != PropertyId::Invalid)
          {
            if (extractor.PropertyValueSerialisationInStyle(a, propertyId)
                != extractor.PropertyValueSerialisationInStyle(b, propertyId))
            {
              return true;
            }
          }
        }
      }
    }

    return false;
  }

  static bool ChangeRequiresRepaint(
    const ComputedStyle &a, const ComputedStyle &b,
    EnumSet<StyleDifferenceContextSensitiveProperty> &changedContextSensitiveProperties) noexcept
  {
    bool currentColorDiffers = a.InheritedData().Color != b.InheritedData().Color;

    if (currentColorDiffers || &a.SvgStyle() != &b.SvgStyle())
    {
      if (SvgDataChangeRequiresRepaint(a.SvgStyle(), b.SvgStyle(), currentColorDiffers))
      {
        return true;
      }
    }

    if (!RequiresPainting(a) && !RequiresPainting(b))
    {
      return false;
    }

    if (css::used::Visibility(a) != css::used::Visibility(b)
        || a.GetInheritedFlags().PrintColorAdjust != b.GetInheritedFlags().PrintColorAdjust)
    {
      return true;
    }

    if (currentColorDiffers || &a.NonInheritedData() != &b.NonInheritedData())
    {
      if (currentColorDiffers
          || a.NonInheritedData().BackgroundData.get() != b.NonInheritedData().BackgroundData.get())
      {
        if (!IsEquivalentForPainting(*a.NonInheritedData().BackgroundData,
                                     *b.NonInheritedData().BackgroundData, currentColorDiffers))
        {
          return true;
        }
      }

      if (currentColorDiffers
          || a.NonInheritedData().SurroundData.get() != b.NonInheritedData().SurroundData.get())
      {
        if (!BorderIsEquivalentForPainting(a, b, currentColorDiffers))
        {
          return true;
        }
      }
    }

    if (&a.NonInheritedData() != &b.NonInheritedData())
    {
      if (a.NonInheritedData().MiscData.get() != b.NonInheritedData().MiscData.get()
          && MiscDataChangeRequiresRepaint(*a.NonInheritedData().MiscData, *b.NonInheritedData().MiscData,
                                           changedContextSensitiveProperties))
      {
        return true;
      }

      if (a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get()
          && RareDataChangeRequiresRepaint(*a.NonInheritedData().RareData, *b.NonInheritedData().RareData,
                                           changedContextSensitiveProperties))
      {
        return true;
      }
    }

    if (&a.RareInheritedData() != &b.RareInheritedData()
        && RareInheritedDataChangeRequiresRepaint(a.RareInheritedData(), b.RareInheritedData()))
    {
      return true;
    }

    if (ChangedCustomPaintWatchedProperty(a, *a.NonInheritedData().RareData, b,
                                          *b.NonInheritedData().RareData))
    {
      return true;
    }

    return false;
  }

  // MARK: StyleDifferenceResult::RepaintIfText

  static bool ChangeRequiresRepaintIfText(const ComputedStyle &a, const ComputedStyle &b,
                                          EnumSet<StyleDifferenceContextSensitiveProperty> &) noexcept
  {
    // FIXME: Does this code need to consider currentColorDiffers? webkit.org/b/266833
    if (a.InheritedData().Color != b.InheritedData().Color)
    {
      return true;
    }

    // Note that we may reach this function with mutated text-decoration values (e.g. thickness), when visual
    // overflow recompute is not required. see `changeAffectsVisualOverflow`
    if (a.GetInheritedFlags().TextDecorationLineInEffect != b.GetInheritedFlags().TextDecorationLineInEffect
        || a.GetNonInheritedFlags().TextDecorationLine != b.GetNonInheritedFlags().TextDecorationLine)
    {
      return true;
    }

    if (&a.RareInheritedData() != &b.RareInheritedData())
    {
      if (a.RareInheritedData().TextDecorationSkipInk != b.RareInheritedData().TextDecorationSkipInk
          || a.RareInheritedData().TextEmphasisColor != b.RareInheritedData().TextEmphasisColor
          || a.RareInheritedData().TextEmphasisStyle != b.RareInheritedData().TextEmphasisStyle
          || a.RareInheritedData().StrokeColor != b.RareInheritedData().StrokeColor
          || a.RareInheritedData().CaretColor != b.RareInheritedData().CaretColor
          || a.RareInheritedData().TextUnderlineOffset != b.RareInheritedData().TextUnderlineOffset)
      {
        return true;
      }
    }

    return false;
  }

  // MARK: StyleDifferenceResult::RecompositeLayer

  static bool ChangeRequiresRecompositeLayer(const ComputedStyle &a, const ComputedStyle &b,
                                             EnumSet<StyleDifferenceContextSensitiveProperty> &) noexcept
  {
    if (a.GetInheritedFlags().PointerEvents != b.GetInheritedFlags().PointerEvents)
    {
      return true;
    }

    if (&a.NonInheritedData() != &b.NonInheritedData()
        && a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get())
    {
      if (css::used::TransformStyle(a) != css::used::TransformStyle(b)
          || a.NonInheritedData().RareData->BackfaceVisibility
               != b.NonInheritedData().RareData->BackfaceVisibility
          || a.NonInheritedData().RareData->Perspective != b.NonInheritedData().RareData->Perspective
          || a.NonInheritedData().RareData->PerspectiveOrigin
               != b.NonInheritedData().RareData->PerspectiveOrigin
          || a.NonInheritedData().RareData->OverscrollBehaviorX
               != b.NonInheritedData().RareData->OverscrollBehaviorX
          || a.NonInheritedData().RareData->OverscrollBehaviorY
               != b.NonInheritedData().RareData->OverscrollBehaviorY)
      {
        return true;
      }
    }

    if (&a.RareInheritedData() != &b.RareInheritedData()
        && a.RareInheritedData().EffectiveInert != b.RareInheritedData().EffectiveInert)
    {
      return true;
    }

    return false;
  }

  // MARK: - Exported Functions

  StyleDifference GetDifference(const ComputedStyle &a, const ComputedStyle &b) noexcept
  {
    auto changedContextSensitiveProperties = EnumSet<StyleDifferenceContextSensitiveProperty>();

    if (ChangeRequiresLayout(a, b, changedContextSensitiveProperties))
    {
      return {StyleDifferenceResult::Layout, changedContextSensitiveProperties};
    }

    if (ChangeRequiresOutOfFlowMovementLayoutOnly(a, b, changedContextSensitiveProperties))
    {
      return {StyleDifferenceResult::LayoutOutOfFlowMovementOnly, changedContextSensitiveProperties};
    }

    if (ChangeRequiresLayerRepaint(a, b, changedContextSensitiveProperties))
    {
      return {StyleDifferenceResult::RepaintLayer, changedContextSensitiveProperties};
    }

    if (ChangeRequiresRepaint(a, b, changedContextSensitiveProperties))
    {
      return {StyleDifferenceResult::Repaint, changedContextSensitiveProperties};
    }

    if (ChangeRequiresRepaintIfText(a, b, changedContextSensitiveProperties))
    {
      return {StyleDifferenceResult::RepaintIfText, changedContextSensitiveProperties};
    }

    // FIXME: RecompositeLayer should also behave as a priority bit (e.g when the style change requires
    // layout, we know that the content also needs repaint and it will eventually get repainted, but a repaint
    // type of change (e.g. color change) does not necessarily trigger recomposition).
    if (ChangeRequiresRecompositeLayer(a, b, changedContextSensitiveProperties))
    {
      return {StyleDifferenceResult::RecompositeLayer, changedContextSensitiveProperties};
    }

    // Cursors are not checked, since they will be set appropriately in response to mouse events,
    // so they don't need to cause any repaint or layout.

    // Animations don't need to be checked either.  We always set the new style on the RenderObject, so we
    // will get a chance to fire off the resulting transition properly.
    return {StyleDifferenceResult::Equal, changedContextSensitiveProperties};
  }

  bool DifferenceRequiresLayerRepaint(const ComputedStyle &a, const ComputedStyle &b,
                                      bool isComposited) noexcept
  {
    auto changedContextSensitiveProperties = EnumSet<StyleDifferenceContextSensitiveProperty>();

    if (ChangeRequiresRepaint(a, b, changedContextSensitiveProperties))
    {
      return true;
    }

    if (isComposited && ChangeRequiresLayerRepaint(a, b, changedContextSensitiveProperties))
    {
      return changedContextSensitiveProperties.contains(StyleDifferenceContextSensitiveProperty::ClipRect);
    }

    return false;
  }

  bool BorderIsEquivalentForPainting(const ComputedStyle &a, const ComputedStyle &b) noexcept
  {
    bool colorDiffers = a.Color() != b.Color();

    if (!colorDiffers
        && (&a.NonInheritedData() == &b.NonInheritedData()
            || a.NonInheritedData().SurroundData.get() == b.NonInheritedData().SurroundData.get()
            || a.BorderEqual(b)))
    {
      return true;
    }

    return BorderIsEquivalentForPainting(a, b, colorDiffers);
  }

  bool ScrollAnchoringSuppressionStyleDidChange(const ComputedStyle &after,
                                                const ComputedStyle *before) noexcept
  {
    if (!before)
    {
      return false;
    }
    const auto &box = after.NonInheritedData().BoxData;
    const auto &beforeBox = before->NonInheritedData().BoxData;
    if (box.get() != beforeBox.get()
        && (box->Width != beforeBox->Width || box->MinWidth != beforeBox->MinWidth
            || box->MaxWidth != beforeBox->MaxWidth || box->Height != beforeBox->Height
            || box->MinHeight != beforeBox->MinHeight || box->MaxHeight != beforeBox->MaxHeight))
    {
      return true;
    }
    if (after.OverflowAnchor() != before->OverflowAnchor() && after.OverflowAnchor() == OverflowAnchor::None)
    {
      return true;
    }
    if (after.Position() != before->Position())
    {
      return true;
    }
    const auto &surround = after.NonInheritedData().SurroundData;
    const auto &beforeSurround = before->NonInheritedData().SurroundData;
    if (surround.get() != beforeSurround.get()
        && (surround->Margin != beforeSurround->Margin || surround->Padding != beforeSurround->Padding))
    {
      return true;
    }
    if (after.Position() != computed::PositionType::Static && surround->Inset != beforeSurround->Inset)
    {
      return true;
    }
    return computed::HasTransformRelatedProperty(after) != computed::HasTransformRelatedProperty(*before)
           || after.Transform() != before->Transform();
  }

  bool OutOfFlowPositionStyleDidChange(const ComputedStyle &after, const ComputedStyle *before) noexcept
  {
    return before && IsOutOfFlow(after.Position()) != IsOutOfFlow(before->Position());
  }
}
