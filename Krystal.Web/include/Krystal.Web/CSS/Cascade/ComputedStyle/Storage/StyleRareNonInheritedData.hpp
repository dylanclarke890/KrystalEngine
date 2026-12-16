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
#include "Krystal.Web/CSS/Break/Computed/BreakBetween.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakInside.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleBackdropFilterData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleGridData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleGridItemData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleMaskBorderData.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/Isolation.hpp"
#include "Krystal.Web/CSS/Contain/Computed/Contain.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContainerName.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContainerType.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContentVisibility.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Forms/Computed/FieldSizing.hpp"
#include "Krystal.Web/CSS/Forms/Computed/InputSecurity.hpp"
#include "Krystal.Web/CSS/Gaps/Computed/GapGutter.hpp"
#include "Krystal.Web/CSS/Grid/Computed/FitTolerance.hpp"
#include "Krystal.Web/CSS/Inline/Computed/InitialLetter.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextBoxTrim.hpp"
#include "Krystal.Web/CSS/Lists/Computed/Counters.hpp"
#include "Krystal.Web/CSS/Masking/Computed/Clip.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetAnchor.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetDistance.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetPath.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetPosition.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetRotate.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/MaxLines.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/OverflowContinue.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/ScrollbarGutter.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/ScrollBehavior.hpp"
#include "Krystal.Web/CSS/PointerEvents/Computed/TouchAction.hpp"
#include "Krystal.Web/CSS/Position/Computed/Overlay.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepAlign.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepInsert.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepRound.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepSize.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ProgressTimelineAxes.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ProgressTimelineName.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ScrollTimelines.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ViewTimelineInset.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ViewTimelines.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollMargin.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollPadding.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapAlign.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapStop.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapType.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/ShapeImageThreshold.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/ShapeMargin.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/ShapeOutside.hpp"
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
#include "Krystal.Web/CSS/Viewport/Computed/Zoom.hpp"
#include "Krystal.Web/CSS/WillChange/Computed/WillChange.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleRareNonInheritedData final : public RefCounted<StyleRareNonInheritedData>
  {
  public:
    css::computed::Zoom Zoom;
    css::computed::AnchorName AnchorNames;
    css::computed::NameScope AnchorScope;
    uint8 BackfaceVisibility : EnumBitWidth<css::computed::BackfaceVisibility>;
    uint8 BlockStepAlign : EnumBitWidth<css::computed::BlockStepAlign>;
    uint8 BlockStepInsert : EnumBitWidth<css::computed::BlockStepInsert>;
    uint8 BlockStepRound : EnumBitWidth<css::computed::BlockStepRound>;
    css::computed::BlockStepSize BlockStepSize;
    uint8 BreakAfter : EnumBitWidth<css::computed::BreakBetween>;
    uint8 BreakBefore : EnumBitWidth<css::computed::BreakBetween>;
    uint8 BreakInside : EnumBitWidth<css::computed::BreakInside>;
    css::computed::Clip Clip;
    css::computed::ClipPath ClipPath;
    css::computed::GapGutter ColumnGap;
    css::computed::Contain::RawType Contain;
    css::computed::ContainerName ContainerNames;
    uint8 ContainerType : EnumBitWidth<css::computed::ContainerType>;
    uint8 ContentVisibility : EnumBitWidth<css::computed::ContentVisibility>;
    uint8 OverflowContinue : EnumBitWidth<css::computed::OverflowContinue>;
    uint8 FieldSizing : EnumBitWidth<css::computed::FieldSizing>;
    css::computed::FitTolerance FitTolerance;
    css::computed::InitialLetter InitialLetter;
    uint8 InputSecurity : EnumBitWidth<css::computed::InputSecurity>;
    uint8 Isolation : EnumBitWidth<css::computed::Isolation>;
    css::computed::MarginTrim::RawType MarginTrim;
    css::computed::MaxLines MaxLines;
    uint8 EffectiveBlendMode : EnumBitWidth<krys::BlendMode>;
    css::computed::OffsetAnchor OffsetAnchor;
    css::computed::OffsetDistance OffsetDistance;
    css::computed::OffsetPath OffsetPath;
    css::computed::OffsetPosition OffsetPosition;
    css::computed::OffsetRotate OffsetRotate;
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
    css::computed::GapGutter RowGap;
    css::computed::Scale Scale;
    uint8 ScrollBehavior : EnumBitWidth<css::computed::ScrollBehavior>;
    css::computed::ScrollSnapAlign ScrollSnapAlign;
    uint8 ScrollSnapStop : EnumBitWidth<css::computed::ScrollSnapStop>;
    css::computed::ScrollSnapType ScrollSnapType;
    css::computed::ProgressTimelineAxes ScrollTimelineAxes;
    css::computed::ProgressTimelineNames ScrollTimelineNames;
    css::computed::ScrollbarGutter ScrollbarGutter;
    uint8 ScrollbarWidth : EnumBitWidth<css::computed::ScrollbarWidth>;
    css::computed::ShapeImageThreshold ShapeImageThreshold;
    css::computed::ShapeMargin ShapeMargin;
    css::computed::ShapeOutside ShapeOutside;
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
    css::computed::WillChange WillChange;
    css::computed::ContainIntrinsicSize ContainIntrinsicHeight;
    css::computed::ContainIntrinsicSize ContainIntrinsicWidth;
    uint8 OverscrollBehaviorX : EnumBitWidth<web::OverscrollBehavior>;
    uint8 OverscrollBehaviorY : EnumBitWidth<web::OverscrollBehavior>;
    DataRef<StyleBackdropFilterData> BackdropFilter;
    css::computed::Counters Counters;
    DataRef<StyleGridData> Grid;
    DataRef<StyleGridItemData> GridItem;
    DataRef<StyleMaskBorderData> MaskBorder;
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

    KRYS_NODISCARD static Ref<StyleRareNonInheritedData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleRareNonInheritedData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleRareNonInheritedData &) const noexcept;

  private:
    StyleRareNonInheritedData() noexcept;

    StyleRareNonInheritedData(const StyleRareNonInheritedData &other) noexcept;
  };
}
