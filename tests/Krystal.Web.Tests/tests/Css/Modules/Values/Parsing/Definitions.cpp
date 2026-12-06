#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnglePercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/FlexDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/FrequencyDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/ResolutionDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TimeDefinitions.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    /// @brief Consumes a single `T` from `css`, requiring the whole input to be consumed on success.
    template <typename T>
    Maybe<T> ConsumeAll(utf8_stringview css, ParserMode mode = ParserMode::HTMLStandard,
                        PropertyId property = PropertyId::Invalid, PropertyParserOptions options = {})
    {
      ParserContext context {mode};
      PropertyParserState state {.Context = context, .CurrentProperty = property};
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      auto result = MetaConsumer<T>::Consume(range, state, options);
      if (result)
      {
        CHECK(range.IsAtEnd());
      }
      return result;
    }
  }

  TEST_CASE("ConsumerDefinition(Integer)", "[CSS][Properties][Consumers]")
  {
    auto integer = ConsumeAll<css::specified::Integer<>>(u8"7");
    REQUIRE(integer);
    CHECK(integer->GetRaw()->Value == 7);

    CHECK_FALSE(ConsumeAll<css::specified::Integer<>>(u8"7.5"));
    CHECK_FALSE(ConsumeAll<css::specified::Integer<>>(u8"7px"));
    CHECK_FALSE(ConsumeAll<css::specified::Integer<NonNegative>>(u8"-1"));

    auto calc = ConsumeAll<css::specified::Integer<>>(u8"calc(2 + 3)");
    REQUIRE(calc);
    CHECK(calc->IsCalc());
  }

  TEST_CASE("ConsumerDefinition(Length)", "[CSS][Properties][Consumers]")
  {
    auto length = ConsumeAll<css::specified::Length<>>(u8"5px");
    REQUIRE(length);
    CHECK(length->GetRaw()->Unit == LengthUnit::Px);
    CHECK(length->GetRaw()->Value == 5.0);

    CHECK(ConsumeAll<css::specified::Length<>>(u8"2em").value().GetRaw()->Unit == LengthUnit::Em);
    CHECK_FALSE(ConsumeAll<css::specified::Length<>>(u8"5deg"));
    CHECK_FALSE(ConsumeAll<css::specified::Length<>>(u8"5%"));
    CHECK_FALSE(ConsumeAll<css::specified::Length<NonNegative>>(u8"-5px"));
    CHECK(ConsumeAll<css::specified::Length<>>(u8"calc(1px + 1em)").value().IsCalc());

    // Unitless values: zero (unless disallowed), SVG attributes, and quirky properties in quirks mode.
    CHECK(ConsumeAll<css::specified::Length<>>(u8"0"));
    CHECK_FALSE(ConsumeAll<css::specified::Length<>>(u8"0", ParserMode::HTMLStandard, PropertyId::Invalid,
                                                     {.UnitlessZeroLength = AllowUnitlessZero::No}));
    CHECK_FALSE(ConsumeAll<css::specified::Length<>>(u8"5"));
    CHECK(ConsumeAll<css::specified::Length<>>(u8"5", ParserMode::SVGAttribute).value().GetRaw()->Unit
          == LengthUnit::Px);
    CHECK(ConsumeAll<css::specified::Length<>>(u8"5", ParserMode::HTMLQuirks, PropertyId::FontSize));
    CHECK_FALSE(ConsumeAll<css::specified::Length<>>(u8"5", ParserMode::HTMLQuirks, PropertyId::Invalid));
    CHECK_FALSE(ConsumeAll<css::specified::Length<>>(u8"5", ParserMode::HTMLStandard, PropertyId::FontSize));

    // The quirky em unit is only allowed in UA sheets.
    CHECK_FALSE(ConsumeAll<css::specified::Length<>>(u8"1__qem"));
    CHECK(ConsumeAll<css::specified::Length<>>(u8"1__qem", ParserMode::UASheet).value().GetRaw()->Unit
          == LengthUnit::QuirkyEm);
    CHECK(ConsumeAll<css::specified::Length<>>(u8"1__qem", ParserMode::HTMLStandard, PropertyId::Invalid,
                                               {.OverrideParserMode = ParserMode::UASheet}));
  }

  TEST_CASE("ConsumerDefinition(LengthPercentage)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeAll<css::specified::LengthPercentage<>>(u8"5px").value().GetRaw()->Unit
          == LengthPercentageUnit::Px);

    auto percentage = ConsumeAll<css::specified::LengthPercentage<>>(u8"50%");
    REQUIRE(percentage);
    CHECK(percentage->GetRaw()->Unit == LengthPercentageUnit::Percentage);
    CHECK(percentage->GetRaw()->Value == 50.0);

    CHECK(ConsumeAll<css::specified::LengthPercentage<>>(u8"0").value().GetRaw()->Unit
          == LengthPercentageUnit::Px);
    CHECK(
      ConsumeAll<css::specified::LengthPercentage<>>(u8"5", ParserMode::HTMLQuirks, PropertyId::FontSize));
    CHECK_FALSE(ConsumeAll<css::specified::LengthPercentage<>>(u8"1__qem"));
    CHECK_FALSE(ConsumeAll<css::specified::LengthPercentage<NonNegative>>(u8"-1%"));
    CHECK(ConsumeAll<css::specified::LengthPercentage<>>(u8"calc(50% - 1px)").value().IsCalc());
  }

  TEST_CASE("ConsumerDefinition(AnglePercentage)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeAll<css::specified::AnglePercentage<>>(u8"1turn").value().GetRaw()->Unit
          == AnglePercentageUnit::Turn);
    CHECK(ConsumeAll<css::specified::AnglePercentage<>>(u8"25%").value().GetRaw()->Unit
          == AnglePercentageUnit::Percentage);
    CHECK_FALSE(ConsumeAll<css::specified::AnglePercentage<>>(u8"5px"));

    CHECK(ConsumeAll<css::specified::AnglePercentage<>>(u8"0", ParserMode::HTMLStandard, PropertyId::Invalid,
                                                        {.UnitlessZeroAngle = AllowUnitlessZero::Yes})
            .value()
            .GetRaw()
            ->Unit
          == AnglePercentageUnit::Deg);
    CHECK_FALSE(ConsumeAll<css::specified::AnglePercentage<>>(u8"0"));
  }

  TEST_CASE("ConsumerDefinition(Time)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeAll<css::specified::Time<>>(u8"2s").value().GetRaw()->Unit == TimeUnit::S);
    CHECK(ConsumeAll<css::specified::Time<>>(u8"200ms").value().GetRaw()->Unit == TimeUnit::Ms);
    CHECK_FALSE(ConsumeAll<css::specified::Time<>>(u8"0"));
    CHECK_FALSE(ConsumeAll<css::specified::Time<NonNegative>>(u8"-1s"));
    CHECK(ConsumeAll<css::specified::Time<>>(u8"calc(1s + 5ms)").value().IsCalc());
  }

  TEST_CASE("ConsumerDefinition(Resolution)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeAll<css::specified::Resolution<>>(u8"2dppx").value().GetRaw()->Unit == ResolutionUnit::Dppx);
    CHECK(ConsumeAll<css::specified::Resolution<>>(u8"96dpi").value().GetRaw()->Unit == ResolutionUnit::Dpi);
    CHECK(ConsumeAll<css::specified::Resolution<>>(u8"1x").value().GetRaw()->Unit == ResolutionUnit::X);
    CHECK_FALSE(ConsumeAll<css::specified::Resolution<>>(u8"1"));
  }

  TEST_CASE("ConsumerDefinition(Flex)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeAll<css::specified::Flex<>>(u8"1fr").value().GetRaw()->Value == 1.0);
    CHECK_FALSE(ConsumeAll<css::specified::Flex<NonNegative>>(u8"-1fr"));
    CHECK_FALSE(ConsumeAll<css::specified::Flex<>>(u8"1px"));
  }

  TEST_CASE("ConsumerDefinition(Frequency)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeAll<css::specified::Frequency<>>(u8"440hz").value().GetRaw()->Unit == FrequencyUnit::Hz);
    CHECK(ConsumeAll<css::specified::Frequency<>>(u8"1khz").value().GetRaw()->Unit == FrequencyUnit::Khz);
    CHECK_FALSE(ConsumeAll<css::specified::Frequency<>>(u8"1s"));
  }
}
