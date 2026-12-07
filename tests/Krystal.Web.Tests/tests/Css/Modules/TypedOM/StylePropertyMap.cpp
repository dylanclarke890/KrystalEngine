#include "Krystal.Web/Css/Modules/TypedOM/StylePropertyMap.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/CSSOMTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ResolverTestUtils.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleRule.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleSheetList.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/Color/CSSRGB.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSNumericFactory.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSUnitValue.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSUnparsedValue.hpp"
#include "Krystal.Web/Dom/Nodes/StyledElement.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    constexpr utf8_stringview StyleMapMarkup = u8R"(<!DOCTYPE html><style>
      #a { margin-left: 5px; --y: 1 }
    </style><div id=a style="width: 10px; --x: foo"></div>)";

    /// @brief The first value of @p property as text, or "undefined".
    KRYS_NODISCARD std::string Get(const StylePropertyMapReadOnly &map, CSSOMStringView property)
    {
      auto result = map.Get(property);
      REQUIRE(result.HasValue());
      return result.Value() ? ToNarrow(result.Value()->ToString()) : "undefined";
    }

    KRYS_NODISCARD List<CSSStyleValueOrString> Strings(std::initializer_list<utf8_stringview> values)
    {
      List<CSSStyleValueOrString> list;
      for (auto value : values)
      {
        list.emplace_back(CSSOMString(value));
      }
      return list;
    }

    KRYS_NODISCARD List<CSSStyleValueOrString> Values(Ref<CSSStyleValue> value)
    {
      List<CSSStyleValueOrString> list;
      list.emplace_back(RefPtr<CSSStyleValue>(krys::move(value)));
      return list;
    }
  }

  TEST_CASE("StylePropertyMap: inline style (attributeStyleMap)",
            "[CSS][TypedOM][css-typed-om:inline-stylepropertymap-objects]")
  {
    style::tests::ResolverFixture fixture {utf8_string(StyleMapMarkup)};
    auto &element = Downcast<StyledElement>(fixture.ById(u8"a"));
    auto &map = element.AttributeStyleMap();
    CHECK(&map == &element.AttributeStyleMap());

    SECTION("reading")
    {
      CHECK(map.Size() == 2);
      CHECK(Get(map, u8"width") == "10px");
      CHECK(Get(map, u8"WIDTH") == "10px");
      CHECK(Get(map, u8"height") == "undefined");
      CHECK(Get(map, u8"--x") == "foo");
      CHECK(map.Get(u8"bogus").GetException().Code() == ExceptionCode::TypeError);
      CHECK(map.Has(u8"width").Value());
      CHECK_FALSE(map.Has(u8"height").Value());

      auto entries = map.Entries();
      REQUIRE(entries.size() == 2);
      CHECK(ToNarrow(entries[0].Property) == "width");
      CHECK(ToNarrow(entries[1].Property) == "--x");
    }

    SECTION("typed lengths are unit and math values")
    {
      for (utf8_stringview property :
           {u8"top", u8"padding-left", u8"shape-margin", u8"margin-left", u8"width", u8"flex-basis",
            u8"scroll-padding-top", u8"rx", u8"letter-spacing", u8"text-indent", u8"vertical-align",
            u8"line-height", u8"row-gap", u8"text-underline-offset"})
      {
        for (utf8_stringview text : {u8"10px", u8"2em", u8"50%"})
        {
          REQUIRE_FALSE(map.Set(property, Strings({text})).HasException());
          auto value = map.Get(property);
          REQUIRE(value.HasValue());
          REQUIRE(value.Value());
          CHECK(Is<CSSUnitValue>(*value.Value()));
          CHECK(ToNarrow(value.Value()->ToString()) == ToNarrow(text));
        }
        REQUIRE_FALSE(map.Set(property, Strings({u8"calc(1px + 2em)"})).HasException());
        auto value = map.Get(property);
        REQUIRE(value.HasValue());
        REQUIRE(value.Value());
        CHECK(Is<CSSNumericValue>(*value.Value()));
      }
    }

    SECTION("typed lengths without percentages are unit and math values")
    {
      for (utf8_stringview property :
           {u8"scroll-margin-top", u8"scroll-margin-inline-start", u8"outline-offset", u8"column-width",
            u8"perspective", u8"border-top-width", u8"tab-size"})
      {
        for (utf8_stringview text : {u8"10px", u8"2em"})
        {
          REQUIRE_FALSE(map.Set(property, Strings({text})).HasException());
          auto value = map.Get(property);
          REQUIRE(value.HasValue());
          REQUIRE(value.Value());
          CHECK(Is<CSSUnitValue>(*value.Value()));
          CHECK(ToNarrow(value.Value()->ToString()) == ToNarrow(text));
        }
        REQUIRE_FALSE(map.Set(property, Strings({u8"calc(1px + 2em)"})).HasException());
        auto value = map.Get(property);
        REQUIRE(value.HasValue());
        REQUIRE(value.Value());
        CHECK(Is<CSSNumericValue>(*value.Value()));
        CHECK(map.Set(property, Strings({u8"50%"})).HasException());
      }
    }

    SECTION("setting")
    {
      REQUIRE_FALSE(map.Set(u8"height", Strings({u8"20px"})).HasException());
      CHECK(Get(map, u8"height") == "20px");
      CHECK(ToNarrow(element.GetAttribute(u8"style").value_or(DOMString())).contains("height: 20px"));

      REQUIRE_FALSE(map.Set(u8"height", Values(CSSNumericFactory::Px(30))).HasException());
      CHECK(Get(map, u8"height") == "30px");

      // A colour value is set as the colour its function makes; it isn't a length.
      auto red = CSSRGB::Create(1.0, 0.0, 0.0).ReleaseValue();
      REQUIRE_FALSE(map.Set(u8"color", Values(red)).HasException());
      CHECK(Get(map, u8"color") == "rgb(255, 0, 0)");
      CHECK(map.Set(u8"height", Values(red)).GetException().Code() == ExceptionCode::TypeError);

      // A number isn't a length, and a single-valued property takes one value.
      CHECK(map.Set(u8"height", Values(CSSNumericFactory::Number(3))).GetException().Code()
            == ExceptionCode::TypeError);
      CHECK(map.Set(u8"height", Strings({u8"1px", u8"2px"})).HasException());
      CHECK(map.Set(u8"height", Strings({u8"red"})).HasException());
      CHECK(map.Set(u8"bogus", Strings({u8"1px"})).HasException());

      // Shorthands are set from their serialisation.
      REQUIRE_FALSE(map.Set(u8"margin", Strings({u8"1px 2px"})).HasException());
      CHECK(Get(map, u8"margin") == "1px 2px");
      CHECK(Get(map, u8"margin-left") == "2px");

      // A custom property's value is unparsed.
      REQUIRE_FALSE(map.Set(u8"--x", Strings({u8"bar"})).HasException());
      CHECK(Is<CSSUnparsedValue>(*map.Get(u8"--x").Value()));
      CHECK(Get(map, u8"--x") == "bar");
    }

    SECTION("values the Typed OM has no class for are their property's")
    {
      auto parse = [&](utf8_stringview property, utf8_stringview text)
      {
        auto value = CSSStyleValue::Parse(*fixture.Document, property, text);
        REQUIRE(value.HasValue());
        return value.ReleaseValue();
      };
      auto color = parse(u8"color", u8"color-mix(in srgb, currentcolor, blue)");
      REQUIRE(color->StyleValueType() == CSSStyleValueType::CSSStyleValue);
      REQUIRE_FALSE(map.Set(u8"color", Values(color)).HasException());
      CHECK(Get(map, u8"color") == ToNarrow(color->ToString()));
      CHECK(map.Set(u8"background-color", Values(color)).GetException().Code() == ExceptionCode::TypeError);
      // It was parsed as important, which the declaration isn't.
      CHECK_FALSE(ToNarrow(element.GetAttribute(u8"style").value_or(DOMString())).contains("important"));
    }

    SECTION("variable references")
    {
      REQUIRE_FALSE(map.Set(u8"width", Strings({u8"var(--a, 1px)"})).HasException());
      CHECK(Is<CSSUnparsedValue>(*map.Get(u8"width").Value()));
      CHECK(Get(map, u8"width") == "var(--a, 1px)");
      REQUIRE_FALSE(map.Set(u8"transition-duration", Strings({u8"var(--a)"})).HasException());
      CHECK(map.Append(u8"transition-duration", Strings({u8"1s"})).HasException());
      CHECK(map.Set(u8"transition-duration", Strings({u8"1s", u8"var(--a)"})).HasException());
    }

    SECTION("images")
    {
      for (utf8_stringview property :
           {u8"background-image", u8"list-style-image", u8"shape-outside", u8"content"})
      {
        auto image = CSSStyleValue::Parse(*fixture.Document, u8"background-image", u8"url(a.png)");
        REQUIRE(image.HasValue());
        REQUIRE_FALSE(map.Set(property, Values(image.ReleaseValue())).HasException());
        CHECK(Get(map, property) == "url(\"a.png\")");
      }
      auto image = CSSStyleValue::Parse(*fixture.Document, u8"background-image", u8"url(a.png)");
      CHECK(map.Set(u8"width", Values(image.ReleaseValue())).HasException());
    }

    SECTION("lists of every kind are appended to")
    {
      for (auto [property, first, second, joined] :
           {std::tuple {u8"background-image", u8"url(a.png)", u8"none", "url(\"a.png\"), none"},
            std::tuple {u8"grid-auto-rows", u8"1px", u8"2fr", "1px 2fr"},
            std::tuple {u8"content", u8"'a'", u8"open-quote", "\"a\" open-quote"}})
      {
        REQUIRE_FALSE(map.Set(property, Strings({first})).HasException());
        REQUIRE_FALSE(map.Append(property, Strings({second})).HasException());
        CHECK(ToNarrow(element.GetAttribute(u8"style").value_or(DOMString())).contains(joined));
      }
      // `none` isn't an item of a content list.
      CHECK(map.Append(u8"content", Strings({u8"none"})).HasException());
    }

    SECTION("list-valued properties")
    {
      REQUIRE_FALSE(map.Set(u8"transition-duration", Strings({u8"1s", u8"2s"})).HasException());
      auto all = map.GetAll(u8"transition-duration");
      REQUIRE(all.HasValue());
      CHECK(all.Value().size() == 2);

      REQUIRE_FALSE(map.Append(u8"transition-duration", Strings({u8"3s"})).HasException());
      CHECK(map.GetAll(u8"transition-duration").Value().size() == 3);
      CHECK(map.Append(u8"width", Strings({u8"1px"})).HasException());
      CHECK(map.Append(u8"--x", Strings({u8"1"})).HasException());
    }

    SECTION("deleting and clearing")
    {
      REQUIRE_FALSE(map.Delete(u8"width").HasException());
      CHECK(Get(map, u8"width") == "undefined");
      REQUIRE_FALSE(map.Delete(u8"--x").HasException());
      CHECK(map.Size() == 0);
      CHECK(map.Delete(u8"bogus").HasException());

      REQUIRE_FALSE(map.Set(u8"width", Strings({u8"1px"})).HasException());
      map.Clear();
      CHECK(map.Size() == 0);
    }
  }

  TEST_CASE("StylePropertyMap: computed style (computedStyleMap)",
            "[CSS][TypedOM][css-typed-om:computed-stylepropertymapreadonly-objects]")
  {
    style::tests::ResolverFixture fixture {utf8_string(StyleMapMarkup)};
    auto &element = fixture.ById(u8"a");
    auto &map = element.ComputedStyleMap();
    CHECK(&map == &element.ComputedStyleMap());
    CHECK_FALSE(Is<StylePropertyMap>(map));

    CHECK(Get(map, u8"margin-left") == "5px");
    CHECK(Get(map, u8"width") == "10px");
    CHECK(Get(map, u8"--y") == "1");

    // The exposed properties, then the custom properties.
    auto exposed = fixture.Document->ExposedComputedCSSPropertyIds().size();
    CHECK(map.Size() == exposed + 2);
    auto entries = map.Entries();
    REQUIRE(entries.size() == exposed + 2);
    CHECK(ToNarrow(entries[exposed].Property) == "--x");
    CHECK(ToNarrow(entries[exposed + 1].Property) == "--y");

    // It's live.
    REQUIRE_FALSE(element.SetAttribute(u8"style", u8"width: 20px").HasException());
    CHECK(Get(map, u8"width") == "20px");
  }

  TEST_CASE("StylePropertyMap: registered custom properties in computed style",
            "[CSS][TypedOM][css-typed-om:computed-stylepropertymapreadonly-objects]")
  {
    style::tests::ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      @property --length { syntax: "<length>"; inherits: false; initial-value: 0px }
      @property --lengths { syntax: "<length>#"; inherits: false; initial-value: 0px }
      @property --ident { syntax: "<custom-ident>"; inherits: false; initial-value: a }
      @property --image { syntax: "<image>"; inherits: false; initial-value: linear-gradient(red, blue) }
      #a { font-size: 10px; --length: 2em; --lengths: 1px, 2em; --ident: b; --tokens: 1px solid }
    </style><div id=a></div>)"};
    auto &map = fixture.ById(u8"a").ComputedStyleMap();
    auto typeOf = [&](utf8_stringview property)
    {
      auto value = map.Get(property);
      REQUIRE(value.HasValue());
      REQUIRE(value.Value());
      return value.Value()->StyleValueType();
    };

    CHECK(Get(map, u8"--length") == "20px");
    CHECK(typeOf(u8"--length") == CSSStyleValueType::CSSUnitValue);
    CHECK(Get(map, u8"--lengths") == "1px, 20px");
    CHECK(typeOf(u8"--lengths") == CSSStyleValueType::CSSStyleValue);
    CHECK(Get(map, u8"--ident") == "b");
    CHECK(typeOf(u8"--ident") == CSSStyleValueType::CSSKeywordValue);
    CHECK(typeOf(u8"--image") == CSSStyleValueType::CSSImageValue);
    CHECK(Get(map, u8"--tokens") == "1px solid");
    CHECK(typeOf(u8"--tokens") == CSSStyleValueType::CSSUnparsedValue);
    CHECK(Get(map, u8"--undeclared") == "undefined");
  }

  TEST_CASE("StylePropertyMap: style rule (styleMap)",
            "[CSS][TypedOM][css-typed-om:declared-stylepropertymap-objects]")
  {
    style::tests::ResolverFixture fixture {utf8_string(StyleMapMarkup)};
    auto &sheet = Downcast<CSSStyleSheet>(*fixture.Document->StyleSheets().Item(0));
    auto &rule = RuleAt<CSSStyleRule>(sheet, 0);
    auto &map = rule.StyleMap();
    CHECK(&map == &rule.StyleMap());

    CHECK(map.Size() == 2);
    CHECK(Get(map, u8"margin-left") == "5px");
    CHECK(Get(map, u8"--y") == "1");

    REQUIRE_FALSE(map.Set(u8"color", Strings({u8"red"})).HasException());
    CHECK(RuleText(rule).contains("color: red"));
    REQUIRE_FALSE(map.Delete(u8"margin-left").HasException());
    CHECK(Get(map, u8"margin-left") == "undefined");

    // The rule's style applies to the element.
    CHECK(Get(fixture.ById(u8"a").ComputedStyleMap(), u8"color") == "rgb(255, 0, 0)");

    map.Clear();
    CHECK(map.Size() == 0);
  }
}
