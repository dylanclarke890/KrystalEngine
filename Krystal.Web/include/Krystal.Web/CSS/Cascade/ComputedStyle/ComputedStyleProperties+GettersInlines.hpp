#pragma once

#ifndef KRYS_COMPUTED_STYLE_PROPERTIES_GETTERS_INLINES_INCLUDE_TRAP
  #error "Please do not include this file anywhere except from ComputedStyle+GettersInlines.hpp."
#endif

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleProperties+GettersCustomInlines.hpp"

namespace krys::web::css
{
  inline css::computed::ColorScheme ComputedStyleProperties::ColorScheme() const noexcept
  {
    return ColorAdjustInheritedData().ColorScheme;
  }

  inline bool ComputedStyleProperties::HasExplicitlySetColorScheme() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetColorScheme;
  }

  inline css::computed::MathDepth ComputedStyleProperties::MathDepth() const noexcept
  {
    return MathMLInheritedData().MathDepth;
  }

  inline css::computed::RubyPosition ComputedStyleProperties::RubyPosition() const noexcept
  {
    return RubyInheritedData().RubyPosition;
  }

  inline bool ComputedStyleProperties::HasExplicitlySetWritingMode() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetWritingMode;
  }

  inline css::computed::Appearance ComputedStyleProperties::Appearance() const noexcept
  {
    return UINonInheritedData().Appearance;
  }

  inline bool ComputedStyleProperties::HasExplicitlySetDirection() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetDirection;
  }

  constexpr css::computed::Display ComputedStyleProperties::Display() const noexcept
  {
    return DisplayNonInheritedData().EffectiveDisplay;
  }

  inline css::computed::Zoom ComputedStyleProperties::Zoom() const noexcept
  {
    return ViewportNonInheritedData().Zoom;
  }

  inline const css::computed::LetterSpacing &ComputedStyleProperties::ComputedLetterSpacing() const noexcept
  {
    return FontsInheritedData().FontData->LetterSpacing;
  }

  inline const css::computed::WordSpacing &ComputedStyleProperties::ComputedWordSpacing() const noexcept
  {
    return FontsInheritedData().FontData->WordSpacing;
  }

  inline const css::computed::AccentColor &ComputedStyleProperties::AccentColor() const noexcept
  {
    return UIInheritedData().AccentColor;
  }

  inline css::computed::AlignContent ComputedStyleProperties::AlignContent() const noexcept
  {
    return AlignNonInheritedData().AlignContent;
  }

  inline css::computed::AlignItems ComputedStyleProperties::AlignItems() const noexcept
  {
    return AlignNonInheritedData().AlignItems;
  }

  inline css::computed::AlignSelf ComputedStyleProperties::AlignSelf() const noexcept
  {
    return AlignNonInheritedData().AlignSelf;
  }

  inline css::computed::AlignmentBaseline ComputedStyleProperties::AlignmentBaseline() const noexcept
  {
    return InlineNonInheritedData().AlignmentBaseline;
  }

  inline const css::computed::AnchorName &ComputedStyleProperties::AnchorNames() const noexcept
  {
    return AnchorPositionNonInheritedData().AnchorNames;
  }

  inline const css::computed::NameScope &ComputedStyleProperties::AnchorScope() const noexcept
  {
    return AnchorPositionNonInheritedData().AnchorScope;
  }

  inline const css::computed::AspectRatio &ComputedStyleProperties::AspectRatio() const noexcept
  {
    return SizingNonInheritedData().AspectRatio;
  }

  inline const css::computed::Filter &ComputedStyleProperties::BackdropFilter() const noexcept
  {
    return FilterEffectsNonInheritedData().BackdropFilter;
  }

  inline css::computed::BackfaceVisibility ComputedStyleProperties::BackfaceVisibility() const noexcept
  {
    return TransformsNonInheritedData().BackfaceVisibility;
  }

  inline const css::computed::Color &ComputedStyleProperties::BackgroundColor() const noexcept
  {
    return BackgroundsNonInheritedData().BackgroundColor;
  }

  inline const css::computed::BaselineShift &ComputedStyleProperties::BaselineShift() const noexcept
  {
    return InlineNonInheritedData().BaselineShift;
  }

  inline const css::computed::BlockEllipsis &ComputedStyleProperties::BlockEllipsis() const noexcept
  {
    return OverflowInheritedData().BlockEllipsis;
  }

  inline css::computed::BlockStepAlign ComputedStyleProperties::BlockStepAlign() const noexcept
  {
    return RhythmNonInheritedData().BlockStepAlign;
  }

  inline css::computed::BlockStepInsert ComputedStyleProperties::BlockStepInsert() const noexcept
  {
    return RhythmNonInheritedData().BlockStepInsert;
  }

  inline css::computed::BlockStepRound ComputedStyleProperties::BlockStepRound() const noexcept
  {
    return RhythmNonInheritedData().BlockStepRound;
  }

  inline const css::computed::BlockStepSize &ComputedStyleProperties::BlockStepSize() const noexcept
  {
    return RhythmNonInheritedData().BlockStepSize;
  }

  inline css::computed::BorderCollapse ComputedStyleProperties::BorderCollapse() const noexcept
  {
    return TablesInheritedData().BorderCollapse;
  }

  inline const css::computed::BorderImageOutset &ComputedStyleProperties::BorderImageOutset() const noexcept
  {
    return BordersNonInheritedData().BorderImage.Outset;
  }

  inline const css::computed::BorderImageRepeat &ComputedStyleProperties::BorderImageRepeat() const noexcept
  {
    return BordersNonInheritedData().BorderImage.Repeat;
  }

  inline const css::computed::BorderImageSlice &ComputedStyleProperties::BorderImageSlice() const noexcept
  {
    return BordersNonInheritedData().BorderImage.Slice;
  }

  inline const css::computed::BorderImageSource &ComputedStyleProperties::BorderImageSource() const noexcept
  {
    return BordersNonInheritedData().BorderImage.Source;
  }

  inline const css::computed::BorderImageWidth &ComputedStyleProperties::BorderImageWidth() const noexcept
  {
    return BordersNonInheritedData().BorderImage.Width;
  }

  inline const css::computed::BorderSpacing &ComputedStyleProperties::BorderSpacing() const noexcept
  {
    return TablesInheritedData().BorderSpacing;
  }

  inline css::computed::BoxDecorationBreak ComputedStyleProperties::BoxDecorationBreak() const noexcept
  {
    return BreakNonInheritedData().BoxDecorationBreak;
  }

  inline const css::computed::BoxShadow &ComputedStyleProperties::BoxShadow() const noexcept
  {
    return BordersNonInheritedData().BoxShadow;
  }

  inline css::computed::BoxSizing ComputedStyleProperties::BoxSizing() const noexcept
  {
    return SizingNonInheritedData().BoxSizing;
  }

  inline css::computed::BreakBetween ComputedStyleProperties::BreakAfter() const noexcept
  {
    return BreakNonInheritedData().BreakAfter;
  }

  inline css::computed::BreakBetween ComputedStyleProperties::BreakBefore() const noexcept
  {
    return BreakNonInheritedData().BreakBefore;
  }

  inline css::computed::BreakInside ComputedStyleProperties::BreakInside() const noexcept
  {
    return BreakNonInheritedData().BreakInside;
  }

  inline css::computed::CaptionSide ComputedStyleProperties::CaptionSide() const noexcept
  {
    return TablesInheritedData().CaptionSide;
  }

  inline const css::computed::CaretColor &ComputedStyleProperties::CaretColor() const noexcept
  {
    return UIInheritedData().CaretColor;
  }

  inline css::computed::Clear ComputedStyleProperties::Clear() const noexcept
  {
    return CSS2NonInheritedData().Clear;
  }

  inline const css::computed::Clip &ComputedStyleProperties::Clip() const noexcept
  {
    return MaskingNonInheritedData().Clip;
  }

  inline const css::computed::ClipPath &ComputedStyleProperties::ClipPath() const noexcept
  {
    return MaskingNonInheritedData().ClipPath;
  }

  inline css::computed::ClipRule ComputedStyleProperties::ClipRule() const noexcept
  {
    return MaskingInheritedData().ClipRule;
  }

  inline bool ComputedStyleProperties::HasExplicitlySetColor() const noexcept
  {
    return _inheritedFlags.HasExplicitlySetColor;
  }

  inline css::computed::ColorInterpolation ComputedStyleProperties::ColorInterpolation() const noexcept
  {
    return SVGInheritedData().ColorInterpolation;
  }

  inline css::computed::ColorInterpolation ComputedStyleProperties::ColorInterpolationFilters() const noexcept
  {
    return FilterEffectsInheritedData().ColorInterpolationFilters;
  }

  inline css::computed::ColumnCount ComputedStyleProperties::ColumnCount() const noexcept
  {
    return MulticolNonInheritedData().ColumnCount;
  }

  inline css::computed::ColumnFill ComputedStyleProperties::ColumnFill() const noexcept
  {
    return MulticolNonInheritedData().ColumnFill;
  }

  inline const css::computed::GapGutter &ComputedStyleProperties::ColumnGap() const noexcept
  {
    return GapsNonInheritedData().ColumnGap;
  }

  inline const css::computed::Color &ComputedStyleProperties::ColumnRuleColor() const noexcept
  {
    return MulticolNonInheritedData().ColumnRuleColor;
  }

  inline css::computed::BorderStyle ComputedStyleProperties::ColumnRuleStyle() const noexcept
  {
    return MulticolNonInheritedData().ColumnRuleStyle;
  }

  inline css::computed::ColumnSpan ComputedStyleProperties::ColumnSpan() const noexcept
  {
    return MulticolNonInheritedData().ColumnSpan;
  }

  inline css::computed::ColumnWidth ComputedStyleProperties::ColumnWidth() const noexcept
  {
    return MulticolNonInheritedData().ColumnWidth;
  }

  inline css::computed::Contain ComputedStyleProperties::Contain() const noexcept
  {
    return ContainNonInheritedData().Contain;
  }

  inline const css::computed::ContainerName &ComputedStyleProperties::ContainerNames() const noexcept
  {
    return ContainNonInheritedData().ContainerNames;
  }

  inline css::computed::ContainerType ComputedStyleProperties::ContainerType() const noexcept
  {
    return ContainNonInheritedData().ContainerType;
  }

  inline const css::computed::CounterIncrement &ComputedStyleProperties::CounterIncrement() const noexcept
  {
    return ListsNonInheritedData().Counters.Increment;
  }

  inline const css::computed::CounterReset &ComputedStyleProperties::CounterReset() const noexcept
  {
    return ListsNonInheritedData().Counters.Reset;
  }

  inline const css::computed::CounterSet &ComputedStyleProperties::CounterSet() const noexcept
  {
    return ListsNonInheritedData().Counters.Set;
  }

  inline const css::computed::Content &ComputedStyleProperties::Content() const noexcept
  {
    return ContentNonInheritedData().Content;
  }

  inline css::computed::ContentVisibility ComputedStyleProperties::ContentVisibility() const noexcept
  {
    return ContainNonInheritedData().ContentVisibility;
  }

  inline css::computed::OverflowContinue ComputedStyleProperties::OverflowContinue() const noexcept
  {
    return OverflowNonInheritedData().OverflowContinue;
  }

  inline const css::computed::SVGCenterCoordinateComponent &ComputedStyleProperties::Cx() const noexcept
  {
    return SVGNonInheritedData().Cx;
  }

  inline const css::computed::SVGCenterCoordinateComponent &ComputedStyleProperties::Cy() const noexcept
  {
    return SVGNonInheritedData().Cy;
  }

  inline const css::computed::SVGPathData &ComputedStyleProperties::D() const noexcept
  {
    return SVGNonInheritedData().D;
  }

  inline css::computed::DominantBaseline ComputedStyleProperties::DominantBaseline() const noexcept
  {
    return InlineInheritedData().DominantBaseline;
  }

  inline const css::computed::DynamicRangeLimit &ComputedStyleProperties::DynamicRangeLimit() const noexcept
  {
    return ColorHDRInheritedData().DynamicRangeLimit;
  }

  inline css::computed::EmptyCells ComputedStyleProperties::EmptyCells() const noexcept
  {
    return TablesInheritedData().EmptyCells;
  }

  inline css::computed::FieldSizing ComputedStyleProperties::FieldSizing() const noexcept
  {
    return FormsNonInheritedData().FieldSizing;
  }

  inline const css::computed::SVGPaint &ComputedStyleProperties::Fill() const noexcept
  {
    return FillStrokeInheritedData().Fill;
  }

  inline css::computed::Opacity ComputedStyleProperties::FillOpacity() const noexcept
  {
    return FillStrokeInheritedData().FillOpacity;
  }

  inline css::computed::FillRule ComputedStyleProperties::FillRule() const noexcept
  {
    return FillStrokeInheritedData().FillRule;
  }

  inline const css::computed::Filter &ComputedStyleProperties::Filter() const noexcept
  {
    return FilterEffectsNonInheritedData().Filter;
  }

  inline const css::computed::FitTolerance &ComputedStyleProperties::FitTolerance() const noexcept
  {
    return GridNonInheritedData().FitTolerance;
  }

  inline const css::computed::FlexBasis &ComputedStyleProperties::FlexBasis() const noexcept
  {
    return FlexboxNonInheritedData().FlexBasis;
  }

  inline css::computed::FlexDirection ComputedStyleProperties::FlexDirection() const noexcept
  {
    return FlexboxNonInheritedData().FlexDirection;
  }

  inline css::computed::FlexGrow ComputedStyleProperties::FlexGrow() const noexcept
  {
    return FlexboxNonInheritedData().FlexGrow;
  }

  inline css::computed::FlexShrink ComputedStyleProperties::FlexShrink() const noexcept
  {
    return FlexboxNonInheritedData().FlexShrink;
  }

  inline css::computed::FlexWrap ComputedStyleProperties::FlexWrap() const noexcept
  {
    return FlexboxNonInheritedData().FlexWrap;
  }

  inline css::computed::Float ComputedStyleProperties::Floating() const noexcept
  {
    return CSS2NonInheritedData().Floating;
  }

  inline const css::computed::Color &ComputedStyleProperties::FloodColor() const noexcept
  {
    return FilterEffectsNonInheritedData().FloodColor;
  }

  inline css::computed::Opacity ComputedStyleProperties::FloodOpacity() const noexcept
  {
    return FilterEffectsNonInheritedData().FloodOpacity;
  }

  inline const css::computed::GridTrackSizes &ComputedStyleProperties::GridAutoColumns() const noexcept
  {
    return GridNonInheritedData().GridAutoColumns;
  }

  inline css::computed::GridAutoFlow ComputedStyleProperties::GridAutoFlow() const noexcept
  {
    return GridNonInheritedData().GridAutoFlow;
  }

  inline const css::computed::GridTrackSizes &ComputedStyleProperties::GridAutoRows() const noexcept
  {
    return GridNonInheritedData().GridAutoRows;
  }

  inline const css::computed::GridPosition &ComputedStyleProperties::GridItemColumnEnd() const noexcept
  {
    return GridNonInheritedData().GridItemColumnEnd;
  }

  inline const css::computed::GridPosition &ComputedStyleProperties::GridItemColumnStart() const noexcept
  {
    return GridNonInheritedData().GridItemColumnStart;
  }

  inline const css::computed::GridPosition &ComputedStyleProperties::GridItemRowEnd() const noexcept
  {
    return GridNonInheritedData().GridItemRowEnd;
  }

  inline const css::computed::GridPosition &ComputedStyleProperties::GridItemRowStart() const noexcept
  {
    return GridNonInheritedData().GridItemRowStart;
  }

  inline const css::computed::GridTemplateAreas &ComputedStyleProperties::GridTemplateAreas() const noexcept
  {
    return GridNonInheritedData().GridTemplateAreas;
  }

  inline const css::computed::GridTemplateList &ComputedStyleProperties::GridTemplateColumns() const noexcept
  {
    return GridNonInheritedData().GridTemplateColumns;
  }

  inline const css::computed::GridTemplateList &ComputedStyleProperties::GridTemplateRows() const noexcept
  {
    return GridNonInheritedData().GridTemplateRows;
  }

  inline css::computed::HangingPunctuation ComputedStyleProperties::HangingPunctuation() const noexcept
  {
    return TextInheritedData().HangingPunctuation;
  }

  inline const css::computed::HyphenateCharacter &ComputedStyleProperties::HyphenateCharacter() const noexcept
  {
    return TextInheritedData().HyphenateCharacter;
  }

  inline css::computed::HyphenateLimitChars ComputedStyleProperties::HyphenateLimitChars() const noexcept
  {
    return TextInheritedData().HyphenateLimitChars;
  }

  inline css::computed::HyphenateLimitLines ComputedStyleProperties::HyphenateLimitLines() const noexcept
  {
    return TextInheritedData().HyphenateLimitLines;
  }

  inline css::computed::Hyphens ComputedStyleProperties::Hyphens() const noexcept
  {
    return TextInheritedData().Hyphens;
  }

  inline css::computed::ImageOrientation ComputedStyleProperties::ImageOrientation() const noexcept
  {
    return ImagesInheritedData().ImageOrientation;
  }

  inline css::computed::ImageRendering ComputedStyleProperties::ImageRendering() const noexcept
  {
    return ImagesInheritedData().ImageRendering;
  }

  inline const css::computed::InitialLetter &ComputedStyleProperties::InitialLetter() const noexcept
  {
    return InlineNonInheritedData().InitialLetter;
  }

  inline css::computed::InputSecurity ComputedStyleProperties::InputSecurity() const noexcept
  {
    return FormsNonInheritedData().InputSecurity;
  }

  inline css::computed::Isolation ComputedStyleProperties::Isolation() const noexcept
  {
    return CompositingNonInheritedData().Isolation;
  }

  inline css::computed::JustifyContent ComputedStyleProperties::JustifyContent() const noexcept
  {
    return AlignNonInheritedData().JustifyContent;
  }

  inline css::computed::JustifyItems ComputedStyleProperties::JustifyItems() const noexcept
  {
    return AlignNonInheritedData().JustifyItems;
  }

  inline css::computed::JustifySelf ComputedStyleProperties::JustifySelf() const noexcept
  {
    return AlignNonInheritedData().JustifySelf;
  }

  inline const css::computed::Color &ComputedStyleProperties::LightingColor() const noexcept
  {
    return FilterEffectsNonInheritedData().LightingColor;
  }

  inline css::computed::LineBreak ComputedStyleProperties::LineBreak() const noexcept
  {
    return TextInheritedData().LineBreak;
  }

  inline css::computed::LineFitEdge ComputedStyleProperties::LineFitEdge() const noexcept
  {
    return InlineInheritedData().LineFitEdge;
  }

  inline const css::computed::LineHeight &ComputedStyleProperties::LineHeight() const noexcept
  {
    return InlineInheritedData().LineHeight;
  }

  inline const css::computed::ImageOrNone &ComputedStyleProperties::ListStyleImage() const noexcept
  {
    return ListsInheritedData().ListStyleImage;
  }

  inline css::computed::ListStylePosition ComputedStyleProperties::ListStylePosition() const noexcept
  {
    return ListsInheritedData().ListStylePosition;
  }

  inline const css::computed::ListStyleType &ComputedStyleProperties::ListStyleType() const noexcept
  {
    return ListsInheritedData().ListStyleType;
  }

  inline css::computed::MarginTrim ComputedStyleProperties::MarginTrim() const noexcept
  {
    return BoxNonInheritedData().MarginTrim;
  }

  inline const css::computed::SVGMarkerResource &ComputedStyleProperties::MarkerEnd() const noexcept
  {
    return SVGInheritedData().MarkerEnd;
  }

  inline const css::computed::SVGMarkerResource &ComputedStyleProperties::MarkerMid() const noexcept
  {
    return SVGInheritedData().MarkerMid;
  }

  inline const css::computed::SVGMarkerResource &ComputedStyleProperties::MarkerStart() const noexcept
  {
    return SVGInheritedData().MarkerStart;
  }

  inline const css::computed::MaskBorderOutset &ComputedStyleProperties::MaskBorderOutset() const noexcept
  {
    return MaskingNonInheritedData().MaskBorder.Outset;
  }

  inline const css::computed::MaskBorderRepeat &ComputedStyleProperties::MaskBorderRepeat() const noexcept
  {
    return MaskingNonInheritedData().MaskBorder.Repeat;
  }

  inline const css::computed::MaskBorderSlice &ComputedStyleProperties::MaskBorderSlice() const noexcept
  {
    return MaskingNonInheritedData().MaskBorder.Slice;
  }

  inline const css::computed::MaskBorderSource &ComputedStyleProperties::MaskBorderSource() const noexcept
  {
    return MaskingNonInheritedData().MaskBorder.Source;
  }

  inline const css::computed::MaskBorderWidth &ComputedStyleProperties::MaskBorderWidth() const noexcept
  {
    return MaskingNonInheritedData().MaskBorder.Width;
  }

  inline css::computed::MaskType ComputedStyleProperties::MaskType() const noexcept
  {
    return MaskingNonInheritedData().MaskType;
  }

  inline css::computed::MathShift ComputedStyleProperties::MathShift() const noexcept
  {
    return MathMLInheritedData().MathShift;
  }

  inline css::computed::MathStyle ComputedStyleProperties::MathStyle() const noexcept
  {
    return MathMLInheritedData().MathStyle;
  }

  inline css::computed::MaxLines ComputedStyleProperties::MaxLines() const noexcept
  {
    return OverflowNonInheritedData().MaxLines;
  }

  inline css::computed::MixBlendMode ComputedStyleProperties::MixBlendMode() const noexcept
  {
    return CompositingNonInheritedData().MixBlendMode;
  }

  inline css::computed::ObjectFit ComputedStyleProperties::ObjectFit() const noexcept
  {
    return ImagesNonInheritedData().ObjectFit;
  }

  inline const css::computed::ObjectPosition &ComputedStyleProperties::ObjectPosition() const noexcept
  {
    return ImagesNonInheritedData().ObjectPosition;
  }

  inline const css::computed::OffsetAnchor &ComputedStyleProperties::OffsetAnchor() const noexcept
  {
    return MotionNonInheritedData().OffsetAnchor;
  }

  inline const css::computed::OffsetDistance &ComputedStyleProperties::OffsetDistance() const noexcept
  {
    return MotionNonInheritedData().OffsetDistance;
  }

  inline const css::computed::OffsetPath &ComputedStyleProperties::OffsetPath() const noexcept
  {
    return MotionNonInheritedData().OffsetPath;
  }

  inline const css::computed::OffsetPosition &ComputedStyleProperties::OffsetPosition() const noexcept
  {
    return MotionNonInheritedData().OffsetPosition;
  }

  inline const css::computed::OffsetRotate &ComputedStyleProperties::OffsetRotate() const noexcept
  {
    return MotionNonInheritedData().OffsetRotate;
  }

  inline css::computed::Opacity ComputedStyleProperties::Opacity() const noexcept
  {
    return ColorNonInheritedData().Opacity;
  }

  inline css::computed::Order ComputedStyleProperties::Order() const noexcept
  {
    return DisplayNonInheritedData().Order;
  }

  inline css::computed::Orphans ComputedStyleProperties::Orphans() const noexcept
  {
    return BreakInheritedData().Orphans;
  }

  inline const css::computed::Color &ComputedStyleProperties::OutlineColor() const noexcept
  {
    return UINonInheritedData().OutlineColor;
  }

  inline css::computed::OutlineStyle ComputedStyleProperties::OutlineStyle() const noexcept
  {
    return UINonInheritedData().OutlineStyle;
  }

  inline css::computed::OverflowAnchor ComputedStyleProperties::OverflowAnchor() const noexcept
  {
    return ScrollAnchoringNonInheritedData().OverflowAnchor;
  }

  inline css::computed::OverflowWrap ComputedStyleProperties::OverflowWrap() const noexcept
  {
    return TextInheritedData().OverflowWrap;
  }

  inline css::computed::Overlay ComputedStyleProperties::Overlay() const noexcept
  {
    return PositionNonInheritedData().Overlay;
  }

  inline css::computed::PaintOrder ComputedStyleProperties::PaintOrder() const noexcept
  {
    return SVGInheritedData().PaintOrder;
  }

  inline const css::computed::Perspective &ComputedStyleProperties::Perspective() const noexcept
  {
    return TransformsNonInheritedData().Perspective;
  }

  inline const css::computed::PerspectiveOrigin &ComputedStyleProperties::PerspectiveOrigin() const noexcept
  {
    return TransformsNonInheritedData().PerspectiveOrigin;
  }

  inline css::computed::PointerEvents ComputedStyleProperties::PointerEvents() const noexcept
  {
    return UIInheritedData().PointerEvents;
  }

  inline css::computed::PositionType ComputedStyleProperties::Position() const noexcept
  {
    return PositionNonInheritedData().Position;
  }

  inline const css::computed::PositionAnchor &ComputedStyleProperties::PositionAnchor() const noexcept
  {
    return AnchorPositionNonInheritedData().PositionAnchor;
  }

  inline css::computed::PositionArea ComputedStyleProperties::PositionArea() const noexcept
  {
    return AnchorPositionNonInheritedData().PositionArea;
  }

  inline const css::computed::PositionTryFallbacks &
    ComputedStyleProperties::PositionTryFallbacks() const noexcept
  {
    return AnchorPositionNonInheritedData().PositionTryFallbacks;
  }

  inline css::computed::PositionTryOrder ComputedStyleProperties::PositionTryOrder() const noexcept
  {
    return AnchorPositionNonInheritedData().PositionTryOrder;
  }

  inline css::computed::PositionVisibility ComputedStyleProperties::PositionVisibility() const noexcept
  {
    return AnchorPositionNonInheritedData().PositionVisibility;
  }

  inline css::computed::PrintColorAdjust ComputedStyleProperties::PrintColorAdjust() const noexcept
  {
    return ColorAdjustInheritedData().PrintColorAdjust;
  }

  inline const css::computed::Quotes &ComputedStyleProperties::Quotes() const noexcept
  {
    return ContentInheritedData().Quotes;
  }

  inline const css::computed::SVGRadius &ComputedStyleProperties::R() const noexcept
  {
    return SVGNonInheritedData().R;
  }

  inline css::computed::Resize ComputedStyleProperties::Resize() const noexcept
  {
    return UINonInheritedData().Resize;
  }

  inline const css::computed::Rotate &ComputedStyleProperties::Rotate() const noexcept
  {
    return TransformsNonInheritedData().Rotate;
  }

  inline const css::computed::GapGutter &ComputedStyleProperties::RowGap() const noexcept
  {
    return GapsNonInheritedData().RowGap;
  }

  inline css::computed::RubyAlign ComputedStyleProperties::RubyAlign() const noexcept
  {
    return RubyInheritedData().RubyAlign;
  }

  inline css::computed::RubyOverhang ComputedStyleProperties::RubyOverhang() const noexcept
  {
    return RubyInheritedData().RubyOverhang;
  }

  inline const css::computed::SVGRadiusComponent &ComputedStyleProperties::Rx() const noexcept
  {
    return SVGNonInheritedData().Rx;
  }

  inline const css::computed::SVGRadiusComponent &ComputedStyleProperties::Ry() const noexcept
  {
    return SVGNonInheritedData().Ry;
  }

  inline const css::computed::Scale &ComputedStyleProperties::Scale() const noexcept
  {
    return TransformsNonInheritedData().Scale;
  }

  inline css::computed::ScrollBehavior ComputedStyleProperties::ScrollBehavior() const noexcept
  {
    return OverflowNonInheritedData().ScrollBehavior;
  }

  inline const css::computed::ScrollSnapAlign &ComputedStyleProperties::ScrollSnapAlign() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollSnapAlign;
  }

  inline css::computed::ScrollSnapStop ComputedStyleProperties::ScrollSnapStop() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollSnapStop;
  }

  inline const css::computed::ScrollSnapType &ComputedStyleProperties::ScrollSnapType() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollSnapType;
  }

  inline const css::computed::ProgressTimelineAxes &
    ComputedStyleProperties::ScrollTimelineAxes() const noexcept
  {
    return ScrollAnimationsNonInheritedData().ScrollTimelineAxes;
  }

  inline const css::computed::ProgressTimelineNames &
    ComputedStyleProperties::ScrollTimelineNames() const noexcept
  {
    return ScrollAnimationsNonInheritedData().ScrollTimelineNames;
  }

  inline const css::computed::ScrollbarColor &ComputedStyleProperties::ScrollbarColor() const noexcept
  {
    return ScrollbarsInheritedData().ScrollbarColor;
  }

  inline const css::computed::ScrollbarGutter &ComputedStyleProperties::ScrollbarGutter() const noexcept
  {
    return OverflowNonInheritedData().ScrollbarGutter;
  }

  inline css::computed::ScrollbarWidth ComputedStyleProperties::ScrollbarWidth() const noexcept
  {
    return ScrollbarsNonInheritedData().ScrollbarWidth;
  }

  inline css::computed::ShapeImageThreshold ComputedStyleProperties::ShapeImageThreshold() const noexcept
  {
    return ShapesNonInheritedData().ShapeImageThreshold;
  }

  inline const css::computed::ShapeMargin &ComputedStyleProperties::ShapeMargin() const noexcept
  {
    return ShapesNonInheritedData().ShapeMargin;
  }

  inline const css::computed::ShapeOutside &ComputedStyleProperties::ShapeOutside() const noexcept
  {
    return ShapesNonInheritedData().ShapeOutside;
  }

  inline css::computed::ShapeRendering ComputedStyleProperties::ShapeRendering() const noexcept
  {
    return SVGInheritedData().ShapeRendering;
  }

  inline css::computed::SpeakAs ComputedStyleProperties::SpeakAs() const noexcept
  {
    return SpeechInheritedData().SpeakAs;
  }

  inline const css::computed::Color &ComputedStyleProperties::StopColor() const noexcept
  {
    return SVGNonInheritedData().StopColor;
  }

  inline css::computed::Opacity ComputedStyleProperties::StopOpacity() const noexcept
  {
    return SVGNonInheritedData().StopOpacity;
  }

  inline const css::computed::SVGPaint &ComputedStyleProperties::Stroke() const noexcept
  {
    return FillStrokeInheritedData().Stroke;
  }

  inline const css::computed::Color &ComputedStyleProperties::StrokeColor() const noexcept
  {
    return FillStrokeInheritedData().StrokeColor;
  }

  inline bool ComputedStyleProperties::HasExplicitlySetStrokeColor() const noexcept
  {
    return _inheritedData->HasExplicitlySetStrokeColor;
  }

  inline const css::computed::StrokeDasharray &ComputedStyleProperties::StrokeDashArray() const noexcept
  {
    return FillStrokeInheritedData().StrokeDashArray;
  }

  inline const css::computed::StrokeDashoffset &ComputedStyleProperties::StrokeDashOffset() const noexcept
  {
    return FillStrokeInheritedData().StrokeDashOffset;
  }

  inline css::computed::StrokeLinecap ComputedStyleProperties::StrokeLinecap() const noexcept
  {
    return FillStrokeInheritedData().StrokeLinecap;
  }

  inline css::computed::StrokeLinejoin ComputedStyleProperties::StrokeLinejoin() const noexcept
  {
    return FillStrokeInheritedData().StrokeLinejoin;
  }

  inline css::computed::StrokeMiterlimit ComputedStyleProperties::StrokeMiterLimit() const noexcept
  {
    return FillStrokeInheritedData().StrokeMiterLimit;
  }

  inline css::computed::Opacity ComputedStyleProperties::StrokeOpacity() const noexcept
  {
    return FillStrokeInheritedData().StrokeOpacity;
  }

  inline const css::computed::StrokeWidth &ComputedStyleProperties::StrokeWidth() const noexcept
  {
    return FillStrokeInheritedData().StrokeWidth;
  }

  inline bool ComputedStyleProperties::HasExplicitlySetStrokeWidth() const noexcept
  {
    return _inheritedData->HasExplicitlySetStrokeWidth;
  }

  inline const css::computed::TabSize &ComputedStyleProperties::TabSize() const noexcept
  {
    return TextInheritedData().TabSize;
  }

  inline css::computed::TableLayout ComputedStyleProperties::TableLayout() const noexcept
  {
    return TablesNonInheritedData().TableLayout;
  }

  inline css::computed::TextAlign ComputedStyleProperties::TextAlign() const noexcept
  {
    return TextInheritedData().TextAlign;
  }

  inline css::computed::TextAlignLast ComputedStyleProperties::TextAlignLast() const noexcept
  {
    return TextInheritedData().TextAlignLast;
  }

  inline css::computed::TextAnchor ComputedStyleProperties::TextAnchor() const noexcept
  {
    return SVGInheritedData().TextAnchor;
  }

  inline css::computed::TextBoxEdge ComputedStyleProperties::TextBoxEdge() const noexcept
  {
    return InlineInheritedData().TextBoxEdge;
  }

  inline css::computed::TextBoxTrim ComputedStyleProperties::TextBoxTrim() const noexcept
  {
    return InlineNonInheritedData().TextBoxTrim;
  }

  inline css::computed::TextCombineUpright ComputedStyleProperties::TextCombine() const noexcept
  {
    return WritingModesInheritedData().TextCombine;
  }

  inline const css::computed::Color &ComputedStyleProperties::TextDecorationColor() const noexcept
  {
    return TextDecorationNonInheritedData().TextDecorationColor;
  }

  inline css::computed::TextDecorationLine ComputedStyleProperties::TextDecorationLine() const noexcept
  {
    return TextDecorationNonInheritedData().TextDecorationLine;
  }

  inline css::computed::TextDecorationSkipInk ComputedStyleProperties::TextDecorationSkipInk() const noexcept
  {
    return TextDecorationInheritedData().TextDecorationSkipInk;
  }

  inline css::computed::TextDecorationStyle ComputedStyleProperties::TextDecorationStyle() const noexcept
  {
    return TextDecorationNonInheritedData().TextDecorationStyle;
  }

  inline const css::computed::TextDecorationThickness &
    ComputedStyleProperties::TextDecorationThickness() const noexcept
  {
    return TextDecorationNonInheritedData().TextDecorationThickness;
  }

  inline const css::computed::Color &ComputedStyleProperties::TextEmphasisColor() const noexcept
  {
    return TextDecorationInheritedData().TextEmphasisColor;
  }

  inline css::computed::TextEmphasisPosition ComputedStyleProperties::TextEmphasisPosition() const noexcept
  {
    return TextDecorationInheritedData().TextEmphasisPosition;
  }

  inline const css::computed::TextEmphasisStyle &ComputedStyleProperties::TextEmphasisStyle() const noexcept
  {
    return TextDecorationInheritedData().TextEmphasisStyle;
  }

  inline css::computed::TextGroupAlign ComputedStyleProperties::TextGroupAlign() const noexcept
  {
    return TextNonInheritedData().TextGroupAlign;
  }

  inline const css::computed::TextIndent &ComputedStyleProperties::TextIndent() const noexcept
  {
    return TextInheritedData().TextIndent;
  }

  inline css::computed::TextJustify ComputedStyleProperties::TextJustify() const noexcept
  {
    return TextInheritedData().TextJustify;
  }

  inline css::computed::TextOverflow ComputedStyleProperties::TextOverflow() const noexcept
  {
    return OverflowNonInheritedData().TextOverflow;
  }

  inline const css::computed::TextShadow &ComputedStyleProperties::TextShadow() const noexcept
  {
    return TextDecorationInheritedData().TextShadow;
  }

  inline css::computed::TextTransform ComputedStyleProperties::TextTransform() const noexcept
  {
    return TextInheritedData().TextTransform;
  }

  inline const css::computed::TextUnderlineOffset &
    ComputedStyleProperties::TextUnderlineOffset() const noexcept
  {
    return TextDecorationInheritedData().TextUnderlineOffset;
  }

  inline css::computed::TextUnderlinePosition ComputedStyleProperties::TextUnderlinePosition() const noexcept
  {
    return TextDecorationInheritedData().TextUnderlinePosition;
  }

  inline css::computed::TextWrapMode ComputedStyleProperties::TextWrapMode() const noexcept
  {
    return TextInheritedData().TextWrapMode;
  }

  inline css::computed::TextWrapStyle ComputedStyleProperties::TextWrapStyle() const noexcept
  {
    return TextInheritedData().TextWrapStyle;
  }

  inline const css::computed::NameScope &ComputedStyleProperties::TimelineScope() const noexcept
  {
    return ScrollAnimationsNonInheritedData().TimelineScope;
  }

  inline css::computed::TouchAction ComputedStyleProperties::TouchAction() const noexcept
  {
    return PointerEventsNonInheritedData().TouchAction;
  }

  inline const css::computed::Transform &ComputedStyleProperties::Transform() const noexcept
  {
    return TransformsNonInheritedData().Transform;
  }

  inline css::computed::TransformBox ComputedStyleProperties::TransformBox() const noexcept
  {
    return TransformsNonInheritedData().TransformBox;
  }

  inline const css::computed::TransformOrigin &ComputedStyleProperties::TransformOrigin() const noexcept
  {
    return TransformsNonInheritedData().TransformOrigin;
  }

  inline css::computed::TransformStyle ComputedStyleProperties::TransformStyle3D() const noexcept
  {
    return TransformsNonInheritedData().TransformStyle3D;
  }

  inline const css::computed::Translate &ComputedStyleProperties::Translate() const noexcept
  {
    return TransformsNonInheritedData().Translate;
  }

  inline css::computed::UnicodeBidi ComputedStyleProperties::UnicodeBidi() const noexcept
  {
    return WritingModesNonInheritedData().UnicodeBidi;
  }

  inline css::computed::UserSelect ComputedStyleProperties::UserSelect() const noexcept
  {
    return UIInheritedData().UserSelect;
  }

  inline css::computed::VectorEffect ComputedStyleProperties::VectorEffect() const noexcept
  {
    return SVGNonInheritedData().VectorEffect;
  }

  inline const css::computed::VerticalAlign &ComputedStyleProperties::VerticalAlign() const noexcept
  {
    return InlineNonInheritedData().VerticalAlign;
  }

  inline const css::computed::ProgressTimelineAxes &ComputedStyleProperties::ViewTimelineAxes() const noexcept
  {
    return ScrollAnimationsNonInheritedData().ViewTimelineAxes;
  }

  inline const css::computed::ViewTimelineInset &ComputedStyleProperties::ViewTimelineInsets() const noexcept
  {
    return ScrollAnimationsNonInheritedData().ViewTimelineInsets;
  }

  inline const css::computed::ProgressTimelineNames &
    ComputedStyleProperties::ViewTimelineNames() const noexcept
  {
    return ScrollAnimationsNonInheritedData().ViewTimelineNames;
  }

  inline css::computed::Visibility ComputedStyleProperties::Visibility() const noexcept
  {
    return static_cast<css::computed::Visibility>(_inheritedFlags.Visibility);
  }

  inline css::computed::WhiteSpaceCollapse ComputedStyleProperties::WhiteSpaceCollapse() const noexcept
  {
    return TextInheritedData().WhiteSpaceCollapse;
  }

  inline css::computed::Widows ComputedStyleProperties::Widows() const noexcept
  {
    return BreakInheritedData().Widows;
  }

  inline const css::computed::WillChange &ComputedStyleProperties::WillChange() const noexcept
  {
    return WillChangeNonInheritedData().WillChange;
  }

  inline css::computed::WordBreak ComputedStyleProperties::WordBreak() const noexcept
  {
    return TextInheritedData().WordBreak;
  }

  inline const css::computed::SVGCoordinateComponent &ComputedStyleProperties::X() const noexcept
  {
    return SVGNonInheritedData().X;
  }

  inline const css::computed::SVGCoordinateComponent &ComputedStyleProperties::Y() const noexcept
  {
    return SVGNonInheritedData().Y;
  }

  inline css::computed::ZIndex ComputedStyleProperties::SpecifiedZIndex() const noexcept
  {
    return CSS2NonInheritedData().SpecifiedZIndex;
  }

  inline css::computed::TextDecorationLine
    ComputedStyleProperties::TextDecorationLineInEffect() const noexcept
  {
    return UsedTextDecorationInheritedData().TextDecorationLineInEffect;
  }

  inline css::computed::TextSecurity ComputedStyleProperties::TextSecurity() const noexcept
  {
    return TextInheritedData().TextSecurity;
  }

  inline css::computed::UserDrag ComputedStyleProperties::UserDrag() const noexcept
  {
    return UINonInheritedData().UserDrag;
  }

  inline css::computed::UserModify ComputedStyleProperties::UserModify() const noexcept
  {
    return UIInheritedData().UserModify;
  }

  inline const css::computed::Color &ComputedStyleProperties::BorderBottomColor() const noexcept
  {
    return BordersNonInheritedData().BorderBottom.Color;
  }

  inline const css::computed::BorderRadiusValue &
    ComputedStyleProperties::BorderBottomLeftRadius() const noexcept
  {
    return BordersNonInheritedData().BorderRadii.BottomLeft();
  }

  inline bool ComputedStyleProperties::HasExplicitlySetBorderBottomLeftRadius() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetBorderBottomLeftRadius;
  }

  inline const css::computed::BorderRadiusValue &
    ComputedStyleProperties::BorderBottomRightRadius() const noexcept
  {
    return BordersNonInheritedData().BorderRadii.BottomRight();
  }

  inline bool ComputedStyleProperties::HasExplicitlySetBorderBottomRightRadius() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetBorderBottomRightRadius;
  }

  inline css::computed::BorderStyle ComputedStyleProperties::BorderBottomStyle() const noexcept
  {
    return BordersNonInheritedData().BorderBottom.Style;
  }

  inline const css::computed::Color &ComputedStyleProperties::BorderLeftColor() const noexcept
  {
    return BordersNonInheritedData().BorderLeft.Color;
  }

  inline css::computed::BorderStyle ComputedStyleProperties::BorderLeftStyle() const noexcept
  {
    return BordersNonInheritedData().BorderLeft.Style;
  }

  inline const css::computed::Color &ComputedStyleProperties::BorderRightColor() const noexcept
  {
    return BordersNonInheritedData().BorderRight.Color;
  }

  inline css::computed::BorderStyle ComputedStyleProperties::BorderRightStyle() const noexcept
  {
    return BordersNonInheritedData().BorderRight.Style;
  }

  inline const css::computed::Color &ComputedStyleProperties::BorderTopColor() const noexcept
  {
    return BordersNonInheritedData().BorderTop.Color;
  }

  inline const css::computed::BorderRadiusValue &ComputedStyleProperties::BorderTopLeftRadius() const noexcept
  {
    return BordersNonInheritedData().BorderRadii.TopLeft();
  }

  inline bool ComputedStyleProperties::HasExplicitlySetBorderTopLeftRadius() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetBorderTopLeftRadius;
  }

  inline const css::computed::BorderRadiusValue &
    ComputedStyleProperties::BorderTopRightRadius() const noexcept
  {
    return BordersNonInheritedData().BorderRadii.TopRight();
  }

  inline bool ComputedStyleProperties::HasExplicitlySetBorderTopRightRadius() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetBorderTopRightRadius;
  }

  inline css::computed::BorderStyle ComputedStyleProperties::BorderTopStyle() const noexcept
  {
    return BordersNonInheritedData().BorderTop.Style;
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::Bottom() const noexcept
  {
    return PositionNonInheritedData().Inset->Bottom();
  }

  inline const css::computed::ContainIntrinsicSize &
    ComputedStyleProperties::ContainIntrinsicHeight() const noexcept
  {
    return SizingNonInheritedData().ContainIntrinsicHeight;
  }

  inline const css::computed::ContainIntrinsicSize &
    ComputedStyleProperties::ContainIntrinsicWidth() const noexcept
  {
    return SizingNonInheritedData().ContainIntrinsicWidth;
  }

  inline const css::computed::CornerShapeValue &
    ComputedStyleProperties::CornerBottomLeftShape() const noexcept
  {
    return BordersNonInheritedData().CornerShapes.BottomLeft();
  }

  inline const css::computed::CornerShapeValue &
    ComputedStyleProperties::CornerBottomRightShape() const noexcept
  {
    return BordersNonInheritedData().CornerShapes.BottomRight();
  }

  inline const css::computed::CornerShapeValue &ComputedStyleProperties::CornerTopLeftShape() const noexcept
  {
    return BordersNonInheritedData().CornerShapes.TopLeft();
  }

  inline const css::computed::CornerShapeValue &ComputedStyleProperties::CornerTopRightShape() const noexcept
  {
    return BordersNonInheritedData().CornerShapes.TopRight();
  }

  inline const css::computed::PreferredSize &ComputedStyleProperties::Height() const noexcept
  {
    return SizingNonInheritedData().Height;
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::Left() const noexcept
  {
    return PositionNonInheritedData().Inset->Left();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginBottom() const noexcept
  {
    return BoxNonInheritedData().Margin->Bottom();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginLeft() const noexcept
  {
    return BoxNonInheritedData().Margin->Left();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginRight() const noexcept
  {
    return BoxNonInheritedData().Margin->Right();
  }

  inline const css::computed::MarginEdge &ComputedStyleProperties::MarginTop() const noexcept
  {
    return BoxNonInheritedData().Margin->Top();
  }

  inline const css::computed::MaximumSize &ComputedStyleProperties::MaxHeight() const noexcept
  {
    return SizingNonInheritedData().MaxHeight;
  }

  inline const css::computed::MaximumSize &ComputedStyleProperties::MaxWidth() const noexcept
  {
    return SizingNonInheritedData().MaxWidth;
  }

  inline const css::computed::MinimumSize &ComputedStyleProperties::MinHeight() const noexcept
  {
    return SizingNonInheritedData().MinHeight;
  }

  inline const css::computed::MinimumSize &ComputedStyleProperties::MinWidth() const noexcept
  {
    return SizingNonInheritedData().MinWidth;
  }

  inline css::computed::Overflow ComputedStyleProperties::OverflowX() const noexcept
  {
    return OverflowNonInheritedData().OverflowX;
  }

  inline css::computed::Overflow ComputedStyleProperties::OverflowY() const noexcept
  {
    return OverflowNonInheritedData().OverflowY;
  }

  inline css::computed::OverscrollBehavior ComputedStyleProperties::OverscrollBehaviorX() const noexcept
  {
    return OverscrollNonInheritedData().OverscrollBehaviorX;
  }

  inline css::computed::OverscrollBehavior ComputedStyleProperties::OverscrollBehaviorY() const noexcept
  {
    return OverscrollNonInheritedData().OverscrollBehaviorY;
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingBottom() const noexcept
  {
    return BoxNonInheritedData().Padding->Bottom();
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingLeft() const noexcept
  {
    return BoxNonInheritedData().Padding->Left();
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingRight() const noexcept
  {
    return BoxNonInheritedData().Padding->Right();
  }

  inline const css::computed::PaddingEdge &ComputedStyleProperties::PaddingTop() const noexcept
  {
    return BoxNonInheritedData().Padding->Top();
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::Right() const noexcept
  {
    return PositionNonInheritedData().Inset->Right();
  }

  inline const css::computed::ScrollMarginEdge &ComputedStyleProperties::ScrollMarginBottom() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollMargin->Bottom();
  }

  inline const css::computed::ScrollMarginEdge &ComputedStyleProperties::ScrollMarginLeft() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollMargin->Left();
  }

  inline const css::computed::ScrollMarginEdge &ComputedStyleProperties::ScrollMarginRight() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollMargin->Right();
  }

  inline const css::computed::ScrollMarginEdge &ComputedStyleProperties::ScrollMarginTop() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollMargin->Top();
  }

  inline const css::computed::ScrollPaddingEdge &ComputedStyleProperties::ScrollPaddingBottom() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollPadding->Bottom();
  }

  inline const css::computed::ScrollPaddingEdge &ComputedStyleProperties::ScrollPaddingLeft() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollPadding->Left();
  }

  inline const css::computed::ScrollPaddingEdge &ComputedStyleProperties::ScrollPaddingRight() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollPadding->Right();
  }

  inline const css::computed::ScrollPaddingEdge &ComputedStyleProperties::ScrollPaddingTop() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollPadding->Top();
  }

  inline const css::computed::InsetEdge &ComputedStyleProperties::Top() const noexcept
  {
    return PositionNonInheritedData().Inset->Top();
  }

  inline const css::computed::PreferredSize &ComputedStyleProperties::Width() const noexcept
  {
    return SizingNonInheritedData().Width;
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
