#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Paint/BlendMode.hpp"
#include "Krystal.Paint/StrokeStyle.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Text/TextDirection.hpp"
#include "Krystal.Web/CSS/Align/Computed/AlignContent.hpp"
#include "Krystal.Web/CSS/Align/Computed/AlignItems.hpp"
#include "Krystal.Web/CSS/Align/Computed/AlignSelf.hpp"
#include "Krystal.Web/CSS/Align/Computed/JustifyContent.hpp"
#include "Krystal.Web/CSS/Align/Computed/JustifyItems.hpp"
#include "Krystal.Web/CSS/Align/Computed/JustifySelf.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/AnchorName.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/NameScope.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryFallbacks.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryOrder.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionVisibility.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageOutset.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageRepeat.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageSlice.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageSource.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageWidth.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderRadius.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderStyle.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BoxShadow.hpp"
#include "Krystal.Web/CSS/Borders/Computed/CornerShapeValue.hpp"
#include "Krystal.Web/CSS/Borders/Computed/LineWidth.hpp"
#include "Krystal.Web/CSS/Box/Computed/Margin.hpp"
#include "Krystal.Web/CSS/Box/Computed/MarginTrim.hpp"
#include "Krystal.Web/CSS/Box/Computed/Padding.hpp"
#include "Krystal.Web/CSS/Break/Computed/BoxDecorationBreak.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakBetween.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakInside.hpp"
#include "Krystal.Web/CSS/Break/Computed/Orphans.hpp"
#include "Krystal.Web/CSS/Break/Computed/Widows.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Color/Computed/ColorOrAuto.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/ColorScheme.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/PrintColorAdjust.hpp"
#include "Krystal.Web/CSS/ColorHDR/Computed/DynamicRangeLimit.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/Isolation.hpp"
#include "Krystal.Web/CSS/Contain/Computed/Contain.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContainerName.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContainerType.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContentVisibility.hpp"
#include "Krystal.Web/CSS/Content/Computed/Content.hpp"
#include "Krystal.Web/CSS/Content/Computed/Quotes.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Clear.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Float.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/ZIndex.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"
#include "Krystal.Web/CSS/Display/Computed/Order.hpp"
#include "Krystal.Web/CSS/Display/Computed/Visibility.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeDasharray.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeDashoffset.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeMiterlimit.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeWidth.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/SVGPaint.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexBasis.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexDirection.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexGrow.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexShrink.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexWrap.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontFeatureSettings.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontPalette.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSizeAdjust.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontStyle.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantAlternates.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantEastAsian.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantLigatures.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantNumeric.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariationSettings.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontWeight.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontWidth.hpp"
#include "Krystal.Web/CSS/Forms/Computed/FieldSizing.hpp"
#include "Krystal.Web/CSS/Forms/Computed/InputSecurity.hpp"
#include "Krystal.Web/CSS/Gaps/Computed/GapGutter.hpp"
#include "Krystal.Web/CSS/Grid/Computed/FitTolerance.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridAutoFlow.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridPosition.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridTemplateAreas.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridTemplateList.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridTrackSizes.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrNone.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageRendering.hpp"
#include "Krystal.Web/CSS/Images/Computed/ObjectFit.hpp"
#include "Krystal.Web/CSS/Images/Computed/ObjectPosition.hpp"
#include "Krystal.Web/CSS/Inline/Computed/AlignmentBaseline.hpp"
#include "Krystal.Web/CSS/Inline/Computed/BaselineShift.hpp"
#include "Krystal.Web/CSS/Inline/Computed/DominantBaseline.hpp"
#include "Krystal.Web/CSS/Inline/Computed/InitialLetter.hpp"
#include "Krystal.Web/CSS/Inline/Computed/LineFitEdge.hpp"
#include "Krystal.Web/CSS/Inline/Computed/LineHeight.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextBoxEdge.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextBoxTrim.hpp"
#include "Krystal.Web/CSS/Inline/Computed/VerticalAlign.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStylePosition.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Masking/Computed/Clip.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderOutset.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderRepeat.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderSlice.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderSource.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderWidth.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskType.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathDepth.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathShift.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathStyle.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetAnchor.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetDistance.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetPath.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetPosition.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetRotate.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnCount.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnFill.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnSpan.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnWidth.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/BlockEllipsis.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/MaxLines.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/Overflow.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/OverflowContinue.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/ScrollbarGutter.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/ScrollBehavior.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/TextOverflow.hpp"
#include "Krystal.Web/CSS/PointerEvents/Computed/TouchAction.hpp"
#include "Krystal.Web/CSS/Position/Computed/Inset.hpp"
#include "Krystal.Web/CSS/Position/Computed/Overlay.hpp"
#include "Krystal.Web/CSS/Position/Computed/PositionType.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepAlign.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepInsert.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepRound.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepSize.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyAlign.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyOverhang.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyPosition.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ProgressTimelineAxes.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ProgressTimelineName.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ViewTimelineInset.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarColor.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollMargin.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollPadding.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapAlign.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapStop.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapType.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/ShapeImageThreshold.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/ShapeMargin.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/ShapeOutside.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/AspectRatio.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/BoxSizing.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/ContainIntrinsicSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/MaximumSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/MinimumSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/CSS/Speech/Computed/SpeakAs.hpp"
#include "Krystal.Web/CSS/SVG/Computed/ColorInterpolation.hpp"
#include "Krystal.Web/CSS/SVG/Computed/PaintOrder.hpp"
#include "Krystal.Web/CSS/SVG/Computed/ShapeRendering.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGCenterCoordinateComponent.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGCoordinateComponent.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGMarkerResource.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGPathData.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGRadius.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGRadiusComponent.hpp"
#include "Krystal.Web/CSS/SVG/Computed/TextAnchor.hpp"
#include "Krystal.Web/CSS/SVG/Computed/VectorEffect.hpp"
#include "Krystal.Web/CSS/Tables/Computed/BorderCollapse.hpp"
#include "Krystal.Web/CSS/Tables/Computed/BorderSpacing.hpp"
#include "Krystal.Web/CSS/Tables/Computed/CaptionSide.hpp"
#include "Krystal.Web/CSS/Tables/Computed/EmptyCells.hpp"
#include "Krystal.Web/CSS/Tables/Computed/TableLayout.hpp"
#include "Krystal.Web/CSS/Text/Computed/ContentLanguage.hpp"
#include "Krystal.Web/CSS/Text/Computed/HangingPunctuation.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateCharacter.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateLimitChars.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateLimitLines.hpp"
#include "Krystal.Web/CSS/Text/Computed/Hyphens.hpp"
#include "Krystal.Web/CSS/Text/Computed/LetterSpacing.hpp"
#include "Krystal.Web/CSS/Text/Computed/LineBreak.hpp"
#include "Krystal.Web/CSS/Text/Computed/OverflowWrap.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAlign.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAlignLast.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAutospace.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextGroupAlign.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextIndent.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextJustify.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextSecurity.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextSpacingTrim.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextWrapMode.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextWrapStyle.hpp"
#include "Krystal.Web/CSS/Text/Computed/WhiteSpaceCollapse.hpp"
#include "Krystal.Web/CSS/Text/Computed/WordBreak.hpp"
#include "Krystal.Web/CSS/Text/Computed/WordSpacing.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationSkipInk.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationStyle.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationThickness.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextEmphasisPosition.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextEmphasisStyle.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextShadow.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextUnderlineOffset.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextUnderlinePosition.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/BackfaceVisibility.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Perspective.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/PerspectiveOrigin.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Rotate.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Scale.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Transform.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformBox.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformOrigin.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformStyle.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Translate.hpp"
#include "Krystal.Web/CSS/UI/Computed/Appearance.hpp"
#include "Krystal.Web/CSS/UI/Computed/Cursor.hpp"
#include "Krystal.Web/CSS/UI/Computed/OutlineStyle.hpp"
#include "Krystal.Web/CSS/UI/Computed/PointerEvents.hpp"
#include "Krystal.Web/CSS/UI/Computed/Resize.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserDrag.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserModify.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserSelect.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConstant.hpp"
#include "Krystal.Web/CSS/Viewport/Computed/Zoom.hpp"
#include "Krystal.Web/CSS/WillChange/Computed/WillChange.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/TextCombineUpright.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/UnicodeBidi.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

