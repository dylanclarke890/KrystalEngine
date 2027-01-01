#include "Krystal.Web/Painting/FormControls/ListBoxPainter.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"

namespace krys::web::painting::tests
{
  using namespace krys::web::tests;

  TEST_CASE("ListBoxPainter: the focused row", "[Painting][ListBoxPainter][html-list-boxes]")
  {
    EditorFixture fixture(u8"<select id=s multiple><optgroup label=G><option disabled>Off</option></optgroup>"
                          u8"<option>First</option><option>Next</option></select>"
                          u8"<select id=t multiple><option>Only</option></select>");
    DisplayListRecorder recorder(SizeF(200, 200));
    auto contentBox = LayoutRect(5_lu, 7_lu, 90_lu, 80_lu);
    auto focusedRow = [&](HTMLSelectElement &select)
    {
      return ListBoxPainter(recorder, select, *select.ExistingComputedStyle(), contentBox, contentBox, 3_lu)
        .FocusedRow();
    };
    auto &select = Downcast<HTMLSelectElement>(Downcast<HTMLElement>(fixture.ById(u8"s")));
    auto height = layout::ListBoxRowHeight(*select.ExistingComputedStyle());
    auto rowRect = [&](int32 index)
    {
      return LayoutRect(5_lu, 7_lu + height * index - 3_lu, 90_lu, height);
    };

    // Until rows can be selected apart, the ring goes around the list box.
    select.Focus();
    CHECK_FALSE(focusedRow(select));

    // Then it's the active row's, or the first enabled option's if none is active.
    REQUIRE(PressKey(fixture, u8"ArrowDown", 0x28, {PlatformEvent::Modifier::ControlKey}));
    select.SetActiveSelectionEndIndex(3);
    CHECK((focusedRow(select) == rowRect(3)));
    select.SetActiveSelectionEndIndex(-1);
    REQUIRE(select.ActiveSelectionEndListIndex() == -1);
    CHECK((focusedRow(select) == rowRect(2)));

    // With none enabled, it goes around the list box again.
    auto &only = Downcast<HTMLSelectElement>(Downcast<HTMLElement>(fixture.ById(u8"t")));
    only.Focus();
    REQUIRE(PressKey(fixture, u8"ArrowDown", 0x28, {PlatformEvent::Modifier::ControlKey}));
    only.SetActiveSelectionEndIndex(-1);
    CHECK(focusedRow(only));
    REQUIRE_FALSE(only.Item(0)->SetAttribute(u8"disabled", u8"").HasException());
    CHECK_FALSE(focusedRow(only));
  }
}
