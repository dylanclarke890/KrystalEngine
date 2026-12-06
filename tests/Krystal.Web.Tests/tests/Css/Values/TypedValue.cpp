#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Shapes/ShapesParsing.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/ShapeOutside.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Indirect.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    /// @brief `shape-outside: @p css` parsed against `https://example.com/dir/`.
    KRYS_NODISCARD Ref<Value> ParseTypedShapeOutside(utf8_stringview css) noexcept
    {
      auto context = ContextWithBaseUrl();
      PropertyParserState state {.Context = context};
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      RefPtr<Value> value = parse_property::ConsumeShapeOutside(range, state);
      REQUIRE(value);
      REQUIRE(range.IsAtEnd());
      Ref<Value> result = krys::move(value);
      return result;
    }

    /// @brief Whether `shape-outside: @p a` and `shape-outside: @p b` parse to equal values.
    KRYS_NODISCARD bool ShapeOutsidesEqual(utf8_stringview a, utf8_stringview b) noexcept
    {
      return ParseTypedShapeOutside(a)->Equals(*ParseTypedShapeOutside(b));
    }
  }

  TEST_CASE("TypedValue: holds the property's specified value", "[CSS][Values][TypedValue]")
  {
    auto value = ParseTypedShapeOutside(u8"content-box circle()");

    REQUIRE(Is<TypedValue<specified::ShapeOutside>>(*value));
    CHECK(Is<TypedValueBase>(*value));
    // Every typed value shares one `ValueType`; the held type tells them apart.
    CHECK_FALSE(Is<TypedValue<specified::ShapeBox>>(*value));

    const auto &shapeOutside = Downcast<TypedValue<specified::ShapeOutside>>(*value).Get();
    REQUIRE(HoldsAlternative<specified::ShapeOutside::ShapeAndBox>(shapeOutside.Value));
    const auto &shapeAndBox = std::get<specified::ShapeOutside::ShapeAndBox>(shapeOutside.Value);
    CHECK(shapeAndBox.Shape);
    CHECK(shapeAndBox.Box == specified::ShapeBox {keywords::ContentBox {}});
    CHECK(CssText(*value) == "circle() content-box");
  }

  TEST_CASE("TypedValue: compares the held values", "[CSS][Values][TypedValue]")
  {
    CHECK(ShapeOutsidesEqual(u8"circle()", u8"circle()"));
    CHECK(ShapeOutsidesEqual(u8"circle()", u8"circle() margin-box"));
    CHECK_FALSE(ShapeOutsidesEqual(u8"circle()", u8"circle() content-box"));
    CHECK_FALSE(ShapeOutsidesEqual(u8"none", u8"margin-box"));
    CHECK(ShapeOutsidesEqual(u8"url(a.png)", u8"url(a.png)"));
    CHECK_FALSE(ShapeOutsidesEqual(u8"url(a.png)", u8"url(b.png)"));
  }

  TEST_CASE("TypedValue: walks the Values the held value contains", "[CSS][Values][TypedValue]")
  {
    SECTION("An image is a child, and its URL may depend on the base URL")
    {
      auto value = ParseTypedShapeOutside(u8"url(a.png)");
      int children = 0;
      std::ignore = value->VisitChildren(
        [&](Value &child)
        {
          CHECK(specified::IsImage(child));
          ++children;
          return IterationStatus::Continue;
        });
      CHECK(children == 1);
      CHECK(value->MayDependOnBaseUrl());
    }

    SECTION("A shape holds no Values")
    {
      auto value = ParseTypedShapeOutside(u8"circle(10px)");
      int children = 0;
      std::ignore = value->VisitChildren(
        [&](Value &)
        {
          ++children;
          return IterationStatus::Continue;
        });
      CHECK(children == 0);
      CHECK_FALSE(value->MayDependOnBaseUrl());
    }
  }

  TEST_CASE("TypedValue: finds the URLs the held value holds", "[CSS][Values][TypedValue]")
  {
    auto url = [](CSSOMString text)
    {
      return *specified::CompleteUrl(text, ContextWithBaseUrl());
    };

    // A relative URL may resolve differently against another base URL; a fragment or data URL can't.
    CHECK(TypedValue<specified::Url>::Create(url(u8"a.png"))->MayDependOnBaseUrl());
    CHECK_FALSE(TypedValue<specified::Url>::Create(url(u8"#a"))->MayDependOnBaseUrl());
    CHECK_FALSE(TypedValue<specified::Url>::Create(url(u8"data:,a"))->MayDependOnBaseUrl());

    // Through optionals, variants, aggregates and indirections.
    CHECK(MayDependOnBaseUrlIn(Maybe<specified::Url> {url(u8"a.png")}));
    CHECK_FALSE(MayDependOnBaseUrlIn(Maybe<specified::Url> {}));
    CHECK(MayDependOnBaseUrlIn(Variant<keywords::None, specified::Url> {url(u8"a.png")}));
    CHECK_FALSE(MayDependOnBaseUrlIn(Variant<keywords::None, specified::Url> {keywords::None {}}));
    CHECK(MayDependOnBaseUrlIn(Indirect<specified::Url> {url(u8"a.png")}));
    CHECK(MayDependOnBaseUrlIn(SpaceSeparatedPair<specified::Url> {url(u8"#a"), url(u8"a.png")}));
    CHECK_FALSE(MayDependOnBaseUrlIn(keywords::None {}));
  }
}
