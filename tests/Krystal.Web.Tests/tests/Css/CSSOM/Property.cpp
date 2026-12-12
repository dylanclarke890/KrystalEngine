#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web.Tests/Css/StylePropertiesTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundOrigin.hpp"
#include "Krystal.Web/Css/Borders/Specified/LineWidth.hpp"
#include "Krystal.Web/Css/CSSOM/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/Inline/Specified/LineHeight.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD Property ParseDeclaredProperty(PropertyId property, utf8_stringview text) noexcept
    {
      auto parsed = ParseDeclarations(utf8_string {css::ToString(property)} + u8": " + utf8_string {text})
                      ->GetProperty(property);
      REQUIRE(parsed);
      return *parsed;
    }
  }

  TEST_CASE("Property", "[CSS][Properties][Property]")
  {
    SECTION("Defaults")
    {
      Property property(PropertyId::Color, GlobalKeyword::Inherit);
      CHECK(property.Id() == PropertyId::Color);
      CHECK_FALSE(property.IsImportant());
      CHECK_FALSE(property.IsImplicit());
      CHECK_FALSE(property.IsSetFromShorthand());
      CHECK(property.ShorthandId() == PropertyId::Invalid);
      CHECK(CssText(property) == "inherit");
    }

    SECTION("Flags")
    {
      Property property(PropertyId::Color, GlobalKeyword::Inherit, IsImportant::Yes);
      property.SetImplicit(IsImplicit::Yes);
      CHECK(property.IsImportant());
      CHECK(property.IsImplicit());
      CHECK_FALSE(property.IsSetFromShorthand());
      property.SetImportant(IsImportant::No);
      CHECK_FALSE(property.IsImportant());
      CHECK(property.IsImplicit());
    }

    SECTION("ShorthandId")
    {
      // margin-top's shorthands are `all` and `margin`.
      Property property(PropertyId::MarginTop, GlobalKeyword::Inherit);
      property.SetShorthandIndex(1u);
      CHECK(property.IsSetFromShorthand());
      CHECK(property.ShorthandId() == PropertyId::Margin);
      property.SetShorthandIndex(0u);
      CHECK(property.ShorthandId() == PropertyId::All);

      auto withId = property.WithId(PropertyId::MarginLeft);
      CHECK(withId.Id() == PropertyId::MarginLeft);
      CHECK_FALSE(withId.IsSetFromShorthand());
      CHECK(withId.HasSameValueAs(property));
    }

    SECTION("Equality")
    {
      Property a(PropertyId::Color, GlobalKeyword::Inherit);
      CHECK(a == Property(PropertyId::Color, GlobalKeyword::Inherit));
      CHECK_FALSE(a == Property(PropertyId::Color, GlobalKeyword::Unset));
      CHECK_FALSE(a == Property(PropertyId::BackgroundColor, GlobalKeyword::Inherit));
      CHECK_FALSE(a == Property(PropertyId::Color, GlobalKeyword::Inherit, IsImportant::Yes));
      CHECK(a.HasSameValueAs(Property(PropertyId::Color, GlobalKeyword::Inherit, IsImportant::Yes)));
    }

    SECTION("ParsedPropertyList")
    {
      ParsedPropertyList list;
      list.emplace_back(PropertyId::Color, GlobalKeyword::Inherit);
      REQUIRE(list.size() == 1uz);
      CHECK(list[0].Id() == PropertyId::Color);
    }
  }

  TEST_CASE("Property: what stands in for a value", "[CSS][Properties][Property]")
  {
    SECTION("CSS-wide keywords")
    {
      Property property(PropertyId::Width, GlobalKeyword::RevertLayer);
      CHECK(property.IsGlobalKeyword());
      CHECK_FALSE(property.HasSpecified());
      CHECK_FALSE(property.IsImplicitInitial());
      CHECK(property.KeywordId() == KeywordId::RevertLayer);
      CHECK(CssText(property) == "revert-layer");
    }

    SECTION("An implicit initial value")
    {
      auto implicit = Property::CreateImplicitInitial(PropertyId::BorderTopStyle);
      CHECK(implicit.IsImplicitInitial());
      CHECK(implicit.IsGlobalKeyword());
      CHECK(implicit.KeywordId() == KeywordId::Initial);
      CHECK(implicit.SerialisedKeywordId() == KeywordId::None);
      CHECK(CssText(implicit) == "none");
      CHECK(implicit.HasSameValueAs(Property(PropertyId::BorderTopStyle, GlobalKeyword::Initial)));
    }

    SECTION("System fonts")
    {
      auto caption = Property::CreateSystemFont(PropertyId::FontSize, KeywordId::Caption);
      CHECK(caption.IsSystemFont());
      CHECK_FALSE(caption.IsGlobalKeyword());
      CHECK(caption.KeywordId() == KeywordId::Caption);
      CHECK_FALSE(caption == Property::CreateSystemFont(PropertyId::FontSize, KeywordId::Menu));
    }

    SECTION("References")
    {
      auto property = ParseDeclaredProperty(PropertyId::Width, u8"var(--x)");
      CHECK(property.HasVariableReferences());
      REQUIRE(property.TryVariableReference());
      CHECK_FALSE(property.TryPendingSubstitution());
      CHECK_FALSE(property.IsKeywordId());
      CHECK(CssText(property) == "var(--x)");
      // Copies share the reference.
      auto copy = property;
      CHECK(copy.TryVariableReference() == property.TryVariableReference());
      CHECK(copy == property);
    }
  }

  TEST_CASE("Property: specified values", "[CSS][Properties][Property]")
  {
    SECTION("In place, boxed, and holding a reference")
    {
      // Each kind is copied, moved, assigned over and compared.
      for (const auto &[id, text, other] :
           std::initializer_list<Tuple<PropertyId, utf8_stringview, utf8_stringview>> {
             {PropertyId::Display, u8"block", u8"flex"},
             {PropertyId::Opacity, u8"0.5", u8"0.25"},
             {PropertyId::Width, u8"10px", u8"auto"},
             {PropertyId::Width, u8"calc(1em + 10px)", u8"10px"},
             {PropertyId::Color, u8"rgb(1, 2, 3)", u8"light-dark(red, blue)"},
             {PropertyId::Transform, u8"translate(1px, 2px) rotate(3deg)", u8"none"},
             {PropertyId::Color, u8"currentcolor", u8"color-mix(in srgb, red, blue)"},
             {PropertyId::FontSize, u8"larger", u8"calc(1em + 10px)"},
             {PropertyId::LineHeight, u8"1.5", u8"150%"},
             {PropertyId::FontFamily, u8"serif, a", u8"b"},
             {PropertyId::FontVariantNumeric, u8"lining-nums slashed-zero", u8"normal"},
             {PropertyId::BackgroundImage, u8"url(\"a.png\"), none", u8"none"},
           })
      {
        INFO(ToNarrow(text));
        auto property = ParseDeclaredProperty(id, text);
        auto otherProperty = ParseDeclaredProperty(id, other);
        REQUIRE(property.HasSpecified());
        CHECK(CssText(property) == ToNarrow(text));
        CHECK_FALSE(property == otherProperty);

        auto copy = property;
        CHECK(copy == property);
        auto moved = krys::move(copy);
        CHECK(moved == property);
        moved = otherProperty;
        CHECK(moved == otherProperty);
        otherProperty = krys::move(moved);
        CHECK(CssText(otherProperty) == ToNarrow(other));
        property = property.WithId(id);
        CHECK(CssText(property) == ToNarrow(text));

        List<Property> list;
        for (auto i = 0uz; i < 9uz; ++i)
        {
          list.push_back(i % 2uz ? property : otherProperty);
        }
        CHECK(list[7] == property);
        CHECK(list[8] == otherProperty);
      }
    }

    SECTION("Their type")
    {
      auto property = ParseDeclaredProperty(PropertyId::BorderTopWidth, u8"thin");
      REQUIRE(property.TryGet<specified::LineWidth>());
      CHECK(property.Get<specified::LineWidth>() == specified::LineWidth {keywords::Thin {}});
      CHECK_FALSE(property.TryGet<specified::LineHeight>());
      CHECK_FALSE(
        Property(PropertyId::BorderTopWidth, GlobalKeyword::Initial).TryGet<specified::LineWidth>());
    }

    SECTION("Keywords and numbers")
    {
      CHECK(ParseDeclaredProperty(PropertyId::Width, u8"auto").KeywordId() == KeywordId::Auto);
      CHECK_FALSE(ParseDeclaredProperty(PropertyId::Width, u8"auto").Number());
      auto number = ParseDeclaredProperty(PropertyId::Width, u8"2em").Number();
      REQUIRE(number);
      CHECK(number->Unit == UnitType::em);
    }

    SECTION("Hashing")
    {
      auto hash = [](const Property &property)
      {
        size_t seed = 0uz;
        REQUIRE(property.AddHash(seed));
        return seed;
      };
      auto width = ParseDeclaredProperty(PropertyId::Width, u8"10px");
      CHECK(hash(width) == hash(ParseDeclaredProperty(PropertyId::Width, u8"10px")));
      CHECK(hash(width) != hash(ParseDeclaredProperty(PropertyId::Width, u8"11px")));
      CHECK(hash(width) != hash(Property(PropertyId::Width, GlobalKeyword::Inherit)));
      size_t seed = 0uz;
      CHECK_FALSE(ParseDeclaredProperty(PropertyId::Width, u8"var(--x)").AddHash(seed));
    }

    SECTION("URLs and dependencies")
    {
      CHECK(ParseDeclaredProperty(PropertyId::ListStyleImage, u8"url(a.png)").MayDependOnBaseUrl());
      CHECK_FALSE(ParseDeclaredProperty(PropertyId::ListStyleImage, u8"none").MayDependOnBaseUrl());

      ComputedStyleDependencies dependencies;
      ParseDeclaredProperty(PropertyId::Width, u8"1px").CollectDependencies(dependencies);
      CHECK(dependencies.Properties.empty());
      ParseDeclaredProperty(PropertyId::Width, u8"1em").CollectDependencies(dependencies);
      CHECK(dependencies.Properties == List<PropertyId> {PropertyId::FontSize});
    }
  }

  TEST_CASE("Property: lists", "[CSS][Properties][Property]")
  {
    using Origins = CommaSeparated<SmallList<specified::BackgroundOrigin, 0>>;
    auto list = ParseDeclaredProperty(PropertyId::BackgroundOrigin, u8"border-box, content-box");
    REQUIRE(list.TryGet<Origins>());
    REQUIRE(list.IsList());
    REQUIRE(list.ItemCount() == 2uz);
    CHECK(list.KeywordId() == KeywordId::Invalid);

    // An item is a list of one, which is its keyword.
    auto single = ParseDeclaredProperty(PropertyId::BackgroundOrigin, u8"border-box");
    CHECK(list.Item(0uz) == single);
    CHECK(list.Item(0uz).KeywordId() == KeywordId::BorderBox);
    CHECK(list.Item(1uz).KeywordId() == KeywordId::ContentBox);

    auto items = list.Items();
    REQUIRE(items.size() == 2uz);
    single.AppendItems(items[1]);
    CHECK(single == list);

    // What isn't a list is its own only item.
    auto display = ParseDeclaredProperty(PropertyId::Display, u8"block");
    CHECK_FALSE(display.IsList());
    REQUIRE(display.Items().size() == 1uz);
    CHECK(display.Items()[0] == display);
  }
}
