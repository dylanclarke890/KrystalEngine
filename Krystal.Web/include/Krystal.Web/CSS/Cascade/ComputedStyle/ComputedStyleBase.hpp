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
    struct Counters;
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

    /// @brief The storage of a computed style: its groups, which styles share until one writes to them, the
    /// flags it holds itself, and what isn't a property (the state of its element and the values the
    /// adjuster works out).
    /// @note The properties' accessors are in `ComputedStyleProperties`, which derives from this.
    class ComputedStyleBase
    {
      friend class ChangedAnimatablePropertiesFunctions;
      friend class ComputedStyle;
      friend class Inheritance;

    protected:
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
      enum CloneTag
      {
        Clone,
      };

      /// @brief Selects the constructor that creates a style with every initial value.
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

      KRYS_NODISCARD inline const computed::ColorAdjustInheritedData &
        ColorAdjustInheritedData() const noexcept;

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

      KRYS_NODISCARD inline const computed::MulticolNonInheritedData &
        MulticolNonInheritedData() const noexcept;

      KRYS_NODISCARD inline const computed::OverflowInheritedData &OverflowInheritedData() const noexcept;

      KRYS_NODISCARD inline const computed::OverflowNonInheritedData &
        OverflowNonInheritedData() const noexcept;

      KRYS_NODISCARD inline const computed::OverscrollNonInheritedData &
        OverscrollNonInheritedData() const noexcept;

      KRYS_NODISCARD inline const computed::PointerEventsNonInheritedData &
        PointerEventsNonInheritedData() const noexcept;

      KRYS_NODISCARD inline const computed::PositionNonInheritedData &
        PositionNonInheritedData() const noexcept;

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

      KRYS_NODISCARD inline const computed::ViewportNonInheritedData &
        ViewportNonInheritedData() const noexcept;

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

      /// @brief Whether the element is inert, from `inert` or a modal dialog.
      KRYS_NODISCARD inline bool EffectiveInert() const noexcept;

      inline void SetEffectiveInert(bool) noexcept;

      /// @brief Whether the element or an ancestor has an opacity of 0.
      KRYS_NODISCARD inline bool IsEffectivelyTransparent() const noexcept;

      inline void SetIsEffectivelyTransparent(bool) noexcept;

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

      /// @brief Whether a grouping property made the used `transform-style` flat.
      KRYS_NODISCARD inline bool TransformStyleForcedToFlat() const noexcept;

      inline void SetTransformStyleForcedToFlat(bool) noexcept;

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

      KRYS_NODISCARD bool CustomPropertyValueEqual(const ComputedStyleBase &other,
                                                   const CSSOMStringAtom &name) const noexcept;

      KRYS_NODISCARD bool CustomPropertiesEqual(const ComputedStyleBase &) const noexcept;

      /// @brief Shares @p other's custom properties where they're equal to these.
      void DeduplicateCustomProperties(const ComputedStyleBase &other) noexcept;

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
      KRYS_NODISCARD inline bool BorderEqual(const ComputedStyleBase &) const noexcept;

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

      KRYS_NODISCARD computed::Counters &AccessCounters() noexcept;

#pragma endregion

    protected:
#pragma region Module data, for writing

      // These copy the group the data is in first, if another style shares it.

      KRYS_NODISCARD inline computed::AlignNonInheritedData &MutableAlignNonInheritedData() noexcept;

      KRYS_NODISCARD inline computed::AnchorPositionNonInheritedData &
        MutableAnchorPositionNonInheritedData() noexcept;

      KRYS_NODISCARD inline computed::AnimationsNonInheritedData &
        MutableAnimationsNonInheritedData() noexcept;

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

      KRYS_NODISCARD inline computed::FilterEffectsInheritedData &
        MutableFilterEffectsInheritedData() noexcept;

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

      KRYS_NODISCARD inline computed::OverscrollNonInheritedData &
        MutableOverscrollNonInheritedData() noexcept;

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

      KRYS_NODISCARD inline computed::ScrollbarsNonInheritedData &
        MutableScrollbarsNonInheritedData() noexcept;

      KRYS_NODISCARD inline computed::ScrollSnapNonInheritedData &
        MutableScrollSnapNonInheritedData() noexcept;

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

      KRYS_NODISCARD inline computed::TransformsNonInheritedData &
        MutableTransformsNonInheritedData() noexcept;

      KRYS_NODISCARD inline computed::TransitionsNonInheritedData &
        MutableTransitionsNonInheritedData() noexcept;

      KRYS_NODISCARD inline computed::UIInheritedData &MutableUIInheritedData() noexcept;

      KRYS_NODISCARD inline computed::UINonInheritedData &MutableUINonInheritedData() noexcept;

      KRYS_NODISCARD inline used::AnchorPositionNonInheritedData &
        MutableUsedAnchorPositionNonInheritedData() noexcept;

      KRYS_NODISCARD inline used::ContainInheritedData &MutableUsedContainInheritedData() noexcept;

      KRYS_NODISCARD inline used::CSS2NonInheritedData &MutableUsedCSS2NonInheritedData() noexcept;

      KRYS_NODISCARD inline used::PointerEventsInheritedData &
        MutableUsedPointerEventsInheritedData() noexcept;

      KRYS_NODISCARD inline used::ScrollAnimationsNonInheritedData &
        MutableUsedScrollAnimationsNonInheritedData() noexcept;

      KRYS_NODISCARD inline used::TextDecorationInheritedData &
        MutableUsedTextDecorationInheritedData() noexcept;

      KRYS_NODISCARD inline used::UINonInheritedData &MutableUsedUINonInheritedData() noexcept;

      KRYS_NODISCARD inline used::ViewportInheritedData &MutableUsedViewportInheritedData() noexcept;

      KRYS_NODISCARD inline computed::ViewportNonInheritedData &MutableViewportNonInheritedData() noexcept;

      KRYS_NODISCARD inline computed::WillChangeNonInheritedData &
        MutableWillChangeNonInheritedData() noexcept;

      KRYS_NODISCARD inline computed::WritingModesInheritedData &MutableWritingModesInheritedData() noexcept;

      KRYS_NODISCARD inline computed::WritingModesNonInheritedData &
        MutableWritingModesNonInheritedData() noexcept;

#pragma endregion

      /// @brief Creates a style with every initial value.
      explicit ComputedStyleBase(CreateDefaultStyleTag) noexcept;

      /// @brief Creates a style sharing @p other's groups, without its cached pseudo-element styles.
      ComputedStyleBase(const ComputedStyleBase &other, CloneTag) noexcept;

      /// @brief Creates a style with @p a's storage, which takes @p b's.
      ComputedStyleBase(ComputedStyleBase &a, ComputedStyleBase &&b) noexcept;

      ComputedStyleBase(ComputedStyleBase &&) noexcept;

      ComputedStyleBase &operator=(ComputedStyleBase &&) noexcept;
    };
  }
}
