#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Maths/Geometry/GeometryForward.hpp"
#include "Krystal.Web/Animation/Timelines/ScrollAxis.hpp"
#include "Krystal.Web/CSS/Animations/Computed/AnimationDirection.hpp"
#include "Krystal.Web/CSS/Animations/Computed/AnimationFillMode.hpp"
#include "Krystal.Web/CSS/Animations/Computed/AnimationPlayState.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/FillAttachment.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/FillBox.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderStyle.hpp"
#include "Krystal.Web/CSS/Break/Computed/BoxDecorationBreak.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakBetween.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakInside.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/InheritedFlags.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/NonInheritedFlags.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/PrintColorAdjust.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/Isolation.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/MixBlendMode.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContainerType.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContentVisibility.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Clear.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Float.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"
#include "Krystal.Web/CSS/Display/Computed/Visibility.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/FillRule.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeLinecap.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeLinejoin.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexDirection.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexWrap.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontKerning.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontOpticalSizing.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSynthesisSmallCaps.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSynthesisStyle.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSynthesisWeight.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantCaps.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantEmoji.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantPosition.hpp"
#include "Krystal.Web/CSS/Forms/Computed/FieldSizing.hpp"
#include "Krystal.Web/CSS/Forms/Computed/InputSecurity.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridAutoFlow.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageRendering.hpp"
#include "Krystal.Web/CSS/Images/Computed/ObjectFit.hpp"
#include "Krystal.Web/CSS/Inline/Computed/AlignmentBaseline.hpp"
#include "Krystal.Web/CSS/Inline/Computed/DominantBaseline.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextBoxTrim.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStylePosition.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipRule.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskType.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathShift.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathStyle.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnFill.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnSpan.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/Overflow.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/OverflowContinue.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/ScrollBehavior.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/TextOverflow.hpp"
#include "Krystal.Web/CSS/Overscroll/Computed/OverscrollBehavior.hpp"
#include "Krystal.Web/CSS/Position/Computed/Overlay.hpp"
#include "Krystal.Web/CSS/Position/Computed/PositionType.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementIdentifier.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepAlign.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepInsert.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepRound.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyAlign.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyOverhang.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyPosition.hpp"
#include "Krystal.Web/CSS/ScrollAnchoring/Computed/OverflowAnchor.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapAxis.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapAxisAlignType.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapStop.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapStrictness.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/BoxSizing.hpp"
#include "Krystal.Web/CSS/SVG/Computed/ColorInterpolation.hpp"
#include "Krystal.Web/CSS/SVG/Computed/ShapeRendering.hpp"
#include "Krystal.Web/CSS/SVG/Computed/TextAnchor.hpp"
#include "Krystal.Web/CSS/SVG/Computed/TextRendering.hpp"
#include "Krystal.Web/CSS/SVG/Computed/VectorEffect.hpp"
#include "Krystal.Web/CSS/Tables/Computed/BorderCollapse.hpp"
#include "Krystal.Web/CSS/Tables/Computed/CaptionSide.hpp"
#include "Krystal.Web/CSS/Tables/Computed/EmptyCells.hpp"
#include "Krystal.Web/CSS/Tables/Computed/TableLayout.hpp"
#include "Krystal.Web/CSS/Text/Computed/Hyphens.hpp"
#include "Krystal.Web/CSS/Text/Computed/LineBreak.hpp"
#include "Krystal.Web/CSS/Text/Computed/OverflowWrap.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextGroupAlign.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextJustify.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextSecurity.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextWrapMode.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextWrapStyle.hpp"
#include "Krystal.Web/CSS/Text/Computed/WhiteSpaceCollapse.hpp"
#include "Krystal.Web/CSS/Text/Computed/WordBreak.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationSkipInk.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationStyle.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/BackfaceVisibility.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformBox.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformStyle.hpp"
#include "Krystal.Web/CSS/Transitions/Computed/SingleTransitionBehavior.hpp"
#include "Krystal.Web/CSS/UI/Computed/Appearance.hpp"
#include "Krystal.Web/CSS/UI/Computed/CursorType.hpp"
#include "Krystal.Web/CSS/UI/Computed/OutlineStyle.hpp"
#include "Krystal.Web/CSS/UI/Computed/PointerEvents.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserDrag.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserModify.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserSelect.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberForward.hpp"
#include "Krystal.Web/CSS/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/TextCombineUpright.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/UnicodeBidi.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  class CustomPropertyMap;
  struct AlignNonInheritedData;
  struct AnchorPositionNonInheritedData;
  struct AnimationsNonInheritedData;
  struct BackgroundsNonInheritedData;
  struct BordersNonInheritedData;
  struct BoxNonInheritedData;
  struct BreakInheritedData;
  struct BreakNonInheritedData;
  struct ColorAdjustInheritedData;
  struct ColorHDRInheritedData;
  struct ColorNonInheritedData;
  struct CompositingNonInheritedData;
  struct ContainNonInheritedData;
  struct ContentInheritedData;
  struct ContentNonInheritedData;
  struct CSS2NonInheritedData;
  struct DisplayNonInheritedData;
  struct FillStrokeInheritedData;
  struct FilterEffectsInheritedData;
  struct FilterEffectsNonInheritedData;
  struct FlexboxNonInheritedData;
  struct FontsInheritedData;
  struct FormsNonInheritedData;
  struct GapsNonInheritedData;
  struct GridNonInheritedData;
  struct ImagesInheritedData;
  struct ImagesNonInheritedData;
  struct InheritedData;
  struct InlineInheritedData;
  struct InlineNonInheritedData;
  struct ListsInheritedData;
  struct ListsNonInheritedData;
  struct MaskingInheritedData;
  struct MaskingNonInheritedData;
  struct MathMLInheritedData;
  struct MotionNonInheritedData;
  struct MulticolNonInheritedData;
  struct NonInheritedData;
  struct OverflowInheritedData;
  struct OverflowNonInheritedData;
  struct OverscrollNonInheritedData;
  struct PointerEventsNonInheritedData;
  struct PositionNonInheritedData;
  struct RhythmNonInheritedData;
  struct RubyInheritedData;
  struct ScrollAnchoringNonInheritedData;
  struct ScrollAnimationsNonInheritedData;
  struct ScrollbarsInheritedData;
  struct ScrollbarsNonInheritedData;
  struct ScrollSnapNonInheritedData;
  struct ShapesNonInheritedData;
  struct SizingNonInheritedData;
  struct SpeechInheritedData;
  struct SVGInheritedData;
  struct SVGNonInheritedData;
  struct TablesInheritedData;
  struct TablesNonInheritedData;
  struct TextDecorationInheritedData;
  struct TextDecorationNonInheritedData;
  struct TextInheritedData;
  struct TextNonInheritedData;
  struct TransformsNonInheritedData;
  struct TransitionsNonInheritedData;
  struct UIInheritedData;
  struct UINonInheritedData;
  struct ViewportNonInheritedData;
  struct WillChangeNonInheritedData;
  struct WritingModesInheritedData;
  struct WritingModesNonInheritedData;
}

namespace krys::web::css::used
{
  struct AnchorPositionNonInheritedData;
  struct ContainInheritedData;
  struct CSS2NonInheritedData;
  struct PointerEventsInheritedData;
  struct ScrollAnimationsNonInheritedData;
  struct TextDecorationInheritedData;
  struct UINonInheritedData;
  struct ViewportInheritedData;
}

namespace krys::web
{
  enum class LineBoxSizing : uint8;

  class Element;
  class FontCascade;
  struct FontCascadeDescription;
  struct FontMetrics;

  template <typename>
  class RectEdges;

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
    struct BaselineShift;
    struct BlockEllipsis;
    struct BlockStepSize;
    struct BorderImage;
    struct BorderSide;
    struct CounterIncrement;
    struct CounterReset;
    struct Counters;
    struct CounterSet;
    struct BorderImageOutset;
    struct BorderImageRepeat;
    struct BorderImageSlice;
    struct BorderImageSource;
    struct BorderImageWidth;
    struct BorderRadius;
    struct Clip;
    struct ClipPath;
    struct Color;
    struct AccentColor;
    struct CaretColor;
    struct FontSize;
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
    struct FitTolerance;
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
    struct Rotate;
    struct Scale;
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
    using PaddingEdge = LengthPercentage<NonNegative>;
    using SVGCenterCoordinateComponent = LengthPercentage<>;
    using SVGCoordinateComponent = LengthPercentage<>;
    using SVGRadius = LengthPercentage<NonNegative>;
    using ShapeMargin = LengthPercentage<NonNegative>;

    enum class ImageOrientation : bool;
    enum class PositionTryOrder : uint8;
    enum class Resize : uint8;
    enum class ScrollbarWidth : uint8;
    enum class TextAlign : uint8;
    enum class TextAlignLast : uint8;

    using Animations = computed::CoordinatedValueList<Animation>;
    using BackgroundLayers = computed::CoordinatedValueList<BackgroundLayer>;
    using BorderRadiusValue =
      SpaceSeparated<Coalescing<WidthAndHeight<computed::LengthPercentage<NonNegative>>>>;
    using BorderSpacing = SpaceSeparated<Coalescing<WidthAndHeight<computed::Length<NonNegative>>>>;
    using BoxShadow = computed::Shadows<SingleBoxShadow>;
    using FlexGrow = computed::Number<NonNegative, float>;
    using FlexShrink = computed::Number<NonNegative, float>;
    using InsetBox = SpaceSeparated<Coalescing<RectEdges<InsetEdge>>>;
    using LineWidthBox = SpaceSeparated<Coalescing<RectEdges<LineWidth>>>;
    using MarginBox = SpaceSeparated<Coalescing<RectEdges<MarginEdge>>>;
    using MaskLayers = computed::CoordinatedValueList<MaskLayer>;
    using ObjectPosition = computed::Position;
    using Order = computed::Integer<>;
    using PaddingBox = SpaceSeparated<Coalescing<RectEdges<PaddingEdge>>>;
    using PerspectiveOrigin = computed::Position;
    using ScrollMarginBox = SpaceSeparated<Coalescing<RectEdges<ScrollMarginEdge>>>;
    using ScrollPaddingBox = SpaceSeparated<Coalescing<RectEdges<ScrollPaddingEdge>>>;
    using ShapeImageThreshold = computed::Number<ClosedUnitRangeClampBoth, float>;
    using TextShadow = computed::Shadows<SingleTextShadow>;
    using Transitions = computed::CoordinatedValueList<Transition>;
  }

  namespace css
  {
    class ChangedAnimatablePropertiesFunctions;

    struct ZoomFactor;

    /// @brief The pseudo-element styles resolved for an element, kept with its style.
    struct PseudoStyleCache
    {
      struct IdentifierHash
      {
        KRYS_NODISCARD size_t operator()(const PseudoElementIdentifier &identifier) const noexcept
        {
          return FastHash<PseudoElementIdentifier> {}(identifier);
        }
      };

      HashMap<PseudoElementIdentifier, UniquePtr<ComputedStyle>, IdentifierHash> Styles;
    };
  }
}

namespace krys::web::css
{
  class CustomPropertyRegistry;
  enum class GridTrackSizingDirection : bool;

  /// @brief The computed values of an element's or pseudo-element's properties, kept in groups that styles
  /// share until one of them writes to a group, with the flags the style holds itself, the state of its
  /// element, and the used values worked out with it.
  class ComputedStyle final
  {
    friend class ChangedAnimatablePropertiesFunctions;
    friend class Inheritance;

  private:
    DataRef<computed::NonInheritedData> _nonInheritedData;
    DataRef<computed::InheritedData> _inheritedData;
    Colour _color;
    computed::NonInheritedFlags _nonInheritedFlags;
    computed::InheritedFlags _inheritedFlags;
    // The styles of the element's pseudo-elements, which aren't shared or copied with the style.
    UniquePtr<PseudoStyleCache> _cachedPseudoStyles;
#if KRYS_DEBUG
    bool _deletionHasBegun {false};
#endif

  public:
    /// @brief Selects the constructor that copies a style without its cached pseudo-element styles.
    enum class CloneTag : bool
    {
      Clone,
    };

    /// @brief Selects the constructor that creates a style with every initial value.
    enum class CreateDefaultStyleTag : bool
    {
      CreateDefaultStyle,
    };

    explicit ComputedStyle(CreateDefaultStyleTag) noexcept;

    /// @brief Creates a style sharing @p other's groups, without its cached pseudo-element styles.
    ComputedStyle(const ComputedStyle &other, CloneTag) noexcept;

    ComputedStyle(ComputedStyle &&) noexcept;

    ComputedStyle &operator=(ComputedStyle &&) noexcept;

    ~ComputedStyle() noexcept;

#if KRYS_DEBUG
    KRYS_NODISCARD bool DeletionHasBegun() const noexcept
    {
      return _deletionHasBegun;
    }
#endif

#pragma region Creating and copying

    /// @brief The style every element starts from: all initial values.
    KRYS_NODISCARD static ComputedStyle &DefaultStyleSingleton() noexcept;

    /// @brief A style with the initial values.
    KRYS_NODISCARD static ComputedStyle Create() noexcept;

    KRYS_NODISCARD static UniquePtr<ComputedStyle> CreatePtr() noexcept;

    /// @brief A style with the initial values, including those of the custom properties @p registry
    /// registers.
    KRYS_NODISCARD static UniquePtr<ComputedStyle>
      CreatePtrWithRegisteredInitialValues(const CustomPropertyRegistry &registry) noexcept;

    /// @brief A copy of @p style, sharing its data until either is written, without its pseudo-element
    /// styles.
    KRYS_NODISCARD static ComputedStyle Clone(const ComputedStyle &style) noexcept;

    /// @brief A copy of @p style, with copies of its pseudo-element styles.
    KRYS_NODISCARD static ComputedStyle CloneIncludingPseudoElements(const ComputedStyle &style) noexcept;

    KRYS_NODISCARD static UniquePtr<ComputedStyle> ClonePtr(const ComputedStyle &style) noexcept;

    /// @brief This style with @p newStyle's data swapped in, sharing what's equal so that the data in use
    /// stays shared.
    KRYS_NODISCARD ComputedStyle Replace(ComputedStyle &&newStyle) noexcept;

    /// @brief Adds copies of @p other's pseudo-element styles.
    void CopyPseudoElementsFrom(const ComputedStyle &other) noexcept;

#pragma endregion

#pragma region Inheriting and copying parts

    /// @brief Takes @p other's `content` when it has content to generate.
    void CopyContentFrom(const ComputedStyle &other) noexcept;

    /// @brief Takes the record of which pseudo-elements @p other has styles for.
    void CopyPseudoElementBitsFrom(const ComputedStyle &other) noexcept;

#pragma endregion

#pragma region Comparing parts

    /// @brief Whether the properties that aren't inherited but that descendants' used values depend on
    /// (`align-items`, `justify-items` and the used appearance) are the same.
    KRYS_NODISCARD bool
      DescendantAffectingNonInheritedPropertiesEqual(const ComputedStyle &other) const noexcept;

    KRYS_NODISCARD bool BorderAndBackgroundEqual(const ComputedStyle &other) const noexcept;

    KRYS_NODISCARD inline bool ContainerTypeAndNamesEqual(const ComputedStyle &other) const noexcept;

    KRYS_NODISCARD inline bool ColumnSpanEqual(const ComputedStyle &other) const noexcept;

    KRYS_NODISCARD inline bool ScrollPaddingEqual(const ComputedStyle &other) const noexcept;

