/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2014-2021 Google Inc. All rights reserved.
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#pragma once

#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Maths/Geometry/GeometryForward.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/Animation/Timelines/ScrollAxis.hpp"
#include "Krystal.Web/Css/Animations/Computed/AnimationDirection.hpp"
#include "Krystal.Web/Css/Animations/Computed/AnimationFillMode.hpp"
#include "Krystal.Web/Css/Animations/Computed/AnimationPlayState.hpp"
#include "Krystal.Web/Css/Backgrounds/Computed/FillAttachment.hpp"
#include "Krystal.Web/Css/Backgrounds/Computed/FillBox.hpp"
#include "Krystal.Web/Css/Borders/Computed/BorderStyle.hpp"
#include "Krystal.Web/Css/Break/Computed/BoxDecorationBreak.hpp"
#include "Krystal.Web/Css/Break/Computed/BreakBetween.hpp"
#include "Krystal.Web/Css/Break/Computed/BreakInside.hpp"
#include "Krystal.Web/Css/ColorAdjust/Computed/PrintColorAdjust.hpp"
#include "Krystal.Web/Css/Compositing/Computed/Isolation.hpp"
#include "Krystal.Web/Css/Contain/Computed/ContainerType.hpp"
#include "Krystal.Web/Css/Contain/Computed/ContentVisibility.hpp"
#include "Krystal.Web/Css/CSS2/Computed/Clear.hpp"
#include "Krystal.Web/Css/CSS2/Computed/Float.hpp"
#include "Krystal.Web/Css/Display/Computed/Display.hpp"
#include "Krystal.Web/Css/Display/Computed/Visibility.hpp"
#include "Krystal.Web/Css/Flexbox/Computed/FlexDirection.hpp"
#include "Krystal.Web/Css/Flexbox/Computed/FlexWrap.hpp"
#include "Krystal.Web/Css/Grid/Computed/GridAutoFlow.hpp"
#include "Krystal.Web/Css/Images/Computed/ImageRendering.hpp"
#include "Krystal.Web/Css/Images/Computed/ObjectFit.hpp"
#include "Krystal.Web/Css/Inline/Computed/AlignmentBaseline.hpp"
#include "Krystal.Web/Css/Inline/Computed/DominantBaseline.hpp"
#include "Krystal.Web/Css/Inline/Computed/TextBoxTrim.hpp"
#include "Krystal.Web/Css/Lists/Computed/ListStylePosition.hpp"
#include "Krystal.Web/Css/Masking/Computed/MaskType.hpp"
#include "Krystal.Web/Css/MathML/Computed/MathShift.hpp"
#include "Krystal.Web/Css/MathML/Computed/MathStyle.hpp"
#include "Krystal.Web/Css/Multicol/Computed/ColumnFill.hpp"
#include "Krystal.Web/Css/Multicol/Computed/ColumnSpan.hpp"
#include "Krystal.Web/Css/Overflow/Computed/Overflow.hpp"
#include "Krystal.Web/Css/Overflow/Computed/OverflowContinue.hpp"
#include "Krystal.Web/Css/Overflow/Computed/ScrollBehavior.hpp"
#include "Krystal.Web/Css/Overflow/Computed/TextOverflow.hpp"
#include "Krystal.Web/Css/Position/Computed/Overlay.hpp"
#include "Krystal.Web/Css/Position/Computed/PositionType.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementIdentifier.hpp"
#include "Krystal.Web/Css/Rhythm/Computed/BlockStepAlign.hpp"
#include "Krystal.Web/Css/Rhythm/Computed/BlockStepInsert.hpp"
#include "Krystal.Web/Css/Rhythm/Computed/BlockStepRound.hpp"
#include "Krystal.Web/Css/Ruby/Computed/RubyAlign.hpp"
#include "Krystal.Web/Css/Ruby/Computed/RubyOverhang.hpp"
#include "Krystal.Web/Css/Ruby/Computed/RubyPosition.hpp"
#include "Krystal.Web/Css/ScrollSnap/Computed/ScrollSnapAxis.hpp"
#include "Krystal.Web/Css/ScrollSnap/Computed/ScrollSnapAxisAlignType.hpp"
#include "Krystal.Web/Css/ScrollSnap/Computed/ScrollSnapStop.hpp"
#include "Krystal.Web/Css/ScrollSnap/Computed/ScrollSnapStrictness.hpp"
#include "Krystal.Web/Css/Sizing/Computed/BoxSizing.hpp"
#include "Krystal.Web/Css/SVG/Computed/ColorInterpolation.hpp"
#include "Krystal.Web/Css/SVG/Computed/PointerEvents.hpp"
#include "Krystal.Web/Css/SVG/Computed/ShapeRendering.hpp"
#include "Krystal.Web/Css/SVG/Computed/TextAnchor.hpp"
#include "Krystal.Web/Css/SVG/Computed/VectorEffect.hpp"
#include "Krystal.Web/Css/Tables/Computed/BorderCollapse.hpp"
#include "Krystal.Web/Css/Tables/Computed/CaptionSide.hpp"
#include "Krystal.Web/Css/Tables/Computed/EmptyCells.hpp"
#include "Krystal.Web/Css/Tables/Computed/TableLayout.hpp"
#include "Krystal.Web/Css/Text/Computed/Hyphens.hpp"
#include "Krystal.Web/Css/Text/Computed/LineBreak.hpp"
#include "Krystal.Web/Css/Text/Computed/OverflowWrap.hpp"
#include "Krystal.Web/Css/Text/Computed/TextGroupAlign.hpp"
#include "Krystal.Web/Css/Text/Computed/TextJustify.hpp"
#include "Krystal.Web/Css/Text/Computed/TextSecurity.hpp"
#include "Krystal.Web/Css/Text/Computed/TextWrapMode.hpp"
#include "Krystal.Web/Css/Text/Computed/TextWrapStyle.hpp"
#include "Krystal.Web/Css/Text/Computed/WhiteSpaceCollapse.hpp"
#include "Krystal.Web/Css/Text/Computed/WordBreak.hpp"
#include "Krystal.Web/Css/TextDecoration/Computed/TextDecorationSkipInk.hpp"
#include "Krystal.Web/Css/TextDecoration/Computed/TextDecorationStyle.hpp"
#include "Krystal.Web/Css/Transforms/Computed/BackfaceVisibility.hpp"
#include "Krystal.Web/Css/Transforms/Computed/TransformBox.hpp"
#include "Krystal.Web/Css/Transforms/Computed/TransformStyle.hpp"
#include "Krystal.Web/Css/Transitions/Computed/TransitionBehavior.hpp"
#include "Krystal.Web/Css/UI/Computed/Appearance.hpp"
#include "Krystal.Web/Css/UI/Computed/CursorType.hpp"
#include "Krystal.Web/Css/UI/Computed/FieldSizing.hpp"
#include "Krystal.Web/Css/UI/Computed/InputSecurity.hpp"
#include "Krystal.Web/Css/UI/Computed/OutlineStyle.hpp"
#include "Krystal.Web/Css/UI/Computed/UserDrag.hpp"
#include "Krystal.Web/Css/UI/Computed/UserModify.hpp"
#include "Krystal.Web/Css/UI/Computed/UserSelect.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberForward.hpp"
#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/WritingModes/Computed/TextCombineUpright.hpp"
#include "Krystal.Web/Css/WritingModes/Computed/UnicodeBidi.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys
{
  class Colour;
  class TransformationMatrix;
}

