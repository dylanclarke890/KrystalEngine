#include "Krystal.Web/Css/Values/ColorValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Web.Tests/Css/ColorTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValuePool.hpp"

namespace krys::web::css::tests
{
  TEST_CASE_METHOD(ValueFixture, "ColorValue::Create", "[CSS][Values][ColorValue]")
  {
    SECTION("From a CSS colour")
    {
      auto value = ColorValue::Create(ColorKeyword(ValueId::Red));
      CHECK(Is<ColorValue>(*value));
      CHECK(value->GetColor() == ColorKeyword(ValueId::Red));
    }

    SECTION("From a resolved colour")
    {
      auto value = ColorValue::Create(Colour {Colour::blue});
      CHECK(value->GetColor() == css::specified::Color {css::specified::ResolvedColor {Colour::blue}});
    }
  }

  TEST_CASE_METHOD(ValueFixture, "ColorValue serialisation", "[CSS][Values][ColorValue]")
  {
    CHECK(CssText(*ColorValue::Create(ColorKeyword(ValueId::Red))) == "red");
    CHECK(CssText(*ColorValue::Create(ColorKeyword(ValueId::Currentcolor))) == "currentcolor");
    CHECK(CssText(*ColorValue::Create(Colour {Colour::blue})) == ToNarrow(SerialisationForCss(Colour::blue)));
  }

  TEST_CASE_METHOD(ValueFixture, "ColorValue equality and hashing", "[CSS][Values][ColorValue]")
  {
    auto a = ColorValue::Create(ColorKeyword(ValueId::Red));
    CHECK(*a == *ColorValue::Create(ColorKeyword(ValueId::Red)));
    CHECK_FALSE(*a == *ColorValue::Create(ColorKeyword(ValueId::Blue)));
    // A keyword and the colour it resolves to are different values.
    CHECK_FALSE(*a == *ColorValue::Create(Colour {Colour::red}));
    CHECK(*ColorValue::Create(Colour {Colour::red}) == *ColorValue::Create(Colour {Colour::red}));

    // `ColorValue` has no hash of its own.
    size_t seed = 0uz;
    CHECK_FALSE(a->AddHash(seed));
  }

  TEST_CASE_METHOD(ValueFixture, "ColorValue visitation", "[CSS][Values][ColorValue]")
  {
    CHECK(Children(*ColorValue::Create(ColorKeyword(ValueId::Red))).empty());
  }

  TEST_CASE_METHOD(ValueFixture, "ColorValue::GetAbsoluteColor", "[CSS][Values][ColorValue]")
  {
    CHECK(ColorValue::GetAbsoluteColor(*ColorValue::Create(Colour {Colour::blue})) == Colour {Colour::blue});
    CHECK(ColorValue::GetAbsoluteColor(*ColorValue::Create(ColorKeyword(ValueId::Red)))
          == Colour {Colour::red});

    // Absolute colour keywords as identifiers.
    CHECK(ColorValue::GetAbsoluteColor(*PrimitiveValue::Create(ValueId::Red)) == Colour {Colour::red});

    // Anything else is invalid.
    CHECK_FALSE(
      ColorValue::GetAbsoluteColor(*ColorValue::Create(ColorKeyword(ValueId::Currentcolor))).IsValid());
    CHECK_FALSE(ColorValue::GetAbsoluteColor(*PrimitiveValue::Create(ValueId::Currentcolor)).IsValid());
    CHECK_FALSE(ColorValue::GetAbsoluteColor(*PrimitiveValue::Create(1.0, UnitType::px)).IsValid());
  }

  TEST_CASE_METHOD(ValueFixture, "ValuePool::CreateColorValue", "[CSS][Values][ColorValue][ValuePool]")
  {
    ValuePool pool;

    SECTION("Common colours are shared by every pool")
    {
      ValuePool other;
      for (const auto &color :
           {Colour {Colour::transparentBlack}, Colour {Colour::white}, Colour {Colour::black}})
      {
        auto first = pool.CreateColorValue(color);
        auto second = other.CreateColorValue(color);
        CHECK(first.get() == second.get());
        CHECK(first->GetColor() == css::specified::Color {css::specified::ResolvedColor {color}});
      }

      CHECK(CssText(*pool.CreateColorValue(Colour::transparentBlack))
            == ToNarrow(SerialisationForCss(Colour::transparentBlack)));
      CHECK(CssText(*pool.CreateColorValue(Colour::white)) == ToNarrow(SerialisationForCss(Colour::white)));
      CHECK(CssText(*pool.CreateColorValue(Colour::black)) == ToNarrow(SerialisationForCss(Colour::black)));
    }

    SECTION("Other colours are cached per pool")
    {
      auto first = pool.CreateColorValue(Colour::blue);
      auto second = pool.CreateColorValue(Colour::blue);
      CHECK(first.get() == second.get());
      CHECK(first->GetColor() == css::specified::Color {css::specified::ResolvedColor {Colour::blue}});

      CHECK(pool.CreateColorValue(Colour::red).get() != first.get());

      ValuePool other;
      CHECK(other.CreateColorValue(Colour::blue).get() != first.get());
    }

    SECTION("Drain empties the cache")
    {
      auto first = pool.CreateColorValue(Colour::blue);
      pool.Drain();
      auto second = pool.CreateColorValue(Colour::blue);
      CHECK(first.get() != second.get());
      CHECK(*first == *second);
    }
  }
}
