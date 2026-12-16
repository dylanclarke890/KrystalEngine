#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/BoxData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/InheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/MiscNonInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/MultiColData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/NonInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareNonInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/SurroundData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/SVGRenderStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/TransformData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::tests
{
  using namespace css::literals;
  using css::ComputedStyle;

  TEST_CASE("Style data groups: initial values", "[Css][Cascade][ComputedStyle][Storage]")
  {
    auto box = css::computed::BoxData::Create();
    CHECK(box->Width == css::computed::InitialWidth());
    CHECK(box->MaxHeight == css::computed::InitialMaxHeight());
    CHECK(box->SpecifiedZIndex == css::computed::InitialSpecifiedZIndex());
    CHECK(box->UsedZIndex == css::used::InitialZIndex());

    auto multiCol = css::computed::MultiColData::Create();
    CHECK(multiCol->ColumnCount == css::computed::InitialColumnCount());
    CHECK(multiCol->ColumnRule.Width == css::computed::InitialColumnRuleWidth());
    CHECK(static_cast<css::computed::BorderStyle>(multiCol->ColumnRule.Style)
          == css::computed::InitialColumnRuleStyle());

    auto transform = css::computed::TransformData::Create();
    CHECK(transform->Origin.X == css::computed::InitialTransformOrigin().X);
    CHECK(transform->Origin.Z == css::computed::InitialTransformOrigin().Z);

    auto surround = css::computed::SurroundData::Create();
    CHECK(surround->Margin->Top() == css::computed::InitialMarginTop());
    CHECK(surround->Inset->Left() == css::computed::InitialLeft());
    CHECK(surround->BorderRadii.BottomRight() == css::computed::InitialBorderBottomRightRadius());
    CHECK_FALSE(surround->HasExplicitlySetBorderTopLeftRadius);
    // A border side's defaults are its properties' initial values.
    CHECK(surround->BorderTop == css::computed::BorderSide {});
    CHECK(surround->BorderTop.Width == css::computed::InitialBorderTopWidth());
    CHECK(surround->BorderImage->BorderImage.Source == css::computed::InitialBorderImageSource());

    auto inherited = css::computed::InheritedData::Create();
    CHECK(inherited->Color == css::computed::InitialColor());
    CHECK(inherited->BorderSpacing == css::computed::InitialBorderSpacing());

    auto rareInherited = css::computed::RareInheritedData::Create();
    CHECK(rareInherited->TabSize == css::computed::InitialTabSize());
    CHECK(rareInherited->MathDepth == css::computed::InitialMathDepth());

    auto rareNonInherited = css::computed::RareNonInheritedData::Create();
    CHECK(rareNonInherited->Zoom == css::computed::InitialZoom());
    CHECK(rareNonInherited->AnchorScope == css::computed::InitialAnchorScope());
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
    second.Access().BoxData.Access().Width = css::computed::PreferredSize {10_css_px};
    CHECK(first.get() != second.get());
    CHECK(first->BoxData.get() != second->BoxData.get());
    CHECK(first->RareData.get() == second->RareData.get());
    CHECK(first->BoxData->Width == css::computed::InitialWidth());
    CHECK(second->BoxData->Width == css::computed::PreferredSize {10_css_px});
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
    auto defaults = css::computed::SVGRenderStyle::Create();
    auto style = css::computed::SVGRenderStyle::Create();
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