namespace krys::web
{
  enum class LineBoxSizing : uint8;

  class Element;
  class FontCascade;
  struct FontCascadeDescription;
  struct FontMetrics;
  class FontSelectionValue;
  class LayoutUnit;
  class RenderElement;
  class RenderStyle;
  class SVGRenderStyle;
  class ScrollTimeline;
  class StyleInheritedData;
  class StyleNonInheritedData;
  class StyleRareInheritedData;
  class ViewTimeline;

  struct BorderData;
  struct BorderValue;
  struct CSSPropertiesBitSet;
  struct CounterDirectiveLists;
  struct GridTrackList;
  struct OutlineValue;
  struct TransformOperationData;

  template <typename>
  class RectEdges;
  template <typename>
  class RectCorners;

  using IntOutsets = RectEdges<int>;

  namespace css
  {
    enum class ImageOrientation : bool;
    enum class PositionTryOrder : uint8;
    enum class ScrollbarWidth : uint8;
  }

  namespace css::computed
  {
    class CustomProperty;

    template <typename>
    struct CoordinatedValueList;
    template <typename>
    struct Shadows;

    struct AlignContent;
    struct AlignItems;
    struct AlignSelf;
    struct AnchorName;
    struct Animation;
    struct AspectRatio;
    struct BackgroundLayer;
    struct BackgroundSize;
    struct BaselineShift;
    struct BlockEllipsis;
    struct BlockStepSize;
    struct BorderImage;
    struct BorderImageOutset;
    struct BorderImageRepeat;
    struct BorderImageSlice;
    struct BorderImageSource;
    struct BorderImageWidth;
    struct BorderRadius;
    struct Clip;
    struct ClipPath;
    struct Color;
    struct ColorOrAuto;
    struct ColorScheme;
    struct ColumnCount;
    struct ColumnWidth;
    struct Contain;
    struct ContainerName;
    struct ContainIntrinsicSize;
    struct Content;
    struct ContentLanguage;
    struct CornerShapeValue;
    struct Cursor;
    struct DynamicRangeLimit;
    struct Filter;
    struct FlexBasis;
    struct FontFamily;
    struct FontFeatureSettings;
    struct FontPalette;
    struct FontSizeAdjust;
    struct FontStyle;
    struct FontVariantAlternates;
    struct FontVariantEastAsian;
    struct FontVariantLigatures;
    struct FontVariantNumeric;
    struct FontVariationSettings;
    struct FontWeight;
    struct FontWidth;
    struct GapGutter;
    struct GridPosition;
    struct GridTemplateAreas;
    struct GridTemplateList;
    struct GridTrackSizes;
    struct HangingPunctuation;
    struct HyphenateCharacter;
    struct HyphenateLimitChars;
    struct HyphenateLimitLines;
    struct ImageOrNone;
    struct InitialLetter;
    struct InsetEdge;
    struct ItemTolerance;
    struct JustifyContent;
    struct JustifyItems;
    struct JustifySelf;
    struct LetterSpacing;
    struct LineFitEdge;
    struct LineHeight;
    struct LineWidth;
    struct ListStyleType;
    struct MarginEdge;
    struct MarginTrim;
    struct MaskBorder;
    struct MaskBorderOutset;
    struct MaskBorderRepeat;
    struct MaskBorderSlice;
    struct MaskBorderSource;
    struct MaskBorderWidth;
    struct MaskLayer;
    struct MathDepth;
    struct MaximumSize;
    struct MaxLines;
    struct MinimumSize;
    struct NameScope;
    struct OffsetAnchor;
    struct OffsetPath;
    struct OffsetPosition;
    struct OffsetRotate;
    struct Opacity;
    struct Orphans;
    struct PaintOrder;
    struct Perspective;
    struct Position;
    struct PositionAnchor;
    struct PositionArea;
    struct PositionTryFallbacks;
    struct PositionVisibility;
    struct PositionX;
    struct PositionY;
    struct PreferredSize;
    struct ProgressTimelineAxes;
    struct ProgressTimelineNames;
    struct Quotes;
    struct RepeatStyle;
    struct Rotate;
    struct Scale;
    struct ScopedName;
    struct ScrollbarColor;
    struct ScrollbarGutter;
    struct ScrollMarginEdge;
    struct ScrollPaddingEdge;
    struct ScrollSnapAlign;
    struct ScrollSnapType;
    struct ScrollTimelines;
    struct ShapeOutside;
    struct SingleBoxShadow;
    struct SingleTextShadow;
    struct SpeakAs;
    struct StrokeDasharray;
    struct StrokeDashoffset;
    struct StrokeMiterlimit;
    struct StrokeWidth;
    struct SVGMarkerResource;
    struct SVGPaint;
    struct SVGPathData;
    struct SVGRadiusComponent;
    struct TabSize;
    struct TextAutospace;
    struct TextBoxEdge;
    struct TextDecorationLine;
    struct TextDecorationThickness;
    struct TextEmphasisPosition;
    struct TextEmphasisStyle;
    struct TextIndent;
    struct TextSpacingTrim;
    struct TextTransform;
    struct TextUnderlineOffset;
    struct TextUnderlinePosition;
    struct TouchAction;
    struct Transform;
    struct TransformOrigin;
    struct Transition;
    struct Translate;
    struct VerticalAlign;
    struct ViewTimelineInset;
    struct ViewTimelines;
    struct Widows;
    struct WillChange;
    struct WordSpacing;
    struct ZIndex;
    struct Zoom;

