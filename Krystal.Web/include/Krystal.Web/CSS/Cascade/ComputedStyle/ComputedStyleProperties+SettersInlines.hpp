#pragma once

#ifndef KRYS_COMPUTED_STYLE_PROPERTIES_SETTERS_INLINES_INCLUDE_TRAP
  #error "Please do not include this file anywhere except from ComputedStyle+SettersInlines.hpp."
#endif

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleProperties+SettersCustomInlines.hpp"

namespace krys::web::css
{
  inline void ComputedStyleProperties::SetColorScheme(css::computed::ColorScheme value) noexcept
  {
    if (value != ColorAdjustInheritedData().ColorScheme)
    {
      MutableColorAdjustInheritedData().ColorScheme = value;
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetColorScheme(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetColorScheme)
    {
      _nonInheritedData.Access().HasExplicitlySetColorScheme = value;
    }
  }

  inline void ComputedStyleProperties::SetMathDepth(css::computed::MathDepth value) noexcept
  {
    if (value != MathMLInheritedData().MathDepth)
    {
      MutableMathMLInheritedData().MathDepth = value;
    }
  }

  inline void ComputedStyleProperties::SetRubyPosition(css::computed::RubyPosition value) noexcept
  {
    if (value != RubyInheritedData().RubyPosition)
    {
      MutableRubyInheritedData().RubyPosition = value;
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetWritingMode(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetWritingMode)
    {
      _nonInheritedData.Access().HasExplicitlySetWritingMode = value;
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetDirection(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetDirection)
    {
      _nonInheritedData.Access().HasExplicitlySetDirection = value;
    }
  }

  inline void ComputedStyleProperties::SetLetterSpacing(css::computed::LetterSpacing value) noexcept
  {
    if (value != FontsInheritedData().FontData->LetterSpacing)
    {
      MutableFontsInheritedData().FontData.Access().LetterSpacing = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetWordSpacing(css::computed::WordSpacing value) noexcept
  {
    if (value != FontsInheritedData().FontData->WordSpacing)
    {
      MutableFontsInheritedData().FontData.Access().WordSpacing = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetAccentColor(css::computed::AccentColor value) noexcept
  {
    if (value != UIInheritedData().AccentColor)
    {
      MutableUIInheritedData().AccentColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetAlignContent(css::computed::AlignContent value) noexcept
  {
    if (value != AlignNonInheritedData().AlignContent)
    {
      MutableAlignNonInheritedData().AlignContent = value;
    }
  }

  inline void ComputedStyleProperties::SetAlignItems(css::computed::AlignItems value) noexcept
  {
    if (value != AlignNonInheritedData().AlignItems)
    {
      MutableAlignNonInheritedData().AlignItems = value;
    }
  }

  inline void ComputedStyleProperties::SetAlignSelf(css::computed::AlignSelf value) noexcept
  {
    if (value != AlignNonInheritedData().AlignSelf)
    {
      MutableAlignNonInheritedData().AlignSelf = value;
    }
  }

  inline void ComputedStyleProperties::SetAlignmentBaseline(css::computed::AlignmentBaseline value) noexcept
  {
    if (value != InlineNonInheritedData().AlignmentBaseline)
    {
      MutableInlineNonInheritedData().AlignmentBaseline = value;
    }
  }

  inline void ComputedStyleProperties::SetAnchorNames(css::computed::AnchorName value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().AnchorNames)
    {
      MutableAnchorPositionNonInheritedData().AnchorNames = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetAnchorScope(css::computed::NameScope value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().AnchorScope)
    {
      MutableAnchorPositionNonInheritedData().AnchorScope = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetAspectRatio(css::computed::AspectRatio value) noexcept
  {
    if (value != SizingNonInheritedData().AspectRatio)
    {
      MutableSizingNonInheritedData().AspectRatio = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBackdropFilter(css::computed::Filter value) noexcept
  {
    if (value != FilterEffectsNonInheritedData().BackdropFilter)
    {
      MutableFilterEffectsNonInheritedData().BackdropFilter = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBackfaceVisibility(css::computed::BackfaceVisibility value) noexcept
  {
    if (value != TransformsNonInheritedData().BackfaceVisibility)
    {
      MutableTransformsNonInheritedData().BackfaceVisibility = value;
    }
  }

  inline void ComputedStyleProperties::SetBackgroundColor(css::computed::Color value) noexcept
  {
    if (value != BackgroundsNonInheritedData().BackgroundColor)
    {
      MutableBackgroundsNonInheritedData().BackgroundColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBaselineShift(css::computed::BaselineShift value) noexcept
  {
    if (value != InlineNonInheritedData().BaselineShift)
    {
      MutableInlineNonInheritedData().BaselineShift = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBlockEllipsis(css::computed::BlockEllipsis value) noexcept
  {
    if (value != OverflowInheritedData().BlockEllipsis)
    {
      MutableOverflowInheritedData().BlockEllipsis = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBlockStepAlign(css::computed::BlockStepAlign value) noexcept
  {
    if (value != RhythmNonInheritedData().BlockStepAlign)
    {
      MutableRhythmNonInheritedData().BlockStepAlign = value;
    }
  }

  inline void ComputedStyleProperties::SetBlockStepInsert(css::computed::BlockStepInsert value) noexcept
  {
    if (value != RhythmNonInheritedData().BlockStepInsert)
    {
      MutableRhythmNonInheritedData().BlockStepInsert = value;
    }
  }

  inline void ComputedStyleProperties::SetBlockStepRound(css::computed::BlockStepRound value) noexcept
  {
    if (value != RhythmNonInheritedData().BlockStepRound)
    {
      MutableRhythmNonInheritedData().BlockStepRound = value;
    }
  }

  inline void ComputedStyleProperties::SetBlockStepSize(css::computed::BlockStepSize value) noexcept
  {
    if (value != RhythmNonInheritedData().BlockStepSize)
    {
      MutableRhythmNonInheritedData().BlockStepSize = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderCollapse(css::computed::BorderCollapse value) noexcept
  {
    if (value != TablesInheritedData().BorderCollapse)
    {
      MutableTablesInheritedData().BorderCollapse = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderImageOutset(css::computed::BorderImageOutset value) noexcept
  {
    if (value != BordersNonInheritedData().BorderImage.Outset)
    {
      MutableBordersNonInheritedData().BorderImage.Outset = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderImageRepeat(css::computed::BorderImageRepeat value) noexcept
  {
    if (value != BordersNonInheritedData().BorderImage.Repeat)
    {
      MutableBordersNonInheritedData().BorderImage.Repeat = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderImageSlice(css::computed::BorderImageSlice value) noexcept
  {
    if (value != BordersNonInheritedData().BorderImage.Slice)
    {
      MutableBordersNonInheritedData().BorderImage.Slice = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderImageSource(css::computed::BorderImageSource value) noexcept
  {
    if (value != BordersNonInheritedData().BorderImage.Source)
    {
      MutableBordersNonInheritedData().BorderImage.Source = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderImageWidth(css::computed::BorderImageWidth value) noexcept
  {
    if (value != BordersNonInheritedData().BorderImage.Width)
    {
      MutableBordersNonInheritedData().BorderImage.Width = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderSpacing(css::computed::BorderSpacing value) noexcept
  {
    if (value != TablesInheritedData().BorderSpacing)
    {
      MutableTablesInheritedData().BorderSpacing = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBoxDecorationBreak(css::computed::BoxDecorationBreak value) noexcept
  {
    if (value != BreakNonInheritedData().BoxDecorationBreak)
    {
      MutableBreakNonInheritedData().BoxDecorationBreak = value;
    }
  }

  inline void ComputedStyleProperties::SetBoxShadow(css::computed::BoxShadow value) noexcept
  {
    if (value != BordersNonInheritedData().BoxShadow)
    {
      MutableBordersNonInheritedData().BoxShadow = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBoxSizing(css::computed::BoxSizing value) noexcept
  {
    if (value != SizingNonInheritedData().BoxSizing)
    {
      MutableSizingNonInheritedData().BoxSizing = value;
    }
  }

  inline void ComputedStyleProperties::SetBreakAfter(css::computed::BreakBetween value) noexcept
  {
    if (value != BreakNonInheritedData().BreakAfter)
    {
      MutableBreakNonInheritedData().BreakAfter = value;
    }
  }

  inline void ComputedStyleProperties::SetBreakBefore(css::computed::BreakBetween value) noexcept
  {
    if (value != BreakNonInheritedData().BreakBefore)
    {
      MutableBreakNonInheritedData().BreakBefore = value;
    }
  }

  inline void ComputedStyleProperties::SetBreakInside(css::computed::BreakInside value) noexcept
  {
    if (value != BreakNonInheritedData().BreakInside)
    {
      MutableBreakNonInheritedData().BreakInside = value;
    }
  }

  inline void ComputedStyleProperties::SetCaptionSide(css::computed::CaptionSide value) noexcept
  {
    if (value != TablesInheritedData().CaptionSide)
    {
      MutableTablesInheritedData().CaptionSide = value;
    }
  }

  inline void ComputedStyleProperties::SetCaretColor(css::computed::CaretColor value) noexcept
  {
    if (value != UIInheritedData().CaretColor)
    {
      MutableUIInheritedData().CaretColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetClear(css::computed::Clear value) noexcept
  {
    if (value != CSS2NonInheritedData().Clear)
    {
      MutableCSS2NonInheritedData().Clear = value;
    }
  }

  inline void ComputedStyleProperties::SetClip(css::computed::Clip value) noexcept
  {
    if (value != MaskingNonInheritedData().Clip)
    {
      MutableMaskingNonInheritedData().Clip = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetClipPath(css::computed::ClipPath value) noexcept
  {
    if (value != MaskingNonInheritedData().ClipPath)
    {
      MutableMaskingNonInheritedData().ClipPath = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetClipRule(css::computed::ClipRule value) noexcept
  {
    if (value != MaskingInheritedData().ClipRule)
    {
      MutableMaskingInheritedData().ClipRule = value;
    }
  }

  inline void ComputedStyleProperties::SetColor(Colour value) noexcept
  {
    if (value != _color)
    {
      _color = krys::move(value);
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
    if (value != SVGInheritedData().ColorInterpolation)
    {
      MutableSVGInheritedData().ColorInterpolation = value;
    }
  }

  inline void
    ComputedStyleProperties::SetColorInterpolationFilters(css::computed::ColorInterpolation value) noexcept
  {
    if (value != FilterEffectsInheritedData().ColorInterpolationFilters)
    {
      MutableFilterEffectsInheritedData().ColorInterpolationFilters = value;
    }
  }

  inline void ComputedStyleProperties::SetColumnCount(css::computed::ColumnCount value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnCount)
    {
      MutableMulticolNonInheritedData().ColumnCount = value;
    }
  }

  inline void ComputedStyleProperties::SetColumnFill(css::computed::ColumnFill value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnFill)
    {
      MutableMulticolNonInheritedData().ColumnFill = value;
    }
  }

  inline void ComputedStyleProperties::SetColumnGap(css::computed::GapGutter value) noexcept
  {
    if (value != GapsNonInheritedData().ColumnGap)
    {
      MutableGapsNonInheritedData().ColumnGap = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetColumnRuleColor(css::computed::Color value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnRuleColor)
    {
      MutableMulticolNonInheritedData().ColumnRuleColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetColumnRuleStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnRuleStyle)
    {
      MutableMulticolNonInheritedData().ColumnRuleStyle = value;
    }
  }

  inline void ComputedStyleProperties::SetColumnRuleWidth(css::computed::LineWidth value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnRuleWidth)
    {
      MutableMulticolNonInheritedData().ColumnRuleWidth = value;
    }
  }

  inline void ComputedStyleProperties::SetColumnSpan(css::computed::ColumnSpan value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnSpan)
    {
      MutableMulticolNonInheritedData().ColumnSpan = value;
    }
  }

  inline void ComputedStyleProperties::SetColumnWidth(css::computed::ColumnWidth value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnWidth)
    {
      MutableMulticolNonInheritedData().ColumnWidth = value;
    }
  }

  inline void ComputedStyleProperties::SetContain(css::computed::Contain value) noexcept
  {
    if (value != ContainNonInheritedData().Contain)
    {
      MutableContainNonInheritedData().Contain = value;
    }
  }

  inline void ComputedStyleProperties::SetContainerNames(css::computed::ContainerName value) noexcept
  {
    if (value != ContainNonInheritedData().ContainerNames)
    {
      MutableContainNonInheritedData().ContainerNames = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetContainerType(css::computed::ContainerType value) noexcept
  {
    if (value != ContainNonInheritedData().ContainerType)
    {
      MutableContainNonInheritedData().ContainerType = value;
    }
  }

  inline void ComputedStyleProperties::SetCounterIncrement(css::computed::CounterIncrement value) noexcept
  {
    if (value != ListsNonInheritedData().Counters.Increment)
    {
      MutableListsNonInheritedData().Counters.Increment = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetCounterReset(css::computed::CounterReset value) noexcept
  {
    if (value != ListsNonInheritedData().Counters.Reset)
    {
      MutableListsNonInheritedData().Counters.Reset = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetCounterSet(css::computed::CounterSet value) noexcept
  {
    if (value != ListsNonInheritedData().Counters.Set)
    {
      MutableListsNonInheritedData().Counters.Set = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetContent(css::computed::Content value) noexcept
  {
    if (value != ContentNonInheritedData().Content)
    {
      MutableContentNonInheritedData().Content = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetContentVisibility(css::computed::ContentVisibility value) noexcept
  {
    if (value != ContainNonInheritedData().ContentVisibility)
    {
      MutableContainNonInheritedData().ContentVisibility = value;
    }
  }

  inline void ComputedStyleProperties::SetOverflowContinue(css::computed::OverflowContinue value) noexcept
  {
    if (value != OverflowNonInheritedData().OverflowContinue)
    {
      MutableOverflowNonInheritedData().OverflowContinue = value;
    }
  }

  inline void ComputedStyleProperties::SetCx(css::computed::SVGCenterCoordinateComponent value) noexcept
  {
    if (value != SVGNonInheritedData().Cx)
    {
      MutableSVGNonInheritedData().Cx = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetCy(css::computed::SVGCenterCoordinateComponent value) noexcept
  {
    if (value != SVGNonInheritedData().Cy)
    {
      MutableSVGNonInheritedData().Cy = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetD(css::computed::SVGPathData value) noexcept
  {
    if (value != SVGNonInheritedData().D)
    {
      MutableSVGNonInheritedData().D = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetDominantBaseline(css::computed::DominantBaseline value) noexcept
  {
    if (value != InlineInheritedData().DominantBaseline)
    {
      MutableInlineInheritedData().DominantBaseline = value;
    }
  }

  inline void ComputedStyleProperties::SetDynamicRangeLimit(css::computed::DynamicRangeLimit value) noexcept
  {
    if (value != ColorHDRInheritedData().DynamicRangeLimit)
    {
      MutableColorHDRInheritedData().DynamicRangeLimit = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetEmptyCells(css::computed::EmptyCells value) noexcept
  {
    if (value != TablesInheritedData().EmptyCells)
    {
      MutableTablesInheritedData().EmptyCells = value;
    }
  }

  inline void ComputedStyleProperties::SetFieldSizing(css::computed::FieldSizing value) noexcept
  {
    if (value != FormsNonInheritedData().FieldSizing)
    {
      MutableFormsNonInheritedData().FieldSizing = value;
    }
  }

  inline void ComputedStyleProperties::SetFill(css::computed::SVGPaint value) noexcept
  {
    if (value != FillStrokeInheritedData().Fill)
    {
      MutableFillStrokeInheritedData().Fill = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetFillOpacity(css::computed::Opacity value) noexcept
  {
    if (value != FillStrokeInheritedData().FillOpacity)
    {
      MutableFillStrokeInheritedData().FillOpacity = value;
    }
  }

  inline void ComputedStyleProperties::SetFillRule(css::computed::FillRule value) noexcept
  {
    if (value != FillStrokeInheritedData().FillRule)
    {
      MutableFillStrokeInheritedData().FillRule = value;
    }
  }

  inline void ComputedStyleProperties::SetFilter(css::computed::Filter value) noexcept
  {
    if (value != FilterEffectsNonInheritedData().Filter)
    {
      MutableFilterEffectsNonInheritedData().Filter = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetFitTolerance(css::computed::FitTolerance value) noexcept
  {
    if (value != GridNonInheritedData().FitTolerance)
    {
      MutableGridNonInheritedData().FitTolerance = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetFlexBasis(css::computed::FlexBasis value) noexcept
  {
    if (value != FlexboxNonInheritedData().FlexBasis)
    {
      MutableFlexboxNonInheritedData().FlexBasis = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetFlexDirection(css::computed::FlexDirection value) noexcept
  {
    if (value != FlexboxNonInheritedData().FlexDirection)
    {
      MutableFlexboxNonInheritedData().FlexDirection = value;
    }
  }

  inline void ComputedStyleProperties::SetFlexGrow(css::computed::FlexGrow value) noexcept
  {
    if (value != FlexboxNonInheritedData().FlexGrow)
    {
      MutableFlexboxNonInheritedData().FlexGrow = value;
    }
  }

  inline void ComputedStyleProperties::SetFlexShrink(css::computed::FlexShrink value) noexcept
  {
    if (value != FlexboxNonInheritedData().FlexShrink)
    {
      MutableFlexboxNonInheritedData().FlexShrink = value;
    }
  }

  inline void ComputedStyleProperties::SetFlexWrap(css::computed::FlexWrap value) noexcept
  {
    if (value != FlexboxNonInheritedData().FlexWrap)
    {
      MutableFlexboxNonInheritedData().FlexWrap = value;
    }
  }

  inline void ComputedStyleProperties::SetFloating(css::computed::Float value) noexcept
  {
    if (value != CSS2NonInheritedData().Floating)
    {
      MutableCSS2NonInheritedData().Floating = value;
    }
  }

  inline void ComputedStyleProperties::SetFloodColor(css::computed::Color value) noexcept
  {
    if (value != FilterEffectsNonInheritedData().FloodColor)
    {
      MutableFilterEffectsNonInheritedData().FloodColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetFloodOpacity(css::computed::Opacity value) noexcept
  {
    if (value != FilterEffectsNonInheritedData().FloodOpacity)
    {
      MutableFilterEffectsNonInheritedData().FloodOpacity = value;
    }
  }

  inline void ComputedStyleProperties::SetGridAutoColumns(css::computed::GridTrackSizes value) noexcept
  {
    if (value != GridNonInheritedData().GridAutoColumns)
    {
      MutableGridNonInheritedData().GridAutoColumns = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridAutoFlow(css::computed::GridAutoFlow value) noexcept
  {
    if (value != GridNonInheritedData().GridAutoFlow)
    {
      MutableGridNonInheritedData().GridAutoFlow = value;
    }
  }

  inline void ComputedStyleProperties::SetGridAutoRows(css::computed::GridTrackSizes value) noexcept
  {
    if (value != GridNonInheritedData().GridAutoRows)
    {
      MutableGridNonInheritedData().GridAutoRows = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridItemColumnEnd(css::computed::GridPosition value) noexcept
  {
    if (value != GridNonInheritedData().GridItemColumnEnd)
    {
      MutableGridNonInheritedData().GridItemColumnEnd = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridItemColumnStart(css::computed::GridPosition value) noexcept
  {
    if (value != GridNonInheritedData().GridItemColumnStart)
    {
      MutableGridNonInheritedData().GridItemColumnStart = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridItemRowEnd(css::computed::GridPosition value) noexcept
  {
    if (value != GridNonInheritedData().GridItemRowEnd)
    {
      MutableGridNonInheritedData().GridItemRowEnd = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridItemRowStart(css::computed::GridPosition value) noexcept
  {
    if (value != GridNonInheritedData().GridItemRowStart)
    {
      MutableGridNonInheritedData().GridItemRowStart = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridTemplateAreas(css::computed::GridTemplateAreas value) noexcept
  {
    if (value != GridNonInheritedData().GridTemplateAreas)
    {
      MutableGridNonInheritedData().GridTemplateAreas = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridTemplateColumns(css::computed::GridTemplateList value) noexcept
  {
    if (value != GridNonInheritedData().GridTemplateColumns)
    {
      MutableGridNonInheritedData().GridTemplateColumns = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetGridTemplateRows(css::computed::GridTemplateList value) noexcept
  {
    if (value != GridNonInheritedData().GridTemplateRows)
    {
      MutableGridNonInheritedData().GridTemplateRows = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetHangingPunctuation(css::computed::HangingPunctuation value) noexcept
  {
    if (value != TextInheritedData().HangingPunctuation)
    {
      MutableTextInheritedData().HangingPunctuation = value;
    }
  }

  inline void ComputedStyleProperties::SetHyphenateCharacter(css::computed::HyphenateCharacter value) noexcept
  {
    if (value != TextInheritedData().HyphenateCharacter)
    {
      MutableTextInheritedData().HyphenateCharacter = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetHyphenateLimitChars(css::computed::HyphenateLimitChars value) noexcept
  {
    if (value != TextInheritedData().HyphenateLimitChars)
    {
      MutableTextInheritedData().HyphenateLimitChars = value;
    }
  }

  inline void
    ComputedStyleProperties::SetHyphenateLimitLines(css::computed::HyphenateLimitLines value) noexcept
  {
    if (value != TextInheritedData().HyphenateLimitLines)
    {
      MutableTextInheritedData().HyphenateLimitLines = value;
    }
  }

  inline void ComputedStyleProperties::SetHyphens(css::computed::Hyphens value) noexcept
  {
    if (value != TextInheritedData().Hyphens)
    {
      MutableTextInheritedData().Hyphens = value;
    }
  }

  inline void ComputedStyleProperties::SetImageOrientation(css::computed::ImageOrientation value) noexcept
  {
    if (value != ImagesInheritedData().ImageOrientation)
    {
      MutableImagesInheritedData().ImageOrientation = value;
    }
  }

  inline void ComputedStyleProperties::SetImageRendering(css::computed::ImageRendering value) noexcept
  {
    if (value != ImagesInheritedData().ImageRendering)
    {
      MutableImagesInheritedData().ImageRendering = value;
    }
  }

  inline void ComputedStyleProperties::SetInitialLetter(css::computed::InitialLetter value) noexcept
  {
    if (value != InlineNonInheritedData().InitialLetter)
    {
      MutableInlineNonInheritedData().InitialLetter = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetInputSecurity(css::computed::InputSecurity value) noexcept
  {
    if (value != FormsNonInheritedData().InputSecurity)
    {
      MutableFormsNonInheritedData().InputSecurity = value;
    }
  }

  inline void ComputedStyleProperties::SetIsolation(css::computed::Isolation value) noexcept
  {
    if (value != CompositingNonInheritedData().Isolation)
    {
      MutableCompositingNonInheritedData().Isolation = value;
    }
  }

  inline void ComputedStyleProperties::SetJustifyContent(css::computed::JustifyContent value) noexcept
  {
    if (value != AlignNonInheritedData().JustifyContent)
    {
      MutableAlignNonInheritedData().JustifyContent = value;
    }
  }

  inline void ComputedStyleProperties::SetJustifyItems(css::computed::JustifyItems value) noexcept
  {
    if (value != AlignNonInheritedData().JustifyItems)
    {
      MutableAlignNonInheritedData().JustifyItems = value;
    }
  }

  inline void ComputedStyleProperties::SetJustifySelf(css::computed::JustifySelf value) noexcept
  {
    if (value != AlignNonInheritedData().JustifySelf)
    {
      MutableAlignNonInheritedData().JustifySelf = value;
    }
  }

  inline void ComputedStyleProperties::SetLightingColor(css::computed::Color value) noexcept
  {
    if (value != FilterEffectsNonInheritedData().LightingColor)
    {
      MutableFilterEffectsNonInheritedData().LightingColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetLineBreak(css::computed::LineBreak value) noexcept
  {
    if (value != TextInheritedData().LineBreak)
    {
      MutableTextInheritedData().LineBreak = value;
    }
  }

  inline void ComputedStyleProperties::SetLineFitEdge(css::computed::LineFitEdge value) noexcept
  {
    if (value != InlineInheritedData().LineFitEdge)
    {
      MutableInlineInheritedData().LineFitEdge = value;
    }
  }

  inline void ComputedStyleProperties::SetLineHeight(css::computed::LineHeight value) noexcept
  {
    if (value != InlineInheritedData().LineHeight)
    {
      MutableInlineInheritedData().LineHeight = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetListStyleImage(css::computed::ImageOrNone value) noexcept
  {
    if (value != ListsInheritedData().ListStyleImage)
    {
      MutableListsInheritedData().ListStyleImage = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetListStylePosition(css::computed::ListStylePosition value) noexcept
  {
    if (value != ListsInheritedData().ListStylePosition)
    {
      MutableListsInheritedData().ListStylePosition = value;
    }
  }

  inline void ComputedStyleProperties::SetListStyleType(css::computed::ListStyleType value) noexcept
  {
    if (value != ListsInheritedData().ListStyleType)
    {
      MutableListsInheritedData().ListStyleType = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMarginTrim(css::computed::MarginTrim value) noexcept
  {
    if (value != BoxNonInheritedData().MarginTrim)
    {
      MutableBoxNonInheritedData().MarginTrim = value;
    }
  }

  inline void ComputedStyleProperties::SetMarkerEnd(css::computed::SVGMarkerResource value) noexcept
  {
    if (value != SVGInheritedData().MarkerEnd)
    {
      MutableSVGInheritedData().MarkerEnd = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMarkerMid(css::computed::SVGMarkerResource value) noexcept
  {
    if (value != SVGInheritedData().MarkerMid)
    {
      MutableSVGInheritedData().MarkerMid = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMarkerStart(css::computed::SVGMarkerResource value) noexcept
  {
    if (value != SVGInheritedData().MarkerStart)
    {
      MutableSVGInheritedData().MarkerStart = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaskBorderOutset(css::computed::MaskBorderOutset value) noexcept
  {
    if (value != MaskingNonInheritedData().MaskBorder.Outset)
    {
      MutableMaskingNonInheritedData().MaskBorder.Outset = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaskBorderRepeat(css::computed::MaskBorderRepeat value) noexcept
  {
    if (value != MaskingNonInheritedData().MaskBorder.Repeat)
    {
      MutableMaskingNonInheritedData().MaskBorder.Repeat = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaskBorderSlice(css::computed::MaskBorderSlice value) noexcept
  {
    if (value != MaskingNonInheritedData().MaskBorder.Slice)
    {
      MutableMaskingNonInheritedData().MaskBorder.Slice = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaskBorderSource(css::computed::MaskBorderSource value) noexcept
  {
    if (value != MaskingNonInheritedData().MaskBorder.Source)
    {
      MutableMaskingNonInheritedData().MaskBorder.Source = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaskBorderWidth(css::computed::MaskBorderWidth value) noexcept
  {
    if (value != MaskingNonInheritedData().MaskBorder.Width)
    {
      MutableMaskingNonInheritedData().MaskBorder.Width = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaskType(css::computed::MaskType value) noexcept
  {
    if (value != MaskingNonInheritedData().MaskType)
    {
      MutableMaskingNonInheritedData().MaskType = value;
    }
  }

  inline void ComputedStyleProperties::SetMathShift(css::computed::MathShift value) noexcept
  {
    if (value != MathMLInheritedData().MathShift)
    {
      MutableMathMLInheritedData().MathShift = value;
    }
  }

  inline void ComputedStyleProperties::SetMathStyle(css::computed::MathStyle value) noexcept
  {
    if (value != MathMLInheritedData().MathStyle)
    {
      MutableMathMLInheritedData().MathStyle = value;
    }
  }

  inline void ComputedStyleProperties::SetMaxLines(css::computed::MaxLines value) noexcept
  {
    if (value != OverflowNonInheritedData().MaxLines)
    {
      MutableOverflowNonInheritedData().MaxLines = value;
    }
  }

  inline void ComputedStyleProperties::SetObjectFit(css::computed::ObjectFit value) noexcept
  {
    if (value != ImagesNonInheritedData().ObjectFit)
    {
      MutableImagesNonInheritedData().ObjectFit = value;
    }
  }

  inline void ComputedStyleProperties::SetObjectPosition(css::computed::ObjectPosition value) noexcept
  {
    if (value != ImagesNonInheritedData().ObjectPosition)
    {
      MutableImagesNonInheritedData().ObjectPosition = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOffsetAnchor(css::computed::OffsetAnchor value) noexcept
  {
    if (value != MotionNonInheritedData().OffsetAnchor)
    {
      MutableMotionNonInheritedData().OffsetAnchor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOffsetDistance(css::computed::OffsetDistance value) noexcept
  {
    if (value != MotionNonInheritedData().OffsetDistance)
    {
      MutableMotionNonInheritedData().OffsetDistance = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOffsetPath(css::computed::OffsetPath value) noexcept
  {
    if (value != MotionNonInheritedData().OffsetPath)
    {
      MutableMotionNonInheritedData().OffsetPath = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOffsetPosition(css::computed::OffsetPosition value) noexcept
  {
    if (value != MotionNonInheritedData().OffsetPosition)
    {
      MutableMotionNonInheritedData().OffsetPosition = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOffsetRotate(css::computed::OffsetRotate value) noexcept
  {
    if (value != MotionNonInheritedData().OffsetRotate)
    {
      MutableMotionNonInheritedData().OffsetRotate = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOpacity(css::computed::Opacity value) noexcept
  {
    if (value != ColorNonInheritedData().Opacity)
    {
      MutableColorNonInheritedData().Opacity = value;
    }
  }

  inline void ComputedStyleProperties::SetOrder(css::computed::Order value) noexcept
  {
    if (value != DisplayNonInheritedData().Order)
    {
      MutableDisplayNonInheritedData().Order = value;
    }
  }

  inline void ComputedStyleProperties::SetOrphans(css::computed::Orphans value) noexcept
  {
    if (value != BreakInheritedData().Orphans)
    {
      MutableBreakInheritedData().Orphans = value;
    }
  }

  inline void ComputedStyleProperties::SetOutlineColor(css::computed::Color value) noexcept
  {
    if (value != UINonInheritedData().OutlineColor)
    {
      MutableUINonInheritedData().OutlineColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOutlineOffset(css::computed::Length<> value) noexcept
  {
    if (value != UINonInheritedData().OutlineOffset)
    {
      MutableUINonInheritedData().OutlineOffset = value;
    }
  }

  inline void ComputedStyleProperties::SetOutlineStyle(css::computed::OutlineStyle value) noexcept
  {
    if (value != UINonInheritedData().OutlineStyle)
    {
      MutableUINonInheritedData().OutlineStyle = value;
    }
  }

  inline void ComputedStyleProperties::SetOutlineWidth(css::computed::LineWidth value) noexcept
  {
    if (value != UINonInheritedData().OutlineWidth)
    {
      MutableUINonInheritedData().OutlineWidth = value;
    }
  }

  inline void ComputedStyleProperties::SetOverflowAnchor(css::computed::OverflowAnchor value) noexcept
  {
    if (value != ScrollAnchoringNonInheritedData().OverflowAnchor)
    {
      MutableScrollAnchoringNonInheritedData().OverflowAnchor = value;
    }
  }

  inline void ComputedStyleProperties::SetOverflowWrap(css::computed::OverflowWrap value) noexcept
  {
    if (value != TextInheritedData().OverflowWrap)
    {
      MutableTextInheritedData().OverflowWrap = value;
    }
  }

  inline void ComputedStyleProperties::SetOverlay(css::computed::Overlay value) noexcept
  {
    if (value != PositionNonInheritedData().Overlay)
    {
      MutablePositionNonInheritedData().Overlay = value;
    }
  }

  inline void ComputedStyleProperties::SetPaintOrder(css::computed::PaintOrder value) noexcept
  {
    if (value != SVGInheritedData().PaintOrder)
    {
      MutableSVGInheritedData().PaintOrder = value;
    }
  }

  inline void ComputedStyleProperties::SetPerspective(css::computed::Perspective value) noexcept
  {
    if (value != TransformsNonInheritedData().Perspective)
    {
      MutableTransformsNonInheritedData().Perspective = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetPerspectiveOrigin(css::computed::PerspectiveOrigin value) noexcept
  {
    if (value != TransformsNonInheritedData().PerspectiveOrigin)
    {
      MutableTransformsNonInheritedData().PerspectiveOrigin = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetPointerEvents(css::computed::PointerEvents value) noexcept
  {
    if (value != UIInheritedData().PointerEvents)
    {
      MutableUIInheritedData().PointerEvents = value;
    }
  }

  inline void ComputedStyleProperties::SetPosition(css::computed::PositionType value) noexcept
  {
    if (value != PositionNonInheritedData().Position)
    {
      MutablePositionNonInheritedData().Position = value;
    }
  }

  inline void ComputedStyleProperties::SetPositionAnchor(css::computed::PositionAnchor value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().PositionAnchor)
    {
      MutableAnchorPositionNonInheritedData().PositionAnchor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetPositionArea(css::computed::PositionArea value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().PositionArea)
    {
      MutableAnchorPositionNonInheritedData().PositionArea = value;
    }
  }

  inline void
    ComputedStyleProperties::SetPositionTryFallbacks(css::computed::PositionTryFallbacks value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().PositionTryFallbacks)
    {
      MutableAnchorPositionNonInheritedData().PositionTryFallbacks = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetPositionTryOrder(css::computed::PositionTryOrder value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().PositionTryOrder)
    {
      MutableAnchorPositionNonInheritedData().PositionTryOrder = value;
    }
  }

  inline void ComputedStyleProperties::SetPositionVisibility(css::computed::PositionVisibility value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().PositionVisibility)
    {
      MutableAnchorPositionNonInheritedData().PositionVisibility = value;
    }
  }

  inline void ComputedStyleProperties::SetPrintColorAdjust(css::computed::PrintColorAdjust value) noexcept
  {
    if (value != ColorAdjustInheritedData().PrintColorAdjust)
    {
      MutableColorAdjustInheritedData().PrintColorAdjust = value;
    }
  }

  inline void ComputedStyleProperties::SetQuotes(css::computed::Quotes value) noexcept
  {
    if (value != ContentInheritedData().Quotes)
    {
      MutableContentInheritedData().Quotes = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetR(css::computed::SVGRadius value) noexcept
  {
    if (value != SVGNonInheritedData().R)
    {
      MutableSVGNonInheritedData().R = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetResize(css::computed::Resize value) noexcept
  {
    if (value != UINonInheritedData().Resize)
    {
      MutableUINonInheritedData().Resize = value;
    }
  }

  inline void ComputedStyleProperties::SetRotate(css::computed::Rotate value) noexcept
  {
    if (value != TransformsNonInheritedData().Rotate)
    {
      MutableTransformsNonInheritedData().Rotate = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetRowGap(css::computed::GapGutter value) noexcept
  {
    if (value != GapsNonInheritedData().RowGap)
    {
      MutableGapsNonInheritedData().RowGap = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetRubyAlign(css::computed::RubyAlign value) noexcept
  {
    if (value != RubyInheritedData().RubyAlign)
    {
      MutableRubyInheritedData().RubyAlign = value;
    }
  }

  inline void ComputedStyleProperties::SetRubyOverhang(css::computed::RubyOverhang value) noexcept
  {
    if (value != RubyInheritedData().RubyOverhang)
    {
      MutableRubyInheritedData().RubyOverhang = value;
    }
  }

  inline void ComputedStyleProperties::SetRx(css::computed::SVGRadiusComponent value) noexcept
  {
    if (value != SVGNonInheritedData().Rx)
    {
      MutableSVGNonInheritedData().Rx = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetRy(css::computed::SVGRadiusComponent value) noexcept
  {
    if (value != SVGNonInheritedData().Ry)
    {
      MutableSVGNonInheritedData().Ry = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetScale(css::computed::Scale value) noexcept
  {
    if (value != TransformsNonInheritedData().Scale)
    {
      MutableTransformsNonInheritedData().Scale = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetScrollBehavior(css::computed::ScrollBehavior value) noexcept
  {
    if (value != OverflowNonInheritedData().ScrollBehavior)
    {
      MutableOverflowNonInheritedData().ScrollBehavior = value;
    }
  }

  inline void ComputedStyleProperties::SetScrollSnapAlign(css::computed::ScrollSnapAlign value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollSnapAlign)
    {
      MutableScrollSnapNonInheritedData().ScrollSnapAlign = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetScrollSnapStop(css::computed::ScrollSnapStop value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollSnapStop)
    {
      MutableScrollSnapNonInheritedData().ScrollSnapStop = value;
    }
  }

  inline void ComputedStyleProperties::SetScrollSnapType(css::computed::ScrollSnapType value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollSnapType)
    {
      MutableScrollSnapNonInheritedData().ScrollSnapType = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetScrollTimelineAxes(css::computed::ProgressTimelineAxes value) noexcept
  {
    if (value != ScrollAnimationsNonInheritedData().ScrollTimelineAxes)
    {
      MutableScrollAnimationsNonInheritedData().ScrollTimelineAxes = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetScrollTimelineNames(css::computed::ProgressTimelineNames value) noexcept
  {
    if (value != ScrollAnimationsNonInheritedData().ScrollTimelineNames)
    {
      MutableScrollAnimationsNonInheritedData().ScrollTimelineNames = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetScrollbarColor(css::computed::ScrollbarColor value) noexcept
  {
    if (value != ScrollbarsInheritedData().ScrollbarColor)
    {
      MutableScrollbarsInheritedData().ScrollbarColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetScrollbarGutter(css::computed::ScrollbarGutter value) noexcept
  {
    if (value != OverflowNonInheritedData().ScrollbarGutter)
    {
      MutableOverflowNonInheritedData().ScrollbarGutter = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetScrollbarWidth(css::computed::ScrollbarWidth value) noexcept
  {
    if (value != ScrollbarsNonInheritedData().ScrollbarWidth)
    {
      MutableScrollbarsNonInheritedData().ScrollbarWidth = value;
    }
  }

  inline void
    ComputedStyleProperties::SetShapeImageThreshold(css::computed::ShapeImageThreshold value) noexcept
  {
    if (value != ShapesNonInheritedData().ShapeImageThreshold)
    {
      MutableShapesNonInheritedData().ShapeImageThreshold = value;
    }
  }

  inline void ComputedStyleProperties::SetShapeMargin(css::computed::ShapeMargin value) noexcept
  {
    if (value != ShapesNonInheritedData().ShapeMargin)
    {
      MutableShapesNonInheritedData().ShapeMargin = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetShapeOutside(css::computed::ShapeOutside value) noexcept
  {
    if (value != ShapesNonInheritedData().ShapeOutside)
    {
      MutableShapesNonInheritedData().ShapeOutside = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetShapeRendering(css::computed::ShapeRendering value) noexcept
  {
    if (value != SVGInheritedData().ShapeRendering)
    {
      MutableSVGInheritedData().ShapeRendering = value;
    }
  }

  inline void ComputedStyleProperties::SetSpeakAs(css::computed::SpeakAs value) noexcept
  {
    if (value != SpeechInheritedData().SpeakAs)
    {
      MutableSpeechInheritedData().SpeakAs = value;
    }
  }

  inline void ComputedStyleProperties::SetStopColor(css::computed::Color value) noexcept
  {
    if (value != SVGNonInheritedData().StopColor)
    {
      MutableSVGNonInheritedData().StopColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetStopOpacity(css::computed::Opacity value) noexcept
  {
    if (value != SVGNonInheritedData().StopOpacity)
    {
      MutableSVGNonInheritedData().StopOpacity = value;
    }
  }

  inline void ComputedStyleProperties::SetStroke(css::computed::SVGPaint value) noexcept
  {
    if (value != FillStrokeInheritedData().Stroke)
    {
      MutableFillStrokeInheritedData().Stroke = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetStrokeColor(css::computed::Color value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeColor)
    {
      MutableFillStrokeInheritedData().StrokeColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetStrokeColor(bool value) noexcept
  {
    if (value != _inheritedData->HasExplicitlySetStrokeColor)
    {
      _inheritedData.Access().HasExplicitlySetStrokeColor = value;
    }
  }

  inline void ComputedStyleProperties::SetStrokeDashArray(css::computed::StrokeDasharray value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeDashArray)
    {
      MutableFillStrokeInheritedData().StrokeDashArray = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetStrokeDashOffset(css::computed::StrokeDashoffset value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeDashOffset)
    {
      MutableFillStrokeInheritedData().StrokeDashOffset = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetStrokeLinecap(css::computed::StrokeLinecap value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeLinecap)
    {
      MutableFillStrokeInheritedData().StrokeLinecap = value;
    }
  }

  inline void ComputedStyleProperties::SetStrokeLinejoin(css::computed::StrokeLinejoin value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeLinejoin)
    {
      MutableFillStrokeInheritedData().StrokeLinejoin = value;
    }
  }

  inline void ComputedStyleProperties::SetStrokeMiterLimit(css::computed::StrokeMiterlimit value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeMiterLimit)
    {
      MutableFillStrokeInheritedData().StrokeMiterLimit = value;
    }
  }

  inline void ComputedStyleProperties::SetStrokeOpacity(css::computed::Opacity value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeOpacity)
    {
      MutableFillStrokeInheritedData().StrokeOpacity = value;
    }
  }

  inline void ComputedStyleProperties::SetStrokeWidth(css::computed::StrokeWidth value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeWidth)
    {
      MutableFillStrokeInheritedData().StrokeWidth = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetStrokeWidth(bool value) noexcept
  {
    if (value != _inheritedData->HasExplicitlySetStrokeWidth)
    {
      _inheritedData.Access().HasExplicitlySetStrokeWidth = value;
    }
  }

  inline void ComputedStyleProperties::SetTabSize(css::computed::TabSize value) noexcept
  {
    if (value != TextInheritedData().TabSize)
    {
      MutableTextInheritedData().TabSize = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTableLayout(css::computed::TableLayout value) noexcept
  {
    if (value != TablesNonInheritedData().TableLayout)
    {
      MutableTablesNonInheritedData().TableLayout = value;
    }
  }

  inline void ComputedStyleProperties::SetTextAlign(css::computed::TextAlign value) noexcept
  {
    if (value != TextInheritedData().TextAlign)
    {
      MutableTextInheritedData().TextAlign = value;
    }
  }

  inline void ComputedStyleProperties::SetTextAlignLast(css::computed::TextAlignLast value) noexcept
  {
    if (value != TextInheritedData().TextAlignLast)
    {
      MutableTextInheritedData().TextAlignLast = value;
    }
  }

  inline void ComputedStyleProperties::SetTextAnchor(css::computed::TextAnchor value) noexcept
  {
    if (value != SVGInheritedData().TextAnchor)
    {
      MutableSVGInheritedData().TextAnchor = value;
    }
  }

  inline void ComputedStyleProperties::SetTextBoxEdge(css::computed::TextBoxEdge value) noexcept
  {
    if (value != InlineInheritedData().TextBoxEdge)
    {
      MutableInlineInheritedData().TextBoxEdge = value;
    }
  }

  inline void ComputedStyleProperties::SetTextBoxTrim(css::computed::TextBoxTrim value) noexcept
  {
    if (value != InlineNonInheritedData().TextBoxTrim)
    {
      MutableInlineNonInheritedData().TextBoxTrim = value;
    }
  }

  inline void ComputedStyleProperties::SetTextCombine(css::computed::TextCombineUpright value) noexcept
  {
    if (value != WritingModesInheritedData().TextCombine)
    {
      MutableWritingModesInheritedData().TextCombine = value;
    }
  }

  inline void ComputedStyleProperties::SetTextDecorationColor(css::computed::Color value) noexcept
  {
    if (value != TextDecorationNonInheritedData().TextDecorationColor)
    {
      MutableTextDecorationNonInheritedData().TextDecorationColor = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTextDecorationLine(css::computed::TextDecorationLine value) noexcept
  {
    if (value != TextDecorationNonInheritedData().TextDecorationLine)
    {
      MutableTextDecorationNonInheritedData().TextDecorationLine = value;
    }
  }

  inline void
    ComputedStyleProperties::SetTextDecorationSkipInk(css::computed::TextDecorationSkipInk value) noexcept
  {
    if (value != TextDecorationInheritedData().TextDecorationSkipInk)
    {
      MutableTextDecorationInheritedData().TextDecorationSkipInk = value;
    }
  }

  inline void
    ComputedStyleProperties::SetTextDecorationStyle(css::computed::TextDecorationStyle value) noexcept
  {
    if (value != TextDecorationNonInheritedData().TextDecorationStyle)
    {
      MutableTextDecorationNonInheritedData().TextDecorationStyle = value;
    }
  }

  inline void
    ComputedStyleProperties::SetTextDecorationThickness(css::computed::TextDecorationThickness value) noexcept
  {
    if (value != TextDecorationNonInheritedData().TextDecorationThickness)
    {
      MutableTextDecorationNonInheritedData().TextDecorationThickness = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTextEmphasisColor(css::computed::Color value) noexcept
  {
    if (value != TextDecorationInheritedData().TextEmphasisColor)
    {
      MutableTextDecorationInheritedData().TextEmphasisColor = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetTextEmphasisPosition(css::computed::TextEmphasisPosition value) noexcept
  {
    if (value != TextDecorationInheritedData().TextEmphasisPosition)
    {
      MutableTextDecorationInheritedData().TextEmphasisPosition = value;
    }
  }

  inline void ComputedStyleProperties::SetTextEmphasisStyle(css::computed::TextEmphasisStyle value) noexcept
  {
    if (value != TextDecorationInheritedData().TextEmphasisStyle)
    {
      MutableTextDecorationInheritedData().TextEmphasisStyle = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTextGroupAlign(css::computed::TextGroupAlign value) noexcept
  {
    if (value != TextNonInheritedData().TextGroupAlign)
    {
      MutableTextNonInheritedData().TextGroupAlign = value;
    }
  }

  inline void ComputedStyleProperties::SetTextIndent(css::computed::TextIndent value) noexcept
  {
    if (value != TextInheritedData().TextIndent)
    {
      MutableTextInheritedData().TextIndent = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTextJustify(css::computed::TextJustify value) noexcept
  {
    if (value != TextInheritedData().TextJustify)
    {
      MutableTextInheritedData().TextJustify = value;
    }
  }

  inline void ComputedStyleProperties::SetTextOverflow(css::computed::TextOverflow value) noexcept
  {
    if (value != OverflowNonInheritedData().TextOverflow)
    {
      MutableOverflowNonInheritedData().TextOverflow = value;
    }
  }

  inline void ComputedStyleProperties::SetTextShadow(css::computed::TextShadow value) noexcept
  {
    if (value != TextDecorationInheritedData().TextShadow)
    {
      MutableTextDecorationInheritedData().TextShadow = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTextTransform(css::computed::TextTransform value) noexcept
  {
    if (value != TextInheritedData().TextTransform)
    {
      MutableTextInheritedData().TextTransform = value;
    }
  }

  inline void
    ComputedStyleProperties::SetTextUnderlineOffset(css::computed::TextUnderlineOffset value) noexcept
  {
    if (value != TextDecorationInheritedData().TextUnderlineOffset)
    {
      MutableTextDecorationInheritedData().TextUnderlineOffset = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetTextUnderlinePosition(css::computed::TextUnderlinePosition value) noexcept
  {
    if (value != TextDecorationInheritedData().TextUnderlinePosition)
    {
      MutableTextDecorationInheritedData().TextUnderlinePosition = value;
    }
  }

  inline void ComputedStyleProperties::SetTextWrapMode(css::computed::TextWrapMode value) noexcept
  {
    if (value != TextInheritedData().TextWrapMode)
    {
      MutableTextInheritedData().TextWrapMode = value;
    }
  }

  inline void ComputedStyleProperties::SetTextWrapStyle(css::computed::TextWrapStyle value) noexcept
  {
    if (value != TextInheritedData().TextWrapStyle)
    {
      MutableTextInheritedData().TextWrapStyle = value;
    }
  }

  inline void ComputedStyleProperties::SetTimelineScope(css::computed::NameScope value) noexcept
  {
    if (value != ScrollAnimationsNonInheritedData().TimelineScope)
    {
      MutableScrollAnimationsNonInheritedData().TimelineScope = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTouchAction(css::computed::TouchAction value) noexcept
  {
    if (value != PointerEventsNonInheritedData().TouchAction)
    {
      MutablePointerEventsNonInheritedData().TouchAction = value;
    }
  }

  inline void ComputedStyleProperties::SetTransform(css::computed::Transform value) noexcept
  {
    if (value != TransformsNonInheritedData().Transform)
    {
      MutableTransformsNonInheritedData().Transform = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTransformBox(css::computed::TransformBox value) noexcept
  {
    if (value != TransformsNonInheritedData().TransformBox)
    {
      MutableTransformsNonInheritedData().TransformBox = value;
    }
  }

  inline void ComputedStyleProperties::SetTransformOrigin(css::computed::TransformOrigin value) noexcept
  {
    if (value != TransformsNonInheritedData().TransformOrigin)
    {
      MutableTransformsNonInheritedData().TransformOrigin = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetTransformStyle3D(css::computed::TransformStyle value) noexcept
  {
    if (value != TransformsNonInheritedData().TransformStyle3D)
    {
      MutableTransformsNonInheritedData().TransformStyle3D = value;
    }
  }

  inline void ComputedStyleProperties::SetTranslate(css::computed::Translate value) noexcept
  {
    if (value != TransformsNonInheritedData().Translate)
    {
      MutableTransformsNonInheritedData().Translate = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetUnicodeBidi(css::computed::UnicodeBidi value) noexcept
  {
    if (value != WritingModesNonInheritedData().UnicodeBidi)
    {
      MutableWritingModesNonInheritedData().UnicodeBidi = value;
    }
  }

  inline void ComputedStyleProperties::SetUserSelect(css::computed::UserSelect value) noexcept
  {
    if (value != UIInheritedData().UserSelect)
    {
      MutableUIInheritedData().UserSelect = value;
    }
  }

  inline void ComputedStyleProperties::SetVectorEffect(css::computed::VectorEffect value) noexcept
  {
    if (value != SVGNonInheritedData().VectorEffect)
    {
      MutableSVGNonInheritedData().VectorEffect = value;
    }
  }

  inline void ComputedStyleProperties::SetVerticalAlign(css::computed::VerticalAlign value) noexcept
  {
    if (value != InlineNonInheritedData().VerticalAlign)
    {
      MutableInlineNonInheritedData().VerticalAlign = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetViewTimelineAxes(css::computed::ProgressTimelineAxes value) noexcept
  {
    if (value != ScrollAnimationsNonInheritedData().ViewTimelineAxes)
    {
      MutableScrollAnimationsNonInheritedData().ViewTimelineAxes = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetViewTimelineInsets(css::computed::ViewTimelineInset value) noexcept
  {
    if (value != ScrollAnimationsNonInheritedData().ViewTimelineInsets)
    {
      MutableScrollAnimationsNonInheritedData().ViewTimelineInsets = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetViewTimelineNames(css::computed::ProgressTimelineNames value) noexcept
  {
    if (value != ScrollAnimationsNonInheritedData().ViewTimelineNames)
    {
      MutableScrollAnimationsNonInheritedData().ViewTimelineNames = krys::move(value);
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
    if (value != TextInheritedData().WhiteSpaceCollapse)
    {
      MutableTextInheritedData().WhiteSpaceCollapse = value;
    }
  }

  inline void ComputedStyleProperties::SetWidows(css::computed::Widows value) noexcept
  {
    if (value != BreakInheritedData().Widows)
    {
      MutableBreakInheritedData().Widows = value;
    }
  }

  inline void ComputedStyleProperties::SetWillChange(css::computed::WillChange value) noexcept
  {
    if (value != WillChangeNonInheritedData().WillChange)
    {
      MutableWillChangeNonInheritedData().WillChange = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetWordBreak(css::computed::WordBreak value) noexcept
  {
    if (value != TextInheritedData().WordBreak)
    {
      MutableTextInheritedData().WordBreak = value;
    }
  }

  inline void ComputedStyleProperties::SetX(css::computed::SVGCoordinateComponent value) noexcept
  {
    if (value != SVGNonInheritedData().X)
    {
      MutableSVGNonInheritedData().X = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetY(css::computed::SVGCoordinateComponent value) noexcept
  {
    if (value != SVGNonInheritedData().Y)
    {
      MutableSVGNonInheritedData().Y = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetSpecifiedZIndex(css::computed::ZIndex value) noexcept
  {
    if (value != CSS2NonInheritedData().SpecifiedZIndex)
    {
      MutableCSS2NonInheritedData().SpecifiedZIndex = value;
    }
  }

  inline void
    ComputedStyleProperties::SetTextDecorationLineInEffect(css::computed::TextDecorationLine value) noexcept
  {
    if (value != UsedTextDecorationInheritedData().TextDecorationLineInEffect)
    {
      MutableUsedTextDecorationInheritedData().TextDecorationLineInEffect = value;
    }
  }

  inline void ComputedStyleProperties::SetTextSecurity(css::computed::TextSecurity value) noexcept
  {
    if (value != TextInheritedData().TextSecurity)
    {
      MutableTextInheritedData().TextSecurity = value;
    }
  }

  inline void ComputedStyleProperties::SetUserDrag(css::computed::UserDrag value) noexcept
  {
    if (value != UINonInheritedData().UserDrag)
    {
      MutableUINonInheritedData().UserDrag = value;
    }
  }

  inline void ComputedStyleProperties::SetUserModify(css::computed::UserModify value) noexcept
  {
    if (value != UIInheritedData().UserModify)
    {
      MutableUIInheritedData().UserModify = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderBottomColor(css::computed::Color value) noexcept
  {
    if (value != BordersNonInheritedData().BorderBottom.Color)
    {
      MutableBordersNonInheritedData().BorderBottom.Color = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetBorderBottomLeftRadius(css::computed::BorderRadiusValue value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRadii.BottomLeft())
    {
      MutableBordersNonInheritedData().BorderRadii.SetBottomLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetBorderBottomLeftRadius(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetBorderBottomLeftRadius)
    {
      _nonInheritedData.Access().HasExplicitlySetBorderBottomLeftRadius = value;
    }
  }

  inline void
    ComputedStyleProperties::SetBorderBottomRightRadius(css::computed::BorderRadiusValue value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRadii.BottomRight())
    {
      MutableBordersNonInheritedData().BorderRadii.SetBottomRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetBorderBottomRightRadius(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetBorderBottomRightRadius)
    {
      _nonInheritedData.Access().HasExplicitlySetBorderBottomRightRadius = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderBottomStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != BordersNonInheritedData().BorderBottom.Style)
    {
      MutableBordersNonInheritedData().BorderBottom.Style = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderBottomWidth(css::computed::LineWidth value) noexcept
  {
    if (value != BordersNonInheritedData().BorderBottom.Width)
    {
      MutableBordersNonInheritedData().BorderBottom.Width = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderLeftColor(css::computed::Color value) noexcept
  {
    if (value != BordersNonInheritedData().BorderLeft.Color)
    {
      MutableBordersNonInheritedData().BorderLeft.Color = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderLeftStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != BordersNonInheritedData().BorderLeft.Style)
    {
      MutableBordersNonInheritedData().BorderLeft.Style = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderLeftWidth(css::computed::LineWidth value) noexcept
  {
    if (value != BordersNonInheritedData().BorderLeft.Width)
    {
      MutableBordersNonInheritedData().BorderLeft.Width = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderRightColor(css::computed::Color value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRight.Color)
    {
      MutableBordersNonInheritedData().BorderRight.Color = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderRightStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRight.Style)
    {
      MutableBordersNonInheritedData().BorderRight.Style = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderRightWidth(css::computed::LineWidth value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRight.Width)
    {
      MutableBordersNonInheritedData().BorderRight.Width = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderTopColor(css::computed::Color value) noexcept
  {
    if (value != BordersNonInheritedData().BorderTop.Color)
    {
      MutableBordersNonInheritedData().BorderTop.Color = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetBorderTopLeftRadius(css::computed::BorderRadiusValue value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRadii.TopLeft())
    {
      MutableBordersNonInheritedData().BorderRadii.SetTopLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetBorderTopLeftRadius(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetBorderTopLeftRadius)
    {
      _nonInheritedData.Access().HasExplicitlySetBorderTopLeftRadius = value;
    }
  }

  inline void
    ComputedStyleProperties::SetBorderTopRightRadius(css::computed::BorderRadiusValue value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRadii.TopRight())
    {
      MutableBordersNonInheritedData().BorderRadii.SetTopRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetHasExplicitlySetBorderTopRightRadius(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetBorderTopRightRadius)
    {
      _nonInheritedData.Access().HasExplicitlySetBorderTopRightRadius = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderTopStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != BordersNonInheritedData().BorderTop.Style)
    {
      MutableBordersNonInheritedData().BorderTop.Style = value;
    }
  }

  inline void ComputedStyleProperties::SetBorderTopWidth(css::computed::LineWidth value) noexcept
  {
    if (value != BordersNonInheritedData().BorderTop.Width)
    {
      MutableBordersNonInheritedData().BorderTop.Width = value;
    }
  }

  inline void ComputedStyleProperties::SetBottom(css::computed::InsetEdge value) noexcept
  {
    if (value != PositionNonInheritedData().Inset->Bottom())
    {
      MutablePositionNonInheritedData().Inset->SetBottom(krys::move(value));
    }
  }

  inline void
    ComputedStyleProperties::SetContainIntrinsicHeight(css::computed::ContainIntrinsicSize value) noexcept
  {
    if (value != SizingNonInheritedData().ContainIntrinsicHeight)
    {
      MutableSizingNonInheritedData().ContainIntrinsicHeight = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetContainIntrinsicWidth(css::computed::ContainIntrinsicSize value) noexcept
  {
    if (value != SizingNonInheritedData().ContainIntrinsicWidth)
    {
      MutableSizingNonInheritedData().ContainIntrinsicWidth = krys::move(value);
    }
  }

  inline void
    ComputedStyleProperties::SetCornerBottomLeftShape(css::computed::CornerShapeValue value) noexcept
  {
    if (value != BordersNonInheritedData().CornerShapes.BottomLeft())
    {
      MutableBordersNonInheritedData().CornerShapes.SetBottomLeft(krys::move(value));
    }
  }

  inline void
    ComputedStyleProperties::SetCornerBottomRightShape(css::computed::CornerShapeValue value) noexcept
  {
    if (value != BordersNonInheritedData().CornerShapes.BottomRight())
    {
      MutableBordersNonInheritedData().CornerShapes.SetBottomRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetCornerTopLeftShape(css::computed::CornerShapeValue value) noexcept
  {
    if (value != BordersNonInheritedData().CornerShapes.TopLeft())
    {
      MutableBordersNonInheritedData().CornerShapes.SetTopLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetCornerTopRightShape(css::computed::CornerShapeValue value) noexcept
  {
    if (value != BordersNonInheritedData().CornerShapes.TopRight())
    {
      MutableBordersNonInheritedData().CornerShapes.SetTopRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetHeight(css::computed::PreferredSize value) noexcept
  {
    if (value != SizingNonInheritedData().Height)
    {
      MutableSizingNonInheritedData().Height = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetLeft(css::computed::InsetEdge value) noexcept
  {
    if (value != PositionNonInheritedData().Inset->Left())
    {
      MutablePositionNonInheritedData().Inset->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMarginBottom(css::computed::MarginEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Margin->Bottom())
    {
      MutableBoxNonInheritedData().Margin->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMarginLeft(css::computed::MarginEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Margin->Left())
    {
      MutableBoxNonInheritedData().Margin->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMarginRight(css::computed::MarginEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Margin->Right())
    {
      MutableBoxNonInheritedData().Margin->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMarginTop(css::computed::MarginEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Margin->Top())
    {
      MutableBoxNonInheritedData().Margin->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetMaxHeight(css::computed::MaximumSize value) noexcept
  {
    if (value != SizingNonInheritedData().MaxHeight)
    {
      MutableSizingNonInheritedData().MaxHeight = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMaxWidth(css::computed::MaximumSize value) noexcept
  {
    if (value != SizingNonInheritedData().MaxWidth)
    {
      MutableSizingNonInheritedData().MaxWidth = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMinHeight(css::computed::MinimumSize value) noexcept
  {
    if (value != SizingNonInheritedData().MinHeight)
    {
      MutableSizingNonInheritedData().MinHeight = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetMinWidth(css::computed::MinimumSize value) noexcept
  {
    if (value != SizingNonInheritedData().MinWidth)
    {
      MutableSizingNonInheritedData().MinWidth = krys::move(value);
    }
  }

  inline void ComputedStyleProperties::SetOverflowX(css::computed::Overflow value) noexcept
  {
    if (value != OverflowNonInheritedData().OverflowX)
    {
      MutableOverflowNonInheritedData().OverflowX = value;
    }
  }

  inline void ComputedStyleProperties::SetOverflowY(css::computed::Overflow value) noexcept
  {
    if (value != OverflowNonInheritedData().OverflowY)
    {
      MutableOverflowNonInheritedData().OverflowY = value;
    }
  }

  inline void
    ComputedStyleProperties::SetOverscrollBehaviorX(css::computed::OverscrollBehavior value) noexcept
  {
    if (value != OverscrollNonInheritedData().OverscrollBehaviorX)
    {
      MutableOverscrollNonInheritedData().OverscrollBehaviorX = value;
    }
  }

  inline void
    ComputedStyleProperties::SetOverscrollBehaviorY(css::computed::OverscrollBehavior value) noexcept
  {
    if (value != OverscrollNonInheritedData().OverscrollBehaviorY)
    {
      MutableOverscrollNonInheritedData().OverscrollBehaviorY = value;
    }
  }

  inline void ComputedStyleProperties::SetPaddingBottom(css::computed::PaddingEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Padding->Bottom())
    {
      MutableBoxNonInheritedData().Padding->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetPaddingLeft(css::computed::PaddingEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Padding->Left())
    {
      MutableBoxNonInheritedData().Padding->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetPaddingRight(css::computed::PaddingEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Padding->Right())
    {
      MutableBoxNonInheritedData().Padding->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetPaddingTop(css::computed::PaddingEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Padding->Top())
    {
      MutableBoxNonInheritedData().Padding->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetRight(css::computed::InsetEdge value) noexcept
  {
    if (value != PositionNonInheritedData().Inset->Right())
    {
      MutablePositionNonInheritedData().Inset->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollMarginBottom(css::computed::ScrollMarginEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollMargin->Bottom())
    {
      MutableScrollSnapNonInheritedData().ScrollMargin->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollMarginLeft(css::computed::ScrollMarginEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollMargin->Left())
    {
      MutableScrollSnapNonInheritedData().ScrollMargin->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollMarginRight(css::computed::ScrollMarginEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollMargin->Right())
    {
      MutableScrollSnapNonInheritedData().ScrollMargin->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollMarginTop(css::computed::ScrollMarginEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollMargin->Top())
    {
      MutableScrollSnapNonInheritedData().ScrollMargin->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollPaddingBottom(css::computed::ScrollPaddingEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollPadding->Bottom())
    {
      MutableScrollSnapNonInheritedData().ScrollPadding->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollPaddingLeft(css::computed::ScrollPaddingEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollPadding->Left())
    {
      MutableScrollSnapNonInheritedData().ScrollPadding->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollPaddingRight(css::computed::ScrollPaddingEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollPadding->Right())
    {
      MutableScrollSnapNonInheritedData().ScrollPadding->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetScrollPaddingTop(css::computed::ScrollPaddingEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollPadding->Top())
    {
      MutableScrollSnapNonInheritedData().ScrollPadding->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetTop(css::computed::InsetEdge value) noexcept
  {
    if (value != PositionNonInheritedData().Inset->Top())
    {
      MutablePositionNonInheritedData().Inset->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyleProperties::SetWidth(css::computed::PreferredSize value) noexcept
  {
    if (value != SizingNonInheritedData().Width)
    {
      MutableSizingNonInheritedData().Width = krys::move(value);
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
