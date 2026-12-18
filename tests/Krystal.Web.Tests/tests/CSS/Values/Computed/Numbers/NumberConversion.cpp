#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/CSS/Syntax/InputStream.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Syntax/Tokenizer.hpp"
#include "Krystal.Web/CSS/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberCalc.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsingOptions.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/SymbolTable.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/CSS/Values/Traits/NoConversionDataRequiredTag.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToLengthConversionData.hpp"

namespace krys::web::css::tests
{
  using namespace css::literals;

  namespace
  {
    constexpr css::NoConversionDataRequiredTag Token {};

    /// @brief Parses `text` as a calc value of `kind`.
    template <typename CalcType>
    CalcType ParseCalc(utf8_stringview text, css::NumericKind kind)
    {
      css::InputStream input {text};
      css::Tokenizer tokenizer {input};
      REQUIRE(tokenizer.PumpTokenizer());

      css::ParserContext context {css::ParserMode::HTMLStandard};
      css::PropertyParserState state {.Context = context};
      auto tokens = tokenizer.Tokens();
      auto value = css::specified::calc::Value::Parse(tokens, state, kind, css::All, css::AllowedSymbols {},
                                                      css::NumberParsingOptions {});
      REQUIRE(value);
      return CalcType {*value};
    }

    double EvaluateChild(css::computed::calc::Child &&child, double percentResolutionLength = 0)
    {
      return css::computed::calc::Evaluate(css::computed::calc::Tree {.Root = krys::move(child)},
                                           percentResolutionLength, ZoomFactor {1.0f, 1.0f});
    }
  }