    using OffsetDistance = LengthPercentage<>;
    using PaddingEdge = LengthPercentage<NonNegativeUnzoomed>;
    using SVGCenterCoordinateComponent = LengthPercentage<>;
    using SVGCoordinateComponent = LengthPercentage<>;
    using SVGRadius = LengthPercentage<NonNegative>;
    using ShapeMargin = LengthPercentage<NonNegative>;

    enum class Resize : uint8;
    enum class TextAlign : uint8;
    enum class TextAlignLast : uint8;

    using Animations = css::computed::CoordinatedValueList<Animation>;
    using ImageOrientation = css::ImageOrientation;
    using PositionTryOrder = css::PositionTryOrder;
    using ScrollbarWidth = css::ScrollbarWidth;
    using BackgroundLayers = css::computed::CoordinatedValueList<BackgroundLayer>;
    using BorderRadiusValue =
      SpaceSeparated<Coalescing<WidthAndHeight<css::computed::LengthPercentage<NonNegative>>>>;
    using BorderSpacing =
      SpaceSeparated<Coalescing<WidthAndHeight<css::computed::Length<NonNegativeUnzoomed>>>>;
    using BoxShadow = css::computed::Shadows<SingleBoxShadow>;
    using FlexGrow = css::computed::Number<NonNegative, float>;
    using FlexShrink = css::computed::Number<NonNegative, float>;
    using InsetBox = SpaceSeparated<Coalescing<RectEdges<InsetEdge>>>;
    using LineWidthBox = SpaceSeparated<Coalescing<RectEdges<LineWidth>>>;
    using MarginBox = SpaceSeparated<Coalescing<RectEdges<MarginEdge>>>;
    using MaskLayers = css::computed::CoordinatedValueList<MaskLayer>;
    using ObjectPosition = css::computed::Position;
    using Order = css::computed::Integer<>;
    using PaddingBox = SpaceSeparated<Coalescing<RectEdges<PaddingEdge>>>;
    using PerspectiveOrigin = css::computed::Position;
    using PerspectiveOriginX = css::computed::PositionX;
    using PerspectiveOriginY = css::computed::PositionY;
    using ScrollMarginBox = SpaceSeparated<Coalescing<RectEdges<ScrollMarginEdge>>>;
    using ScrollPaddingBox = SpaceSeparated<Coalescing<RectEdges<ScrollPaddingEdge>>>;
    using ShapeImageThreshold = css::computed::Number<ClosedUnitRangeClampBoth, float>;
    using TextShadow = css::computed::Shadows<SingleTextShadow>;
    using TransformOriginX = css::computed::PositionX;
    using TransformOriginXY = css::computed::Position;
    using TransformOriginY = css::computed::PositionY;
    using TransformOriginZ = css::computed::Length<>;
    using Transitions = css::computed::CoordinatedValueList<Transition>;
  }

