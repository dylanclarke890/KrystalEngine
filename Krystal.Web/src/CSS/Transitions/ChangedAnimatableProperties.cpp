/*
 * Copyright (C) 2004-2023 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/Transitions/ChangedAnimatableProperties.hpp"
#include "Krystal.Web/Animation/WebAnimationTypes.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/Properties/PropertyQueries.hpp"

namespace krys::web::css
{
  class ChangedAnimatablePropertiesFunctions final
  {
  public:
    static void Collect__rareInheritedData(const auto &a, const auto &b,
                                           CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.AccentColor != b.AccentColor)
      {
        changingProperties.Set(css::PropertyId::AccentColor);
      }
      if (a.BlockEllipsis != b.BlockEllipsis)
      {
        changingProperties.Set(css::PropertyId::BlockEllipsis);
      }
      if (a.CaretColor != b.CaretColor)
      {
        changingProperties.Set(css::PropertyId::CaretColor);
      }
      if (a.ColorAdjust.ColorScheme != b.ColorAdjust.ColorScheme)
      {
        changingProperties.Set(css::PropertyId::ColorScheme);
      }
      if (a.ColorAdjust.PrintColorAdjust != b.ColorAdjust.PrintColorAdjust)
      {
        changingProperties.Set(css::PropertyId::PrintColorAdjust);
      }
      if (a.ColorHDR.DynamicRangeLimit != b.ColorHDR.DynamicRangeLimit)
      {
        changingProperties.Set(css::PropertyId::DynamicRangeLimit);
      }
      if (a.HangingPunctuation != b.HangingPunctuation)
      {
        changingProperties.Set(css::PropertyId::HangingPunctuation);
      }
      if (a.HyphenateCharacter != b.HyphenateCharacter)
      {
        changingProperties.Set(css::PropertyId::HyphenateCharacter);
      }
      if (a.HyphenateLimitChars != b.HyphenateLimitChars)
      {
        changingProperties.Set(css::PropertyId::HyphenateLimitChars);
      }
      if (a.HyphenateLimitLines != b.HyphenateLimitLines)
      {
        changingProperties.Set(css::PropertyId::HyphenateLimitLines);
      }
      if (a.Hyphens != b.Hyphens)
      {
        changingProperties.Set(css::PropertyId::Hyphens);
      }
      if (a.ImageOrientation != b.ImageOrientation)
      {
        changingProperties.Set(css::PropertyId::ImageOrientation);
      }
      if (a.ImageRendering != b.ImageRendering)
      {
        changingProperties.Set(css::PropertyId::ImageRendering);
      }
      if (a.LineBreak != b.LineBreak)
      {
        changingProperties.Set(css::PropertyId::LineBreak);
      }
      if (a.LineFitEdge != b.LineFitEdge)
      {
        changingProperties.Set(css::PropertyId::LineFitEdge);
      }
      if (a.ListStyleImage != b.ListStyleImage)
      {
        changingProperties.Set(css::PropertyId::ListStyleImage);
      }
      if (a.ListStyleType != b.ListStyleType)
      {
        changingProperties.Set(css::PropertyId::ListStyleType);
      }
      if (a.MathML.MathDepth != b.MathML.MathDepth)
      {
        changingProperties.Set(css::PropertyId::MathDepth);
      }
      if (a.Break.Orphans != b.Break.Orphans)
      {
        changingProperties.Set(css::PropertyId::Orphans);
      }
      if (a.OverflowWrap != b.OverflowWrap)
      {
        changingProperties.Set(css::PropertyId::OverflowWrap);
      }
      if (a.PaintOrder != b.PaintOrder)
      {
        changingProperties.Set(css::PropertyId::PaintOrder);
      }
      if (a.Content.Quotes != b.Content.Quotes)
      {
        changingProperties.Set(css::PropertyId::Quotes);
      }
      if (a.Ruby.RubyAlign != b.Ruby.RubyAlign)
      {
        changingProperties.Set(css::PropertyId::RubyAlign);
      }
      if (a.Ruby.RubyOverhang != b.Ruby.RubyOverhang)
      {
        changingProperties.Set(css::PropertyId::RubyOverhang);
      }
      if (a.Ruby.RubyPosition != b.Ruby.RubyPosition)
      {
        changingProperties.Set(css::PropertyId::RubyPosition);
      }
      if (a.Scrollbars.ScrollbarColor != b.Scrollbars.ScrollbarColor)
      {
        changingProperties.Set(css::PropertyId::ScrollbarColor);
      }
      if (a.StrokeColor != b.StrokeColor)
      {
        changingProperties.Set(css::PropertyId::StrokeColor);
      }
      if (a.CapStyle != b.CapStyle)
      {
        changingProperties.Set(css::PropertyId::StrokeLinecap);
      }
      if (a.JoinStyle != b.JoinStyle)
      {
        changingProperties.Set(css::PropertyId::StrokeLinejoin);
      }
      if (a.StrokeMiterLimit != b.StrokeMiterLimit)
      {
        changingProperties.Set(css::PropertyId::StrokeMiterlimit);
      }
      if (a.StrokeWidth != b.StrokeWidth)
      {
        changingProperties.Set(css::PropertyId::StrokeWidth);
      }
      if (a.TabSize != b.TabSize)
      {
        changingProperties.Set(css::PropertyId::TabSize);
      }
      if (a.TextAlignLast != b.TextAlignLast)
      {
        changingProperties.Set(css::PropertyId::TextAlignLast);
      }
      if (a.TextBoxEdge != b.TextBoxEdge)
      {
        changingProperties.Set(css::PropertyId::TextBoxEdge);
      }
      if (a.TextDecorationSkipInk != b.TextDecorationSkipInk)
      {
        changingProperties.Set(css::PropertyId::TextDecorationSkipInk);
      }
      if (a.TextEmphasisColor != b.TextEmphasisColor)
      {
        changingProperties.Set(css::PropertyId::TextEmphasisColor);
      }
      if (a.TextEmphasisPosition != b.TextEmphasisPosition)
      {
        changingProperties.Set(css::PropertyId::TextEmphasisPosition);
      }
      if (a.TextEmphasisStyle != b.TextEmphasisStyle)
      {
        changingProperties.Set(css::PropertyId::TextEmphasisStyle);
      }
      if (a.TextIndent != b.TextIndent)
      {
        changingProperties.Set(css::PropertyId::TextIndent);
      }
      if (a.TextJustify != b.TextJustify)
      {
        changingProperties.Set(css::PropertyId::TextJustify);
      }
      if (a.TextShadow != b.TextShadow)
      {
        changingProperties.Set(css::PropertyId::TextShadow);
      }
      if (a.TextUnderlineOffset != b.TextUnderlineOffset)
      {
        changingProperties.Set(css::PropertyId::TextUnderlineOffset);
      }
      if (a.TextUnderlinePosition != b.TextUnderlinePosition)
      {
        changingProperties.Set(css::PropertyId::TextUnderlinePosition);
      }
      if (a.Break.Widows != b.Break.Widows)
      {
        changingProperties.Set(css::PropertyId::Widows);
      }
      if (a.WordBreak != b.WordBreak)
      {
        changingProperties.Set(css::PropertyId::WordBreak);
      }

      // Non-animatable properties:
      // SKIPPED '-internal-text-security' - not animatable (legacy)
      // SKIPPED '-internal-user-modify' - not animatable (internal)
      // SKIPPED 'math-shift' - not animatable
      // SKIPPED 'math-style' - not animatable
      // SKIPPED 'speak-as' - not animatable
      // SKIPPED 'text-combine-upright' - not animatable
      // SKIPPED 'user-select' - not animatable (needs triage)
    }

    static void Collect__inheritedFlags(const auto &a, const auto &b,
                                        CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.BorderCollapse != b.BorderCollapse)
      {
        changingProperties.Set(css::PropertyId::BorderCollapse);
      }
      if (a.CaptionSide != b.CaptionSide)
      {
        changingProperties.Set(css::PropertyId::CaptionSide);
      }
      if (a.CursorType != b.CursorType)
      {
        changingProperties.Set(css::PropertyId::Cursor);
      }
      if (a.EmptyCells != b.EmptyCells)
      {
        changingProperties.Set(css::PropertyId::EmptyCells);
      }
      if (a.ListStylePosition != b.ListStylePosition)
      {
        changingProperties.Set(css::PropertyId::ListStylePosition);
      }
      if (a.PointerEvents != b.PointerEvents)
      {
        changingProperties.Set(css::PropertyId::PointerEvents);
      }
      if (a.TextAlign != b.TextAlign)
      {
        changingProperties.Set(css::PropertyId::TextAlign);
      }
      if (a.TextTransform != b.TextTransform)
      {
        changingProperties.Set(css::PropertyId::TextTransform);
      }
      if (a.TextWrapMode != b.TextWrapMode)
      {
        changingProperties.Set(css::PropertyId::TextWrapMode);
      }
      if (a.TextWrapStyle != b.TextWrapStyle)
      {
        changingProperties.Set(css::PropertyId::TextWrapStyle);
      }
      if (a.Visibility != b.Visibility)
      {
        changingProperties.Set(css::PropertyId::Visibility);
      }
      if (a.WhiteSpaceCollapse != b.WhiteSpaceCollapse)
      {
        changingProperties.Set(css::PropertyId::WhiteSpaceCollapse);
      }

      // Non-animatable properties:
      // SKIPPED 'direction' - not animatable
      // SKIPPED '-internal-text-decorations-in-effect' - not animatable (internal)
      // SKIPPED 'text-orientation' - not animatable
      // SKIPPED 'writing-mode' - not animatable
    }

    static void Collect__nonInheritedData_MiscData_Mask(const auto &, const auto &,
                                                        CSSPropertiesBitSet &changingProperties) noexcept
    {
      changingProperties.Set(css::PropertyId::InternalMaskPositionX);
      changingProperties.Set(css::PropertyId::InternalMaskPositionY);
      changingProperties.Set(css::PropertyId::MaskClip);
      changingProperties.Set(css::PropertyId::MaskComposite);
      changingProperties.Set(css::PropertyId::MaskImage);
      changingProperties.Set(css::PropertyId::MaskMode);
      changingProperties.Set(css::PropertyId::MaskOrigin);
      changingProperties.Set(css::PropertyId::MaskRepeat);
      changingProperties.Set(css::PropertyId::MaskSize);
    }

    static void
      Collect__nonInheritedData_MiscData_MultiCol_ColumnRule(const auto &a, const auto &b,
                                                             CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Color != b.Color)
      {
        changingProperties.Set(css::PropertyId::ColumnRuleColor);
      }
      if (a.Style != b.Style)
      {
        changingProperties.Set(css::PropertyId::ColumnRuleStyle);
      }
      if (a.Width != b.Width)
      {
        changingProperties.Set(css::PropertyId::ColumnRuleWidth);
      }
    }

    static void Collect__nonInheritedData_MiscData_MultiCol(const auto &a, const auto &b,
                                                            CSSPropertiesBitSet &changingProperties) noexcept
    {
      Collect__nonInheritedData_MiscData_MultiCol_ColumnRule(a.ColumnRule, b.ColumnRule, changingProperties);

      if (a.ColumnCount != b.ColumnCount)
      {
        changingProperties.Set(css::PropertyId::ColumnCount);
      }
      if (a.ColumnFill != b.ColumnFill)
      {
        changingProperties.Set(css::PropertyId::ColumnFill);
      }
      if (a.ColumnSpan != b.ColumnSpan)
      {
        changingProperties.Set(css::PropertyId::ColumnSpan);
      }
      if (a.ColumnWidth != b.ColumnWidth)
      {
        changingProperties.Set(css::PropertyId::ColumnWidth);
      }
    }

    static void Collect__nonInheritedData_MiscData_Filter(const auto &a, const auto &b,
                                                          CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Filter != b.Filter)
      {
        changingProperties.Set(css::PropertyId::Filter);
      }
    }

    static void
      Collect__nonInheritedData_MiscData_FlexibleBox(const auto &a, const auto &b,
                                                     CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.FlexBasis != b.FlexBasis)
      {
        changingProperties.Set(css::PropertyId::FlexBasis);
      }
      if (a.FlexDirection != b.FlexDirection)
      {
        changingProperties.Set(css::PropertyId::FlexDirection);
      }
      if (a.FlexGrow != b.FlexGrow)
      {
        changingProperties.Set(css::PropertyId::FlexGrow);
      }
      if (a.FlexShrink != b.FlexShrink)
      {
        changingProperties.Set(css::PropertyId::FlexShrink);
      }
      if (a.FlexWrap != b.FlexWrap)
      {
        changingProperties.Set(css::PropertyId::FlexWrap);
      }
    }

    static void Collect__nonInheritedData_MiscData_Transform(const auto &a, const auto &b,
                                                             CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Transform != b.Transform)
      {
        changingProperties.Set(css::PropertyId::Transform);
      }
      if (a.TransformBox != b.TransformBox)
      {
        changingProperties.Set(css::PropertyId::TransformBox);
      }
      if (a.Origin != b.Origin)
      {
        changingProperties.Set(css::PropertyId::TransformOrigin);
      }
    }

    static void Collect__nonInheritedData_MiscData(const auto &a, const auto &b,
                                                   CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Filter.get() != b.Filter.get())
      {
        Collect__nonInheritedData_MiscData_Filter(*a.Filter, *b.Filter, changingProperties);
      }
      if (a.FlexibleBox.get() != b.FlexibleBox.get())
      {
        Collect__nonInheritedData_MiscData_FlexibleBox(*a.FlexibleBox, *b.FlexibleBox, changingProperties);
      }
      if (a.MultiCol.get() != b.MultiCol.get())
      {
        Collect__nonInheritedData_MiscData_MultiCol(*a.MultiCol, *b.MultiCol, changingProperties);
      }
      if (a.Transform.get() != b.Transform.get())
      {
        Collect__nonInheritedData_MiscData_Transform(*a.Transform, *b.Transform, changingProperties);
      }

      if (a.Mask != b.Mask)
      {
        Collect__nonInheritedData_MiscData_Mask(a.Mask, b.Mask, changingProperties);
      }

      if (a.Align.AlignContent != b.Align.AlignContent)
      {
        changingProperties.Set(css::PropertyId::AlignContent);
      }
      if (a.Align.AlignItems != b.Align.AlignItems)
      {
        changingProperties.Set(css::PropertyId::AlignItems);
      }
      if (a.Align.AlignSelf != b.Align.AlignSelf)
      {
        changingProperties.Set(css::PropertyId::AlignSelf);
      }
      if (a.Appearance != b.Appearance)
      {
        changingProperties.Set(css::PropertyId::Appearance);
      }
      if (a.AspectRatio != b.AspectRatio)
      {
        changingProperties.Set(css::PropertyId::AspectRatio);
      }
      if (a.BoxShadow != b.BoxShadow)
      {
        changingProperties.Set(css::PropertyId::BoxShadow);
      }
      if (a.Align.JustifyContent != b.Align.JustifyContent)
      {
        changingProperties.Set(css::PropertyId::JustifyContent);
      }
      if (a.Align.JustifyItems != b.Align.JustifyItems)
      {
        changingProperties.Set(css::PropertyId::JustifyItems);
      }
      if (a.Align.JustifySelf != b.Align.JustifySelf)
      {
        changingProperties.Set(css::PropertyId::JustifySelf);
      }
      if (a.ObjectFit != b.ObjectFit)
      {
        changingProperties.Set(css::PropertyId::ObjectFit);
      }
      if (a.ObjectPosition != b.ObjectPosition)
      {
        changingProperties.Set(css::PropertyId::ObjectPosition);
      }
      if (a.Opacity != b.Opacity)
      {
        changingProperties.Set(css::PropertyId::Opacity);
      }
      if (a.Order != b.Order)
      {
        changingProperties.Set(css::PropertyId::Order);
      }
      if (a.Resize != b.Resize)
      {
        changingProperties.Set(css::PropertyId::Resize);
      }
      if (a.TableLayout != b.TableLayout)
      {
        changingProperties.Set(css::PropertyId::TableLayout);
      }
      if (a.TextOverflow != b.TextOverflow)
      {
        changingProperties.Set(css::PropertyId::TextOverflow);
      }

      // Non-animatable properties:
      // SKIPPED '-internal-user-drag' - not animatable (internal)
    }

    static void
      Collect__nonInheritedData_RareData_BackdropFilter(const auto &a, const auto &b,
                                                        CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.BackdropFilter != b.BackdropFilter)
      {
        changingProperties.Set(css::PropertyId::BackdropFilter);
      }
    }

    static void Collect__nonInheritedData_RareData_Counters(const auto &, const auto &,
                                                            CSSPropertiesBitSet &changingProperties) noexcept
    {
      changingProperties.Set(css::PropertyId::CounterIncrement);
      changingProperties.Set(css::PropertyId::CounterReset);
      changingProperties.Set(css::PropertyId::CounterSet);
    }

    static void Collect__nonInheritedData_RareData_Grid(const auto &a, const auto &b,
                                                        CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.GridAutoColumns != b.GridAutoColumns)
      {
        changingProperties.Set(css::PropertyId::GridAutoColumns);
      }
      if (a.GridAutoFlow != b.GridAutoFlow)
      {
        changingProperties.Set(css::PropertyId::GridAutoFlow);
      }
      if (a.GridAutoRows != b.GridAutoRows)
      {
        changingProperties.Set(css::PropertyId::GridAutoRows);
      }
      if (a.GridTemplateAreas != b.GridTemplateAreas)
      {
        changingProperties.Set(css::PropertyId::GridTemplateAreas);
      }
      if (a.GridTemplateColumns != b.GridTemplateColumns)
      {
        changingProperties.Set(css::PropertyId::GridTemplateColumns);
      }
      if (a.GridTemplateRows != b.GridTemplateRows)
      {
        changingProperties.Set(css::PropertyId::GridTemplateRows);
      }
    }

    static void Collect__nonInheritedData_RareData_GridItem(const auto &a, const auto &b,
                                                            CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.GridItemColumnEnd != b.GridItemColumnEnd)
      {
        changingProperties.Set(css::PropertyId::GridColumnEnd);
      }
      if (a.GridItemColumnStart != b.GridItemColumnStart)
      {
        changingProperties.Set(css::PropertyId::GridColumnStart);
      }
      if (a.GridItemRowEnd != b.GridItemRowEnd)
      {
        changingProperties.Set(css::PropertyId::GridRowEnd);
      }
      if (a.GridItemRowStart != b.GridItemRowStart)
      {
        changingProperties.Set(css::PropertyId::GridRowStart);
      }
    }

    static void Collect__nonInheritedData_RareData_MaskBorder_MaskBorder(
      const auto &a, const auto &b, CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Outset != b.Outset)
      {
        changingProperties.Set(css::PropertyId::MaskBorderOutset);
      }
      if (a.Repeat != b.Repeat)
      {
        changingProperties.Set(css::PropertyId::MaskBorderRepeat);
      }
      if (a.Slice != b.Slice)
      {
        changingProperties.Set(css::PropertyId::MaskBorderSlice);
      }
      if (a.Source != b.Source)
      {
        changingProperties.Set(css::PropertyId::MaskBorderSource);
      }
      if (a.Width != b.Width)
      {
        changingProperties.Set(css::PropertyId::MaskBorderWidth);
      }
    }

    static void
      Collect__nonInheritedData_RareData_MaskBorder(const auto &a, const auto &b,
                                                    CSSPropertiesBitSet &changingProperties) noexcept
    {
      Collect__nonInheritedData_RareData_MaskBorder_MaskBorder(a.MaskBorder, b.MaskBorder,
                                                               changingProperties);
    }

    static void Collect__nonInheritedData_RareData(const auto &a, const auto &b,
                                                   CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.BackdropFilter.get() != b.BackdropFilter.get())
      {
        Collect__nonInheritedData_RareData_BackdropFilter(*a.BackdropFilter, *b.BackdropFilter,
                                                          changingProperties);
      }
      if (a.Grid.get() != b.Grid.get())
      {
        Collect__nonInheritedData_RareData_Grid(*a.Grid, *b.Grid, changingProperties);
      }
      if (a.GridItem.get() != b.GridItem.get())
      {
        Collect__nonInheritedData_RareData_GridItem(*a.GridItem, *b.GridItem, changingProperties);
      }
      if (a.MaskBorder.get() != b.MaskBorder.get())
      {
        Collect__nonInheritedData_RareData_MaskBorder(*a.MaskBorder, *b.MaskBorder, changingProperties);
      }

      if (a.Counters != b.Counters)
      {
        Collect__nonInheritedData_RareData_Counters(a.Counters, b.Counters, changingProperties);
      }

      if (a.AnchorNames != b.AnchorNames)
      {
        changingProperties.Set(css::PropertyId::AnchorName);
      }
      if (a.AnchorScope != b.AnchorScope)
      {
        changingProperties.Set(css::PropertyId::AnchorScope);
      }
      if (a.BackfaceVisibility != b.BackfaceVisibility)
      {
        changingProperties.Set(css::PropertyId::BackfaceVisibility);
      }
      if (a.Rhythm.BlockStepAlign != b.Rhythm.BlockStepAlign)
      {
        changingProperties.Set(css::PropertyId::BlockStepAlign);
      }
      if (a.Rhythm.BlockStepInsert != b.Rhythm.BlockStepInsert)
      {
        changingProperties.Set(css::PropertyId::BlockStepInsert);
      }
      if (a.Rhythm.BlockStepRound != b.Rhythm.BlockStepRound)
      {
        changingProperties.Set(css::PropertyId::BlockStepRound);
      }
      if (a.Rhythm.BlockStepSize != b.Rhythm.BlockStepSize)
      {
        changingProperties.Set(css::PropertyId::BlockStepSize);
      }
      if (a.Break.BoxDecorationBreak != b.Break.BoxDecorationBreak)
      {
        changingProperties.Set(css::PropertyId::BoxDecorationBreak);
      }
      if (a.Break.BreakAfter != b.Break.BreakAfter)
      {
        changingProperties.Set(css::PropertyId::BreakAfter);
      }
      if (a.Break.BreakBefore != b.Break.BreakBefore)
      {
        changingProperties.Set(css::PropertyId::BreakBefore);
      }
      if (a.Break.BreakInside != b.Break.BreakInside)
      {
        changingProperties.Set(css::PropertyId::BreakInside);
      }
      if (a.Clip != b.Clip)
      {
        changingProperties.Set(css::PropertyId::Clip);
      }
      if (a.ClipPath != b.ClipPath)
      {
        changingProperties.Set(css::PropertyId::ClipPath);
      }
      if (a.Gaps.ColumnGap != b.Gaps.ColumnGap)
      {
        changingProperties.Set(css::PropertyId::ColumnGap);
      }
      if (a.ContainIntrinsicHeight != b.ContainIntrinsicHeight)
      {
        changingProperties.Set(css::PropertyId::ContainIntrinsicHeight);
      }
      if (a.ContainIntrinsicWidth != b.ContainIntrinsicWidth)
      {
        changingProperties.Set(css::PropertyId::ContainIntrinsicWidth);
      }
      if (a.Content.Content != b.Content.Content)
      {
        changingProperties.Set(css::PropertyId::Content);
      }
      if (a.Contain.ContentVisibility != b.Contain.ContentVisibility)
      {
        changingProperties.Set(css::PropertyId::ContentVisibility);
      }
      if (a.OverflowContinue != b.OverflowContinue)
      {
        changingProperties.Set(css::PropertyId::Continue);
      }
      if (a.Forms.FieldSizing != b.Forms.FieldSizing)
      {
        changingProperties.Set(css::PropertyId::FieldSizing);
      }
      if (a.FitTolerance != b.FitTolerance)
      {
        changingProperties.Set(css::PropertyId::FitTolerance);
      }
      if (a.InitialLetter != b.InitialLetter)
      {
        changingProperties.Set(css::PropertyId::InitialLetter);
      }
      if (a.Compositing.Isolation != b.Compositing.Isolation)
      {
        changingProperties.Set(css::PropertyId::Isolation);
      }
      if (a.MarginTrim != b.MarginTrim)
      {
        changingProperties.Set(css::PropertyId::MarginTrim);
      }
      if (a.MaxLines != b.MaxLines)
      {
        changingProperties.Set(css::PropertyId::MaxLines);
      }
      if (a.Compositing.EffectiveBlendMode != b.Compositing.EffectiveBlendMode)
      {
        changingProperties.Set(css::PropertyId::MixBlendMode);
      }
      if (a.Motion.OffsetAnchor != b.Motion.OffsetAnchor)
      {
        changingProperties.Set(css::PropertyId::OffsetAnchor);
      }
      if (a.Motion.OffsetDistance != b.Motion.OffsetDistance)
      {
        changingProperties.Set(css::PropertyId::OffsetDistance);
      }
      if (a.Motion.OffsetPath != b.Motion.OffsetPath)
      {
        changingProperties.Set(css::PropertyId::OffsetPath);
      }
      if (a.Motion.OffsetPosition != b.Motion.OffsetPosition)
      {
        changingProperties.Set(css::PropertyId::OffsetPosition);
      }
      if (a.Motion.OffsetRotate != b.Motion.OffsetRotate)
      {
        changingProperties.Set(css::PropertyId::OffsetRotate);
      }
      if (a.OverflowAnchor != b.OverflowAnchor)
      {
        changingProperties.Set(css::PropertyId::OverflowAnchor);
      }
      if (a.Overlay != b.Overlay)
      {
        changingProperties.Set(css::PropertyId::Overlay);
      }
      if (a.Perspective != b.Perspective)
      {
        changingProperties.Set(css::PropertyId::Perspective);
      }
      if (a.PerspectiveOrigin != b.PerspectiveOrigin)
      {
        changingProperties.Set(css::PropertyId::PerspectiveOrigin);
      }
      if (a.PositionAnchor != b.PositionAnchor)
      {
        changingProperties.Set(css::PropertyId::PositionAnchor);
      }
      if (a.PositionArea != b.PositionArea)
      {
        changingProperties.Set(css::PropertyId::PositionArea);
      }
      if (a.PositionTryFallbacks != b.PositionTryFallbacks)
      {
        changingProperties.Set(css::PropertyId::PositionTryFallbacks);
      }
      if (a.PositionTryOrder != b.PositionTryOrder)
      {
        changingProperties.Set(css::PropertyId::PositionTryOrder);
      }
      if (a.PositionVisibility != b.PositionVisibility)
      {
        changingProperties.Set(css::PropertyId::PositionVisibility);
      }
      if (a.Rotate != b.Rotate)
      {
        changingProperties.Set(css::PropertyId::Rotate);
      }
      if (a.Gaps.RowGap != b.Gaps.RowGap)
      {
        changingProperties.Set(css::PropertyId::RowGap);
      }
      if (a.Scale != b.Scale)
      {
        changingProperties.Set(css::PropertyId::Scale);
      }
      if (a.ScrollBehavior != b.ScrollBehavior)
      {
        changingProperties.Set(css::PropertyId::ScrollBehavior);
      }
      if (a.ScrollSnapAlign != b.ScrollSnapAlign)
      {
        changingProperties.Set(css::PropertyId::ScrollSnapAlign);
      }
      if (a.ScrollSnapStop != b.ScrollSnapStop)
      {
        changingProperties.Set(css::PropertyId::ScrollSnapStop);
      }
      if (a.ScrollSnapType != b.ScrollSnapType)
      {
        changingProperties.Set(css::PropertyId::ScrollSnapType);
      }
      if (a.ScrollbarGutter != b.ScrollbarGutter)
      {
        changingProperties.Set(css::PropertyId::ScrollbarGutter);
      }
      if (a.Scrollbars.ScrollbarWidth != b.Scrollbars.ScrollbarWidth)
      {
        changingProperties.Set(css::PropertyId::ScrollbarWidth);
      }
      if (a.Shapes.ShapeImageThreshold != b.Shapes.ShapeImageThreshold)
      {
        changingProperties.Set(css::PropertyId::ShapeImageThreshold);
      }
      if (a.Shapes.ShapeMargin != b.Shapes.ShapeMargin)
      {
        changingProperties.Set(css::PropertyId::ShapeMargin);
      }
      if (a.Shapes.ShapeOutside != b.Shapes.ShapeOutside)
      {
        changingProperties.Set(css::PropertyId::ShapeOutside);
      }
      if (a.TextBoxTrim != b.TextBoxTrim)
      {
        changingProperties.Set(css::PropertyId::TextBoxTrim);
      }
      if (a.TextDecorationColor != b.TextDecorationColor)
      {
        changingProperties.Set(css::PropertyId::TextDecorationColor);
      }
      if (a.TextDecorationStyle != b.TextDecorationStyle)
      {
        changingProperties.Set(css::PropertyId::TextDecorationStyle);
      }
      if (a.TextDecorationThickness != b.TextDecorationThickness)
      {
        changingProperties.Set(css::PropertyId::TextDecorationThickness);
      }
      if (a.TextGroupAlign != b.TextGroupAlign)
      {
        changingProperties.Set(css::PropertyId::TextGroupAlign);
      }
      if (a.TouchAction != b.TouchAction)
      {
        changingProperties.Set(css::PropertyId::TouchAction);
      }
      if (a.TransformStyle3D != b.TransformStyle3D)
      {
        changingProperties.Set(css::PropertyId::TransformStyle);
      }
      if (a.Translate != b.Translate)
      {
        changingProperties.Set(css::PropertyId::Translate);
      }

      // Non-animatable properties:
      // SKIPPED 'contain' - not animatable
      // SKIPPED 'container-name' - not animatable
      // SKIPPED 'container-type' - not animatable
      // SKIPPED 'input-security' - not animatable (needs triage)
      // SKIPPED 'overscroll-behavior-x' - not animatable (needs triage)
      // SKIPPED 'overscroll-behavior-y' - not animatable (needs triage)
      // SKIPPED 'scroll-timeline-axis' - not animatable
      // SKIPPED 'scroll-timeline-name' - not animatable
      // SKIPPED 'timeline-scope' - not animatable
      // SKIPPED 'view-timeline-axis' - not animatable
      // SKIPPED 'view-timeline-inset' - not animatable (needs triage)
      // SKIPPED 'view-timeline-name' - not animatable
      // SKIPPED 'will-change' - not animatable
      // SKIPPED 'zoom' - not animatable
    }

    static void
      Collect__nonInheritedData_BackgroundData_Background(const auto &, const auto &,
                                                          CSSPropertiesBitSet &changingProperties) noexcept
    {
      changingProperties.Set(css::PropertyId::BackgroundAttachment);
      changingProperties.Set(css::PropertyId::BackgroundBlendMode);
      changingProperties.Set(css::PropertyId::BackgroundClip);
      changingProperties.Set(css::PropertyId::BackgroundImage);
      changingProperties.Set(css::PropertyId::BackgroundOrigin);
      changingProperties.Set(css::PropertyId::BackgroundPositionX);
      changingProperties.Set(css::PropertyId::BackgroundPositionY);
      changingProperties.Set(css::PropertyId::BackgroundRepeat);
      changingProperties.Set(css::PropertyId::BackgroundSize);
    }

    static void
      Collect__nonInheritedData_BackgroundData_Outline(const auto &a, const auto &b,
                                                       CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.OutlineColor != b.OutlineColor)
      {
        changingProperties.Set(css::PropertyId::OutlineColor);
      }
      if (a.OutlineOffset != b.OutlineOffset)
      {
        changingProperties.Set(css::PropertyId::OutlineOffset);
      }
      if (a.OutlineStyle != b.OutlineStyle)
      {
        changingProperties.Set(css::PropertyId::OutlineStyle);
      }
      if (a.OutlineWidth != b.OutlineWidth)
      {
        changingProperties.Set(css::PropertyId::OutlineWidth);
      }
    }

    static void Collect__nonInheritedData_BackgroundData(const auto &a, const auto &b,
                                                         CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Background != b.Background)
      {
        Collect__nonInheritedData_BackgroundData_Background(a.Background, b.Background, changingProperties);
      }

      Collect__nonInheritedData_BackgroundData_Outline(a.Outline, b.Outline, changingProperties);

      if (a.BackgroundColor != b.BackgroundColor)
      {
        changingProperties.Set(css::PropertyId::BackgroundColor);
      }
    }

    static void Collect__nonInheritedData_SurroundData_BorderImage_BorderImage(
      const auto &a, const auto &b, CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Outset != b.Outset)
      {
        changingProperties.Set(css::PropertyId::BorderImageOutset);
      }
      if (a.Repeat != b.Repeat)
      {
        changingProperties.Set(css::PropertyId::BorderImageRepeat);
      }
      if (a.Slice != b.Slice)
      {
        changingProperties.Set(css::PropertyId::BorderImageSlice);
      }
      if (a.Source != b.Source)
      {
        changingProperties.Set(css::PropertyId::BorderImageSource);
      }
      if (a.Width != b.Width)
      {
        changingProperties.Set(css::PropertyId::BorderImageWidth);
      }
    }

    static void
      Collect__nonInheritedData_SurroundData_BorderImage(const auto &a, const auto &b,
                                                         CSSPropertiesBitSet &changingProperties) noexcept
    {
      Collect__nonInheritedData_SurroundData_BorderImage_BorderImage(a.BorderImage, b.BorderImage,
                                                                     changingProperties);
    }

    static void
      Collect__nonInheritedData_SurroundData_BorderBottom(const auto &a, const auto &b,
                                                          CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Color != b.Color)
      {
        changingProperties.Set(css::PropertyId::BorderBottomColor);
      }
      if (a.Style != b.Style)
      {
        changingProperties.Set(css::PropertyId::BorderBottomStyle);
      }
      if (a.Width != b.Width)
      {
        changingProperties.Set(css::PropertyId::BorderBottomWidth);
      }
    }

    static void
      Collect__nonInheritedData_SurroundData_BorderRadii(const auto &a, const auto &b,
                                                         CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.BottomLeft() != b.BottomLeft())
      {
        changingProperties.Set(css::PropertyId::BorderBottomLeftRadius);
      }
      if (a.BottomRight() != b.BottomRight())
      {
        changingProperties.Set(css::PropertyId::BorderBottomRightRadius);
      }
      if (a.TopLeft() != b.TopLeft())
      {
        changingProperties.Set(css::PropertyId::BorderTopLeftRadius);
      }
      if (a.TopRight() != b.TopRight())
      {
        changingProperties.Set(css::PropertyId::BorderTopRightRadius);
      }
    }

    static void
      Collect__nonInheritedData_SurroundData_BorderLeft(const auto &a, const auto &b,
                                                        CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Color != b.Color)
      {
        changingProperties.Set(css::PropertyId::BorderLeftColor);
      }
      if (a.Style != b.Style)
      {
        changingProperties.Set(css::PropertyId::BorderLeftStyle);
      }
      if (a.Width != b.Width)
      {
        changingProperties.Set(css::PropertyId::BorderLeftWidth);
      }
    }

    static void
      Collect__nonInheritedData_SurroundData_BorderRight(const auto &a, const auto &b,
                                                         CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Color != b.Color)
      {
        changingProperties.Set(css::PropertyId::BorderRightColor);
      }
      if (a.Style != b.Style)
      {
        changingProperties.Set(css::PropertyId::BorderRightStyle);
      }
      if (a.Width != b.Width)
      {
        changingProperties.Set(css::PropertyId::BorderRightWidth);
      }
    }

    static void
      Collect__nonInheritedData_SurroundData_BorderTop(const auto &a, const auto &b,
                                                       CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Color != b.Color)
      {
        changingProperties.Set(css::PropertyId::BorderTopColor);
      }
      if (a.Style != b.Style)
      {
        changingProperties.Set(css::PropertyId::BorderTopStyle);
      }
      if (a.Width != b.Width)
      {
        changingProperties.Set(css::PropertyId::BorderTopWidth);
      }
    }

    static void Collect__nonInheritedData_SurroundData_Inset(const auto &a, const auto &b,
                                                             CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a->Bottom() != b->Bottom())
      {
        changingProperties.Set(css::PropertyId::Bottom);
      }
      if (a->Left() != b->Left())
      {
        changingProperties.Set(css::PropertyId::Left);
      }
      if (a->Right() != b->Right())
      {
        changingProperties.Set(css::PropertyId::Right);
      }
      if (a->Top() != b->Top())
      {
        changingProperties.Set(css::PropertyId::Top);
      }
    }

    static void
      Collect__nonInheritedData_SurroundData_CornerShapes(const auto &a, const auto &b,
                                                          CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.BottomLeft() != b.BottomLeft())
      {
        changingProperties.Set(css::PropertyId::CornerBottomLeftShape);
      }
      if (a.BottomRight() != b.BottomRight())
      {
        changingProperties.Set(css::PropertyId::CornerBottomRightShape);
      }
      if (a.TopLeft() != b.TopLeft())
      {
        changingProperties.Set(css::PropertyId::CornerTopLeftShape);
      }
      if (a.TopRight() != b.TopRight())
      {
        changingProperties.Set(css::PropertyId::CornerTopRightShape);
      }
    }

    static void
      Collect__nonInheritedData_SurroundData_Margin(const auto &a, const auto &b,
                                                    CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a->Bottom() != b->Bottom())
      {
        changingProperties.Set(css::PropertyId::MarginBottom);
      }
      if (a->Left() != b->Left())
      {
        changingProperties.Set(css::PropertyId::MarginLeft);
      }
      if (a->Right() != b->Right())
      {
        changingProperties.Set(css::PropertyId::MarginRight);
      }
      if (a->Top() != b->Top())
      {
        changingProperties.Set(css::PropertyId::MarginTop);
      }
    }

    static void
      Collect__nonInheritedData_SurroundData_Padding(const auto &a, const auto &b,
                                                     CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a->Bottom() != b->Bottom())
      {
        changingProperties.Set(css::PropertyId::PaddingBottom);
      }
      if (a->Left() != b->Left())
      {
        changingProperties.Set(css::PropertyId::PaddingLeft);
      }
      if (a->Right() != b->Right())
      {
        changingProperties.Set(css::PropertyId::PaddingRight);
      }
      if (a->Top() != b->Top())
      {
        changingProperties.Set(css::PropertyId::PaddingTop);
      }
    }

    static void Collect__nonInheritedData_SurroundData(const auto &a, const auto &b,
                                                       CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.BorderImage.get() != b.BorderImage.get())
      {
        Collect__nonInheritedData_SurroundData_BorderImage(*a.BorderImage, *b.BorderImage,
                                                           changingProperties);
      }

      Collect__nonInheritedData_SurroundData_BorderBottom(a.BorderBottom, b.BorderBottom, changingProperties);
      Collect__nonInheritedData_SurroundData_BorderLeft(a.BorderLeft, b.BorderLeft, changingProperties);
      Collect__nonInheritedData_SurroundData_BorderRadii(a.BorderRadii, b.BorderRadii, changingProperties);
      Collect__nonInheritedData_SurroundData_BorderRight(a.BorderRight, b.BorderRight, changingProperties);
      Collect__nonInheritedData_SurroundData_BorderTop(a.BorderTop, b.BorderTop, changingProperties);
      Collect__nonInheritedData_SurroundData_CornerShapes(a.CornerShapes, b.CornerShapes, changingProperties);
      Collect__nonInheritedData_SurroundData_Inset(a.Inset, b.Inset, changingProperties);
      Collect__nonInheritedData_SurroundData_Margin(a.Margin, b.Margin, changingProperties);
      Collect__nonInheritedData_SurroundData_Padding(a.Padding, b.Padding, changingProperties);
    }

    static void Collect__nonInheritedData_BoxData(const auto &a, const auto &b,
                                                  CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.BoxSizing != b.BoxSizing)
      {
        changingProperties.Set(css::PropertyId::BoxSizing);
      }
      if (a.Height != b.Height)
      {
        changingProperties.Set(css::PropertyId::Height);
      }
      if (a.MaxHeight != b.MaxHeight)
      {
        changingProperties.Set(css::PropertyId::MaxHeight);
      }
      if (a.MaxWidth != b.MaxWidth)
      {
        changingProperties.Set(css::PropertyId::MaxWidth);
      }
      if (a.MinHeight != b.MinHeight)
      {
        changingProperties.Set(css::PropertyId::MinHeight);
      }
      if (a.MinWidth != b.MinWidth)
      {
        changingProperties.Set(css::PropertyId::MinWidth);
      }
      if (a.VerticalAlign != b.VerticalAlign)
      {
        changingProperties.Set(css::PropertyId::VerticalAlign);
      }
      if (a.Width != b.Width)
      {
        changingProperties.Set(css::PropertyId::Width);
      }
      if (a.SpecifiedZIndex != b.SpecifiedZIndex)
      {
        changingProperties.Set(css::PropertyId::ZIndex);
      }
    }

    static void Collect__nonInheritedData(const auto &a, const auto &b,
                                          CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.BackgroundData.get() != b.BackgroundData.get())
      {
        Collect__nonInheritedData_BackgroundData(*a.BackgroundData, *b.BackgroundData, changingProperties);
      }
      if (a.BoxData.get() != b.BoxData.get())
      {
        Collect__nonInheritedData_BoxData(*a.BoxData, *b.BoxData, changingProperties);
      }
      if (a.MiscData.get() != b.MiscData.get())
      {
        Collect__nonInheritedData_MiscData(*a.MiscData, *b.MiscData, changingProperties);
      }
      if (a.RareData.get() != b.RareData.get())
      {
        Collect__nonInheritedData_RareData(*a.RareData, *b.RareData, changingProperties);
      }
      if (a.SurroundData.get() != b.SurroundData.get())
      {
        Collect__nonInheritedData_SurroundData(*a.SurroundData, *b.SurroundData, changingProperties);
      }
    }

    static void Collect__nonInheritedFlags(const auto &a, const auto &b,
                                           CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Clear != b.Clear)
      {
        changingProperties.Set(css::PropertyId::Clear);
      }
      if (a.EffectiveDisplay != b.EffectiveDisplay)
      {
        changingProperties.Set(css::PropertyId::Display);
      }
      if (a.Floating != b.Floating)
      {
        changingProperties.Set(css::PropertyId::Float);
      }
      if (a.OverflowX != b.OverflowX)
      {
        changingProperties.Set(css::PropertyId::OverflowX);
      }
      if (a.OverflowY != b.OverflowY)
      {
        changingProperties.Set(css::PropertyId::OverflowY);
      }
      if (a.Position != b.Position)
      {
        changingProperties.Set(css::PropertyId::Position);
      }
      if (a.TextDecorationLine != b.TextDecorationLine)
      {
        changingProperties.Set(css::PropertyId::TextDecorationLine);
      }

      // Non-animatable properties:
      // SKIPPED 'unicode-bidi' - not animatable
    }

    static void Collect__inheritedData_FontData_FontCascade(const auto &, const auto &,
                                                            CSSPropertiesBitSet &changingProperties) noexcept
    {
      changingProperties.Set(css::PropertyId::FontFamily);
      changingProperties.Set(css::PropertyId::FontFeatureSettings);
      changingProperties.Set(css::PropertyId::FontKerning);
      changingProperties.Set(css::PropertyId::FontOpticalSizing);
      changingProperties.Set(css::PropertyId::FontPalette);
      changingProperties.Set(css::PropertyId::FontSize);
      changingProperties.Set(css::PropertyId::FontSizeAdjust);
      changingProperties.Set(css::PropertyId::FontStyle);
      changingProperties.Set(css::PropertyId::FontSynthesisSmallCaps);
      changingProperties.Set(css::PropertyId::FontSynthesisStyle);
      changingProperties.Set(css::PropertyId::FontSynthesisWeight);
      changingProperties.Set(css::PropertyId::FontVariantAlternates);
      changingProperties.Set(css::PropertyId::FontVariantCaps);
      changingProperties.Set(css::PropertyId::FontVariantEastAsian);
      changingProperties.Set(css::PropertyId::FontVariantEmoji);
      changingProperties.Set(css::PropertyId::FontVariantLigatures);
      changingProperties.Set(css::PropertyId::FontVariantNumeric);
      changingProperties.Set(css::PropertyId::FontVariantPosition);
      changingProperties.Set(css::PropertyId::FontVariationSettings);
      changingProperties.Set(css::PropertyId::FontWeight);
      changingProperties.Set(css::PropertyId::FontWidth);
      changingProperties.Set(css::PropertyId::TextAutospace);
      changingProperties.Set(css::PropertyId::TextRendering);
      changingProperties.Set(css::PropertyId::TextSpacingTrim);

      // Non-animatable properties:
      // SKIPPED '-internal-locale' - not animatable (legacy)
    }

    static void Collect__inheritedData_FontData(const auto &a, const auto &b,
                                                CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.FontCascade != b.FontCascade)
      {
        Collect__inheritedData_FontData_FontCascade(a.FontCascade, b.FontCascade, changingProperties);
      }

      if (a.LetterSpacing != b.LetterSpacing)
      {
        changingProperties.Set(css::PropertyId::LetterSpacing);
      }
      if (a.WordSpacing != b.WordSpacing)
      {
        changingProperties.Set(css::PropertyId::WordSpacing);
      }
    }

    static void Collect__inheritedData(const auto &a, const auto &b,
                                       CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.FontData.get() != b.FontData.get())
      {
        Collect__inheritedData_FontData(*a.FontData, *b.FontData, changingProperties);
      }

      if (a.BorderSpacing != b.BorderSpacing)
      {
        changingProperties.Set(css::PropertyId::BorderSpacing);
      }
      if (a.Color != b.Color)
      {
        changingProperties.Set(css::PropertyId::Color);
      }
      if (a.LineHeight != b.LineHeight)
      {
        changingProperties.Set(css::PropertyId::LineHeight);
      }
    }

    static void Collect__svgStyle_NonInheritedFlags(const auto &a, const auto &b,
                                                    CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.AlignmentBaseline != b.AlignmentBaseline)
      {
        changingProperties.Set(css::PropertyId::AlignmentBaseline);
      }
      if (a.DominantBaseline != b.DominantBaseline)
      {
        changingProperties.Set(css::PropertyId::DominantBaseline);
      }
      if (a.MaskType != b.MaskType)
      {
        changingProperties.Set(css::PropertyId::MaskType);
      }
      if (a.VectorEffect != b.VectorEffect)
      {
        changingProperties.Set(css::PropertyId::VectorEffect);
      }
    }

    static void Collect__svgStyle_MiscData(const auto &a, const auto &b,
                                           CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.BaselineShift != b.BaselineShift)
      {
        changingProperties.Set(css::PropertyId::BaselineShift);
      }
      if (a.FloodColor != b.FloodColor)
      {
        changingProperties.Set(css::PropertyId::FloodColor);
      }
      if (a.FloodOpacity != b.FloodOpacity)
      {
        changingProperties.Set(css::PropertyId::FloodOpacity);
      }
      if (a.LightingColor != b.LightingColor)
      {
        changingProperties.Set(css::PropertyId::LightingColor);
      }
    }

    static void Collect__svgStyle_InheritedFlags(const auto &a, const auto &b,
                                                 CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.ClipRule != b.ClipRule)
      {
        changingProperties.Set(css::PropertyId::ClipRule);
      }
      if (a.ColorInterpolation != b.ColorInterpolation)
      {
        changingProperties.Set(css::PropertyId::ColorInterpolation);
      }
      if (a.ColorInterpolationFilters != b.ColorInterpolationFilters)
      {
        changingProperties.Set(css::PropertyId::ColorInterpolationFilters);
      }
      if (a.FillRule != b.FillRule)
      {
        changingProperties.Set(css::PropertyId::FillRule);
      }
      if (a.ShapeRendering != b.ShapeRendering)
      {
        changingProperties.Set(css::PropertyId::ShapeRendering);
      }
      if (a.TextAnchor != b.TextAnchor)
      {
        changingProperties.Set(css::PropertyId::TextAnchor);
      }
    }

    static void Collect__svgStyle_LayoutData(const auto &a, const auto &b,
                                             CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Cx != b.Cx)
      {
        changingProperties.Set(css::PropertyId::Cx);
      }
      if (a.Cy != b.Cy)
      {
        changingProperties.Set(css::PropertyId::Cy);
      }
      if (a.D != b.D)
      {
        changingProperties.Set(css::PropertyId::D);
      }
      if (a.R != b.R)
      {
        changingProperties.Set(css::PropertyId::R);
      }
      if (a.Rx != b.Rx)
      {
        changingProperties.Set(css::PropertyId::Rx);
      }
      if (a.Ry != b.Ry)
      {
        changingProperties.Set(css::PropertyId::Ry);
      }
      if (a.X != b.X)
      {
        changingProperties.Set(css::PropertyId::X);
      }
      if (a.Y != b.Y)
      {
        changingProperties.Set(css::PropertyId::Y);
      }
    }

    static void Collect__svgStyle_FillData(const auto &a, const auto &b,
                                           CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Fill != b.Fill)
      {
        changingProperties.Set(css::PropertyId::Fill);
      }
      if (a.FillOpacity != b.FillOpacity)
      {
        changingProperties.Set(css::PropertyId::FillOpacity);
      }
    }

    static void Collect__svgStyle_InheritedResourceData(const auto &a, const auto &b,
                                                        CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.MarkerEnd != b.MarkerEnd)
      {
        changingProperties.Set(css::PropertyId::MarkerEnd);
      }
      if (a.MarkerMid != b.MarkerMid)
      {
        changingProperties.Set(css::PropertyId::MarkerMid);
      }
      if (a.MarkerStart != b.MarkerStart)
      {
        changingProperties.Set(css::PropertyId::MarkerStart);
      }
    }

    static void Collect__svgStyle_StopData(const auto &a, const auto &b,
                                           CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.StopColor != b.StopColor)
      {
        changingProperties.Set(css::PropertyId::StopColor);
      }
      if (a.StopOpacity != b.StopOpacity)
      {
        changingProperties.Set(css::PropertyId::StopOpacity);
      }
    }

    static void Collect__svgStyle_StrokeData(const auto &a, const auto &b,
                                             CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.Stroke != b.Stroke)
      {
        changingProperties.Set(css::PropertyId::Stroke);
      }
      if (a.StrokeDashArray != b.StrokeDashArray)
      {
        changingProperties.Set(css::PropertyId::StrokeDasharray);
      }
      if (a.StrokeDashOffset != b.StrokeDashOffset)
      {
        changingProperties.Set(css::PropertyId::StrokeDashoffset);
      }
      if (a.StrokeOpacity != b.StrokeOpacity)
      {
        changingProperties.Set(css::PropertyId::StrokeOpacity);
      }
    }

    static void Collect__svgStyle(const auto &a, const auto &b,
                                  CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a.FillData.get() != b.FillData.get())
      {
        Collect__svgStyle_FillData(*a.FillData, *b.FillData, changingProperties);
      }
      if (a.InheritedResourceData.get() != b.InheritedResourceData.get())
      {
        Collect__svgStyle_InheritedResourceData(*a.InheritedResourceData, *b.InheritedResourceData,
                                                changingProperties);
      }
      if (a.LayoutData.get() != b.LayoutData.get())
      {
        Collect__svgStyle_LayoutData(*a.LayoutData, *b.LayoutData, changingProperties);
      }
      if (a.MiscData.get() != b.MiscData.get())
      {
        Collect__svgStyle_MiscData(*a.MiscData, *b.MiscData, changingProperties);
      }
      if (a.StopData.get() != b.StopData.get())
      {
        Collect__svgStyle_StopData(*a.StopData, *b.StopData, changingProperties);
      }
      if (a.StrokeData.get() != b.StrokeData.get())
      {
        Collect__svgStyle_StrokeData(*a.StrokeData, *b.StrokeData, changingProperties);
      }

      Collect__svgStyle_InheritedFlags(a.InheritedFlags, b.InheritedFlags, changingProperties);
      Collect__svgStyle_NonInheritedFlags(a.NonInheritedFlags, b.NonInheritedFlags, changingProperties);
    }

    static void Collect(const auto &a, const auto &b, CSSPropertiesBitSet &changingProperties) noexcept
    {
      if (a._inheritedData.get() != b._inheritedData.get())
      {
        Collect__inheritedData(*a._inheritedData, *b._inheritedData, changingProperties);
      }
      if (a._nonInheritedData.get() != b._nonInheritedData.get())
      {
        Collect__nonInheritedData(*a._nonInheritedData, *b._nonInheritedData, changingProperties);
      }
      if (a._rareInheritedData.get() != b._rareInheritedData.get())
      {
        Collect__rareInheritedData(*a._rareInheritedData, *b._rareInheritedData, changingProperties);
      }
      if (a._svgData.get() != b._svgData.get())
      {
        Collect__svgStyle(*a._svgData, *b._svgData, changingProperties);
      }

      Collect__inheritedFlags(a._inheritedFlags, b._inheritedFlags, changingProperties);
      Collect__nonInheritedFlags(a._nonInheritedFlags, b._nonInheritedFlags, changingProperties);
    }
  };

  void ConservativelyCollectChangedAnimatableProperties(const ComputedStyle &a, const ComputedStyle &b,
                                                        CSSPropertiesBitSet &changingProperties) noexcept
  {
    // Check property values on ComputedStyle for changes.
    ChangedAnimatablePropertiesFunctions::Collect(a, b, changingProperties);

    // Also, check some non-property and/or derived values on ComputedStyle for changes.

    // `writingMode` changes conversion of logical -> physical properties, thus, we need to add all physical
    // properties.
    if (a.GetWritingMode() != b.GetWritingMode())
    {
      changingProperties.Merge(css::PhysicalProperties());
      if (a.GetWritingMode().IsVerticalTypographic() != b.GetWritingMode().IsVerticalTypographic())
      {
        changingProperties.Set(PropertyId::TextEmphasisStyle);
      }
    }
  }
}