    KRYS_NODISCARD inline bool FontCascadeEqual(const ComputedStyle &other) const noexcept;

#pragma endregion

#pragma region Adjusting

    /// @brief Scales the style by @p scale about its top left corner, for the page scale.
    void SetPageScaleTransform(float scale) noexcept;

    /// @brief Adds @p line to the text decorations in effect, which descendants inherit.
    inline void AddToTextDecorationLineInEffect(computed::TextDecorationLine line) noexcept;

    /// @brief Adds `auto` to `contain-intrinsic-width`, as `content-visibility: auto` does.
    inline void ContainIntrinsicWidthAddAuto() noexcept;

    /// @brief Adds `auto` to `contain-intrinsic-height`, as `content-visibility: auto` does.
    inline void ContainIntrinsicHeightAddAuto() noexcept;

    inline void SetGridAutoFlowDirection(computed::GridAutoFlow::Direction direction) noexcept;

    // These prepare each coordinated value list for use: its lists repeated to the length of its base list.

    void AdjustAnimations() noexcept;

    void AdjustTransitions() noexcept;

    void AdjustBackgroundLayers() noexcept;

    void AdjustMaskLayers() noexcept;

    /// @brief Creates the scroll timelines `scroll-timeline-name` and `scroll-timeline-axis` describe.
    void AdjustScrollTimelines() noexcept;

    /// @brief Creates the view timelines the `view-timeline-*` properties describe.
    void AdjustViewTimelines() noexcept;

#pragma endregion

#pragma region Writing-mode-relative values

    // The border sides in the flow-relative directions of @p writingMode, or of the style's own.

    KRYS_NODISCARD const computed::BorderSide &BorderBefore(WritingMode writingMode) const noexcept;

    KRYS_NODISCARD const computed::BorderSide &BorderAfter(WritingMode writingMode) const noexcept;

    KRYS_NODISCARD const computed::BorderSide &BorderStart(WritingMode writingMode) const noexcept;

    KRYS_NODISCARD const computed::BorderSide &BorderEnd(WritingMode writingMode) const noexcept;

    KRYS_NODISCARD inline const computed::BorderSide &BorderBefore() const noexcept;

    KRYS_NODISCARD inline const computed::BorderSide &BorderAfter() const noexcept;

    KRYS_NODISCARD inline const computed::BorderSide &BorderStart() const noexcept;

    KRYS_NODISCARD inline const computed::BorderSide &BorderEnd() const noexcept;

    /// @brief The term of `aspect-ratio` for the inline size.
    KRYS_NODISCARD inline computed::Number<NonNegative> AspectRatioLogicalWidth() const noexcept;

    /// @brief The term of `aspect-ratio` for the block size.
    KRYS_NODISCARD inline computed::Number<NonNegative> AspectRatioLogicalHeight() const noexcept;

    /// @brief The ratio of the inline size to the block size; `aspect-ratio` must have a ratio.
    KRYS_NODISCARD inline double LogicalAspectRatio() const noexcept;

    /// @brief The box the aspect ratio sizes: the content box for `auto && <ratio>`, which only applies to
    /// boxes without a natural aspect ratio.
    KRYS_NODISCARD inline computed::BoxSizing BoxSizingForAspectRatio() const noexcept;

    // The grid properties for the columns or the rows.

    KRYS_NODISCARD inline const computed::GapGutter &Gap(GridTrackSizingDirection direction) const noexcept;

    KRYS_NODISCARD inline const computed::GridTrackSizes &
      GridAutoList(GridTrackSizingDirection direction) const noexcept;

    KRYS_NODISCARD inline const computed::GridTemplateList &
      GridTemplateList(GridTrackSizingDirection direction) const noexcept;

    KRYS_NODISCARD inline const computed::GridPosition &
      GridItemStart(GridTrackSizingDirection direction) const noexcept;

    KRYS_NODISCARD inline const computed::GridPosition &
      GridItemEnd(GridTrackSizingDirection direction) const noexcept;

#pragma endregion

#pragma region Colours

    /// @brief The colour of the colour property @p colorProperty, with `currentcolor` resolved. The colour of
    /// `text-decoration-color: currentcolor` is that of a visible stroke, when the text has one.
    KRYS_NODISCARD Colour ColorResolvingCurrentColor(PropertyId colorProperty) const noexcept;

    /// @brief @p color with `currentcolor` resolved to this style's `color`.
    KRYS_NODISCARD Colour ColorResolvingCurrentColor(const computed::Color &color) const noexcept;

#pragma endregion

#pragma region Line height

    /// @brief The used line height, in pixels.
    KRYS_NODISCARD float ComputedLineHeight() const noexcept;

    /// @brief The line height @p lineHeight gives with this style's font, in pixels.
    KRYS_NODISCARD float ComputeLineHeight(const computed::LineHeight &lineHeight) const noexcept;

#pragma endregion

#pragma region The storage

    KRYS_NODISCARD inline const computed::NonInheritedData &NonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::InheritedData &InheritedData() const noexcept;

#pragma endregion

#pragma region Module data

    KRYS_NODISCARD inline const computed::AlignNonInheritedData &AlignNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::AnchorPositionNonInheritedData &
      AnchorPositionNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::AnimationsNonInheritedData &
      AnimationsNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::BackgroundsNonInheritedData &
      BackgroundsNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::BordersNonInheritedData &BordersNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::BoxNonInheritedData &BoxNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::BreakInheritedData &BreakInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::BreakNonInheritedData &BreakNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ColorAdjustInheritedData &ColorAdjustInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ColorHDRInheritedData &ColorHDRInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ColorNonInheritedData &ColorNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::CompositingNonInheritedData &
      CompositingNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ContainNonInheritedData &ContainNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ContentInheritedData &ContentInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ContentNonInheritedData &ContentNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::CSS2NonInheritedData &CSS2NonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::DisplayNonInheritedData &DisplayNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::FillStrokeInheritedData &FillStrokeInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::FilterEffectsInheritedData &
      FilterEffectsInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::FilterEffectsNonInheritedData &
      FilterEffectsNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::FlexboxNonInheritedData &FlexboxNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::FontsInheritedData &FontsInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::FormsNonInheritedData &FormsNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::GapsNonInheritedData &GapsNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::GridNonInheritedData &GridNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ImagesInheritedData &ImagesInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ImagesNonInheritedData &ImagesNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::InlineInheritedData &InlineInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::InlineNonInheritedData &InlineNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ListsInheritedData &ListsInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ListsNonInheritedData &ListsNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::MaskingInheritedData &MaskingInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::MaskingNonInheritedData &MaskingNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::MathMLInheritedData &MathMLInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::MotionNonInheritedData &MotionNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::MulticolNonInheritedData &MulticolNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::OverflowInheritedData &OverflowInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::OverflowNonInheritedData &OverflowNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::OverscrollNonInheritedData &
      OverscrollNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::PointerEventsNonInheritedData &
      PointerEventsNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::PositionNonInheritedData &PositionNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::RhythmNonInheritedData &RhythmNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::RubyInheritedData &RubyInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ScrollAnchoringNonInheritedData &
      ScrollAnchoringNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ScrollAnimationsNonInheritedData &
      ScrollAnimationsNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ScrollbarsInheritedData &ScrollbarsInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ScrollbarsNonInheritedData &
      ScrollbarsNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ScrollSnapNonInheritedData &
      ScrollSnapNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ShapesNonInheritedData &ShapesNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::SizingNonInheritedData &SizingNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::SpeechInheritedData &SpeechInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::SVGInheritedData &SVGInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::SVGNonInheritedData &SVGNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::TablesInheritedData &TablesInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::TablesNonInheritedData &TablesNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::TextDecorationInheritedData &
      TextDecorationInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::TextDecorationNonInheritedData &
      TextDecorationNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::TextInheritedData &TextInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::TextNonInheritedData &TextNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::TransformsNonInheritedData &
      TransformsNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::TransitionsNonInheritedData &
      TransitionsNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::UIInheritedData &UIInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::UINonInheritedData &UINonInheritedData() const noexcept;

    KRYS_NODISCARD inline const used::AnchorPositionNonInheritedData &
      UsedAnchorPositionNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const used::ContainInheritedData &UsedContainInheritedData() const noexcept;

    KRYS_NODISCARD inline const used::CSS2NonInheritedData &UsedCSS2NonInheritedData() const noexcept;

    KRYS_NODISCARD inline const used::PointerEventsInheritedData &
      UsedPointerEventsInheritedData() const noexcept;

    KRYS_NODISCARD inline const used::ScrollAnimationsNonInheritedData &
      UsedScrollAnimationsNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const used::TextDecorationInheritedData &
      UsedTextDecorationInheritedData() const noexcept;

    KRYS_NODISCARD inline const used::UINonInheritedData &UsedUINonInheritedData() const noexcept;

    KRYS_NODISCARD inline const used::ViewportInheritedData &UsedViewportInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::ViewportNonInheritedData &ViewportNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::WillChangeNonInheritedData &
      WillChangeNonInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::WritingModesInheritedData &
      WritingModesInheritedData() const noexcept;

    KRYS_NODISCARD inline const computed::WritingModesNonInheritedData &
      WritingModesNonInheritedData() const noexcept;

#pragma endregion

#pragma region Element state

    // These describe the element, not its style: copying another style's properties leaves them.

    KRYS_NODISCARD inline bool IsLink() const noexcept;

    inline void SetIsLink(bool) noexcept;

    /// @brief Whether `:empty` matched the element.
    KRYS_NODISCARD inline bool EmptyState() const noexcept;

    inline void SetEmptyState(bool) noexcept;

    /// @brief Whether `:first-child` matched the element.
    KRYS_NODISCARD inline bool FirstChildState() const noexcept;

    inline void SetFirstChildState() noexcept;

    /// @brief Whether `:last-child` matched the element.
    KRYS_NODISCARD inline bool LastChildState() const noexcept;

    inline void SetLastChildState() noexcept;

#pragma endregion

#pragma region What the style depends on

    KRYS_NODISCARD inline bool UsesViewportUnits() const noexcept;

    inline void SetUsesViewportUnits() noexcept;

    KRYS_NODISCARD inline bool UsesContainerUnits() const noexcept;

    inline void SetUsesContainerUnits() noexcept;

    /// @brief Whether a value used `sibling-index()` or `sibling-count()`.
    KRYS_NODISCARD inline bool UsesTreeCountingFunctions() const noexcept;

    inline void SetUsesTreeCountingFunctions() noexcept;

    /// @brief Whether a value used an anchor function.
    KRYS_NODISCARD inline bool UsesAnchorFunctions() const noexcept;

    inline void SetUsesAnchorFunctions() noexcept;

    /// @brief The axes in which the anchor functions' results follow their anchor's scrolling.
    KRYS_NODISCARD inline EnumSet<BoxAxis> AnchorFunctionScrollCompensatedAxes() const noexcept;

    inline void SetAnchorFunctionScrollCompensatedAxes(EnumSet<BoxAxis>) noexcept;

    /// @brief Whether a property that isn't inherited was given `inherit`.
    KRYS_NODISCARD inline bool HasExplicitlyInheritedProperties() const noexcept;

    inline void SetHasExplicitlyInheritedProperties() noexcept;

    /// @brief Whether the children can't take just the fast-path inherited properties when only those
    /// change.
    KRYS_NODISCARD inline bool DisallowsInheritanceFastPath() const noexcept;

    inline void SetDisallowsInheritanceFastPath() noexcept;

    /// @brief Whether an animation changes `display`.
    KRYS_NODISCARD inline bool HasDisplayAffectedByAnimations() const noexcept;

    inline void SetHasDisplayAffectedByAnimations() noexcept;

    /// @brief Whether `content` uses `attr()`.
    KRYS_NODISCARD inline bool HasAttrContent() const noexcept;

    inline void SetHasAttrContent() noexcept;

#pragma endregion

#pragma region Used values

    /// @brief The used `display`, after the adjuster's blockification and similar.
    KRYS_NODISCARD inline computed::Display EffectiveDisplay() const noexcept;

    inline void SetEffectiveDisplay(computed::Display) noexcept;

    /// @brief The computed `display`, before the adjuster's changes; set with `SetDisplay`.
    KRYS_NODISCARD constexpr inline computed::Display OriginalDisplay() const noexcept;

    KRYS_NODISCARD inline computed::Appearance UsedAppearance() const noexcept;

    inline void SetUsedAppearance(computed::Appearance) noexcept;

    /// @brief `Hidden` in a `content-visibility: hidden` subtree, `Auto` in a skipped
    /// `content-visibility: auto` one, and `Visible` otherwise.
    KRYS_NODISCARD inline computed::ContentVisibility UsedContentVisibility() const noexcept;

    inline void SetUsedContentVisibility(computed::ContentVisibility) noexcept;

    /// @brief The `touch-action` allowed by the element and its ancestors together.
    KRYS_NODISCARD inline computed::TouchAction UsedTouchAction() const noexcept;

    inline void SetUsedTouchAction(computed::TouchAction) noexcept;

    KRYS_NODISCARD inline computed::ZIndex UsedZIndex() const noexcept;

    inline void SetUsedZIndex(computed::ZIndex) noexcept;

    /// @brief The `float` that layout follows: `none` on flex and grid items, which don't float.
    KRYS_NODISCARD inline computed::Float UsedFloat() const noexcept;

    inline void SetIgnoresFloat(bool) noexcept;

    /// @brief Whether the element is inert, from `inert` or a modal dialog.
    KRYS_NODISCARD inline bool EffectiveInert() const noexcept;

    inline void SetEffectiveInert(bool) noexcept;

    /// @brief Whether an ancestor has a blend mode; set with `SetMixBlendMode`.
    KRYS_NODISCARD inline bool IsInSubtreeWithBlendMode() const noexcept;

    /// @brief Whether the element is in a subtree hidden by `hidden=until-found`.
    KRYS_NODISCARD inline bool IsForceHidden() const noexcept;

    inline void SetIsForceHidden() noexcept;

    /// @brief Whether finding text in the element reveals it.
    KRYS_NODISCARD inline bool AutoRevealsWhenFound() const noexcept;

    inline void SetAutoRevealsWhenFound() noexcept;

    KRYS_NODISCARD inline bool InsideSubmitButton() const noexcept;

    inline void SetInsideSubmitButton(bool) noexcept;

    KRYS_NODISCARD inline web::LineBoxSizing LineBoxSizing() const noexcept;

    inline void SetLineBoxSizing(web::LineBoxSizing) noexcept;

    /// @brief The `position-try-fallbacks` option in use, or null for the base style.
    KRYS_NODISCARD inline Maybe<size_t> UsedPositionOptionIndex() const noexcept;

    inline void SetUsedPositionOptionIndex(Maybe<size_t>) noexcept;

    KRYS_NODISCARD inline bool NativeAppearanceDisabled() const noexcept;

    inline void SetNativeAppearanceDisabled(bool) noexcept;

    /// @brief Whether the element invokes a popover.
    KRYS_NODISCARD inline bool IsPopoverInvoker() const noexcept;

    inline void SetIsPopoverInvoker() noexcept;

#pragma endregion

#pragma region Pseudo-elements

    /// @brief The pseudo-element this is the style of, or null for an element's.
    KRYS_NODISCARD inline Maybe<css::PseudoElementType> GetPseudoElementType() const noexcept;

    /// @brief The argument of the pseudo-element this is the style of, such as `::highlight()`'s name.
    KRYS_NODISCARD const CSSOMStringAtom &PseudoElementNameArgument() const noexcept;

