#include "Krystal.Web/Css/Modules/TypedOM/CSSNumericValue.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/TypedOMTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSKeywordValue.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSNumericFactory.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSUnitValue.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/Numeric/CSSMathClamp.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/Numeric/CSSMathInvert.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/Numeric/CSSMathMax.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/Numeric/CSSMathMin.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/Numeric/CSSMathNegate.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/Numeric/CSSMathProduct.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/Numeric/CSSMathSum.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using Factory = CSSNumericFactory;

    /// @brief The value as a numeric value, whose `Equals` overloads are public.
    KRYS_NODISCARD Ref<CSSNumericValue> Numeric(Ref<CSSUnitValue> value)
    {
      return value;
    }

    KRYS_NODISCARD CSSNumberish N(Ref<CSSUnitValue> value)
    {
      return krys::move(value);
    }

    KRYS_NODISCARD CSSNumberish N(Ref<CSSNumericValue> value)
    {
      return krys::move(value);
    }

    template <typename T>
    KRYS_NODISCARD ExceptionCode NumericError(ExceptionOr<T> result)
    {
      REQUIRE(result.HasException());
      return result.ReleaseException().Code();
    }
  }

  TEST_CASE("CSSUnitValue: units, serialisation and conversion", "[CSS][TypedOM]")
  {
    auto px = RequireValue(CSSUnitValue::Create(1.5, u8"px"));
    CHECK(px->Value() == 1.5);
    CHECK(ToNarrow(px->Unit()) == "px");
    CHECK(StyleValueText(*px) == "1.5px");
    CHECK(px->Type().Length == 1);
    CHECK(px->Type().Matches<CSSNumericBaseType::Length>());

    // `number` and `percent` name the unitless units.
    CHECK(StyleValueText(*RequireValue(CSSUnitValue::Create(2, u8"number"))) == "2");
    auto percent = RequireValue(CSSUnitValue::Create(50, u8"percent"));
    CHECK(ToNarrow(percent->Unit()) == "percent");
    CHECK(StyleValueText(*percent) == "50%");
    CHECK(percent->Type().Percent == 1);
    CHECK(Factory::Number(3)->Type().MatchesNumber());
    // Container units are lengths like the others.
    CHECK(Factory::Cqw(1)->Type().Length == 1);

    CHECK(NumericError(CSSUnitValue::Create(1, u8"lemon")) == ExceptionCode::TypeError);
    CHECK(CSSUnitValue::ParseUnit(u8"lemon") == UnitType::Unknown);

    // Conversion within a category, and not across categories.
    auto inches = RequireValue(Factory::In(1)->To(u8"px"));
    CHECK(inches->Value() == Catch::Approx(96));
    CHECK(ToNarrow(inches->Unit()) == "px");
    CHECK(RequireValue(Factory::S(1.5)->To(u8"ms"))->Value() == Catch::Approx(1'500));
    CHECK(NumericError(Factory::Px(1)->To(u8"deg")) == ExceptionCode::TypeError);
    CHECK(NumericError(Factory::Px(1)->To(u8"lemon")) == ExceptionCode::SyntaxError);
    CHECK_FALSE(Factory::Em(1)->ConvertTo(UnitType::px));
    // Relative lengths have no fixed ratio, even to each other.
    CHECK_FALSE(Factory::Em(1)->ConvertTo(UnitType::rem));
    auto ems = Factory::Em(2)->ConvertTo(UnitType::em);
    REQUIRE(ems);
    CHECK(ems->Value() == 2);

    CHECK(Numeric(Factory::Px(1))->Equals(*Factory::Px(1)));
    CHECK_FALSE(Numeric(Factory::Px(1))->Equals(*Factory::Px(2)));
    CHECK_FALSE(Numeric(Factory::Px(96))->Equals(*Factory::In(1)));

    // As a property's value, where one out of the property's range is put in a calc().
    auto textFor = [](const CSSStyleValue &value, css::PropertyId property)
    {
      auto declaration = value.ToDeclaration(property);
      return declaration ? CssText(*declaration) : "<null>";
    };
    CHECK(textFor(*Factory::Px(1), css::PropertyId::Width) == "1px");
    CHECK(textFor(*Factory::Px(-1), css::PropertyId::Width) == "calc(-1px)");
    CHECK(textFor(*Factory::Px(-1), css::PropertyId::MarginTop) == "-1px");
    CHECK(textFor(*Factory::Number(1'001), css::PropertyId::FontWeight) == "calc(1001)");
    CHECK(textFor(*Factory::Deg(1), css::PropertyId::Width) == "<null>");
    // A number isn't a length, even 0.
    CHECK(textFor(*Factory::Number(0), css::PropertyId::Width) == "<null>");
    // It isn't rounded, as its text is.
    auto precise = Factory::Px(1.23456789)->ToDeclaration(css::PropertyId::Width);
    REQUIRE(precise);
    CHECK(precise->Number()->Value == 1.23456789);
  }

  TEST_CASE("CSSNumericValue: arithmetic", "[CSS][TypedOM]")
  {
    SECTION("values of the same unit combine")
    {
      auto sum = RequireValue(Factory::Px(1)->Add({N(Factory::Px(2)), N(Factory::Px(3))}));
      REQUIRE(Is<CSSUnitValue>(*sum));
      CHECK(StyleValueText(*sum) == "6px");
      CHECK(StyleValueText(*RequireValue(Factory::Px(5)->Sub({N(Factory::Px(2))}))) == "3px");
      CHECK(StyleValueText(*RequireValue(Factory::Px(5)->Mul({2.0, 3.0}))) == "30px");
      CHECK(StyleValueText(*RequireValue(Factory::Px(6)->Div({2.0}))) == "3px");
      CHECK(StyleValueText(*RequireValue(Factory::Px(6)->Min({N(Factory::Px(2)), N(Factory::Px(4))})))
            == "2px");
      CHECK(StyleValueText(*RequireValue(Factory::Px(6)->Max({N(Factory::Px(2)), N(Factory::Px(9))})))
            == "9px");
    }

    SECTION("values of different units make math values")
    {
      auto sum = RequireValue(Factory::Px(1)->Add({N(Factory::Em(2))}));
      REQUIRE(Is<CSSMathSum>(*sum));
      CHECK(StyleValueText(*sum) == "calc(1px + 2em)");
      CHECK(Downcast<CSSMathSum>(*sum).Values().Length() == 2);
      // Adding to a sum extends it.
      CHECK(StyleValueText(*RequireValue(sum->Add({N(Factory::Vw(3))}))) == "calc(1px + 2em + 3vw)");
      // Subtracting a unit value negates its number; subtracting a math value negates it.
      CHECK(StyleValueText(*RequireValue(Factory::Px(1)->Sub({N(Factory::Em(2))}))) == "calc(1px + -2em)");
      auto difference =
        RequireValue(Factory::Px(1)->Sub({N(RequireValue(Factory::Em(2)->Add({N(Factory::Vw(3))})))}));
      CHECK(StyleValueText(*difference) == "calc(1px - (2em + 3vw))");

      auto product = RequireValue(Factory::Px(2)->Mul({N(Factory::Px(3))}));
      REQUIRE(Is<CSSMathProduct>(*product));
      CHECK(StyleValueText(*product) == "calc(2px * 3px)");
      CHECK(product->Type().Length == 2);
      CHECK(StyleValueText(*RequireValue(Factory::Px(1)->Div({N(Factory::Em(2))}))) == "calc(1px / 2em)");

      CHECK(StyleValueText(*RequireValue(Factory::Px(1)->Min({N(Factory::Em(2))}))) == "min(1px, 2em)");
      CHECK(StyleValueText(*RequireValue(Factory::Px(1)->Max({N(Factory::Em(2)), N(Factory::Vw(3))})))
            == "max(1px, 2em, 3vw)");
    }

    SECTION("incompatible types and division by zero are errors")
    {
      CHECK(NumericError(Factory::Px(1)->Add({N(Factory::S(1))})) == ExceptionCode::TypeError);
      CHECK(NumericError(Factory::Px(1)->Div({0.0})) == ExceptionCode::RangeError);
      CHECK(NumericError(Factory::Px(1)->Min({N(Factory::Deg(1))})) == ExceptionCode::TypeError);
    }

    SECTION("a percentage added to a length takes a percent hint")
    {
      auto sum = RequireValue(Factory::Px(1)->Add({N(Factory::Percent(10))}));
      CHECK(sum->Type().Length == 1);
      CHECK(sum->Type().PercentHint == CSSNumericBaseType::Length);
      // So it no longer matches <length> alone.
      CHECK_FALSE(sum->Type().Matches<CSSNumericBaseType::Length>());
    }

    SECTION("equality")
    {
      auto a = RequireValue(Factory::Px(1)->Add({N(Factory::Em(2))}));
      auto b = RequireValue(Factory::Px(1)->Add({N(Factory::Em(2))}));
      auto c = RequireValue(Factory::Px(1)->Add({N(Factory::Em(3))}));
      CHECK(a->Equals(*b));
      CHECK_FALSE(a->Equals(*c));
      CHECK((Numeric(Factory::Px(1))->Equals(List<CSSNumberish> {N(Factory::Px(1)), N(Factory::Px(1))})));
      CHECK_FALSE(
        (Numeric(Factory::Px(1))->Equals(List<CSSNumberish> {N(Factory::Px(1)), N(Factory::Em(1))})));
    }
  }

  TEST_CASE("CSSMathValue: negation, inversion and clamping", "[CSS][TypedOM]")
  {
    auto negate = CSSMathNegate::Create(N(Factory::Px(1)));
    CHECK(StyleValueText(*negate) == "calc(-1px)");
    CHECK(static_cast<const CSSMathValue &>(*negate).GetOperator() == CSSMathOperator::Negate);
    CHECK(negate->Type().Length == 1);

    auto invert = CSSMathInvert::Create(N(Factory::Px(2)));
    CHECK(StyleValueText(*invert) == "calc(1 / 2px)");
    CHECK(invert->Type().Length == -1);

    auto clamp = RequireValue(CSSMathClamp::Create(N(Factory::Px(1)), N(Factory::Em(2)), N(Factory::Px(3))));
    CHECK(StyleValueText(*clamp) == "clamp(1px, 2em, 3px)");
    CHECK(NumericError(CSSMathClamp::Create(N(Factory::Px(1)), N(Factory::S(2)), N(Factory::Px(3))))
          == ExceptionCode::TypeError);

    // Of the same unit, a clamp resolves to its sum value.
    auto resolved =
      RequireValue(CSSMathClamp::Create(N(Factory::Px(1)), N(Factory::Px(5)), N(Factory::Px(3))));
    CHECK(StyleValueText(*RequireValue(resolved->To(UnitType::px))) == "3px");

    CHECK(NumericError(CSSMathSum::Create(List<Ref<CSSNumericValue>> {})) == ExceptionCode::SyntaxError);

    // As CSS values: calc() expressions, serialised as calc() is (its terms sorted).
    auto sum = RequireValue(Factory::Px(1)->Add({N(Factory::Em(2))}));
    auto textFor = [](const CSSNumericValue &value)
    {
      auto declaration = value.ToDeclaration(css::PropertyId::Width);
      return declaration ? CssText(*declaration) : "<null>";
    };
    CHECK(textFor(*sum) == "calc(2em + 1px)");
    CHECK(textFor(*RequireValue(Factory::Px(1)->Sub({N(Factory::Em(2))}))) == "calc(-2em + 1px)");
    CHECK(textFor(*RequireValue(sum->Div({2.0}))) == "calc(1em + 0.5px)");
    CHECK(textFor(*RequireValue(Factory::Px(1)->Min({N(Factory::Em(2))}))) == "min(1px, 2em)");
    CHECK(textFor(*RequireValue(Factory::Px(1)->Max({N(Factory::Em(2))}))) == "max(1px, 2em)");
    CHECK(textFor(
            *RequireValue(CSSMathClamp::Create(N(Factory::Px(1)), N(Factory::Em(2)), N(Factory::Percent(3)))))
          == "clamp(1px, 2em, 3%)");
    CHECK(textFor(*RequireValue(Factory::Px(1)->Mul({N(Factory::Px(2))}))) == "<null>");
  }

  TEST_CASE("CSSNumericValue: to() and toSum()", "[CSS][TypedOM]")
  {
    auto sum = RequireValue(Factory::Px(1)->Add({N(Factory::In(1)), N(Factory::Em(2))}));

    // A sum of lengths of different kinds has more than one sum value item.
    CHECK(NumericError(sum->To(UnitType::px)) == ExceptionCode::TypeError);

    auto split = RequireValue(sum->ToSum({u8"px", u8"em"}));
    REQUIRE(split->Values().Length() == 2);
    CHECK(Downcast<CSSUnitValue>(*split->Values().Array()[0]).Value() == Catch::Approx(97));
    CHECK(StyleValueText(*split->Values().Array()[1]) == "2em");

    // Without units, the canonical units sorted by name.
    auto canonical = RequireValue(sum->ToSum({}));
    CHECK(StyleValueText(*canonical) == "calc(2em + 97px)");

    CHECK(NumericError(sum->ToSum({u8"px"})) == ExceptionCode::TypeError);
    CHECK(NumericError(sum->ToSum({u8"lemon"})) == ExceptionCode::SyntaxError);
  }

  TEST_CASE("CSSNumericValue: parsing", "[CSS][TypedOM]")
  {
    auto document = CreateRef<Document>();

    auto px = RequireValue(CSSNumericValue::Parse(*document, u8"  10px "));
    REQUIRE(Is<CSSUnitValue>(*px));
    CHECK(StyleValueText(*px) == "10px");
    CHECK(StyleValueText(*RequireValue(CSSNumericValue::Parse(*document, u8"25%"))) == "25%");
    CHECK(StyleValueText(*RequireValue(CSSNumericValue::Parse(*document, u8"4"))) == "4");

    auto calc = RequireValue(CSSNumericValue::Parse(*document, u8"calc(1px + 2em)"));
    REQUIRE(Is<CSSMathSum>(*calc));
    CHECK(StyleValueText(*calc) == "calc(1px + 2em)");
    CHECK(Is<CSSMathMin>(*RequireValue(CSSNumericValue::Parse(*document, u8"min(1px, 2em)"))));

    CHECK(NumericError(CSSNumericValue::Parse(*document, u8"")) == ExceptionCode::SyntaxError);
    CHECK(NumericError(CSSNumericValue::Parse(*document, u8"auto")) == ExceptionCode::SyntaxError);
    CHECK(NumericError(CSSNumericValue::Parse(*document, u8"1px 2px")) == ExceptionCode::SyntaxError);
    CHECK(NumericError(CSSNumericValue::Parse(*document, u8"1lemon")) == ExceptionCode::SyntaxError);
    CHECK(NumericError(CSSNumericValue::Parse(*document, u8"calc(1px + )")) == ExceptionCode::SyntaxError);
  }

  TEST_CASE("CSSKeywordValue", "[CSS][TypedOM]")
  {
    auto keyword = RequireValue(CSSKeywordValue::Create(u8"auto"));
    CHECK(ToNarrow(keyword->Value()) == "auto");
    CHECK(StyleValueText(*keyword) == "auto");
    CHECK(CssText(*keyword->ToDeclaration(css::PropertyId::Width)) == "auto");
    CHECK(NumericError(CSSKeywordValue::Create(u8"")) == ExceptionCode::TypeError);
    CHECK(keyword->SetValue(u8"").HasException());
    CHECK(ToNarrow(keyword->Value()) == "auto");

    // An identifier that isn't a keyword is a custom identifier.
    auto custom = CSSKeywordValue::RectifyKeywordish(CSSOMString(u8"my-name"));
    CHECK_FALSE(custom->ToDeclaration(css::PropertyId::Width));
    CHECK(CssText(*custom->ToDeclaration(css::PropertyId::AnimationName)) == "my-name");
    CHECK(CSSKeywordValue::RectifyKeywordish(keyword).get() == keyword.get());
  }
}
