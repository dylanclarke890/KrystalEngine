#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumberSerialisation.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using L = css::specified::Length<All>;
    using NL = css::specified::Length<NonNegative>;

    css::specified::FilterReference UrlReference(utf8_stringview url)
    {
      ParserContext context {ParserMode::HTMLStandard};
      context.BaseUrl = net::Url {u8"https://example.com/"};
      return css::specified::FilterReference {*css::specified::CompleteUrl(CSSOMString {url}, context)};
    }

    css::specified::DropShadowFunction Shadow()
    {
      return css::specified::DropShadowFunction {{css::specified::DropShadow {
        Markable<css::specified::Color> {
          css::specified::Color {css::specified::KeywordColor {KeywordId::Red}}},
        css::specified::DropShadowLengths {L {1_css_px}, L {2_css_px}, Markable<NL> {NL {3_css_px}}}}}};
    }

    css::specified::DropShadowFunction ShadowOf(L x, L y, Markable<NL> stdDeviation)
    {
      return css::specified::DropShadowFunction {{css::specified::DropShadow {
        Markable<css::specified::Color> {},
        css::specified::DropShadowLengths {krys::move(x), krys::move(y), krys::move(stdDeviation)}}}};
    }

    css::specified::Filter Filters(css::specified::FilterValueList::Container &&values)
    {
      return css::specified::Filter {css::specified::FilterValueList {krys::move(values)}};
    }
  }

  TEST_CASE("Filter(Serialise functions)", "[CSS][FilterEffects][Filter]")
  {
    // Every parameter is optional.
    CHECK(SerialiseForTest(css::specified::BlurFunction {}) == u8"blur()");
    CHECK(SerialiseForTest(css::specified::BrightnessFunction {}) == u8"brightness()");
    CHECK(SerialiseForTest(css::specified::ContrastFunction {}) == u8"contrast()");
    CHECK(SerialiseForTest(css::specified::GrayscaleFunction {}) == u8"grayscale()");
    CHECK(SerialiseForTest(css::specified::HueRotateFunction {}) == u8"hue-rotate()");
    CHECK(SerialiseForTest(css::specified::InvertFunction {}) == u8"invert()");
    CHECK(SerialiseForTest(css::specified::OpacityFunction {}) == u8"opacity()");
    CHECK(SerialiseForTest(css::specified::SaturateFunction {}) == u8"saturate()");
    CHECK(SerialiseForTest(css::specified::SepiaFunction {}) == u8"sepia()");

    CHECK(SerialiseForTest(css::specified::BlurFunction {{css::specified::Length<NonNegative> {2_css_px}}})
          == u8"blur(2px)");
    CHECK(SerialiseForTest(css::specified::BrightnessFunction {
            {css::specified::NumberOrPercentage<NonNegative> {css::specified::Number<NonNegative> {1.5}}}})
          == u8"brightness(1.5)");
    CHECK(
      SerialiseForTest(css::specified::ContrastFunction {
        {css::specified::NumberOrPercentage<NonNegative> {css::specified::Percentage<NonNegative> {200.0}}}})
      == u8"contrast(200%)");
    CHECK(SerialiseForTest(css::specified::GrayscaleFunction {
            {css::specified::NumberOrPercentage<ClosedUnitRangeClampUpper, ClosedPercentageRangeClampUpper> {
              css::specified::Percentage<ClosedPercentageRangeClampUpper> {50.0}}}})
          == u8"grayscale(50%)");
    CHECK(SerialiseForTest(css::specified::HueRotateFunction {{css::specified::Angle<> {90_css_deg}}})
          == u8"hue-rotate(90deg)");
    CHECK(SerialiseForTest(css::specified::InvertFunction {
            {css::specified::NumberOrPercentage<ClosedUnitRangeClampUpper, ClosedPercentageRangeClampUpper> {
              css::specified::Number<ClosedUnitRangeClampUpper> {1.0}}}})
          == u8"invert(1)");
    CHECK(SerialiseForTest(css::specified::OpacityFunction {
            {css::specified::NumberOrPercentage<ClosedUnitRangeClampUpper, ClosedPercentageRangeClampUpper> {
              css::specified::Percentage<ClosedPercentageRangeClampUpper> {25.0}}}})
          == u8"opacity(25%)");
    CHECK(SerialiseForTest(css::specified::SaturateFunction {
            {css::specified::NumberOrPercentage<NonNegative> {css::specified::Number<NonNegative> {3.0}}}})
          == u8"saturate(3)");
    CHECK(SerialiseForTest(css::specified::SepiaFunction {
            {css::specified::NumberOrPercentage<ClosedUnitRangeClampUpper, ClosedPercentageRangeClampUpper> {
              css::specified::Number<ClosedUnitRangeClampUpper> {0.0}}}})
          == u8"sepia(0)");
  }

  TEST_CASE("Filter(Serialise drop-shadow)", "[CSS][FilterEffects][Filter]")
  {
    CHECK(SerialiseForTest(Shadow()) == u8"drop-shadow(red 1px 2px 3px)");
    CHECK(SerialiseForTest(ShadowOf(L {-1_css_px}, L {0_css_px}, {})) == u8"drop-shadow(-1px 0px)");
    CHECK(SerialiseForTest(ShadowOf(L {1_css_em}, L {2_css_em}, Markable<NL> {NL {0_css_px}}))
          == u8"drop-shadow(1em 2em 0px)");
  }

  TEST_CASE("Filter(Serialise property)", "[CSS][FilterEffects][Filter]")
  {
    CHECK(SerialiseForTest(css::specified::Filter {keywords::None {}}) == u8"none");
    CHECK(SerialiseForTest(UrlReference(u8"#shadow")) == u8"url(\"#shadow\")");
    CHECK(SerialiseForTest(
            Filters({css::specified::BlurFunction {{css::specified::Length<NonNegative> {2_css_px}}}}))
          == u8"blur(2px)");
    CHECK(SerialiseForTest(Filters({Indirect<css::specified::FilterReference> {UrlReference(u8"#a")},
                                    Shadow(), css::specified::SepiaFunction {}}))
          == u8"url(\"#a\") drop-shadow(red 1px 2px 3px) sepia()");
  }

  TEST_CASE("Filter(Equality)", "[CSS][FilterEffects][Filter]")
  {
    CHECK(css::specified::BlurFunction {} == css::specified::BlurFunction {});
    CHECK(css::specified::BlurFunction {}
          != css::specified::BlurFunction {{css::specified::Length<NonNegative> {0_css_px}}});
    CHECK(Shadow() == Shadow());

    auto noColor = Shadow();
    noColor.Parameters = {Markable<css::specified::Color> {}, Shadow().Parameters.Lengths()};
    CHECK(noColor != Shadow());

    CHECK(UrlReference(u8"#a") == UrlReference(u8"#a"));
    CHECK(UrlReference(u8"#a") != UrlReference(u8"#b"));

    // Same parameter, different function.
    CHECK(css::specified::FilterData {css::specified::SepiaFunction {}}
          != css::specified::FilterData {css::specified::GrayscaleFunction {}});
    CHECK(css::specified::FilterData {css::specified::SepiaFunction {}}
          == css::specified::FilterData {css::specified::SepiaFunction {}});

    CHECK(css::specified::Filter {keywords::None {}} == css::specified::Filter {keywords::None {}});
    CHECK(css::specified::Filter {keywords::None {}} != Filters({css::specified::SepiaFunction {}}));
    CHECK(Filters({css::specified::SepiaFunction {}, css::specified::BlurFunction {}})
          != Filters({css::specified::BlurFunction {}, css::specified::SepiaFunction {}}));
  }

  TEST_CASE("Filter(SwitchOn)", "[CSS][FilterEffects][Filter]")
  {
    css::specified::FilterData data {Indirect<css::specified::FilterReference> {UrlReference(u8"#a")}};
    auto isReference = krys::SwitchOn(
      data, [](const Indirect<css::specified::FilterReference> &) { return true; },
      [](const auto &) { return false; });
    CHECK(isReference);
  }

  TEST_CASE("Filter(Dependencies)", "[CSS][FilterEffects][Filter]")
  {
    CHECK(CollectDependencies(css::specified::Filter {keywords::None {}}).Properties.empty());
    CHECK(CollectDependencies(
            Filters({Shadow(), Indirect<css::specified::FilterReference> {UrlReference(u8"#a")}}))
            .Properties.empty());
    CHECK(CollectDependencies(
            Filters({css::specified::SepiaFunction {},
                     css::specified::BlurFunction {{css::specified::Length<NonNegative> {1_css_em}}}}))
            .Properties
          == List<PropertyId> {PropertyId::FontSize});
    CHECK(CollectDependencies(ShadowOf(L {1_css_px}, L {2_css_em}, {})).Properties
          == List<PropertyId> {PropertyId::FontSize});
  }
}

