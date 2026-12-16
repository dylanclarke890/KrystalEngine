#pragma once

#ifndef KRYS_COMPUTED_STYLE_PROPERTIES_SETTERS_INLINES_INCLUDE_TRAP
  #error "Please do not include this file anywhere except from ComputedStyle+SettersInlines.hpp."
#endif

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleProperties+SettersCustomInlines.hpp"

namespace krys::web::css
{
  inline void ComputedStyleProperties::SetColorScheme(css::computed::ColorScheme value) noexcept
  {
    if (value != _rareInheritedData->ColorAdjust.ColorScheme)
    {
      _rareInheritedData.Access().ColorAdjust.ColorScheme = value;
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetColorScheme(bool value) noexcept
  {
    if (value != _nonInheritedData->MiscData->HasExplicitlySetColorScheme)
    {
      _nonInheritedData.Access().MiscData.Access().HasExplicitlySetColorScheme = value;
    }
  }

  inline void ComputedStyleProperties::SetMathDepth(css::computed::MathDepth value) noexcept
  {
    if (value != _rareInheritedData->MathML.MathDepth)
    {
      _rareInheritedData.Access().MathML.MathDepth = value;
    }
  }

  inline void ComputedStyleProperties::SetRubyPosition(css::computed::RubyPosition value) noexcept
  {
    if (value != _rareInheritedData->Ruby.RubyPosition)
    {
      _rareInheritedData.Access().Ruby.RubyPosition = value;
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetWritingMode(bool value) noexcept
  {
    if (value != _nonInheritedData->MiscData->HasExplicitlySetWritingMode)
    {
      _nonInheritedData.Access().MiscData.Access().HasExplicitlySetWritingMode = value;
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetDirection(bool value) noexcept
  {
    if (value != _nonInheritedData->MiscData->HasExplicitlySetDirection)
    {
      _nonInheritedData.Access().MiscData.Access().HasExplicitlySetDirection = value;
    }
  }

  inline void ComputedStyleProperties::SetLetterSpacing(css::computed::LetterSpacing value) noexcept
  {
    if (value != _inheritedData->FontData->LetterSpacing)
    {
      _inheritedData.Access().FontData.Access().LetterSpacing = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetWordSpacing(css::computed::WordSpacing value) noexcept
  {
    if (value != _inheritedData->FontData->WordSpacing)
    {
      _inheritedData.Access().FontData.Access().WordSpacing = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetAccentColor(css::computed::ColorOrAuto value) noexcept
  {
    if (value != _rareInheritedData->AccentColor)
    {
      _rareInheritedData.Access().AccentColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetAlignContent(css::computed::AlignContent value) noexcept
  {
    if (value != _nonInheritedData->MiscData->Align.AlignContent)
    {
      _nonInheritedData.Access().MiscData.Access().Align.AlignContent = value;
    }
  }

  inline void ComputedStyleProperties::SetAlignItems(css::computed::AlignItems value) noexcept
  {
    if (value != _nonInheritedData->MiscData->Align.AlignItems)
    {
      _nonInheritedData.Access().MiscData.Access().Align.AlignItems = value;
    }
  }

  inline void ComputedStyleProperties::SetAlignSelf(css::computed::AlignSelf value) noexcept
  {
    if (value != _nonInheritedData->MiscData->Align.AlignSelf)
    {
      _nonInheritedData.Access().MiscData.Access().Align.AlignSelf = value;
    }
  }

  inline void ComputedStyleProperties::SetAlignmentBaseline(css::computed::AlignmentBaseline value) noexcept
  {
    if (value != static_cast<css::computed::AlignmentBaseline>(_svgData->NonInheritedFlags.AlignmentBaseline))
    {
      _svgData.Access().NonInheritedFlags.AlignmentBaseline = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetAnchorNames(css::computed::AnchorName value) noexcept
  {
    if (value != _nonInheritedData->RareData->AnchorPosition.AnchorNames)
    {
      _nonInheritedData.Access().RareData.Access().AnchorPosition.AnchorNames = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetAnchorScope(css::computed::NameScope value) noexcept
  {
    if (value != _nonInheritedData->RareData->AnchorPosition.AnchorScope)
    {
      _nonInheritedData.Access().RareData.Access().AnchorPosition.AnchorScope = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetAspectRatio(css::computed::AspectRatio value) noexcept
  {
    if (value != _nonInheritedData->RareData->Sizing.AspectRatio)
    {
      _nonInheritedData.Access().RareData.Access().Sizing.AspectRatio = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBackdropFilter(css::computed::Filter value) noexcept
  {
    if (value != _nonInheritedData->RareData->BackdropFilter->BackdropFilter)
    {
      _nonInheritedData.Access().RareData.Access().BackdropFilter.Access().BackdropFilter = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBackfaceVisibility(css::computed::BackfaceVisibility value) noexcept
  {
    if (value
        != static_cast<css::computed::BackfaceVisibility>(_nonInheritedData->RareData->BackfaceVisibility))
    {
      _nonInheritedData.Access().RareData.Access().BackfaceVisibility = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetBackgroundColor(css::computed::Color value) noexcept
  {
    if (value != _nonInheritedData->BackgroundData->BackgroundColor)
    {
      _nonInheritedData.Access().BackgroundData.Access().BackgroundColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBaselineShift(css::computed::BaselineShift value) noexcept
  {
    if (value != _svgData->MiscData->BaselineShift)
    {
      _svgData.Access().MiscData.Access().BaselineShift = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBlockEllipsis(css::computed::BlockEllipsis value) noexcept
  {
    if (value != _rareInheritedData->Overflow.BlockEllipsis)
    {
      _rareInheritedData.Access().Overflow.BlockEllipsis = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBlockStepAlign(css::computed::BlockStepAlign value) noexcept
  {
    if (value != _nonInheritedData->RareData->Rhythm.BlockStepAlign)
    {
      _nonInheritedData.Access().RareData.Access().Rhythm.BlockStepAlign = value;
    }
  }

  inline void ComputedStyleProperties::SetBlockStepInsert(css::computed::BlockStepInsert value) noexcept
  {
    if (value != _nonInheritedData->RareData->Rhythm.BlockStepInsert)
    {
      _nonInheritedData.Access().RareData.Access().Rhythm.BlockStepInsert = value;
    }
  }

  inline void ComputedStyleProperties::SetBlockStepRound(css::computed::BlockStepRound value) noexcept
  {
    if (value != _nonInheritedData->RareData->Rhythm.BlockStepRound)
    {
      _nonInheritedData.Access().RareData.Access().Rhythm.BlockStepRound = value;
    }
  }

  inline void ComputedStyleProperties::SetBlockStepSize(css::computed::BlockStepSize value) noexcept
  {
    if (value != _nonInheritedData->RareData->Rhythm.BlockStepSize)
    {
      _nonInheritedData.Access().RareData.Access().Rhythm.BlockStepSize = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderCollapse(css::computed::BorderCollapse value) noexcept
  {
    if (value != _rareInheritedData->Tables.BorderCollapse)
    {
      _rareInheritedData.Access().Tables.BorderCollapse = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderImageOutset(css::computed::BorderImageOutset value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderImage->BorderImage.Outset)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderImage.Access().BorderImage.Outset =
        krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderImageRepeat(css::computed::BorderImageRepeat value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderImage->BorderImage.Repeat)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderImage.Access().BorderImage.Repeat =
        krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderImageSlice(css::computed::BorderImageSlice value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderImage->BorderImage.Slice)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderImage.Access().BorderImage.Slice =
        krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderImageSource(css::computed::BorderImageSource value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderImage->BorderImage.Source)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderImage.Access().BorderImage.Source =
        krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderImageWidth(css::computed::BorderImageWidth value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderImage->BorderImage.Width)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderImage.Access().BorderImage.Width =
        krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderSpacing(css::computed::BorderSpacing value) noexcept
  {
    if (value != _rareInheritedData->Tables.BorderSpacing)
    {
      _rareInheritedData.Access().Tables.BorderSpacing = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBoxDecorationBreak(css::computed::BoxDecorationBreak value) noexcept
  {
    if (value != _nonInheritedData->RareData->Break.BoxDecorationBreak)
    {
      _nonInheritedData.Access().RareData.Access().Break.BoxDecorationBreak = value;
    }
  }

  inline void ComputedStyleProperties::SetBoxShadow(css::computed::BoxShadow value) noexcept
  {
    if (value != _nonInheritedData->MiscData->BoxShadow)
    {
      _nonInheritedData.Access().MiscData.Access().BoxShadow = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBoxSizing(css::computed::BoxSizing value) noexcept
  {
    if (value != _nonInheritedData->RareData->Sizing.BoxSizing)
    {
      _nonInheritedData.Access().RareData.Access().Sizing.BoxSizing = value;
    }
  }

  inline void ComputedStyleProperties::SetBreakAfter(css::computed::BreakBetween value) noexcept
  {
    if (value != _nonInheritedData->RareData->Break.BreakAfter)
    {
      _nonInheritedData.Access().RareData.Access().Break.BreakAfter = value;
    }
  }

  inline void ComputedStyleProperties::SetBreakBefore(css::computed::BreakBetween value) noexcept
  {
    if (value != _nonInheritedData->RareData->Break.BreakBefore)
    {
      _nonInheritedData.Access().RareData.Access().Break.BreakBefore = value;
    }
  }

  inline void ComputedStyleProperties::SetBreakInside(css::computed::BreakInside value) noexcept
  {
    if (value != _nonInheritedData->RareData->Break.BreakInside)
    {
      _nonInheritedData.Access().RareData.Access().Break.BreakInside = value;
    }
  }

  inline void ComputedStyleProperties::SetCaptionSide(css::computed::CaptionSide value) noexcept
  {
    if (value != _rareInheritedData->Tables.CaptionSide)
    {
      _rareInheritedData.Access().Tables.CaptionSide = value;
    }
  }

  inline void ComputedStyleProperties::SetCaretColor(css::computed::ColorOrAuto value) noexcept
  {
    if (value != _rareInheritedData->CaretColor)
    {
      _rareInheritedData.Access().CaretColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetClear(css::computed::Clear value) noexcept
  {
    if (value != _nonInheritedData->RareData->CSS2.Clear)
    {
      _nonInheritedData.Access().RareData.Access().CSS2.Clear = value;
    }
  }

  inline void ComputedStyleProperties::SetClip(css::computed::Clip value) noexcept
  {
    if (value != _nonInheritedData->RareData->Clip)
    {
      _nonInheritedData.Access().RareData.Access().Clip = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetClipPath(css::computed::ClipPath value) noexcept
  {
    if (value != _nonInheritedData->RareData->ClipPath)
    {
      _nonInheritedData.Access().RareData.Access().ClipPath = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetClipRule(WindRule value) noexcept
  {
    if (value != static_cast<WindRule>(_svgData->InheritedFlags.ClipRule))
    {
      _svgData.Access().InheritedFlags.ClipRule = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetColor(Colour value) noexcept
  {
    if (value != _inheritedData->Color)
    {
      _inheritedData.Access().Color = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetColor(bool value) noexcept
  {
    if (value != _inheritedFlags.HasExplicitlySetColor)
    {
      _inheritedFlags.HasExplicitlySetColor = value;
    }
  }

  inline void ComputedStyleProperties::SetColorInterpolation(css::computed::ColorInterpolation value) noexcept
  {
    if (value != static_cast<css::computed::ColorInterpolation>(_svgData->InheritedFlags.ColorInterpolation))
    {
      _svgData.Access().InheritedFlags.ColorInterpolation = ToUnderlying(value);
    }
  }

  inline void
    ComputedStyleProperties::SetColorInterpolationFilters(css::computed::ColorInterpolation value) noexcept
  {
    if (value
        != static_cast<css::computed::ColorInterpolation>(_svgData->InheritedFlags.ColorInterpolationFilters))
    {
      _svgData.Access().InheritedFlags.ColorInterpolationFilters = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetColumnCount(css::computed::ColumnCount value) noexcept
  {
    if (value != _nonInheritedData->RareData->Multicol.ColumnCount)
    {
      _nonInheritedData.Access().RareData.Access().Multicol.ColumnCount = value;
    }
  }

  inline void ComputedStyleProperties::SetColumnFill(css::computed::ColumnFill value) noexcept
  {
    if (value != _nonInheritedData->RareData->Multicol.ColumnFill)
    {
      _nonInheritedData.Access().RareData.Access().Multicol.ColumnFill = value;
    }
  }

  inline void ComputedStyleProperties::SetColumnGap(css::computed::GapGutter value) noexcept
  {
    if (value != _nonInheritedData->RareData->Gaps.ColumnGap)
    {
      _nonInheritedData.Access().RareData.Access().Gaps.ColumnGap = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetColumnRuleColor(css::computed::Color value) noexcept
  {
    if (value != _nonInheritedData->RareData->Multicol.ColumnRuleColor)
    {
      _nonInheritedData.Access().RareData.Access().Multicol.ColumnRuleColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetColumnRuleStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != _nonInheritedData->RareData->Multicol.ColumnRuleStyle)
    {
      _nonInheritedData.Access().RareData.Access().Multicol.ColumnRuleStyle = value;
    }
  }

  inline void ComputedStyleProperties::SetColumnRuleWidth(css::computed::LineWidth value) noexcept
  {
    if (value != _nonInheritedData->RareData->Multicol.ColumnRuleWidth)
    {
      _nonInheritedData.Access().RareData.Access().Multicol.ColumnRuleWidth = value;
    }
  }

  inline void ComputedStyleProperties::SetColumnSpan(css::computed::ColumnSpan value) noexcept
  {
    if (value != _nonInheritedData->RareData->Multicol.ColumnSpan)
    {
      _nonInheritedData.Access().RareData.Access().Multicol.ColumnSpan = value;
    }
  }

  inline void ComputedStyleProperties::SetColumnWidth(css::computed::ColumnWidth value) noexcept
  {
    if (value != _nonInheritedData->RareData->Multicol.ColumnWidth)
    {
      _nonInheritedData.Access().RareData.Access().Multicol.ColumnWidth = value;
    }
  }

  inline void ComputedStyleProperties::SetContain(css::computed::Contain value) noexcept
  {
    if (value != _nonInheritedData->RareData->Contain.Contain)
    {
      _nonInheritedData.Access().RareData.Access().Contain.Contain = value;
    }
  }

  inline void ComputedStyleProperties::SetContainerNames(css::computed::ContainerName value) noexcept
  {
    if (value != _nonInheritedData->RareData->Contain.ContainerNames)
    {
      _nonInheritedData.Access().RareData.Access().Contain.ContainerNames = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetContainerType(css::computed::ContainerType value) noexcept
  {
    if (value != _nonInheritedData->RareData->Contain.ContainerType)
    {
      _nonInheritedData.Access().RareData.Access().Contain.ContainerType = value;
    }
  }

  inline void ComputedStyleProperties::SetContent(css::computed::Content value) noexcept
  {
    if (value != _nonInheritedData->RareData->Content.Content)
    {
      _nonInheritedData.Access().RareData.Access().Content.Content = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetContentVisibility(css::computed::ContentVisibility value) noexcept
  {
    if (value != _nonInheritedData->RareData->Contain.ContentVisibility)
    {
      _nonInheritedData.Access().RareData.Access().Contain.ContentVisibility = value;
    }
  }

  inline void ComputedStyleProperties::SetOverflowContinue(css::computed::OverflowContinue value) noexcept
  {
    if (value != _nonInheritedData->RareData->Overflow.OverflowContinue)
    {
      _nonInheritedData.Access().RareData.Access().Overflow.OverflowContinue = value;
    }
  }

  inline void ComputedStyleProperties::SetCx(css::computed::SVGCenterCoordinateComponent value) noexcept
  {
    if (value != _svgData->LayoutData->Cx)
    {
      _svgData.Access().LayoutData.Access().Cx = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetCy(css::computed::SVGCenterCoordinateComponent value) noexcept
  {
    if (value != _svgData->LayoutData->Cy)
    {
      _svgData.Access().LayoutData.Access().Cy = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetD(css::computed::SVGPathData value) noexcept
  {
    if (value != _svgData->LayoutData->D)
    {
      _svgData.Access().LayoutData.Access().D = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetDominantBaseline(css::computed::DominantBaseline value) noexcept
  {
    if (value != static_cast<css::computed::DominantBaseline>(_svgData->NonInheritedFlags.DominantBaseline))
    {
      _svgData.Access().NonInheritedFlags.DominantBaseline = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetDynamicRangeLimit(css::computed::DynamicRangeLimit value) noexcept
  {
    if (value != _rareInheritedData->ColorHDR.DynamicRangeLimit)
    {
      _rareInheritedData.Access().ColorHDR.DynamicRangeLimit = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetEmptyCells(css::computed::EmptyCells value) noexcept
  {
    if (value != _rareInheritedData->Tables.EmptyCells)
    {
      _rareInheritedData.Access().Tables.EmptyCells = value;
    }
  }

  inline void ComputedStyleProperties::SetFieldSizing(css::computed::FieldSizing value) noexcept
  {
    if (value != _nonInheritedData->RareData->Forms.FieldSizing)
    {
      _nonInheritedData.Access().RareData.Access().Forms.FieldSizing = value;
    }
  }

  inline void ComputedStyleProperties::SetFill(css::computed::SVGPaint value) noexcept
  {
    if (value != _svgData->FillData->Fill)
    {
      _svgData.Access().FillData.Access().Fill = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetFillOpacity(css::computed::Opacity value) noexcept
  {
    if (value != _svgData->FillData->FillOpacity)
    {
      _svgData.Access().FillData.Access().FillOpacity = value;
    }
  }

  inline void ComputedStyleProperties::SetFillRule(WindRule value) noexcept
  {
    if (value != static_cast<WindRule>(_svgData->InheritedFlags.FillRule))
    {
      _svgData.Access().InheritedFlags.FillRule = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetFilter(css::computed::Filter value) noexcept
  {
    if (value != _nonInheritedData->MiscData->Filter->Filter)
    {
      _nonInheritedData.Access().MiscData.Access().Filter.Access().Filter = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetFitTolerance(css::computed::FitTolerance value) noexcept
  {
    if (value != _nonInheritedData->RareData->Grid.FitTolerance)
    {
      _nonInheritedData.Access().RareData.Access().Grid.FitTolerance = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetFlexBasis(css::computed::FlexBasis value) noexcept
  {
    if (value != _nonInheritedData->RareData->Flexbox.FlexBasis)
    {
      _nonInheritedData.Access().RareData.Access().Flexbox.FlexBasis = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetFlexDirection(css::computed::FlexDirection value) noexcept
  {
    if (value != _nonInheritedData->RareData->Flexbox.FlexDirection)
    {
      _nonInheritedData.Access().RareData.Access().Flexbox.FlexDirection = value;
    }
  }

  inline void ComputedStyleProperties::SetFlexGrow(css::computed::FlexGrow value) noexcept
  {
    if (value != _nonInheritedData->RareData->Flexbox.FlexGrow)
    {
      _nonInheritedData.Access().RareData.Access().Flexbox.FlexGrow = value;
    }
  }

  inline void ComputedStyleProperties::SetFlexShrink(css::computed::FlexShrink value) noexcept
  {
    if (value != _nonInheritedData->RareData->Flexbox.FlexShrink)
    {
      _nonInheritedData.Access().RareData.Access().Flexbox.FlexShrink = value;
    }
  }

  inline void ComputedStyleProperties::SetFlexWrap(css::computed::FlexWrap value) noexcept
  {
    if (value != _nonInheritedData->RareData->Flexbox.FlexWrap)
    {
      _nonInheritedData.Access().RareData.Access().Flexbox.FlexWrap = value;
    }
  }

  inline void ComputedStyleProperties::SetFloating(css::computed::Float value) noexcept
  {
    if (value != _nonInheritedData->RareData->CSS2.Floating)
    {
      _nonInheritedData.Access().RareData.Access().CSS2.Floating = value;
    }
  }

  inline void ComputedStyleProperties::SetFloodColor(css::computed::Color value) noexcept
  {
    if (value != _svgData->MiscData->FloodColor)
    {
      _svgData.Access().MiscData.Access().FloodColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetFloodOpacity(css::computed::Opacity value) noexcept
  {
    if (value != _svgData->MiscData->FloodOpacity)
    {
      _svgData.Access().MiscData.Access().FloodOpacity = value;
    }
  }

  inline void ComputedStyleProperties::SetGridAutoColumns(css::computed::GridTrackSizes value) noexcept
  {
    if (value != _nonInheritedData->RareData->Grid.GridAutoColumns)
    {
      _nonInheritedData.Access().RareData.Access().Grid.GridAutoColumns = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridAutoFlow(css::computed::GridAutoFlow value) noexcept
  {
    if (value != _nonInheritedData->RareData->Grid.GridAutoFlow)
    {
      _nonInheritedData.Access().RareData.Access().Grid.GridAutoFlow = value;
    }
  }

  inline void ComputedStyleProperties::SetGridAutoRows(css::computed::GridTrackSizes value) noexcept
  {
    if (value != _nonInheritedData->RareData->Grid.GridAutoRows)
    {
      _nonInheritedData.Access().RareData.Access().Grid.GridAutoRows = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridItemColumnEnd(css::computed::GridPosition value) noexcept
  {
    if (value != _nonInheritedData->RareData->Grid.GridItemColumnEnd)
    {
      _nonInheritedData.Access().RareData.Access().Grid.GridItemColumnEnd = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridItemColumnStart(css::computed::GridPosition value) noexcept
  {
    if (value != _nonInheritedData->RareData->Grid.GridItemColumnStart)
    {
      _nonInheritedData.Access().RareData.Access().Grid.GridItemColumnStart = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridItemRowEnd(css::computed::GridPosition value) noexcept
  {
    if (value != _nonInheritedData->RareData->Grid.GridItemRowEnd)
    {
      _nonInheritedData.Access().RareData.Access().Grid.GridItemRowEnd = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridItemRowStart(css::computed::GridPosition value) noexcept
  {
    if (value != _nonInheritedData->RareData->Grid.GridItemRowStart)
    {
      _nonInheritedData.Access().RareData.Access().Grid.GridItemRowStart = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridTemplateAreas(css::computed::GridTemplateAreas value) noexcept
  {
    if (value != _nonInheritedData->RareData->Grid.GridTemplateAreas)
    {
      _nonInheritedData.Access().RareData.Access().Grid.GridTemplateAreas = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridTemplateColumns(css::computed::GridTemplateList value) noexcept
  {
    if (value != _nonInheritedData->RareData->Grid.GridTemplateColumns)
    {
      _nonInheritedData.Access().RareData.Access().Grid.GridTemplateColumns = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridTemplateRows(css::computed::GridTemplateList value) noexcept
  {
    if (value != _nonInheritedData->RareData->Grid.GridTemplateRows)
    {
      _nonInheritedData.Access().RareData.Access().Grid.GridTemplateRows = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetHangingPunctuation(css::computed::HangingPunctuation value) noexcept
  {
    if (value != css::computed::HangingPunctuation::FromRaw(_rareInheritedData->HangingPunctuation))
    {
      _rareInheritedData.Access().HangingPunctuation = value.ToRaw();
    }
  }

  inline void ComputedStyleProperties::SetHyphenateCharacter(css::computed::HyphenateCharacter value) noexcept
  {
    if (value != _rareInheritedData->HyphenateCharacter)
    {
      _rareInheritedData.Access().HyphenateCharacter = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetHyphenateLimitChars(css::computed::HyphenateLimitChars value) noexcept
  {
    if (value != _rareInheritedData->HyphenateLimitChars)
    {
      _rareInheritedData.Access().HyphenateLimitChars = value;
    }
  }

  inline void
    ComputedStyleProperties::SetHyphenateLimitLines(css::computed::HyphenateLimitLines value) noexcept
  {
    if (value != _rareInheritedData->HyphenateLimitLines)
    {
      _rareInheritedData.Access().HyphenateLimitLines = value;
    }
  }

  inline void ComputedStyleProperties::SetHyphens(css::computed::Hyphens value) noexcept
  {
    if (value != static_cast<css::computed::Hyphens>(_rareInheritedData->Hyphens))
    {
      _rareInheritedData.Access().Hyphens = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetImageOrientation(css::computed::ImageOrientation value) noexcept
  {
    if (value != static_cast<css::computed::ImageOrientation>(_rareInheritedData->ImageOrientation))
    {
      _rareInheritedData.Access().ImageOrientation = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetImageRendering(css::computed::ImageRendering value) noexcept
  {
    if (value != static_cast<css::computed::ImageRendering>(_rareInheritedData->ImageRendering))
    {
      _rareInheritedData.Access().ImageRendering = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetInitialLetter(css::computed::InitialLetter value) noexcept
  {
    if (value != _nonInheritedData->RareData->Inline.InitialLetter)
    {
      _nonInheritedData.Access().RareData.Access().Inline.InitialLetter = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetInputSecurity(css::computed::InputSecurity value) noexcept
  {
    if (value != _nonInheritedData->RareData->Forms.InputSecurity)
    {
      _nonInheritedData.Access().RareData.Access().Forms.InputSecurity = value;
    }
  }

  inline void ComputedStyleProperties::SetIsolation(css::computed::Isolation value) noexcept
  {
    if (value != _nonInheritedData->RareData->Compositing.Isolation)
    {
      _nonInheritedData.Access().RareData.Access().Compositing.Isolation = value;
    }
  }

  inline void ComputedStyleProperties::SetJustifyContent(css::computed::JustifyContent value) noexcept
  {
    if (value != _nonInheritedData->MiscData->Align.JustifyContent)
    {
      _nonInheritedData.Access().MiscData.Access().Align.JustifyContent = value;
    }
  }

  inline void ComputedStyleProperties::SetJustifyItems(css::computed::JustifyItems value) noexcept
  {
    if (value != _nonInheritedData->MiscData->Align.JustifyItems)
    {
      _nonInheritedData.Access().MiscData.Access().Align.JustifyItems = value;
    }
  }

  inline void ComputedStyleProperties::SetJustifySelf(css::computed::JustifySelf value) noexcept
  {
    if (value != _nonInheritedData->MiscData->Align.JustifySelf)
    {
      _nonInheritedData.Access().MiscData.Access().Align.JustifySelf = value;
    }
  }

  inline void ComputedStyleProperties::SetLightingColor(css::computed::Color value) noexcept
  {
    if (value != _svgData->MiscData->LightingColor)
    {
      _svgData.Access().MiscData.Access().LightingColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetLineBreak(css::computed::LineBreak value) noexcept
  {
    if (value != static_cast<css::computed::LineBreak>(_rareInheritedData->LineBreak))
    {
      _rareInheritedData.Access().LineBreak = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetLineFitEdge(css::computed::LineFitEdge value) noexcept
  {
    if (value != _rareInheritedData->LineFitEdge)
    {
      _rareInheritedData.Access().LineFitEdge = value;
    }
  }

  inline void ComputedStyleProperties::SetLineHeight(css::computed::LineHeight value) noexcept
  {
    if (value != _inheritedData->LineHeight)
    {
      _inheritedData.Access().LineHeight = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetListStyleImage(css::computed::ImageOrNone value) noexcept
  {
    if (value != _rareInheritedData->ListStyleImage)
    {
      _rareInheritedData.Access().ListStyleImage = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetListStylePosition(css::computed::ListStylePosition value) noexcept
  {
    if (value != static_cast<css::computed::ListStylePosition>(_inheritedFlags.ListStylePosition))
    {
      _inheritedFlags.ListStylePosition = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetListStyleType(css::computed::ListStyleType value) noexcept
  {
    if (value != _rareInheritedData->ListStyleType)
    {
      _rareInheritedData.Access().ListStyleType = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMarginTrim(css::computed::MarginTrim value) noexcept
  {
    if (value != _nonInheritedData->RareData->Box.MarginTrim)
    {
      _nonInheritedData.Access().RareData.Access().Box.MarginTrim = value;
    }
  }

  inline void ComputedStyleProperties::SetMarkerEnd(css::computed::SVGMarkerResource value) noexcept
  {
    if (value != _svgData->InheritedResourceData->MarkerEnd)
    {
      _svgData.Access().InheritedResourceData.Access().MarkerEnd = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMarkerMid(css::computed::SVGMarkerResource value) noexcept
  {
    if (value != _svgData->InheritedResourceData->MarkerMid)
    {
      _svgData.Access().InheritedResourceData.Access().MarkerMid = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMarkerStart(css::computed::SVGMarkerResource value) noexcept
  {
    if (value != _svgData->InheritedResourceData->MarkerStart)
    {
      _svgData.Access().InheritedResourceData.Access().MarkerStart = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaskBorderOutset(css::computed::MaskBorderOutset value) noexcept
  {
    if (value != _nonInheritedData->RareData->MaskBorder->MaskBorder.Outset)
    {
      _nonInheritedData.Access().RareData.Access().MaskBorder.Access().MaskBorder.Outset = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaskBorderRepeat(css::computed::MaskBorderRepeat value) noexcept
  {
    if (value != _nonInheritedData->RareData->MaskBorder->MaskBorder.Repeat)
    {
      _nonInheritedData.Access().RareData.Access().MaskBorder.Access().MaskBorder.Repeat = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaskBorderSlice(css::computed::MaskBorderSlice value) noexcept
  {
    if (value != _nonInheritedData->RareData->MaskBorder->MaskBorder.Slice)
    {
      _nonInheritedData.Access().RareData.Access().MaskBorder.Access().MaskBorder.Slice = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaskBorderSource(css::computed::MaskBorderSource value) noexcept
  {
    if (value != _nonInheritedData->RareData->MaskBorder->MaskBorder.Source)
    {
      _nonInheritedData.Access().RareData.Access().MaskBorder.Access().MaskBorder.Source = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaskBorderWidth(css::computed::MaskBorderWidth value) noexcept
  {
    if (value != _nonInheritedData->RareData->MaskBorder->MaskBorder.Width)
    {
      _nonInheritedData.Access().RareData.Access().MaskBorder.Access().MaskBorder.Width = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaskType(css::computed::MaskType value) noexcept
  {
    if (value != static_cast<css::computed::MaskType>(_svgData->NonInheritedFlags.MaskType))
    {
      _svgData.Access().NonInheritedFlags.MaskType = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetMathShift(css::computed::MathShift value) noexcept
  {
    if (value != _rareInheritedData->MathML.MathShift)
    {
      _rareInheritedData.Access().MathML.MathShift = value;
    }
  }

  inline void ComputedStyleProperties::SetMathStyle(css::computed::MathStyle value) noexcept
  {
    if (value != _rareInheritedData->MathML.MathStyle)
    {
      _rareInheritedData.Access().MathML.MathStyle = value;
    }
  }

  inline void ComputedStyleProperties::SetMaxLines(css::computed::MaxLines value) noexcept
  {
    if (value != _nonInheritedData->RareData->Overflow.MaxLines)
    {
      _nonInheritedData.Access().RareData.Access().Overflow.MaxLines = value;
    }
  }

  inline void ComputedStyleProperties::SetObjectFit(css::computed::ObjectFit value) noexcept
  {
    if (value != static_cast<css::computed::ObjectFit>(_nonInheritedData->MiscData->ObjectFit))
    {
      _nonInheritedData.Access().MiscData.Access().ObjectFit = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetObjectPosition(css::computed::ObjectPosition value) noexcept
  {
    if (value != _nonInheritedData->MiscData->ObjectPosition)
    {
      _nonInheritedData.Access().MiscData.Access().ObjectPosition = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOffsetAnchor(css::computed::OffsetAnchor value) noexcept
  {
    if (value != _nonInheritedData->RareData->Motion.OffsetAnchor)
    {
      _nonInheritedData.Access().RareData.Access().Motion.OffsetAnchor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOffsetDistance(css::computed::OffsetDistance value) noexcept
  {
    if (value != _nonInheritedData->RareData->Motion.OffsetDistance)
    {
      _nonInheritedData.Access().RareData.Access().Motion.OffsetDistance = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOffsetPath(css::computed::OffsetPath value) noexcept
  {
    if (value != _nonInheritedData->RareData->Motion.OffsetPath)
    {
      _nonInheritedData.Access().RareData.Access().Motion.OffsetPath = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOffsetPosition(css::computed::OffsetPosition value) noexcept
  {
    if (value != _nonInheritedData->RareData->Motion.OffsetPosition)
    {
      _nonInheritedData.Access().RareData.Access().Motion.OffsetPosition = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOffsetRotate(css::computed::OffsetRotate value) noexcept
  {
    if (value != _nonInheritedData->RareData->Motion.OffsetRotate)
    {
      _nonInheritedData.Access().RareData.Access().Motion.OffsetRotate = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOpacity(css::computed::Opacity value) noexcept
  {
    if (value != _nonInheritedData->MiscData->Opacity)
    {
      _nonInheritedData.Access().MiscData.Access().Opacity = value;
    }
  }

  inline void ComputedStyleProperties::SetOrder(css::computed::Order value) noexcept
  {
    if (value != _nonInheritedData->RareData->Display.Order)
    {
      _nonInheritedData.Access().RareData.Access().Display.Order = value;
    }
  }

  inline void ComputedStyleProperties::SetOrphans(css::computed::Orphans value) noexcept
  {
    if (value != _rareInheritedData->Break.Orphans)
    {
      _rareInheritedData.Access().Break.Orphans = value;
    }
  }

  inline void ComputedStyleProperties::SetOutlineColor(css::computed::Color value) noexcept
  {
    if (value != _nonInheritedData->BackgroundData->Outline.OutlineColor)
    {
      _nonInheritedData.Access().BackgroundData.Access().Outline.OutlineColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOutlineOffset(css::computed::Length<> value) noexcept
  {
    if (value != _nonInheritedData->BackgroundData->Outline.OutlineOffset)
    {
      _nonInheritedData.Access().BackgroundData.Access().Outline.OutlineOffset = value;
    }
  }

  inline void ComputedStyleProperties::SetOutlineStyle(css::computed::OutlineStyle value) noexcept
  {
    if (value
        != static_cast<css::computed::OutlineStyle>(_nonInheritedData->BackgroundData->Outline.OutlineStyle))
    {
      _nonInheritedData.Access().BackgroundData.Access().Outline.OutlineStyle = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetOutlineWidth(css::computed::LineWidth value) noexcept
  {
    if (value != _nonInheritedData->BackgroundData->Outline.OutlineWidth)
    {
      _nonInheritedData.Access().BackgroundData.Access().Outline.OutlineWidth = value;
    }
  }

  inline void ComputedStyleProperties::SetOverflowAnchor(web::OverflowAnchor value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollAnchoring.OverflowAnchor)
    {
      _nonInheritedData.Access().RareData.Access().ScrollAnchoring.OverflowAnchor = value;
    }
  }

  inline void ComputedStyleProperties::SetOverflowWrap(css::computed::OverflowWrap value) noexcept
  {
    if (value != static_cast<css::computed::OverflowWrap>(_rareInheritedData->OverflowWrap))
    {
      _rareInheritedData.Access().OverflowWrap = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetOverlay(css::computed::Overlay value) noexcept
  {
    if (value != _nonInheritedData->RareData->Position.Overlay)
    {
      _nonInheritedData.Access().RareData.Access().Position.Overlay = value;
    }
  }

  inline void ComputedStyleProperties::SetPaintOrder(css::computed::PaintOrder value) noexcept
  {
    if (value != css::computed::PaintOrder::FromRaw(_rareInheritedData->PaintOrder))
    {
      _rareInheritedData.Access().PaintOrder = value.ToRaw();
    }
  }

  inline void ComputedStyleProperties::SetPerspective(css::computed::Perspective value) noexcept
  {
    if (value != _nonInheritedData->RareData->Perspective)
    {
      _nonInheritedData.Access().RareData.Access().Perspective = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetPerspectiveOrigin(css::computed::PerspectiveOrigin value) noexcept
  {
    if (value != _nonInheritedData->RareData->PerspectiveOrigin)
    {
      _nonInheritedData.Access().RareData.Access().PerspectiveOrigin = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetPointerEvents(css::computed::PointerEvents value) noexcept
  {
    if (value != static_cast<css::computed::PointerEvents>(_inheritedFlags.PointerEvents))
    {
      _inheritedFlags.PointerEvents = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetPosition(css::computed::PositionType value) noexcept
  {
    if (value != _nonInheritedData->RareData->Position.Position)
    {
      _nonInheritedData.Access().RareData.Access().Position.Position = value;
    }
  }

  inline void ComputedStyleProperties::SetPositionAnchor(css::computed::PositionAnchor value) noexcept
  {
    if (value != _nonInheritedData->RareData->AnchorPosition.PositionAnchor)
    {
      _nonInheritedData.Access().RareData.Access().AnchorPosition.PositionAnchor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetPositionArea(css::computed::PositionArea value) noexcept
  {
    if (value != _nonInheritedData->RareData->AnchorPosition.PositionArea)
    {
      _nonInheritedData.Access().RareData.Access().AnchorPosition.PositionArea = value;
    }
  }

  inline void
    ComputedStyleProperties::SetPositionTryFallbacks(css::computed::PositionTryFallbacks value) noexcept
  {
    if (value != _nonInheritedData->RareData->AnchorPosition.PositionTryFallbacks)
    {
      _nonInheritedData.Access().RareData.Access().AnchorPosition.PositionTryFallbacks = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetPositionTryOrder(css::computed::PositionTryOrder value) noexcept
  {
    if (value != _nonInheritedData->RareData->AnchorPosition.PositionTryOrder)
    {
      _nonInheritedData.Access().RareData.Access().AnchorPosition.PositionTryOrder = value;
    }
  }

  inline void ComputedStyleProperties::SetPositionVisibility(css::computed::PositionVisibility value) noexcept
  {
    if (value != _nonInheritedData->RareData->AnchorPosition.PositionVisibility)
    {
      _nonInheritedData.Access().RareData.Access().AnchorPosition.PositionVisibility = value;
    }
  }

  inline void ComputedStyleProperties::SetPrintColorAdjust(css::computed::PrintColorAdjust value) noexcept
  {
    if (value != _rareInheritedData->ColorAdjust.PrintColorAdjust)
    {
      _rareInheritedData.Access().ColorAdjust.PrintColorAdjust = value;
    }
  }

  inline void ComputedStyleProperties::SetQuotes(css::computed::Quotes value) noexcept
  {
    if (value != _rareInheritedData->Content.Quotes)
    {
      _rareInheritedData.Access().Content.Quotes = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetR(css::computed::SVGRadius value) noexcept
  {
    if (value != _svgData->LayoutData->R)
    {
      _svgData.Access().LayoutData.Access().R = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetResize(css::computed::Resize value) noexcept
  {
    if (value != static_cast<css::computed::Resize>(_nonInheritedData->MiscData->Resize))
    {
      _nonInheritedData.Access().MiscData.Access().Resize = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetRotate(css::computed::Rotate value) noexcept
  {
    if (value != _nonInheritedData->RareData->Rotate)
    {
      _nonInheritedData.Access().RareData.Access().Rotate = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetRowGap(css::computed::GapGutter value) noexcept
  {
    if (value != _nonInheritedData->RareData->Gaps.RowGap)
    {
      _nonInheritedData.Access().RareData.Access().Gaps.RowGap = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetRubyAlign(css::computed::RubyAlign value) noexcept
  {
    if (value != _rareInheritedData->Ruby.RubyAlign)
    {
      _rareInheritedData.Access().Ruby.RubyAlign = value;
    }
  }

  inline void ComputedStyleProperties::SetRubyOverhang(css::computed::RubyOverhang value) noexcept
  {
    if (value != _rareInheritedData->Ruby.RubyOverhang)
    {
      _rareInheritedData.Access().Ruby.RubyOverhang = value;
    }
  }

  inline void ComputedStyleProperties::SetRx(css::computed::SVGRadiusComponent value) noexcept
  {
    if (value != _svgData->LayoutData->Rx)
    {
      _svgData.Access().LayoutData.Access().Rx = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetRy(css::computed::SVGRadiusComponent value) noexcept
  {
    if (value != _svgData->LayoutData->Ry)
    {
      _svgData.Access().LayoutData.Access().Ry = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetScale(css::computed::Scale value) noexcept
  {
    if (value != _nonInheritedData->RareData->Scale)
    {
      _nonInheritedData.Access().RareData.Access().Scale = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetScrollBehavior(css::computed::ScrollBehavior value) noexcept
  {
    if (value != _nonInheritedData->RareData->Overflow.ScrollBehavior)
    {
      _nonInheritedData.Access().RareData.Access().Overflow.ScrollBehavior = value;
    }
  }

  inline void ComputedStyleProperties::SetScrollSnapAlign(css::computed::ScrollSnapAlign value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollSnap.ScrollSnapAlign)
    {
      _nonInheritedData.Access().RareData.Access().ScrollSnap.ScrollSnapAlign = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetScrollSnapStop(css::computed::ScrollSnapStop value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollSnap.ScrollSnapStop)
    {
      _nonInheritedData.Access().RareData.Access().ScrollSnap.ScrollSnapStop = value;
    }
  }

  inline void ComputedStyleProperties::SetScrollSnapType(css::computed::ScrollSnapType value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollSnap.ScrollSnapType)
    {
      _nonInheritedData.Access().RareData.Access().ScrollSnap.ScrollSnapType = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetScrollTimelineAxes(css::computed::ProgressTimelineAxes value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollTimelineAxes)
    {
      _nonInheritedData.Access().RareData.Access().ScrollTimelineAxes = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetScrollTimelineNames(css::computed::ProgressTimelineNames value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollTimelineNames)
    {
      _nonInheritedData.Access().RareData.Access().ScrollTimelineNames = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetScrollbarColor(css::computed::ScrollbarColor value) noexcept
  {
    if (value != _rareInheritedData->Scrollbars.ScrollbarColor)
    {
      _rareInheritedData.Access().Scrollbars.ScrollbarColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetScrollbarGutter(css::computed::ScrollbarGutter value) noexcept
  {
    if (value != _nonInheritedData->RareData->Overflow.ScrollbarGutter)
    {
      _nonInheritedData.Access().RareData.Access().Overflow.ScrollbarGutter = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetScrollbarWidth(css::computed::ScrollbarWidth value) noexcept
  {
    if (value != _nonInheritedData->RareData->Scrollbars.ScrollbarWidth)
    {
      _nonInheritedData.Access().RareData.Access().Scrollbars.ScrollbarWidth = value;
    }
  }

  inline void
    ComputedStyleProperties::SetShapeImageThreshold(css::computed::ShapeImageThreshold value) noexcept
  {
    if (value != _nonInheritedData->RareData->Shapes.ShapeImageThreshold)
    {
      _nonInheritedData.Access().RareData.Access().Shapes.ShapeImageThreshold = value;
    }
  }

  inline void ComputedStyleProperties::SetShapeMargin(css::computed::ShapeMargin value) noexcept
  {
    if (value != _nonInheritedData->RareData->Shapes.ShapeMargin)
    {
      _nonInheritedData.Access().RareData.Access().Shapes.ShapeMargin = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetShapeOutside(css::computed::ShapeOutside value) noexcept
  {
    if (value != _nonInheritedData->RareData->Shapes.ShapeOutside)
    {
      _nonInheritedData.Access().RareData.Access().Shapes.ShapeOutside = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetShapeRendering(css::computed::ShapeRendering value) noexcept
  {
    if (value != static_cast<css::computed::ShapeRendering>(_svgData->InheritedFlags.ShapeRendering))
    {
      _svgData.Access().InheritedFlags.ShapeRendering = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetSpeakAs(css::computed::SpeakAs value) noexcept
  {
    if (value != _rareInheritedData->Speech.SpeakAs)
    {
      _rareInheritedData.Access().Speech.SpeakAs = value;
    }
  }

  inline void ComputedStyleProperties::SetStopColor(css::computed::Color value) noexcept
  {
    if (value != _svgData->StopData->StopColor)
    {
      _svgData.Access().StopData.Access().StopColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetStopOpacity(css::computed::Opacity value) noexcept
  {
    if (value != _svgData->StopData->StopOpacity)
    {
      _svgData.Access().StopData.Access().StopOpacity = value;
    }
  }

  inline void ComputedStyleProperties::SetStroke(css::computed::SVGPaint value) noexcept
  {
    if (value != _svgData->StrokeData->Stroke)
    {
      _svgData.Access().StrokeData.Access().Stroke = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetStrokeColor(css::computed::Color value) noexcept
  {
    if (value != _rareInheritedData->StrokeColor)
    {
      _rareInheritedData.Access().StrokeColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetStrokeColor(bool value) noexcept
  {
    if (value != _rareInheritedData->HasExplicitlySetStrokeColor)
    {
      _rareInheritedData.Access().HasExplicitlySetStrokeColor = value;
    }
  }

  inline void ComputedStyleProperties::SetStrokeDashArray(css::computed::StrokeDasharray value) noexcept
  {
    if (value != _svgData->StrokeData->StrokeDashArray)
    {
      _svgData.Access().StrokeData.Access().StrokeDashArray = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetStrokeDashOffset(css::computed::StrokeDashoffset value) noexcept
  {
    if (value != _svgData->StrokeData->StrokeDashOffset)
    {
      _svgData.Access().StrokeData.Access().StrokeDashOffset = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetCapStyle(LineCap value) noexcept
  {
    if (value != static_cast<LineCap>(_rareInheritedData->CapStyle))
    {
      _rareInheritedData.Access().CapStyle = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetJoinStyle(LineJoin value) noexcept
  {
    if (value != static_cast<LineJoin>(_rareInheritedData->JoinStyle))
    {
      _rareInheritedData.Access().JoinStyle = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetStrokeMiterLimit(css::computed::StrokeMiterlimit value) noexcept
  {
    if (value != _rareInheritedData->StrokeMiterLimit)
    {
      _rareInheritedData.Access().StrokeMiterLimit = value;
    }
  }

  inline void ComputedStyleProperties::SetStrokeOpacity(css::computed::Opacity value) noexcept
  {
    if (value != _svgData->StrokeData->StrokeOpacity)
    {
      _svgData.Access().StrokeData.Access().StrokeOpacity = value;
    }
  }

  inline void ComputedStyleProperties::SetStrokeWidth(css::computed::StrokeWidth value) noexcept
  {
    if (value != _rareInheritedData->StrokeWidth)
    {
      _rareInheritedData.Access().StrokeWidth = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetStrokeWidth(bool value) noexcept
  {
    if (value != _rareInheritedData->HasExplicitlySetStrokeWidth)
    {
      _rareInheritedData.Access().HasExplicitlySetStrokeWidth = value;
    }
  }

  inline void ComputedStyleProperties::SetTabSize(css::computed::TabSize value) noexcept
  {
    if (value != _rareInheritedData->TabSize)
    {
      _rareInheritedData.Access().TabSize = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTableLayout(css::computed::TableLayout value) noexcept
  {
    if (value != _nonInheritedData->RareData->Tables.TableLayout)
    {
      _nonInheritedData.Access().RareData.Access().Tables.TableLayout = value;
    }
  }

  inline void ComputedStyleProperties::SetTextAlign(css::computed::TextAlign value) noexcept
  {
    if (value != static_cast<css::computed::TextAlign>(_inheritedFlags.TextAlign))
    {
      _inheritedFlags.TextAlign = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetTextAlignLast(css::computed::TextAlignLast value) noexcept
  {
    if (value != static_cast<css::computed::TextAlignLast>(_rareInheritedData->TextAlignLast))
    {
      _rareInheritedData.Access().TextAlignLast = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetTextAnchor(css::computed::TextAnchor value) noexcept
  {
    if (value != static_cast<css::computed::TextAnchor>(_svgData->InheritedFlags.TextAnchor))
    {
      _svgData.Access().InheritedFlags.TextAnchor = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetTextBoxEdge(css::computed::TextBoxEdge value) noexcept
  {
    if (value != _rareInheritedData->TextBoxEdge)
    {
      _rareInheritedData.Access().TextBoxEdge = value;
    }
  }

  inline void ComputedStyleProperties::SetTextBoxTrim(css::computed::TextBoxTrim value) noexcept
  {
    if (value != _nonInheritedData->RareData->Inline.TextBoxTrim)
    {
      _nonInheritedData.Access().RareData.Access().Inline.TextBoxTrim = value;
    }
  }

  inline void ComputedStyleProperties::SetTextCombine(css::computed::TextCombineUpright value) noexcept
  {
    if (value != static_cast<css::computed::TextCombineUpright>(_rareInheritedData->TextCombine))
    {
      _rareInheritedData.Access().TextCombine = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetTextDecorationColor(css::computed::Color value) noexcept
  {
    if (value != _nonInheritedData->RareData->TextDecorationColor)
    {
      _nonInheritedData.Access().RareData.Access().TextDecorationColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTextDecorationLine(css::computed::TextDecorationLine value) noexcept
  {
    if (value != css::computed::TextDecorationLine::FromRaw(_nonInheritedFlags.TextDecorationLine))
    {
      _nonInheritedFlags.TextDecorationLine = value.ToRaw();
    }
  }

  inline void
    ComputedStyleProperties::SetTextDecorationSkipInk(css::computed::TextDecorationSkipInk value) noexcept
  {
    if (value != static_cast<css::computed::TextDecorationSkipInk>(_rareInheritedData->TextDecorationSkipInk))
    {
      _rareInheritedData.Access().TextDecorationSkipInk = ToUnderlying(value);
    }
  }

  inline void
    ComputedStyleProperties::SetTextDecorationStyle(css::computed::TextDecorationStyle value) noexcept
  {
    if (value
        != static_cast<css::computed::TextDecorationStyle>(_nonInheritedData->RareData->TextDecorationStyle))
    {
      _nonInheritedData.Access().RareData.Access().TextDecorationStyle = ToUnderlying(value);
    }
  }

  inline void
    ComputedStyleProperties::SetTextDecorationThickness(css::computed::TextDecorationThickness value) noexcept
  {
    if (value != _nonInheritedData->RareData->TextDecorationThickness)
    {
      _nonInheritedData.Access().RareData.Access().TextDecorationThickness = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTextEmphasisColor(css::computed::Color value) noexcept
  {
    if (value != _rareInheritedData->TextEmphasisColor)
    {
      _rareInheritedData.Access().TextEmphasisColor = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetTextEmphasisPosition(css::computed::TextEmphasisPosition value) noexcept
  {
    if (value != css::computed::TextEmphasisPosition::FromRaw(_rareInheritedData->TextEmphasisPosition))
    {
      _rareInheritedData.Access().TextEmphasisPosition = value.ToRaw();
    }
  }

  inline void ComputedStyleProperties::SetTextEmphasisStyle(css::computed::TextEmphasisStyle value) noexcept
  {
    if (value != _rareInheritedData->TextEmphasisStyle)
    {
      _rareInheritedData.Access().TextEmphasisStyle = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTextGroupAlign(css::computed::TextGroupAlign value) noexcept
  {
    if (value != static_cast<css::computed::TextGroupAlign>(_nonInheritedData->RareData->TextGroupAlign))
    {
      _nonInheritedData.Access().RareData.Access().TextGroupAlign = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetTextIndent(css::computed::TextIndent value) noexcept
  {
    if (value != _rareInheritedData->TextIndent)
    {
      _rareInheritedData.Access().TextIndent = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTextJustify(css::computed::TextJustify value) noexcept
  {
    if (value != static_cast<css::computed::TextJustify>(_rareInheritedData->TextJustify))
    {
      _rareInheritedData.Access().TextJustify = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetTextOverflow(css::computed::TextOverflow value) noexcept
  {
    if (value != _nonInheritedData->RareData->Overflow.TextOverflow)
    {
      _nonInheritedData.Access().RareData.Access().Overflow.TextOverflow = value;
    }
  }

  inline void ComputedStyleProperties::SetTextShadow(css::computed::TextShadow value) noexcept
  {
    if (value != _rareInheritedData->TextShadow)
    {
      _rareInheritedData.Access().TextShadow = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTextTransform(css::computed::TextTransform value) noexcept
  {
    if (value != css::computed::TextTransform::FromRaw(_inheritedFlags.TextTransform))
    {
      _inheritedFlags.TextTransform = value.ToRaw();
    }
  }

  inline void
    ComputedStyleProperties::SetTextUnderlineOffset(css::computed::TextUnderlineOffset value) noexcept
  {
    if (value != _rareInheritedData->TextUnderlineOffset)
    {
      _rareInheritedData.Access().TextUnderlineOffset = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetTextUnderlinePosition(css::computed::TextUnderlinePosition value) noexcept
  {
    if (value != css::computed::TextUnderlinePosition::FromRaw(_rareInheritedData->TextUnderlinePosition))
    {
      _rareInheritedData.Access().TextUnderlinePosition = value.ToRaw();
    }
  }

  inline void ComputedStyleProperties::SetTextWrapMode(css::computed::TextWrapMode value) noexcept
  {
    if (value != static_cast<css::computed::TextWrapMode>(_inheritedFlags.TextWrapMode))
    {
      _inheritedFlags.TextWrapMode = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetTextWrapStyle(css::computed::TextWrapStyle value) noexcept
  {
    if (value != static_cast<css::computed::TextWrapStyle>(_inheritedFlags.TextWrapStyle))
    {
      _inheritedFlags.TextWrapStyle = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetTimelineScope(css::computed::NameScope value) noexcept
  {
    if (value != _nonInheritedData->RareData->TimelineScope)
    {
      _nonInheritedData.Access().RareData.Access().TimelineScope = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTouchAction(css::computed::TouchAction value) noexcept
  {
    if (value != _nonInheritedData->RareData->TouchAction)
    {
      _nonInheritedData.Access().RareData.Access().TouchAction = value;
    }
  }

  inline void ComputedStyleProperties::SetTransform(css::computed::Transform value) noexcept
  {
    if (value != _nonInheritedData->MiscData->Transform->Transform)
    {
      _nonInheritedData.Access().MiscData.Access().Transform.Access().Transform = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTransformBox(css::computed::TransformBox value) noexcept
  {
    if (value
        != static_cast<css::computed::TransformBox>(_nonInheritedData->MiscData->Transform->TransformBox))
    {
      _nonInheritedData.Access().MiscData.Access().Transform.Access().TransformBox = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetTransformOrigin(css::computed::TransformOrigin value) noexcept
  {
    if (value != _nonInheritedData->MiscData->Transform->Origin)
    {
      _nonInheritedData.Access().MiscData.Access().Transform.Access().Origin = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTransformStyle3D(css::computed::TransformStyle value) noexcept
  {
    if (value != static_cast<css::computed::TransformStyle>(_nonInheritedData->RareData->TransformStyle3D))
    {
      _nonInheritedData.Access().RareData.Access().TransformStyle3D = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetTranslate(css::computed::Translate value) noexcept
  {
    if (value != _nonInheritedData->RareData->Translate)
    {
      _nonInheritedData.Access().RareData.Access().Translate = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetUnicodeBidi(css::computed::UnicodeBidi value) noexcept
  {
    if (value != static_cast<css::computed::UnicodeBidi>(_nonInheritedFlags.UnicodeBidi))
    {
      _nonInheritedFlags.UnicodeBidi = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetUserSelect(css::computed::UserSelect value) noexcept
  {
    if (value != static_cast<css::computed::UserSelect>(_rareInheritedData->UserSelect))
    {
      _rareInheritedData.Access().UserSelect = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetVectorEffect(css::computed::VectorEffect value) noexcept
  {
    if (value != static_cast<css::computed::VectorEffect>(_svgData->NonInheritedFlags.VectorEffect))
    {
      _svgData.Access().NonInheritedFlags.VectorEffect = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetVerticalAlign(css::computed::VerticalAlign value) noexcept
  {
    if (value != _nonInheritedData->RareData->Inline.VerticalAlign)
    {
      _nonInheritedData.Access().RareData.Access().Inline.VerticalAlign = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetViewTimelineAxes(css::computed::ProgressTimelineAxes value) noexcept
  {
    if (value != _nonInheritedData->RareData->ViewTimelineAxes)
    {
      _nonInheritedData.Access().RareData.Access().ViewTimelineAxes = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetViewTimelineInsets(css::computed::ViewTimelineInset value) noexcept
  {
    if (value != _nonInheritedData->RareData->ViewTimelineInsets)
    {
      _nonInheritedData.Access().RareData.Access().ViewTimelineInsets = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetViewTimelineNames(css::computed::ProgressTimelineNames value) noexcept
  {
    if (value != _nonInheritedData->RareData->ViewTimelineNames)
    {
      _nonInheritedData.Access().RareData.Access().ViewTimelineNames = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetVisibility(css::computed::Visibility value) noexcept
  {
    if (value != static_cast<css::computed::Visibility>(_inheritedFlags.Visibility))
    {
      _inheritedFlags.Visibility = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetWhiteSpaceCollapse(css::computed::WhiteSpaceCollapse value) noexcept
  {
    if (value != static_cast<css::computed::WhiteSpaceCollapse>(_inheritedFlags.WhiteSpaceCollapse))
    {
      _inheritedFlags.WhiteSpaceCollapse = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetWidows(css::computed::Widows value) noexcept
  {
    if (value != _rareInheritedData->Break.Widows)
    {
      _rareInheritedData.Access().Break.Widows = value;
    }
  }

  inline void ComputedStyleProperties::SetWillChange(css::computed::WillChange value) noexcept
  {
    if (value != _nonInheritedData->RareData->WillChange.WillChange)
    {
      _nonInheritedData.Access().RareData.Access().WillChange.WillChange = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetWordBreak(css::computed::WordBreak value) noexcept
  {
    if (value != static_cast<css::computed::WordBreak>(_rareInheritedData->WordBreak))
    {
      _rareInheritedData.Access().WordBreak = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetX(css::computed::SVGCoordinateComponent value) noexcept
  {
    if (value != _svgData->LayoutData->X)
    {
      _svgData.Access().LayoutData.Access().X = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetY(css::computed::SVGCoordinateComponent value) noexcept
  {
    if (value != _svgData->LayoutData->Y)
    {
      _svgData.Access().LayoutData.Access().Y = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetSpecifiedZIndex(css::computed::ZIndex value) noexcept
  {
    if (value != _nonInheritedData->RareData->CSS2.SpecifiedZIndex)
    {
      _nonInheritedData.Access().RareData.Access().CSS2.SpecifiedZIndex = value;
    }
  }

  inline void
    ComputedStyleProperties::SetTextDecorationLineInEffect(css::computed::TextDecorationLine value) noexcept
  {
    if (value != css::computed::TextDecorationLine::FromRaw(_inheritedFlags.TextDecorationLineInEffect))
    {
      _inheritedFlags.TextDecorationLineInEffect = value.ToRaw();
    }
  }

  inline void ComputedStyleProperties::SetTextSecurity(css::computed::TextSecurity value) noexcept
  {
    if (value != static_cast<css::computed::TextSecurity>(_rareInheritedData->TextSecurity))
    {
      _rareInheritedData.Access().TextSecurity = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetUserDrag(css::computed::UserDrag value) noexcept
  {
    if (value != static_cast<css::computed::UserDrag>(_nonInheritedData->MiscData->UserDrag))
    {
      _nonInheritedData.Access().MiscData.Access().UserDrag = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetUserModify(css::computed::UserModify value) noexcept
  {
    if (value != static_cast<css::computed::UserModify>(_rareInheritedData->UserModify))
    {
      _rareInheritedData.Access().UserModify = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderBottomColor(css::computed::Color value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderBottom.Color)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderBottom.Color = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetBorderBottomLeftRadius(css::computed::BorderRadiusValue value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderRadii.BottomLeft())
    {
      _nonInheritedData.Access().SurroundData.Access().BorderRadii.SetBottomLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetBorderBottomLeftRadius(bool value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->HasExplicitlySetBorderBottomLeftRadius)
    {
      _nonInheritedData.Access().SurroundData.Access().HasExplicitlySetBorderBottomLeftRadius = value;
    }
  }

  inline void
    ComputedStyleProperties::SetBorderBottomRightRadius(css::computed::BorderRadiusValue value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderRadii.BottomRight())
    {
      _nonInheritedData.Access().SurroundData.Access().BorderRadii.SetBottomRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetBorderBottomRightRadius(bool value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->HasExplicitlySetBorderBottomRightRadius)
    {
      _nonInheritedData.Access().SurroundData.Access().HasExplicitlySetBorderBottomRightRadius = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderBottomStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != static_cast<css::computed::BorderStyle>(_nonInheritedData->SurroundData->BorderBottom.Style))
    {
      _nonInheritedData.Access().SurroundData.Access().BorderBottom.Style = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderBottomWidth(css::computed::LineWidth value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderBottom.Width)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderBottom.Width = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderLeftColor(css::computed::Color value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderLeft.Color)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderLeft.Color = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderLeftStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != static_cast<css::computed::BorderStyle>(_nonInheritedData->SurroundData->BorderLeft.Style))
    {
      _nonInheritedData.Access().SurroundData.Access().BorderLeft.Style = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderLeftWidth(css::computed::LineWidth value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderLeft.Width)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderLeft.Width = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderRightColor(css::computed::Color value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderRight.Color)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderRight.Color = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderRightStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != static_cast<css::computed::BorderStyle>(_nonInheritedData->SurroundData->BorderRight.Style))
    {
      _nonInheritedData.Access().SurroundData.Access().BorderRight.Style = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderRightWidth(css::computed::LineWidth value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderRight.Width)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderRight.Width = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderTopColor(css::computed::Color value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderTop.Color)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderTop.Color = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderTopLeftRadius(css::computed::BorderRadiusValue value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderRadii.TopLeft())
    {
      _nonInheritedData.Access().SurroundData.Access().BorderRadii.SetTopLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetBorderTopLeftRadius(bool value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->HasExplicitlySetBorderTopLeftRadius)
    {
      _nonInheritedData.Access().SurroundData.Access().HasExplicitlySetBorderTopLeftRadius = value;
    }
  }

  inline void
    ComputedStyleProperties::SetBorderTopRightRadius(css::computed::BorderRadiusValue value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderRadii.TopRight())
    {
      _nonInheritedData.Access().SurroundData.Access().BorderRadii.SetTopRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetBorderTopRightRadius(bool value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->HasExplicitlySetBorderTopRightRadius)
    {
      _nonInheritedData.Access().SurroundData.Access().HasExplicitlySetBorderTopRightRadius = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderTopStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != static_cast<css::computed::BorderStyle>(_nonInheritedData->SurroundData->BorderTop.Style))
    {
      _nonInheritedData.Access().SurroundData.Access().BorderTop.Style = ToUnderlying(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderTopWidth(css::computed::LineWidth value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->BorderTop.Width)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderTop.Width = value;
    }
  }

  inline void ComputedStyleProperties::SetBottom(css::computed::InsetEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->Position.Inset->Bottom())
    {
      _nonInheritedData.Access().RareData.Access().Position.Inset->SetBottom(krys::move(value));
    }
  }

  inline void
    ComputedStyleProperties::SetContainIntrinsicHeight(css::computed::ContainIntrinsicSize value) noexcept
  {
    if (value != _nonInheritedData->RareData->Sizing.ContainIntrinsicHeight)
    {
      _nonInheritedData.Access().RareData.Access().Sizing.ContainIntrinsicHeight = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetContainIntrinsicWidth(css::computed::ContainIntrinsicSize value) noexcept
  {
    if (value != _nonInheritedData->RareData->Sizing.ContainIntrinsicWidth)
    {
      _nonInheritedData.Access().RareData.Access().Sizing.ContainIntrinsicWidth = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetCornerBottomLeftShape(css::computed::CornerShapeValue value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->CornerShapes.BottomLeft())
    {
      _nonInheritedData.Access().SurroundData.Access().CornerShapes.SetBottomLeft(krys::move(value));
    }
  }

  inline void
    ComputedStyleProperties::SetCornerBottomRightShape(css::computed::CornerShapeValue value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->CornerShapes.BottomRight())
    {
      _nonInheritedData.Access().SurroundData.Access().CornerShapes.SetBottomRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetCornerTopLeftShape(css::computed::CornerShapeValue value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->CornerShapes.TopLeft())
    {
      _nonInheritedData.Access().SurroundData.Access().CornerShapes.SetTopLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetCornerTopRightShape(css::computed::CornerShapeValue value) noexcept
  {
    if (value != _nonInheritedData->SurroundData->CornerShapes.TopRight())
    {
      _nonInheritedData.Access().SurroundData.Access().CornerShapes.SetTopRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetHeight(css::computed::PreferredSize value) noexcept
  {
    if (value != _nonInheritedData->RareData->Sizing.Height)
    {
      _nonInheritedData.Access().RareData.Access().Sizing.Height = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetLeft(css::computed::InsetEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->Position.Inset->Left())
    {
      _nonInheritedData.Access().RareData.Access().Position.Inset->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMarginBottom(css::computed::MarginEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->Box.Margin->Bottom())
    {
      _nonInheritedData.Access().RareData.Access().Box.Margin->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMarginLeft(css::computed::MarginEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->Box.Margin->Left())
    {
      _nonInheritedData.Access().RareData.Access().Box.Margin->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMarginRight(css::computed::MarginEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->Box.Margin->Right())
    {
      _nonInheritedData.Access().RareData.Access().Box.Margin->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMarginTop(css::computed::MarginEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->Box.Margin->Top())
    {
      _nonInheritedData.Access().RareData.Access().Box.Margin->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMaxHeight(css::computed::MaximumSize value) noexcept
  {
    if (value != _nonInheritedData->RareData->Sizing.MaxHeight)
    {
      _nonInheritedData.Access().RareData.Access().Sizing.MaxHeight = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaxWidth(css::computed::MaximumSize value) noexcept
  {
    if (value != _nonInheritedData->RareData->Sizing.MaxWidth)
    {
      _nonInheritedData.Access().RareData.Access().Sizing.MaxWidth = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMinHeight(css::computed::MinimumSize value) noexcept
  {
    if (value != _nonInheritedData->RareData->Sizing.MinHeight)
    {
      _nonInheritedData.Access().RareData.Access().Sizing.MinHeight = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMinWidth(css::computed::MinimumSize value) noexcept
  {
    if (value != _nonInheritedData->RareData->Sizing.MinWidth)
    {
      _nonInheritedData.Access().RareData.Access().Sizing.MinWidth = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOverflowX(css::computed::Overflow value) noexcept
  {
    if (value != _nonInheritedData->RareData->Overflow.OverflowX)
    {
      _nonInheritedData.Access().RareData.Access().Overflow.OverflowX = value;
    }
  }

  inline void ComputedStyleProperties::SetOverflowY(css::computed::Overflow value) noexcept
  {
    if (value != _nonInheritedData->RareData->Overflow.OverflowY)
    {
      _nonInheritedData.Access().RareData.Access().Overflow.OverflowY = value;
    }
  }

  inline void ComputedStyleProperties::SetOverscrollBehaviorX(web::OverscrollBehavior value) noexcept
  {
    if (value != _nonInheritedData->RareData->Overscroll.OverscrollBehaviorX)
    {
      _nonInheritedData.Access().RareData.Access().Overscroll.OverscrollBehaviorX = value;
    }
  }

  inline void ComputedStyleProperties::SetOverscrollBehaviorY(web::OverscrollBehavior value) noexcept
  {
    if (value != _nonInheritedData->RareData->Overscroll.OverscrollBehaviorY)
    {
      _nonInheritedData.Access().RareData.Access().Overscroll.OverscrollBehaviorY = value;
    }
  }

  inline void ComputedStyleProperties::SetPaddingBottom(css::computed::PaddingEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->Box.Padding->Bottom())
    {
      _nonInheritedData.Access().RareData.Access().Box.Padding->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetPaddingLeft(css::computed::PaddingEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->Box.Padding->Left())
    {
      _nonInheritedData.Access().RareData.Access().Box.Padding->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetPaddingRight(css::computed::PaddingEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->Box.Padding->Right())
    {
      _nonInheritedData.Access().RareData.Access().Box.Padding->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetPaddingTop(css::computed::PaddingEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->Box.Padding->Top())
    {
      _nonInheritedData.Access().RareData.Access().Box.Padding->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetRight(css::computed::InsetEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->Position.Inset->Right())
    {
      _nonInheritedData.Access().RareData.Access().Position.Inset->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollMarginBottom(css::computed::ScrollMarginEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollSnap.ScrollMargin->Bottom())
    {
      _nonInheritedData.Access().RareData.Access().ScrollSnap.ScrollMargin->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollMarginLeft(css::computed::ScrollMarginEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollSnap.ScrollMargin->Left())
    {
      _nonInheritedData.Access().RareData.Access().ScrollSnap.ScrollMargin->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollMarginRight(css::computed::ScrollMarginEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollSnap.ScrollMargin->Right())
    {
      _nonInheritedData.Access().RareData.Access().ScrollSnap.ScrollMargin->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollMarginTop(css::computed::ScrollMarginEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollSnap.ScrollMargin->Top())
    {
      _nonInheritedData.Access().RareData.Access().ScrollSnap.ScrollMargin->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollPaddingBottom(css::computed::ScrollPaddingEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollSnap.ScrollPadding->Bottom())
    {
      _nonInheritedData.Access().RareData.Access().ScrollSnap.ScrollPadding->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollPaddingLeft(css::computed::ScrollPaddingEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollSnap.ScrollPadding->Left())
    {
      _nonInheritedData.Access().RareData.Access().ScrollSnap.ScrollPadding->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollPaddingRight(css::computed::ScrollPaddingEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollSnap.ScrollPadding->Right())
    {
      _nonInheritedData.Access().RareData.Access().ScrollSnap.ScrollPadding->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollPaddingTop(css::computed::ScrollPaddingEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->ScrollSnap.ScrollPadding->Top())
    {
      _nonInheritedData.Access().RareData.Access().ScrollSnap.ScrollPadding->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetTop(css::computed::InsetEdge value) noexcept
  {
    if (value != _nonInheritedData->RareData->Position.Inset->Top())
    {
      _nonInheritedData.Access().RareData.Access().Position.Inset->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetWidth(css::computed::PreferredSize value) noexcept
  {
    if (value != _nonInheritedData->RareData->Sizing.Width)
    {
      _nonInheritedData.Access().RareData.Access().Sizing.Width = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetLogicalWidth(css::computed::PreferredSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetWidth(krys::move(value));
    }
    else
    {
      SetHeight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetLogicalHeight(css::computed::PreferredSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetHeight(krys::move(value));
    }
    else
    {
      SetWidth(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetBorderWidthStart(css::computed::LineWidth value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetBorderLeftWidth(krys::move(value));
      }
      else
      {
        SetBorderRightWidth(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetBorderTopWidth(krys::move(value));
      }
      else
      {
        SetBorderBottomWidth(krys::move(value));
      }
    }
  }

  inline void ComputedStyleProperties::SetBorderWidthEnd(css::computed::LineWidth value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetBorderRightWidth(krys::move(value));
      }
      else
      {
        SetBorderLeftWidth(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetBorderBottomWidth(krys::move(value));
      }
      else
      {
        SetBorderTopWidth(krys::move(value));
      }
    }
  }

  inline void ComputedStyleProperties::SetBorderWidthBefore(css::computed::LineWidth value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetBorderLeftWidth(krys::move(value));
      case FlowDirection::RightToLeft: return SetBorderRightWidth(krys::move(value));
      case FlowDirection::TopToBottom: return SetBorderTopWidth(krys::move(value));
      case FlowDirection::BottomToTop: return SetBorderBottomWidth(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetBorderWidthAfter(css::computed::LineWidth value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetBorderRightWidth(krys::move(value));
      case FlowDirection::RightToLeft: return SetBorderLeftWidth(krys::move(value));
      case FlowDirection::TopToBottom: return SetBorderBottomWidth(krys::move(value));
      case FlowDirection::BottomToTop: return SetBorderTopWidth(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetBorderWidthLogicalLeft(css::computed::LineWidth value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetBorderLeftWidth(krys::move(value));
    }
    else
    {
      SetBorderTopWidth(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetBorderWidthLogicalRight(css::computed::LineWidth value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetBorderRightWidth(krys::move(value));
    }
    else
    {
      SetBorderBottomWidth(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetInsetStart(css::computed::InsetEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetLeft(krys::move(value));
      }
      else
      {
        SetRight(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetTop(krys::move(value));
      }
      else
      {
        SetBottom(krys::move(value));
      }
    }
  }

  inline void ComputedStyleProperties::SetInsetEnd(css::computed::InsetEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetRight(krys::move(value));
      }
      else
      {
        SetLeft(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetBottom(krys::move(value));
      }
      else
      {
        SetTop(krys::move(value));
      }
    }
  }

  inline void ComputedStyleProperties::SetInsetBefore(css::computed::InsetEdge value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetLeft(krys::move(value));
      case FlowDirection::RightToLeft: return SetRight(krys::move(value));
      case FlowDirection::TopToBottom: return SetTop(krys::move(value));
      case FlowDirection::BottomToTop: return SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetInsetAfter(css::computed::InsetEdge value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetRight(krys::move(value));
      case FlowDirection::RightToLeft: return SetLeft(krys::move(value));
      case FlowDirection::TopToBottom: return SetBottom(krys::move(value));
      case FlowDirection::BottomToTop: return SetTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetInsetLogicalLeft(css::computed::InsetEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetLeft(krys::move(value));
    }
    else
    {
      SetTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetInsetLogicalRight(css::computed::InsetEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetRight(krys::move(value));
    }
    else
    {
      SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMarginStart(css::computed::MarginEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetMarginLeft(krys::move(value));
      }
      else
      {
        SetMarginRight(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetMarginTop(krys::move(value));
      }
      else
      {
        SetMarginBottom(krys::move(value));
      }
    }
  }

  inline void ComputedStyleProperties::SetMarginEnd(css::computed::MarginEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetMarginRight(krys::move(value));
      }
      else
      {
        SetMarginLeft(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetMarginBottom(krys::move(value));
      }
      else
      {
        SetMarginTop(krys::move(value));
      }
    }
  }

  inline void ComputedStyleProperties::SetMarginBefore(css::computed::MarginEdge value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetMarginLeft(krys::move(value));
      case FlowDirection::RightToLeft: return SetMarginRight(krys::move(value));
      case FlowDirection::TopToBottom: return SetMarginTop(krys::move(value));
      case FlowDirection::BottomToTop: return SetMarginBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMarginAfter(css::computed::MarginEdge value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetMarginRight(krys::move(value));
      case FlowDirection::RightToLeft: return SetMarginLeft(krys::move(value));
      case FlowDirection::TopToBottom: return SetMarginBottom(krys::move(value));
      case FlowDirection::BottomToTop: return SetMarginTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMarginLogicalLeft(css::computed::MarginEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetMarginLeft(krys::move(value));
    }
    else
    {
      SetMarginTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMarginLogicalRight(css::computed::MarginEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetMarginRight(krys::move(value));
    }
    else
    {
      SetMarginBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetLogicalMaxWidth(css::computed::MaximumSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetMaxWidth(krys::move(value));
    }
    else
    {
      SetMaxHeight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetLogicalMaxHeight(css::computed::MaximumSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetMaxHeight(krys::move(value));
    }
    else
    {
      SetMaxWidth(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetLogicalMinWidth(css::computed::MinimumSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetMinWidth(krys::move(value));
    }
    else
    {
      SetMinHeight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetLogicalMinHeight(css::computed::MinimumSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetMinHeight(krys::move(value));
    }
    else
    {
      SetMinWidth(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetPaddingStart(css::computed::PaddingEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetPaddingLeft(krys::move(value));
      }
      else
      {
        SetPaddingRight(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetPaddingTop(krys::move(value));
      }
      else
      {
        SetPaddingBottom(krys::move(value));
      }
    }
  }

  inline void ComputedStyleProperties::SetPaddingEnd(css::computed::PaddingEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetPaddingRight(krys::move(value));
      }
      else
      {
        SetPaddingLeft(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetPaddingBottom(krys::move(value));
      }
      else
      {
        SetPaddingTop(krys::move(value));
      }
    }
  }

  inline void ComputedStyleProperties::SetPaddingBefore(css::computed::PaddingEdge value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetPaddingLeft(krys::move(value));
      case FlowDirection::RightToLeft: return SetPaddingRight(krys::move(value));
      case FlowDirection::TopToBottom: return SetPaddingTop(krys::move(value));
      case FlowDirection::BottomToTop: return SetPaddingBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetPaddingAfter(css::computed::PaddingEdge value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetPaddingRight(krys::move(value));
      case FlowDirection::RightToLeft: return SetPaddingLeft(krys::move(value));
      case FlowDirection::TopToBottom: return SetPaddingBottom(krys::move(value));
      case FlowDirection::BottomToTop: return SetPaddingTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetPaddingLogicalLeft(css::computed::PaddingEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetPaddingLeft(krys::move(value));
    }
    else
    {
      SetPaddingTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetPaddingLogicalRight(css::computed::PaddingEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetPaddingRight(krys::move(value));
    }
    else
    {
      SetPaddingBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetLogicalContainIntrinsicWidth(
    css::computed::ContainIntrinsicSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetContainIntrinsicWidth(krys::move(value));
    }
    else
    {
      SetContainIntrinsicHeight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetLogicalContainIntrinsicHeight(
    css::computed::ContainIntrinsicSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetContainIntrinsicHeight(krys::move(value));
    }
    else
    {
      SetContainIntrinsicWidth(krys::move(value));
    }
  }
}
