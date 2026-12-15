#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleBoxData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleMiscNonInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleMultiColData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleNonInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleRareInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleRareNonInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleSurroundData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleTransformData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/SVGRenderStyle.hpp"
#include "Krystal.Web/Css/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/Css/Properties/Computed/InitialValues.hpp"

namespace krys::web::tests
{
  using namespace css::literals;
  using css::ComputedStyle;

  TEST_CASE("Style data groups: initial values", "[Css][Cascade][ComputedStyle][Storage]")
  {
    auto box = StyleBoxData::Create();
    CHECK(box->Width == css::computed::InitialWidth());
    CHECK(box->MaxHeight == css::computed::InitialMaxHeight());
    CHECK(box->SpecifiedZIndex == css::computed::InitialSpecifiedZIndex());
    CHECK(box->UsedZIndex == css::used::InitialZIndex());

    auto multiCol = StyleMultiColData::Create();
    CHECK(multiCol->ColumnCount == css::computed::InitialColumnCount());
    CHECK(multiCol->ColumnRule.Width == css::computed::InitialColumnRuleWidth());
    CHECK(static_cast<css::computed::BorderStyle>(multiCol->ColumnRule.Style)
          == css::computed::InitialColumnRuleStyle());

    auto transform = StyleTransformData::Create();
    CHECK(transform->Origin.X == css::computed::InitialTransformOrigin().X);
    CHECK(transform->Origin.Z == css::computed::InitialTransformOrigin().Z);

    auto surround = StyleSurroundData::Create();
    CHECK(surround->Margin->Top() == css::computed::InitialMarginTop());
    CHECK(surround->Inset->Left() == css::computed::InitialLeft());
    CHECK(surround->BorderRadii.BottomRight() == css::computed::InitialBorderBottomRightRadius());
    CHECK_FALSE(surround->HasExplicitlySetBorderTopLeftRadius);
    // A border side's defaults are its properties' initial values.
    CHECK(surround->BorderTop == css::computed::BorderSide {});
    CHECK(surround->BorderTop.Width == css::computed::InitialBorderTopWidth());
    CHECK(surround->BorderImage->BorderImage.Source == css::computed::InitialBorderImageSource());

    auto inherited = StyleInheritedData::Create();
    CHECK(inherited->Color == css::computed::InitialColor());
    CHECK(inherited->BorderSpacing == css::computed::InitialBorderSpacing());

    auto rareInherited = StyleRareInheritedData::Create();
    CHECK(rareInherited->TabSize == css::computed::InitialTabSize());
    CHECK(rareInherited->MathDepth == css::computed::InitialMathDepth());

    auto rareNonInherited = StyleRareNonInheritedData::Create();
    CHECK(rareNonInherited->Zoom == css::computed::InitialZoom());
    CHECK(rareNonInherited->AnchorScope == css::computed::InitialAnchorScope());
    CHECK(rareNonInherited->ScrollTimelines.empty());

    auto misc = StyleMiscNonInheritedData::Create();
    CHECK(misc->Opacity == css::computed::InitialOpacity());
  }

  TEST_CASE("Style data groups: copies and equality", "[Css][Cascade][ComputedStyle][Storage]")
  {
    auto data = StyleRareInheritedData::Create();
    auto copy = data->Copy();
    CHECK(copy.get() != data.get());
    CHECK(*copy == *data);

    copy->TabSize = css::computed::TabSize {4_css_number};
    CHECK_FALSE(*copy == *data);

    // Nested groups compare by value, not identity.
    auto nonInherited = StyleNonInheritedData::Create();
    auto other = StyleNonInheritedData::Create();
    CHECK(*nonInherited == *other);
  }

  TEST_CASE("Style data groups: copy on write", "[Css][Cascade][ComputedStyle][Storage]")
  {
    DataRef<StyleNonInheritedData> first {StyleNonInheritedData::Create()};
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
    auto parent = StyleInheritedData::Create();
    parent->Color = Colour {Colour::white};
    parent->LineHeight = css::computed::LineHeight {20_css_px};

    auto child = StyleInheritedData::Create();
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
    auto defaults = SVGRenderStyle::Create();
    auto style = SVGRenderStyle::Create();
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