namespace krys::web::css::tests
{
  TEST_CASE("filter: parsing", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard, net::Url(u8"https://example.com/dir/")};

    CHECK(ParseToText<specified::Filter>(u8"none") == "none");
    CHECK(ParseToText<specified::Filter>(u8"blur()") == "blur()");
    CHECK(ParseToText<specified::Filter>(u8"blur(2px)") == "blur(2px)");
    CHECK(ParseToText<specified::Filter>(u8"brightness(50%) contrast(2)") == "brightness(50%) contrast(2)");
    CHECK(ParseToText<specified::Filter>(u8"saturate(300%)") == "saturate(300%)");
    CHECK(ParseToText<specified::Filter>(u8"hue-rotate(0)") == "hue-rotate(0deg)");
    CHECK(ParseToText<specified::Filter>(u8"url(f.svg#a) invert()", context) == "url(\"f.svg#a\") invert()");

    // Values that can't exceed one are clamped.
    CHECK(ParseToText<specified::Filter>(u8"grayscale(2)") == "grayscale(1)");
    CHECK(ParseToText<specified::Filter>(u8"opacity(150%)") == "opacity(100%)");
    CHECK(ParseToText<specified::Filter>(u8"sepia(0.5) invert(1)") == "sepia(0.5) invert(1)");

