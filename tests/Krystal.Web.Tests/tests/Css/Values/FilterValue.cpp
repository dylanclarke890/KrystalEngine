#include "Krystal.Web/Css/Values/FilterValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    css::specified::FilterReference Reference(utf8_stringview url)
    {
      ParserContext context {ParserMode::HTMLStandard};
      context.BaseUrl = net::Url {u8"https://example.com/"};
      return css::specified::FilterReference {*css::specified::CompleteUrl(CSSOMString {url}, context)};
    }

    css::specified::Filter Filters(css::specified::FilterValueList::Container &&values)
    {
      return css::specified::Filter {css::specified::FilterValueList {krys::move(values)}};
    }

    css::specified::BlurFunction MakeBlur(css::specified::Blur::Parameter parameter)
    {
      return css::specified::BlurFunction {.Parameters = {krys::move(parameter)}};
    }
  }

  TEST_CASE_METHOD(ValueFixture, "FilterValue::Create", "[CSS][Values][FilterValue]")
  {
    auto value = FilterValue::Create(Filters({MakeBlur(2_css_px)}));
    CHECK(Is<FilterValue>(*value));
    CHECK(value->GetFilter() == Filters({MakeBlur(2_css_px)}));
  }

  TEST_CASE_METHOD(ValueFixture, "FilterValue serialisation", "[CSS][Values][FilterValue]")
  {
    CHECK(CssText(*FilterValue::Create(css::specified::Filter {keywords::None {}})) == "none");
    CHECK(CssText(*FilterValue::Create(Filters({MakeBlur(2_css_px)}))) == "blur(2px)");
    CHECK(CssText(*FilterValue::Create(
            Filters({Reference(u8"#a"), css::specified::SepiaFunction {}, MakeBlur(1_css_px)})))
          == "url(\"#a\") sepia() blur(1px)");
  }

  TEST_CASE_METHOD(ValueFixture, "FilterValue equality and hashing", "[CSS][Values][FilterValue]")
  {
    auto a = FilterValue::Create(Filters({css::specified::SepiaFunction {}, MakeBlur(1_css_px)}));
    auto b = FilterValue::Create(Filters({css::specified::SepiaFunction {}, MakeBlur(1_css_px)}));
    auto reordered = FilterValue::Create(Filters({MakeBlur(1_css_px), css::specified::SepiaFunction {}}));
    auto none = FilterValue::Create(css::specified::Filter {keywords::None {}});

    CHECK(*a == *b);
    CHECK_FALSE(*a == *reordered);
    CHECK_FALSE(*a == *none);
    CHECK(*none == *FilterValue::Create(css::specified::Filter {keywords::None {}}));

    // `FilterValue` has no hash of its own.
    size_t seed = 0uz;
    CHECK_FALSE(a->AddHash(seed));
  }

  TEST_CASE_METHOD(ValueFixture, "FilterValue visitation", "[CSS][Values][FilterValue]")
  {
    auto value = FilterValue::Create(Filters({Reference(u8"#a"), MakeBlur(1_css_px)}));
    CHECK(Children(*value).empty());
    // Not customised, like upstream.
    CHECK_FALSE(value->MayDependOnBaseUrl());
  }
}
