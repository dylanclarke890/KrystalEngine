#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/InheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/MiscNonInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/NonInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareNonInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/SurroundData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/SVGData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/TransformData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::tests
{
  using namespace css::literals;
  using css::ComputedStyle;

  TEST_CASE("Style data groups: initial values", "[Css][Cascade][ComputedStyle][Storage]")
  {
    auto transform = css::computed::TransformData::Create();
    CHECK(transform->Origin.X == css::computed::InitialTransformOrigin().X);
    CHECK(transform->Origin.Z == css::computed::InitialTransformOrigin().Z);

    auto surround = css::computed::SurroundData::Create();
    CHECK(surround->BorderRadii.BottomRight() == css::computed::InitialBorderBottomRightRadius());
    CHECK_FALSE(surround->HasExplicitlySetBorderTopLeftRadius);
    // A border side's defaults are its properties' initial values.
    CHECK(surround->BorderTop == css::computed::BorderSide {});
    CHECK(surround->BorderTop.Width == css::computed::InitialBorderTopWidth());
    CHECK(surround->BorderImage->BorderImage.Source == css::computed::InitialBorderImageSource());

    auto inherited = css::computed::InheritedData::Create();
    CHECK(inherited->Color == css::computed::InitialColor());

    auto rareInherited = css::computed::RareInheritedData::Create();
    CHECK(rareInherited->TabSize == css::computed::InitialTabSize());
    CHECK(rareInherited->MathML.MathDepth == css::computed::InitialMathDepth());
    CHECK(rareInherited->Tables.BorderSpacing == css::computed::InitialBorderSpacing());

    auto rareNonInherited = css::computed::RareNonInheritedData::Create();
    CHECK(rareNonInherited->Viewport.Zoom == css::computed::InitialZoom());
    CHECK(rareNonInherited->AnchorPosition.AnchorScope == css::computed::InitialAnchorScope());
    CHECK(rareNonInherited->Sizing.Width == css::computed::InitialWidth());
    CHECK(rareNonInherited->Sizing.MaxHeight == css::computed::InitialMaxHeight());
    CHECK(rareNonInherited->CSS2.SpecifiedZIndex == css::computed::InitialSpecifiedZIndex());
    CHECK(rareNonInherited->UsedCSS2.ZIndex == css::used::InitialZIndex());
    CHECK(rareNonInherited->Display.OriginalDisplay == css::computed::InitialDisplay());
    CHECK(rareNonInherited->Display.EffectiveDisplay == css::computed::InitialDisplay());
    CHECK(rareNonInherited->Multicol.ColumnCount == css::computed::InitialColumnCount());
    CHECK(rareNonInherited->Multicol.ColumnRuleStyle == css::computed::InitialColumnRuleStyle());
    CHECK(rareNonInherited->Multicol.ColumnRuleWidth == css::computed::InitialColumnRuleWidth());
    // A box's initial value is the same on every edge.
    CHECK(rareNonInherited->Box.Margin->Top() == css::computed::InitialMarginTop());
    CHECK(rareNonInherited->Position.Inset->Left() == css::computed::InitialLeft());
    CHECK(rareNonInherited->ScrollSnap.ScrollPadding->Bottom()
          == css::computed::InitialScrollPaddingBottom());
    CHECK(rareNonInherited->ScrollTimelines.empty());

    auto misc = css::computed::MiscNonInheritedData::Create();
    CHECK(misc->Opacity == css::computed::InitialOpacity());
  }

  TEST_CASE("Style data groups: copies and equality", "[Css][Cascade][ComputedStyle][Storage]")
  {
    auto data = css::computed::RareInheritedData::Create();
    auto copy = data->Copy();
    CHECK(copy.get() != data.get());
    CHECK(*copy == *data);

    copy->TabSize = css::computed::TabSize {4_css_number};
    CHECK_FALSE(*copy == *data);

    // Nested groups compare by value, not identity.
    auto nonInherited = css::computed::NonInheritedData::Create();
    auto other = css::computed::NonInheritedData::Create();
    CHECK(*nonInherited == *other);
  }

  TEST_CASE("Style data groups: copy on write", "[Css][Cascade][ComputedStyle][Storage]")
  {
    DataRef<css::computed::NonInheritedData> first {css::computed::NonInheritedData::Create()};
    auto second = first;
    CHECK(first.get() == second.get());

    // Writing through one reference copies the shared data first, down the nested groups that are written.
    second.Access().RareData.Access().Sizing.Width = css::computed::PreferredSize {10_css_px};
    CHECK(first.get() != second.get());
    CHECK(first->RareData.get() != second->RareData.get());
    CHECK(first->MiscData.get() == second->MiscData.get());
    CHECK(first->RareData->Sizing.Width == css::computed::InitialWidth());
    CHECK(second->RareData->Sizing.Width == css::computed::PreferredSize {10_css_px});
    CHECK_FALSE(first == second);
  }

  TEST_CASE("Style data groups: fast path inheritance", "[Css][Cascade][ComputedStyle][Storage]")
  {
    auto parent = css::computed::InheritedData::Create();
    parent->Color = Colour {Colour::white};
    parent->LineHeight = css::computed::LineHeight {20_css_px};

    auto child = css::computed::InheritedData::Create();
    CHECK_FALSE(child->InheritedEqualFastPath(*parent));
    CHECK_FALSE(child->InheritedEqual(*parent));

    child->InheritFromFastPath(*parent);
    CHECK(child->InheritedEqualFastPath(*parent));
    CHECK(child->Color == Colour {Colour::white});
    // The line height isn't inherited through the fast path.
    CHECK_FALSE(child->InheritedEqual(*parent));
  }

  TEST_CASE("SVG render style", "[Css][Cascade][ComputedStyle][Storage]")
  {
    auto defaults = css::computed::SVGData::Create();
    auto style = css::computed::SVGData::Create();
    // New styles share the groups of a single default style.
    CHECK(style->FillData.get() == defaults->FillData.get());
    CHECK(style->LayoutData.get() == defaults->LayoutData.get());
    CHECK(*style == *defaults);
    CHECK(style->InheritedEqual(*defaults));
    CHECK(style->NonInheritedEqual(*defaults));
    CHECK(style->FillData->Fill == css::computed::InitialFill());
    CHECK(static_cast<WindRule>(style->InheritedFlags.ClipRule) == css::computed::InitialClipRule());

    auto copy = style->Copy();
    copy->InheritedFlags.FillRule = ToUnderlying(WindRule::EvenOdd);
    CHECK_FALSE(copy->InheritedEqual(*style));
    CHECK(copy->NonInheritedEqual(*style));

    style->InheritFrom(*copy);
    CHECK(style->InheritedEqual(*copy));
  }
}