    KRYS_NODISCARD Maybe<PseudoElementIdentifier> GetPseudoElementIdentifier() const noexcept;

    void SetPseudoElementIdentifier(Maybe<PseudoElementIdentifier>) noexcept;

    /// @brief Whether rules matched any of the element's pseudo-elements.
    KRYS_NODISCARD inline bool HasAnyPublicPseudoStyles() const noexcept;

    /// @brief Whether rules matched the element's pseudo-element @p type.
    KRYS_NODISCARD inline bool HasPseudoStyle(css::PseudoElementType type) const noexcept;

    inline void SetHasPseudoStyles(EnumSet<css::PseudoElementType>) noexcept;

    KRYS_NODISCARD ComputedStyle *GetCachedPseudoStyle(const PseudoElementIdentifier &) const noexcept;

    ComputedStyle *AddCachedPseudoStyle(UniquePtr<ComputedStyle>) noexcept;

    KRYS_NODISCARD bool HasCachedPseudoStyles() const noexcept
    {
      return _cachedPseudoStyles && !_cachedPseudoStyles->Styles.empty();
    }

    KRYS_NODISCARD const PseudoStyleCache *CachedPseudoStyles() const noexcept
    {
      return _cachedPseudoStyles.get();
    }

#pragma endregion

#pragma region Custom properties

    KRYS_NODISCARD inline const computed::CustomPropertyMap &InheritedCustomProperties() const noexcept;

    KRYS_NODISCARD inline const computed::CustomPropertyMap &NonInheritedCustomProperties() const noexcept;

    /// @brief The custom property named @p name, or null when there's none.
    KRYS_NODISCARD const computed::CustomProperty *
      CustomPropertyValue(const CSSOMStringAtom &name) const noexcept;

    void SetCustomPropertyValue(Ref<const computed::CustomProperty>, bool isInherited) noexcept;

    KRYS_NODISCARD bool CustomPropertyValueEqual(const ComputedStyle &other,
                                                 const CSSOMStringAtom &name) const noexcept;

    KRYS_NODISCARD bool CustomPropertiesEqual(const ComputedStyle &) const noexcept;

    /// @brief Shares @p other's custom properties where they're equal to these.
    void DeduplicateCustomProperties(const ComputedStyle &other) noexcept;

    /// @brief Records that a paint worklet's image depends on the property named @p name.
    void AddCustomPaintWatchProperty(const CSSOMStringAtom &name) noexcept;

#pragma endregion

#pragma region Zoom

    KRYS_NODISCARD inline float DeviceScaleFactor() const noexcept;

    inline void SetDeviceScaleFactor(float) noexcept;

    /// @brief Whether lengths follow SVG's zoom rules, under which they aren't zoomed.
    KRYS_NODISCARD inline bool UseSVGZoomRulesForLength() const noexcept;

    inline void SetUseSVGZoomRulesForLength(bool) noexcept;

    /// @brief The product of the element's and its ancestors' zoom.
    KRYS_NODISCARD inline float UsedZoom() const noexcept;

    /// @brief Sets the used zoom, returning whether it changed.
    KRYS_NODISCARD inline bool SetUsedZoom(float) noexcept;

    /// @brief The zoom the computed lengths are used at: the used zoom, or 1 under SVG's zoom rules.
    KRYS_NODISCARD inline ZoomFactor UsedZoomForLength() const noexcept;

#pragma endregion

#pragma region Fonts

    KRYS_NODISCARD inline const FontCascade &GetFontCascade() const noexcept;

    KRYS_NODISCARD FontCascade &MutableFontCascadeWithoutUpdate() noexcept;

    void SetFontCascade(FontCascade) noexcept;

    KRYS_NODISCARD const FontCascadeDescription &GetFontDescription() const noexcept;

    KRYS_NODISCARD FontCascadeDescription &MutableFontDescriptionWithoutUpdate() noexcept;

    void SetFontDescription(FontCascadeDescription) noexcept;

    /// @brief Sets the font description to a copy of it that @p update changed.
    template <typename TUpdate>
    void UpdateFontDescription(TUpdate update) noexcept;

    /// @brief Sets the font description without updating the font cascade's fonts, returning whether it
    /// changed.
    KRYS_NODISCARD bool SetFontDescriptionWithoutUpdate(FontCascadeDescription) noexcept;

    KRYS_NODISCARD const FontMetrics &MetricsOfPrimaryFont() const noexcept;

    KRYS_NODISCARD std::pair<FontOrientation, NonCJKGlyphOrientation> FontAndGlyphOrientation() noexcept;

    KRYS_NODISCARD float ComputedFontSize() const noexcept;

    KRYS_NODISCARD inline computed::ContentLanguage ComputedLocale() const noexcept;

    KRYS_NODISCARD const computed::LineHeight &SpecifiedLineHeight() const noexcept;

    void SetLetterSpacingFromAnimation(computed::LetterSpacing) noexcept;

    void SetWordSpacingFromAnimation(computed::WordSpacing) noexcept;

    // The font cascade keeps the used letter and word spacing too, which these copy into it.

    void SynchronizeLetterSpacingWithFontCascade() noexcept;

    void SynchronizeLetterSpacingWithFontCascadeWithoutUpdate() noexcept;

    void SynchronizeWordSpacingWithFontCascade() noexcept;

    void SynchronizeWordSpacingWithFontCascadeWithoutUpdate() noexcept;

    KRYS_NODISCARD inline float UsedLetterSpacing() const noexcept;

    KRYS_NODISCARD inline float UsedWordSpacing() const noexcept;

#pragma endregion

#pragma region Writing modes

    /// @brief The writing mode `writing-mode`, `direction` and `text-orientation` make together.
    KRYS_NODISCARD inline WritingMode GetWritingMode() const noexcept;

    /// @brief Whether the bidi direction is left to right.
    KRYS_NODISCARD bool IsLeftToRightDirection() const noexcept
    {
      return GetWritingMode().IsBidiLTR();
    }

#pragma endregion

#pragma region Values of several properties

    KRYS_NODISCARD inline const computed::Animations &Animations() const noexcept;

    inline computed::Animations &EnsureAnimations() noexcept;

    KRYS_NODISCARD inline const computed::Transitions &Transitions() const noexcept;

    inline computed::Transitions &EnsureTransitions() noexcept;

    KRYS_NODISCARD inline const computed::BackgroundLayers &BackgroundLayers() const noexcept;

    inline computed::BackgroundLayers &EnsureBackgroundLayers() noexcept;

    inline void SetBackgroundLayers(computed::BackgroundLayers) noexcept;

    KRYS_NODISCARD inline const computed::MaskLayers &MaskLayers() const noexcept;

    inline computed::MaskLayers &EnsureMaskLayers() noexcept;

    inline void SetMaskLayers(computed::MaskLayers) noexcept;

    KRYS_NODISCARD inline const computed::BorderSide &BorderTop() const noexcept;

    KRYS_NODISCARD inline const computed::BorderSide &BorderRight() const noexcept;

    KRYS_NODISCARD inline const computed::BorderSide &BorderBottom() const noexcept;

    KRYS_NODISCARD inline const computed::BorderSide &BorderLeft() const noexcept;

    inline void SetBorderTop(computed::BorderSide) noexcept;

    inline void SetBorderRight(computed::BorderSide) noexcept;

    inline void SetBorderBottom(computed::BorderSide) noexcept;

    inline void SetBorderLeft(computed::BorderSide) noexcept;

    KRYS_NODISCARD inline computed::LineWidthBox BorderWidth() const noexcept;

    KRYS_NODISCARD inline const computed::BorderRadius &BorderRadii() const noexcept;

    /// @brief Sets each corner's radius to @p radius.
    inline void SetBorderRadius(computed::BorderRadiusValue radius) noexcept;

    /// @brief Whether the borders are the same: their sides, radii, corner shapes and image.
    KRYS_NODISCARD inline bool BorderEqual(const ComputedStyle &) const noexcept;

    KRYS_NODISCARD inline const computed::BorderImage &BorderImage() const noexcept;

    inline void SetBorderImage(computed::BorderImage) noexcept;

    KRYS_NODISCARD inline const computed::MaskBorder &MaskBorder() const noexcept;

    inline void SetMaskBorder(computed::MaskBorder) noexcept;

    KRYS_NODISCARD inline const computed::InsetBox &GetInsetBox() const noexcept;

    inline void SetInsetBox(computed::InsetBox) noexcept;

    KRYS_NODISCARD inline const computed::MarginBox &GetMarginBox() const noexcept;

    inline void SetMarginBox(computed::MarginBox) noexcept;

    KRYS_NODISCARD inline const computed::PaddingBox &GetPaddingBox() const noexcept;

    inline void SetPaddingBox(computed::PaddingBox) noexcept;

    KRYS_NODISCARD inline const computed::ScrollMarginBox &GetScrollMarginBox() const noexcept;

    KRYS_NODISCARD inline const computed::ScrollPaddingBox &GetScrollPaddingBox() const noexcept;

    KRYS_NODISCARD inline const computed::ScrollTimelines &GetScrollTimelines() const noexcept;

    KRYS_NODISCARD inline const computed::ViewTimelines &GetViewTimelines() const noexcept;

#pragma endregion

#pragma region Other property accessors

    /// @brief The keyword of `cursor`.
    KRYS_NODISCARD inline computed::CursorType GetCursorType() const noexcept;

    /// @brief `counter-reset`, `counter-increment` and `counter-set`.
    KRYS_NODISCARD const computed::Counters &GetCounters() const noexcept;

#pragma endregion

#pragma region Properties

    // 'color-scheme'
    KRYS_NODISCARD inline css::computed::ColorScheme ColorScheme() const noexcept;
    inline void SetColorScheme(css::computed::ColorScheme) noexcept;
    KRYS_NODISCARD inline bool HasExplicitlySetColorScheme() const noexcept;
    inline void SetHasExplicitlySetColorScheme(bool) noexcept;

    // 'math-depth'
    KRYS_NODISCARD inline css::computed::MathDepth MathDepth() const noexcept;
    inline void SetMathDepth(css::computed::MathDepth) noexcept;

    // 'ruby-position'
    KRYS_NODISCARD inline css::computed::RubyPosition RubyPosition() const noexcept;
    inline void SetRubyPosition(css::computed::RubyPosition) noexcept;

    // 'writing-mode'
    KRYS_NODISCARD inline web::StyleWritingMode ComputedWritingMode() const noexcept;
    inline bool SetWritingMode(web::StyleWritingMode) noexcept;
    KRYS_NODISCARD inline bool HasExplicitlySetWritingMode() const noexcept;
    inline void SetHasExplicitlySetWritingMode(bool) noexcept;

    // 'appearance'
    KRYS_NODISCARD inline css::computed::Appearance Appearance() const noexcept;
    inline void SetAppearance(css::computed::Appearance) noexcept;

    // 'direction'
    KRYS_NODISCARD inline text::TextDirection ComputedDirection() const noexcept;
    inline bool SetDirection(text::TextDirection) noexcept;
    KRYS_NODISCARD inline bool HasExplicitlySetDirection() const noexcept;
    inline void SetHasExplicitlySetDirection(bool) noexcept;

    // 'display'
    KRYS_NODISCARD constexpr css::computed::Display Display() const noexcept;
    inline void SetDisplay(css::computed::Display) noexcept;

    // 'font-family'
    KRYS_NODISCARD inline css::computed::FontFamily FontFamily() const noexcept;
    inline void SetFontFamily(css::computed::FontFamily) noexcept;

    // 'font-feature-settings'
    KRYS_NODISCARD inline css::computed::FontFeatureSettings FontFeatureSettings() const noexcept;
    inline void SetFontFeatureSettings(css::computed::FontFeatureSettings) noexcept;

    // 'font-kerning'
    KRYS_NODISCARD inline css::computed::FontKerning FontKerning() const noexcept;
    inline void SetFontKerning(css::computed::FontKerning) noexcept;

    // 'font-optical-sizing'
    KRYS_NODISCARD inline css::computed::FontOpticalSizing FontOpticalSizing() const noexcept;
    inline void SetFontOpticalSizing(css::computed::FontOpticalSizing) noexcept;

    // 'font-palette'
    KRYS_NODISCARD inline css::computed::FontPalette FontPalette() const noexcept;
    inline void SetFontPalette(css::computed::FontPalette) noexcept;

    // 'font-size'
    KRYS_NODISCARD inline css::computed::FontSize SpecifiedFontSize() const noexcept;
    inline void SetFontSize(css::computed::FontSize) noexcept;

    // 'font-size-adjust'
    KRYS_NODISCARD inline css::computed::FontSizeAdjust FontSizeAdjust() const noexcept;
    inline void SetFontSizeAdjust(css::computed::FontSizeAdjust) noexcept;

    // 'font-style'
    KRYS_NODISCARD inline css::computed::FontStyle FontStyle() const noexcept;
    inline void SetFontStyle(css::computed::FontStyle) noexcept;

    // 'font-synthesis-small-caps'
    KRYS_NODISCARD inline css::computed::FontSynthesisSmallCaps FontSynthesisSmallCaps() const noexcept;
    inline void SetFontSynthesisSmallCaps(css::computed::FontSynthesisSmallCaps) noexcept;

    // 'font-synthesis-style'
    KRYS_NODISCARD inline css::computed::FontSynthesisStyle FontSynthesisStyle() const noexcept;
    inline void SetFontSynthesisStyle(css::computed::FontSynthesisStyle) noexcept;

    // 'font-synthesis-weight'
    KRYS_NODISCARD inline css::computed::FontSynthesisWeight FontSynthesisWeight() const noexcept;
    inline void SetFontSynthesisWeight(css::computed::FontSynthesisWeight) noexcept;

    // 'font-variant-alternates'
    KRYS_NODISCARD inline css::computed::FontVariantAlternates FontVariantAlternates() const noexcept;
    inline void SetFontVariantAlternates(css::computed::FontVariantAlternates) noexcept;

    // 'font-variant-caps'
    KRYS_NODISCARD inline css::computed::FontVariantCaps FontVariantCaps() const noexcept;
    inline void SetFontVariantCaps(css::computed::FontVariantCaps) noexcept;

    // 'font-variant-east-asian'
    KRYS_NODISCARD inline css::computed::FontVariantEastAsian FontVariantEastAsian() const noexcept;
    inline void SetFontVariantEastAsian(css::computed::FontVariantEastAsian) noexcept;

    // 'font-variant-emoji'
    KRYS_NODISCARD inline css::computed::FontVariantEmoji FontVariantEmoji() const noexcept;
    inline void SetFontVariantEmoji(css::computed::FontVariantEmoji) noexcept;

    // 'font-variant-ligatures'
    KRYS_NODISCARD inline css::computed::FontVariantLigatures FontVariantLigatures() const noexcept;
    inline void SetFontVariantLigatures(css::computed::FontVariantLigatures) noexcept;

    // 'font-variant-numeric'
    KRYS_NODISCARD inline css::computed::FontVariantNumeric FontVariantNumeric() const noexcept;
    inline void SetFontVariantNumeric(css::computed::FontVariantNumeric) noexcept;

    // 'font-variant-position'
    KRYS_NODISCARD inline css::computed::FontVariantPosition FontVariantPosition() const noexcept;
    inline void SetFontVariantPosition(css::computed::FontVariantPosition) noexcept;

    // 'font-variation-settings'
    KRYS_NODISCARD inline css::computed::FontVariationSettings FontVariationSettings() const noexcept;
    inline void SetFontVariationSettings(css::computed::FontVariationSettings) noexcept;

