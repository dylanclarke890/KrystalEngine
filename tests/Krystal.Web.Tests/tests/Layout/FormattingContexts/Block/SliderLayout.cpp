#include "Krystal.Web/Layout/FormattingContexts/Block/SliderLayout.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLProgressElement.hpp"

namespace krys::web::layout::tests
{
  using css::tests::ResolverFixture;

  TEST_CASE("SliderLayout: sliders", "[Layout][SliderLayout][html-ranges]")
  {
    ResolverFixture fixture {
      u8"<datalist id=d><option value=50></datalist><input type=range id=plain value=25>"
      u8"<input type=range id=ticks list=d><input type=range id=zoomed list=d style='zoom: 2'>"
      u8"<input type=range id=vertical list=d style='writing-mode: vertical-lr'>"
      u8"<input type=range id=none list=d style='appearance: none'>"
      u8"<input type=range id=backwards min=10 max=5 value=7><input id=text><p id=p></p>"};
    (void)fixture.Document->UpdateLayout();
    auto slider = [&](utf8_stringview id) -> const HTMLInputElement &
    {
      const auto *found = SliderOf(&fixture.ById(id));
      REQUIRE(found);
      return *found;
    };
    auto ticksHeight = [&](utf8_stringview id)
    {
      return SliderTicksHeight(slider(id), *fixture.ById(id).ExistingComputedStyle());
    };
    CHECK_FALSE(SliderOf(nullptr));
    CHECK_FALSE(SliderOf(&fixture.ById(u8"text")));
    CHECK_FALSE(SliderOf(&fixture.ById(u8"p")));

    CHECK(SliderTrackLength(*fixture.ById(u8"plain").ExistingComputedStyle()) == 129_lu);
    CHECK(SliderTrackLength(*fixture.ById(u8"zoomed").ExistingComputedStyle()) == 258_lu);

    CHECK_FALSE(ticksHeight(u8"plain"));
    CHECK(ticksHeight(u8"ticks") == 32_lu);
    CHECK(ticksHeight(u8"zoomed") == 64_lu);
    CHECK_FALSE(ticksHeight(u8"vertical"));
    CHECK_FALSE(ticksHeight(u8"none"));

    CHECK(SliderThumbFraction(slider(u8"plain")) == 0.25);
    CHECK(SliderThumbFraction(slider(u8"ticks")) == 0.5);
    CHECK(SliderThumbFraction(slider(u8"backwards")) == 0);
  }
}
