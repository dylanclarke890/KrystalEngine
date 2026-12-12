#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleBoxData.hpp"
#include "Krystal.Web/Css/FillStroke/Used/Stroke.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/Css/Viewport/Used/Zoom.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/StyleNonInheritedData.hpp"

namespace krys::web::tests
{
  using namespace css::literals;
  using css::ComputedStyle;

  namespace
  {
    const Colour Red {SRGBA<uint8> {255, 0, 0}};
    const Colour Blue {SRGBA<uint8> {0, 0, 255}};
  }

  TEST_CASE("RenderStyle: initial values", "[Rendering][Style][RenderStyle]")
  {
    auto style = RenderStyle::Create();
    CHECK(style.Display() == css::computed::Display::Inline);
    CHECK(style.Color() == Colour {Colour::black});
    CHECK(style.Opacity() == css::computed::InitialOpacity());
    CHECK(style.Width() == css::computed::InitialWidth());
    CHECK(style.MarginLeft() == css::computed::InitialMarginLeft());
    CHECK(static_cast<css::computed::BorderStyle>(style.BorderTopStyle())
          == css::computed::BorderStyle::None);
    CHECK(style.MathDepth() == css::computed::InitialMathDepth());
    CHECK(style.GetWritingMode().IsHorizontal());
    CHECK(style.GetWritingMode().IsBidiLTR());
    CHECK_FALSE(style.HasExplicitlySetColor());
    CHECK_FALSE(style.GetPseudoElementType());
    // A `none` border uses no width.
    CHECK(style.BorderTopWidth() == css::computed::LineWidth {0_css_px});

    // Every style starts as a copy of the default style.
    CHECK(style == RenderStyle::DefaultStyleSingleton());
  }

  TEST_CASE("RenderStyle: getters and setters", "[Rendering][Style][RenderStyle]")
  {
    auto style = RenderStyle::Create();

    style.SetDisplay(css::computed::Display::Block);
    CHECK(style.Display() == css::computed::Display::Block);
    CHECK(style.OriginalDisplay() == css::computed::Display::Block);

    style.SetColor(Colour {Red});
    style.SetHasExplicitlySetColor(true);
    CHECK(style.Color() == Red);
    CHECK(style.HasExplicitlySetColor());

    style.SetWidth(css::computed::PreferredSize {10_css_px});
    CHECK(style.Width() == css::computed::PreferredSize {10_css_px});

    style.SetOpacity(css::computed::Opacity {0.5f});
    CHECK(style.Opacity() == css::computed::Opacity {0.5f});

    style.SetMathDepth(css::computed::MathDepth {3});
    CHECK(style.MathDepth() == css::computed::MathDepth {3});

    // Border edges are stored together per edge.
    style.SetBorderTopStyle(css::computed::BorderStyle::Solid);
    style.SetBorderTopColor(css::computed::Color {Colour {Blue}});
    CHECK(static_cast<css::computed::BorderStyle>(style.BorderTopStyle())
          == css::computed::BorderStyle::Solid);
    CHECK(style.BorderTopColor() == css::computed::Color {Colour {Blue}});
    CHECK(style.BorderTop().Color == css::computed::Color {Colour {Blue}});
    CHECK(css::computed::HasBorder(style));

    // Flags that aren't properties.
    style.SetUsesViewportUnits();
    CHECK(style.UsesViewportUnits());
    style.SetHasAttrContent();
    CHECK(style.HasAttrContent());
  }