    // 'font-weight'
    KRYS_NODISCARD inline css::computed::FontWeight FontWeight() const noexcept;
    inline void SetFontWeight(css::computed::FontWeight) noexcept;

    // 'font-width'
    KRYS_NODISCARD inline css::computed::FontWidth FontWidth() const noexcept;
    inline void SetFontWidth(css::computed::FontWidth) noexcept;

    // 'text-orientation'
    KRYS_NODISCARD inline web::TextOrientation ComputedTextOrientation() const noexcept;
    inline bool SetTextOrientation(web::TextOrientation) noexcept;

    // 'text-rendering'
    KRYS_NODISCARD inline css::computed::TextRendering TextRendering() const noexcept;
    inline void SetTextRendering(css::computed::TextRendering) noexcept;

    // 'zoom'
    KRYS_NODISCARD inline css::computed::Zoom Zoom() const noexcept;
    inline bool SetZoom(css::computed::Zoom) noexcept;

    // '-internal-locale'
    KRYS_NODISCARD inline css::computed::ContentLanguage Locale() const noexcept;
    inline void SetLocale(css::computed::ContentLanguage) noexcept;

    // 'letter-spacing'
    KRYS_NODISCARD inline const css::computed::LetterSpacing &ComputedLetterSpacing() const noexcept;
    inline void SetLetterSpacing(css::computed::LetterSpacing) noexcept;

    // 'text-autospace'
    KRYS_NODISCARD inline css::computed::TextAutospace TextAutospace() const noexcept;
    inline void SetTextAutospace(css::computed::TextAutospace) noexcept;

    // 'text-spacing-trim'
    KRYS_NODISCARD inline css::computed::TextSpacingTrim TextSpacingTrim() const noexcept;
    inline void SetTextSpacingTrim(css::computed::TextSpacingTrim) noexcept;

    // 'word-spacing'
    KRYS_NODISCARD inline const css::computed::WordSpacing &ComputedWordSpacing() const noexcept;
    inline void SetWordSpacing(css::computed::WordSpacing) noexcept;

    // 'accent-color'
    KRYS_NODISCARD inline const css::computed::AccentColor &AccentColor() const noexcept;
    inline void SetAccentColor(css::computed::AccentColor) noexcept;

    // 'align-content'
    KRYS_NODISCARD inline css::computed::AlignContent AlignContent() const noexcept;
    inline void SetAlignContent(css::computed::AlignContent) noexcept;

    // 'align-items'
    KRYS_NODISCARD inline css::computed::AlignItems AlignItems() const noexcept;
    inline void SetAlignItems(css::computed::AlignItems) noexcept;

    // 'align-self'
    KRYS_NODISCARD inline css::computed::AlignSelf AlignSelf() const noexcept;
    inline void SetAlignSelf(css::computed::AlignSelf) noexcept;

    // 'alignment-baseline'
    KRYS_NODISCARD inline css::computed::AlignmentBaseline AlignmentBaseline() const noexcept;
    inline void SetAlignmentBaseline(css::computed::AlignmentBaseline) noexcept;

    // 'anchor-name'
    KRYS_NODISCARD inline const css::computed::AnchorName &AnchorNames() const noexcept;
    inline void SetAnchorNames(css::computed::AnchorName) noexcept;

    // 'anchor-scope'
    KRYS_NODISCARD inline const css::computed::NameScope &AnchorScope() const noexcept;
    inline void SetAnchorScope(css::computed::NameScope) noexcept;

    // 'aspect-ratio'
    KRYS_NODISCARD inline const css::computed::AspectRatio &AspectRatio() const noexcept;
    inline void SetAspectRatio(css::computed::AspectRatio) noexcept;

    // 'backdrop-filter'
    KRYS_NODISCARD inline const css::computed::Filter &BackdropFilter() const noexcept;
    inline void SetBackdropFilter(css::computed::Filter) noexcept;

    // 'backface-visibility'
    KRYS_NODISCARD inline css::computed::BackfaceVisibility BackfaceVisibility() const noexcept;
    inline void SetBackfaceVisibility(css::computed::BackfaceVisibility) noexcept;

    // 'background-color'
    KRYS_NODISCARD inline const css::computed::Color &BackgroundColor() const noexcept;
    inline void SetBackgroundColor(css::computed::Color) noexcept;

    // 'baseline-shift'
    KRYS_NODISCARD inline const css::computed::BaselineShift &BaselineShift() const noexcept;
    inline void SetBaselineShift(css::computed::BaselineShift) noexcept;

    // 'block-ellipsis'
    KRYS_NODISCARD inline const css::computed::BlockEllipsis &BlockEllipsis() const noexcept;
    inline void SetBlockEllipsis(css::computed::BlockEllipsis) noexcept;

    // 'block-step-align'
    KRYS_NODISCARD inline css::computed::BlockStepAlign BlockStepAlign() const noexcept;
    inline void SetBlockStepAlign(css::computed::BlockStepAlign) noexcept;

    // 'block-step-insert'
    KRYS_NODISCARD inline css::computed::BlockStepInsert BlockStepInsert() const noexcept;
    inline void SetBlockStepInsert(css::computed::BlockStepInsert) noexcept;

    // 'block-step-round'
    KRYS_NODISCARD inline css::computed::BlockStepRound BlockStepRound() const noexcept;
    inline void SetBlockStepRound(css::computed::BlockStepRound) noexcept;

    // 'block-step-size'
    KRYS_NODISCARD inline const css::computed::BlockStepSize &BlockStepSize() const noexcept;
    inline void SetBlockStepSize(css::computed::BlockStepSize) noexcept;

    // 'border-collapse'
    KRYS_NODISCARD inline css::computed::BorderCollapse BorderCollapse() const noexcept;
    inline void SetBorderCollapse(css::computed::BorderCollapse) noexcept;

    // 'border-image-outset'
    KRYS_NODISCARD inline const css::computed::BorderImageOutset &BorderImageOutset() const noexcept;
    inline void SetBorderImageOutset(css::computed::BorderImageOutset) noexcept;

    // 'border-image-repeat'
    KRYS_NODISCARD inline const css::computed::BorderImageRepeat &BorderImageRepeat() const noexcept;
    inline void SetBorderImageRepeat(css::computed::BorderImageRepeat) noexcept;

    // 'border-image-slice'
    KRYS_NODISCARD inline const css::computed::BorderImageSlice &BorderImageSlice() const noexcept;
    inline void SetBorderImageSlice(css::computed::BorderImageSlice) noexcept;

    // 'border-image-source'
    KRYS_NODISCARD inline const css::computed::BorderImageSource &BorderImageSource() const noexcept;
    inline void SetBorderImageSource(css::computed::BorderImageSource) noexcept;

    // 'border-image-width'
    KRYS_NODISCARD inline const css::computed::BorderImageWidth &BorderImageWidth() const noexcept;
    inline void SetBorderImageWidth(css::computed::BorderImageWidth) noexcept;

    // 'border-spacing'
    KRYS_NODISCARD inline const css::computed::BorderSpacing &BorderSpacing() const noexcept;
    inline void SetBorderSpacing(css::computed::BorderSpacing) noexcept;

    // 'box-decoration-break'
    KRYS_NODISCARD inline css::computed::BoxDecorationBreak BoxDecorationBreak() const noexcept;
    inline void SetBoxDecorationBreak(css::computed::BoxDecorationBreak) noexcept;

    // 'box-shadow'
    KRYS_NODISCARD inline const css::computed::BoxShadow &BoxShadow() const noexcept;
    inline void SetBoxShadow(css::computed::BoxShadow) noexcept;

    // 'box-sizing'
    KRYS_NODISCARD inline css::computed::BoxSizing BoxSizing() const noexcept;
    inline void SetBoxSizing(css::computed::BoxSizing) noexcept;

    // 'break-after'
    KRYS_NODISCARD inline css::computed::BreakBetween BreakAfter() const noexcept;
    inline void SetBreakAfter(css::computed::BreakBetween) noexcept;

    // 'break-before'
    KRYS_NODISCARD inline css::computed::BreakBetween BreakBefore() const noexcept;
    inline void SetBreakBefore(css::computed::BreakBetween) noexcept;

    // 'break-inside'
    KRYS_NODISCARD inline css::computed::BreakInside BreakInside() const noexcept;
    inline void SetBreakInside(css::computed::BreakInside) noexcept;

    // 'caption-side'
    KRYS_NODISCARD inline css::computed::CaptionSide CaptionSide() const noexcept;
    inline void SetCaptionSide(css::computed::CaptionSide) noexcept;

    // 'caret-color'
    KRYS_NODISCARD inline const css::computed::CaretColor &CaretColor() const noexcept;
    inline void SetCaretColor(css::computed::CaretColor) noexcept;

    // 'clear'
    KRYS_NODISCARD inline css::computed::Clear Clear() const noexcept;
    inline void SetClear(css::computed::Clear) noexcept;

    // 'clip'
    KRYS_NODISCARD inline const css::computed::Clip &Clip() const noexcept;
    inline void SetClip(css::computed::Clip) noexcept;

    // 'clip-path'
    KRYS_NODISCARD inline const css::computed::ClipPath &ClipPath() const noexcept;
    inline void SetClipPath(css::computed::ClipPath) noexcept;

    // 'clip-rule'
    KRYS_NODISCARD inline css::computed::ClipRule ClipRule() const noexcept;
    inline void SetClipRule(css::computed::ClipRule) noexcept;

    // 'color'
    KRYS_NODISCARD const Colour &Color() const noexcept;
    inline void SetColor(Colour) noexcept;
    KRYS_NODISCARD inline bool HasExplicitlySetColor() const noexcept;
    inline void SetHasExplicitlySetColor(bool) noexcept;

    // 'color-interpolation'
    KRYS_NODISCARD inline css::computed::ColorInterpolation ColorInterpolation() const noexcept;
    inline void SetColorInterpolation(css::computed::ColorInterpolation) noexcept;

    // 'color-interpolation-filters'
    KRYS_NODISCARD inline css::computed::ColorInterpolation ColorInterpolationFilters() const noexcept;
    inline void SetColorInterpolationFilters(css::computed::ColorInterpolation) noexcept;

    // 'column-count'
    KRYS_NODISCARD inline css::computed::ColumnCount ColumnCount() const noexcept;
    inline void SetColumnCount(css::computed::ColumnCount) noexcept;

    // 'column-fill'
    KRYS_NODISCARD inline css::computed::ColumnFill ColumnFill() const noexcept;
    inline void SetColumnFill(css::computed::ColumnFill) noexcept;

    // 'column-gap'
    KRYS_NODISCARD inline const css::computed::GapGutter &ColumnGap() const noexcept;
    inline void SetColumnGap(css::computed::GapGutter) noexcept;

    // 'column-rule-color'
    KRYS_NODISCARD inline const css::computed::Color &ColumnRuleColor() const noexcept;
    inline void SetColumnRuleColor(css::computed::Color) noexcept;

    // 'column-rule-style'
    KRYS_NODISCARD inline css::computed::BorderStyle ColumnRuleStyle() const noexcept;
    inline void SetColumnRuleStyle(css::computed::BorderStyle) noexcept;

    // 'column-rule-width'
    KRYS_NODISCARD inline css::computed::LineWidth ColumnRuleWidth() const noexcept;
    inline void SetColumnRuleWidth(css::computed::LineWidth) noexcept;

    // 'column-span'
    KRYS_NODISCARD inline css::computed::ColumnSpan ColumnSpan() const noexcept;
    inline void SetColumnSpan(css::computed::ColumnSpan) noexcept;

    // 'column-width'
    KRYS_NODISCARD inline css::computed::ColumnWidth ColumnWidth() const noexcept;
    inline void SetColumnWidth(css::computed::ColumnWidth) noexcept;

    // 'contain'
    KRYS_NODISCARD inline css::computed::Contain Contain() const noexcept;
    inline void SetContain(css::computed::Contain) noexcept;

    // 'container-name'
    KRYS_NODISCARD inline const css::computed::ContainerName &ContainerNames() const noexcept;
    inline void SetContainerNames(css::computed::ContainerName) noexcept;

    // 'container-type'
    KRYS_NODISCARD inline css::computed::ContainerType ContainerType() const noexcept;
    inline void SetContainerType(css::computed::ContainerType) noexcept;

    // 'content'
    KRYS_NODISCARD inline const css::computed::Content &Content() const noexcept;
    inline void SetContent(css::computed::Content) noexcept;

    // 'content-visibility'
    KRYS_NODISCARD inline css::computed::ContentVisibility ContentVisibility() const noexcept;
    inline void SetContentVisibility(css::computed::ContentVisibility) noexcept;

    // 'continue'
    KRYS_NODISCARD inline css::computed::OverflowContinue OverflowContinue() const noexcept;
    inline void SetOverflowContinue(css::computed::OverflowContinue) noexcept;

    // 'counter-increment'

    // 'counter-reset'

    // 'counter-set'

    // 'counter-increment'
    KRYS_NODISCARD inline const css::computed::CounterIncrement &CounterIncrement() const noexcept;
    inline void SetCounterIncrement(css::computed::CounterIncrement) noexcept;

    // 'counter-reset'
    KRYS_NODISCARD inline const css::computed::CounterReset &CounterReset() const noexcept;
    inline void SetCounterReset(css::computed::CounterReset) noexcept;

    // 'counter-set'
    KRYS_NODISCARD inline const css::computed::CounterSet &CounterSet() const noexcept;
    inline void SetCounterSet(css::computed::CounterSet) noexcept;

    // 'cursor'
    KRYS_NODISCARD inline css::computed::Cursor Cursor() const noexcept;
    inline void SetCursor(css::computed::Cursor) noexcept;

    // 'cx'
    KRYS_NODISCARD inline const css::computed::SVGCenterCoordinateComponent &Cx() const noexcept;
    inline void SetCx(css::computed::SVGCenterCoordinateComponent) noexcept;

    // 'cy'
    KRYS_NODISCARD inline const css::computed::SVGCenterCoordinateComponent &Cy() const noexcept;
    inline void SetCy(css::computed::SVGCenterCoordinateComponent) noexcept;

    // 'd'
    KRYS_NODISCARD inline const css::computed::SVGPathData &D() const noexcept;
    inline void SetD(css::computed::SVGPathData) noexcept;

    // 'dominant-baseline'
    KRYS_NODISCARD inline css::computed::DominantBaseline DominantBaseline() const noexcept;
    inline void SetDominantBaseline(css::computed::DominantBaseline) noexcept;

    // 'dynamic-range-limit'
    KRYS_NODISCARD inline const css::computed::DynamicRangeLimit &DynamicRangeLimit() const noexcept;
    inline void SetDynamicRangeLimit(css::computed::DynamicRangeLimit) noexcept;

    // 'empty-cells'
    KRYS_NODISCARD inline css::computed::EmptyCells EmptyCells() const noexcept;
    inline void SetEmptyCells(css::computed::EmptyCells) noexcept;

    // 'field-sizing'
    KRYS_NODISCARD inline css::computed::FieldSizing FieldSizing() const noexcept;
    inline void SetFieldSizing(css::computed::FieldSizing) noexcept;

    // 'fill'
    KRYS_NODISCARD inline const css::computed::SVGPaint &Fill() const noexcept;
    inline void SetFill(css::computed::SVGPaint) noexcept;

    // 'fill-opacity'
    KRYS_NODISCARD inline css::computed::Opacity FillOpacity() const noexcept;
    inline void SetFillOpacity(css::computed::Opacity) noexcept;

