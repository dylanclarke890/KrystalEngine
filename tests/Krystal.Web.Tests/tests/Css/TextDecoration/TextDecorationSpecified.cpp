#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextShadow.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumberSerialisation.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using L = css::specified::Length<All>;
    using NL = css::specified::Length<NonNegative>;

    css::specified::SingleTextShadow FullTextShadow()
    {
      return css::specified::SingleTextShadow {
        .Color = css::specified::Color {css::specified::KeywordColor {KeywordId::Blue}},
        .Location = {L {1_css_px}, L {-2_css_px}},
        .Blur = NL {3_css_px}};
    }
  }

  TEST_CASE("TextShadow(Serialise)", "[CSS][TextDecoration][TextShadow]")
  {
    CHECK(SerialiseForTest(css::specified::SingleTextShadow {.Location = {L {1_css_px}, L {2_css_px}}})
          == u8"1px 2px");
    CHECK(SerialiseForTest(FullTextShadow()) == u8"blue 1px -2px 3px");
    CHECK(SerialiseForTest(css::specified::SingleTextShadow {.Location = {L {1_css_em}, L {0_css_px}},
                                                             .Blur = NL {2_css_px}})
          == u8"1em 0px 2px");

    CHECK(SerialiseForTest(css::specified::TextShadow {keywords::None {}}) == u8"none");
    CHECK(SerialiseForTest(css::specified::TextShadow {css::specified::TextShadow::List {
            FullTextShadow(), css::specified::SingleTextShadow {.Location = {L {0_css_px}, L {0_css_px}}}}})
          == u8"blue 1px -2px 3px, 0px 0px");
  }

  TEST_CASE("TextShadow(Equality)", "[CSS][TextDecoration][TextShadow]")
  {
    CHECK(FullTextShadow() == FullTextShadow());

    auto noBlur = FullTextShadow();
    noBlur.Blur = {};
    CHECK(noBlur != FullTextShadow());

    auto noColor = FullTextShadow();
    noColor.Color = {};
    CHECK(noColor != FullTextShadow());

    CHECK(css::specified::TextShadow {keywords::None {}} == css::specified::TextShadow {keywords::None {}});
    CHECK(css::specified::TextShadow {keywords::None {}}
          != css::specified::TextShadow {css::specified::TextShadow::List {FullTextShadow()}});
  }

  TEST_CASE("TextShadow(Dependencies)", "[CSS][TextDecoration][TextShadow]")
  {
    CHECK(CollectDependencies(FullTextShadow()).Properties.empty());
    CHECK(CollectDependencies(css::specified::SingleTextShadow {.Location = {L {0_css_px}, L {0_css_px}},
                                                                .Blur = NL {1_css_em}})
            .Properties
          == List<PropertyId> {PropertyId::FontSize});
  }
}

namespace krys::web::css::tests
{
  TEST_CASE("text-shadow: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::TextShadow>(u8"none") == "none");
    CHECK(ParseToText<specified::TextShadow>(u8"1px 2px") == "1px 2px");
    CHECK(ParseToText<specified::TextShadow>(u8"1px 2px 3px") == "1px 2px 3px");

    // The colour may come before or after the lengths; it's serialised first.
    CHECK(ParseToText<specified::TextShadow>(u8"red 1px 2px") == "red 1px 2px");
    CHECK(ParseToText<specified::TextShadow>(u8"1px 2px 3px blue") == "blue 1px 2px 3px");
    CHECK(ParseToText<specified::TextShadow>(u8"1px 2px red, 0 0 5px") == "red 1px 2px, 0px 0px 5px");

    CHECK(ParseToText<specified::TextShadow>(u8"1px") == "<null>");
    CHECK(ParseToText<specified::TextShadow>(u8"red") == "<null>");
    CHECK(ParseToText<specified::TextShadow>(u8"red blue 1px 2px") == "<null>");
    CHECK(ParseToText<specified::TextShadow>(u8"1px 2px, ") == "<null>");
    CHECK(ParseToText<specified::TextShadow>(u8"1px 2px red 3px") == "<partial>");

    // The blur radius can't be negative; the shadow ends before it.
    CHECK(ParseToText<specified::TextShadow>(u8"1px 2px -3px") == "<partial>");
  }
}
