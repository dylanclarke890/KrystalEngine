#include "Krystal.Web/Rendering/Tables/CollapsedBorder.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::tests
{
  TEST_CASE("Collapsed borders", "[Rendering][Tables]")
  {
    css::computed::BorderSide solid;
    solid.Style = ToUnderlying(css::computed::BorderStyle::Solid);
    auto hidden = solid;
    hidden.Style = ToUnderlying(css::computed::BorderStyle::Hidden);

    CollapsedBorder none;
    CHECK_FALSE(none.Exists());
    CHECK(none.Width() == LayoutUnit {});

    CollapsedBorder cell {solid, Colour {Colour::black}, BorderPrecedence::Cell, css::ZoomFactor {1, 1}};
    CHECK(cell.Exists());
    CHECK(cell.Style() == css::computed::BorderStyle::Solid);
    CHECK(cell.Width() == LayoutUnit {3});
    CHECK(cell.Precedence() == BorderPrecedence::Cell);
    CHECK_FALSE(cell.IsTransparent());

    CollapsedBorder row {solid, Colour {Colour::white}, BorderPrecedence::Row, css::ZoomFactor {1, 1}};
    CHECK_FALSE(cell.IsSameIgnoringColor(row));
    CollapsedBorder otherCell {solid, Colour {Colour::white}, BorderPrecedence::Cell, css::ZoomFactor {1, 1}};
    CHECK(cell.IsSameIgnoringColor(otherCell));

    // Hidden borders have no width.
    CHECK(
      CollapsedBorder {hidden, Colour {Colour::black}, BorderPrecedence::Cell, css::ZoomFactor {1, 1}}.Width()
      == LayoutUnit {});

    CHECK(CollapsedBorder::AdjustedCollapsedBorderWidth(3, 1, false) == LayoutUnit {1});
    CHECK(CollapsedBorder::AdjustedCollapsedBorderWidth(3, 1, true) == LayoutUnit {2});
  }
}
