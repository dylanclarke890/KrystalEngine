#pragma once

#ifndef KRYS_COMPUTED_STYLE_PROPERTIES_GETTERS_INLINES_INCLUDE_TRAP
  #error "Please do not include this file anywhere except from ComputedStyle+GettersInlines.hpp."
#endif

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleProperties+GettersCustomInlines.hpp"

namespace krys::web::css
{
  inline css::computed::ColorScheme ComputedStyleProperties::ColorScheme() const noexcept
  {
    return _rareInheritedData->ColorScheme;
  }

  inline bool ComputedStyleProperties::HasExplicitlySetColorScheme() const noexcept
  {
    return _nonInheritedData->MiscData->HasExplicitlySetColorScheme;
  }

  inline css::computed::MathDepth ComputedStyleProperties::MathDepth() const noexcept
  {
    return _rareInheritedData->MathDepth;
  }

  inline css::computed::RubyPosition ComputedStyleProperties::RubyPosition() const noexcept
  {
    return static_cast<css::computed::RubyPosition>(_rareInheritedData->RubyPosition);
  }

  inline bool ComputedStyleProperties::HasExplicitlySetWritingMode() const noexcept
  {
    return _nonInheritedData->MiscData->HasExplicitlySetWritingMode;
  }

  inline css::computed::Appearance ComputedStyleProperties::Appearance() const noexcept
  {
    return static_cast<css::computed::Appearance>(_nonInheritedData->MiscData->Appearance);
  }

  inline bool ComputedStyleProperties::HasExplicitlySetDirection() const noexcept
  {
    return _nonInheritedData->MiscData->HasExplicitlySetDirection;
  }

  constexpr css::computed::Display ComputedStyleProperties::Display() const noexcept
  {
    return static_cast<css::computed::Display>(_nonInheritedFlags.EffectiveDisplay);
  }

  inline css::computed::Zoom ComputedStyleProperties::Zoom() const noexcept
  {
    return _nonInheritedData->RareData->Zoom;
  }

  inline const css::computed::LetterSpacing &ComputedStyleProperties::ComputedLetterSpacing() const noexcept
  {
    return _inheritedData->FontData->LetterSpacing;
  }

  inline const css::computed::WordSpacing &ComputedStyleProperties::ComputedWordSpacing() const noexcept
  {
    return _inheritedData->FontData->WordSpacing;
  }

  inline const css::computed::ColorOrAuto &ComputedStyleProperties::AccentColor() const noexcept
  {
    return _rareInheritedData->AccentColor;
  }

  inline css::computed::AlignContent ComputedStyleProperties::AlignContent() const noexcept
  {
    return _nonInheritedData->MiscData->Align.AlignContent;
  }

  inline css::computed::AlignItems ComputedStyleProperties::AlignItems() const noexcept
  {
    return _nonInheritedData->MiscData->Align.AlignItems;
  }

  inline css::computed::AlignSelf ComputedStyleProperties::AlignSelf() const noexcept
  {
    return _nonInheritedData->MiscData->Align.AlignSelf;
  }

  inline css::computed::AlignmentBaseline ComputedStyleProperties::AlignmentBaseline() const noexcept
  {
    return static_cast<css::computed::AlignmentBaseline>(_svgData->NonInheritedFlags.AlignmentBaseline);
  }

  inline const css::computed::AnchorName &ComputedStyleProperties::AnchorNames() const noexcept
  {
    return _nonInheritedData->RareData->AnchorNames;
  }

  inline const css::computed::NameScope &ComputedStyleProperties::AnchorScope() const noexcept
  {
    return _nonInheritedData->RareData->AnchorScope;
  }

  inline const css::computed::AspectRatio &ComputedStyleProperties::AspectRatio() const noexcept
  {
    return _nonInheritedData->MiscData->AspectRatio;
  }

  inline const css::computed::Filter &ComputedStyleProperties::BackdropFilter() const noexcept
  {
    return _nonInheritedData->RareData->BackdropFilter->BackdropFilter;
  }

  inline css::computed::BackfaceVisibility ComputedStyleProperties::BackfaceVisibility() const noexcept
  {
    return static_cast<css::computed::BackfaceVisibility>(_nonInheritedData->RareData->BackfaceVisibility);
  }

  inline const css::computed::Color &ComputedStyleProperties::BackgroundColor() const noexcept
  {
    return _nonInheritedData->BackgroundData->BackgroundColor;
  }

  inline const css::computed::BaselineShift &ComputedStyleProperties::BaselineShift() const noexcept
  {
    return _svgData->MiscData->BaselineShift;
  }

  inline const css::computed::BlockEllipsis &ComputedStyleProperties::BlockEllipsis() const noexcept
  {
    return _rareInheritedData->BlockEllipsis;
  }

  inline css::computed::BlockStepAlign ComputedStyleProperties::BlockStepAlign() const noexcept
  {
    return static_cast<css::computed::BlockStepAlign>(_nonInheritedData->RareData->BlockStepAlign);
  }

  inline css::computed::BlockStepInsert ComputedStyleProperties::BlockStepInsert() const noexcept
  {
    return static_cast<css::computed::BlockStepInsert>(_nonInheritedData->RareData->BlockStepInsert);
  }

  inline css::computed::BlockStepRound ComputedStyleProperties::BlockStepRound() const noexcept
  {
    return static_cast<css::computed::BlockStepRound>(_nonInheritedData->RareData->BlockStepRound);
  }

  inline const css::computed::BlockStepSize &ComputedStyleProperties::BlockStepSize() const noexcept
  {
    return _nonInheritedData->RareData->BlockStepSize;
  }

  inline css::computed::BorderCollapse ComputedStyleProperties::BorderCollapse() const noexcept
  {
    return static_cast<css::computed::BorderCollapse>(_inheritedFlags.BorderCollapse);
  }

