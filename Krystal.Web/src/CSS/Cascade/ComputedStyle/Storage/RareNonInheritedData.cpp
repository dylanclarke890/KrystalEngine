#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareNonInheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  RareNonInheritedData::RareNonInheritedData() noexcept
      : BackfaceVisibility(ToUnderlying(css::computed::InitialBackfaceVisibility())),
        Clip(css::computed::InitialClip()), ClipPath(css::computed::InitialClipPath()),
        Perspective(css::computed::InitialPerspective()),
        PerspectiveOrigin(css::computed::InitialPerspectiveOrigin()), Rotate(css::computed::InitialRotate()),
        Scale(css::computed::InitialScale()), ScrollTimelineAxes(css::computed::InitialScrollTimelineAxes()),
        ScrollTimelineNames(css::computed::InitialScrollTimelineNames()),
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
        BackdropFilter(BackdropFilterData::Create()), Counters(css::computed::Counters {}),
        MaskBorder(MaskBorderData::Create()), CustomProperties(css::computed::CustomPropertyMap::Create()),
        CustomPaintWatchedProperties(), ScrollTimelines(), ViewTimelines(), PseudoElementNameArgument(null),
        AnchorFunctionScrollCompensatedAxes(0), TransformStyleForcedToFlat(false),
        NativeAppearanceDisabled(false), UsesAnchorFunctions(false), IsPopoverInvoker(false),
        UseSVGZoomRulesForLength(false)
  {
  }

  RareNonInheritedData::RareNonInheritedData(const RareNonInheritedData &other) noexcept
      : RefCounted(), BackfaceVisibility(other.BackfaceVisibility), Break(other.Break),
        UsedAnchorPosition(other.UsedAnchorPosition), UsedCSS2(other.UsedCSS2), Tables(other.Tables),
        Multicol(other.Multicol), Grid(other.Grid), Flexbox(other.Flexbox),
        AnchorPosition(other.AnchorPosition), ScrollSnap(other.ScrollSnap),
        ScrollAnchoring(other.ScrollAnchoring), Overscroll(other.Overscroll), Overflow(other.Overflow),
        Display(other.Display), Box(other.Box), Position(other.Position), CSS2(other.CSS2),
        Inline(other.Inline), Sizing(other.Sizing), Compositing(other.Compositing), Viewport(other.Viewport),
        WillChange(other.WillChange), Shapes(other.Shapes), Scrollbars(other.Scrollbars),
        Rhythm(other.Rhythm), Motion(other.Motion), Forms(other.Forms), Content(other.Content),
        Contain(other.Contain), Clip(other.Clip), ClipPath(other.ClipPath), Gaps(other.Gaps),
        Perspective(other.Perspective), PerspectiveOrigin(other.PerspectiveOrigin), Rotate(other.Rotate),
        Scale(other.Scale), ScrollTimelineAxes(other.ScrollTimelineAxes),
        ScrollTimelineNames(other.ScrollTimelineNames), TextDecorationColor(other.TextDecorationColor),
        TextDecorationStyle(other.TextDecorationStyle),
        TextDecorationThickness(other.TextDecorationThickness), TextGroupAlign(other.TextGroupAlign),
        TimelineScope(other.TimelineScope), TouchAction(other.TouchAction),
        TransformStyle3D(other.TransformStyle3D), Translate(other.Translate),
        ViewTimelineAxes(other.ViewTimelineAxes), ViewTimelineInsets(other.ViewTimelineInsets),
        ViewTimelineNames(other.ViewTimelineNames), BackdropFilter(other.BackdropFilter),
        Counters(other.Counters), MaskBorder(other.MaskBorder), CustomProperties(other.CustomProperties),
        CustomPaintWatchedProperties(other.CustomPaintWatchedProperties),
        ScrollTimelines(other.ScrollTimelines), ViewTimelines(other.ViewTimelines),
        PseudoElementNameArgument(other.PseudoElementNameArgument),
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
    return BackfaceVisibility == other.BackfaceVisibility && Break == other.Break
           && UsedAnchorPosition == other.UsedAnchorPosition && UsedCSS2 == other.UsedCSS2
           && Tables == other.Tables && Multicol == other.Multicol && Grid == other.Grid
           && Flexbox == other.Flexbox && AnchorPosition == other.AnchorPosition
           && ScrollSnap == other.ScrollSnap && ScrollAnchoring == other.ScrollAnchoring
           && Overscroll == other.Overscroll && Overflow == other.Overflow && Display == other.Display
           && Box == other.Box && Position == other.Position && CSS2 == other.CSS2 && Inline == other.Inline
           && Sizing == other.Sizing && Compositing == other.Compositing && Viewport == other.Viewport
           && WillChange == other.WillChange && Shapes == other.Shapes && Scrollbars == other.Scrollbars
           && Rhythm == other.Rhythm && Motion == other.Motion && Forms == other.Forms
           && Content == other.Content && Contain == other.Contain && Clip == other.Clip
           && ClipPath == other.ClipPath && Gaps == other.Gaps && Perspective == other.Perspective
           && PerspectiveOrigin == other.PerspectiveOrigin && Rotate == other.Rotate && Scale == other.Scale
           && ScrollTimelineAxes == other.ScrollTimelineAxes
           && ScrollTimelineNames == other.ScrollTimelineNames
           && TextDecorationColor == other.TextDecorationColor
           && TextDecorationStyle == other.TextDecorationStyle
           && TextDecorationThickness == other.TextDecorationThickness
           && TextGroupAlign == other.TextGroupAlign && TimelineScope == other.TimelineScope
           && TouchAction == other.TouchAction && TransformStyle3D == other.TransformStyle3D
           && Translate == other.Translate && ViewTimelineAxes == other.ViewTimelineAxes
           && ViewTimelineInsets == other.ViewTimelineInsets && ViewTimelineNames == other.ViewTimelineNames
           && BackdropFilter == other.BackdropFilter && Counters == other.Counters
           && MaskBorder == other.MaskBorder && CustomProperties == other.CustomProperties
           && CustomPaintWatchedProperties == other.CustomPaintWatchedProperties
           && ScrollTimelines == other.ScrollTimelines && ViewTimelines == other.ViewTimelines
           && PseudoElementNameArgument == other.PseudoElementNameArgument
           && AnchorFunctionScrollCompensatedAxes == other.AnchorFunctionScrollCompensatedAxes
           && TransformStyleForcedToFlat == other.TransformStyleForcedToFlat
           && NativeAppearanceDisabled == other.NativeAppearanceDisabled
           && UsesAnchorFunctions == other.UsesAnchorFunctions && IsPopoverInvoker == other.IsPopoverInvoker
           && UseSVGZoomRulesForLength == other.UseSVGZoomRulesForLength;
  }
}
