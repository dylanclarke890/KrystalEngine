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
#include "Krystal.Web/Css/Modules/Animations/Computed/AnimationDirection.hpp"
#include "Krystal.Web/Css/Modules/Animations/Computed/AnimationFillMode.hpp"
#include "Krystal.Web/Css/Modules/Animations/Computed/AnimationPlayState.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Computed/FillAttachment.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Computed/FillBox.hpp"
#include "Krystal.Web/Css/Modules/Borders/Computed/BorderStyle.hpp"
#include "Krystal.Web/Css/Modules/Break/Computed/BoxDecorationBreak.hpp"
#include "Krystal.Web/Css/Modules/Break/Computed/BreakBetween.hpp"
#include "Krystal.Web/Css/Modules/Break/Computed/BreakInside.hpp"
#include "Krystal.Web/Css/Modules/ColorAdjust/Computed/PrintColorAdjust.hpp"
#include "Krystal.Web/Css/Modules/Contain/Computed/ContainerType.hpp"
#include "Krystal.Web/Css/Modules/Contain/Computed/ContentVisibility.hpp"
#include "Krystal.Web/Css/Modules/Display/Computed/Display.hpp"
#include "Krystal.Web/Css/Modules/Display/Computed/Visibility.hpp"
#include "Krystal.Web/Css/Modules/Flexbox/Computed/FlexDirection.hpp"
#include "Krystal.Web/Css/Modules/Flexbox/Computed/FlexWrap.hpp"
#include "Krystal.Web/Css/Modules/Grid/Computed/GridAutoFlow.hpp"
#include "Krystal.Web/Css/Modules/Images/Computed/ImageRendering.hpp"
#include "Krystal.Web/Css/Modules/Images/Computed/ObjectFit.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/AlignmentBaseline.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/DominantBaseline.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/TextBoxTrim.hpp"
#include "Krystal.Web/Css/Modules/Lists/Computed/ListStylePosition.hpp"
#include "Krystal.Web/Css/Modules/Masking/Computed/MaskType.hpp"
#include "Krystal.Web/Css/Modules/MathML/Computed/MathShift.hpp"
#include "Krystal.Web/Css/Modules/MathML/Computed/MathStyle.hpp"
#include "Krystal.Web/Css/Modules/Multicol/Computed/ColumnFill.hpp"
#include "Krystal.Web/Css/Modules/Multicol/Computed/ColumnSpan.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/Overflow.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/OverflowContinue.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/ScrollBehavior.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/TextOverflow.hpp"
#include "Krystal.Web/Css/Modules/Position/Computed/PositionType.hpp"
#include "Krystal.Web/Css/Modules/Pseudo/PseudoElementIdentifier.hpp"
#include "Krystal.Web/Css/Modules/Rhythm/Computed/BlockStepAlign.hpp"
#include "Krystal.Web/Css/Modules/Rhythm/Computed/BlockStepInsert.hpp"
#include "Krystal.Web/Css/Modules/Rhythm/Computed/BlockStepRound.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollSnapAxis.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollSnapAxisAlignType.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollSnapStop.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollSnapStrictness.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/BoxSizing.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/ColorInterpolation.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/ShapeRendering.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/TextAnchor.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/VectorEffect.hpp"
#include "Krystal.Web/Css/Modules/Tables/Computed/BorderCollapse.hpp"
#include "Krystal.Web/Css/Modules/Tables/Computed/CaptionSide.hpp"
#include "Krystal.Web/Css/Modules/Tables/Computed/EmptyCells.hpp"
#include "Krystal.Web/Css/Modules/Tables/Computed/TableLayout.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/Hyphens.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/LineBreak.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/OverflowWrap.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextGroupAlign.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextJustify.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextWrapMode.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextWrapStyle.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/WhiteSpaceCollapse.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/WordBreak.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextDecorationSkipInk.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextDecorationStyle.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Computed/BackfaceVisibility.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Computed/TransformBox.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Computed/TransformStyle3D.hpp"
#include "Krystal.Web/Css/Modules/Transitions/Computed/TransitionBehavior.hpp"
#include "Krystal.Web/Css/Modules/UI/Computed/Appearance.hpp"
#include "Krystal.Web/Css/Modules/UI/Computed/CursorType.hpp"
#include "Krystal.Web/Css/Modules/UI/Computed/FieldSizing.hpp"
#include "Krystal.Web/Css/Modules/UI/Computed/InputSecurity.hpp"
#include "Krystal.Web/Css/Modules/UI/Computed/OutlineStyle.hpp"
#include "Krystal.Web/Css/Modules/UI/Computed/UserSelect.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/PrimitiveNumericForward.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"
#include "Krystal.Web/Text/UnicodeBidi.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys
{
  class Colour;
  class TransformationMatrix;
}

namespace krys::web
{
  class Element;
  class FontCascade;
  struct FontCascadeDescription;
  struct FontMetrics;
  class FontSelectionValue;
  class LayoutUnit;
  class RenderElement;
  class RenderStyle;
  class RenderStyleBase;
  class RenderStyleProperties;
  class ScrollTimeline;
  class StyleInheritedData;
  class StyleNonInheritedData;
  class StyleRareInheritedData;
  class SVGRenderStyle;
  class ViewTimeline;