// Each longhand's initial value, computed. Those defined with their types come from the headers above.

namespace krys::web::css::computed
{
  KRYS_NODISCARD inline css::computed::ColorScheme InitialColorScheme() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr css::computed::MathDepth InitialMathDepth() noexcept
  {
    using namespace css::literals;
    return 0_css_number;
  }

  KRYS_NODISCARD constexpr css::computed::RubyPosition InitialRubyPosition() noexcept
  {
    return css::computed::RubyPosition::Over;
  }

  KRYS_NODISCARD constexpr web::StyleWritingMode InitialWritingMode() noexcept
  {
    return web::StyleWritingMode::HorizontalTb;
  }

  KRYS_NODISCARD constexpr css::computed::Appearance InitialAppearance() noexcept
  {
    return css::computed::Appearance::None;
  }

  KRYS_NODISCARD constexpr text::TextDirection InitialDirection() noexcept
  {
    return text::TextDirection::LTR;
  }

  KRYS_NODISCARD constexpr css::computed::Display InitialDisplay() noexcept
  {
    return css::computed::Display::Inline;
  }

  KRYS_NODISCARD inline css::computed::FontFeatureSettings InitialFontFeatureSettings() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr web::Kerning InitialFontKerning() noexcept
  {
    return web::Kerning::Auto;
  }

  KRYS_NODISCARD constexpr web::FontOpticalSizing InitialFontOpticalSizing() noexcept
  {
    return web::FontOpticalSizing::Auto;
  }

  KRYS_NODISCARD inline css::computed::FontPalette InitialFontPalette() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD inline css::computed::FontSizeAdjust InitialFontSizeAdjust() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::FontStyle InitialFontStyle() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr web::FontSynthesisLonghandValue InitialFontSynthesisSmallCaps() noexcept
  {
    return web::FontSynthesisLonghandValue::Auto;
  }

  KRYS_NODISCARD constexpr web::FontSynthesisLonghandValue InitialFontSynthesisStyle() noexcept
  {
    return web::FontSynthesisLonghandValue::Auto;
  }

  KRYS_NODISCARD constexpr web::FontSynthesisLonghandValue InitialFontSynthesisWeight() noexcept
  {
    return web::FontSynthesisLonghandValue::Auto;
  }

