#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareNonInheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  RareNonInheritedData::RareNonInheritedData() noexcept
      : CustomProperties(css::computed::CustomPropertyMap::Create()), CustomPaintWatchedProperties(),
        PseudoElementNameArgument(null), AnchorFunctionScrollCompensatedAxes(0),
        TransformStyleForcedToFlat(false), NativeAppearanceDisabled(false), UsesAnchorFunctions(false),
        IsPopoverInvoker(false), UseSVGZoomRulesForLength(false), HasAttrContent(false),
        HasDisplayAffectedByAnimations(false), HasExplicitlySetColorScheme(false),
        HasExplicitlySetDirection(false), HasExplicitlySetWritingMode(false),
        HasExplicitlySetBorderTopLeftRadius(false), HasExplicitlySetBorderTopRightRadius(false),
        HasExplicitlySetBorderBottomRightRadius(false), HasExplicitlySetBorderBottomLeftRadius(false)
  {
  }

  RareNonInheritedData::RareNonInheritedData(const RareNonInheritedData &other) noexcept
      : RefCounted(), Break(other.Break), Align(other.Align),
        UsedScrollAnimations(other.UsedScrollAnimations), ScrollAnimations(other.ScrollAnimations),
        Transitions(other.Transitions), Animations(other.Animations), SVG(other.SVG), UsedUI(other.UsedUI),
        UI(other.UI), PointerEvents(other.PointerEvents), Transforms(other.Transforms),
        FilterEffects(other.FilterEffects), Images(other.Images), Masking(other.Masking),
        Borders(other.Borders), Backgrounds(other.Backgrounds), Color(other.Color),
        WritingModes(other.WritingModes), Lists(other.Lists), TextDecoration(other.TextDecoration),
        Text(other.Text), UsedAnchorPosition(other.UsedAnchorPosition), UsedCSS2(other.UsedCSS2),
        Tables(other.Tables), Multicol(other.Multicol), Grid(other.Grid), Flexbox(other.Flexbox),
        AnchorPosition(other.AnchorPosition), ScrollSnap(other.ScrollSnap),
        ScrollAnchoring(other.ScrollAnchoring), Overscroll(other.Overscroll), Overflow(other.Overflow),
        Display(other.Display), Box(other.Box), Position(other.Position), CSS2(other.CSS2),
        Inline(other.Inline), Sizing(other.Sizing), Compositing(other.Compositing), Viewport(other.Viewport),
        WillChange(other.WillChange), Shapes(other.Shapes), Scrollbars(other.Scrollbars),
        Rhythm(other.Rhythm), Motion(other.Motion), Forms(other.Forms), Content(other.Content),
        Contain(other.Contain), Gaps(other.Gaps), CustomProperties(other.CustomProperties),
        CustomPaintWatchedProperties(other.CustomPaintWatchedProperties),
        PseudoElementNameArgument(other.PseudoElementNameArgument),
        AnchorFunctionScrollCompensatedAxes(other.AnchorFunctionScrollCompensatedAxes),
        TransformStyleForcedToFlat(other.TransformStyleForcedToFlat),
        NativeAppearanceDisabled(other.NativeAppearanceDisabled),
        UsesAnchorFunctions(other.UsesAnchorFunctions), IsPopoverInvoker(other.IsPopoverInvoker),
        UseSVGZoomRulesForLength(other.UseSVGZoomRulesForLength), HasAttrContent(other.HasAttrContent),
        HasDisplayAffectedByAnimations(other.HasDisplayAffectedByAnimations),
        HasExplicitlySetColorScheme(other.HasExplicitlySetColorScheme),
        HasExplicitlySetDirection(other.HasExplicitlySetDirection),
        HasExplicitlySetWritingMode(other.HasExplicitlySetWritingMode),
        HasExplicitlySetBorderTopLeftRadius(other.HasExplicitlySetBorderTopLeftRadius),
        HasExplicitlySetBorderTopRightRadius(other.HasExplicitlySetBorderTopRightRadius),
        HasExplicitlySetBorderBottomRightRadius(other.HasExplicitlySetBorderBottomRightRadius),
        HasExplicitlySetBorderBottomLeftRadius(other.HasExplicitlySetBorderBottomLeftRadius)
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
    return Break == other.Break && Align == other.Align && UsedScrollAnimations == other.UsedScrollAnimations
           && ScrollAnimations == other.ScrollAnimations && Transitions == other.Transitions
           && Animations == other.Animations && SVG == other.SVG && UsedUI == other.UsedUI && UI == other.UI
           && PointerEvents == other.PointerEvents && Transforms == other.Transforms
           && FilterEffects == other.FilterEffects && Images == other.Images && Masking == other.Masking
           && Borders == other.Borders && Backgrounds == other.Backgrounds && Color == other.Color
           && WritingModes == other.WritingModes && Lists == other.Lists
           && TextDecoration == other.TextDecoration && Text == other.Text
           && UsedAnchorPosition == other.UsedAnchorPosition && UsedCSS2 == other.UsedCSS2
           && Tables == other.Tables && Multicol == other.Multicol && Grid == other.Grid
           && Flexbox == other.Flexbox && AnchorPosition == other.AnchorPosition
           && ScrollSnap == other.ScrollSnap && ScrollAnchoring == other.ScrollAnchoring
           && Overscroll == other.Overscroll && Overflow == other.Overflow && Display == other.Display
           && Box == other.Box && Position == other.Position && CSS2 == other.CSS2 && Inline == other.Inline
           && Sizing == other.Sizing && Compositing == other.Compositing && Viewport == other.Viewport
           && WillChange == other.WillChange && Shapes == other.Shapes && Scrollbars == other.Scrollbars
           && Rhythm == other.Rhythm && Motion == other.Motion && Forms == other.Forms
           && Content == other.Content && Contain == other.Contain && Gaps == other.Gaps
           && CustomProperties == other.CustomProperties
           && CustomPaintWatchedProperties == other.CustomPaintWatchedProperties
           && PseudoElementNameArgument == other.PseudoElementNameArgument
           && AnchorFunctionScrollCompensatedAxes == other.AnchorFunctionScrollCompensatedAxes
           && TransformStyleForcedToFlat == other.TransformStyleForcedToFlat
           && NativeAppearanceDisabled == other.NativeAppearanceDisabled
           && UsesAnchorFunctions == other.UsesAnchorFunctions && IsPopoverInvoker == other.IsPopoverInvoker
           && UseSVGZoomRulesForLength == other.UseSVGZoomRulesForLength
           && HasAttrContent == other.HasAttrContent
           && HasDisplayAffectedByAnimations == other.HasDisplayAffectedByAnimations
           && HasExplicitlySetColorScheme == other.HasExplicitlySetColorScheme
           && HasExplicitlySetDirection == other.HasExplicitlySetDirection
           && HasExplicitlySetWritingMode == other.HasExplicitlySetWritingMode
           && HasExplicitlySetBorderTopLeftRadius == other.HasExplicitlySetBorderTopLeftRadius
           && HasExplicitlySetBorderTopRightRadius == other.HasExplicitlySetBorderTopRightRadius
           && HasExplicitlySetBorderBottomRightRadius == other.HasExplicitlySetBorderBottomRightRadius
           && HasExplicitlySetBorderBottomLeftRadius == other.HasExplicitlySetBorderBottomLeftRadius;
  }
}