  TEST_CASE("RenderStyle: borders", "[Rendering][Style][RenderStyle]")
  {
    auto style = RenderStyle::Create();
    CHECK_FALSE(css::computed::HasBorder(style));
    CHECK_FALSE(css::computed::HasVisibleBorder(style));
    CHECK(style.BorderImageSource().IsNone());
    CHECK_FALSE(css::computed::HasBorderRadius(style));
    // A `none` border's width computes to 0, though its own width is kept.
    CHECK(style.BorderTopWidth() == css::computed::LineWidth {0_css_px});
    CHECK(style.BorderTop().Width == css::computed::InitialBorderTopWidth());

    auto other = RenderStyle::Clone(style);
    CHECK(style.BorderEqual(other));

    style.SetBorderTopStyle(css::computed::BorderStyle::Solid);
    CHECK(css::computed::HasBorder(style));
    CHECK(css::computed::HasVisibleBorder(style));
    CHECK(style.BorderTopWidth() == style.BorderTop().Width);
    CHECK(style.BorderWidth()->Top() == style.BorderTop().Width);
    CHECK(style.BorderBottomWidth() == css::computed::LineWidth {0_css_px});
    CHECK_FALSE(style.BorderEqual(other));

    style.SetBorderTopLeftRadius(css::computed::BorderRadiusValue {4_css_px, 4_css_px});
    CHECK(css::computed::HasBorderRadius(style));
    CHECK(style.BorderRadii().TopLeft() == css::computed::BorderRadiusValue {4_css_px, 4_css_px});
  }

  TEST_CASE("RenderStyle: logical properties follow the writing mode", "[Rendering][Style][RenderStyle]")
  {
    auto style = RenderStyle::Create();
    style.SetMarginStart(css::computed::MarginEdge {4_css_px});
    CHECK(style.MarginLeft() == css::computed::MarginEdge {4_css_px});
    CHECK(style.MarginStart() == css::computed::MarginEdge {4_css_px});

    CHECK(style.SetDirection(text::TextDirection::RTL));
    style.SetMarginStart(css::computed::MarginEdge {6_css_px});
    CHECK(style.MarginRight() == css::computed::MarginEdge {6_css_px});

    CHECK(style.SetWritingMode(StyleWritingMode::VerticalLr));
    CHECK(style.GetWritingMode().IsVertical());
    style.SetMarginBefore(css::computed::MarginEdge {8_css_px});
    CHECK(style.MarginLeft() == css::computed::MarginEdge {8_css_px});
    // The logical width is the physical height in a vertical writing mode.
    style.SetLogicalWidth(css::computed::PreferredSize {20_css_px});
    CHECK(style.Height() == css::computed::PreferredSize {20_css_px});
    CHECK(style.LogicalWidth() == css::computed::PreferredSize {20_css_px});
  }

  TEST_CASE("RenderStyle: clones share their data until written", "[Rendering][Style][RenderStyle]")
  {
    auto style = RenderStyle::Create();
    style.SetWidth(css::computed::PreferredSize {10_css_px});

    auto clone = RenderStyle::Clone(style);
    CHECK(clone == style);
    CHECK(&clone.NonInheritedData() == &style.NonInheritedData());

    clone.SetWidth(css::computed::PreferredSize {20_css_px});
    CHECK(&clone.NonInheritedData() != &style.NonInheritedData());
    CHECK(style.Width() == css::computed::PreferredSize {10_css_px});
    CHECK_FALSE(clone == style);
    CHECK(clone.InheritedEqual(style));
    CHECK_FALSE(clone.NonInheritedEqual(style));

    // Replacing returns the old style.
    auto old = clone.Replace(RenderStyle::Clone(style));
    CHECK(old.Width() == css::computed::PreferredSize {20_css_px});
    CHECK(clone == style);
  }

  TEST_CASE("RenderStyle: inheritance", "[Rendering][Style][RenderStyle]")
  {
    auto parent = RenderStyle::Create();
    parent.SetColor(Colour {Red});
    parent.SetWidth(css::computed::PreferredSize {10_css_px});
    parent.SetDirection(text::TextDirection::RTL);

    auto child = RenderStyle::Create();
    child.InheritFrom(parent);
    CHECK(child.Color() == Red);
    CHECK(child.GetWritingMode().IsBidiRTL());
    CHECK(child.Width() == css::computed::InitialWidth());
    CHECK(child.InheritedEqual(parent));
    CHECK_FALSE(child.NonInheritedEqual(parent));

    auto copy = RenderStyle::Create();
    copy.CopyNonInheritedFrom(parent);
    CHECK(copy.Width() == css::computed::PreferredSize {10_css_px});
    CHECK(copy.Color() == Colour {Colour::black});
    CHECK(copy.NonInheritedEqual(parent));

    auto anonymous = RenderStyle::CreateAnonymousStyleWithDisplay(parent, css::computed::Display::Block);
    CHECK(anonymous.Display() == css::computed::Display::Block);
    CHECK(anonymous.Color() == Red);

    // Fast path inheritance copies only visibility and the inherited data's fast path properties.
    auto fast = RenderStyle::Create();
    CHECK_FALSE(fast.FastPathInheritedEqual(parent));
    fast.FastPathInheritFrom(parent);
    CHECK(fast.FastPathInheritedEqual(parent));
    CHECK(fast.Color() == Red);
  }

