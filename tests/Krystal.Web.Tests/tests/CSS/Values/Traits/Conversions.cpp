#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversionWithoutElement.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Computed/Ratio.hpp"
#include "Krystal.Web/CSS/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Url.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToSpecified.hpp"

namespace krys::web::css::tests
{
  struct ConversionTestSize : css::computed::LengthPercentageOrKeyword<css::NonNegative, css::keywords::Auto,
                                                                       css::keywords::MinContent>
  {
    using Base::Base;
  };
}

namespace krys::web::css
{
  template <>
  struct traits::Shape<css::tests::ConversionTestSize> : traits::VariantShape
  {
  };
}

namespace krys::web::css::tests
{
  using css::KeywordId;
  using css::PropertyId;
  using css::UnitType;
  using namespace css::literals;

  TEST_CASE("Css conversions: member by member", "[Css][Conversions]")
  {
    using css::ToComputed;
    using SpecifiedNumber = css::specified::Number<>;
    using ComputedNumber = css::computed::Number<>;
    constexpr css::NoConversionDataRequiredTag context {};

    auto size = ToComputed<css::SpaceSeparated<css::WidthAndHeight<ComputedNumber>>>(
      css::SpaceSeparated<css::WidthAndHeight<SpecifiedNumber>> {SpecifiedNumber {1}, SpecifiedNumber {2}},
      context);
    CHECK(size->Width() == ComputedNumber {1});
    CHECK(size->Height() == ComputedNumber {2});

    CHECK(ToComputed<Maybe<ComputedNumber>>(Maybe<SpecifiedNumber> {SpecifiedNumber {3}}, context)
          == ComputedNumber {3});
    CHECK_FALSE(ToComputed<Maybe<ComputedNumber>>(Maybe<SpecifiedNumber> {}, context));

    // Alternatives convert to the ones in the same place.
    using Specified = Variant<SpecifiedNumber, css::keywords::Auto>;
    using Computed = Variant<ComputedNumber, css::keywords::Auto>;
    CHECK(ToComputed<Computed>(Specified {css::keywords::Auto {}}, context)
          == Computed {css::keywords::Auto {}});
    CHECK(ToComputed<Computed>(Specified {SpecifiedNumber {4}}, context) == Computed {ComputedNumber {4}});

    css::CommaSeparated<SmallList<SpecifiedNumber, 0>> specifiedList {SpecifiedNumber {1},
                                                                      SpecifiedNumber {2}};
    auto list = ToComputed<css::CommaSeparated<SmallList<ComputedNumber, 0>>>(specifiedList, context);
    REQUIRE(list.size() == 2);
    CHECK(list[1] == ComputedNumber {2});

    // Types that are the same either way don't convert.
    CHECK(ToComputed<css::keywords::Auto>(css::keywords::Auto {}, context) == css::keywords::Auto {});

    // And back.
    auto style = ComputedStyle::Create();
    auto specified = css::ToSpecified<css::SpaceSeparated<css::WidthAndHeight<SpecifiedNumber>>>(size, style);
    CHECK(specified->Width() == SpecifiedNumber {1});
    CHECK(specified->Height() == SpecifiedNumber {2});
  }