  struct BorderData;
  struct BorderValue;
  struct CounterDirectiveMap;
  struct CSSPropertiesBitSet;
  struct GridTrackList;
  struct OutlineValue;
  struct TransformOperationData;

  template <typename>
  class RectEdges;
  template <typename>
  class RectCorners;

  using IntOutsets = RectEdges<int>;

  namespace style
  {
    template <typename>
    struct CoordinatedValueList;
    template <typename>
    struct Shadows;
  }

  namespace css::computed
  {
    struct AccentColor;
    struct AlignContent;
    struct AlignItems;
    struct AlignSelf;
    struct AnchorNames;
    struct Animation;
    struct AspectRatio;
    struct BackgroundLayer;
    struct BackgroundSize;
    struct BlockEllipsis;
    struct BlockStepSize;
    struct BorderImage;
    struct BorderImageOutset;
    struct BorderImageRepeat;
    struct BorderImageSlice;
    struct BorderImageSource;
    struct BorderImageWidth;
    struct BorderRadius;
    struct BoxShadow;
    struct Clip;
    struct ClipPath;
    struct Color;
    struct ColorScheme;
    struct ColumnCount;
    struct ColumnWidth;
    struct Contain;
    struct ContainIntrinsicSize;
    struct ContainerNames;
    struct Content;
    struct CornerShapeValue;
    struct Cursor;
    struct DynamicRangeLimit;
    struct Filter;
    struct FlexBasis;
    struct FontFamilies;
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
    struct MaximumLines;
    struct MaximumSize;
    struct MinimumSize;
    struct OffsetAnchor;
    struct OffsetDistance;
    struct OffsetPath;
    struct OffsetPosition;
    struct OffsetRotate;
    struct Opacity;
    struct Orphans;
    struct PaddingEdge;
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
    struct SVGBaselineShift;
    struct SVGCenterCoordinateComponent;
    struct SVGCoordinateComponent;
    struct SVGMarkerResource;
    struct SVGPaint;
    struct SVGPaintOrder;
    struct SVGPathData;
    struct SVGRadius;
    struct SVGRadiusComponent;
    struct SVGStrokeDasharray;
    struct SVGStrokeDashoffset;
    struct Scale;
    struct ScrollMarginEdge;
    struct ScrollPaddingEdge;
    struct ScrollSnapAlign;
    struct ScrollSnapType;
    struct ScrollTimelines;
    struct ScrollbarColor;
    struct ScrollbarGutter;
    struct ShapeMargin;
    struct ShapeOutside;
    struct SpeakAs;
    struct StrokeMiterlimit;
    struct StrokeWidth;
    struct TabSize;
    struct TextAutospace;
    struct TextBoxEdge;
    struct TextDecorationLine;
    struct TextDecorationThickness;
    struct TextEmphasisPosition;
    struct TextEmphasisStyle;
    struct TextIndent;
    struct TextShadow;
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
    struct ViewTimelineInsets;
    struct ViewTimelines;
    struct WebkitInitialLetter;
    struct Widows;
    struct WillChange;
    struct WordSpacing;
    struct ZIndex;
    struct Zoom;

    enum class ImageOrientation : bool;
    enum class PositionTryOrder : uint8;
    enum class Resize : uint8;
    enum class SVGGlyphOrientationHorizontal : uint8;
    enum class SVGGlyphOrientationVertical : uint8;
    enum class ScrollbarWidth : uint8;
    enum class TextAlign : uint8;
    enum class TextAlignLast : uint8;

    using Animations = style::CoordinatedValueList<Animation>;
    using BackgroundLayers = style::CoordinatedValueList<BackgroundLayer>;
    using BorderRadiusValue =
      MinimallySerialisingSpaceSeparatedSize<css::computed::LengthPercentage<NonNegative>>;
    using BorderSpacing = MinimallySerialisingSpaceSeparatedSize<css::computed::Length<NonNegativeUnzoomed>>;
    using BoxShadows = style::Shadows<BoxShadow>;
    using FlexGrow = css::computed::Number<NonNegative, float>;
    using FlexShrink = css::computed::Number<NonNegative, float>;
    using InsetBox = MinimallySerialisingSpaceSeparatedRectEdges<InsetEdge>;
    using LineWidthBox = MinimallySerialisingSpaceSeparatedRectEdges<LineWidth>;
    using MarginBox = MinimallySerialisingSpaceSeparatedRectEdges<MarginEdge>;
    using MaskLayers = style::CoordinatedValueList<MaskLayer>;
    using ObjectPosition = css::computed::Position;
    using Order = css::computed::Integer<>;
    using PaddingBox = MinimallySerialisingSpaceSeparatedRectEdges<PaddingEdge>;
    using PerspectiveOrigin = css::computed::Position;
    using PerspectiveOriginX = css::computed::PositionX;
    using PerspectiveOriginY = css::computed::PositionY;
    using ScrollMarginBox = MinimallySerialisingSpaceSeparatedRectEdges<ScrollMarginEdge>;
    using ScrollPaddingBox = MinimallySerialisingSpaceSeparatedRectEdges<ScrollPaddingEdge>;
    using ShapeImageThreshold = css::computed::Number<ClosedUnitRangeClampBoth, float>;
    using TextShadows = style::Shadows<TextShadow>;
    using TransformOriginX = css::computed::PositionX;
    using TransformOriginXY = css::computed::Position;
    using TransformOriginY = css::computed::PositionY;
    using TransformOriginZ = css::computed::Length<>;
    using Transitions = style::CoordinatedValueList<Transition>;
  }

