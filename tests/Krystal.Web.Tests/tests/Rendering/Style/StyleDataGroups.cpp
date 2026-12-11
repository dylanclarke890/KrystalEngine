#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleBoxData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleMultiColData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleTransformData.hpp"
#include "Krystal.Web/Rendering/Style/BorderData.hpp"
#include "Krystal.Web/Rendering/Style/StyleInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleMiscNonInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleNonInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleRareInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleRareNonInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleSurroundData.hpp"
#include "Krystal.Web/Rendering/Style/SVGRenderStyle.hpp"

namespace krys::web::tests
{
  using namespace css::literals;
  using css::ComputedStyle;

  TEST_CASE("Style data groups: initial values", "[Rendering][Style]")
  {
    auto box = StyleBoxData::Create();
    CHECK(box->Width == ComputedStyle::InitialWidth());
    CHECK(box->MaxHeight == ComputedStyle::InitialMaxHeight());
    CHECK(box->SpecifiedZIndex == ComputedStyle::InitialSpecifiedZIndex());
    CHECK(box->UsedZIndex == ComputedStyle::InitialUsedZIndex());

    auto multiCol = StyleMultiColData::Create();
    CHECK(multiCol->ColumnCount == ComputedStyle::InitialColumnCount());
    CHECK(multiCol->ColumnRule.Width == ComputedStyle::InitialColumnRuleWidth());
    CHECK(static_cast<css::computed::BorderStyle>(multiCol->ColumnRule.Style)
          == ComputedStyle::InitialColumnRuleStyle());

    auto transform = StyleTransformData::Create();
    CHECK(transform->Origin.X == ComputedStyle::InitialTransformOriginX());
    CHECK(transform->Origin.Z == ComputedStyle::InitialTransformOriginZ());

    auto inherited = StyleInheritedData::Create();
    CHECK(inherited->Color == ComputedStyle::InitialColor());
    CHECK(inherited->BorderSpacing == ComputedStyle::InitialBorderSpacing());

    auto rareInherited = StyleRareInheritedData::Create();
    CHECK(rareInherited->TabSize == ComputedStyle::InitialTabSize());
    CHECK(rareInherited->MathDepth == ComputedStyle::InitialMathDepth());

    auto rareNonInherited = StyleRareNonInheritedData::Create();
    CHECK(rareNonInherited->Zoom == ComputedStyle::InitialZoom());
    CHECK(rareNonInherited->AnchorScope == ComputedStyle::InitialAnchorScope());
    CHECK(rareNonInherited->ScrollTimelines.empty());

    auto misc = StyleMiscNonInheritedData::Create();
    CHECK(misc->Opacity == ComputedStyle::InitialOpacity());
  }

  TEST_CASE("Style data groups: copies and equality", "[Rendering][Style]")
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

  TEST_CASE("Style data groups: copy on write", "[Rendering][Style]")
  {
    DataRef<StyleNonInheritedData> first {StyleNonInheritedData::Create()};
    auto second = first;
    CHECK(first.get() == second.get());

    // Writing through one reference copies the shared data first, down the nested groups that are written.
    second.Access().BoxData.Access().Width = css::computed::PreferredSize {10_css_px};
    CHECK(first.get() != second.get());
    CHECK(first->BoxData.get() != second->BoxData.get());
    CHECK(first->RareData.get() == second->RareData.get());
    CHECK(first->BoxData->Width == ComputedStyle::InitialWidth());
    CHECK(second->BoxData->Width == css::computed::PreferredSize {10_css_px});
    CHECK_FALSE(first == second);
  }

  TEST_CASE("Style data groups: fast path inheritance", "[Rendering][Style]")
  {
    auto parent = StyleInheritedData::Create();
    parent->Color = Colour {Colour::white};
    parent->LineHeight = css::computed::LineHeight {20_css_px};

    auto child = StyleInheritedData::Create();
    CHECK_FALSE(child->FastPathInheritedEqual(*parent));
    CHECK_FALSE(child->NonFastPathInheritedEqual(*parent));

    child->FastPathInheritFrom(*parent);
    CHECK(child->FastPathInheritedEqual(*parent));
    CHECK(child->Color == Colour {Colour::white});
    // The line height isn't inherited through the fast path.
    CHECK_FALSE(child->NonFastPathInheritedEqual(*parent));
  }

  TEST_CASE("Border data", "[Rendering][Style]")
  {
    BorderData border;
    CHECK_FALSE(border.HasBorder());
    CHECK_FALSE(border.HasVisibleBorder());
    CHECK_FALSE(border.HasBorderImage());
    CHECK_FALSE(border.HasBorderRadius());
    // A `none` border uses no width.
    CHECK(border.BorderTopWidth() == css::computed::LineWidth {0_css_px});

    border.Styles().SetTop(static_cast<uint8>(css::computed::BorderStyle::Solid));
    CHECK(static_cast<css::computed::BorderStyle>(border.Styles().Top())
          == css::computed::BorderStyle::Solid);
    CHECK(static_cast<css::computed::BorderStyle>(border.Top().Style) == css::computed::BorderStyle::Solid);
    CHECK(border.HasBorder());
    CHECK(border.BorderTopWidth() == border.Top().Width);
    CHECK(border.BorderWidth()->Top() == border.Top().Width);
    CHECK(border.BorderBottomWidth() == css::computed::LineWidth {0_css_px});

    border.Colors().SetLeft(css::computed::Color {Colour {Colour::black}});
    CHECK(border.Left().Color == css::computed::Color {Colour {Colour::black}});
    CHECK(std::as_const(border).Colors().Left() == css::computed::Color {Colour {Colour::black}});
    // Only the visible top edge uses the current colour.
    CHECK(border.ContainsCurrentColor());

    border.TopLeftRadius() = css::computed::BorderRadiusValue {4_css_px, 4_css_px};
    CHECK(border.HasBorderRadius());

    auto copy = border;
    CHECK(copy == border);
    copy.Bottom().Style = static_cast<uint8>(css::computed::BorderStyle::Dashed);
    CHECK_FALSE(copy == border);
  }

  TEST_CASE("SVG render style", "[Rendering][Style]")
  {
    auto defaults = SVGRenderStyle::CreateDefaultStyle();
    auto style = SVGRenderStyle::Create();
    // New styles share the groups of a single default style.
    CHECK(style->FillData.get() == SVGRenderStyle::Create()->FillData.get());
    CHECK(style->FillData.get() != defaults->FillData.get());
    CHECK(*style == *defaults);
    CHECK(style->InheritedEqual(*defaults));
    CHECK(style->NonInheritedEqual(*defaults));

    auto copy = style->Copy();
    copy->InheritedFlags.FillRule = ToUnderlying(WindRule::EvenOdd);
    CHECK_FALSE(copy->InheritedEqual(*style));
    CHECK(copy->NonInheritedEqual(*style));

    style->InheritFrom(*copy);
    CHECK(style->InheritedEqual(*copy));
  }
}