  TEST_CASE("Style conversions: integers", "[Style][NumberConversion]")
  {
    auto compute = []<typename T = int32>(double value, T = {})
    {
      return css::ToComputed<css::computed::Integer<css::All, T>>(css::IntegerLiteral<> {value}, Token).Value;
    };

    SECTION("Halves round up")
    {
      CHECK(compute(2.5) == 3);
      CHECK(compute(-2.5) == -2);
      CHECK(compute(-2.6) == -3);
    }

    SECTION("What doesn't fit becomes the nearest that does")
    {
      CHECK(compute(2'147'483'647) == 2'147'483'647);
      CHECK(compute(99'999'999'999) == 2'147'483'647);
      CHECK(compute(-2'147'483'648.0) == Limits<int32>::min());
      CHECK(compute(-99'999'999'999) == Limits<int32>::min());
      CHECK(compute(100'000, int16 {}) == 32'767);
    }
  }

  TEST_CASE("Style conversions: literal canonicalization", "[Style][NumberConversion]")
  {
    CHECK(css::ToComputed<css::computed::Integer<>>(css::IntegerLiteral<> {2.996}, Token)
          == css::computed::Integer<> {3});
    CHECK(css::ToComputed<css::computed::Number<>>(css::NumberLiteral<> {2.5}, Token)
          == css::computed::Number<> {2.5});
    CHECK(css::ToComputed<css::computed::Percentage<>>(css::PercentageLiteral<> {50}, Token)
          == css::computed::Percentage<> {50});
    CHECK(css::ToComputed<css::computed::Angle<>>(css::AngleLiteral<> {css::AngleUnit::Turn, 0.5}, Token)
          == css::computed::Angle<> {180});
    CHECK(css::ToComputed<css::computed::Time<>>(css::TimeLiteral<> {css::TimeUnit::Ms, 1'500}, Token)
          == css::computed::Time<> {1.5});
    CHECK(
      css::ToComputed<css::computed::Frequency<>>(css::FrequencyLiteral<> {css::FrequencyUnit::Khz, 2}, Token)
      == css::computed::Frequency<> {2'000});
    CHECK(css::ToComputed<css::computed::Resolution<>>(
            css::ResolutionLiteral<> {css::ResolutionUnit::Dpi, 192}, Token)
          == css::computed::Resolution<> {2});
    CHECK(css::ToComputed<css::computed::Flex<>>(css::FlexLiteral<> {2}, Token) == css::computed::Flex<> {2});
    CHECK(css::ToComputed<css::computed::Length<>>(css::LengthLiteral<> {css::LengthUnit::In, 1}, Token)
          == css::computed::Length<> {96.0f});
    CHECK(css::ToComputed<css::computed::Length<>>(css::LengthLiteral<> {css::LengthUnit::Px, 1e20}, Token)
          == css::computed::Length<> {css::MaxValueForCssLength});
    CHECK(css::ToComputed<css::computed::Length<>>(css::LengthLiteral<> {css::LengthUnit::Px, -1e20}, Token)
          == css::computed::Length<> {css::MinValueForCssLength});

    const css::ToLengthConversionData conversionData;
    CHECK(css::ToComputed<css::computed::Length<>>(css::LengthLiteral<> {css::LengthUnit::Cm, 2.54},
                                                   conversionData)
            .UnresolvedValue()
          == 96.0f);
    CHECK(css::ToComputed<css::computed::Number<>>(css::NumberLiteral<> {2.5}, conversionData)
          == css::computed::Number<> {2.5});

    auto lengthPercentage = css::ToComputed<css::computed::LengthPercentage<>>(
      css::LengthPercentageLiteral<> {css::LengthUnit::Px, 4}, Token);
    CHECK(lengthPercentage.HoldsAlternative<css::computed::Length<>>());
    auto percentage = css::ToComputed<css::computed::LengthPercentage<>>(
      css::LengthPercentageLiteral<> {css::PercentageUnit::Percentage, 25}, conversionData);
    CHECK(percentage.HoldsAlternative<css::computed::Percentage<css::All, float>>());
    auto angle = css::ToComputed<css::computed::AnglePercentage<>>(
      css::AnglePercentageLiteral<> {css::AngleUnit::Rad, 0}, Token);
    CHECK(angle.HoldsAlternative<css::computed::Angle<css::All, float>>());
  }

  TEST_CASE("Style conversions: specified to computed", "[Style][NumberConversion]")
  {
    CHECK(css::ToComputed(css::specified::Number<> {2.5}, Token) == css::computed::Number<> {2.5});
    CHECK(css::ToComputed(css::specified::Length<> {1_css_in}, Token) == css::computed::Length<> {96.0f});
    CHECK(css::ToComputed(css::specified::Angle<> {0.5_css_turn}, css::NoConversionDataRequiredTag {})
          == css::computed::Angle<> {180});

    auto length =
      css::ToComputed(css::specified::LengthPercentage<> {4_css_px}, css::ToLengthConversionData {});
    CHECK(length == css::computed::LengthPercentage<> {css::computed::Length<> {4.0f}});

    auto resolved =
      css::ToComputed(css::specified::NumberOrPercentage<> {css::specified::Percentage<> {50}}, Token);
    CHECK(resolved == 0.5);
  }

  TEST_CASE("Style conversions: calc to computed", "[Style][NumberConversion]")
  {
    using CSSCalc = css::specified::LengthPercentage<>::Calc;

    // Calc that simplifies to a length becomes a length.
    auto length = css::ToComputed<css::computed::LengthPercentage<>>(
      ParseCalc<CSSCalc>(u8"calc(10px + 5px)", css::NumericKind::LengthPercentage), Token);
    REQUIRE(length.HoldsAlternative<css::computed::Length<>>());
    CHECK(get<css::computed::Length<>>(length).UnresolvedValue() == 15.0f);

    // A lone percentage becomes a percentage.
    auto percentage = css::ToComputed<css::computed::LengthPercentage<>>(
      ParseCalc<CSSCalc>(u8"calc(25% * 2)", css::NumericKind::LengthPercentage), Token);
    REQUIRE(percentage.HoldsAlternative<css::computed::Percentage<css::All, float>>());
    CHECK(get<css::computed::Percentage<css::All, float>>(percentage).Value == 50.0f);

    // Mixed lengths and percentages stay calc. Building the Style calc for a length needs conversion data.
    auto mixed = css::ToComputed<css::computed::LengthPercentage<>>(
      ParseCalc<CSSCalc>(u8"calc(10px + 50%)", css::NumericKind::LengthPercentage),
      css::ToLengthConversionData {});
    REQUIRE(mixed.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
    CHECK(EvaluateChild(CopyCalculation(mixed), 100) == 60.0);

    // Non-composite calc evaluates directly.
    auto number = css::ToComputed(css::specified::Number<> {ParseCalc<css::specified::Number<>::Calc>(
                                    u8"calc(1 + 2)", css::NumericKind::Number)},
                                  Token);
    CHECK(number == css::computed::Number<> {3});
  }

  TEST_CASE("Style CopyCalculation", "[Style][NumberCalc]")
  {
    CHECK(EvaluateChild(CopyCalculation(css::computed::Number<> {2.5})) == 2.5);
    CHECK(EvaluateChild(CopyCalculation(css::computed::Percentage<> {50}), 200) == 100.0);
    CHECK(EvaluateChild(CopyCalculation(css::computed::Length<> {12.0f})) == 12.0);
    CHECK(EvaluateChild(CopyCalculation(css::computed::Angle<> {90})) == 90.0);
    CHECK(EvaluateChild(CopyCalculation(css::computed::LengthPercentage<> {
                          css::computed::Percentage<css::All, float> {25.0f}}),
                        40)
          == 10.0);
    CHECK(EvaluateChild(CopyCalculation(css::computed::LengthPercentage<> {css::computed::Length<> {7.0f}}))
          == 7.0);
  }
}
