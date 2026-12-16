#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareNonInheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  RareNonInheritedData::RareNonInheritedData() noexcept
      : AnchorNames(css::computed::InitialAnchorNames()), AnchorScope(css::computed::InitialAnchorScope()),
        BackfaceVisibility(ToUnderlying(css::computed::InitialBackfaceVisibility())),
        Clip(css::computed::InitialClip()), ClipPath(css::computed::InitialClipPath()),
        OverflowContinue(ToUnderlying(css::computed::InitialOverflowContinue())),
        FitTolerance(css::computed::InitialFitTolerance()),
        InitialLetter(css::computed::InitialInitialLetter()),
        MarginTrim(css::computed::InitialMarginTrim().ToRaw()), MaxLines(css::computed::InitialMaxLines()),
        OverflowAnchor(ToUnderlying(css::computed::InitialOverflowAnchor())),
        Overlay(ToUnderlying(css::computed::InitialOverlay())),
        Perspective(css::computed::InitialPerspective()),
        PerspectiveOrigin(css::computed::InitialPerspectiveOrigin()),
        PositionAnchor(css::computed::InitialPositionAnchor()),
        PositionArea(css::computed::InitialPositionArea()),
        PositionTryFallbacks(css::computed::InitialPositionTryFallbacks()),
        PositionTryOrder(ToUnderlying(css::computed::InitialPositionTryOrder())),
        PositionVisibility(css::computed::InitialPositionVisibility().ToRaw()),
        Rotate(css::computed::InitialRotate()), Scale(css::computed::InitialScale()),
        ScrollBehavior(ToUnderlying(css::computed::InitialScrollBehavior())),
        ScrollSnapAlign(css::computed::InitialScrollSnapAlign()),
        ScrollSnapStop(ToUnderlying(css::computed::InitialScrollSnapStop())),
        ScrollSnapType(css::computed::InitialScrollSnapType()),
        ScrollTimelineAxes(css::computed::InitialScrollTimelineAxes()),
        ScrollTimelineNames(css::computed::InitialScrollTimelineNames()),
        ScrollbarGutter(css::computed::InitialScrollbarGutter()),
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
        ContainIntrinsicHeight(css::computed::InitialContainIntrinsicHeight()),
        ContainIntrinsicWidth(css::computed::InitialContainIntrinsicWidth()),
        OverscrollBehaviorX(ToUnderlying(css::computed::InitialOverscrollBehaviorX())),
        OverscrollBehaviorY(ToUnderlying(css::computed::InitialOverscrollBehaviorY())),
        BackdropFilter(BackdropFilterData::Create()), Counters(css::computed::Counters {}),
        Grid(GridData::Create()), GridItem(GridItemData::Create()), MaskBorder(MaskBorderData::Create()),
        ScrollMargin(css::computed::ScrollMarginBox {css::computed::InitialScrollMarginBottom()}),
        ScrollPadding(css::computed::ScrollPaddingBox {css::computed::InitialScrollPaddingBottom()}),
        CustomProperties(css::computed::CustomPropertyMap::Create()), CustomPaintWatchedProperties(),
        ScrollTimelines(), ViewTimelines(), PseudoElementNameArgument(null), UsedPositionOptionIndex(null),
        AnchorFunctionScrollCompensatedAxes(0), TransformStyleForcedToFlat(false),
        NativeAppearanceDisabled(false), UsesAnchorFunctions(false), IsPopoverInvoker(false),
        UseSVGZoomRulesForLength(false)
  {
  }

  RareNonInheritedData::RareNonInheritedData(const RareNonInheritedData &other) noexcept
      : RefCounted(), AnchorNames(other.AnchorNames), AnchorScope(other.AnchorScope),
        BackfaceVisibility(other.BackfaceVisibility), Break(other.Break), Compositing(other.Compositing),
        Viewport(other.Viewport), WillChange(other.WillChange), Shapes(other.Shapes),
        Scrollbars(other.Scrollbars), Rhythm(other.Rhythm), Motion(other.Motion), Forms(other.Forms),
        Content(other.Content), Contain(other.Contain), Clip(other.Clip), ClipPath(other.ClipPath),
        Gaps(other.Gaps), OverflowContinue(other.OverflowContinue), FitTolerance(other.FitTolerance),
        InitialLetter(other.InitialLetter), MarginTrim(other.MarginTrim), MaxLines(other.MaxLines),
        OverflowAnchor(other.OverflowAnchor), Overlay(other.Overlay), Perspective(other.Perspective),
        PerspectiveOrigin(other.PerspectiveOrigin), PositionAnchor(other.PositionAnchor),
        PositionArea(other.PositionArea), PositionTryFallbacks(other.PositionTryFallbacks),
        PositionTryOrder(other.PositionTryOrder), PositionVisibility(other.PositionVisibility),
        Rotate(other.Rotate), Scale(other.Scale), ScrollBehavior(other.ScrollBehavior),
        ScrollSnapAlign(other.ScrollSnapAlign), ScrollSnapStop(other.ScrollSnapStop),
        ScrollSnapType(other.ScrollSnapType), ScrollTimelineAxes(other.ScrollTimelineAxes),
        ScrollTimelineNames(other.ScrollTimelineNames), ScrollbarGutter(other.ScrollbarGutter),
        TextBoxTrim(other.TextBoxTrim), TextDecorationColor(other.TextDecorationColor),
        TextDecorationStyle(other.TextDecorationStyle),
        TextDecorationThickness(other.TextDecorationThickness), TextGroupAlign(other.TextGroupAlign),
        TimelineScope(other.TimelineScope), TouchAction(other.TouchAction),
        TransformStyle3D(other.TransformStyle3D), Translate(other.Translate),
        ViewTimelineAxes(other.ViewTimelineAxes), ViewTimelineInsets(other.ViewTimelineInsets),
        ViewTimelineNames(other.ViewTimelineNames), ContainIntrinsicHeight(other.ContainIntrinsicHeight),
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

  Ref<RareNonInheritedData> RareNonInheritedData::Create() noexcept
  {
    return AdoptRef(*new RareNonInheritedData);
  }

  Ref<RareNonInheritedData> RareNonInheritedData::Copy() const noexcept
  {
    return AdoptRef(*new RareNonInheritedData(*this));
  }

  bool RareNonInheritedData::operator==(const RareNonInheritedData &other) const noexcept
  {
    return AnchorNames == other.AnchorNames && AnchorScope == other.AnchorScope
           && BackfaceVisibility == other.BackfaceVisibility && Break == other.Break
           && Compositing == other.Compositing && Viewport == other.Viewport && WillChange == other.WillChange
           && Shapes == other.Shapes && Scrollbars == other.Scrollbars && Rhythm == other.Rhythm
           && Motion == other.Motion && Forms == other.Forms && Content == other.Content
           && Contain == other.Contain && Clip == other.Clip && ClipPath == other.ClipPath
           && Gaps == other.Gaps && OverflowContinue == other.OverflowContinue
           && FitTolerance == other.FitTolerance && InitialLetter == other.InitialLetter
           && MarginTrim == other.MarginTrim && MaxLines == other.MaxLines
           && OverflowAnchor == other.OverflowAnchor && Overlay == other.Overlay
           && Perspective == other.Perspective && PerspectiveOrigin == other.PerspectiveOrigin
           && PositionAnchor == other.PositionAnchor && PositionArea == other.PositionArea
           && PositionTryFallbacks == other.PositionTryFallbacks && PositionTryOrder == other.PositionTryOrder
           && PositionVisibility == other.PositionVisibility && Rotate == other.Rotate && Scale == other.Scale
           && ScrollBehavior == other.ScrollBehavior && ScrollSnapAlign == other.ScrollSnapAlign
           && ScrollSnapStop == other.ScrollSnapStop && ScrollSnapType == other.ScrollSnapType
           && ScrollTimelineAxes == other.ScrollTimelineAxes
           && ScrollTimelineNames == other.ScrollTimelineNames && ScrollbarGutter == other.ScrollbarGutter
           && TextBoxTrim == other.TextBoxTrim && TextDecorationColor == other.TextDecorationColor
           && TextDecorationStyle == other.TextDecorationStyle
           && TextDecorationThickness == other.TextDecorationThickness
           && TextGroupAlign == other.TextGroupAlign && TimelineScope == other.TimelineScope
           && TouchAction == other.TouchAction && TransformStyle3D == other.TransformStyle3D
           && Translate == other.Translate && ViewTimelineAxes == other.ViewTimelineAxes
           && ViewTimelineInsets == other.ViewTimelineInsets && ViewTimelineNames == other.ViewTimelineNames
           && ContainIntrinsicHeight == other.ContainIntrinsicHeight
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