  namespace style
  {
    class ChangedAnimatablePropertiesFunctions;
    class CustomProperty;
    class CustomPropertyData;
    class CustomPropertyRegistry;

    struct FontFamiliesView;
    struct NameScope;
    struct ScopedName;
    struct TextSizeAdjust;
    struct WebkitLineBoxContain;
    struct WebkitLocale;
    struct ZoomFactor;

    enum class Change : uint8;
    enum class GridTrackSizingDirection : bool;

    template <typename>
    struct CoordinatedValueList;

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

      KRYS_NODISCARD inline bool InsideDefaultButton() const noexcept;

      inline void SetInsideDefaultButton(bool) noexcept;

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

      const CSSOMStringAtom &PseudoElementNameArgument() const;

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

      inline const CustomPropertyData &InheritedCustomProperties() const;

      inline const CustomPropertyData &NonInheritedCustomProperties() const;

      KRYS_NODISCARD const CustomProperty *CustomPropertyValue(const CSSOMStringAtom &) const noexcept;

      void SetCustomPropertyValue(Ref<const CustomProperty> &&, bool isInherited) noexcept;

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

      inline const FontCascade &GetFontCascade() const;

      KRYS_NODISCARD FontCascade &MutableFontCascadeWithoutUpdate() noexcept;

      void SetFontCascade(FontCascade) noexcept;

      KRYS_NODISCARD const FontCascadeDescription &GetFontDescription() const noexcept;

      KRYS_NODISCARD FontCascadeDescription &MutableFontDescriptionWithoutUpdate() noexcept;

      void SetFontDescription(FontCascadeDescription &&) noexcept;

      KRYS_NODISCARD bool SetFontDescriptionWithoutUpdate(FontCascadeDescription &&) noexcept;

      KRYS_NODISCARD const FontMetrics &MetricsOfPrimaryFont() const noexcept;

      KRYS_NODISCARD std::pair<FontOrientation, NonCJKGlyphOrientation> FontAndGlyphOrientation() noexcept;

      KRYS_NODISCARD float ComputedFontSize() const noexcept;

      KRYS_NODISCARD inline WebkitLocale ComputedLocale() const noexcept;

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

      inline css::computed::Animations &EnsureAnimations();

      inline css::computed::BackgroundLayers &EnsureBackgroundLayers();

      inline css::computed::MaskLayers &EnsureMaskLayers();

      inline css::computed::Transitions &EnsureTransitions();

      inline const BorderData &Border() const;

      inline const BorderValue &BorderBottom() const;

      inline const BorderValue &BorderLeft() const;

      inline const BorderValue &BorderRight() const;

      inline const BorderValue &BorderTop() const;

      inline const BorderValue &ColumnRule() const;

      inline const OutlineValue &Outline() const;

      inline const css::computed::Animations &Animations() const;

      inline const css::computed::BackgroundLayers &BackgroundLayers() const;

      inline const css::computed::BorderImage &BorderImage() const;

      inline const css::computed::BorderRadius &BorderRadii() const;

      inline const css::computed::InsetBox &GetInsetBox() const;

      inline const css::computed::MarginBox &GetMarginBox() const;

      inline const css::computed::MaskBorder &MaskBorder() const;

      inline const css::computed::MaskLayers &MaskLayers() const;

      inline const css::computed::PaddingBox &GetPaddingBox() const;

      inline const css::computed::PerspectiveOrigin &PerspectiveOrigin() const;

      inline const css::computed::ScrollMarginBox &GetScrollMarginBox() const;

      inline const css::computed::ScrollPaddingBox &GetScrollPaddingBox() const;

      inline const css::computed::ScrollTimelines &GetScrollTimelines() const;

      inline const css::computed::TransformOrigin &TransformOrigin() const;

      inline const css::computed::Transitions &Transitions() const;

      inline const css::computed::ViewTimelines &GetViewTimelines() const;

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

      // `caret-color`
      inline const css::computed::Color &CaretColor() const;

      KRYS_NODISCARD inline bool HasAutoCaretColor() const noexcept;

      inline void SetCaretColor(css::computed::Color &&) noexcept;

      inline void SetHasAutoCaretColor() noexcept;

      // `cursor`
      KRYS_NODISCARD inline css::computed::CursorType GetCursorType() const noexcept;

      // `counter-*`
      KRYS_NODISCARD const CounterDirectiveMap &GetCounterDirectives() const noexcept;

      KRYS_NODISCARD CounterDirectiveMap &AccessCounterDirectives() noexcept;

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
      friend class web::RenderStyleBase;
      friend class web::RenderStyleProperties;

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
