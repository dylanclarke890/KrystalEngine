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

      if (a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get()
          && a.NonInheritedData().RareData->Borders.BoxShadow
               != b.NonInheritedData().RareData->Borders.BoxShadow)
      {
        return true;
      }

      if (a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get())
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
      if (a.TextDecorationLineInEffect() != b.TextDecorationLineInEffect())
      {
        return true;
      }

      if (&a.NonInheritedData() != &b.NonInheritedData()
          && a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get())
      {
        if (a.NonInheritedData().RareData->TextDecoration.TextDecorationStyle
              != b.NonInheritedData().RareData->TextDecoration.TextDecorationStyle
            || a.NonInheritedData().RareData->TextDecoration.TextDecorationThickness
                 != b.NonInheritedData().RareData->TextDecoration.TextDecorationThickness)
        {
          return true;
        }
      }

      if (&a.RareInheritedData() != &b.RareInheritedData())
      {
        if (a.RareInheritedData().TextDecoration.TextUnderlineOffset
              != b.RareInheritedData().TextDecoration.TextUnderlineOffset
            || a.RareInheritedData().TextDecoration.TextUnderlinePosition
                 != b.RareInheritedData().TextDecoration.TextUnderlinePosition)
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
        && a.RareInheritedData().TextDecoration.TextShadow != b.RareInheritedData().TextDecoration.TextShadow)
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

  static bool SvgDataChangeRequiresLayout(const computed::SVGData &a, const computed::SVGData &b) noexcept
  {
    // Markers influence layout, as marker boundaries are cached in RenderSVGPath.
    if (a.InheritedResourceData != b.InheritedResourceData)
    {
      return true;
    }

    // All text related properties influence layout.
    if (a.InheritedFlags.TextAnchor != b.InheritedFlags.TextAnchor)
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

  static bool MiscDataChangeRequiresLayout(const computed::MiscNonInheritedData &a,
                                           const computed::MiscNonInheritedData &b) noexcept
  {
    krys_debug_assert(&a != &b);

    if (a.Align != b.Align)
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

    if (a.UsedUI != b.UsedUI || a.Transforms.Transform.IsNone() != b.Transforms.Transform.IsNone())
    {
      return true;
    }

    if (a.Transforms.Transform != b.Transforms.Transform
        || a.Transforms.TransformBox != b.Transforms.TransformBox
        || a.Transforms.TransformOrigin != b.Transforms.TransformOrigin)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::Transform);
      // Don't return; keep looking for another change
    }

    if (a.Color.Opacity.IsOpaque() != b.Color.Opacity.IsOpaque())
    {
      // FIXME: We would like to use SimplifiedLayout here, but we can't quite do that yet.
      // We need to make sure SimplifiedLayout can operate correctly on RenderInlines (we will need
      // to add a selfNeedsSimplifiedLayout bit in order to not get confused and taint every line).
      // In addition we need to solve the floating object issue when layers come and go. Right now
      // a full layout is necessary to keep floating object lists sane.
      return true;
    }

    if (a.FilterEffects.Filter.IsNone() != b.FilterEffects.Filter.IsNone())
    {
      return true;
    }

    if (a.Inline != b.Inline || a.WritingModes != b.WritingModes || a.Display.Order != b.Display.Order
        || a.Sizing.AspectRatio != b.Sizing.AspectRatio || a.Overflow.TextOverflow != b.Overflow.TextOverflow)
    {
      return true;
    }

    if (a.Shapes.ShapeMargin != b.Shapes.ShapeMargin)
    {
      return true;
    }

    if (a.Gaps != b.Gaps)
    {
      return true;
    }

    // If the counter directives change, trigger a relayout to re-calculate counter values and rebuild the
    // counter node tree.
    if (a.Lists.Counters != b.Lists.Counters)
    {
      return true;
    }

    if (a.Transforms.Scale != b.Transforms.Scale || a.Transforms.Rotate != b.Transforms.Rotate
        || a.Transforms.Translate != b.Transforms.Translate)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::Transform);
    }

    if (a.Motion != b.Motion)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::Transform);
    }

    if (a.Flexbox != b.Flexbox || a.Grid != b.Grid || a.Multicol != b.Multicol)
    {
      return true;
    }

    if (a.WillChange.WillChange != b.WillChange.WillChange)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::WillChange);
      // Don't return; keep looking for another change
    }

    if (a.Break != b.Break || a.Rhythm != b.Rhythm)
    {
      return true;
    }

    // Whether an element in the top layer is rendered there changes its position and its layer's parent.
    if (a.Position.Overlay != b.Position.Overlay)
    {
      return true;
    }

    if (a.Compositing.Isolation != b.Compositing.Isolation)
    {
      // Ideally this would trigger a cheaper layout that just updates layer z-order trees
      // (webkit.org/b/190088).
      return true;
    }

    if (a.FilterEffects.BackdropFilter.IsNone() != b.FilterEffects.BackdropFilter.IsNone())
    {
      return true;
    }

    if (a.Forms.InputSecurity != b.Forms.InputSecurity)
    {
      return true;
    }

    auto usedContainA = css::used::Contain(a.Contain.Contain, a.Contain.ContainerType);
    auto usedContainB = css::used::Contain(b.Contain.Contain, b.Contain.ContainerType);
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
    if ((a.Contain.ContentVisibility == computed::ContentVisibility::Hidden)
        != (b.Contain.ContentVisibility == computed::ContentVisibility::Hidden))
    {
      return true;
    }

    // These move the snap positions, which are found in layout.
    if (a.ScrollSnap != b.ScrollSnap)
    {
      return true;
    }

    if (a.Sizing.ContainIntrinsicWidth != b.Sizing.ContainIntrinsicWidth
        || a.Sizing.ContainIntrinsicHeight != b.Sizing.ContainIntrinsicHeight)
    {
      return true;
    }

    if (a.Box.MarginTrim != b.Box.MarginTrim)
    {
      return true;
    }

    if (a.Overflow.ScrollbarGutter != b.Overflow.ScrollbarGutter)
    {
      return true;
    }

    if (a.Scrollbars.ScrollbarWidth != b.Scrollbars.ScrollbarWidth)
    {
      return true;
    }

    if (a.Overflow.MaxLines != b.Overflow.MaxLines)
    {
      return true;
    }

    if (a.Overflow.OverflowContinue != b.Overflow.OverflowContinue)
    {
      return true;
    }

    // CSS Anchor Positioning.
    if (a.AnchorPosition.AnchorScope != b.AnchorPosition.AnchorScope
        || a.AnchorPosition.PositionArea != b.AnchorPosition.PositionArea)
    {
      return true;
    }

    if (a.Forms.FieldSizing != b.Forms.FieldSizing)
    {
      return true;
    }

    return false;
  }

  static bool RareInheritedDataChangeRequiresLayout(const computed::RareInheritedData &a,
                                                    const computed::RareInheritedData &b) noexcept
  {
    krys_debug_assert(&a != &b);

    if (a.Text != b.Text || a.Inline != b.Inline || a.WritingModes != b.WritingModes || a.Fonts != b.Fonts
        || a.UsedViewport.Zoom != b.UsedViewport.Zoom || a.Ruby.RubyPosition != b.Ruby.RubyPosition
        || a.Ruby.RubyAlign != b.Ruby.RubyAlign || a.Ruby.RubyOverhang != b.Ruby.RubyOverhang
        || a.TextDecoration.TextEmphasisStyle != b.TextDecoration.TextEmphasisStyle
        || a.TextDecoration.TextEmphasisPosition != b.TextDecoration.TextEmphasisPosition
        || a.LineBoxSizing != b.LineBoxSizing || a.Images.ImageOrientation != b.Images.ImageOrientation
        || a.UsedContain.ContentVisibility != b.UsedContain.ContentVisibility
        || a.Lists.ListStyleType != b.Lists.ListStyleType || a.Lists.ListStyleImage != b.Lists.ListStyleImage
        || a.Overflow.BlockEllipsis != b.Overflow.BlockEllipsis
        || a.Tables.BorderSpacing != b.Tables.BorderSpacing)
    {
      return true;
    }

    // These properties affect the cached stroke bounding box rects.
    if (a.CapStyle != b.CapStyle || a.JoinStyle != b.JoinStyle || a.StrokeWidth != b.StrokeWidth
        || a.StrokeMiterLimit != b.StrokeMiterLimit)
    {
      return true;
    }

    if (a.Content.Quotes != b.Content.Quotes)
    {
      return true;
    }

    return false;
  }

  static bool ChangeRequiresLayout(
    const ComputedStyle &a, const ComputedStyle &b,
    EnumSet<StyleDifferenceContextSensitiveProperty> &changedContextSensitiveProperties) noexcept
  {
    if (&a.SvgData() != &b.SvgData() && SvgDataChangeRequiresLayout(a.SvgData(), b.SvgData()))
    {
      return true;
    }

    if (&a.NonInheritedData() != &b.NonInheritedData())
    {
      if (a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get())
      {
        if (a.NonInheritedData().RareData->Sizing.Width != b.NonInheritedData().RareData->Sizing.Width
            || a.NonInheritedData().RareData->Sizing.MinWidth
                 != b.NonInheritedData().RareData->Sizing.MinWidth
            || a.NonInheritedData().RareData->Sizing.MaxWidth
                 != b.NonInheritedData().RareData->Sizing.MaxWidth
            || a.NonInheritedData().RareData->Sizing.Height != b.NonInheritedData().RareData->Sizing.Height
            || a.NonInheritedData().RareData->Sizing.MinHeight
                 != b.NonInheritedData().RareData->Sizing.MinHeight
            || a.NonInheritedData().RareData->Sizing.MaxHeight
                 != b.NonInheritedData().RareData->Sizing.MaxHeight)
        {
          return true;
        }

        if (a.NonInheritedData().RareData->Sizing.BoxSizing
            != b.NonInheritedData().RareData->Sizing.BoxSizing)
        {
          return true;
        }

        if (a.NonInheritedData().RareData->UsedCSS2.ZIndex.IsAuto()
            != b.NonInheritedData().RareData->UsedCSS2.ZIndex.IsAuto())
        {
          return true;
        }

        if (a.NonInheritedData().RareData->Box.Margin != b.NonInheritedData().RareData->Box.Margin)
        {
          return true;
        }

        if (a.NonInheritedData().RareData->Box.Padding != b.NonInheritedData().RareData->Box.Padding)
        {
          return true;
        }

        if (a.Position() != computed::PositionType::Static)
        {
          if (a.NonInheritedData().RareData->Position.Inset != b.NonInheritedData().RareData->Position.Inset)
          {
            // FIXME: We would like to use SimplifiedLayout for relative positioning, but we can't quite do
            // that yet. We need to make sure SimplifiedLayout can operate correctly on RenderInlines (we will
            // need to add a selfNeedsSimplifiedLayout bit in order to not get confused and taint every line).
            if (a.Position() != computed::PositionType::Absolute)
            {
              return true;
            }

            // Optimize for the case where a positioned layer is moving but not changing size.
            if (!PositionChangeIsMovementOnly(a.NonInheritedData().RareData->Position.Inset,
                                              b.NonInheritedData().RareData->Position.Inset,
                                              a.NonInheritedData().RareData->Sizing.Width))
            {
              return true;
            }
          }
        }
      }

      if (a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get())
      {
        // If our border widths change, then we need to layout. Other changes to borders only necessitate a
        // repaint.
        if (a.BorderLeftWidth() != b.BorderLeftWidth() || a.BorderTopWidth() != b.BorderTopWidth()
            || a.BorderBottomWidth() != b.BorderBottomWidth() || a.BorderRightWidth() != b.BorderRightWidth())
        {
          return true;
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
          && MiscDataChangeRequiresLayout(*a.NonInheritedData().MiscData, *b.NonInheritedData().MiscData))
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

    if (a.Position() != b.Position() || a.Floating() != b.Floating()
        || a.OriginalDisplay() != b.OriginalDisplay())
    {
      return true;
    }

    if (a.Display() >= computed::Display::Table)
    {
      if (a.BorderCollapse() != b.BorderCollapse() || a.EmptyCells() != b.EmptyCells()
          || a.CaptionSide() != b.CaptionSide() || a.TableLayout() != b.TableLayout())
      {
        return true;
      }

      // In the collapsing border model, 'hidden' suppresses other borders, while 'none'
      // does not, so these style differences can be width differences.
      if (a.BorderCollapse() == computed::BorderCollapse::Collapse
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

    if (a.Display() == computed::Display::ListItem)
    {
      if (a.ListStylePosition() != b.ListStylePosition())
      {
        return true;
      }
    }

    if (a.Clear() != b.Clear())
    {
      return true;
    }

    // Overflow returns a layout hint.
    if (a.OverflowX() != b.OverflowX() || a.OverflowY() != b.OverflowY())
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
    return a.NonInheritedData().RareData->Position.Inset != b.NonInheritedData().RareData->Position.Inset
           && PositionChangeIsMovementOnly(a.NonInheritedData().RareData->Position.Inset,
                                           b.NonInheritedData().RareData->Position.Inset,
                                           a.NonInheritedData().RareData->Sizing.Width);
  }

  // MARK: StyleDifferenceResult::RepaintLayer

  static bool RareDataChangeRequiresLayerRepaint(
    const computed::RareNonInheritedData &a, const computed::RareNonInheritedData &b,
    EnumSet<StyleDifferenceContextSensitiveProperty> &changedContextSensitiveProperties) noexcept
  {
    if (a.Color.Opacity != b.Color.Opacity)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::Opacity);
      // Don't return true; keep looking for another change.
    }

    if (a.FilterEffects.Filter != b.FilterEffects.Filter)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::Filter);
      // Don't return true; keep looking for another change.
    }

    // FIXME: In SVG this needs to trigger a layout.
    if (a.Masking.MaskLayers != b.Masking.MaskLayers)
    {
      return true;
    }

    if (a.Compositing.EffectiveBlendMode != b.Compositing.EffectiveBlendMode)
    {
      return true;
    }

    if (a.FilterEffects.BackdropFilter != b.FilterEffects.BackdropFilter)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::Filter);
      // Don't return true; keep looking for another change.
    }

    // FIXME: In SVG this needs to trigger a layout.
    if (a.Masking.MaskBorder != b.Masking.MaskBorder)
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
      if (a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get())
      {
        if (a.NonInheritedData().RareData->UsedCSS2.ZIndex != b.NonInheritedData().RareData->UsedCSS2.ZIndex)
        {
          return true;
        }
      }

      if (a.Position() != computed::PositionType::Static)
      {
        if (a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get())
        {
          if (a.NonInheritedData().RareData->Masking.Clip != b.NonInheritedData().RareData->Masking.Clip)
          {
            changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::ClipRect);
            return true;
          }
        }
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
        && a.RareInheritedData().ColorHDR.DynamicRangeLimit
             != b.RareInheritedData().ColorHDR.DynamicRangeLimit)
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

  static bool OutlineIsVisible(const computed::UINonInheritedData &ui) noexcept
  {
    if (!ui.OutlineWidth || ui.OutlineStyle == computed::OutlineStyle::None)
    {
      return false;
    }
    const auto &color = ui.OutlineColor;
    return !(color.IsResolvedColor() && color.GetResolvedColor().IsValid()
             && !color.GetResolvedColor().IsVisible());
  }

  static bool BackgroundAndOutlineAreEquivalentForPainting(const computed::RareNonInheritedData &a,
                                                           const computed::RareNonInheritedData &b,
                                                           bool currentColorDiffers) noexcept
  {
    if (&a == &b)
    {
      krys_debug_assert(currentColorDiffers);
      return !a.Backgrounds.BackgroundColor.ContainsCurrentColor()
             && !a.UI.OutlineColor.ContainsCurrentColor();
    }

    if (a.Backgrounds != b.Backgrounds)
    {
      return false;
    }
    if (currentColorDiffers && a.Backgrounds.BackgroundColor.ContainsCurrentColor())
    {
      return false;
    }
    if (!OutlineIsVisible(a.UI) && !OutlineIsVisible(b.UI))
    {
      return true;
    }
    if (currentColorDiffers && a.UI.OutlineColor.ContainsCurrentColor())
    {
      return false;
    }
    return a.UI.OutlineColor == b.UI.OutlineColor && a.UI.OutlineOffset == b.UI.OutlineOffset
           && a.UI.OutlineStyle == b.UI.OutlineStyle && a.UI.OutlineWidth == b.UI.OutlineWidth;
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
    if (a.NonInheritedData().RareData.get() == b.NonInheritedData().RareData.get())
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

  static bool SvgDataChangeRequiresRepaint(const computed::SVGData &a, const computed::SVGData &b,
                                           bool currentColorDiffers) noexcept
  {
    if (&a == &b)
    {
      krys_debug_assert(currentColorDiffers);
      return ContainsCurrentColor(a.StrokeData->Stroke) || ContainsCurrentColor(a.FillData->Fill);
    }

    if (a.StrokeData->StrokeOpacity != b.StrokeData->StrokeOpacity
        || ColorChangeRequiresRepaint(a.StrokeData->Stroke.ColorDisregardingType(),
                                      b.StrokeData->Stroke.ColorDisregardingType(), currentColorDiffers))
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
        || a.InheritedFlags.FillRule != b.InheritedFlags.FillRule
        || a.InheritedFlags.ColorInterpolation != b.InheritedFlags.ColorInterpolation)
    {
      return true;
    }

    return false;
  }

  /// @brief Whether the properties of the elements that define filters, clips and masks changed, which are
  /// painted through the elements that refer to them.
  static bool EffectDefinitionChangeRequiresRepaint(const ComputedStyle &a, const ComputedStyle &b,
                                                    bool currentColorDiffers) noexcept
  {
    return ColorChangeRequiresRepaint(a.FloodColor(), b.FloodColor(), currentColorDiffers)
           || a.FloodOpacity() != b.FloodOpacity()
           || ColorChangeRequiresRepaint(a.LightingColor(), b.LightingColor(), currentColorDiffers)
           || a.ColorInterpolationFilters() != b.ColorInterpolationFilters() || a.ClipRule() != b.ClipRule()
           || a.MaskType() != b.MaskType();
  }

  static bool RareDataChangeRequiresRepaint(
    const computed::RareNonInheritedData &a, const computed::RareNonInheritedData &b,
    EnumSet<StyleDifferenceContextSensitiveProperty> &changedContextSensitiveProperties) noexcept
  {
    if (a.UI.UserDrag != b.UI.UserDrag || a.Images != b.Images
        || a.Shapes.ShapeOutside != b.Shapes.ShapeOutside)
    {
      return true;
    }

    // FIXME: this should probably be moved to changeRequiresLayerRepaint().
    if (a.Masking.ClipPath != b.Masking.ClipPath)
    {
      changedContextSensitiveProperties.Add(StyleDifferenceContextSensitiveProperty::ClipPath);
      // Don't return true; keep looking for another change.
    }

    if (a.TextDecoration.TextDecorationStyle != b.TextDecoration.TextDecorationStyle
        || a.TextDecoration.TextDecorationColor != b.TextDecoration.TextDecorationColor
        || a.TextDecoration.TextDecorationThickness != b.TextDecoration.TextDecorationThickness)
    {
      return true;
    }

    return false;
  }

  static bool RareInheritedDataChangeRequiresRepaint(const computed::RareInheritedData &a,
                                                     const computed::RareInheritedData &b) noexcept
  {
    return a.EffectiveInert != b.EffectiveInert || a.UI.UserModify != b.UI.UserModify
           || a.UI.UserSelect != b.UI.UserSelect || a.Images.ImageRendering != b.Images.ImageRendering
           || a.UI.AccentColor != b.UI.AccentColor
           || a.Scrollbars.ScrollbarColor != b.Scrollbars.ScrollbarColor
           || a.InsideSubmitButton != b.InsideSubmitButton
           || a.ColorAdjust.ColorScheme != b.ColorAdjust.ColorScheme;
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

    if (currentColorDiffers || &a.SvgData() != &b.SvgData())
    {
      if (SvgDataChangeRequiresRepaint(a.SvgData(), b.SvgData(), currentColorDiffers))
      {
        return true;
      }
    }

    if (EffectDefinitionChangeRequiresRepaint(a, b, currentColorDiffers))
    {
      return true;
    }

    if (!RequiresPainting(a) && !RequiresPainting(b))
    {
      return false;
    }

    if (css::used::Visibility(a) != css::used::Visibility(b)
        || a.RareInheritedData().ColorAdjust.PrintColorAdjust
             != b.RareInheritedData().ColorAdjust.PrintColorAdjust)
    {
      return true;
    }

    if (currentColorDiffers || &a.NonInheritedData() != &b.NonInheritedData())
    {
      if (currentColorDiffers || a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get())
      {
        if (!BackgroundAndOutlineAreEquivalentForPainting(
              *a.NonInheritedData().RareData, *b.NonInheritedData().RareData, currentColorDiffers))
        {
          return true;
        }
      }

      if (currentColorDiffers || a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get())
      {
        if (!BorderIsEquivalentForPainting(a, b, currentColorDiffers))
        {
          return true;
        }
      }
    }

    if (&a.NonInheritedData() != &b.NonInheritedData())
    {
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
    if (a.TextDecorationLineInEffect() != b.TextDecorationLineInEffect()
        || a.TextDecorationLine() != b.TextDecorationLine())
    {
      return true;
    }

    if (&a.RareInheritedData() != &b.RareInheritedData())
    {
      if (a.RareInheritedData().TextDecoration.TextDecorationSkipInk
            != b.RareInheritedData().TextDecoration.TextDecorationSkipInk
          || a.RareInheritedData().TextDecoration.TextEmphasisColor
               != b.RareInheritedData().TextDecoration.TextEmphasisColor
          || a.RareInheritedData().TextDecoration.TextEmphasisStyle
               != b.RareInheritedData().TextDecoration.TextEmphasisStyle
          || a.RareInheritedData().StrokeColor != b.RareInheritedData().StrokeColor
          || a.RareInheritedData().UI.CaretColor != b.RareInheritedData().UI.CaretColor
          || a.RareInheritedData().TextDecoration.TextUnderlineOffset
               != b.RareInheritedData().TextDecoration.TextUnderlineOffset)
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
    if (a.RareInheritedData().UI.PointerEvents != b.RareInheritedData().UI.PointerEvents)
    {
      return true;
    }

    if (&a.NonInheritedData() != &b.NonInheritedData()
        && a.NonInheritedData().RareData.get() != b.NonInheritedData().RareData.get())
    {
      if (css::used::TransformStyle(a) != css::used::TransformStyle(b)
          || a.NonInheritedData().RareData->Transforms.BackfaceVisibility
               != b.NonInheritedData().RareData->Transforms.BackfaceVisibility
          || a.NonInheritedData().RareData->Transforms.Perspective
               != b.NonInheritedData().RareData->Transforms.Perspective
          || a.NonInheritedData().RareData->Transforms.PerspectiveOrigin
               != b.NonInheritedData().RareData->Transforms.PerspectiveOrigin
          || a.NonInheritedData().RareData->Overscroll.OverscrollBehaviorX
               != b.NonInheritedData().RareData->Overscroll.OverscrollBehaviorX
          || a.NonInheritedData().RareData->Overscroll.OverscrollBehaviorY
               != b.NonInheritedData().RareData->Overscroll.OverscrollBehaviorY)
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
            || a.NonInheritedData().RareData.get() == b.NonInheritedData().RareData.get()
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
    const auto &data = after.NonInheritedData().RareData;
    const auto &beforeData = before->NonInheritedData().RareData;
    const auto &sizing = data->Sizing;
    const auto &beforeSizing = beforeData->Sizing;
    if (data.get() != beforeData.get()
        && (sizing.Width != beforeSizing.Width || sizing.MinWidth != beforeSizing.MinWidth
            || sizing.MaxWidth != beforeSizing.MaxWidth || sizing.Height != beforeSizing.Height
            || sizing.MinHeight != beforeSizing.MinHeight || sizing.MaxHeight != beforeSizing.MaxHeight))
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
    if (data.get() != beforeData.get()
        && (data->Box.Margin != beforeData->Box.Margin || data->Box.Padding != beforeData->Box.Padding))
    {
      return true;
    }
    if (after.Position() != computed::PositionType::Static
        && data->Position.Inset != beforeData->Position.Inset)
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