  namespace css
  {
    class ChangedAnimatablePropertiesFunctions;
    class CustomPropertyData;
    class CustomPropertyRegistry;

    struct FontFamiliesView;
    struct TextSizeAdjust;
    struct ZoomFactor;

    enum class StyleChange : uint8;
    enum class GridTrackSizingDirection : bool;

    constexpr auto PublicPseudoIDBits = 13;
    constexpr auto TextDecorationLineBits = 5;
    constexpr auto TextTransformBits = 6;
    constexpr auto PseudoElementTypeBits = 5;

    struct PseudoStyleCache
    {
      struct IdentifierHash
      {
        KRYS_NODISCARD size_t operator()(const PseudoElementIdentifier &identifier) const noexcept
        {
          return FastHash<PseudoElementIdentifier> {}(identifier);
        }
      };

      HashMap<PseudoElementIdentifier, UniquePtr<RenderStyle>, IdentifierHash> Styles;
    };

    class ComputedStyleBase
    {
    public:
      enum CloneTag
      {
        Clone,
      };

      enum CreateDefaultStyleTag
      {
        CreateDefaultStyle,
      };

      ~ComputedStyleBase() noexcept;

#if KRYS_DEBUG
      KRYS_NODISCARD bool DeletionHasBegun() const noexcept
      {
        return _deletionHasBegun;
      }
#endif

      KRYS_NODISCARD inline bool UsesViewportUnits() const noexcept;

      inline void SetUsesViewportUnits() noexcept;

      KRYS_NODISCARD inline bool UsesContainerUnits() const noexcept;

      inline void SetUsesContainerUnits() noexcept;

      KRYS_NODISCARD inline bool UseTreeCountingFunctions() const noexcept;

      inline void SetUsesTreeCountingFunctions() noexcept;

      KRYS_NODISCARD inline bool IsLink() const noexcept;

      inline void SetIsLink(bool) noexcept;

      KRYS_NODISCARD inline bool EmptyState() const noexcept;

      inline void SetEmptyState(bool) noexcept;

      KRYS_NODISCARD inline bool FirstChildState() const noexcept;

      inline void SetFirstChildState() noexcept;

      KRYS_NODISCARD inline bool LastChildState() const noexcept;

      inline void SetLastChildState() noexcept;

      KRYS_NODISCARD inline bool HasExplicitlyInheritedProperties() const noexcept;

      inline void SetHasExplicitlyInheritedProperties() noexcept;

      KRYS_NODISCARD inline bool DisallowsFastPathInheritance() const noexcept;

      inline void SetDisallowsFastPathInheritance() noexcept;