    CHECK(ParseToText<specified::Filter>(u8"drop-shadow(1px 2px)") == "drop-shadow(1px 2px)");
    CHECK(ParseToText<specified::Filter>(u8"drop-shadow(1px 2px 3px red)") == "drop-shadow(red 1px 2px 3px)");
    CHECK(ParseToText<specified::Filter>(u8"drop-shadow(red 1px 2px)") == "drop-shadow(red 1px 2px)");

    CHECK(ParseToText<specified::Filter>(u8"blur(-1px)") == "<null>");
    CHECK(ParseToText<specified::Filter>(u8"blur(1px 2px)") == "<null>");
    CHECK(ParseToText<specified::Filter>(u8"brightness(-1)") == "<null>");
    CHECK(ParseToText<specified::Filter>(u8"hue-rotate(1)") == "<null>");
    CHECK(ParseToText<specified::Filter>(u8"drop-shadow(1px)") == "<null>");
    CHECK(ParseToText<specified::Filter>(u8"drop-shadow(1px 2px -3px)") == "<null>");
    CHECK(ParseToText<specified::Filter>(u8"drop-shadow(red 1px 2px blue)") == "<null>");
    CHECK(ParseToText<specified::Filter>(u8"blur(1px) none") == "<partial>");
    CHECK(ParseToText<specified::Filter>(u8"apple-invert-lightness()") == "<null>");
  }
}
