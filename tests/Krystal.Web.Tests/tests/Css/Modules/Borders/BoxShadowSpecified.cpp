#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ColorTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BoxShadowProperty.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using L = css::specified::Length<AllUnzoomed>;
    using NL = css::specified::Length<NonNegativeUnzoomed>;

    css::specified::BoxShadow Offset(L x, L y)
    {
      return css::specified::BoxShadow {.Location = {x, y}};
    }

    css::specified::BoxShadow Full()
    {
      return css::specified::BoxShadow {.Color = ColorKeyword(ValueId::Red),
                                        .Location = {L {1_css_px}, L {2_css_px}},
                                        .Blur = NL {3_css_px},
                                        .Spread = L {4_css_px},
                                        .Inset = keywords::Inset {}};
    }
  }

  TEST_CASE("BoxShadow(Serialise)", "[CSS][Borders][BoxShadow]")
  {
    CHECK(SerialiseForTest(Offset(L {1_css_px}, L {2_css_px})) == u8"1px 2px");
    CHECK(SerialiseForTest(Offset(L {-1_css_px}, L {0_css_px})) == u8"-1px 0px");
    CHECK(SerialiseForTest(Full()) == u8"red 1px 2px 3px 4px inset");

    // Spread without blur, and inset without a colour.
    CHECK(SerialiseForTest(css::specified::BoxShadow {
            .Location = {L {1_css_px}, L {2_css_px}}, .Spread = L {4_css_px}, .Inset = keywords::Inset {}})
          == u8"1px 2px 4px inset");
    CHECK(SerialiseForTest(css::specified::BoxShadow {.Color = ColorKeyword(ValueId::Red),
                                                      .Location = {L {1_css_em}, L {2_css_em}},
                                                      .Blur = NL {0_css_px}})
          == u8"red 1em 2em 0px");
  }

  TEST_CASE("BoxShadow(Serialise property)", "[CSS][Borders][BoxShadow]")
  {
    CHECK(SerialiseForTest(css::specified::BoxShadowProperty {keywords::None {}}) == u8"none");
    CHECK(
      SerialiseForTest(css::specified::BoxShadowProperty {css::specified::BoxShadowProperty::List {Full()}})
      == u8"red 1px 2px 3px 4px inset");
    CHECK(SerialiseForTest(css::specified::BoxShadowProperty {
            css::specified::BoxShadowProperty::List {Offset(L {1_css_px}, L {2_css_px}), Full()}})
          == u8"1px 2px, red 1px 2px 3px 4px inset");
  }

  TEST_CASE("BoxShadow(Equality)", "[CSS][Borders][BoxShadow]")
  {
    CHECK(Full() == Full());
    CHECK(Offset(L {1_css_px}, L {2_css_px}) != Offset(L {2_css_px}, L {1_css_px}));
    CHECK(Offset(L {1_css_px}, L {2_css_px}) != Offset(L {1_css_em}, L {2_css_px}));

    auto noInset = Full();
    noInset.Inset = {};
    CHECK(noInset != Full());

    auto noColor = Full();
    noColor.Color = {};
    CHECK(noColor != Full());

    CHECK(css::specified::BoxShadowProperty {keywords::None {}}
          == css::specified::BoxShadowProperty {keywords::None {}});
    CHECK(css::specified::BoxShadowProperty {keywords::None {}}
          != css::specified::BoxShadowProperty {css::specified::BoxShadowProperty::List {Full()}});
  }

  TEST_CASE("BoxShadow(Dependencies and visitation)", "[CSS][Borders][BoxShadow]")
  {
    CHECK(CollectComputedStyleDependencies(Full()).Properties.empty());
    CHECK(CollectComputedStyleDependencies(css::specified::BoxShadowProperty {keywords::None {}})
            .Properties.empty());
    CHECK(CollectComputedStyleDependencies(Offset(L {1_css_em}, L {2_css_px})).Properties
          == List<PropertyId> {PropertyId::FontSize});
    CHECK(CollectComputedStyleDependencies(
            css::specified::BoxShadowProperty {
              css::specified::BoxShadowProperty::List {Full(), Offset(L {1_css_px}, L {2_css_em})}})
            .Properties
          == List<PropertyId> {PropertyId::FontSize});

    size_t visited = 0;
    Func<IterationStatus(Value &)> visitor = [&](Value &)
    {
      ++visited;
      return IterationStatus::Continue;
    };

    // Raw lengths and keyword colours have no child values.
    CHECK(VisitValueChildren(
            visitor, css::specified::BoxShadowProperty {css::specified::BoxShadowProperty::List {Full()}})
          == IterationStatus::Continue);
    CHECK(visited == 0);
  }
}
