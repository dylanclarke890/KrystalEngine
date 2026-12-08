#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Values/Computed/Calc/TreeEvaluation.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesCalc.hpp"
#include "Krystal.Web/Css/Values/Internals/NoConversionDataRequiredTag.hpp"
#include "Krystal.Web/Css/Values/Internals/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/AllowedSymbols.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Value.hpp"

namespace krys::web::style::tests
{
  using namespace css::literals;

  namespace
  {
    constexpr css::NoConversionDataRequiredTag Token {};

    /// @brief Parses `text` as a calc value of `category`.
    template <typename CalcType>
    CalcType ParseCalc(utf8_stringview text, css::Category category)
    {
      css::InputStream input {text};
      css::Tokenizer tokenizer {input};
      REQUIRE(tokenizer.PumpTokenizer());

      css::ParserContext context {css::ParserMode::HTMLStandard};
      css::PropertyParserState state {.Context = context};
      auto tokens = tokenizer.Tokens();
      auto value = css::specified::calc::Value::Parse(tokens, state, category, css::All,
                                                      css::AllowedSymbols {}, css::PropertyParserOptions {});
      REQUIRE(value);
      return CalcType {*value};
    }

    double EvaluateChild(css::computed::calc::Child &&child, double percentResolutionLength = 0)
    {
      return css::computed::calc::Evaluate(css::computed::calc::Tree {.Root = krys::move(child)},
                                           percentResolutionLength, ZoomFactor {1.0f, 1.0f});
    }
  }

