#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/InheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/NonInheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::tests
{
  using namespace css::literals;
  using css::ComputedStyle;

  TEST_CASE("Style data groups: initial values", "[Css][Cascade][ComputedStyle][Storage]")
  {
    CHECK(ComputedStyle::DefaultStyleSingleton().Color() == css::computed::InitialColor());

    css::computed::InheritedData inherited;
    CHECK(inherited.Text.TabSize == css::computed::InitialTabSize());
    CHECK(inherited.Inline.LineHeight == css::computed::InitialLineHeight());
    CHECK(inherited.FillStroke->Fill == css::computed::InitialFill());
    CHECK(inherited.FillStroke->StrokeWidth == css::computed::InitialStrokeWidth());
    CHECK(inherited.WritingModes.WritingMode.ComputedWritingMode() == css::computed::InitialWritingMode());
    CHECK(inherited.Fonts.FontData->LetterSpacing == css::computed::InitialLetterSpacing());
    CHECK(inherited.UsedTextDecoration.TextDecorationLineInEffect.IsNone());
    CHECK(inherited.MathML.MathDepth == css::computed::InitialMathDepth());
    CHECK(inherited.Tables.BorderSpacing == css::computed::InitialBorderSpacing());

    css::computed::NonInheritedData nonInherited;
    CHECK(nonInherited.Viewport.Zoom == css::computed::InitialZoom());
    CHECK(nonInherited.AnchorPosition->AnchorScope == css::computed::InitialAnchorScope());
    CHECK(nonInherited.Sizing.Width == css::computed::InitialWidth());
    CHECK(nonInherited.Sizing.MaxHeight == css::computed::InitialMaxHeight());
    CHECK(nonInherited.CSS2.SpecifiedZIndex == css::computed::InitialSpecifiedZIndex());
    CHECK(nonInherited.UsedCSS2.ZIndex == css::used::InitialZIndex());
    CHECK(nonInherited.Display.OriginalDisplay == css::computed::InitialDisplay());
    CHECK(nonInherited.Display.EffectiveDisplay == css::computed::InitialDisplay());
    CHECK(nonInherited.Multicol.ColumnCount == css::computed::InitialColumnCount());
    CHECK(nonInherited.Multicol.ColumnRuleStyle == css::computed::InitialColumnRuleStyle());
    CHECK(nonInherited.Multicol.ColumnRuleWidth == css::computed::InitialColumnRuleWidth());
    // A box's initial value is the same on every edge.
    CHECK(nonInherited.Box.Margin->Top() == css::computed::InitialMarginTop());
    CHECK(nonInherited.Position.Inset->Left() == css::computed::InitialLeft());
    CHECK(nonInherited.ScrollSnap.ScrollPadding->Bottom() == css::computed::InitialScrollPaddingBottom());
    CHECK(nonInherited.UsedScrollAnimations.ScrollTimelines.empty());
    CHECK(nonInherited.Animations.Animations.IsInitial());
    CHECK(nonInherited.Transitions.Transitions.IsInitial());
    CHECK(nonInherited.SVG->Rx == css::computed::InitialRx());
    CHECK(nonInherited.SVG->StopColor == css::computed::InitialStopColor());

    CHECK(nonInherited.Color.Opacity == css::computed::InitialOpacity());
    CHECK(nonInherited.UI.Appearance == nonInherited.UsedUI.Appearance);
    CHECK(nonInherited.Transforms->TransformOrigin == css::computed::InitialTransformOrigin());
    // A border side's defaults are its properties' initial values.
    CHECK(nonInherited.Borders->BorderTop.Style == css::computed::InitialBorderTopStyle());
    CHECK(nonInherited.Borders->BorderTop.Width == css::computed::InitialBorderTopWidth());
    CHECK(nonInherited.Borders->BorderTop.Color == css::computed::InitialBorderTopColor());
    CHECK(nonInherited.Borders->BorderRadii.BottomRight() == css::computed::InitialBorderBottomRightRadius());
    CHECK(nonInherited.Borders->BorderImage.Source == css::computed::InitialBorderImageSource());
    CHECK(nonInherited.Masking->MaskBorder.Slice == css::computed::InitialMaskBorderSlice());
    CHECK_FALSE(nonInherited.HasExplicitlySetBorderTopLeftRadius);
  }

  TEST_CASE("Style data groups: copies and equality", "[Css][Cascade][ComputedStyle][Storage]")
  {
    css::computed::InheritedData data;
    auto copy = data;
    CHECK(copy == data);

    copy.Text.TabSize = css::computed::TabSize {4_css_number};
    CHECK_FALSE(copy == data);

    // Modules held by reference compare by value, not identity.
    CHECK(css::computed::NonInheritedData {} == css::computed::NonInheritedData {});
  }

  TEST_CASE("Style data groups: copy on write", "[Css][Cascade][ComputedStyle][Storage]")
  {
    DataRef<css::computed::NonInheritedData> first;
    auto second = first;
    CHECK(first.get() == second.get());

    // Writing through one reference copies the shared data first, but not the modules held by reference.
    second.Access().Sizing.Width = css::computed::PreferredSize {10_css_px};
    CHECK(first.get() != second.get());
    CHECK(first->Sizing.Width == css::computed::InitialWidth());
    CHECK(second->Sizing.Width == css::computed::PreferredSize {10_css_px});
    CHECK(first->Grid.get() == second->Grid.get());

    second.Access().Transforms.Access().BackfaceVisibility = css::computed::BackfaceVisibility::Hidden;
    CHECK(first->Transforms.get() != second->Transforms.get());
    CHECK(first->Transforms->BackfaceVisibility == css::computed::InitialBackfaceVisibility());
    CHECK_FALSE(first == second);
  }
}