      KRYS_NODISCARD inline bool HasDisplayAffectedByAnimations() const noexcept;

      inline void SetHasDisplayAffectedByAnimations() noexcept;

      KRYS_NODISCARD inline bool TransformStyleForcedToFlat() const noexcept;

      inline void SetTransformStyleForcedToFlat(bool) noexcept;

      inline void SetUsesAnchorFunctions() noexcept;

      KRYS_NODISCARD inline bool UsesAnchorFunctions() const noexcept;

      inline void SetAnchorFunctionScrollCompensatedAxes(EnumSet<BoxAxis>) noexcept;

      KRYS_NODISCARD inline EnumSet<BoxAxis> AnchorFunctionScrollCompensatedAxes() const noexcept;

      inline void SetIsPopoverInvoker() noexcept;

      KRYS_NODISCARD inline bool IsPopoverInvoker() const noexcept;

      KRYS_NODISCARD inline bool NativeAppearanceDisabled() const noexcept;

      inline void SetNativeAppearanceDisabled(bool) noexcept;

      KRYS_NODISCARD inline web::LineBoxSizing LineBoxSizing() const noexcept;

      inline void SetLineBoxSizing(web::LineBoxSizing) noexcept;

      KRYS_NODISCARD inline bool InsideSubmitButton() const noexcept;

      inline void SetInsideSubmitButton(bool) noexcept;

      KRYS_NODISCARD inline EnumSet<EventListenerRegionType> EventListenerRegionTypes() const noexcept;

      inline void SetEventListenerRegionTypes(EnumSet<EventListenerRegionType>) noexcept;

      // No setter. Set via `ComputedStyleProperties::setBlendMode()`.
      KRYS_NODISCARD inline bool IsInSubtreeWithBlendMode() const noexcept;

      KRYS_NODISCARD inline bool IsForceHidden() const noexcept;

      inline void SetIsForceHidden() noexcept;

      KRYS_NODISCARD inline bool AutoRevealsWhenFound() const noexcept;

      inline void SetAutoRevealsWhenFound() noexcept;

      KRYS_NODISCARD inline bool HasAttrContent() const noexcept;

      inline void SetHasAttrContent() noexcept;

      KRYS_NODISCARD inline Maybe<size_t> UsedPositionOptionIndex() const noexcept;

      inline void SetUsedPositionOptionIndex(Maybe<size_t>) noexcept;

      KRYS_NODISCARD inline bool EffectiveInert() const noexcept;

      inline void SetEffectiveInert(bool) noexcept;

      KRYS_NODISCARD inline bool
        IsEffectivelyTransparent() const noexcept; // This or any ancestor has opacity 0.

      inline void SetIsEffectivelyTransparent(bool) noexcept;

      // No setter. Set via `ComputedStyleProperties::setDisplay()`.
      KRYS_NODISCARD constexpr inline css::computed::Display OriginalDisplay() const noexcept;

      // `effectiveDisplay()` getter is an alias of `ComputedStyleProperties::display()`.
      KRYS_NODISCARD inline css::computed::Display EffectiveDisplay() const noexcept;

      inline void SetEffectiveDisplay(css::computed::Display) noexcept;

      KRYS_NODISCARD inline css::computed::Appearance UsedAppearance() const noexcept;

      inline void SetUsedAppearance(css::computed::Appearance) noexcept;

      // usedContentVisibility will return ContentVisibility::Hidden in a content-Visibility: hidden subtree
      // (overriding content-Visibility: auto at all times), ContentVisibility::Auto in a content-Visibility:
      // auto subtree (when the content is not user relevant and thus skipped), and ContentVisibility::Visible
      // otherwise.
      KRYS_NODISCARD inline css::computed::ContentVisibility UsedContentVisibility() const noexcept;

      inline void SetUsedContentVisibility(css::computed::ContentVisibility) noexcept;

      // 'touch-action' behavior depends on values in ancestors. We use an additional inherited property to
      // implement that.
      KRYS_NODISCARD inline css::computed::TouchAction UsedTouchAction() const noexcept;

      inline void SetUsedTouchAction(css::computed::TouchAction) noexcept;

      KRYS_NODISCARD inline css::computed::ZIndex UsedZIndex() const noexcept;

      inline void SetUsedZIndex(css::computed::ZIndex) noexcept;

      // MARK: - Pseudo element/style

      KRYS_NODISCARD inline Maybe<PseudoElementType> GetPseudoElementType() const noexcept;

      const CSSOMStringAtom &PseudoElementNameArgument() const noexcept;

      KRYS_NODISCARD Maybe<PseudoElementIdentifier> GetPseudoElementIdentifier() const noexcept;