  TEST_CASE("Style conversions: raw canonicalization", "[Style][NumericTypesConversions]")
  {
    CHECK(css::ConvertToComputed<css::computed::Integer<>>(css::IntegerRaw<> {2.996}, Token)
          == css::computed::Integer<> {3});
    CHECK(css::ConvertToComputed<css::computed::Number<>>(css::NumberRaw<> {2.5}, Token)
          == css::computed::Number<> {2.5});
    CHECK(css::ConvertToComputed<css::computed::Percentage<>>(css::PercentageRaw<> {50}, Token)
          == css::computed::Percentage<> {50});
    CHECK(css::ConvertToComputed<css::computed::Angle<>>(css::AngleRaw<> {css::AngleUnit::Turn, 0.5}, Token)
          == css::computed::Angle<> {180});
    CHECK(css::ConvertToComputed<css::computed::Time<>>(css::TimeRaw<> {css::TimeUnit::Ms, 1'500}, Token)
          == css::computed::Time<> {1.5});
    CHECK(css::ConvertToComputed<css::computed::Frequency<>>(css::FrequencyRaw<> {css::FrequencyUnit::Khz, 2},
                                                             Token)
          == css::computed::Frequency<> {2'000});
    CHECK(css::ConvertToComputed<css::computed::Resolution<>>(
            css::ResolutionRaw<> {css::ResolutionUnit::Dpi, 192}, Token)
          == css::computed::Resolution<> {2});
    CHECK(css::ConvertToComputed<css::computed::Flex<>>(css::FlexRaw<> {2}, Token)
          == css::computed::Flex<> {2});
    CHECK(css::ConvertToComputed<css::computed::Length<>>(css::LengthRaw<> {css::LengthUnit::In, 1}, Token)
          == css::computed::Length<> {96.0f});
    CHECK(css::ConvertToComputed<css::computed::Length<>>(css::LengthRaw<> {css::LengthUnit::Px, 1e20}, Token)
          == css::computed::Length<> {style::MaxValueForCssLength});
    CHECK(
      css::ConvertToComputed<css::computed::Length<>>(css::LengthRaw<> {css::LengthUnit::Px, -1e20}, Token)
      == css::computed::Length<> {style::MinValueForCssLength});

    const css::ToLengthConversionData conversionData;
    CHECK(css::ConvertToComputed<css::computed::Length<>>(css::LengthRaw<> {css::LengthUnit::Cm, 2.54},
                                                          conversionData)
            .UnresolvedValue()
          == 96.0f);
    CHECK(css::ConvertToComputed<css::computed::Number<>>(css::NumberRaw<> {2.5}, conversionData)
          == css::computed::Number<> {2.5});

    auto lengthPercentage = css::ConvertToComputed<css::computed::LengthPercentage<>>(
      css::LengthPercentageRaw<> {css::LengthUnit::Px, 4}, Token);
    CHECK(lengthPercentage.HoldsAlternative<css::computed::Length<>>());
    auto percentage = css::ConvertToComputed<css::computed::LengthPercentage<>>(
      css::LengthPercentageRaw<> {css::PercentageUnit::Percentage, 25}, conversionData);
    CHECK(percentage.HoldsAlternative<css::computed::Percentage<css::All, float>>());
    auto angle = css::ConvertToComputed<css::computed::AnglePercentage<>>(
      css::AnglePercentageRaw<> {css::AngleUnit::Rad, 0}, Token);
    CHECK(angle.HoldsAlternative<css::computed::Angle<css::All, float>>());
  }

  TEST_CASE("Style conversions: specified to computed", "[Style][NumericTypesConversions]")
  {
    CHECK(css::ConvertToComputed(css::specified::Number<> {2.5}, Token) == css::computed::Number<> {2.5});
    CHECK(css::ConvertToComputed(css::specified::Length<> {1_css_in}, Token)
          == css::computed::Length<> {96.0f});
    CHECK(css::ConvertToComputed(css::specified::Angle<> {0.5_css_turn}, css::NoConversionDataRequiredTag {})
          == css::computed::Angle<> {180});

    auto length =
      css::ConvertToComputed(css::specified::LengthPercentage<> {4_css_px}, css::ToLengthConversionData {});
    CHECK(length == css::computed::LengthPercentage<> {css::computed::Length<> {4.0f}});

    auto resolved = css::ConvertToComputed(
      css::specified::NumberOrPercentageResolvedToNumber<> {css::specified::Percentage<> {50}}, Token);
    CHECK(resolved == 0.5);
  }

  TEST_CASE("Style conversions: calc to computed", "[Style][NumericTypesConversions]")
  {
    using CSSCalc = css::specified::LengthPercentage<>::Calc;

    // Calc that simplifies to a length becomes a length.
    auto length = css::ConvertToComputed<css::computed::LengthPercentage<>>(
      ParseCalc<CSSCalc>(u8"calc(10px + 5px)", css::Category::LengthPercentage), Token);
    REQUIRE(length.HoldsAlternative<css::computed::Length<>>());
    CHECK(get<css::computed::Length<>>(length).UnresolvedValue() == 15.0f);

    // A lone percentage becomes a percentage.
    auto percentage = css::ConvertToComputed<css::computed::LengthPercentage<>>(
      ParseCalc<CSSCalc>(u8"calc(25% * 2)", css::Category::LengthPercentage), Token);
    REQUIRE(percentage.HoldsAlternative<css::computed::Percentage<css::All, float>>());
    CHECK(get<css::computed::Percentage<css::All, float>>(percentage).Value == 50.0f);

    // Mixed lengths and percentages stay calc. Building the Style calc for a length needs conversion data.
    auto mixed = css::ConvertToComputed<css::computed::LengthPercentage<>>(
      ParseCalc<CSSCalc>(u8"calc(10px + 50%)", css::Category::LengthPercentage),
      css::ToLengthConversionData {});
    REQUIRE(mixed.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
    CHECK(EvaluateChild(CopyCalculation(mixed), 100) == 60.0);

    // Non-composite calc evaluates directly.
    auto number = css::ConvertToComputed(css::specified::Number<> {ParseCalc<css::specified::Number<>::Calc>(
                                           u8"calc(1 + 2)", css::Category::Number)},
                                         Token);
    CHECK(number == css::computed::Number<> {3});
  }

  TEST_CASE("Style CopyCalculation", "[Style][NumericTypesCalc]")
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
