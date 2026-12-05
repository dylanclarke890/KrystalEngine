#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Values/Primitives/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Primitives/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/Primitives/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include "Krystal.Web/Css/Values/TextDecoration/TextShadowProperty.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using L = Length<AllUnzoomed>;
    using NL = Length<NonNegativeUnzoomed>;

    TextShadow FullTextShadow()
    {
      return TextShadow {.Color = css::specified::Color {css::specified::KeywordColor {ValueId::Blue}},
                         .Location = {L {1_css_px}, L {-2_css_px}},
                         .Blur = NL {3_css_px}};
    }
  }

  TEST_CASE("TextShadow(Serialise)", "[CSS][TextDecoration][TextShadow]")
  {
    CHECK(SerialiseForTest(TextShadow {.Location = {L {1_css_px}, L {2_css_px}}}) == u8"1px 2px");
    CHECK(SerialiseForTest(FullTextShadow()) == u8"blue 1px -2px 3px");
    CHECK(SerialiseForTest(TextShadow {.Location = {L {1_css_em}, L {0_css_px}}, .Blur = NL {2_css_px}})
          == u8"1em 0px 2px");

    CHECK(SerialiseForTest(TextShadowProperty {keywords::None {}}) == u8"none");
    CHECK(SerialiseForTest(TextShadowProperty {
            TextShadowProperty::List {FullTextShadow(), TextShadow {.Location = {L {0_css_px}, L {0_css_px}}}}})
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

    CHECK(TextShadowProperty {keywords::None {}} == TextShadowProperty {keywords::None {}});
    CHECK(TextShadowProperty {keywords::None {}} != TextShadowProperty {TextShadowProperty::List {FullTextShadow()}});
  }

  TEST_CASE("TextShadow(Dependencies and visitation)", "[CSS][TextDecoration][TextShadow]")
  {
    CHECK(CollectComputedStyleDependencies(FullTextShadow()).Properties.empty());
    CHECK(CollectComputedStyleDependencies(
            TextShadow {.Location = {L {0_css_px}, L {0_css_px}}, .Blur = NL {1_css_em}})
            .Properties
          == List<PropertyId> {PropertyId::FontSize});

    size_t visited = 0;
    Func<IterationStatus(Value &)> visitor = [&](Value &)
    {
      ++visited;
      return IterationStatus::Continue;
    };

    CHECK(VisitValueChildren(visitor, TextShadowProperty {TextShadowProperty::List {FullTextShadow()}})
          == IterationStatus::Continue);
    CHECK(visited == 0);
  }
}