    // 'fill-rule'
    KRYS_NODISCARD inline css::computed::FillRule FillRule() const noexcept;
    inline void SetFillRule(css::computed::FillRule) noexcept;

    // 'filter'
    KRYS_NODISCARD inline const css::computed::Filter &Filter() const noexcept;
    inline void SetFilter(css::computed::Filter) noexcept;

    // 'fit-tolerance'
    KRYS_NODISCARD inline const css::computed::FitTolerance &FitTolerance() const noexcept;
    inline void SetFitTolerance(css::computed::FitTolerance) noexcept;

    // 'flex-basis'
    KRYS_NODISCARD inline const css::computed::FlexBasis &FlexBasis() const noexcept;
    inline void SetFlexBasis(css::computed::FlexBasis) noexcept;

    // 'flex-direction'
    KRYS_NODISCARD inline css::computed::FlexDirection FlexDirection() const noexcept;
    inline void SetFlexDirection(css::computed::FlexDirection) noexcept;

    // 'flex-grow'
    KRYS_NODISCARD inline css::computed::FlexGrow FlexGrow() const noexcept;
    inline void SetFlexGrow(css::computed::FlexGrow) noexcept;

    // 'flex-shrink'
    KRYS_NODISCARD inline css::computed::FlexShrink FlexShrink() const noexcept;
    inline void SetFlexShrink(css::computed::FlexShrink) noexcept;

    // 'flex-wrap'
    KRYS_NODISCARD inline css::computed::FlexWrap FlexWrap() const noexcept;
    inline void SetFlexWrap(css::computed::FlexWrap) noexcept;

    // 'float'
    KRYS_NODISCARD inline css::computed::Float Floating() const noexcept;
    inline void SetFloating(css::computed::Float) noexcept;

    // 'flood-color'
    KRYS_NODISCARD inline const css::computed::Color &FloodColor() const noexcept;
    inline void SetFloodColor(css::computed::Color) noexcept;

    // 'flood-opacity'
    KRYS_NODISCARD inline css::computed::Opacity FloodOpacity() const noexcept;
    inline void SetFloodOpacity(css::computed::Opacity) noexcept;

    // 'grid-auto-columns'
    KRYS_NODISCARD inline const css::computed::GridTrackSizes &GridAutoColumns() const noexcept;
    inline void SetGridAutoColumns(css::computed::GridTrackSizes) noexcept;

    // 'grid-auto-flow'
    KRYS_NODISCARD inline css::computed::GridAutoFlow GridAutoFlow() const noexcept;
    inline void SetGridAutoFlow(css::computed::GridAutoFlow) noexcept;

    // 'grid-auto-rows'
    KRYS_NODISCARD inline const css::computed::GridTrackSizes &GridAutoRows() const noexcept;
    inline void SetGridAutoRows(css::computed::GridTrackSizes) noexcept;

    // 'grid-column-end'
    KRYS_NODISCARD inline const css::computed::GridPosition &GridItemColumnEnd() const noexcept;
    inline void SetGridItemColumnEnd(css::computed::GridPosition) noexcept;

    // 'grid-column-start'
    KRYS_NODISCARD inline const css::computed::GridPosition &GridItemColumnStart() const noexcept;
    inline void SetGridItemColumnStart(css::computed::GridPosition) noexcept;

    // 'grid-row-end'
    KRYS_NODISCARD inline const css::computed::GridPosition &GridItemRowEnd() const noexcept;
    inline void SetGridItemRowEnd(css::computed::GridPosition) noexcept;

    // 'grid-row-start'
    KRYS_NODISCARD inline const css::computed::GridPosition &GridItemRowStart() const noexcept;
    inline void SetGridItemRowStart(css::computed::GridPosition) noexcept;

    // 'grid-template-areas'
    KRYS_NODISCARD inline const css::computed::GridTemplateAreas &GridTemplateAreas() const noexcept;
    inline void SetGridTemplateAreas(css::computed::GridTemplateAreas) noexcept;

    // 'grid-template-columns'
    KRYS_NODISCARD inline const css::computed::GridTemplateList &GridTemplateColumns() const noexcept;
    inline void SetGridTemplateColumns(css::computed::GridTemplateList) noexcept;

    // 'grid-template-rows'
    KRYS_NODISCARD inline const css::computed::GridTemplateList &GridTemplateRows() const noexcept;
    inline void SetGridTemplateRows(css::computed::GridTemplateList) noexcept;

    // 'hanging-punctuation'
    KRYS_NODISCARD inline css::computed::HangingPunctuation HangingPunctuation() const noexcept;
    inline void SetHangingPunctuation(css::computed::HangingPunctuation) noexcept;

    // 'hyphenate-character'
    KRYS_NODISCARD inline const css::computed::HyphenateCharacter &HyphenateCharacter() const noexcept;
    inline void SetHyphenateCharacter(css::computed::HyphenateCharacter) noexcept;

    // 'hyphenate-limit-chars'
    KRYS_NODISCARD inline css::computed::HyphenateLimitChars HyphenateLimitChars() const noexcept;
    inline void SetHyphenateLimitChars(css::computed::HyphenateLimitChars) noexcept;

    // 'hyphenate-limit-lines'
    KRYS_NODISCARD inline css::computed::HyphenateLimitLines HyphenateLimitLines() const noexcept;
    inline void SetHyphenateLimitLines(css::computed::HyphenateLimitLines) noexcept;

    // 'hyphens'
    KRYS_NODISCARD inline css::computed::Hyphens Hyphens() const noexcept;
    inline void SetHyphens(css::computed::Hyphens) noexcept;

    // 'image-orientation'
    KRYS_NODISCARD inline css::computed::ImageOrientation ImageOrientation() const noexcept;
    inline void SetImageOrientation(css::computed::ImageOrientation) noexcept;

    // 'image-rendering'
    KRYS_NODISCARD inline css::computed::ImageRendering ImageRendering() const noexcept;
    inline void SetImageRendering(css::computed::ImageRendering) noexcept;

    // 'initial-letter'
    KRYS_NODISCARD inline const css::computed::InitialLetter &InitialLetter() const noexcept;
    inline void SetInitialLetter(css::computed::InitialLetter) noexcept;

    // 'input-security'
    KRYS_NODISCARD inline css::computed::InputSecurity InputSecurity() const noexcept;
    inline void SetInputSecurity(css::computed::InputSecurity) noexcept;

    // 'isolation'
    KRYS_NODISCARD inline css::computed::Isolation Isolation() const noexcept;
    inline void SetIsolation(css::computed::Isolation) noexcept;

    // 'justify-content'
    KRYS_NODISCARD inline css::computed::JustifyContent JustifyContent() const noexcept;
    inline void SetJustifyContent(css::computed::JustifyContent) noexcept;

    // 'justify-items'
    KRYS_NODISCARD inline css::computed::JustifyItems JustifyItems() const noexcept;
    inline void SetJustifyItems(css::computed::JustifyItems) noexcept;

    // 'justify-self'
    KRYS_NODISCARD inline css::computed::JustifySelf JustifySelf() const noexcept;
    inline void SetJustifySelf(css::computed::JustifySelf) noexcept;

    // 'lighting-color'
    KRYS_NODISCARD inline const css::computed::Color &LightingColor() const noexcept;
    inline void SetLightingColor(css::computed::Color) noexcept;

    // 'line-break'
    KRYS_NODISCARD inline css::computed::LineBreak LineBreak() const noexcept;
    inline void SetLineBreak(css::computed::LineBreak) noexcept;

    // 'line-fit-edge'
    KRYS_NODISCARD inline css::computed::LineFitEdge LineFitEdge() const noexcept;
    inline void SetLineFitEdge(css::computed::LineFitEdge) noexcept;

    // 'line-height'
    KRYS_NODISCARD inline const css::computed::LineHeight &LineHeight() const noexcept;
    inline void SetLineHeight(css::computed::LineHeight) noexcept;

    // 'list-style-image'
    KRYS_NODISCARD inline const css::computed::ImageOrNone &ListStyleImage() const noexcept;
    inline void SetListStyleImage(css::computed::ImageOrNone) noexcept;

    // 'list-style-position'
    KRYS_NODISCARD inline css::computed::ListStylePosition ListStylePosition() const noexcept;
    inline void SetListStylePosition(css::computed::ListStylePosition) noexcept;

    // 'list-style-type'
    KRYS_NODISCARD inline const css::computed::ListStyleType &ListStyleType() const noexcept;
    inline void SetListStyleType(css::computed::ListStyleType) noexcept;

    // 'margin-trim'
    KRYS_NODISCARD inline css::computed::MarginTrim MarginTrim() const noexcept;
    inline void SetMarginTrim(css::computed::MarginTrim) noexcept;

    // 'marker-end'
    KRYS_NODISCARD inline const css::computed::SVGMarkerResource &MarkerEnd() const noexcept;
    inline void SetMarkerEnd(css::computed::SVGMarkerResource) noexcept;

    // 'marker-mid'
    KRYS_NODISCARD inline const css::computed::SVGMarkerResource &MarkerMid() const noexcept;
    inline void SetMarkerMid(css::computed::SVGMarkerResource) noexcept;

    // 'marker-start'
    KRYS_NODISCARD inline const css::computed::SVGMarkerResource &MarkerStart() const noexcept;
    inline void SetMarkerStart(css::computed::SVGMarkerResource) noexcept;

    // 'mask-border-outset'
    KRYS_NODISCARD inline const css::computed::MaskBorderOutset &MaskBorderOutset() const noexcept;
    inline void SetMaskBorderOutset(css::computed::MaskBorderOutset) noexcept;

    // 'mask-border-repeat'
    KRYS_NODISCARD inline const css::computed::MaskBorderRepeat &MaskBorderRepeat() const noexcept;
    inline void SetMaskBorderRepeat(css::computed::MaskBorderRepeat) noexcept;

    // 'mask-border-slice'
    KRYS_NODISCARD inline const css::computed::MaskBorderSlice &MaskBorderSlice() const noexcept;
    inline void SetMaskBorderSlice(css::computed::MaskBorderSlice) noexcept;

    // 'mask-border-source'
    KRYS_NODISCARD inline const css::computed::MaskBorderSource &MaskBorderSource() const noexcept;
    inline void SetMaskBorderSource(css::computed::MaskBorderSource) noexcept;

    // 'mask-border-width'
    KRYS_NODISCARD inline const css::computed::MaskBorderWidth &MaskBorderWidth() const noexcept;
    inline void SetMaskBorderWidth(css::computed::MaskBorderWidth) noexcept;

    // 'mask-type'
    KRYS_NODISCARD inline css::computed::MaskType MaskType() const noexcept;
    inline void SetMaskType(css::computed::MaskType) noexcept;

    // 'math-shift'
    KRYS_NODISCARD inline css::computed::MathShift MathShift() const noexcept;
    inline void SetMathShift(css::computed::MathShift) noexcept;

    // 'math-style'
    KRYS_NODISCARD inline css::computed::MathStyle MathStyle() const noexcept;
    inline void SetMathStyle(css::computed::MathStyle) noexcept;

    // 'max-lines'
    KRYS_NODISCARD inline css::computed::MaxLines MaxLines() const noexcept;
    inline void SetMaxLines(css::computed::MaxLines) noexcept;

    // 'mix-blend-mode'
    KRYS_NODISCARD inline css::computed::MixBlendMode MixBlendMode() const noexcept;
    inline void SetMixBlendMode(css::computed::MixBlendMode) noexcept;

    // 'object-fit'
    KRYS_NODISCARD inline css::computed::ObjectFit ObjectFit() const noexcept;
    inline void SetObjectFit(css::computed::ObjectFit) noexcept;

    // 'object-position'
    KRYS_NODISCARD inline const css::computed::ObjectPosition &ObjectPosition() const noexcept;
    inline void SetObjectPosition(css::computed::ObjectPosition) noexcept;

    // 'offset-anchor'
    KRYS_NODISCARD inline const css::computed::OffsetAnchor &OffsetAnchor() const noexcept;
    inline void SetOffsetAnchor(css::computed::OffsetAnchor) noexcept;

    // 'offset-distance'
    KRYS_NODISCARD inline const css::computed::OffsetDistance &OffsetDistance() const noexcept;
    inline void SetOffsetDistance(css::computed::OffsetDistance) noexcept;

    // 'offset-path'
    KRYS_NODISCARD inline const css::computed::OffsetPath &OffsetPath() const noexcept;
    inline void SetOffsetPath(css::computed::OffsetPath) noexcept;

    // 'offset-position'
    KRYS_NODISCARD inline const css::computed::OffsetPosition &OffsetPosition() const noexcept;
    inline void SetOffsetPosition(css::computed::OffsetPosition) noexcept;

    // 'offset-rotate'
    KRYS_NODISCARD inline const css::computed::OffsetRotate &OffsetRotate() const noexcept;
    inline void SetOffsetRotate(css::computed::OffsetRotate) noexcept;

    // 'opacity'
    KRYS_NODISCARD inline css::computed::Opacity Opacity() const noexcept;
    inline void SetOpacity(css::computed::Opacity) noexcept;

    // 'order'
    KRYS_NODISCARD inline css::computed::Order Order() const noexcept;
    inline void SetOrder(css::computed::Order) noexcept;

    // 'orphans'
    KRYS_NODISCARD inline css::computed::Orphans Orphans() const noexcept;
    inline void SetOrphans(css::computed::Orphans) noexcept;

    // 'outline-color'
    KRYS_NODISCARD inline const css::computed::Color &OutlineColor() const noexcept;
    inline void SetOutlineColor(css::computed::Color) noexcept;

    // 'outline-offset'
    KRYS_NODISCARD css::computed::Length<> OutlineOffset() const noexcept;
    inline void SetOutlineOffset(css::computed::Length<>) noexcept;

    // 'outline-style'
    KRYS_NODISCARD inline css::computed::OutlineStyle OutlineStyle() const noexcept;
    inline void SetOutlineStyle(css::computed::OutlineStyle) noexcept;

    // 'outline-width'
    KRYS_NODISCARD css::computed::LineWidth OutlineWidth() const noexcept;
    inline void SetOutlineWidth(css::computed::LineWidth) noexcept;

    // 'overflow-anchor'
    KRYS_NODISCARD inline css::computed::OverflowAnchor OverflowAnchor() const noexcept;
    inline void SetOverflowAnchor(css::computed::OverflowAnchor) noexcept;

    // 'overflow-wrap'
    KRYS_NODISCARD inline css::computed::OverflowWrap OverflowWrap() const noexcept;
    inline void SetOverflowWrap(css::computed::OverflowWrap) noexcept;

    // 'overlay'
    KRYS_NODISCARD inline css::computed::Overlay Overlay() const noexcept;
    inline void SetOverlay(css::computed::Overlay) noexcept;

    // 'paint-order'
    KRYS_NODISCARD inline css::computed::PaintOrder PaintOrder() const noexcept;
    inline void SetPaintOrder(css::computed::PaintOrder) noexcept;

    // 'perspective'
    KRYS_NODISCARD inline const css::computed::Perspective &Perspective() const noexcept;
    inline void SetPerspective(css::computed::Perspective) noexcept;

    // 'perspective-origin'
    KRYS_NODISCARD inline const css::computed::PerspectiveOrigin &PerspectiveOrigin() const noexcept;
    inline void SetPerspectiveOrigin(css::computed::PerspectiveOrigin) noexcept;

    // 'pointer-events'
    KRYS_NODISCARD inline css::computed::PointerEvents PointerEvents() const noexcept;
    inline void SetPointerEvents(css::computed::PointerEvents) noexcept;