  TEST_CASE_METHOD(BuilderFixture, "Css conversions: keywords", "[Css][Conversions]")
  {
    SECTION("Enums convert from their keyword")
    {
      CHECK(Convert<css::computed::Visibility, PropertyId::Visibility>(u8"hidden")
            == css::computed::Visibility::Hidden);
      CHECK(Convert<css::computed::BorderStyle, PropertyId::BorderTopStyle>(u8"dashed")
            == css::computed::BorderStyle::Dashed);
      CHECK(Convert<css::computed::Display, PropertyId::Display>(u8"inline-block")
            == css::computed::Display::InlineBlock);
    }

    SECTION("Creation and serialisation, with and without a value representation")
    {
      CHECK(Serialised(css::computed::Visibility::Collapse) == "collapse");
      CHECK(Serialised(css::computed::BorderStyle::Groove) == "groove");
      CHECK(Serialised(css::computed::Appearance::MenulistButton) == "menulist-button");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Css conversions: numbers", "[Css][Conversions]")
  {
    SECTION("Integers")
    {
      CHECK(Convert<css::computed::Integer<>, PropertyId::Order>(u8"7").Value == 7);
      CHECK(Convert<css::computed::Integer<>, PropertyId::Order>(u8"-2").Value == -2);
      CHECK(Convert<css::computed::Integer<>, PropertyId::Order>(u8"calc(2 * 3)").Value == 6);
    }

    SECTION("Numbers, clamped to their range")
    {
      CHECK(Convert<css::computed::Number<>, PropertyId::ShapeImageThreshold>(u8"1.5").Value == 1.5);
      CHECK(Convert<css::computed::Number<css::ClosedUnitRangeClampBoth>, PropertyId::ShapeImageThreshold>(
              u8"1.5")
              .Value
            == 1);
    }

    SECTION("Lengths resolve against the style's font")
    {
      CHECK(Convert<css::computed::Length<>, PropertyId::OutlineOffset>(u8"2em").UnresolvedValue() == 32);
      CHECK(Convert<css::computed::Length<>, PropertyId::OutlineOffset>(u8"1in").UnresolvedValue() == 96);
    }

    SECTION("Viewport units mark the style")
    {
      CHECK_FALSE(Style.UsesViewportUnits());
      std::ignore = Convert<css::computed::Length<>, PropertyId::OutlineOffset>(u8"10vw");
      CHECK(Style.UsesViewportUnits());
    }

    SECTION("Times")
    {
      CHECK(
        css::ToComputed<css::computed::Time<>>(css::specified::Time<> {css::TimeUnit::Ms, 500.0}, *Context)
          .Value
        == 0.5);
    }

    SECTION("Creation")
    {
      CHECK(Serialised(css::computed::Length<> {32}) == "32px");
      CHECK(Serialised(css::computed::Number<> {1.5}) == "1.5");
      CHECK(Serialised(css::computed::Percentage<> {20}) == "20%");
      CHECK(Serialised(css::computed::Ratio {16, 9}) == "16 / 9");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Css conversions: length wrappers", "[Css][Conversions]")
  {
    using css::computed::PreferredSize;

    auto convert = [&](utf8_stringview text)
    {
      ResetContext();
      return Convert<PreferredSize, PropertyId::Width>(text);
    };

    SECTION("Keywords")
    {
      CHECK(convert(u8"auto").HoldsAlternative<css::keywords::Auto>());
      CHECK(convert(u8"min-content").HoldsAlternative<css::keywords::MinContent>());
      CHECK_FALSE(IsInvalid());
    }

    SECTION("Lengths, percentages and calc")
    {
      auto fixed = convert(u8"2em");
      REQUIRE(fixed.IsFixed());
      CHECK(fixed.TryFixed().value().UnresolvedValue() == 32);
      CHECK(convert(u8"50%").IsPercent());
      CHECK(convert(u8"calc(50% - 10px)").IsCalculated());
    }

    SECTION("Conversion without an element")
    {
      using LengthPercentage = css::specified::LengthPercentage<>;
      auto convertLiteral = [](css::LengthPercentageUnit unit, double value)
      {
        return ConvertToComputedWithoutElement<ConversionTestSize>(
          LengthPercentage {LengthPercentage::Literal {unit, value}});
      };
      auto px = convertLiteral(css::LengthPercentageUnit::Px, 10);
      REQUIRE(px);
      CHECK(px->TryFixed()->UnresolvedValue() == 10);
      CHECK(convertLiteral(css::LengthPercentageUnit::Percentage, 50).value().IsPercent());
      CHECK_FALSE(convertLiteral(css::LengthPercentageUnit::Em, 2));
    }
  }
}