  TEST_CASE("RenderStyle: pseudo-element styles", "[Rendering][Style][RenderStyle]")
  {
    auto style = RenderStyle::Create();
    CHECK_FALSE(style.HasCachedPseudoStyles());

    auto before = RenderStyle::CreatePtr();
    before->SetPseudoElementIdentifier(css::PseudoElementIdentifier {css::PseudoElementType::Before});
    before->SetColor(Colour {Blue});
    auto *cached = style.AddCachedPseudoStyle(krys::move(before));
    REQUIRE(cached);
    CHECK(style.HasCachedPseudoStyles());
    CHECK(style.GetCachedPseudoStyle(css::PseudoElementIdentifier {css::PseudoElementType::Before})
          == cached);
    CHECK_FALSE(style.GetCachedPseudoStyle(css::PseudoElementIdentifier {css::PseudoElementType::After}));
    CHECK(cached->GetPseudoElementType() == css::PseudoElementType::Before);

    // Cloning includes the pseudo-element styles only when asked.
    CHECK_FALSE(RenderStyle::Clone(style).HasCachedPseudoStyles());
    auto clone = RenderStyle::CloneIncludingPseudoElements(style);
    const auto *clonedBefore =
      clone.GetCachedPseudoStyle(css::PseudoElementIdentifier {css::PseudoElementType::Before});
    REQUIRE(clonedBefore);
    CHECK(clonedBefore != cached);
    CHECK(clonedBefore->Color() == Blue);

    auto inheriting = RenderStyle::CreateStyleInheritingFromPseudoStyle(*cached);
    CHECK(inheriting.Color() == Blue);
  }

  TEST_CASE("RenderStyle: colours", "[Rendering][Style][RenderStyle]")
  {
    auto style = RenderStyle::Create();
    style.SetColor(Colour {Red});

    // `currentcolor` resolves to `color`.
    CHECK(style.ColorResolvingCurrentColor(css::PropertyId::BorderTopColor) == Red);
    CHECK(style.ColorResolvingCurrentColor(css::computed::Color::GetCurrentColor()) == Red);
    CHECK(style.ColorResolvingCurrentColor(css::PropertyId::Color) == Red);

    // Without an explicit stroke colour the stroke uses `color`.
    CHECK(css::used::StrokeColor(style) == Red);
    CHECK(css::used::StrokeWidth(style, SizeI {100, 100}) == 0);

    style.SetBorderTopColor(css::computed::Color {Colour {Blue}});
    CHECK(style.ColorResolvingCurrentColor(css::PropertyId::BorderTopColor) == Blue);
    // Logical properties resolve through the writing mode.
    CHECK(style.ColorResolvingCurrentColor(css::PropertyId::BorderBlockStartColor) == Blue);
  }

  TEST_CASE("RenderStyle: zoom adjustment", "[Rendering][Style][RenderStyle]")
  {
    auto style = RenderStyle::Create();
    CHECK(css::used::AdjustFloatForAbsoluteZoom(10, style) == 10);
    CHECK(css::used::ApplyZoom(10, style) == 10);
    std::ignore = style.SetUsedZoom(2);
    CHECK(css::used::AdjustFloatForAbsoluteZoom(10, style) == 5);
    CHECK(css::used::AdjustForAbsoluteZoom(10, style) == 5);
    CHECK(css::used::ApplyZoom(10, style) == 20);
  }
}