  inline const css::computed::BorderImageOutset &ComputedStyleProperties::BorderImageOutset() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderImage->BorderImage.Outset;
  }

  inline const css::computed::BorderImageRepeat &ComputedStyleProperties::BorderImageRepeat() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderImage->BorderImage.Repeat;
  }

  inline const css::computed::BorderImageSlice &ComputedStyleProperties::BorderImageSlice() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderImage->BorderImage.Slice;
  }

  inline const css::computed::BorderImageSource &ComputedStyleProperties::BorderImageSource() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderImage->BorderImage.Source;
  }

  inline const css::computed::BorderImageWidth &ComputedStyleProperties::BorderImageWidth() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderImage->BorderImage.Width;
  }

  inline const css::computed::BorderSpacing &ComputedStyleProperties::BorderSpacing() const noexcept
  {
    return _inheritedData->BorderSpacing;
  }

  inline css::computed::BoxDecorationBreak ComputedStyleProperties::BoxDecorationBreak() const noexcept
  {
    return static_cast<css::computed::BoxDecorationBreak>(_nonInheritedData->BoxData->BoxDecorationBreak);
  }

  inline const css::computed::BoxShadow &ComputedStyleProperties::BoxShadow() const noexcept
  {
    return _nonInheritedData->MiscData->BoxShadow;
  }

  inline css::computed::BoxSizing ComputedStyleProperties::BoxSizing() const noexcept
  {
    return static_cast<css::computed::BoxSizing>(_nonInheritedData->BoxData->BoxSizing);
  }

  inline css::computed::BreakBetween ComputedStyleProperties::BreakAfter() const noexcept
  {
    return static_cast<css::computed::BreakBetween>(_nonInheritedData->RareData->BreakAfter);
  }

  inline css::computed::BreakBetween ComputedStyleProperties::BreakBefore() const noexcept
  {
    return static_cast<css::computed::BreakBetween>(_nonInheritedData->RareData->BreakBefore);
  }

  inline css::computed::BreakInside ComputedStyleProperties::BreakInside() const noexcept
  {
    return static_cast<css::computed::BreakInside>(_nonInheritedData->RareData->BreakInside);
  }

  inline css::computed::CaptionSide ComputedStyleProperties::CaptionSide() const noexcept
  {
    return static_cast<css::computed::CaptionSide>(_inheritedFlags.CaptionSide);
  }

  inline const css::computed::ColorOrAuto &ComputedStyleProperties::CaretColor() const noexcept
  {
    return _rareInheritedData->CaretColor;
  }

  inline css::computed::Clear ComputedStyleProperties::Clear() const noexcept
  {
    return static_cast<css::computed::Clear>(_nonInheritedFlags.Clear);
  }

  inline const css::computed::Clip &ComputedStyleProperties::Clip() const noexcept
  {
    return _nonInheritedData->RareData->Clip;
  }

  inline const css::computed::ClipPath &ComputedStyleProperties::ClipPath() const noexcept
  {
    return _nonInheritedData->RareData->ClipPath;
  }

  inline WindRule ComputedStyleProperties::ClipRule() const noexcept
  {
    return static_cast<WindRule>(_svgData->InheritedFlags.ClipRule);
  }

  inline bool ComputedStyleProperties::HasExplicitlySetColor() const noexcept
  {
    return _inheritedFlags.HasExplicitlySetColor;
  }

  inline css::computed::ColorInterpolation ComputedStyleProperties::ColorInterpolation() const noexcept
  {
    return static_cast<css::computed::ColorInterpolation>(_svgData->InheritedFlags.ColorInterpolation);
  }

  inline css::computed::ColorInterpolation ComputedStyleProperties::ColorInterpolationFilters() const noexcept
  {
    return static_cast<css::computed::ColorInterpolation>(_svgData->InheritedFlags.ColorInterpolationFilters);
  }

  inline css::computed::ColumnCount ComputedStyleProperties::ColumnCount() const noexcept
  {
    return _nonInheritedData->MiscData->MultiCol->ColumnCount;
  }

  inline css::computed::ColumnFill ComputedStyleProperties::ColumnFill() const noexcept
  {
    return static_cast<css::computed::ColumnFill>(_nonInheritedData->MiscData->MultiCol->ColumnFill);
  }

  inline const css::computed::GapGutter &ComputedStyleProperties::ColumnGap() const noexcept
  {
    return _nonInheritedData->RareData->Gaps.ColumnGap;
  }

  inline const css::computed::Color &ComputedStyleProperties::ColumnRuleColor() const noexcept
  {
    return _nonInheritedData->MiscData->MultiCol->ColumnRule.Color;
  }

  inline css::computed::BorderStyle ComputedStyleProperties::ColumnRuleStyle() const noexcept
  {
    return static_cast<css::computed::BorderStyle>(_nonInheritedData->MiscData->MultiCol->ColumnRule.Style);
  }

  inline css::computed::ColumnSpan ComputedStyleProperties::ColumnSpan() const noexcept
  {
    return static_cast<css::computed::ColumnSpan>(_nonInheritedData->MiscData->MultiCol->ColumnSpan);
  }

  inline css::computed::ColumnWidth ComputedStyleProperties::ColumnWidth() const noexcept
  {
    return _nonInheritedData->MiscData->MultiCol->ColumnWidth;
  }

  inline css::computed::Contain ComputedStyleProperties::Contain() const noexcept
  {
    return css::computed::Contain::FromRaw(_nonInheritedData->RareData->Contain);
  }

  inline const css::computed::ContainerName &ComputedStyleProperties::ContainerNames() const noexcept
  {
    return _nonInheritedData->RareData->ContainerNames;
  }

  inline css::computed::ContainerType ComputedStyleProperties::ContainerType() const noexcept
  {
    return static_cast<css::computed::ContainerType>(_nonInheritedData->RareData->ContainerType);
  }

  inline const css::computed::Content &ComputedStyleProperties::Content() const noexcept
  {
    return _nonInheritedData->MiscData->Content;
  }

  inline css::computed::ContentVisibility ComputedStyleProperties::ContentVisibility() const noexcept
  {
    return static_cast<css::computed::ContentVisibility>(_nonInheritedData->RareData->ContentVisibility);
  }

  inline css::computed::OverflowContinue ComputedStyleProperties::OverflowContinue() const noexcept
  {
    return static_cast<css::computed::OverflowContinue>(_nonInheritedData->RareData->OverflowContinue);
  }

  inline const css::computed::SVGCenterCoordinateComponent &ComputedStyleProperties::Cx() const noexcept
  {
    return _svgData->LayoutData->Cx;
  }

  inline const css::computed::SVGCenterCoordinateComponent &ComputedStyleProperties::Cy() const noexcept
  {
    return _svgData->LayoutData->Cy;
  }

  inline const css::computed::SVGPathData &ComputedStyleProperties::D() const noexcept
  {
    return _svgData->LayoutData->D;
  }

  inline css::computed::DominantBaseline ComputedStyleProperties::DominantBaseline() const noexcept
  {
    return static_cast<css::computed::DominantBaseline>(_svgData->NonInheritedFlags.DominantBaseline);
  }

  inline const css::computed::DynamicRangeLimit &ComputedStyleProperties::DynamicRangeLimit() const noexcept
  {
    return _rareInheritedData->DynamicRangeLimit;
  }

  inline css::computed::EmptyCells ComputedStyleProperties::EmptyCells() const noexcept
  {
    return static_cast<css::computed::EmptyCells>(_inheritedFlags.EmptyCells);
  }

  inline css::computed::FieldSizing ComputedStyleProperties::FieldSizing() const noexcept
  {
    return static_cast<css::computed::FieldSizing>(_nonInheritedData->RareData->FieldSizing);
  }

  inline const css::computed::SVGPaint &ComputedStyleProperties::Fill() const noexcept
  {
    return _svgData->FillData->Fill;
  }

  inline css::computed::Opacity ComputedStyleProperties::FillOpacity() const noexcept
  {
    return _svgData->FillData->FillOpacity;
  }

  inline WindRule ComputedStyleProperties::FillRule() const noexcept
  {
    return static_cast<WindRule>(_svgData->InheritedFlags.FillRule);
  }

  inline const css::computed::Filter &ComputedStyleProperties::Filter() const noexcept
  {
    return _nonInheritedData->MiscData->Filter->Filter;
  }

  inline const css::computed::FitTolerance &ComputedStyleProperties::FitTolerance() const noexcept
  {
    return _nonInheritedData->RareData->FitTolerance;
  }

  inline const css::computed::FlexBasis &ComputedStyleProperties::FlexBasis() const noexcept
  {
    return _nonInheritedData->MiscData->FlexibleBox->FlexBasis;
  }

  inline css::computed::FlexDirection ComputedStyleProperties::FlexDirection() const noexcept
  {
    return static_cast<css::computed::FlexDirection>(_nonInheritedData->MiscData->FlexibleBox->FlexDirection);
  }

  inline css::computed::FlexGrow ComputedStyleProperties::FlexGrow() const noexcept
  {
    return _nonInheritedData->MiscData->FlexibleBox->FlexGrow;
  }

  inline css::computed::FlexShrink ComputedStyleProperties::FlexShrink() const noexcept
  {
    return _nonInheritedData->MiscData->FlexibleBox->FlexShrink;
  }

  inline css::computed::FlexWrap ComputedStyleProperties::FlexWrap() const noexcept
  {
    return static_cast<css::computed::FlexWrap>(_nonInheritedData->MiscData->FlexibleBox->FlexWrap);
  }

  inline css::computed::Float ComputedStyleProperties::Floating() const noexcept
  {
    return static_cast<css::computed::Float>(_nonInheritedFlags.Floating);
  }

  inline const css::computed::Color &ComputedStyleProperties::FloodColor() const noexcept
  {
    return _svgData->MiscData->FloodColor;
  }

  inline css::computed::Opacity ComputedStyleProperties::FloodOpacity() const noexcept
  {
    return _svgData->MiscData->FloodOpacity;
  }

  inline const css::computed::GridTrackSizes &ComputedStyleProperties::GridAutoColumns() const noexcept
  {
    return _nonInheritedData->RareData->Grid->GridAutoColumns;
  }

  inline css::computed::GridAutoFlow ComputedStyleProperties::GridAutoFlow() const noexcept
  {
    return _nonInheritedData->RareData->Grid->GridAutoFlow;
  }

  inline const css::computed::GridTrackSizes &ComputedStyleProperties::GridAutoRows() const noexcept
  {
    return _nonInheritedData->RareData->Grid->GridAutoRows;
  }

  inline const css::computed::GridPosition &ComputedStyleProperties::GridItemColumnEnd() const noexcept
  {
    return _nonInheritedData->RareData->GridItem->GridItemColumnEnd;
  }

  inline const css::computed::GridPosition &ComputedStyleProperties::GridItemColumnStart() const noexcept
  {
    return _nonInheritedData->RareData->GridItem->GridItemColumnStart;
  }

  inline const css::computed::GridPosition &ComputedStyleProperties::GridItemRowEnd() const noexcept
  {
    return _nonInheritedData->RareData->GridItem->GridItemRowEnd;
  }

  inline const css::computed::GridPosition &ComputedStyleProperties::GridItemRowStart() const noexcept
  {
    return _nonInheritedData->RareData->GridItem->GridItemRowStart;
  }

  inline const css::computed::GridTemplateAreas &ComputedStyleProperties::GridTemplateAreas() const noexcept
  {
    return _nonInheritedData->RareData->Grid->GridTemplateAreas;
  }

  inline const css::computed::GridTemplateList &ComputedStyleProperties::GridTemplateColumns() const noexcept
  {
    return _nonInheritedData->RareData->Grid->GridTemplateColumns;
  }

  inline const css::computed::GridTemplateList &ComputedStyleProperties::GridTemplateRows() const noexcept
  {
    return _nonInheritedData->RareData->Grid->GridTemplateRows;
  }

  inline css::computed::HangingPunctuation ComputedStyleProperties::HangingPunctuation() const noexcept
  {
    return css::computed::HangingPunctuation::FromRaw(_rareInheritedData->HangingPunctuation);
  }

  inline const css::computed::HyphenateCharacter &ComputedStyleProperties::HyphenateCharacter() const noexcept
  {
    return _rareInheritedData->HyphenateCharacter;
  }

  inline css::computed::HyphenateLimitChars ComputedStyleProperties::HyphenateLimitChars() const noexcept
  {
    return _rareInheritedData->HyphenateLimitChars;
  }

  inline css::computed::HyphenateLimitLines ComputedStyleProperties::HyphenateLimitLines() const noexcept
  {
    return _rareInheritedData->HyphenateLimitLines;
  }

  inline css::computed::Hyphens ComputedStyleProperties::Hyphens() const noexcept
  {
    return static_cast<css::computed::Hyphens>(_rareInheritedData->Hyphens);
  }

  inline css::computed::ImageOrientation ComputedStyleProperties::ImageOrientation() const noexcept
  {
    return static_cast<css::computed::ImageOrientation>(_rareInheritedData->ImageOrientation);
  }

  inline css::computed::ImageRendering ComputedStyleProperties::ImageRendering() const noexcept
  {
    return static_cast<css::computed::ImageRendering>(_rareInheritedData->ImageRendering);
  }

  inline const css::computed::InitialLetter &ComputedStyleProperties::InitialLetter() const noexcept
  {
    return _nonInheritedData->RareData->InitialLetter;
  }

  inline css::computed::InputSecurity ComputedStyleProperties::InputSecurity() const noexcept
  {
    return static_cast<css::computed::InputSecurity>(_nonInheritedData->RareData->InputSecurity);
  }

  inline css::computed::Isolation ComputedStyleProperties::Isolation() const noexcept
  {
    return static_cast<css::computed::Isolation>(_nonInheritedData->RareData->Isolation);
  }

  inline css::computed::JustifyContent ComputedStyleProperties::JustifyContent() const noexcept
  {
    return _nonInheritedData->MiscData->Align.JustifyContent;
  }

  inline css::computed::JustifyItems ComputedStyleProperties::JustifyItems() const noexcept
  {
    return _nonInheritedData->MiscData->Align.JustifyItems;
  }

  inline css::computed::JustifySelf ComputedStyleProperties::JustifySelf() const noexcept
  {
    return _nonInheritedData->MiscData->Align.JustifySelf;
  }

  inline const css::computed::Color &ComputedStyleProperties::LightingColor() const noexcept
  {
    return _svgData->MiscData->LightingColor;
  }

  inline css::computed::LineBreak ComputedStyleProperties::LineBreak() const noexcept
  {
    return static_cast<css::computed::LineBreak>(_rareInheritedData->LineBreak);
  }

  inline css::computed::LineFitEdge ComputedStyleProperties::LineFitEdge() const noexcept
  {
    return _rareInheritedData->LineFitEdge;
  }

  inline const css::computed::LineHeight &ComputedStyleProperties::LineHeight() const noexcept
  {
    return _inheritedData->LineHeight;
  }

  inline const css::computed::ImageOrNone &ComputedStyleProperties::ListStyleImage() const noexcept
  {
    return _rareInheritedData->ListStyleImage;
  }

  inline css::computed::ListStylePosition ComputedStyleProperties::ListStylePosition() const noexcept
  {
    return static_cast<css::computed::ListStylePosition>(_inheritedFlags.ListStylePosition);
  }

  inline const css::computed::ListStyleType &ComputedStyleProperties::ListStyleType() const noexcept
  {
    return _rareInheritedData->ListStyleType;
  }

  inline css::computed::MarginTrim ComputedStyleProperties::MarginTrim() const noexcept
  {
    return css::computed::MarginTrim::FromRaw(_nonInheritedData->RareData->MarginTrim);
  }

  inline const css::computed::SVGMarkerResource &ComputedStyleProperties::MarkerEnd() const noexcept
  {
    return _svgData->InheritedResourceData->MarkerEnd;
  }

  inline const css::computed::SVGMarkerResource &ComputedStyleProperties::MarkerMid() const noexcept
  {
    return _svgData->InheritedResourceData->MarkerMid;
  }

  inline const css::computed::SVGMarkerResource &ComputedStyleProperties::MarkerStart() const noexcept
  {
    return _svgData->InheritedResourceData->MarkerStart;
  }

  inline const css::computed::MaskBorderOutset &ComputedStyleProperties::MaskBorderOutset() const noexcept
  {
    return _nonInheritedData->RareData->MaskBorder->MaskBorder.Outset;
  }

  inline const css::computed::MaskBorderRepeat &ComputedStyleProperties::MaskBorderRepeat() const noexcept
  {
    return _nonInheritedData->RareData->MaskBorder->MaskBorder.Repeat;
  }

  inline const css::computed::MaskBorderSlice &ComputedStyleProperties::MaskBorderSlice() const noexcept
  {
    return _nonInheritedData->RareData->MaskBorder->MaskBorder.Slice;
  }

  inline const css::computed::MaskBorderSource &ComputedStyleProperties::MaskBorderSource() const noexcept
  {
    return _nonInheritedData->RareData->MaskBorder->MaskBorder.Source;
  }

  inline const css::computed::MaskBorderWidth &ComputedStyleProperties::MaskBorderWidth() const noexcept
  {
    return _nonInheritedData->RareData->MaskBorder->MaskBorder.Width;
  }

  inline css::computed::MaskType ComputedStyleProperties::MaskType() const noexcept
  {
    return static_cast<css::computed::MaskType>(_svgData->NonInheritedFlags.MaskType);
  }

  inline css::computed::MathShift ComputedStyleProperties::MathShift() const noexcept
  {
    return static_cast<css::computed::MathShift>(_rareInheritedData->MathShift);
  }

  inline css::computed::MathStyle ComputedStyleProperties::MathStyle() const noexcept
  {
    return static_cast<css::computed::MathStyle>(_rareInheritedData->MathStyle);
  }

  inline css::computed::MaxLines ComputedStyleProperties::MaxLines() const noexcept
  {
    return _nonInheritedData->RareData->MaxLines;
  }

  inline krys::BlendMode ComputedStyleProperties::BlendMode() const noexcept
  {
    return static_cast<krys::BlendMode>(_nonInheritedData->RareData->EffectiveBlendMode);
  }

  inline css::computed::ObjectFit ComputedStyleProperties::ObjectFit() const noexcept
  {
    return static_cast<css::computed::ObjectFit>(_nonInheritedData->MiscData->ObjectFit);
  }

  inline const css::computed::ObjectPosition &ComputedStyleProperties::ObjectPosition() const noexcept
  {
    return _nonInheritedData->MiscData->ObjectPosition;
  }

  inline const css::computed::OffsetAnchor &ComputedStyleProperties::OffsetAnchor() const noexcept
  {
    return _nonInheritedData->RareData->OffsetAnchor;
  }

  inline const css::computed::OffsetDistance &ComputedStyleProperties::OffsetDistance() const noexcept
  {
    return _nonInheritedData->RareData->OffsetDistance;
  }

  inline const css::computed::OffsetPath &ComputedStyleProperties::OffsetPath() const noexcept
  {
    return _nonInheritedData->RareData->OffsetPath;
  }

  inline const css::computed::OffsetPosition &ComputedStyleProperties::OffsetPosition() const noexcept
  {
    return _nonInheritedData->RareData->OffsetPosition;
  }

  inline const css::computed::OffsetRotate &ComputedStyleProperties::OffsetRotate() const noexcept
  {
    return _nonInheritedData->RareData->OffsetRotate;
  }

  inline css::computed::Opacity ComputedStyleProperties::Opacity() const noexcept
  {
    return _nonInheritedData->MiscData->Opacity;
  }

  inline css::computed::Order ComputedStyleProperties::Order() const noexcept
  {
    return _nonInheritedData->MiscData->Order;
  }

  inline css::computed::Orphans ComputedStyleProperties::Orphans() const noexcept
  {
    return _rareInheritedData->Orphans;
  }

  inline const css::computed::Color &ComputedStyleProperties::OutlineColor() const noexcept
  {
    return _nonInheritedData->BackgroundData->Outline.OutlineColor;
  }

  inline css::computed::OutlineStyle ComputedStyleProperties::OutlineStyle() const noexcept
  {
    return static_cast<css::computed::OutlineStyle>(_nonInheritedData->BackgroundData->Outline.OutlineStyle);
  }

  inline web::OverflowAnchor ComputedStyleProperties::OverflowAnchor() const noexcept
  {
    return static_cast<web::OverflowAnchor>(_nonInheritedData->RareData->OverflowAnchor);
  }

  inline css::computed::OverflowWrap ComputedStyleProperties::OverflowWrap() const noexcept
  {
    return static_cast<css::computed::OverflowWrap>(_rareInheritedData->OverflowWrap);
  }

  inline css::computed::Overlay ComputedStyleProperties::Overlay() const noexcept
  {
    return static_cast<css::computed::Overlay>(_nonInheritedData->RareData->Overlay);
  }

  inline css::computed::PaintOrder ComputedStyleProperties::PaintOrder() const noexcept
  {
    return css::computed::PaintOrder::FromRaw(_rareInheritedData->PaintOrder);
  }

  inline const css::computed::Perspective &ComputedStyleProperties::Perspective() const noexcept
  {
    return _nonInheritedData->RareData->Perspective;
  }

  inline const css::computed::PerspectiveOrigin &ComputedStyleProperties::PerspectiveOrigin() const noexcept
  {
    return _nonInheritedData->RareData->PerspectiveOrigin;
  }

  inline css::computed::PointerEvents ComputedStyleProperties::PointerEvents() const noexcept
  {
    return static_cast<css::computed::PointerEvents>(_inheritedFlags.PointerEvents);
  }

  inline css::computed::PositionType ComputedStyleProperties::Position() const noexcept
  {
    return static_cast<css::computed::PositionType>(_nonInheritedFlags.Position);
  }

  inline const css::computed::PositionAnchor &ComputedStyleProperties::PositionAnchor() const noexcept
  {
    return _nonInheritedData->RareData->PositionAnchor;
  }

  inline css::computed::PositionArea ComputedStyleProperties::PositionArea() const noexcept
  {
    return _nonInheritedData->RareData->PositionArea;
  }

  inline const css::computed::PositionTryFallbacks &
    ComputedStyleProperties::PositionTryFallbacks() const noexcept
  {
    return _nonInheritedData->RareData->PositionTryFallbacks;
  }

  inline css::computed::PositionTryOrder ComputedStyleProperties::PositionTryOrder() const noexcept
  {
    return static_cast<css::computed::PositionTryOrder>(_nonInheritedData->RareData->PositionTryOrder);
  }

  inline css::computed::PositionVisibility ComputedStyleProperties::PositionVisibility() const noexcept
  {
    return css::computed::PositionVisibility::FromRaw(_nonInheritedData->RareData->PositionVisibility);
  }

  inline css::computed::PrintColorAdjust ComputedStyleProperties::PrintColorAdjust() const noexcept
  {
    return static_cast<css::computed::PrintColorAdjust>(_inheritedFlags.PrintColorAdjust);
  }

  inline const css::computed::Quotes &ComputedStyleProperties::Quotes() const noexcept
  {
    return _rareInheritedData->Quotes;
  }

  inline const css::computed::SVGRadius &ComputedStyleProperties::R() const noexcept
  {
    return _svgData->LayoutData->R;
  }

  inline css::computed::Resize ComputedStyleProperties::Resize() const noexcept
  {
    return static_cast<css::computed::Resize>(_nonInheritedData->MiscData->Resize);
  }

  inline const css::computed::Rotate &ComputedStyleProperties::Rotate() const noexcept
  {
    return _nonInheritedData->RareData->Rotate;
  }

  inline const css::computed::GapGutter &ComputedStyleProperties::RowGap() const noexcept
  {
    return _nonInheritedData->RareData->Gaps.RowGap;
  }

  inline css::computed::RubyAlign ComputedStyleProperties::RubyAlign() const noexcept
  {
    return static_cast<css::computed::RubyAlign>(_rareInheritedData->RubyAlign);
  }

  inline css::computed::RubyOverhang ComputedStyleProperties::RubyOverhang() const noexcept
  {
    return static_cast<css::computed::RubyOverhang>(_rareInheritedData->RubyOverhang);
  }

  inline const css::computed::SVGRadiusComponent &ComputedStyleProperties::Rx() const noexcept
  {
    return _svgData->LayoutData->Rx;
  }

  inline const css::computed::SVGRadiusComponent &ComputedStyleProperties::Ry() const noexcept
  {
    return _svgData->LayoutData->Ry;
  }

  inline const css::computed::Scale &ComputedStyleProperties::Scale() const noexcept
  {
    return _nonInheritedData->RareData->Scale;
  }

  inline css::computed::ScrollBehavior ComputedStyleProperties::ScrollBehavior() const noexcept
  {
    return static_cast<css::computed::ScrollBehavior>(_nonInheritedData->RareData->ScrollBehavior);
  }

  inline const css::computed::ScrollSnapAlign &ComputedStyleProperties::ScrollSnapAlign() const noexcept
  {
    return _nonInheritedData->RareData->ScrollSnapAlign;
  }

  inline css::computed::ScrollSnapStop ComputedStyleProperties::ScrollSnapStop() const noexcept
  {
    return static_cast<css::computed::ScrollSnapStop>(_nonInheritedData->RareData->ScrollSnapStop);
  }

  inline const css::computed::ScrollSnapType &ComputedStyleProperties::ScrollSnapType() const noexcept
  {
    return _nonInheritedData->RareData->ScrollSnapType;
  }

  inline const css::computed::ProgressTimelineAxes &
    ComputedStyleProperties::ScrollTimelineAxes() const noexcept
  {
    return _nonInheritedData->RareData->ScrollTimelineAxes;
  }

  inline const css::computed::ProgressTimelineNames &
    ComputedStyleProperties::ScrollTimelineNames() const noexcept
  {
    return _nonInheritedData->RareData->ScrollTimelineNames;
  }

  inline const css::computed::ScrollbarColor &ComputedStyleProperties::ScrollbarColor() const noexcept
  {
    return _rareInheritedData->ScrollbarColor;
  }

  inline const css::computed::ScrollbarGutter &ComputedStyleProperties::ScrollbarGutter() const noexcept
  {
    return _nonInheritedData->RareData->ScrollbarGutter;
  }

  inline css::computed::ScrollbarWidth ComputedStyleProperties::ScrollbarWidth() const noexcept
  {
    return static_cast<css::computed::ScrollbarWidth>(_nonInheritedData->RareData->ScrollbarWidth);
  }

  inline css::computed::ShapeImageThreshold ComputedStyleProperties::ShapeImageThreshold() const noexcept
  {
    return _nonInheritedData->RareData->ShapeImageThreshold;
  }

  inline const css::computed::ShapeMargin &ComputedStyleProperties::ShapeMargin() const noexcept
  {
    return _nonInheritedData->RareData->ShapeMargin;
  }

  inline const css::computed::ShapeOutside &ComputedStyleProperties::ShapeOutside() const noexcept
  {
    return _nonInheritedData->RareData->ShapeOutside;
  }

  inline css::computed::ShapeRendering ComputedStyleProperties::ShapeRendering() const noexcept
  {
    return static_cast<css::computed::ShapeRendering>(_svgData->InheritedFlags.ShapeRendering);
  }

  inline css::computed::SpeakAs ComputedStyleProperties::SpeakAs() const noexcept
  {
    return css::computed::SpeakAs::FromRaw(_rareInheritedData->SpeakAs);
  }

  inline const css::computed::Color &ComputedStyleProperties::StopColor() const noexcept
  {
    return _svgData->StopData->StopColor;
  }

  inline css::computed::Opacity ComputedStyleProperties::StopOpacity() const noexcept
  {
    return _svgData->StopData->StopOpacity;
  }

  inline const css::computed::SVGPaint &ComputedStyleProperties::Stroke() const noexcept
  {
    return _svgData->StrokeData->Stroke;
  }

  inline const css::computed::Color &ComputedStyleProperties::StrokeColor() const noexcept
  {
    return _rareInheritedData->StrokeColor;
  }

  inline bool ComputedStyleProperties::HasExplicitlySetStrokeColor() const noexcept
  {
    return _rareInheritedData->HasExplicitlySetStrokeColor;
  }

  inline const css::computed::StrokeDasharray &ComputedStyleProperties::StrokeDashArray() const noexcept
  {
    return _svgData->StrokeData->StrokeDashArray;
  }

  inline const css::computed::StrokeDashoffset &ComputedStyleProperties::StrokeDashOffset() const noexcept
  {
    return _svgData->StrokeData->StrokeDashOffset;
  }

  inline LineCap ComputedStyleProperties::CapStyle() const noexcept
  {
    return static_cast<LineCap>(_rareInheritedData->CapStyle);
  }

  inline LineJoin ComputedStyleProperties::JoinStyle() const noexcept
  {
    return static_cast<LineJoin>(_rareInheritedData->JoinStyle);
  }

  inline css::computed::StrokeMiterlimit ComputedStyleProperties::StrokeMiterLimit() const noexcept
  {
    return _rareInheritedData->StrokeMiterLimit;
  }

  inline css::computed::Opacity ComputedStyleProperties::StrokeOpacity() const noexcept
  {
    return _svgData->StrokeData->StrokeOpacity;
  }

  inline const css::computed::StrokeWidth &ComputedStyleProperties::StrokeWidth() const noexcept
  {
    return _rareInheritedData->StrokeWidth;
  }

  inline bool ComputedStyleProperties::HasExplicitlySetStrokeWidth() const noexcept
  {
    return _rareInheritedData->HasExplicitlySetStrokeWidth;
  }

  inline const css::computed::TabSize &ComputedStyleProperties::TabSize() const noexcept
  {
    return _rareInheritedData->TabSize;
  }

  inline css::computed::TableLayout ComputedStyleProperties::TableLayout() const noexcept
  {
    return static_cast<css::computed::TableLayout>(_nonInheritedData->MiscData->TableLayout);
  }

  inline css::computed::TextAlign ComputedStyleProperties::TextAlign() const noexcept
  {
    return static_cast<css::computed::TextAlign>(_inheritedFlags.TextAlign);
  }

  inline css::computed::TextAlignLast ComputedStyleProperties::TextAlignLast() const noexcept
  {
    return static_cast<css::computed::TextAlignLast>(_rareInheritedData->TextAlignLast);
  }

  inline css::computed::TextAnchor ComputedStyleProperties::TextAnchor() const noexcept
  {
    return static_cast<css::computed::TextAnchor>(_svgData->InheritedFlags.TextAnchor);
  }

  inline css::computed::TextBoxEdge ComputedStyleProperties::TextBoxEdge() const noexcept
  {
    return _rareInheritedData->TextBoxEdge;
  }

  inline css::computed::TextBoxTrim ComputedStyleProperties::TextBoxTrim() const noexcept
  {
    return static_cast<css::computed::TextBoxTrim>(_nonInheritedData->RareData->TextBoxTrim);
  }

  inline css::computed::TextCombineUpright ComputedStyleProperties::TextCombine() const noexcept
  {
    return static_cast<css::computed::TextCombineUpright>(_rareInheritedData->TextCombine);
  }

  inline const css::computed::Color &ComputedStyleProperties::TextDecorationColor() const noexcept
  {
    return _nonInheritedData->RareData->TextDecorationColor;
  }

  inline css::computed::TextDecorationLine ComputedStyleProperties::TextDecorationLine() const noexcept
  {
    return css::computed::TextDecorationLine::FromRaw(_nonInheritedFlags.TextDecorationLine);
  }

  inline css::computed::TextDecorationSkipInk ComputedStyleProperties::TextDecorationSkipInk() const noexcept
  {
    return static_cast<css::computed::TextDecorationSkipInk>(_rareInheritedData->TextDecorationSkipInk);
  }

  inline css::computed::TextDecorationStyle ComputedStyleProperties::TextDecorationStyle() const noexcept
  {
    return static_cast<css::computed::TextDecorationStyle>(_nonInheritedData->RareData->TextDecorationStyle);
  }

  inline const css::computed::TextDecorationThickness &
    ComputedStyleProperties::TextDecorationThickness() const noexcept
  {
    return _nonInheritedData->RareData->TextDecorationThickness;
  }

  inline const css::computed::Color &ComputedStyleProperties::TextEmphasisColor() const noexcept
  {
    return _rareInheritedData->TextEmphasisColor;
  }

  inline css::computed::TextEmphasisPosition ComputedStyleProperties::TextEmphasisPosition() const noexcept
  {
    return css::computed::TextEmphasisPosition::FromRaw(_rareInheritedData->TextEmphasisPosition);
  }

  inline const css::computed::TextEmphasisStyle &ComputedStyleProperties::TextEmphasisStyle() const noexcept
  {
    return _rareInheritedData->TextEmphasisStyle;
  }

  inline css::computed::TextGroupAlign ComputedStyleProperties::TextGroupAlign() const noexcept
  {
    return static_cast<css::computed::TextGroupAlign>(_nonInheritedData->RareData->TextGroupAlign);
  }

  inline const css::computed::TextIndent &ComputedStyleProperties::TextIndent() const noexcept
  {
    return _rareInheritedData->TextIndent;
  }

  inline css::computed::TextJustify ComputedStyleProperties::TextJustify() const noexcept
  {
    return static_cast<css::computed::TextJustify>(_rareInheritedData->TextJustify);
  }

  inline css::computed::TextOverflow ComputedStyleProperties::TextOverflow() const noexcept
  {
    return static_cast<css::computed::TextOverflow>(_nonInheritedData->MiscData->TextOverflow);
  }

  inline const css::computed::TextShadow &ComputedStyleProperties::TextShadow() const noexcept
  {
    return _rareInheritedData->TextShadow;
  }

  inline css::computed::TextTransform ComputedStyleProperties::TextTransform() const noexcept
  {
    return css::computed::TextTransform::FromRaw(_inheritedFlags.TextTransform);
  }

  inline const css::computed::TextUnderlineOffset &
    ComputedStyleProperties::TextUnderlineOffset() const noexcept
  {
    return _rareInheritedData->TextUnderlineOffset;
  }

  inline css::computed::TextUnderlinePosition ComputedStyleProperties::TextUnderlinePosition() const noexcept
  {
    return css::computed::TextUnderlinePosition::FromRaw(_rareInheritedData->TextUnderlinePosition);
  }

  inline css::computed::TextWrapMode ComputedStyleProperties::TextWrapMode() const noexcept
  {
    return static_cast<css::computed::TextWrapMode>(_inheritedFlags.TextWrapMode);
  }

  inline css::computed::TextWrapStyle ComputedStyleProperties::TextWrapStyle() const noexcept
  {
    return static_cast<css::computed::TextWrapStyle>(_inheritedFlags.TextWrapStyle);
  }

  inline const css::computed::NameScope &ComputedStyleProperties::TimelineScope() const noexcept
  {
    return _nonInheritedData->RareData->TimelineScope;
  }

  inline css::computed::TouchAction ComputedStyleProperties::TouchAction() const noexcept
  {
    return _nonInheritedData->RareData->TouchAction;
  }

  inline const css::computed::Transform &ComputedStyleProperties::Transform() const noexcept
  {
    return _nonInheritedData->MiscData->Transform->Transform;
  }

  inline css::computed::TransformBox ComputedStyleProperties::TransformBox() const noexcept
  {
    return static_cast<css::computed::TransformBox>(_nonInheritedData->MiscData->Transform->TransformBox);
  }

  inline const css::computed::TransformOrigin &ComputedStyleProperties::TransformOrigin() const noexcept
  {
    return _nonInheritedData->MiscData->Transform->Origin;
  }

  inline css::computed::TransformStyle ComputedStyleProperties::TransformStyle3D() const noexcept
  {
    return static_cast<css::computed::TransformStyle>(_nonInheritedData->RareData->TransformStyle3D);
  }

  inline const css::computed::Translate &ComputedStyleProperties::Translate() const noexcept
  {
    return _nonInheritedData->RareData->Translate;
  }

  inline css::computed::UnicodeBidi ComputedStyleProperties::UnicodeBidi() const noexcept
  {
    return static_cast<css::computed::UnicodeBidi>(_nonInheritedFlags.UnicodeBidi);
  }

  inline css::computed::UserSelect ComputedStyleProperties::UserSelect() const noexcept
  {
    return static_cast<css::computed::UserSelect>(_rareInheritedData->UserSelect);
  }

  inline css::computed::VectorEffect ComputedStyleProperties::VectorEffect() const noexcept
  {
    return static_cast<css::computed::VectorEffect>(_svgData->NonInheritedFlags.VectorEffect);
  }

  inline const css::computed::VerticalAlign &ComputedStyleProperties::VerticalAlign() const noexcept
  {
    return _nonInheritedData->BoxData->VerticalAlign;
  }

  inline const css::computed::ProgressTimelineAxes &ComputedStyleProperties::ViewTimelineAxes() const noexcept
  {
    return _nonInheritedData->RareData->ViewTimelineAxes;
  }

  inline const css::computed::ViewTimelineInset &ComputedStyleProperties::ViewTimelineInsets() const noexcept
  {
    return _nonInheritedData->RareData->ViewTimelineInsets;
  }

  inline const css::computed::ProgressTimelineNames &
    ComputedStyleProperties::ViewTimelineNames() const noexcept
  {
    return _nonInheritedData->RareData->ViewTimelineNames;
  }

  inline css::computed::Visibility ComputedStyleProperties::Visibility() const noexcept
  {
    return static_cast<css::computed::Visibility>(_inheritedFlags.Visibility);
  }

  inline css::computed::WhiteSpaceCollapse ComputedStyleProperties::WhiteSpaceCollapse() const noexcept
  {
    return static_cast<css::computed::WhiteSpaceCollapse>(_inheritedFlags.WhiteSpaceCollapse);
  }

  inline css::computed::Widows ComputedStyleProperties::Widows() const noexcept
  {
    return _rareInheritedData->Widows;
  }

  inline const css::computed::WillChange &ComputedStyleProperties::WillChange() const noexcept
  {
    return _nonInheritedData->RareData->WillChange;
  }

  inline css::computed::WordBreak ComputedStyleProperties::WordBreak() const noexcept
  {
    return static_cast<css::computed::WordBreak>(_rareInheritedData->WordBreak);
  }

  inline const css::computed::SVGCoordinateComponent &ComputedStyleProperties::X() const noexcept
  {
    return _svgData->LayoutData->X;
  }

  inline const css::computed::SVGCoordinateComponent &ComputedStyleProperties::Y() const noexcept
  {
    return _svgData->LayoutData->Y;
  }

  inline css::computed::ZIndex ComputedStyleProperties::SpecifiedZIndex() const noexcept
  {
    return _nonInheritedData->BoxData->SpecifiedZIndex;
  }

  inline css::computed::TextDecorationLine
    ComputedStyleProperties::TextDecorationLineInEffect() const noexcept
  {
    return css::computed::TextDecorationLine::FromRaw(_inheritedFlags.TextDecorationLineInEffect);
  }

  inline css::computed::TextSecurity ComputedStyleProperties::TextSecurity() const noexcept
  {
    return static_cast<css::computed::TextSecurity>(_rareInheritedData->TextSecurity);
  }

  inline css::computed::UserDrag ComputedStyleProperties::UserDrag() const noexcept
  {
    return static_cast<css::computed::UserDrag>(_nonInheritedData->MiscData->UserDrag);
  }

  inline css::computed::UserModify ComputedStyleProperties::UserModify() const noexcept
  {
    return static_cast<css::computed::UserModify>(_rareInheritedData->UserModify);
  }

  inline const css::computed::Color &ComputedStyleProperties::BorderBottomColor() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderBottom.Color;
  }

  inline const css::computed::BorderRadiusValue &
    ComputedStyleProperties::BorderBottomLeftRadius() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderRadii.BottomLeft();
  }

  inline bool ComputedStyleProperties::HasExplicitlySetBorderBottomLeftRadius() const noexcept
  {
    return _nonInheritedData->SurroundData->HasExplicitlySetBorderBottomLeftRadius;
  }

  inline const css::computed::BorderRadiusValue &
    ComputedStyleProperties::BorderBottomRightRadius() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderRadii.BottomRight();
  }

  inline bool ComputedStyleProperties::HasExplicitlySetBorderBottomRightRadius() const noexcept
  {
    return _nonInheritedData->SurroundData->HasExplicitlySetBorderBottomRightRadius;
  }

  inline css::computed::BorderStyle ComputedStyleProperties::BorderBottomStyle() const noexcept
  {
    return static_cast<css::computed::BorderStyle>(_nonInheritedData->SurroundData->BorderBottom.Style);
  }

  inline const css::computed::Color &ComputedStyleProperties::BorderLeftColor() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderLeft.Color;
  }

  inline css::computed::BorderStyle ComputedStyleProperties::BorderLeftStyle() const noexcept
  {
    return static_cast<css::computed::BorderStyle>(_nonInheritedData->SurroundData->BorderLeft.Style);
  }

  inline const css::computed::Color &ComputedStyleProperties::BorderRightColor() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderRight.Color;
  }

  inline css::computed::BorderStyle ComputedStyleProperties::BorderRightStyle() const noexcept
  {
    return static_cast<css::computed::BorderStyle>(_nonInheritedData->SurroundData->BorderRight.Style);
  }

  inline const css::computed::Color &ComputedStyleProperties::BorderTopColor() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderTop.Color;
  }

  inline const css::computed::BorderRadiusValue &ComputedStyleProperties::BorderTopLeftRadius() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderRadii.TopLeft();
  }

  inline bool ComputedStyleProperties::HasExplicitlySetBorderTopLeftRadius() const noexcept
  {
    return _nonInheritedData->SurroundData->HasExplicitlySetBorderTopLeftRadius;
  }

  inline const css::computed::BorderRadiusValue &
    ComputedStyleProperties::BorderTopRightRadius() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderRadii.TopRight();
  }

  inline bool ComputedStyleProperties::HasExplicitlySetBorderTopRightRadius() const noexcept
  {
    return _nonInheritedData->SurroundData->HasExplicitlySetBorderTopRightRadius;
  }

  inline css::computed::BorderStyle ComputedStyleProperties::BorderTopStyle() const noexcept
  {
    return static_cast<css::computed::BorderStyle>(_nonInheritedData->SurroundData->BorderTop.Style);
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::Bottom() const noexcept
  {
    return _nonInheritedData->SurroundData->Inset->Bottom();
  }

  inline const css::computed::ContainIntrinsicSize &
    ComputedStyleProperties::ContainIntrinsicHeight() const noexcept
  {
    return _nonInheritedData->RareData->ContainIntrinsicHeight;
  }

  inline const css::computed::ContainIntrinsicSize &
    ComputedStyleProperties::ContainIntrinsicWidth() const noexcept
  {
    return _nonInheritedData->RareData->ContainIntrinsicWidth;
  }

  inline const css::computed::CornerShapeValue &
    ComputedStyleProperties::CornerBottomLeftShape() const noexcept
  {
    return _nonInheritedData->SurroundData->CornerShapes.BottomLeft();
  }

  inline const css::computed::CornerShapeValue &
    ComputedStyleProperties::CornerBottomRightShape() const noexcept
  {
    return _nonInheritedData->SurroundData->CornerShapes.BottomRight();
  }

  inline const css::computed::CornerShapeValue &ComputedStyleProperties::CornerTopLeftShape() const noexcept
  {
    return _nonInheritedData->SurroundData->CornerShapes.TopLeft();
  }

  inline const css::computed::CornerShapeValue &ComputedStyleProperties::CornerTopRightShape() const noexcept
  {
    return _nonInheritedData->SurroundData->CornerShapes.TopRight();
  }

  inline const css::computed::PreferredSize &ComputedStyleProperties::Height() const noexcept
  {
    return _nonInheritedData->BoxData->Height;
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::Left() const noexcept
  {
    return _nonInheritedData->SurroundData->Inset->Left();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginBottom() const noexcept
  {
    return _nonInheritedData->SurroundData->Margin->Bottom();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginLeft() const noexcept
  {
    return _nonInheritedData->SurroundData->Margin->Left();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginRight() const noexcept
  {
    return _nonInheritedData->SurroundData->Margin->Right();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginTop() const noexcept
  {
    return _nonInheritedData->SurroundData->Margin->Top();
  }

  inline const css::computed::MaximumSize &ComputedStyleProperties::MaxHeight() const noexcept
  {
    return _nonInheritedData->BoxData->MaxHeight;
  }

  inline const css::computed::MaximumSize &ComputedStyleProperties::MaxWidth() const noexcept
  {
    return _nonInheritedData->BoxData->MaxWidth;
  }

  inline const css::computed::MinimumSize &ComputedStyleProperties::MinHeight() const noexcept
  {
    return _nonInheritedData->BoxData->MinHeight;
  }

  inline const css::computed::MinimumSize &ComputedStyleProperties::MinWidth() const noexcept
  {
    return _nonInheritedData->BoxData->MinWidth;
  }

  inline css::computed::Overflow ComputedStyleProperties::OverflowX() const noexcept
  {
    return static_cast<css::computed::Overflow>(_nonInheritedFlags.OverflowX);
  }

  inline css::computed::Overflow ComputedStyleProperties::OverflowY() const noexcept
  {
    return static_cast<css::computed::Overflow>(_nonInheritedFlags.OverflowY);
  }

  inline web::OverscrollBehavior ComputedStyleProperties::OverscrollBehaviorX() const noexcept
  {
    return static_cast<web::OverscrollBehavior>(_nonInheritedData->RareData->OverscrollBehaviorX);
  }

  inline web::OverscrollBehavior ComputedStyleProperties::OverscrollBehaviorY() const noexcept
  {
    return static_cast<web::OverscrollBehavior>(_nonInheritedData->RareData->OverscrollBehaviorY);
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingBottom() const noexcept
  {
    return _nonInheritedData->SurroundData->Padding->Bottom();
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingLeft() const noexcept
  {
    return _nonInheritedData->SurroundData->Padding->Left();
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingRight() const noexcept
  {
    return _nonInheritedData->SurroundData->Padding->Right();
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingTop() const noexcept
  {
    return _nonInheritedData->SurroundData->Padding->Top();
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::Right() const noexcept
  {
    return _nonInheritedData->SurroundData->Inset->Right();
  }

  inline const css::computed::ScrollMarginEdge &ComputedStyleProperties::ScrollMarginBottom() const noexcept
  {
    return _nonInheritedData->RareData->ScrollMargin->Bottom();
  }

  inline const css::computed::ScrollMarginEdge &ComputedStyleProperties::ScrollMarginLeft() const noexcept
  {
    return _nonInheritedData->RareData->ScrollMargin->Left();
  }

  inline const css::computed::ScrollMarginEdge &ComputedStyleProperties::ScrollMarginRight() const noexcept
  {
    return _nonInheritedData->RareData->ScrollMargin->Right();
  }

  inline const css::computed::ScrollMarginEdge &ComputedStyleProperties::ScrollMarginTop() const noexcept
  {
    return _nonInheritedData->RareData->ScrollMargin->Top();
  }

  inline const css::computed::ScrollPaddingEdge &ComputedStyleProperties::ScrollPaddingBottom() const noexcept
  {
    return _nonInheritedData->RareData->ScrollPadding->Bottom();
  }

  inline const css::computed::ScrollPaddingEdge &ComputedStyleProperties::ScrollPaddingLeft() const noexcept
  {
    return _nonInheritedData->RareData->ScrollPadding->Left();
  }

  inline const css::computed::ScrollPaddingEdge &ComputedStyleProperties::ScrollPaddingRight() const noexcept
  {
    return _nonInheritedData->RareData->ScrollPadding->Right();
  }

  inline const css::computed::ScrollPaddingEdge &ComputedStyleProperties::ScrollPaddingTop() const noexcept
  {
    return _nonInheritedData->RareData->ScrollPadding->Top();
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::Top() const noexcept
  {
    return _nonInheritedData->SurroundData->Inset->Top();
  }

  inline const css::computed::PreferredSize &ComputedStyleProperties::Width() const noexcept
  {
    return _nonInheritedData->BoxData->Width;
  }

  inline const css::computed::PreferredSize &
    ComputedStyleProperties::LogicalWidth(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? Width() : Height();
  }

  inline const css::computed::PreferredSize &ComputedStyleProperties::LogicalWidth() const noexcept
  {
    return LogicalWidth(GetWritingMode());
  }

  inline const css::computed::PreferredSize &
    ComputedStyleProperties::LogicalHeight(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? Height() : Width();
  }

  inline const css::computed::PreferredSize &ComputedStyleProperties::LogicalHeight() const noexcept
  {
    return LogicalHeight(GetWritingMode());
  }

  inline css::computed::LineWidth
    ComputedStyleProperties::BorderWidthStart(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? BorderLeftWidth() : BorderRightWidth();
    }
    return writingMode.IsInlineTopToBottom() ? BorderTopWidth() : BorderBottomWidth();
  }

  inline css::computed::LineWidth ComputedStyleProperties::BorderWidthStart() const noexcept
  {
    return BorderWidthStart(GetWritingMode());
  }

  inline css::computed::LineWidth
    ComputedStyleProperties::BorderWidthEnd(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? BorderRightWidth() : BorderLeftWidth();
    }
    return writingMode.IsInlineTopToBottom() ? BorderBottomWidth() : BorderTopWidth();
  }

  inline css::computed::LineWidth ComputedStyleProperties::BorderWidthEnd() const noexcept
  {
    return BorderWidthEnd(GetWritingMode());
  }

  inline css::computed::LineWidth
    ComputedStyleProperties::BorderWidthBefore(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return BorderLeftWidth();
      case FlowDirection::RightToLeft: return BorderRightWidth();
      case FlowDirection::TopToBottom: return BorderTopWidth();
      case FlowDirection::BottomToTop: return BorderBottomWidth();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return BorderBottomWidth();
  }

  inline css::computed::LineWidth ComputedStyleProperties::BorderWidthBefore() const noexcept
  {
    return BorderWidthBefore(GetWritingMode());
  }

  inline css::computed::LineWidth
    ComputedStyleProperties::BorderWidthAfter(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return BorderRightWidth();
      case FlowDirection::RightToLeft: return BorderLeftWidth();
      case FlowDirection::TopToBottom: return BorderBottomWidth();
      case FlowDirection::BottomToTop: return BorderTopWidth();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return BorderTopWidth();
  }

  inline css::computed::LineWidth ComputedStyleProperties::BorderWidthAfter() const noexcept
  {
    return BorderWidthAfter(GetWritingMode());
  }

  inline css::computed::LineWidth
    ComputedStyleProperties::BorderWidthLogicalLeft(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return BorderLeftWidth();
    }
    return BorderTopWidth();
  }

  inline css::computed::LineWidth ComputedStyleProperties::BorderWidthLogicalLeft() const noexcept
  {
    return BorderWidthLogicalLeft(GetWritingMode());
  }

  inline css::computed::LineWidth
    ComputedStyleProperties::BorderWidthLogicalRight(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return BorderRightWidth();
    }
    return BorderBottomWidth();
  }

  inline css::computed::LineWidth ComputedStyleProperties::BorderWidthLogicalRight() const noexcept
  {
    return BorderWidthLogicalRight(GetWritingMode());
  }

  inline const css::computed::InsetEdge &
    ComputedStyleProperties::InsetStart(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? Left() : Right();
    }
    return writingMode.IsInlineTopToBottom() ? Top() : Bottom();
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::InsetStart() const noexcept
  {
    return InsetStart(GetWritingMode());
  }

  inline const css::computed::InsetEdge &
    ComputedStyleProperties::InsetEnd(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? Right() : Left();
    }
    return writingMode.IsInlineTopToBottom() ? Bottom() : Top();
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::InsetEnd() const noexcept
  {
    return InsetEnd(GetWritingMode());
  }

  inline const css::computed::InsetEdge &
    ComputedStyleProperties::InsetBefore(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return Left();
      case FlowDirection::RightToLeft: return Right();
      case FlowDirection::TopToBottom: return Top();
      case FlowDirection::BottomToTop: return Bottom();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return Bottom();
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::InsetBefore() const noexcept
  {
    return InsetBefore(GetWritingMode());
  }

  inline const css::computed::InsetEdge &
    ComputedStyleProperties::InsetAfter(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return Right();
      case FlowDirection::RightToLeft: return Left();
      case FlowDirection::TopToBottom: return Bottom();
      case FlowDirection::BottomToTop: return Top();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return Top();
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::InsetAfter() const noexcept
  {
    return InsetAfter(GetWritingMode());
  }

  inline const css::computed::InsetEdge &
    ComputedStyleProperties::InsetLogicalLeft(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return Left();
    }
    return Top();
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::InsetLogicalLeft() const noexcept
  {
    return InsetLogicalLeft(GetWritingMode());
  }

  inline const css::computed::InsetEdge &
    ComputedStyleProperties::InsetLogicalRight(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return Right();
    }
    return Bottom();
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::InsetLogicalRight() const noexcept
  {
    return InsetLogicalRight(GetWritingMode());
  }

  inline const css::computed::MarginEdge &
    ComputedStyleProperties::MarginStart(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? MarginLeft() : MarginRight();
    }
    return writingMode.IsInlineTopToBottom() ? MarginTop() : MarginBottom();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginStart() const noexcept
  {
    return MarginStart(GetWritingMode());
  }

  inline const css::computed::MarginEdge &
    ComputedStyleProperties::MarginEnd(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? MarginRight() : MarginLeft();
    }
    return writingMode.IsInlineTopToBottom() ? MarginBottom() : MarginTop();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginEnd() const noexcept
  {
    return MarginEnd(GetWritingMode());
  }

  inline const css::computed::MarginEdge &
    ComputedStyleProperties::MarginBefore(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return MarginLeft();
      case FlowDirection::RightToLeft: return MarginRight();
      case FlowDirection::TopToBottom: return MarginTop();
      case FlowDirection::BottomToTop: return MarginBottom();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return MarginBottom();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginBefore() const noexcept
  {
    return MarginBefore(GetWritingMode());
  }

  inline const css::computed::MarginEdge &
    ComputedStyleProperties::MarginAfter(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return MarginRight();
      case FlowDirection::RightToLeft: return MarginLeft();
      case FlowDirection::TopToBottom: return MarginBottom();
      case FlowDirection::BottomToTop: return MarginTop();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return MarginTop();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginAfter() const noexcept
  {
    return MarginAfter(GetWritingMode());
  }

  inline const css::computed::MarginEdge &
    ComputedStyleProperties::MarginLogicalLeft(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return MarginLeft();
    }
    return MarginTop();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginLogicalLeft() const noexcept
  {
    return MarginLogicalLeft(GetWritingMode());
  }

  inline const css::computed::MarginEdge &
    ComputedStyleProperties::MarginLogicalRight(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return MarginRight();
    }
    return MarginBottom();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginLogicalRight() const noexcept
  {
    return MarginLogicalRight(GetWritingMode());
  }

  inline const css::computed::MaximumSize &
    ComputedStyleProperties::LogicalMaxWidth(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? MaxWidth() : MaxHeight();
  }

  inline const css::computed::MaximumSize &ComputedStyleProperties::LogicalMaxWidth() const noexcept
  {
    return LogicalMaxWidth(GetWritingMode());
  }

  inline const css::computed::MaximumSize &
    ComputedStyleProperties::LogicalMaxHeight(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? MaxHeight() : MaxWidth();
  }

  inline const css::computed::MaximumSize &ComputedStyleProperties::LogicalMaxHeight() const noexcept
  {
    return LogicalMaxHeight(GetWritingMode());
  }

  inline const css::computed::MinimumSize &
    ComputedStyleProperties::LogicalMinWidth(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? MinWidth() : MinHeight();
  }

  inline const css::computed::MinimumSize &ComputedStyleProperties::LogicalMinWidth() const noexcept
  {
    return LogicalMinWidth(GetWritingMode());
  }

  inline const css::computed::MinimumSize &
    ComputedStyleProperties::LogicalMinHeight(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? MinHeight() : MinWidth();
  }

  inline const css::computed::MinimumSize &ComputedStyleProperties::LogicalMinHeight() const noexcept
  {
    return LogicalMinHeight(GetWritingMode());
  }

  inline const css::computed::PaddingEdge &
    ComputedStyleProperties::PaddingStart(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? PaddingLeft() : PaddingRight();
    }
    return writingMode.IsInlineTopToBottom() ? PaddingTop() : PaddingBottom();
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingStart() const noexcept
  {
    return PaddingStart(GetWritingMode());
  }

  inline const css::computed::PaddingEdge &
    ComputedStyleProperties::PaddingEnd(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? PaddingRight() : PaddingLeft();
    }
    return writingMode.IsInlineTopToBottom() ? PaddingBottom() : PaddingTop();
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingEnd() const noexcept
  {
    return PaddingEnd(GetWritingMode());
  }

  inline const css::computed::PaddingEdge &
    ComputedStyleProperties::PaddingBefore(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return PaddingLeft();
      case FlowDirection::RightToLeft: return PaddingRight();
      case FlowDirection::TopToBottom: return PaddingTop();
      case FlowDirection::BottomToTop: return PaddingBottom();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return PaddingBottom();
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingBefore() const noexcept
  {
    return PaddingBefore(GetWritingMode());
  }

  inline const css::computed::PaddingEdge &
    ComputedStyleProperties::PaddingAfter(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return PaddingRight();
      case FlowDirection::RightToLeft: return PaddingLeft();
      case FlowDirection::TopToBottom: return PaddingBottom();
      case FlowDirection::BottomToTop: return PaddingTop();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return PaddingTop();
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingAfter() const noexcept
  {
    return PaddingAfter(GetWritingMode());
  }

  inline const css::computed::PaddingEdge &
    ComputedStyleProperties::PaddingLogicalLeft(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return PaddingLeft();
    }
    return PaddingTop();
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingLogicalLeft() const noexcept
  {
    return PaddingLogicalLeft(GetWritingMode());
  }

  inline const css::computed::PaddingEdge &
    ComputedStyleProperties::PaddingLogicalRight(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return PaddingRight();
    }
    return PaddingBottom();
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingLogicalRight() const noexcept
  {
    return PaddingLogicalRight(GetWritingMode());
  }

  inline const css::computed::ContainIntrinsicSize &
    ComputedStyleProperties::LogicalContainIntrinsicWidth(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? ContainIntrinsicWidth() : ContainIntrinsicHeight();
  }

  inline const css::computed::ContainIntrinsicSize &
    ComputedStyleProperties::LogicalContainIntrinsicWidth() const noexcept
  {
    return LogicalContainIntrinsicWidth(GetWritingMode());
  }

  inline const css::computed::ContainIntrinsicSize &
    ComputedStyleProperties::LogicalContainIntrinsicHeight(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? ContainIntrinsicHeight() : ContainIntrinsicWidth();
  }

  inline const css::computed::ContainIntrinsicSize &
    ComputedStyleProperties::LogicalContainIntrinsicHeight() const noexcept
  {
    return LogicalContainIntrinsicHeight(GetWritingMode());
  }
}