      void SetPseudoElementIdentifier(Maybe<PseudoElementIdentifier> &&) noexcept;

      KRYS_NODISCARD inline bool HasAnyPublicPseudoStyles() const noexcept;

      KRYS_NODISCARD inline bool HasPseudoStyle(PseudoElementType) const noexcept;

      inline void SetHasPseudoStyles(EnumSet<PseudoElementType>) noexcept;

      KRYS_NODISCARD RenderStyle *GetCachedPseudoStyle(const PseudoElementIdentifier &) const noexcept;

      RenderStyle *AddCachedPseudoStyle(UniquePtr<RenderStyle>) noexcept;

      KRYS_NODISCARD bool HasCachedPseudoStyles() const noexcept
      {
        return _cachedPseudoStyles && !_cachedPseudoStyles->Styles.empty();
      }

      KRYS_NODISCARD const PseudoStyleCache *CachedPseudoStyles() const noexcept
      {
        return _cachedPseudoStyles.get();
      }

      // MARK: - Custom properties

      inline const CustomPropertyData &InheritedCustomProperties() const noexcept;

      inline const CustomPropertyData &NonInheritedCustomProperties() const noexcept;

      KRYS_NODISCARD const css::computed::CustomProperty *
        CustomPropertyValue(const CSSOMStringAtom &) const noexcept;

      void SetCustomPropertyValue(Ref<const css::computed::CustomProperty> &&, bool isInherited) noexcept;

      KRYS_NODISCARD bool CustomPropertyValueEqual(const ComputedStyleBase &,
                                                   const CSSOMStringAtom &) const noexcept;

      KRYS_NODISCARD bool CustomPropertiesEqual(const ComputedStyleBase &) const noexcept;

      void DeduplicateCustomProperties(const ComputedStyleBase &) noexcept;

      // MARK: - Custom paint

      void AddCustomPaintWatchProperty(const CSSOMStringAtom &) noexcept;

      // MARK: - Zoom

      KRYS_NODISCARD inline bool EvaluationTimeZoomEnabled() const noexcept;

      inline void SetEvaluationTimeZoomEnabled(bool) noexcept;

      KRYS_NODISCARD inline float DeviceScaleFactor() const noexcept;

      inline void SetDeviceScaleFactor(float) noexcept;

      KRYS_NODISCARD inline bool UseSVGZoomRulesForLength() const noexcept;

      inline void SetUseSVGZoomRulesForLength(bool) noexcept;

      KRYS_NODISCARD inline float UsedZoom() const noexcept;

      KRYS_NODISCARD inline bool SetUsedZoom(float) noexcept;

      KRYS_NODISCARD inline ZoomFactor UsedZoomForLength() const noexcept;

      // MARK: - Fonts

      inline const FontCascade &GetFontCascade() const noexcept;

      KRYS_NODISCARD FontCascade &MutableFontCascadeWithoutUpdate() noexcept;

      void SetFontCascade(FontCascade) noexcept;

      KRYS_NODISCARD const FontCascadeDescription &GetFontDescription() const noexcept;

      KRYS_NODISCARD FontCascadeDescription &MutableFontDescriptionWithoutUpdate() noexcept;

      void SetFontDescription(FontCascadeDescription &&) noexcept;

      /// @brief Sets the font description to a copy of it that @p update changed.
      template <typename TUpdate>
      void UpdateFontDescription(TUpdate update) noexcept;

      KRYS_NODISCARD bool SetFontDescriptionWithoutUpdate(FontCascadeDescription &&) noexcept;

      KRYS_NODISCARD const FontMetrics &MetricsOfPrimaryFont() const noexcept;

      KRYS_NODISCARD std::pair<FontOrientation, NonCJKGlyphOrientation> FontAndGlyphOrientation() noexcept;

      KRYS_NODISCARD float ComputedFontSize() const noexcept;

      KRYS_NODISCARD inline css::computed::ContentLanguage ComputedLocale() const noexcept;

      KRYS_NODISCARD const css::computed::LineHeight &SpecifiedLineHeight() const noexcept;

      void SetLetterSpacingFromAnimation(css::computed::LetterSpacing) noexcept;

      void SetWordSpacingFromAnimation(css::computed::WordSpacing) noexcept;

      void SynchronizeLetterSpacingWithFontCascade() noexcept;

      void SynchronizeLetterSpacingWithFontCascadeWithoutUpdate() noexcept;

      void SynchronizeWordSpacingWithFontCascade() noexcept;

      void SynchronizeWordSpacingWithFontCascadeWithoutUpdate() noexcept;

      KRYS_NODISCARD inline float UsedLetterSpacing() const noexcept;