    // 'position'
    KRYS_NODISCARD inline css::computed::PositionType Position() const noexcept;
    inline void SetPosition(css::computed::PositionType) noexcept;

    // 'position-anchor'
    KRYS_NODISCARD inline const css::computed::PositionAnchor &PositionAnchor() const noexcept;
    inline void SetPositionAnchor(css::computed::PositionAnchor) noexcept;

    // 'position-area'
    KRYS_NODISCARD inline css::computed::PositionArea PositionArea() const noexcept;
    inline void SetPositionArea(css::computed::PositionArea) noexcept;

    // 'position-try-fallbacks'
    KRYS_NODISCARD inline const css::computed::PositionTryFallbacks &PositionTryFallbacks() const noexcept;
    inline void SetPositionTryFallbacks(css::computed::PositionTryFallbacks) noexcept;

    // 'position-try-order'
    KRYS_NODISCARD inline css::computed::PositionTryOrder PositionTryOrder() const noexcept;
    inline void SetPositionTryOrder(css::computed::PositionTryOrder) noexcept;

    // 'position-visibility'
    KRYS_NODISCARD inline css::computed::PositionVisibility PositionVisibility() const noexcept;
    inline void SetPositionVisibility(css::computed::PositionVisibility) noexcept;

    // 'print-color-adjust'
    KRYS_NODISCARD inline css::computed::PrintColorAdjust PrintColorAdjust() const noexcept;
    inline void SetPrintColorAdjust(css::computed::PrintColorAdjust) noexcept;

    // 'quotes'
    KRYS_NODISCARD inline const css::computed::Quotes &Quotes() const noexcept;
    inline void SetQuotes(css::computed::Quotes) noexcept;

    // 'r'
    KRYS_NODISCARD inline const css::computed::SVGRadius &R() const noexcept;
    inline void SetR(css::computed::SVGRadius) noexcept;

    // 'resize'
    KRYS_NODISCARD inline css::computed::Resize Resize() const noexcept;
    inline void SetResize(css::computed::Resize) noexcept;

    // 'rotate'
    KRYS_NODISCARD inline const css::computed::Rotate &Rotate() const noexcept;
    inline void SetRotate(css::computed::Rotate) noexcept;

    // 'row-gap'
    KRYS_NODISCARD inline const css::computed::GapGutter &RowGap() const noexcept;
    inline void SetRowGap(css::computed::GapGutter) noexcept;

    // 'ruby-align'
    KRYS_NODISCARD inline css::computed::RubyAlign RubyAlign() const noexcept;
    inline void SetRubyAlign(css::computed::RubyAlign) noexcept;

    // 'ruby-overhang'
    KRYS_NODISCARD inline css::computed::RubyOverhang RubyOverhang() const noexcept;
    inline void SetRubyOverhang(css::computed::RubyOverhang) noexcept;

    // 'rx'
    KRYS_NODISCARD inline const css::computed::SVGRadiusComponent &Rx() const noexcept;
    inline void SetRx(css::computed::SVGRadiusComponent) noexcept;

    // 'ry'
    KRYS_NODISCARD inline const css::computed::SVGRadiusComponent &Ry() const noexcept;
    inline void SetRy(css::computed::SVGRadiusComponent) noexcept;

    // 'scale'
    KRYS_NODISCARD inline const css::computed::Scale &Scale() const noexcept;
    inline void SetScale(css::computed::Scale) noexcept;

    // 'scroll-behavior'
    KRYS_NODISCARD inline css::computed::ScrollBehavior ScrollBehavior() const noexcept;
    inline void SetScrollBehavior(css::computed::ScrollBehavior) noexcept;

    // 'scroll-snap-align'
    KRYS_NODISCARD inline const css::computed::ScrollSnapAlign &ScrollSnapAlign() const noexcept;
    inline void SetScrollSnapAlign(css::computed::ScrollSnapAlign) noexcept;

    // 'scroll-snap-stop'
    KRYS_NODISCARD inline css::computed::ScrollSnapStop ScrollSnapStop() const noexcept;
    inline void SetScrollSnapStop(css::computed::ScrollSnapStop) noexcept;

    // 'scroll-snap-type'
    KRYS_NODISCARD inline const css::computed::ScrollSnapType &ScrollSnapType() const noexcept;
    inline void SetScrollSnapType(css::computed::ScrollSnapType) noexcept;

    // 'scroll-timeline-axis'
    KRYS_NODISCARD inline const css::computed::ProgressTimelineAxes &ScrollTimelineAxes() const noexcept;
    inline void SetScrollTimelineAxes(css::computed::ProgressTimelineAxes) noexcept;

    // 'scroll-timeline-name'
    KRYS_NODISCARD inline const css::computed::ProgressTimelineNames &ScrollTimelineNames() const noexcept;
    inline void SetScrollTimelineNames(css::computed::ProgressTimelineNames) noexcept;

    // 'scrollbar-color'
    KRYS_NODISCARD inline const css::computed::ScrollbarColor &ScrollbarColor() const noexcept;
    inline void SetScrollbarColor(css::computed::ScrollbarColor) noexcept;

    // 'scrollbar-gutter'
    KRYS_NODISCARD inline const css::computed::ScrollbarGutter &ScrollbarGutter() const noexcept;
    inline void SetScrollbarGutter(css::computed::ScrollbarGutter) noexcept;

    // 'scrollbar-width'
    KRYS_NODISCARD inline css::computed::ScrollbarWidth ScrollbarWidth() const noexcept;
    inline void SetScrollbarWidth(css::computed::ScrollbarWidth) noexcept;

    // 'shape-image-threshold'
    KRYS_NODISCARD inline css::computed::ShapeImageThreshold ShapeImageThreshold() const noexcept;
    inline void SetShapeImageThreshold(css::computed::ShapeImageThreshold) noexcept;

    // 'shape-margin'
    KRYS_NODISCARD inline const css::computed::ShapeMargin &ShapeMargin() const noexcept;
    inline void SetShapeMargin(css::computed::ShapeMargin) noexcept;

    // 'shape-outside'
    KRYS_NODISCARD inline const css::computed::ShapeOutside &ShapeOutside() const noexcept;
    inline void SetShapeOutside(css::computed::ShapeOutside) noexcept;

    // 'shape-rendering'
    KRYS_NODISCARD inline css::computed::ShapeRendering ShapeRendering() const noexcept;
    inline void SetShapeRendering(css::computed::ShapeRendering) noexcept;

    // 'speak-as'
    KRYS_NODISCARD inline css::computed::SpeakAs SpeakAs() const noexcept;
    inline void SetSpeakAs(css::computed::SpeakAs) noexcept;

    // 'stop-color'
    KRYS_NODISCARD inline const css::computed::Color &StopColor() const noexcept;
    inline void SetStopColor(css::computed::Color) noexcept;

    // 'stop-opacity'
    KRYS_NODISCARD inline css::computed::Opacity StopOpacity() const noexcept;
    inline void SetStopOpacity(css::computed::Opacity) noexcept;

    // 'stroke'
    KRYS_NODISCARD inline const css::computed::SVGPaint &Stroke() const noexcept;
    inline void SetStroke(css::computed::SVGPaint) noexcept;

    // 'stroke-color'
    KRYS_NODISCARD inline const css::computed::Color &StrokeColor() const noexcept;
    inline void SetStrokeColor(css::computed::Color) noexcept;
    KRYS_NODISCARD inline bool HasExplicitlySetStrokeColor() const noexcept;
    inline void SetHasExplicitlySetStrokeColor(bool) noexcept;

    // 'stroke-dasharray'
    KRYS_NODISCARD inline const css::computed::StrokeDasharray &StrokeDashArray() const noexcept;
    inline void SetStrokeDashArray(css::computed::StrokeDasharray) noexcept;

    // 'stroke-dashoffset'
    KRYS_NODISCARD inline const css::computed::StrokeDashoffset &StrokeDashOffset() const noexcept;
    inline void SetStrokeDashOffset(css::computed::StrokeDashoffset) noexcept;

    // 'stroke-linecap'
    KRYS_NODISCARD inline css::computed::StrokeLinecap StrokeLinecap() const noexcept;
    inline void SetStrokeLinecap(css::computed::StrokeLinecap) noexcept;

    // 'stroke-linejoin'
    KRYS_NODISCARD inline css::computed::StrokeLinejoin StrokeLinejoin() const noexcept;
    inline void SetStrokeLinejoin(css::computed::StrokeLinejoin) noexcept;

    // 'stroke-miterlimit'
    KRYS_NODISCARD inline css::computed::StrokeMiterlimit StrokeMiterLimit() const noexcept;
    inline void SetStrokeMiterLimit(css::computed::StrokeMiterlimit) noexcept;

    // 'stroke-opacity'
    KRYS_NODISCARD inline css::computed::Opacity StrokeOpacity() const noexcept;
    inline void SetStrokeOpacity(css::computed::Opacity) noexcept;

    // 'stroke-width'
    KRYS_NODISCARD inline const css::computed::StrokeWidth &StrokeWidth() const noexcept;
    inline void SetStrokeWidth(css::computed::StrokeWidth) noexcept;
    KRYS_NODISCARD inline bool HasExplicitlySetStrokeWidth() const noexcept;
    inline void SetHasExplicitlySetStrokeWidth(bool) noexcept;

    // 'tab-size'
    KRYS_NODISCARD inline const css::computed::TabSize &TabSize() const noexcept;
    inline void SetTabSize(css::computed::TabSize) noexcept;

    // 'table-layout'
    KRYS_NODISCARD inline css::computed::TableLayout TableLayout() const noexcept;
    inline void SetTableLayout(css::computed::TableLayout) noexcept;

    // 'text-align'
    KRYS_NODISCARD inline css::computed::TextAlign TextAlign() const noexcept;
    inline void SetTextAlign(css::computed::TextAlign) noexcept;

    // 'text-align-last'
    KRYS_NODISCARD inline css::computed::TextAlignLast TextAlignLast() const noexcept;
    inline void SetTextAlignLast(css::computed::TextAlignLast) noexcept;

    // 'text-anchor'
    KRYS_NODISCARD inline css::computed::TextAnchor TextAnchor() const noexcept;
    inline void SetTextAnchor(css::computed::TextAnchor) noexcept;

    // 'text-box-edge'
    KRYS_NODISCARD inline css::computed::TextBoxEdge TextBoxEdge() const noexcept;
    inline void SetTextBoxEdge(css::computed::TextBoxEdge) noexcept;

    // 'text-box-trim'
    KRYS_NODISCARD inline css::computed::TextBoxTrim TextBoxTrim() const noexcept;
    inline void SetTextBoxTrim(css::computed::TextBoxTrim) noexcept;

    // 'text-combine-upright'
    KRYS_NODISCARD inline css::computed::TextCombineUpright TextCombine() const noexcept;
    inline void SetTextCombine(css::computed::TextCombineUpright) noexcept;

    // 'text-decoration-color'
    KRYS_NODISCARD inline const css::computed::Color &TextDecorationColor() const noexcept;
    inline void SetTextDecorationColor(css::computed::Color) noexcept;

    // 'text-decoration-line'
    KRYS_NODISCARD inline css::computed::TextDecorationLine TextDecorationLine() const noexcept;
    inline void SetTextDecorationLine(css::computed::TextDecorationLine) noexcept;

    // 'text-decoration-skip-ink'
    KRYS_NODISCARD inline css::computed::TextDecorationSkipInk TextDecorationSkipInk() const noexcept;
    inline void SetTextDecorationSkipInk(css::computed::TextDecorationSkipInk) noexcept;

    // 'text-decoration-style'
    KRYS_NODISCARD inline css::computed::TextDecorationStyle TextDecorationStyle() const noexcept;
    inline void SetTextDecorationStyle(css::computed::TextDecorationStyle) noexcept;

    // 'text-decoration-thickness'
    KRYS_NODISCARD inline const css::computed::TextDecorationThickness &
      TextDecorationThickness() const noexcept;
    inline void SetTextDecorationThickness(css::computed::TextDecorationThickness) noexcept;

    // 'text-emphasis-color'
    KRYS_NODISCARD inline const css::computed::Color &TextEmphasisColor() const noexcept;
    inline void SetTextEmphasisColor(css::computed::Color) noexcept;

    // 'text-emphasis-position'
    KRYS_NODISCARD inline css::computed::TextEmphasisPosition TextEmphasisPosition() const noexcept;
    inline void SetTextEmphasisPosition(css::computed::TextEmphasisPosition) noexcept;

    // 'text-emphasis-style'
    KRYS_NODISCARD inline const css::computed::TextEmphasisStyle &TextEmphasisStyle() const noexcept;
    inline void SetTextEmphasisStyle(css::computed::TextEmphasisStyle) noexcept;

    // 'text-group-align'
    KRYS_NODISCARD inline css::computed::TextGroupAlign TextGroupAlign() const noexcept;
    inline void SetTextGroupAlign(css::computed::TextGroupAlign) noexcept;

    // 'text-indent'
    KRYS_NODISCARD inline const css::computed::TextIndent &TextIndent() const noexcept;
    inline void SetTextIndent(css::computed::TextIndent) noexcept;

    // 'text-justify'
    KRYS_NODISCARD inline css::computed::TextJustify TextJustify() const noexcept;
    inline void SetTextJustify(css::computed::TextJustify) noexcept;

    // 'text-overflow'
    KRYS_NODISCARD inline css::computed::TextOverflow TextOverflow() const noexcept;
    inline void SetTextOverflow(css::computed::TextOverflow) noexcept;

    // 'text-shadow'
    KRYS_NODISCARD inline const css::computed::TextShadow &TextShadow() const noexcept;
    inline void SetTextShadow(css::computed::TextShadow) noexcept;

    // 'text-transform'
    KRYS_NODISCARD inline css::computed::TextTransform TextTransform() const noexcept;
    inline void SetTextTransform(css::computed::TextTransform) noexcept;

    // 'text-underline-offset'
    KRYS_NODISCARD inline const css::computed::TextUnderlineOffset &TextUnderlineOffset() const noexcept;
    inline void SetTextUnderlineOffset(css::computed::TextUnderlineOffset) noexcept;

    // 'text-underline-position'
    KRYS_NODISCARD inline css::computed::TextUnderlinePosition TextUnderlinePosition() const noexcept;
    inline void SetTextUnderlinePosition(css::computed::TextUnderlinePosition) noexcept;

    // 'text-wrap-mode'
    KRYS_NODISCARD inline css::computed::TextWrapMode TextWrapMode() const noexcept;
    inline void SetTextWrapMode(css::computed::TextWrapMode) noexcept;

    // 'text-wrap-style'
    KRYS_NODISCARD inline css::computed::TextWrapStyle TextWrapStyle() const noexcept;
    inline void SetTextWrapStyle(css::computed::TextWrapStyle) noexcept;

    // 'timeline-scope'
    KRYS_NODISCARD inline const css::computed::NameScope &TimelineScope() const noexcept;
    inline void SetTimelineScope(css::computed::NameScope) noexcept;

    // 'touch-action'
    KRYS_NODISCARD inline css::computed::TouchAction TouchAction() const noexcept;
    inline void SetTouchAction(css::computed::TouchAction) noexcept;

    // 'transform'
    KRYS_NODISCARD inline const css::computed::Transform &Transform() const noexcept;
    inline void SetTransform(css::computed::Transform) noexcept;

    // 'transform-box'
    KRYS_NODISCARD inline css::computed::TransformBox TransformBox() const noexcept;
    inline void SetTransformBox(css::computed::TransformBox) noexcept;