  KRYS_NODISCARD inline css::computed::FontVariantAlternates InitialFontVariantAlternates() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr web::FontVariantCaps InitialFontVariantCaps() noexcept
  {
    return web::FontVariantCaps::Normal;
  }

  KRYS_NODISCARD constexpr css::computed::FontVariantEastAsian InitialFontVariantEastAsian() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr web::FontVariantEmoji InitialFontVariantEmoji() noexcept
  {
    return web::FontVariantEmoji::Normal;
  }

  KRYS_NODISCARD constexpr css::computed::FontVariantLigatures InitialFontVariantLigatures() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr css::computed::FontVariantNumeric InitialFontVariantNumeric() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr web::FontVariantPosition InitialFontVariantPosition() noexcept
  {
    return web::FontVariantPosition::Normal;
  }

  KRYS_NODISCARD inline css::computed::FontVariationSettings InitialFontVariationSettings() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD inline css::computed::FontWeight InitialFontWeight() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD inline css::computed::FontWidth InitialFontWidth() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr web::TextOrientation InitialTextOrientation() noexcept
  {
    return web::TextOrientation::Mixed;
  }

  KRYS_NODISCARD constexpr web::TextRenderingMode InitialTextRendering() noexcept
  {
    return web::TextRenderingMode::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::Zoom InitialZoom() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  KRYS_NODISCARD inline css::computed::ContentLanguage InitialLocale() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::LetterSpacing InitialLetterSpacing() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr css::computed::TextAutospace InitialTextAutospace() noexcept
  {
    return css::keywords::NoAutospace {};
  }

  KRYS_NODISCARD constexpr css::computed::TextSpacingTrim InitialTextSpacingTrim() noexcept
  {
    return css::keywords::SpaceAll {};
  }

  KRYS_NODISCARD inline css::computed::WordSpacing InitialWordSpacing() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD inline css::computed::ColorOrAuto InitialAccentColor() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::AlignContent InitialAlignContent() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr css::computed::AlignItems InitialAlignItems() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr css::computed::AlignSelf InitialAlignSelf() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::AlignmentBaseline InitialAlignmentBaseline() noexcept
  {
    return css::computed::AlignmentBaseline::Baseline;
  }

  KRYS_NODISCARD inline css::computed::AnchorName InitialAnchorNames() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::NameScope InitialAnchorScope() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::AspectRatio InitialAspectRatio() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::Filter InitialBackdropFilter() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::BackfaceVisibility InitialBackfaceVisibility() noexcept
  {
    return css::computed::BackfaceVisibility::Visible;
  }

  KRYS_NODISCARD inline css::computed::Color InitialBackgroundColor() noexcept
  {
    return css::keywords::Transparent {};
  }

  KRYS_NODISCARD inline css::computed::BaselineShift InitialBaselineShift() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::BlockEllipsis InitialBlockEllipsis() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::BlockStepAlign InitialBlockStepAlign() noexcept
  {
    return css::computed::BlockStepAlign::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::BlockStepInsert InitialBlockStepInsert() noexcept
  {
    return css::computed::BlockStepInsert::MarginBox;
  }

  KRYS_NODISCARD constexpr css::computed::BlockStepRound InitialBlockStepRound() noexcept
  {
    return css::computed::BlockStepRound::Up;
  }

  KRYS_NODISCARD inline css::computed::BlockStepSize InitialBlockStepSize() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::BorderCollapse InitialBorderCollapse() noexcept
  {
    return css::computed::BorderCollapse::Separate;
  }

  KRYS_NODISCARD inline css::computed::BorderImageOutset InitialBorderImageOutset() noexcept
  {
    using namespace css::literals;
    return 0_css_number;
  }

  KRYS_NODISCARD inline css::computed::BorderImageRepeat InitialBorderImageRepeat() noexcept
  {
    return css::keywords::Stretch {};
  }

  KRYS_NODISCARD inline css::computed::BorderImageSlice InitialBorderImageSlice() noexcept
  {
    using namespace css::literals;
    return 100_css_percentage;
  }

  KRYS_NODISCARD inline css::computed::BorderImageSource InitialBorderImageSource() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::BorderImageWidth InitialBorderImageWidth() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  KRYS_NODISCARD constexpr css::computed::BorderSpacing InitialBorderSpacing() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD constexpr css::computed::BoxDecorationBreak InitialBoxDecorationBreak() noexcept
  {
    return css::computed::BoxDecorationBreak::Slice;
  }

  KRYS_NODISCARD inline css::computed::BoxShadow InitialBoxShadow() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::BoxSizing InitialBoxSizing() noexcept
  {
    return css::computed::BoxSizing::ContentBox;
  }

  KRYS_NODISCARD constexpr css::computed::BreakBetween InitialBreakAfter() noexcept
  {
    return css::computed::BreakBetween::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::BreakBetween InitialBreakBefore() noexcept
  {
    return css::computed::BreakBetween::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::BreakInside InitialBreakInside() noexcept
  {
    return css::computed::BreakInside::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::CaptionSide InitialCaptionSide() noexcept
  {
    return css::computed::CaptionSide::Top;
  }

  KRYS_NODISCARD inline css::computed::ColorOrAuto InitialCaretColor() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::Clear InitialClear() noexcept
  {
    return css::computed::Clear::None;
  }

  KRYS_NODISCARD inline css::computed::Clip InitialClip() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::ClipPath InitialClipPath() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr WindRule InitialClipRule() noexcept
  {
    return WindRule::NonZero;
  }

  KRYS_NODISCARD constexpr css::computed::ColorInterpolation InitialColorInterpolation() noexcept
  {
    return css::computed::ColorInterpolation::SRGB;
  }

  KRYS_NODISCARD constexpr css::computed::ColorInterpolation InitialColorInterpolationFilters() noexcept
  {
    return css::computed::ColorInterpolation::LinearRGB;
  }

  KRYS_NODISCARD constexpr css::computed::ColumnCount InitialColumnCount() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::ColumnFill InitialColumnFill() noexcept
  {
    return css::computed::ColumnFill::Balance;
  }

  KRYS_NODISCARD inline css::computed::GapGutter InitialColumnGap() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD inline css::computed::Color InitialColumnRuleColor() noexcept
  {
    return css::keywords::Currentcolor {};
  }

  KRYS_NODISCARD constexpr css::computed::BorderStyle InitialColumnRuleStyle() noexcept
  {
    return css::computed::BorderStyle::None;
  }

  KRYS_NODISCARD constexpr css::computed::LineWidth InitialColumnRuleWidth() noexcept
  {
    return css::keywords::Medium {};
  }

  KRYS_NODISCARD constexpr css::computed::ColumnSpan InitialColumnSpan() noexcept
  {
    return css::computed::ColumnSpan::None;
  }

  KRYS_NODISCARD constexpr css::computed::ColumnWidth InitialColumnWidth() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::Contain InitialContain() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::ContainerName InitialContainerNames() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::ContainerType InitialContainerType() noexcept
  {
    return css::computed::ContainerType::Normal;
  }

  KRYS_NODISCARD inline css::computed::Content InitialContent() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr css::computed::ContentVisibility InitialContentVisibility() noexcept
  {
    return css::computed::ContentVisibility::Visible;
  }

  KRYS_NODISCARD constexpr css::computed::OverflowContinue InitialOverflowContinue() noexcept
  {
    return css::computed::OverflowContinue::Auto;
  }

  KRYS_NODISCARD inline css::computed::Cursor InitialCursor() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::SVGCenterCoordinateComponent InitialCx() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::SVGCenterCoordinateComponent InitialCy() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::SVGPathData InitialD() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::DominantBaseline InitialDominantBaseline() noexcept
  {
    return css::computed::DominantBaseline::Auto;
  }

  KRYS_NODISCARD inline css::computed::DynamicRangeLimit InitialDynamicRangeLimit() noexcept
  {
    return css::keywords::NoLimit {};
  }

  KRYS_NODISCARD constexpr css::computed::EmptyCells InitialEmptyCells() noexcept
  {
    return css::computed::EmptyCells::Show;
  }

  KRYS_NODISCARD constexpr css::computed::FieldSizing InitialFieldSizing() noexcept
  {
    return css::computed::FieldSizing::Fixed;
  }

  KRYS_NODISCARD inline css::computed::SVGPaint InitialFill() noexcept
  {
    return css::keywords::Black {};
  }

  KRYS_NODISCARD constexpr css::computed::Opacity InitialFillOpacity() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  KRYS_NODISCARD constexpr WindRule InitialFillRule() noexcept
  {
    return WindRule::NonZero;
  }

  KRYS_NODISCARD inline css::computed::Filter InitialFilter() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::FitTolerance InitialFitTolerance() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD inline css::computed::FlexBasis InitialFlexBasis() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::FlexDirection InitialFlexDirection() noexcept
  {
    return css::computed::FlexDirection::Row;
  }

  KRYS_NODISCARD constexpr css::computed::FlexGrow InitialFlexGrow() noexcept
  {
    using namespace css::literals;
    return 0_css_number;
  }

  KRYS_NODISCARD constexpr css::computed::FlexShrink InitialFlexShrink() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  KRYS_NODISCARD constexpr css::computed::FlexWrap InitialFlexWrap() noexcept
  {
    return css::computed::FlexWrap::NoWrap;
  }

  KRYS_NODISCARD constexpr css::computed::Float InitialFloating() noexcept
  {
    return css::computed::Float::None;
  }

  KRYS_NODISCARD inline css::computed::Color InitialFloodColor() noexcept
  {
    return css::keywords::Black {};
  }

  KRYS_NODISCARD constexpr css::computed::Opacity InitialFloodOpacity() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  KRYS_NODISCARD inline css::computed::GridTrackSizes InitialGridAutoColumns() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::GridAutoFlow InitialGridAutoFlow() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD inline css::computed::GridTrackSizes InitialGridAutoRows() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::GridPosition InitialGridItemColumnEnd() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::GridPosition InitialGridItemColumnStart() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::GridPosition InitialGridItemRowEnd() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::GridPosition InitialGridItemRowStart() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::GridTemplateAreas InitialGridTemplateAreas() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::GridTemplateList InitialGridTemplateColumns() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::GridTemplateList InitialGridTemplateRows() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::HangingPunctuation InitialHangingPunctuation() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::HyphenateCharacter InitialHyphenateCharacter() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::HyphenateLimitChars InitialHyphenateLimitChars() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::HyphenateLimitLines InitialHyphenateLimitLines() noexcept
  {
    return css::keywords::NoLimit {};
  }

  KRYS_NODISCARD constexpr css::computed::Hyphens InitialHyphens() noexcept
  {
    return css::computed::Hyphens::Manual;
  }

  KRYS_NODISCARD constexpr css::computed::ImageOrientation InitialImageOrientation() noexcept
  {
    return css::computed::ImageOrientation::FromImage;
  }

  KRYS_NODISCARD constexpr css::computed::ImageRendering InitialImageRendering() noexcept
  {
    return css::computed::ImageRendering::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::InitialLetter InitialInitialLetter() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr css::computed::InputSecurity InitialInputSecurity() noexcept
  {
    return css::computed::InputSecurity::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::Isolation InitialIsolation() noexcept
  {
    return css::computed::Isolation::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::JustifyContent InitialJustifyContent() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr css::computed::JustifyItems InitialJustifyItems() noexcept
  {
    return css::keywords::Legacy {};
  }

  KRYS_NODISCARD constexpr css::computed::JustifySelf InitialJustifySelf() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::Color InitialLightingColor() noexcept
  {
    return css::keywords::White {};
  }

  KRYS_NODISCARD constexpr css::computed::LineBreak InitialLineBreak() noexcept
  {
    return css::computed::LineBreak::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::LineFitEdge InitialLineFitEdge() noexcept
  {
    return css::keywords::Leading {};
  }

  KRYS_NODISCARD inline css::computed::LineHeight InitialLineHeight() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD inline css::computed::ImageOrNone InitialListStyleImage() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::ListStylePosition InitialListStylePosition() noexcept
  {
    return css::computed::ListStylePosition::Outside;
  }

  KRYS_NODISCARD inline css::computed::ListStyleType InitialListStyleType() noexcept
  {
    return css::keywords::Disc {};
  }

  KRYS_NODISCARD constexpr css::computed::MarginTrim InitialMarginTrim() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::SVGMarkerResource InitialMarkerEnd() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::SVGMarkerResource InitialMarkerMid() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::SVGMarkerResource InitialMarkerStart() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::MaskBorderOutset InitialMaskBorderOutset() noexcept
  {
    using namespace css::literals;
    return 0_css_number;
  }

  KRYS_NODISCARD inline css::computed::MaskBorderRepeat InitialMaskBorderRepeat() noexcept
  {
    return css::keywords::Stretch {};
  }

  KRYS_NODISCARD inline css::computed::MaskBorderSlice InitialMaskBorderSlice() noexcept
  {
    using namespace css::literals;
    return 0_css_number;
  }

  KRYS_NODISCARD inline css::computed::MaskBorderSource InitialMaskBorderSource() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::MaskBorderWidth InitialMaskBorderWidth() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::MaskType InitialMaskType() noexcept
  {
    return css::computed::MaskType::Luminance;
  }

  KRYS_NODISCARD constexpr css::computed::MathShift InitialMathShift() noexcept
  {
    return css::computed::MathShift::Normal;
  }

  KRYS_NODISCARD constexpr css::computed::MathStyle InitialMathStyle() noexcept
  {
    return css::computed::MathStyle::Normal;
  }

  KRYS_NODISCARD constexpr css::computed::MaxLines InitialMaxLines() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr krys::BlendMode InitialBlendMode() noexcept
  {
    return krys::BlendMode::Normal;
  }

  KRYS_NODISCARD constexpr css::computed::ObjectFit InitialObjectFit() noexcept
  {
    return css::computed::ObjectFit::Fill;
  }

  KRYS_NODISCARD inline css::computed::ObjectPosition InitialObjectPosition() noexcept
  {
    using namespace css::literals;
    return {50_css_percentage, 50_css_percentage};
  }

  KRYS_NODISCARD inline css::computed::OffsetAnchor InitialOffsetAnchor() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::OffsetDistance InitialOffsetDistance() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::OffsetPath InitialOffsetPath() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::OffsetPosition InitialOffsetPosition() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr css::computed::OffsetRotate InitialOffsetRotate() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::Opacity InitialOpacity() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  KRYS_NODISCARD constexpr css::computed::Order InitialOrder() noexcept
  {
    using namespace css::literals;
    return 0_css_number;
  }

  KRYS_NODISCARD constexpr css::computed::Orphans InitialOrphans() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::Color InitialOutlineColor() noexcept
  {
    return css::keywords::Currentcolor {};
  }

  KRYS_NODISCARD constexpr css::computed::Length<> InitialOutlineOffset() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD constexpr css::computed::OutlineStyle InitialOutlineStyle() noexcept
  {
    return css::computed::OutlineStyle::None;
  }

  KRYS_NODISCARD constexpr css::computed::LineWidth InitialOutlineWidth() noexcept
  {
    return css::keywords::Medium {};
  }

  KRYS_NODISCARD constexpr web::OverflowAnchor InitialOverflowAnchor() noexcept
  {
    return web::OverflowAnchor::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::OverflowWrap InitialOverflowWrap() noexcept
  {
    return css::computed::OverflowWrap::Normal;
  }

  KRYS_NODISCARD constexpr css::computed::Overlay InitialOverlay() noexcept
  {
    return css::computed::Overlay::None;
  }

  KRYS_NODISCARD constexpr css::computed::PaintOrder InitialPaintOrder() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD inline css::computed::Perspective InitialPerspective() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::PerspectiveOrigin InitialPerspectiveOrigin() noexcept
  {
    using namespace css::literals;
    return {50_css_percentage, 50_css_percentage};
  }

  KRYS_NODISCARD constexpr css::computed::PointerEvents InitialPointerEvents() noexcept
  {
    return css::computed::PointerEvents::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::PositionType InitialPosition() noexcept
  {
    return css::computed::PositionType::Static;
  }

  KRYS_NODISCARD inline css::computed::PositionAnchor InitialPositionAnchor() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::PositionArea InitialPositionArea() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::PositionTryFallbacks InitialPositionTryFallbacks() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::PositionTryOrder InitialPositionTryOrder() noexcept
  {
    return css::computed::PositionTryOrder::Normal;
  }

  KRYS_NODISCARD constexpr css::computed::PositionVisibility InitialPositionVisibility() noexcept
  {
    return css::keywords::AnchorsVisible {};
  }

  KRYS_NODISCARD constexpr css::computed::PrintColorAdjust InitialPrintColorAdjust() noexcept
  {
    return css::computed::PrintColorAdjust::Economy;
  }

  KRYS_NODISCARD inline css::computed::Quotes InitialQuotes() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::SVGRadius InitialR() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD constexpr css::computed::Resize InitialResize() noexcept
  {
    return css::computed::Resize::None;
  }

  KRYS_NODISCARD inline css::computed::Rotate InitialRotate() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::GapGutter InitialRowGap() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD constexpr css::computed::RubyAlign InitialRubyAlign() noexcept
  {
    return css::computed::RubyAlign::SpaceAround;
  }

  KRYS_NODISCARD constexpr css::computed::RubyOverhang InitialRubyOverhang() noexcept
  {
    return css::computed::RubyOverhang::Auto;
  }

  KRYS_NODISCARD inline css::computed::SVGRadiusComponent InitialRx() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::SVGRadiusComponent InitialRy() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::Scale InitialScale() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::ScrollBehavior InitialScrollBehavior() noexcept
  {
    return css::computed::ScrollBehavior::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::ScrollSnapAlign InitialScrollSnapAlign() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::ScrollSnapStop InitialScrollSnapStop() noexcept
  {
    return css::computed::ScrollSnapStop::Normal;
  }

  KRYS_NODISCARD constexpr css::computed::ScrollSnapType InitialScrollSnapType() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::ProgressTimelineAxes InitialScrollTimelineAxes() noexcept
  {
    return css::keywords::Block {};
  }

  KRYS_NODISCARD inline css::computed::ProgressTimelineNames InitialScrollTimelineNames() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::ScrollbarColor InitialScrollbarColor() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::ScrollbarGutter InitialScrollbarGutter() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::ScrollbarWidth InitialScrollbarWidth() noexcept
  {
    return css::computed::ScrollbarWidth::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::ShapeImageThreshold InitialShapeImageThreshold() noexcept
  {
    using namespace css::literals;
    return 0_css_number;
  }

  KRYS_NODISCARD inline css::computed::ShapeMargin InitialShapeMargin() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::ShapeOutside InitialShapeOutside() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::ShapeRendering InitialShapeRendering() noexcept
  {
    return css::computed::ShapeRendering::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::SpeakAs InitialSpeakAs() noexcept
  {
    return css::keywords::Normal {};
  }

  KRYS_NODISCARD inline css::computed::Color InitialStopColor() noexcept
  {
    return css::keywords::Black {};
  }

  KRYS_NODISCARD constexpr css::computed::Opacity InitialStopOpacity() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  KRYS_NODISCARD inline css::computed::SVGPaint InitialStroke() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::Color InitialStrokeColor() noexcept
  {
    return css::keywords::Transparent {};
  }

  KRYS_NODISCARD inline css::computed::StrokeDasharray InitialStrokeDashArray() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::StrokeDashoffset InitialStrokeDashOffset() noexcept
  {
    using namespace css::literals;
    return 0_css_number;
  }

  KRYS_NODISCARD constexpr LineCap InitialCapStyle() noexcept
  {
    return LineCap::Butt;
  }

  KRYS_NODISCARD constexpr LineJoin InitialJoinStyle() noexcept
  {
    return LineJoin::Miter;
  }

  KRYS_NODISCARD constexpr css::computed::StrokeMiterlimit InitialStrokeMiterLimit() noexcept
  {
    using namespace css::literals;
    return 4_css_number;
  }

  KRYS_NODISCARD constexpr css::computed::Opacity InitialStrokeOpacity() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  KRYS_NODISCARD inline css::computed::StrokeWidth InitialStrokeWidth() noexcept
  {
    using namespace css::literals;
    return 1_css_px;
  }

  KRYS_NODISCARD constexpr css::computed::TabSize InitialTabSize() noexcept
  {
    using namespace css::literals;
    return 8_css_number;
  }

  KRYS_NODISCARD constexpr css::computed::TableLayout InitialTableLayout() noexcept
  {
    return css::computed::TableLayout::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::TextAlign InitialTextAlign() noexcept
  {
    return css::computed::TextAlign::Start;
  }

  KRYS_NODISCARD constexpr css::computed::TextAlignLast InitialTextAlignLast() noexcept
  {
    return css::computed::TextAlignLast::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::TextAnchor InitialTextAnchor() noexcept
  {
    return css::computed::TextAnchor::Start;
  }

  KRYS_NODISCARD constexpr css::computed::TextBoxEdge InitialTextBoxEdge() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::TextBoxTrim InitialTextBoxTrim() noexcept
  {
    return css::computed::TextBoxTrim::None;
  }

  KRYS_NODISCARD constexpr css::computed::TextCombineUpright InitialTextCombine() noexcept
  {
    return css::computed::TextCombineUpright::None;
  }

  KRYS_NODISCARD inline css::computed::Color InitialTextDecorationColor() noexcept
  {
    return css::keywords::Currentcolor {};
  }

  KRYS_NODISCARD constexpr css::computed::TextDecorationLine InitialTextDecorationLine() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::TextDecorationSkipInk InitialTextDecorationSkipInk() noexcept
  {
    return css::computed::TextDecorationSkipInk::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::TextDecorationStyle InitialTextDecorationStyle() noexcept
  {
    return css::computed::TextDecorationStyle::Solid;
  }

  KRYS_NODISCARD inline css::computed::TextDecorationThickness InitialTextDecorationThickness() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::Color InitialTextEmphasisColor() noexcept
  {
    return css::keywords::Currentcolor {};
  }

  KRYS_NODISCARD constexpr css::computed::TextEmphasisPosition InitialTextEmphasisPosition() noexcept
  {
    return {css::keywords::Over {}, css::keywords::Right {}};
  }

  KRYS_NODISCARD inline css::computed::TextEmphasisStyle InitialTextEmphasisStyle() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::TextGroupAlign InitialTextGroupAlign() noexcept
  {
    return css::computed::TextGroupAlign::None;
  }

  KRYS_NODISCARD inline css::computed::TextIndent InitialTextIndent() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD constexpr css::computed::TextJustify InitialTextJustify() noexcept
  {
    return css::computed::TextJustify::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::TextOverflow InitialTextOverflow() noexcept
  {
    return css::computed::TextOverflow::Clip;
  }

  KRYS_NODISCARD inline css::computed::TextShadow InitialTextShadow() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::TextTransform InitialTextTransform() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::TextUnderlineOffset InitialTextUnderlineOffset() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::TextUnderlinePosition InitialTextUnderlinePosition() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::TextWrapMode InitialTextWrapMode() noexcept
  {
    return css::computed::TextWrapMode::Wrap;
  }

  KRYS_NODISCARD constexpr css::computed::TextWrapStyle InitialTextWrapStyle() noexcept
  {
    return css::computed::TextWrapStyle::Auto;
  }

  KRYS_NODISCARD inline css::computed::NameScope InitialTimelineScope() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::TouchAction InitialTouchAction() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::Transform InitialTransform() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::TransformBox InitialTransformBox() noexcept
  {
    return css::computed::TransformBox::ViewBox;
  }

  KRYS_NODISCARD inline css::computed::TransformOrigin InitialTransformOrigin() noexcept
  {
    using namespace css::literals;
    return {50_css_percentage, 50_css_percentage};
  }

  KRYS_NODISCARD constexpr css::computed::TransformStyle InitialTransformStyle3D() noexcept
  {
    return css::computed::TransformStyle::Flat;
  }

  KRYS_NODISCARD inline css::computed::Translate InitialTranslate() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::UnicodeBidi InitialUnicodeBidi() noexcept
  {
    return css::computed::UnicodeBidi::Normal;
  }

  KRYS_NODISCARD constexpr css::computed::UserSelect InitialUserSelect() noexcept
  {
    return css::computed::UserSelect::Text;
  }

  KRYS_NODISCARD constexpr css::computed::VectorEffect InitialVectorEffect() noexcept
  {
    return css::computed::VectorEffect::None;
  }

  KRYS_NODISCARD inline css::computed::VerticalAlign InitialVerticalAlign() noexcept
  {
    return css::keywords::Baseline {};
  }

  KRYS_NODISCARD inline css::computed::ProgressTimelineAxes InitialViewTimelineAxes() noexcept
  {
    return css::keywords::Block {};
  }

  KRYS_NODISCARD inline css::computed::ViewTimelineInset InitialViewTimelineInsets() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::ProgressTimelineNames InitialViewTimelineNames() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::Visibility InitialVisibility() noexcept
  {
    return css::computed::Visibility::Visible;
  }

  KRYS_NODISCARD constexpr css::computed::WhiteSpaceCollapse InitialWhiteSpaceCollapse() noexcept
  {
    return css::computed::WhiteSpaceCollapse::Collapse;
  }

  KRYS_NODISCARD constexpr css::computed::Widows InitialWidows() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::WillChange InitialWillChange() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::WordBreak InitialWordBreak() noexcept
  {
    return css::computed::WordBreak::Normal;
  }

  KRYS_NODISCARD inline css::computed::SVGCoordinateComponent InitialX() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::SVGCoordinateComponent InitialY() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD constexpr css::computed::ZIndex InitialSpecifiedZIndex() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::TextDecorationLine InitialTextDecorationLineInEffect() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::TextSecurity InitialTextSecurity() noexcept
  {
    return css::computed::TextSecurity::None;
  }

  KRYS_NODISCARD constexpr css::computed::UserDrag InitialUserDrag() noexcept
  {
    return css::computed::UserDrag::Auto;
  }

  KRYS_NODISCARD constexpr css::computed::UserModify InitialUserModify() noexcept
  {
    return css::computed::UserModify::ReadOnly;
  }

  KRYS_NODISCARD inline css::computed::Color InitialBorderBottomColor() noexcept
  {
    return css::keywords::Currentcolor {};
  }

  KRYS_NODISCARD inline css::computed::BorderRadiusValue InitialBorderBottomLeftRadius() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::BorderRadiusValue InitialBorderBottomRightRadius() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD constexpr css::computed::BorderStyle InitialBorderBottomStyle() noexcept
  {
    return css::computed::BorderStyle::None;
  }

  KRYS_NODISCARD constexpr css::computed::LineWidth InitialBorderBottomWidth() noexcept
  {
    return css::keywords::Medium {};
  }

  KRYS_NODISCARD inline css::computed::Color InitialBorderLeftColor() noexcept
  {
    return css::keywords::Currentcolor {};
  }

  KRYS_NODISCARD constexpr css::computed::BorderStyle InitialBorderLeftStyle() noexcept
  {
    return css::computed::BorderStyle::None;
  }

  KRYS_NODISCARD constexpr css::computed::LineWidth InitialBorderLeftWidth() noexcept
  {
    return css::keywords::Medium {};
  }

  KRYS_NODISCARD inline css::computed::Color InitialBorderRightColor() noexcept
  {
    return css::keywords::Currentcolor {};
  }

  KRYS_NODISCARD constexpr css::computed::BorderStyle InitialBorderRightStyle() noexcept
  {
    return css::computed::BorderStyle::None;
  }

  KRYS_NODISCARD constexpr css::computed::LineWidth InitialBorderRightWidth() noexcept
  {
    return css::keywords::Medium {};
  }

  KRYS_NODISCARD inline css::computed::Color InitialBorderTopColor() noexcept
  {
    return css::keywords::Currentcolor {};
  }

  KRYS_NODISCARD inline css::computed::BorderRadiusValue InitialBorderTopLeftRadius() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::BorderRadiusValue InitialBorderTopRightRadius() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD constexpr css::computed::BorderStyle InitialBorderTopStyle() noexcept
  {
    return css::computed::BorderStyle::None;
  }

  KRYS_NODISCARD constexpr css::computed::LineWidth InitialBorderTopWidth() noexcept
  {
    return css::keywords::Medium {};
  }

  KRYS_NODISCARD inline css::computed::InsetEdge InitialBottom() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::ContainIntrinsicSize InitialContainIntrinsicHeight() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::ContainIntrinsicSize InitialContainIntrinsicWidth() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD constexpr css::computed::CornerShapeValue InitialCornerBottomLeftShape() noexcept
  {
    return css::keywords::Round {};
  }

  KRYS_NODISCARD constexpr css::computed::CornerShapeValue InitialCornerBottomRightShape() noexcept
  {
    return css::keywords::Round {};
  }

  KRYS_NODISCARD constexpr css::computed::CornerShapeValue InitialCornerTopLeftShape() noexcept
  {
    return css::keywords::Round {};
  }

  KRYS_NODISCARD constexpr css::computed::CornerShapeValue InitialCornerTopRightShape() noexcept
  {
    return css::keywords::Round {};
  }

  KRYS_NODISCARD inline css::computed::PreferredSize InitialHeight() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::InsetEdge InitialLeft() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::MarginEdge InitialMarginBottom() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::MarginEdge InitialMarginLeft() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::MarginEdge InitialMarginRight() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::MarginEdge InitialMarginTop() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::MaximumSize InitialMaxHeight() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::MaximumSize InitialMaxWidth() noexcept
  {
    return css::keywords::None {};
  }

  KRYS_NODISCARD inline css::computed::MinimumSize InitialMinHeight() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::MinimumSize InitialMinWidth() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD constexpr css::computed::Overflow InitialOverflowX() noexcept
  {
    return css::computed::Overflow::Visible;
  }

  KRYS_NODISCARD constexpr css::computed::Overflow InitialOverflowY() noexcept
  {
    return css::computed::Overflow::Visible;
  }

  KRYS_NODISCARD constexpr web::OverscrollBehavior InitialOverscrollBehaviorX() noexcept
  {
    return web::OverscrollBehavior::Auto;
  }

  KRYS_NODISCARD constexpr web::OverscrollBehavior InitialOverscrollBehaviorY() noexcept
  {
    return web::OverscrollBehavior::Auto;
  }

  KRYS_NODISCARD inline css::computed::PaddingEdge InitialPaddingBottom() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::PaddingEdge InitialPaddingLeft() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::PaddingEdge InitialPaddingRight() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::PaddingEdge InitialPaddingTop() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::InsetEdge InitialRight() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::ScrollMarginEdge InitialScrollMarginBottom() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::ScrollMarginEdge InitialScrollMarginLeft() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::ScrollMarginEdge InitialScrollMarginRight() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::ScrollMarginEdge InitialScrollMarginTop() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline css::computed::ScrollPaddingEdge InitialScrollPaddingBottom() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::ScrollPaddingEdge InitialScrollPaddingLeft() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::ScrollPaddingEdge InitialScrollPaddingRight() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::ScrollPaddingEdge InitialScrollPaddingTop() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::InsetEdge InitialTop() noexcept
  {
    return css::keywords::Auto {};
  }

  KRYS_NODISCARD inline css::computed::PreferredSize InitialWidth() noexcept
  {
    return css::keywords::Auto {};
  }
}