      KRYS_NODISCARD inline float UsedWordSpacing() const noexcept;

      // MARK: Writing Modes

      // FIXME: Rename to something that doesn't conflict with a property name.
      // Aggregates `writing-mode`, `direction` and `text-orientation`.
      KRYS_NODISCARD WritingMode GetWritingMode() const noexcept
      {
        return _inheritedFlags.WritingMode;
      }

      // FIXME: *Deprecated* Deprecated due to confusion between physical inline directions and bidi /
      // line-relative directions.
      KRYS_NODISCARD bool IsLeftToRightDirection() const noexcept
      {
        return GetWritingMode().IsBidiLTR();
      }

      // MARK: Aggregates

      inline css::computed::Animations &EnsureAnimations() noexcept;

      inline css::computed::BackgroundLayers &EnsureBackgroundLayers() noexcept;

      inline css::computed::MaskLayers &EnsureMaskLayers() noexcept;

      inline css::computed::Transitions &EnsureTransitions() noexcept;

      inline const BorderData &Border() const noexcept;

      inline const BorderValue &BorderBottom() const noexcept;

      inline const BorderValue &BorderLeft() const noexcept;

      inline const BorderValue &BorderRight() const noexcept;

      inline const BorderValue &BorderTop() const noexcept;

      inline const BorderValue &ColumnRule() const noexcept;

      inline const OutlineValue &Outline() const noexcept;

      inline const css::computed::Animations &Animations() const noexcept;

      inline const css::computed::BackgroundLayers &BackgroundLayers() const noexcept;

      inline const css::computed::BorderImage &BorderImage() const noexcept;

      inline const css::computed::BorderRadius &BorderRadii() const noexcept;

      inline const css::computed::InsetBox &GetInsetBox() const noexcept;

      inline const css::computed::MarginBox &GetMarginBox() const noexcept;

      inline const css::computed::MaskBorder &MaskBorder() const noexcept;

      inline const css::computed::MaskLayers &MaskLayers() const noexcept;

      inline const css::computed::PaddingBox &GetPaddingBox() const noexcept;

      inline const css::computed::PerspectiveOrigin &PerspectiveOrigin() const noexcept;

      inline const css::computed::ScrollMarginBox &GetScrollMarginBox() const noexcept;

      inline const css::computed::ScrollPaddingBox &GetScrollPaddingBox() const noexcept;

      inline const css::computed::ScrollTimelines &GetScrollTimelines() const noexcept;

      inline const css::computed::TransformOrigin &TransformOrigin() const noexcept;

      inline const css::computed::Transitions &Transitions() const noexcept;

      inline const css::computed::ViewTimelines &GetViewTimelines() const noexcept;

      KRYS_NODISCARD inline css::computed::LineWidthBox BorderWidth() const noexcept;

      inline void SetBackgroundLayers(css::computed::BackgroundLayers &&) noexcept;

      inline void SetBorderImage(css::computed::BorderImage &&) noexcept;

      inline void SetBorderRadius(css::computed::BorderRadiusValue &&) noexcept;

      inline void SetBorderTop(BorderValue &&) noexcept;

      inline void SetBorderRight(BorderValue &&) noexcept;

      inline void SetBorderBottom(BorderValue &&) noexcept;

      inline void SetBorderLeft(BorderValue &&) noexcept;

      inline void SetInsetBox(css::computed::InsetBox &&) noexcept;

      inline void SetMarginBox(css::computed::MarginBox &&) noexcept;

      inline void SetMaskBorder(css::computed::MaskBorder &&) noexcept;

      inline void SetMaskLayers(css::computed::MaskLayers &&) noexcept;

      inline void SetPaddingBox(css::computed::PaddingBox &&) noexcept;

      inline void SetPerspectiveOrigin(css::computed::PerspectiveOrigin &&) noexcept;

      inline void SetTransformOrigin(css::computed::TransformOrigin &&) noexcept;

      // MARK: - Properties/descriptors that are not yet generated

      // `cursor`
      KRYS_NODISCARD inline css::computed::CursorType GetCursorType() const noexcept;

      // `counter-*`
      KRYS_NODISCARD const CounterDirectiveLists &GetCounterDirectives() const noexcept;

      KRYS_NODISCARD CounterDirectiveLists &AccessCounterDirectives() noexcept;

      struct NonInheritedFlags
      {
        KRYS_NODISCARD bool operator==(const NonInheritedFlags &) const noexcept = default;

        inline void CopyNonInheritedFrom(const NonInheritedFlags &) noexcept;

        KRYS_NODISCARD inline bool HasAnyPublicPseudoStyles() const noexcept;