    // 'transform-origin'
    KRYS_NODISCARD inline const css::computed::TransformOrigin &TransformOrigin() const noexcept;
    inline void SetTransformOrigin(css::computed::TransformOrigin) noexcept;

    // 'transform-style'
    KRYS_NODISCARD inline css::computed::TransformStyle TransformStyle3D() const noexcept;
    inline void SetTransformStyle3D(css::computed::TransformStyle) noexcept;

    // 'translate'
    KRYS_NODISCARD inline const css::computed::Translate &Translate() const noexcept;
    inline void SetTranslate(css::computed::Translate) noexcept;

    // 'unicode-bidi'
    KRYS_NODISCARD inline css::computed::UnicodeBidi UnicodeBidi() const noexcept;
    inline void SetUnicodeBidi(css::computed::UnicodeBidi) noexcept;

    // 'user-select'
    KRYS_NODISCARD inline css::computed::UserSelect UserSelect() const noexcept;
    inline void SetUserSelect(css::computed::UserSelect) noexcept;

    // 'vector-effect'
    KRYS_NODISCARD inline css::computed::VectorEffect VectorEffect() const noexcept;
    inline void SetVectorEffect(css::computed::VectorEffect) noexcept;

    // 'vertical-align'
    KRYS_NODISCARD inline const css::computed::VerticalAlign &VerticalAlign() const noexcept;
    inline void SetVerticalAlign(css::computed::VerticalAlign) noexcept;

    // 'view-timeline-axis'
    KRYS_NODISCARD inline const css::computed::ProgressTimelineAxes &ViewTimelineAxes() const noexcept;
    inline void SetViewTimelineAxes(css::computed::ProgressTimelineAxes) noexcept;

    // 'view-timeline-inset'
    KRYS_NODISCARD inline const css::computed::ViewTimelineInset &ViewTimelineInsets() const noexcept;
    inline void SetViewTimelineInsets(css::computed::ViewTimelineInset) noexcept;

    // 'view-timeline-name'
    KRYS_NODISCARD inline const css::computed::ProgressTimelineNames &ViewTimelineNames() const noexcept;
    inline void SetViewTimelineNames(css::computed::ProgressTimelineNames) noexcept;

    // 'visibility'
    KRYS_NODISCARD inline css::computed::Visibility Visibility() const noexcept;
    inline void SetVisibility(css::computed::Visibility) noexcept;

    // 'white-space-collapse'
    KRYS_NODISCARD inline css::computed::WhiteSpaceCollapse WhiteSpaceCollapse() const noexcept;
    inline void SetWhiteSpaceCollapse(css::computed::WhiteSpaceCollapse) noexcept;

    // 'widows'
    KRYS_NODISCARD inline css::computed::Widows Widows() const noexcept;
    inline void SetWidows(css::computed::Widows) noexcept;

    // 'will-change'
    KRYS_NODISCARD inline const css::computed::WillChange &WillChange() const noexcept;
    inline void SetWillChange(css::computed::WillChange) noexcept;

    // 'word-break'
    KRYS_NODISCARD inline css::computed::WordBreak WordBreak() const noexcept;
    inline void SetWordBreak(css::computed::WordBreak) noexcept;

    // 'x'
    KRYS_NODISCARD inline const css::computed::SVGCoordinateComponent &X() const noexcept;
    inline void SetX(css::computed::SVGCoordinateComponent) noexcept;

    // 'y'
    KRYS_NODISCARD inline const css::computed::SVGCoordinateComponent &Y() const noexcept;
    inline void SetY(css::computed::SVGCoordinateComponent) noexcept;

    // 'z-index'
    KRYS_NODISCARD inline css::computed::ZIndex SpecifiedZIndex() const noexcept;
    inline void SetSpecifiedZIndex(css::computed::ZIndex) noexcept;

    // '-internal-text-decorations-in-effect'
    KRYS_NODISCARD inline css::computed::TextDecorationLine TextDecorationLineInEffect() const noexcept;
    inline void SetTextDecorationLineInEffect(css::computed::TextDecorationLine) noexcept;

    // '-internal-text-security'
    KRYS_NODISCARD inline css::computed::TextSecurity TextSecurity() const noexcept;
    inline void SetTextSecurity(css::computed::TextSecurity) noexcept;

    // '-internal-user-drag'
    KRYS_NODISCARD inline css::computed::UserDrag UserDrag() const noexcept;
    inline void SetUserDrag(css::computed::UserDrag) noexcept;

    // '-internal-user-modify'
    KRYS_NODISCARD inline css::computed::UserModify UserModify() const noexcept;
    inline void SetUserModify(css::computed::UserModify) noexcept;

    // 'border-bottom-color'
    KRYS_NODISCARD inline const css::computed::Color &BorderBottomColor() const noexcept;
    inline void SetBorderBottomColor(css::computed::Color) noexcept;

    // 'border-bottom-left-radius'
    KRYS_NODISCARD inline const css::computed::BorderRadiusValue &BorderBottomLeftRadius() const noexcept;
    inline void SetBorderBottomLeftRadius(css::computed::BorderRadiusValue) noexcept;
    KRYS_NODISCARD inline bool HasExplicitlySetBorderBottomLeftRadius() const noexcept;
    inline void SetHasExplicitlySetBorderBottomLeftRadius(bool) noexcept;

    // 'border-bottom-right-radius'
    KRYS_NODISCARD inline const css::computed::BorderRadiusValue &BorderBottomRightRadius() const noexcept;
    inline void SetBorderBottomRightRadius(css::computed::BorderRadiusValue) noexcept;
    KRYS_NODISCARD inline bool HasExplicitlySetBorderBottomRightRadius() const noexcept;
    inline void SetHasExplicitlySetBorderBottomRightRadius(bool) noexcept;

    // 'border-bottom-style'
    KRYS_NODISCARD inline css::computed::BorderStyle BorderBottomStyle() const noexcept;
    inline void SetBorderBottomStyle(css::computed::BorderStyle) noexcept;

    // 'border-bottom-width'
    KRYS_NODISCARD inline css::computed::LineWidth BorderBottomWidth() const noexcept;
    inline void SetBorderBottomWidth(css::computed::LineWidth) noexcept;

    // 'border-left-color'
    KRYS_NODISCARD inline const css::computed::Color &BorderLeftColor() const noexcept;
    inline void SetBorderLeftColor(css::computed::Color) noexcept;

    // 'border-left-style'
    KRYS_NODISCARD inline css::computed::BorderStyle BorderLeftStyle() const noexcept;
    inline void SetBorderLeftStyle(css::computed::BorderStyle) noexcept;

    // 'border-left-width'
    KRYS_NODISCARD inline css::computed::LineWidth BorderLeftWidth() const noexcept;
    inline void SetBorderLeftWidth(css::computed::LineWidth) noexcept;

    // 'border-right-color'
    KRYS_NODISCARD inline const css::computed::Color &BorderRightColor() const noexcept;
    inline void SetBorderRightColor(css::computed::Color) noexcept;

    // 'border-right-style'
    KRYS_NODISCARD inline css::computed::BorderStyle BorderRightStyle() const noexcept;
    inline void SetBorderRightStyle(css::computed::BorderStyle) noexcept;

    // 'border-right-width'
    KRYS_NODISCARD inline css::computed::LineWidth BorderRightWidth() const noexcept;
    inline void SetBorderRightWidth(css::computed::LineWidth) noexcept;

    // 'border-top-color'
    KRYS_NODISCARD inline const css::computed::Color &BorderTopColor() const noexcept;
    inline void SetBorderTopColor(css::computed::Color) noexcept;

    // 'border-top-left-radius'
    KRYS_NODISCARD inline const css::computed::BorderRadiusValue &BorderTopLeftRadius() const noexcept;
    inline void SetBorderTopLeftRadius(css::computed::BorderRadiusValue) noexcept;
    KRYS_NODISCARD inline bool HasExplicitlySetBorderTopLeftRadius() const noexcept;
    inline void SetHasExplicitlySetBorderTopLeftRadius(bool) noexcept;

    // 'border-top-right-radius'
    KRYS_NODISCARD inline const css::computed::BorderRadiusValue &BorderTopRightRadius() const noexcept;
    inline void SetBorderTopRightRadius(css::computed::BorderRadiusValue) noexcept;
    KRYS_NODISCARD inline bool HasExplicitlySetBorderTopRightRadius() const noexcept;
    inline void SetHasExplicitlySetBorderTopRightRadius(bool) noexcept;

    // 'border-top-style'
    KRYS_NODISCARD inline css::computed::BorderStyle BorderTopStyle() const noexcept;
    inline void SetBorderTopStyle(css::computed::BorderStyle) noexcept;

    // 'border-top-width'
    KRYS_NODISCARD inline css::computed::LineWidth BorderTopWidth() const noexcept;
    inline void SetBorderTopWidth(css::computed::LineWidth) noexcept;

    // 'bottom'
    KRYS_NODISCARD inline const css::computed::InsetEdge &Bottom() const noexcept;
    inline void SetBottom(css::computed::InsetEdge) noexcept;

    // 'contain-intrinsic-height'
    KRYS_NODISCARD inline const css::computed::ContainIntrinsicSize &ContainIntrinsicHeight() const noexcept;
    inline void SetContainIntrinsicHeight(css::computed::ContainIntrinsicSize) noexcept;

    // 'contain-intrinsic-width'
    KRYS_NODISCARD inline const css::computed::ContainIntrinsicSize &ContainIntrinsicWidth() const noexcept;
    inline void SetContainIntrinsicWidth(css::computed::ContainIntrinsicSize) noexcept;

    // 'corner-bottom-left-shape'
    KRYS_NODISCARD inline const css::computed::CornerShapeValue &CornerBottomLeftShape() const noexcept;
    inline void SetCornerBottomLeftShape(css::computed::CornerShapeValue) noexcept;

    // 'corner-bottom-right-shape'
    KRYS_NODISCARD inline const css::computed::CornerShapeValue &CornerBottomRightShape() const noexcept;
    inline void SetCornerBottomRightShape(css::computed::CornerShapeValue) noexcept;

    // 'corner-top-left-shape'
    KRYS_NODISCARD inline const css::computed::CornerShapeValue &CornerTopLeftShape() const noexcept;
    inline void SetCornerTopLeftShape(css::computed::CornerShapeValue) noexcept;

    // 'corner-top-right-shape'
    KRYS_NODISCARD inline const css::computed::CornerShapeValue &CornerTopRightShape() const noexcept;
    inline void SetCornerTopRightShape(css::computed::CornerShapeValue) noexcept;

    // 'height'
    KRYS_NODISCARD inline const css::computed::PreferredSize &Height() const noexcept;
    inline void SetHeight(css::computed::PreferredSize) noexcept;

    // 'left'
    KRYS_NODISCARD inline const css::computed::InsetEdge &Left() const noexcept;
    inline void SetLeft(css::computed::InsetEdge) noexcept;

    // 'margin-bottom'
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginBottom() const noexcept;
    inline void SetMarginBottom(css::computed::MarginEdge) noexcept;

    // 'margin-left'
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginLeft() const noexcept;
    inline void SetMarginLeft(css::computed::MarginEdge) noexcept;

    // 'margin-right'
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginRight() const noexcept;
    inline void SetMarginRight(css::computed::MarginEdge) noexcept;

    // 'margin-top'
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginTop() const noexcept;
    inline void SetMarginTop(css::computed::MarginEdge) noexcept;

    // 'max-height'
    KRYS_NODISCARD inline const css::computed::MaximumSize &MaxHeight() const noexcept;
    inline void SetMaxHeight(css::computed::MaximumSize) noexcept;

    // 'max-width'
    KRYS_NODISCARD inline const css::computed::MaximumSize &MaxWidth() const noexcept;
    inline void SetMaxWidth(css::computed::MaximumSize) noexcept;

    // 'min-height'
    KRYS_NODISCARD inline const css::computed::MinimumSize &MinHeight() const noexcept;
    inline void SetMinHeight(css::computed::MinimumSize) noexcept;

    // 'min-width'
    KRYS_NODISCARD inline const css::computed::MinimumSize &MinWidth() const noexcept;
    inline void SetMinWidth(css::computed::MinimumSize) noexcept;

    // 'overflow-x'
    KRYS_NODISCARD inline css::computed::Overflow OverflowX() const noexcept;
    inline void SetOverflowX(css::computed::Overflow) noexcept;

    // 'overflow-y'
    KRYS_NODISCARD inline css::computed::Overflow OverflowY() const noexcept;
    inline void SetOverflowY(css::computed::Overflow) noexcept;

    // 'overscroll-behavior-x'
    KRYS_NODISCARD inline css::computed::OverscrollBehavior OverscrollBehaviorX() const noexcept;
    inline void SetOverscrollBehaviorX(css::computed::OverscrollBehavior) noexcept;

    // 'overscroll-behavior-y'
    KRYS_NODISCARD inline css::computed::OverscrollBehavior OverscrollBehaviorY() const noexcept;
    inline void SetOverscrollBehaviorY(css::computed::OverscrollBehavior) noexcept;

    // 'padding-bottom'
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingBottom() const noexcept;
    inline void SetPaddingBottom(css::computed::PaddingEdge) noexcept;

    // 'padding-left'
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingLeft() const noexcept;
    inline void SetPaddingLeft(css::computed::PaddingEdge) noexcept;

    // 'padding-right'
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingRight() const noexcept;
    inline void SetPaddingRight(css::computed::PaddingEdge) noexcept;

    // 'padding-top'
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingTop() const noexcept;
    inline void SetPaddingTop(css::computed::PaddingEdge) noexcept;

    // 'right'
    KRYS_NODISCARD inline const css::computed::InsetEdge &Right() const noexcept;
    inline void SetRight(css::computed::InsetEdge) noexcept;

    // 'scroll-margin-bottom'
    KRYS_NODISCARD inline const css::computed::ScrollMarginEdge &ScrollMarginBottom() const noexcept;
    inline void SetScrollMarginBottom(css::computed::ScrollMarginEdge) noexcept;

    // 'scroll-margin-left'
    KRYS_NODISCARD inline const css::computed::ScrollMarginEdge &ScrollMarginLeft() const noexcept;
    inline void SetScrollMarginLeft(css::computed::ScrollMarginEdge) noexcept;

    // 'scroll-margin-right'
    KRYS_NODISCARD inline const css::computed::ScrollMarginEdge &ScrollMarginRight() const noexcept;
    inline void SetScrollMarginRight(css::computed::ScrollMarginEdge) noexcept;

    // 'scroll-margin-top'
    KRYS_NODISCARD inline const css::computed::ScrollMarginEdge &ScrollMarginTop() const noexcept;
    inline void SetScrollMarginTop(css::computed::ScrollMarginEdge) noexcept;

    // 'scroll-padding-bottom'
    KRYS_NODISCARD inline const css::computed::ScrollPaddingEdge &ScrollPaddingBottom() const noexcept;
    inline void SetScrollPaddingBottom(css::computed::ScrollPaddingEdge) noexcept;

    // 'scroll-padding-left'
    KRYS_NODISCARD inline const css::computed::ScrollPaddingEdge &ScrollPaddingLeft() const noexcept;
    inline void SetScrollPaddingLeft(css::computed::ScrollPaddingEdge) noexcept;

    // 'scroll-padding-right'
    KRYS_NODISCARD inline const css::computed::ScrollPaddingEdge &ScrollPaddingRight() const noexcept;
    inline void SetScrollPaddingRight(css::computed::ScrollPaddingEdge) noexcept;

