#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextShadowProperty.hpp"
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

    css::specified::TextShadow FullTextShadow()
    {
      return css::specified::TextShadow {
        .Color = css::specified::Color {css::specified::KeywordColor {ValueId::Blue}},
        .Location = {L {1_css_px}, L {-2_css_px}},
        .Blur = NL {3_css_px}};
    }
  }

  TEST_CASE("TextShadow(Serialise)", "[CSS][TextDecoration][TextShadow]")
  {
    CHECK(SerialiseForTest(css::specified::TextShadow {.Location = {L {1_css_px}, L {2_css_px}}})
          == u8"1px 2px");
    CHECK(SerialiseForTest(FullTextShadow()) == u8"blue 1px -2px 3px");
    CHECK(SerialiseForTest(
            css::specified::TextShadow {.Location = {L {1_css_em}, L {0_css_px}}, .Blur = NL {2_css_px}})
          == u8"1em 0px 2px");

    CHECK(SerialiseForTest(css::specified::TextShadowProperty {keywords::None {}}) == u8"none");
    CHECK(SerialiseForTest(css::specified::TextShadowProperty {css::specified::TextShadowProperty::List {
            FullTextShadow(), css::specified::TextShadow {.Location = {L {0_css_px}, L {0_css_px}}}}})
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

    CHECK(css::specified::TextShadowProperty {keywords::None {}}
          == css::specified::TextShadowProperty {keywords::None {}});
    CHECK(
      css::specified::TextShadowProperty {keywords::None {}}
      != css::specified::TextShadowProperty {css::specified::TextShadowProperty::List {FullTextShadow()}});
  }

  TEST_CASE("TextShadow(Dependencies and visitation)", "[CSS][TextDecoration][TextShadow]")
  {
    CHECK(CollectComputedStyleDependencies(FullTextShadow()).Properties.empty());
    CHECK(CollectComputedStyleDependencies(
            css::specified::TextShadow {.Location = {L {0_css_px}, L {0_css_px}}, .Blur = NL {1_css_em}})
            .Properties
          == List<PropertyId> {PropertyId::FontSize});

    size_t visited = 0;
    Func<IterationStatus(Value &)> visitor = [&](Value &)
    {
      ++visited;
      return IterationStatus::Continue;
    };

    CHECK(VisitValueChildren(
            visitor,
            css::specified::TextShadowProperty {css::specified::TextShadowProperty::List {FullTextShadow()}})
          == IterationStatus::Continue);
    CHECK(visited == 0);
  }
}