        KRYS_NODISCARD bool HasPseudoStyle(web::PseudoElementType) const noexcept;

        void SetHasPseudoStyles(EnumSet<web::PseudoElementType>) noexcept;

        unsigned EffectiveDisplay : 5;
        unsigned OriginalDisplay : 5;
        unsigned OverflowX : 3;
        unsigned OverflowY : 3;
        unsigned Clear : 3;
        unsigned Position : 3;
        unsigned UnicodeBidi : 3;
        unsigned Floating : 3;

        unsigned UsesViewportUnits : 1;
        unsigned UsesContainerUnits : 1;
        unsigned UseTreeCountingFunctions : 1;
        unsigned HasExplicitlyInheritedProperties : 1; // Explicitly inherits a non-inherited property.
        unsigned DisallowsFastPathInheritance : 1;

        // Non-property related state bits.
        unsigned EmptyState : 1;
        unsigned FirstChildState : 1;
        unsigned LastChildState : 1;
        unsigned IsLink : 1;
        unsigned PseudoElementType : PseudoElementTypeBits;
        unsigned PseudoBits : PublicPseudoIDBits;
        unsigned TextDecorationLine
          : TextDecorationLineBits; // Text decorations defined *only* by this element. PREFERRED_TYPE elided
                                    // to avoid header inclusion.

        // If you add more style bits here, you will also need to update
        // ComputedStyleBase::NonInheritedFlags::copyNonInheritedFrom().
      };

      struct InheritedFlags
      {
        KRYS_NODISCARD bool operator==(const InheritedFlags &) const noexcept = default;

        // Writing Mode = 8 bits (can be packed into 6 if needed)
        WritingMode WritingMode;

        // Text Formatting = 19 bits aligned onto 2 bytes + 4 trailing bits
        uint8 WhiteSpaceCollapse : 3;
        uint8 TextWrapMode : 1;
        uint8 TextAlign : 4;
        uint8 TextWrapStyle : 2;
        uint8 TextTransform : TextTransformBits; // PREFERRED_TYPE elided to avoid header inclusion.
        uint8 : 1;                               // byte alignment
        uint8 TextDecorationLineInEffect
          : TextDecorationLineBits; // PREFERRED_TYPE elided to avoid header inclusion.

        // Cursors and Visibility = 13 bits aligned onto 4 bits + 1 byte + 1 bit
        uint8 PointerEvents : 4;
        uint8 Visibility : 2;
        uint8 CursorType : 6;

        // Display Type-Specific = 5 bits
        uint8 ListStylePosition : 1;
        uint8 EmptyCells : 1;
        uint8 BorderCollapse : 1;
        uint8 CaptionSide : 2;

        // Color Stuff = 2 bits
        uint8 HasExplicitlySetColor : 1;
        uint8 PrintColorAdjust : 1;

        // Total = 54 bits (fits in 8 bytes)
      };

      const StyleNonInheritedData &NonInheritedData() const
      {
        return _nonInheritedData;
      }

      const NonInheritedFlags &GetNonInheritedFlags() const
      {
        return _nonInheritedFlags;
      }

      const StyleRareInheritedData &RareInheritedData() const
      {
        return _rareInheritedData;
      }

      const StyleInheritedData &InheritedData() const
      {
        return _inheritedData;
      }

      const InheritedFlags &GetInheritedFlags() const
      {
        return _inheritedFlags;
      }

      const SVGRenderStyle &SvgStyle() const
      {
        return _svgStyle;
      }

    protected:
      friend class ChangedAnimatablePropertiesFunctions;
      friend class web::RenderStyle;

      ComputedStyleBase(ComputedStyleBase &&) noexcept;

      ComputedStyleBase &operator=(ComputedStyleBase &&) noexcept;

      ComputedStyleBase(CreateDefaultStyleTag) noexcept;

      ComputedStyleBase(const ComputedStyleBase &, CloneTag) noexcept;

      ComputedStyleBase(ComputedStyleBase &, ComputedStyleBase &&) noexcept;

      // non-inherited attributes
      DataRef<StyleNonInheritedData> _nonInheritedData;
      NonInheritedFlags _nonInheritedFlags;

      // inherited attributes
      DataRef<StyleRareInheritedData> _rareInheritedData;
      DataRef<StyleInheritedData> _inheritedData;
      InheritedFlags _inheritedFlags;

      // list of associated pseudo Styles
      UniquePtr<PseudoStyleCache> _cachedPseudoStyles;

      DataRef<SVGRenderStyle> _svgStyle;

#if KRYS_DEBUG
      bool _deletionHasBegun {false};
#endif
    };
  }
}
