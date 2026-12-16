#pragma once

#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Paint/BlendMode.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/AnchorName.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/NameScope.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryFallbacks.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryOrder.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionVisibility.hpp"
#include "Krystal.Web/CSS/Box/Computed/MarginTrim.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakNonInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/BackdropFilterData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/GridData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/GridItemData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/MaskBorderData.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/CompositingNonInheritedData.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContainNonInheritedData.hpp"
#include "Krystal.Web/CSS/Content/Computed/ContentNonInheritedData.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Forms/Computed/FormsNonInheritedData.hpp"
#include "Krystal.Web/CSS/Gaps/Computed/GapsNonInheritedData.hpp"
#include "Krystal.Web/CSS/Grid/Computed/FitTolerance.hpp"
#include "Krystal.Web/CSS/Inline/Computed/InitialLetter.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextBoxTrim.hpp"
#include "Krystal.Web/CSS/Lists/Computed/Counters.hpp"
#include "Krystal.Web/CSS/Masking/Computed/Clip.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Motion/Computed/MotionNonInheritedData.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/MaxLines.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/OverflowContinue.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/ScrollbarGutter.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/ScrollBehavior.hpp"
#include "Krystal.Web/CSS/PointerEvents/Computed/TouchAction.hpp"
#include "Krystal.Web/CSS/Position/Computed/Overlay.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/RhythmNonInheritedData.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ProgressTimelineAxes.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ProgressTimelineName.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ScrollTimelines.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ViewTimelineInset.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ViewTimelines.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsNonInheritedData.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollMargin.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollPadding.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapAlign.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapStop.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapType.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/ShapesNonInheritedData.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/ContainIntrinsicSize.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextGroupAlign.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationStyle.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationThickness.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/BackfaceVisibility.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Perspective.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/PerspectiveOrigin.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Rotate.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Scale.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformStyle.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Translate.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomPropertyMap.hpp"
#include "Krystal.Web/CSS/Viewport/Computed/ViewportNonInheritedData.hpp"
#include "Krystal.Web/CSS/WillChange/Computed/WillChangeNonInheritedData.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web::css::computed
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class RareNonInheritedData final : public RefCounted<RareNonInheritedData>
  {
  public:
    css::computed::AnchorName AnchorNames;
    css::computed::NameScope AnchorScope;
    uint8 BackfaceVisibility : EnumBitWidth<css::computed::BackfaceVisibility>;
    BreakNonInheritedData Break;
    CompositingNonInheritedData Compositing;
    ViewportNonInheritedData Viewport;
    WillChangeNonInheritedData WillChange;
    ShapesNonInheritedData Shapes;
    ScrollbarsNonInheritedData Scrollbars;
    RhythmNonInheritedData Rhythm;
    MotionNonInheritedData Motion;
    FormsNonInheritedData Forms;
    ContentNonInheritedData Content;
    ContainNonInheritedData Contain;
    css::computed::Clip Clip;
    css::computed::ClipPath ClipPath;
    GapsNonInheritedData Gaps;
    uint8 OverflowContinue : EnumBitWidth<css::computed::OverflowContinue>;
    css::computed::FitTolerance FitTolerance;
    css::computed::InitialLetter InitialLetter;
    css::computed::MarginTrim::RawType MarginTrim;
    css::computed::MaxLines MaxLines;
    uint8 OverflowAnchor : EnumBitWidth<web::OverflowAnchor>;
    uint8 Overlay : EnumBitWidth<css::computed::Overlay>;
    css::computed::Perspective Perspective;
    css::computed::PerspectiveOrigin PerspectiveOrigin;
    css::computed::PositionAnchor PositionAnchor;
    css::computed::PositionArea PositionArea;
    css::computed::PositionTryFallbacks PositionTryFallbacks;
    uint8 PositionTryOrder : EnumBitWidth<css::computed::PositionTryOrder>;
    css::computed::PositionVisibility::RawType PositionVisibility;
    css::computed::Rotate Rotate;
    css::computed::Scale Scale;
    uint8 ScrollBehavior : EnumBitWidth<css::computed::ScrollBehavior>;
    css::computed::ScrollSnapAlign ScrollSnapAlign;
    uint8 ScrollSnapStop : EnumBitWidth<css::computed::ScrollSnapStop>;
    css::computed::ScrollSnapType ScrollSnapType;
    css::computed::ProgressTimelineAxes ScrollTimelineAxes;
    css::computed::ProgressTimelineNames ScrollTimelineNames;
    css::computed::ScrollbarGutter ScrollbarGutter;
    uint8 TextBoxTrim : EnumBitWidth<css::computed::TextBoxTrim>;
    css::computed::Color TextDecorationColor;
    uint8 TextDecorationStyle : EnumBitWidth<css::computed::TextDecorationStyle>;
    css::computed::TextDecorationThickness TextDecorationThickness;
    uint8 TextGroupAlign : EnumBitWidth<css::computed::TextGroupAlign>;
    css::computed::NameScope TimelineScope;
    css::computed::TouchAction TouchAction;
    uint8 TransformStyle3D : EnumBitWidth<css::computed::TransformStyle>;
    css::computed::Translate Translate;
    css::computed::ProgressTimelineAxes ViewTimelineAxes;
    css::computed::ViewTimelineInset ViewTimelineInsets;
    css::computed::ProgressTimelineNames ViewTimelineNames;
    css::computed::ContainIntrinsicSize ContainIntrinsicHeight;
    css::computed::ContainIntrinsicSize ContainIntrinsicWidth;
    uint8 OverscrollBehaviorX : EnumBitWidth<web::OverscrollBehavior>;
    uint8 OverscrollBehaviorY : EnumBitWidth<web::OverscrollBehavior>;
    DataRef<BackdropFilterData> BackdropFilter;
    css::computed::Counters Counters;
    DataRef<GridData> Grid;
    DataRef<GridItemData> GridItem;
    DataRef<MaskBorderData> MaskBorder;
    css::computed::ScrollMarginBox ScrollMargin;
    css::computed::ScrollPaddingBox ScrollPadding;

    // Not properties.
    DataRef<css::computed::CustomPropertyMap> CustomProperties;
    HashSet<CSSOMStringAtom> CustomPaintWatchedProperties;
    css::computed::ScrollTimelines ScrollTimelines;
    css::computed::ViewTimelines ViewTimelines;
    CSSOMStringAtom PseudoElementNameArgument;
    Maybe<size_t> UsedPositionOptionIndex;
    uint8 AnchorFunctionScrollCompensatedAxes : 2;
    bool TransformStyleForcedToFlat : 1;
    bool NativeAppearanceDisabled : 1;
    bool UsesAnchorFunctions : 1;
    bool IsPopoverInvoker : 1;
    bool UseSVGZoomRulesForLength : 1;

    KRYS_NODISCARD static Ref<RareNonInheritedData> Create() noexcept;

    KRYS_NODISCARD Ref<RareNonInheritedData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const RareNonInheritedData &) const noexcept;

  private:
    RareNonInheritedData() noexcept;

    RareNonInheritedData(const RareNonInheritedData &other) noexcept;
  };
}
