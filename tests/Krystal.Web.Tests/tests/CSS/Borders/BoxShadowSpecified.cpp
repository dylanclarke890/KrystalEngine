#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ColorTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BoxShadow.hpp"
#include "Krystal.Web/CSS/Borders/Specified/Types/ShadowBlurAndSpread.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using L = css::specified::Length<All>;
    using NL = css::specified::Length<NonNegative>;

    using BlurAndSpread = css::specified::ShadowBlurAndSpread;

    css::specified::SingleBoxShadow Offset(L x, L y)
    {
      return css::specified::SingleBoxShadow {{}, {x, y, {}}, null};
    }

    css::specified::SingleBoxShadow Full()
    {
      return css::specified::SingleBoxShadow {
        ColorKeyword(KeywordId::Red),
        {L {1_css_px}, L {2_css_px}, BlurAndSpread {NL {3_css_px}, L {4_css_px}}},
        keywords::Inset {}};
    }
  }

  TEST_CASE("BoxShadow(Serialise)", "[CSS][Borders][BoxShadow]")
  {
    CHECK(SerialiseForTest(Offset(L {1_css_px}, L {2_css_px})) == u8"1px 2px");
    CHECK(SerialiseForTest(Offset(L {-1_css_px}, L {0_css_px})) == u8"-1px 0px");
    CHECK(SerialiseForTest(Full()) == u8"red 1px 2px 3px 4px inset");

    // Blur without spread, and inset without a colour.
    CHECK(SerialiseForTest(css::specified::SingleBoxShadow {
            {}, {L {1_css_px}, L {2_css_px}, BlurAndSpread {NL {3_css_px}, {}}}, keywords::Inset {}})
          == u8"1px 2px 3px inset");
    CHECK(
      SerialiseForTest(css::specified::SingleBoxShadow {
        ColorKeyword(KeywordId::Red), {L {1_css_em}, L {2_css_em}, BlurAndSpread {NL {0_css_px}, {}}}, null})
      == u8"red 1em 2em 0px");
  }

  TEST_CASE("BoxShadow(Serialise property)", "[CSS][Borders][BoxShadow]")
  {
    CHECK(SerialiseForTest(css::specified::BoxShadow {keywords::None {}}) == u8"none");
    CHECK(SerialiseForTest(css::specified::BoxShadow {css::specified::BoxShadow::List {Full()}})
          == u8"red 1px 2px 3px 4px inset");
    CHECK(SerialiseForTest(css::specified::BoxShadow {
            css::specified::BoxShadow::List {Offset(L {1_css_px}, L {2_css_px}), Full()}})
          == u8"1px 2px, red 1px 2px 3px 4px inset");
  }

  TEST_CASE("BoxShadow(Equality)", "[CSS][Borders][BoxShadow]")
  {
    CHECK(Full() == Full());
    CHECK(Offset(L {1_css_px}, L {2_css_px}) != Offset(L {2_css_px}, L {1_css_px}));
    CHECK(Offset(L {1_css_px}, L {2_css_px}) != Offset(L {1_css_em}, L {2_css_px}));

    auto noInset = css::specified::SingleBoxShadow {Full().Color(), Full().Lengths(), null};
    CHECK(noInset != Full());

    auto noColor = css::specified::SingleBoxShadow {{}, Full().Lengths(), Full().Inset()};
    CHECK(noColor != Full());

    CHECK(css::specified::BoxShadow {keywords::None {}} == css::specified::BoxShadow {keywords::None {}});
    CHECK(css::specified::BoxShadow {keywords::None {}}
          != css::specified::BoxShadow {css::specified::BoxShadow::List {Full()}});
  }

  TEST_CASE("BoxShadow(Dependencies)", "[CSS][Borders][BoxShadow]")
  {
    CHECK(CollectDependencies(Full()).Properties.empty());
    CHECK(CollectDependencies(css::specified::BoxShadow {keywords::None {}}).Properties.empty());
    CHECK(CollectDependencies(Offset(L {1_css_em}, L {2_css_px})).Properties
          == List<PropertyId> {PropertyId::FontSize});
    CHECK(CollectDependencies(css::specified::BoxShadow {
                                css::specified::BoxShadow::List {Full(), Offset(L {1_css_px}, L {2_css_em})}})
            .Properties
          == List<PropertyId> {PropertyId::FontSize});
  }
}
