#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleRareNonInheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleRareNonInheritedData::StyleRareNonInheritedData() noexcept
      : Zoom(css::computed::InitialZoom()), AnchorNames(css::computed::InitialAnchorNames()),
        AnchorScope(css::computed::InitialAnchorScope()),
        BackfaceVisibility(ToUnderlying(css::computed::InitialBackfaceVisibility())),
        BlockStepAlign(ToUnderlying(css::computed::InitialBlockStepAlign())),
        BlockStepInsert(ToUnderlying(css::computed::InitialBlockStepInsert())),
        BlockStepRound(ToUnderlying(css::computed::InitialBlockStepRound())),
        BlockStepSize(css::computed::InitialBlockStepSize()),
        BreakAfter(ToUnderlying(css::computed::InitialBreakAfter())),
        BreakBefore(ToUnderlying(css::computed::InitialBreakBefore())),
        BreakInside(ToUnderlying(css::computed::InitialBreakInside())), Clip(css::computed::InitialClip()),
        ClipPath(css::computed::InitialClipPath()), ColumnGap(css::computed::InitialColumnGap()),
        Contain(css::computed::InitialContain().ToRaw()),
        ContainerNames(css::computed::InitialContainerNames()),
        ContainerType(ToUnderlying(css::computed::InitialContainerType())),
        ContentVisibility(ToUnderlying(css::computed::InitialContentVisibility())),
        OverflowContinue(ToUnderlying(css::computed::InitialOverflowContinue())),
        FieldSizing(ToUnderlying(css::computed::InitialFieldSizing())),
        FitTolerance(css::computed::InitialFitTolerance()),
        InitialLetter(css::computed::InitialInitialLetter()),
        InputSecurity(ToUnderlying(css::computed::InitialInputSecurity())),
        Isolation(ToUnderlying(css::computed::InitialIsolation())),
        MarginTrim(css::computed::InitialMarginTrim().ToRaw()), MaxLines(css::computed::InitialMaxLines()),
        EffectiveBlendMode(ToUnderlying(css::computed::InitialBlendMode())),
        OffsetAnchor(css::computed::InitialOffsetAnchor()),
        OffsetDistance(css::computed::InitialOffsetDistance()),
        OffsetPath(css::computed::InitialOffsetPath()),
        OffsetPosition(css::computed::InitialOffsetPosition()),
        OffsetRotate(css::computed::InitialOffsetRotate()),
        OverflowAnchor(ToUnderlying(css::computed::InitialOverflowAnchor())),
        Overlay(ToUnderlying(css::computed::InitialOverlay())),
        Perspective(css::computed::InitialPerspective()),
        PerspectiveOrigin(css::computed::InitialPerspectiveOrigin()),
        PositionAnchor(css::computed::InitialPositionAnchor()),
        PositionArea(css::computed::InitialPositionArea()),
        PositionTryFallbacks(css::computed::InitialPositionTryFallbacks()),
        PositionTryOrder(ToUnderlying(css::computed::InitialPositionTryOrder())),
        PositionVisibility(css::computed::InitialPositionVisibility().ToRaw()),
        Rotate(css::computed::InitialRotate()), RowGap(css::computed::InitialRowGap()),
        Scale(css::computed::InitialScale()),
        ScrollBehavior(ToUnderlying(css::computed::InitialScrollBehavior())),
        ScrollSnapAlign(css::computed::InitialScrollSnapAlign()),
        ScrollSnapStop(ToUnderlying(css::computed::InitialScrollSnapStop())),
        ScrollSnapType(css::computed::InitialScrollSnapType()),
        ScrollTimelineAxes(css::computed::InitialScrollTimelineAxes()),
        ScrollTimelineNames(css::computed::InitialScrollTimelineNames()),
        ScrollbarGutter(css::computed::InitialScrollbarGutter()),
        ScrollbarWidth(ToUnderlying(css::computed::InitialScrollbarWidth())),
        ShapeImageThreshold(css::computed::InitialShapeImageThreshold()),
        ShapeMargin(css::computed::InitialShapeMargin()), ShapeOutside(css::computed::InitialShapeOutside()),
        TextBoxTrim(ToUnderlying(css::computed::InitialTextBoxTrim())),
        TextDecorationColor(css::computed::InitialTextDecorationColor()),
        TextDecorationStyle(ToUnderlying(css::computed::InitialTextDecorationStyle())),
        TextDecorationThickness(css::computed::InitialTextDecorationThickness()),
        TextGroupAlign(ToUnderlying(css::computed::InitialTextGroupAlign())),
        TimelineScope(css::computed::InitialTimelineScope()),
        TouchAction(css::computed::InitialTouchAction()),
        TransformStyle3D(ToUnderlying(css::computed::InitialTransformStyle3D())),
        Translate(css::computed::InitialTranslate()),
        ViewTimelineAxes(css::computed::InitialViewTimelineAxes()),
        ViewTimelineInsets(css::computed::InitialViewTimelineInsets()),
        ViewTimelineNames(css::computed::InitialViewTimelineNames()),
        WillChange(css::computed::InitialWillChange()),
        ContainIntrinsicHeight(css::computed::InitialContainIntrinsicHeight()),
        ContainIntrinsicWidth(css::computed::InitialContainIntrinsicWidth()),
        OverscrollBehaviorX(ToUnderlying(css::computed::InitialOverscrollBehaviorX())),
        OverscrollBehaviorY(ToUnderlying(css::computed::InitialOverscrollBehaviorY())),
        BackdropFilter(StyleBackdropFilterData::Create()), Counters(css::computed::Counters {}),
        Grid(StyleGridData::Create()), GridItem(StyleGridItemData::Create()),
        MaskBorder(StyleMaskBorderData::Create()),
        ScrollMargin(css::computed::ScrollMarginBox {css::computed::InitialScrollMarginBottom()}),
        ScrollPadding(css::computed::ScrollPaddingBox {css::computed::InitialScrollPaddingBottom()}),
        CustomProperties(css::computed::CustomPropertyMap::Create()), CustomPaintWatchedProperties(),
        ScrollTimelines(), ViewTimelines(), PseudoElementNameArgument(null), UsedPositionOptionIndex(null),
        AnchorFunctionScrollCompensatedAxes(0), TransformStyleForcedToFlat(false),
        NativeAppearanceDisabled(false), UsesAnchorFunctions(false), IsPopoverInvoker(false),
        UseSVGZoomRulesForLength(false)
  {
  }

  StyleRareNonInheritedData::StyleRareNonInheritedData(const StyleRareNonInheritedData &other) noexcept
      : RefCounted(), Zoom(other.Zoom), AnchorNames(other.AnchorNames), AnchorScope(other.AnchorScope),
        BackfaceVisibility(other.BackfaceVisibility), BlockStepAlign(other.BlockStepAlign),
        BlockStepInsert(other.BlockStepInsert), BlockStepRound(other.BlockStepRound),
        BlockStepSize(other.BlockStepSize), BreakAfter(other.BreakAfter), BreakBefore(other.BreakBefore),
        BreakInside(other.BreakInside), Clip(other.Clip), ClipPath(other.ClipPath),
        ColumnGap(other.ColumnGap), Contain(other.Contain), ContainerNames(other.ContainerNames),
        ContainerType(other.ContainerType), ContentVisibility(other.ContentVisibility),
        OverflowContinue(other.OverflowContinue), FieldSizing(other.FieldSizing),
        FitTolerance(other.FitTolerance), InitialLetter(other.InitialLetter),
        InputSecurity(other.InputSecurity), Isolation(other.Isolation), MarginTrim(other.MarginTrim),
        MaxLines(other.MaxLines), EffectiveBlendMode(other.EffectiveBlendMode),
        OffsetAnchor(other.OffsetAnchor), OffsetDistance(other.OffsetDistance), OffsetPath(other.OffsetPath),
        OffsetPosition(other.OffsetPosition), OffsetRotate(other.OffsetRotate),
        OverflowAnchor(other.OverflowAnchor), Overlay(other.Overlay), Perspective(other.Perspective),
        PerspectiveOrigin(other.PerspectiveOrigin), PositionAnchor(other.PositionAnchor),
        PositionArea(other.PositionArea), PositionTryFallbacks(other.PositionTryFallbacks),
        PositionTryOrder(other.PositionTryOrder), PositionVisibility(other.PositionVisibility),
        Rotate(other.Rotate), RowGap(other.RowGap), Scale(other.Scale), ScrollBehavior(other.ScrollBehavior),
        ScrollSnapAlign(other.ScrollSnapAlign), ScrollSnapStop(other.ScrollSnapStop),
        ScrollSnapType(other.ScrollSnapType), ScrollTimelineAxes(other.ScrollTimelineAxes),
        ScrollTimelineNames(other.ScrollTimelineNames), ScrollbarGutter(other.ScrollbarGutter),
        ScrollbarWidth(other.ScrollbarWidth), ShapeImageThreshold(other.ShapeImageThreshold),
        ShapeMargin(other.ShapeMargin), ShapeOutside(other.ShapeOutside), TextBoxTrim(other.TextBoxTrim),
        TextDecorationColor(other.TextDecorationColor), TextDecorationStyle(other.TextDecorationStyle),
        TextDecorationThickness(other.TextDecorationThickness), TextGroupAlign(other.TextGroupAlign),
        TimelineScope(other.TimelineScope), TouchAction(other.TouchAction),
        TransformStyle3D(other.TransformStyle3D), Translate(other.Translate),
        ViewTimelineAxes(other.ViewTimelineAxes), ViewTimelineInsets(other.ViewTimelineInsets),
        ViewTimelineNames(other.ViewTimelineNames), WillChange(other.WillChange),
        ContainIntrinsicHeight(other.ContainIntrinsicHeight),
        ContainIntrinsicWidth(other.ContainIntrinsicWidth), OverscrollBehaviorX(other.OverscrollBehaviorX),
        OverscrollBehaviorY(other.OverscrollBehaviorY), BackdropFilter(other.BackdropFilter),
        Counters(other.Counters), Grid(other.Grid), GridItem(other.GridItem), MaskBorder(other.MaskBorder),
        ScrollMargin(other.ScrollMargin), ScrollPadding(other.ScrollPadding),
        CustomProperties(other.CustomProperties),
        CustomPaintWatchedProperties(other.CustomPaintWatchedProperties),
        ScrollTimelines(other.ScrollTimelines), ViewTimelines(other.ViewTimelines),
        PseudoElementNameArgument(other.PseudoElementNameArgument),
        UsedPositionOptionIndex(other.UsedPositionOptionIndex),
        AnchorFunctionScrollCompensatedAxes(other.AnchorFunctionScrollCompensatedAxes),
        TransformStyleForcedToFlat(other.TransformStyleForcedToFlat),
        NativeAppearanceDisabled(other.NativeAppearanceDisabled),
        UsesAnchorFunctions(other.UsesAnchorFunctions), IsPopoverInvoker(other.IsPopoverInvoker),
        UseSVGZoomRulesForLength(other.UseSVGZoomRulesForLength)
  {
  }

  Ref<StyleRareNonInheritedData> StyleRareNonInheritedData::Create() noexcept
  {
    return AdoptRef(*new StyleRareNonInheritedData);
  }

  Ref<StyleRareNonInheritedData> StyleRareNonInheritedData::Copy() const noexcept
  {
    return AdoptRef(*new StyleRareNonInheritedData(*this));
  }

  bool StyleRareNonInheritedData::operator==(const StyleRareNonInheritedData &other) const noexcept
  {
    return Zoom == other.Zoom && AnchorNames == other.AnchorNames && AnchorScope == other.AnchorScope
           && BackfaceVisibility == other.BackfaceVisibility && BlockStepAlign == other.BlockStepAlign
           && BlockStepInsert == other.BlockStepInsert && BlockStepRound == other.BlockStepRound
           && BlockStepSize == other.BlockStepSize && BreakAfter == other.BreakAfter
           && BreakBefore == other.BreakBefore && BreakInside == other.BreakInside && Clip == other.Clip
           && ClipPath == other.ClipPath && ColumnGap == other.ColumnGap && Contain == other.Contain
           && ContainerNames == other.ContainerNames && ContainerType == other.ContainerType
           && ContentVisibility == other.ContentVisibility && OverflowContinue == other.OverflowContinue
           && FieldSizing == other.FieldSizing && FitTolerance == other.FitTolerance
           && InitialLetter == other.InitialLetter && InputSecurity == other.InputSecurity
           && Isolation == other.Isolation && MarginTrim == other.MarginTrim && MaxLines == other.MaxLines
           && EffectiveBlendMode == other.EffectiveBlendMode && OffsetAnchor == other.OffsetAnchor
           && OffsetDistance == other.OffsetDistance && OffsetPath == other.OffsetPath
           && OffsetPosition == other.OffsetPosition && OffsetRotate == other.OffsetRotate
           && OverflowAnchor == other.OverflowAnchor && Overlay == other.Overlay
           && Perspective == other.Perspective && PerspectiveOrigin == other.PerspectiveOrigin
           && PositionAnchor == other.PositionAnchor && PositionArea == other.PositionArea
           && PositionTryFallbacks == other.PositionTryFallbacks && PositionTryOrder == other.PositionTryOrder
           && PositionVisibility == other.PositionVisibility && Rotate == other.Rotate
           && RowGap == other.RowGap && Scale == other.Scale && ScrollBehavior == other.ScrollBehavior
           && ScrollSnapAlign == other.ScrollSnapAlign && ScrollSnapStop == other.ScrollSnapStop
           && ScrollSnapType == other.ScrollSnapType && ScrollTimelineAxes == other.ScrollTimelineAxes
           && ScrollTimelineNames == other.ScrollTimelineNames && ScrollbarGutter == other.ScrollbarGutter
           && ScrollbarWidth == other.ScrollbarWidth && ShapeImageThreshold == other.ShapeImageThreshold
           && ShapeMargin == other.ShapeMargin && ShapeOutside == other.ShapeOutside
           && TextBoxTrim == other.TextBoxTrim && TextDecorationColor == other.TextDecorationColor
           && TextDecorationStyle == other.TextDecorationStyle
           && TextDecorationThickness == other.TextDecorationThickness
           && TextGroupAlign == other.TextGroupAlign && TimelineScope == other.TimelineScope
           && TouchAction == other.TouchAction && TransformStyle3D == other.TransformStyle3D
           && Translate == other.Translate && ViewTimelineAxes == other.ViewTimelineAxes
           && ViewTimelineInsets == other.ViewTimelineInsets && ViewTimelineNames == other.ViewTimelineNames
           && WillChange == other.WillChange && ContainIntrinsicHeight == other.ContainIntrinsicHeight
           && ContainIntrinsicWidth == other.ContainIntrinsicWidth
           && OverscrollBehaviorX == other.OverscrollBehaviorX
           && OverscrollBehaviorY == other.OverscrollBehaviorY && BackdropFilter == other.BackdropFilter
           && Counters == other.Counters && Grid == other.Grid && GridItem == other.GridItem
           && MaskBorder == other.MaskBorder && ScrollMargin == other.ScrollMargin
           && ScrollPadding == other.ScrollPadding && CustomProperties == other.CustomProperties
           && CustomPaintWatchedProperties == other.CustomPaintWatchedProperties
           && ScrollTimelines == other.ScrollTimelines && ViewTimelines == other.ViewTimelines
           && PseudoElementNameArgument == other.PseudoElementNameArgument
           && UsedPositionOptionIndex == other.UsedPositionOptionIndex
           && AnchorFunctionScrollCompensatedAxes == other.AnchorFunctionScrollCompensatedAxes
           && TransformStyleForcedToFlat == other.TransformStyleForcedToFlat
           && NativeAppearanceDisabled == other.NativeAppearanceDisabled
           && UsesAnchorFunctions == other.UsesAnchorFunctions && IsPopoverInvoker == other.IsPopoverInvoker
           && UseSVGZoomRulesForLength == other.UseSVGZoomRulesForLength;
  }
}
