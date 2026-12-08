#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/AnchorPosition/Computed/PositionTryOrder.hpp"
#include "Krystal.Web/Rendering/Style/BorderValue.hpp"
#include "Krystal.Web/Rendering/Style/CollapsedBorderValue.hpp"
#include "Krystal.Web/Rendering/Style/CounterDirectives.hpp"
#include "Krystal.Web/Rendering/Style/OutlineValue.hpp"

namespace krys::web::tests
{
  TEST_CASE("Border values", "[Rendering][Style]")
  {
    BorderValue initial;
    CHECK(initial.Color == css::computed::Color::GetCurrentColor());
    CHECK(static_cast<css::computed::BorderStyle>(initial.Style) == css::computed::BorderStyle::None);
    // A `none` border has no width to paint.
    CHECK_FALSE(initial.NonZero());
    CHECK_FALSE(initial.IsVisible());
    CHECK_FALSE(initial.HasVisibleStyle());

    BorderValue solid;
    solid.Style = static_cast<uint8>(css::computed::BorderStyle::Solid);
    solid.Color = css::computed::Color {Colour {Colour::black}};
    CHECK(solid.NonZero());
    CHECK(solid.HasVisibleStyle());
    CHECK(solid.IsVisible());
    CHECK_FALSE(solid == initial);

    // Transparent and hidden borders aren't visible.
    auto transparent = solid;
    transparent.Color = css::computed::Color {Colour {Colour::transparentBlack}};
    CHECK(transparent.IsTransparent());
    CHECK_FALSE(transparent.IsVisible());

    auto hidden = solid;
    hidden.Style = static_cast<uint8>(css::computed::BorderStyle::Hidden);
    CHECK(hidden.HasHiddenStyle());
    CHECK_FALSE(hidden.IsVisible());

    // An unresolved (current) colour isn't known to be transparent.
    CHECK_FALSE(initial.IsTransparent());

    SECTION("collapsed borders")
    {
      CollapsedBorderValue none;
      CHECK_FALSE(none.Exists());
      CHECK(none.Width() == LayoutUnit {});

      CollapsedBorderValue cell {solid, Colour {Colour::black}, BorderPrecedence::Cell,
                                 style::ZoomFactor {1, 1}};
      CHECK(cell.Exists());
      CHECK(cell.Style() == css::computed::BorderStyle::Solid);
      CHECK(cell.Width() == LayoutUnit {3});
      CHECK(cell.Precedence() == BorderPrecedence::Cell);
      CHECK_FALSE(cell.IsTransparent());

      CollapsedBorderValue row {solid, Colour {Colour::white}, BorderPrecedence::Row,
                                style::ZoomFactor {1, 1}};
      CHECK_FALSE(cell.IsSameIgnoringColor(row));
      CollapsedBorderValue otherCell {solid, Colour {Colour::white}, BorderPrecedence::Cell,
                                      style::ZoomFactor {1, 1}};
      CHECK(cell.IsSameIgnoringColor(otherCell));

      // Hidden borders have no width.
      CHECK(CollapsedBorderValue {hidden, Colour {Colour::black}, BorderPrecedence::Cell,
                                  style::ZoomFactor {1, 1}}
              .Width()
            == LayoutUnit {});

      CHECK(CollapsedBorderValue::AdjustedCollapsedBorderWidth(3, 1, false) == LayoutUnit {1});
      CHECK(CollapsedBorderValue::AdjustedCollapsedBorderWidth(3, 1, true) == LayoutUnit {2});
    }
  }

  TEST_CASE("Outline values", "[Rendering][Style]")
  {
    OutlineValue initial;
    CHECK(static_cast<css::computed::OutlineStyle>(initial.OutlineStyle)
          == css::computed::OutlineStyle::None);
    CHECK_FALSE(initial.NonZero());
    CHECK_FALSE(initial.IsVisible());

    OutlineValue outline;
    outline.OutlineStyle = static_cast<uint8>(css::computed::OutlineStyle::Auto);
    outline.OutlineColor = css::computed::Color {Colour {Colour::black}};
    CHECK(outline.IsVisible());

    CHECK(ToBorderStyle(css::computed::OutlineStyle::Dashed) == css::computed::BorderStyle::Dashed);
    CHECK(ToBorderStyle(css::computed::OutlineStyle::None) == css::computed::BorderStyle::None);
    // `auto` has no border style.
    CHECK_FALSE(ToBorderStyle(css::computed::OutlineStyle::Auto));
  }

  TEST_CASE("Counter directives", "[Rendering][Style]")
  {
    CounterDirectiveLists lists;
    CHECK(lists.IsEmpty());
    lists.Reset = {{.Name = CSSOMStringAtom {u8"b"}, .Value = 1},
                   {.Name = CSSOMStringAtom {u8"a"}, .Value = 2}};
    lists.Increment = {{.Name = CSSOMStringAtom {u8"a"}, .Value = 3},
                       {.Name = CSSOMStringAtom {u8"c"}, .Value = 4}};
    CHECK_FALSE(lists.IsEmpty());
    CHECK(lists.DirectivesFor(u8"a") == CounterDirectives {.ResetValue = 2, .IncrementValue = 3});
    CHECK(lists.DirectivesFor(u8"d") == CounterDirectives {});
    CHECK(
      lists.CounterNames()
      == List<CSSOMStringAtom> {CSSOMStringAtom {u8"b"}, CSSOMStringAtom {u8"a"}, CSSOMStringAtom {u8"c"}});

    auto copy = lists;
    CHECK(copy == lists);
    copy.Set.push_back({.Name = CSSOMStringAtom {u8"a"}});
    CHECK_FALSE(copy == lists);
  }

  TEST_CASE("Position try order axes", "[Rendering][Style]")
  {
    WritingMode horizontal {StyleWritingMode::HorizontalTb, text::TextDirection::LTR, TextOrientation::Mixed};
    WritingMode vertical {StyleWritingMode::VerticalLr, text::TextDirection::LTR, TextOrientation::Mixed};

    using css::computed::PositionTryOrder;
    CHECK(style::BoxAxisForPositionTryOrder(PositionTryOrder::MostWidth, horizontal)
          == LogicalBoxAxis::Inline);
    CHECK(style::BoxAxisForPositionTryOrder(PositionTryOrder::MostWidth, vertical) == LogicalBoxAxis::Block);
    CHECK(style::BoxAxisForPositionTryOrder(PositionTryOrder::MostHeight, horizontal)
          == LogicalBoxAxis::Block);
    CHECK(style::BoxAxisForPositionTryOrder(PositionTryOrder::MostBlockSize, vertical)
          == LogicalBoxAxis::Block);
    CHECK(style::BoxAxisForPositionTryOrder(PositionTryOrder::MostInlineSize, vertical)
          == LogicalBoxAxis::Inline);
  }
}
