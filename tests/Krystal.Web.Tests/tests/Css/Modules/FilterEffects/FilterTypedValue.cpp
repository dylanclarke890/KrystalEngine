#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using TypedFilter = TypedValue<css::specified::Filter>;

    css::specified::FilterReference TypedFilterReference(utf8_stringview url)
    {
      ParserContext context {ParserMode::HTMLStandard};
      context.BaseUrl = net::Url {u8"https://example.com/"};
      return css::specified::FilterReference {*css::specified::CompleteUrl(CSSOMString {url}, context)};
    }

    css::specified::Filter TypedFilterList(css::specified::FilterValueList::Container &&values)
    {
      return css::specified::Filter {css::specified::FilterValueList {krys::move(values)}};
    }

    css::specified::BlurFunction TypedFilterBlur(css::specified::Blur::Parameter parameter)
    {
      return css::specified::BlurFunction {.Parameters = {krys::move(parameter)}};
    }
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Filter>::Create", "[CSS][Values][TypedValue]")
  {
    auto value = TypedFilter::Create(TypedFilterList({TypedFilterBlur(2_css_px)}));
    CHECK(Is<TypedFilter>(*value));
    CHECK(value->Get() == TypedFilterList({TypedFilterBlur(2_css_px)}));
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Filter> serialisation", "[CSS][Values][TypedValue]")
  {
    CHECK(CssText(*TypedFilter::Create(css::specified::Filter {keywords::None {}})) == "none");
    CHECK(CssText(*TypedFilter::Create(TypedFilterList({TypedFilterBlur(2_css_px)}))) == "blur(2px)");
    CHECK(CssText(*TypedFilter::Create(TypedFilterList(
            {TypedFilterReference(u8"#a"), css::specified::SepiaFunction {}, TypedFilterBlur(1_css_px)})))
          == "url(\"#a\") sepia() blur(1px)");
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Filter> equality and hashing", "[CSS][Values][TypedValue]")
  {
    auto a =
      TypedFilter::Create(TypedFilterList({css::specified::SepiaFunction {}, TypedFilterBlur(1_css_px)}));
    auto b =
      TypedFilter::Create(TypedFilterList({css::specified::SepiaFunction {}, TypedFilterBlur(1_css_px)}));
    auto reordered =
      TypedFilter::Create(TypedFilterList({TypedFilterBlur(1_css_px), css::specified::SepiaFunction {}}));
    auto none = TypedFilter::Create(css::specified::Filter {keywords::None {}});

    CHECK(*a == *b);
    CHECK_FALSE(*a == *reordered);
    CHECK_FALSE(*a == *none);
    CHECK(*none == *TypedFilter::Create(css::specified::Filter {keywords::None {}}));

    // Equal values hash alike.
    size_t seed = 0uz;
    size_t otherSeed = 0uz;
    CHECK(a->AddHash(seed));
    CHECK(b->AddHash(otherSeed));
    CHECK(seed == otherSeed);
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Filter> visitation", "[CSS][Values][TypedValue]")
  {
    auto value =
      TypedFilter::Create(TypedFilterList({TypedFilterReference(u8"#a"), TypedFilterBlur(1_css_px)}));
    CHECK(Children(*value).empty());
    // Not customised, like upstream.
    CHECK_FALSE(value->MayDependOnBaseUrl());
  }
}