    // 'scroll-padding-top'
    KRYS_NODISCARD inline const css::computed::ScrollPaddingEdge &ScrollPaddingTop() const noexcept;
    inline void SetScrollPaddingTop(css::computed::ScrollPaddingEdge) noexcept;

    // 'top'
    KRYS_NODISCARD inline const css::computed::InsetEdge &Top() const noexcept;
    inline void SetTop(css::computed::InsetEdge) noexcept;

    // 'width'
    KRYS_NODISCARD inline const css::computed::PreferredSize &Width() const noexcept;
    inline void SetWidth(css::computed::PreferredSize) noexcept;

    // Logical getters and setters for 'size' properties of type 'axis'.
    KRYS_NODISCARD inline const css::computed::PreferredSize &LogicalWidth(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::PreferredSize &LogicalHeight(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::PreferredSize &LogicalWidth() const noexcept;
    KRYS_NODISCARD inline const css::computed::PreferredSize &LogicalHeight() const noexcept;
    inline void SetLogicalWidth(css::computed::PreferredSize) noexcept;
    inline void SetLogicalHeight(css::computed::PreferredSize) noexcept;

    // Logical getters and setters for 'border-width' properties of type 'side'.
    KRYS_NODISCARD inline css::computed::LineWidth BorderWidthStart(WritingMode) const noexcept;
    KRYS_NODISCARD inline css::computed::LineWidth BorderWidthEnd(WritingMode) const noexcept;
    KRYS_NODISCARD inline css::computed::LineWidth BorderWidthBefore(WritingMode) const noexcept;
    KRYS_NODISCARD inline css::computed::LineWidth BorderWidthAfter(WritingMode) const noexcept;
    KRYS_NODISCARD inline css::computed::LineWidth BorderWidthLogicalLeft(WritingMode) const noexcept;
    KRYS_NODISCARD inline css::computed::LineWidth BorderWidthLogicalRight(WritingMode) const noexcept;
    KRYS_NODISCARD inline css::computed::LineWidth BorderWidthStart() const noexcept;
    KRYS_NODISCARD inline css::computed::LineWidth BorderWidthEnd() const noexcept;
    KRYS_NODISCARD inline css::computed::LineWidth BorderWidthBefore() const noexcept;
    KRYS_NODISCARD inline css::computed::LineWidth BorderWidthAfter() const noexcept;
    KRYS_NODISCARD inline css::computed::LineWidth BorderWidthLogicalLeft() const noexcept;
    KRYS_NODISCARD inline css::computed::LineWidth BorderWidthLogicalRight() const noexcept;
    inline void SetBorderWidthStart(css::computed::LineWidth) noexcept;
    inline void SetBorderWidthEnd(css::computed::LineWidth) noexcept;
    inline void SetBorderWidthBefore(css::computed::LineWidth) noexcept;
    inline void SetBorderWidthAfter(css::computed::LineWidth) noexcept;
    inline void SetBorderWidthLogicalLeft(css::computed::LineWidth) noexcept;
    inline void SetBorderWidthLogicalRight(css::computed::LineWidth) noexcept;

    // Logical getters and setters for 'inset' properties of type 'side'.
    KRYS_NODISCARD inline const css::computed::InsetEdge &InsetStart(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::InsetEdge &InsetEnd(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::InsetEdge &InsetBefore(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::InsetEdge &InsetAfter(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::InsetEdge &InsetLogicalLeft(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::InsetEdge &InsetLogicalRight(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::InsetEdge &InsetStart() const noexcept;
    KRYS_NODISCARD inline const css::computed::InsetEdge &InsetEnd() const noexcept;
    KRYS_NODISCARD inline const css::computed::InsetEdge &InsetBefore() const noexcept;
    KRYS_NODISCARD inline const css::computed::InsetEdge &InsetAfter() const noexcept;
    KRYS_NODISCARD inline const css::computed::InsetEdge &InsetLogicalLeft() const noexcept;
    KRYS_NODISCARD inline const css::computed::InsetEdge &InsetLogicalRight() const noexcept;
    inline void SetInsetStart(css::computed::InsetEdge) noexcept;
    inline void SetInsetEnd(css::computed::InsetEdge) noexcept;
    inline void SetInsetBefore(css::computed::InsetEdge) noexcept;
    inline void SetInsetAfter(css::computed::InsetEdge) noexcept;
    inline void SetInsetLogicalLeft(css::computed::InsetEdge) noexcept;
    inline void SetInsetLogicalRight(css::computed::InsetEdge) noexcept;

    // Logical getters and setters for 'margin' properties of type 'side'.
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginStart(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginEnd(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginBefore(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginAfter(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginLogicalLeft(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginLogicalRight(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginStart() const noexcept;
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginEnd() const noexcept;
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginBefore() const noexcept;
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginAfter() const noexcept;
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginLogicalLeft() const noexcept;
    KRYS_NODISCARD inline const css::computed::MarginEdge &MarginLogicalRight() const noexcept;
    inline void SetMarginStart(css::computed::MarginEdge) noexcept;
    inline void SetMarginEnd(css::computed::MarginEdge) noexcept;
    inline void SetMarginBefore(css::computed::MarginEdge) noexcept;
    inline void SetMarginAfter(css::computed::MarginEdge) noexcept;
    inline void SetMarginLogicalLeft(css::computed::MarginEdge) noexcept;
    inline void SetMarginLogicalRight(css::computed::MarginEdge) noexcept;

    // Logical getters and setters for 'max-size' properties of type 'axis'.
    KRYS_NODISCARD inline const css::computed::MaximumSize &LogicalMaxWidth(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::MaximumSize &LogicalMaxHeight(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::MaximumSize &LogicalMaxWidth() const noexcept;
    KRYS_NODISCARD inline const css::computed::MaximumSize &LogicalMaxHeight() const noexcept;
    inline void SetLogicalMaxWidth(css::computed::MaximumSize) noexcept;
    inline void SetLogicalMaxHeight(css::computed::MaximumSize) noexcept;

    // Logical getters and setters for 'min-size' properties of type 'axis'.
    KRYS_NODISCARD inline const css::computed::MinimumSize &LogicalMinWidth(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::MinimumSize &LogicalMinHeight(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::MinimumSize &LogicalMinWidth() const noexcept;
    KRYS_NODISCARD inline const css::computed::MinimumSize &LogicalMinHeight() const noexcept;
    inline void SetLogicalMinWidth(css::computed::MinimumSize) noexcept;
    inline void SetLogicalMinHeight(css::computed::MinimumSize) noexcept;

    // Logical getters and setters for 'padding' properties of type 'side'.
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingStart(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingEnd(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingBefore(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingAfter(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingLogicalLeft(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingLogicalRight(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingStart() const noexcept;
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingEnd() const noexcept;
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingBefore() const noexcept;
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingAfter() const noexcept;
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingLogicalLeft() const noexcept;
    KRYS_NODISCARD inline const css::computed::PaddingEdge &PaddingLogicalRight() const noexcept;
    inline void SetPaddingStart(css::computed::PaddingEdge) noexcept;
    inline void SetPaddingEnd(css::computed::PaddingEdge) noexcept;
    inline void SetPaddingBefore(css::computed::PaddingEdge) noexcept;
    inline void SetPaddingAfter(css::computed::PaddingEdge) noexcept;
    inline void SetPaddingLogicalLeft(css::computed::PaddingEdge) noexcept;
    inline void SetPaddingLogicalRight(css::computed::PaddingEdge) noexcept;

    // Logical getters and setters for 'contain-intrinsic-size' properties of type 'axis'.
    KRYS_NODISCARD inline const css::computed::ContainIntrinsicSize &
      LogicalContainIntrinsicWidth(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::ContainIntrinsicSize &
      LogicalContainIntrinsicHeight(WritingMode) const noexcept;
    KRYS_NODISCARD inline const css::computed::ContainIntrinsicSize &
      LogicalContainIntrinsicWidth() const noexcept;
    KRYS_NODISCARD inline const css::computed::ContainIntrinsicSize &
      LogicalContainIntrinsicHeight() const noexcept;
    inline void SetLogicalContainIntrinsicWidth(css::computed::ContainIntrinsicSize) noexcept;
    inline void SetLogicalContainIntrinsicHeight(css::computed::ContainIntrinsicSize) noexcept;

    // Operations on the whole style.

    /// @brief Whether every property and stored used value is the same, though the pseudo-element styles kept
    /// with the styles may differ.
    KRYS_NODISCARD bool operator==(const ComputedStyle &other) const noexcept;

    /// @brief Shares the properties of @p other that aren't inherited, leaving the state of the element.
    void CopyNonInheritedFrom(const ComputedStyle &other) noexcept;

    /// @brief Whether the properties that aren't inherited are the same.
    KRYS_NODISCARD bool NonInheritedEqual(const ComputedStyle &other) const noexcept;

    /// @brief Whether the properties inherited through the fast path (`inherited-fast-path`) are the same.
    KRYS_NODISCARD bool InheritedEqualFastPath(const ComputedStyle &other) const noexcept;

    /// @brief Whether the inherited properties outside the fast path are the same: with
    /// `InheritedEqualFastPath`, whether all of them are.
    KRYS_NODISCARD bool InheritedEqual(const ComputedStyle &other) const noexcept;

#pragma endregion

  private:
#pragma region Module data, for writing

    // These copy the group the data is in first, if another style shares it.

    KRYS_NODISCARD inline computed::AlignNonInheritedData &MutableAlignNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::AnchorPositionNonInheritedData &
      MutableAnchorPositionNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::AnimationsNonInheritedData &MutableAnimationsNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::BackgroundsNonInheritedData &
      MutableBackgroundsNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::BordersNonInheritedData &MutableBordersNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::BoxNonInheritedData &MutableBoxNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::BreakInheritedData &MutableBreakInheritedData() noexcept;

    KRYS_NODISCARD inline computed::BreakNonInheritedData &MutableBreakNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ColorAdjustInheritedData &MutableColorAdjustInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ColorHDRInheritedData &MutableColorHDRInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ColorNonInheritedData &MutableColorNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::CompositingNonInheritedData &
      MutableCompositingNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ContainNonInheritedData &MutableContainNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ContentInheritedData &MutableContentInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ContentNonInheritedData &MutableContentNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::CSS2NonInheritedData &MutableCSS2NonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::DisplayNonInheritedData &MutableDisplayNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::FillStrokeInheritedData &MutableFillStrokeInheritedData() noexcept;

    KRYS_NODISCARD inline computed::FilterEffectsInheritedData &MutableFilterEffectsInheritedData() noexcept;

    KRYS_NODISCARD inline computed::FilterEffectsNonInheritedData &
      MutableFilterEffectsNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::FlexboxNonInheritedData &MutableFlexboxNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::FontsInheritedData &MutableFontsInheritedData() noexcept;

    KRYS_NODISCARD inline computed::FormsNonInheritedData &MutableFormsNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::GapsNonInheritedData &MutableGapsNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::GridNonInheritedData &MutableGridNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ImagesInheritedData &MutableImagesInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ImagesNonInheritedData &MutableImagesNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::InlineInheritedData &MutableInlineInheritedData() noexcept;

    KRYS_NODISCARD inline computed::InlineNonInheritedData &MutableInlineNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ListsInheritedData &MutableListsInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ListsNonInheritedData &MutableListsNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::MaskingInheritedData &MutableMaskingInheritedData() noexcept;

    KRYS_NODISCARD inline computed::MaskingNonInheritedData &MutableMaskingNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::MathMLInheritedData &MutableMathMLInheritedData() noexcept;

    KRYS_NODISCARD inline computed::MotionNonInheritedData &MutableMotionNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::MulticolNonInheritedData &MutableMulticolNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::OverflowInheritedData &MutableOverflowInheritedData() noexcept;

    KRYS_NODISCARD inline computed::OverflowNonInheritedData &MutableOverflowNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::OverscrollNonInheritedData &MutableOverscrollNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::PointerEventsNonInheritedData &
      MutablePointerEventsNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::PositionNonInheritedData &MutablePositionNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::RhythmNonInheritedData &MutableRhythmNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::RubyInheritedData &MutableRubyInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ScrollAnchoringNonInheritedData &
      MutableScrollAnchoringNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ScrollAnimationsNonInheritedData &
      MutableScrollAnimationsNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ScrollbarsInheritedData &MutableScrollbarsInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ScrollbarsNonInheritedData &MutableScrollbarsNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ScrollSnapNonInheritedData &MutableScrollSnapNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ShapesNonInheritedData &MutableShapesNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::SizingNonInheritedData &MutableSizingNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::SpeechInheritedData &MutableSpeechInheritedData() noexcept;

    KRYS_NODISCARD inline computed::SVGInheritedData &MutableSVGInheritedData() noexcept;

    KRYS_NODISCARD inline computed::SVGNonInheritedData &MutableSVGNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::TablesInheritedData &MutableTablesInheritedData() noexcept;

    KRYS_NODISCARD inline computed::TablesNonInheritedData &MutableTablesNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::TextDecorationInheritedData &
      MutableTextDecorationInheritedData() noexcept;

    KRYS_NODISCARD inline computed::TextDecorationNonInheritedData &
      MutableTextDecorationNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::TextInheritedData &MutableTextInheritedData() noexcept;

    KRYS_NODISCARD inline computed::TextNonInheritedData &MutableTextNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::TransformsNonInheritedData &MutableTransformsNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::TransitionsNonInheritedData &
      MutableTransitionsNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::UIInheritedData &MutableUIInheritedData() noexcept;

    KRYS_NODISCARD inline computed::UINonInheritedData &MutableUINonInheritedData() noexcept;

    KRYS_NODISCARD inline used::AnchorPositionNonInheritedData &
      MutableUsedAnchorPositionNonInheritedData() noexcept;

    KRYS_NODISCARD inline used::ContainInheritedData &MutableUsedContainInheritedData() noexcept;

    KRYS_NODISCARD inline used::CSS2NonInheritedData &MutableUsedCSS2NonInheritedData() noexcept;

    KRYS_NODISCARD inline used::PointerEventsInheritedData &MutableUsedPointerEventsInheritedData() noexcept;

    KRYS_NODISCARD inline used::ScrollAnimationsNonInheritedData &
      MutableUsedScrollAnimationsNonInheritedData() noexcept;

    KRYS_NODISCARD inline used::TextDecorationInheritedData &
      MutableUsedTextDecorationInheritedData() noexcept;

    KRYS_NODISCARD inline used::UINonInheritedData &MutableUsedUINonInheritedData() noexcept;

    KRYS_NODISCARD inline used::ViewportInheritedData &MutableUsedViewportInheritedData() noexcept;

    KRYS_NODISCARD inline computed::ViewportNonInheritedData &MutableViewportNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::WillChangeNonInheritedData &MutableWillChangeNonInheritedData() noexcept;

    KRYS_NODISCARD inline computed::WritingModesInheritedData &MutableWritingModesInheritedData() noexcept;

    KRYS_NODISCARD inline computed::WritingModesNonInheritedData &
      MutableWritingModesNonInheritedData() noexcept;

#pragma endregion

    // Replaces @p a's data with @p b's, for `Replace`.
    ComputedStyle(ComputedStyle &a, ComputedStyle &&b) noexcept;

    KRYS_NODISCARD const computed::Color &UnresolvedColorForProperty(PropertyId colorProperty) const noexcept;
  };
}
