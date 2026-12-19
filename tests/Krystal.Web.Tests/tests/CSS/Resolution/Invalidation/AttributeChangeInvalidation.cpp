#include "Krystal.Web/CSS/Resolution/Invalidation/AttributeChangeInvalidation.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/StyleTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/ClassChangeInvalidation.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/IdChangeInvalidation.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/TreeScopeRuleSets.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/DOM/Nodes/StyledElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLStyleElement.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("ClassChangeInvalidation: class changes", "[Style][Invalidation]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      .x .c { color: rgb(0, 0, 255) }
      .x + p { width: 5px }
      :not(.y) > b { height: 5px }
    </style><div id=d><p id=c class=c><b id=b></b></p><p id=o></p></div><p id=n></p>)"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();
    auto &d = fixture.ById(u8"d");
    auto &c = fixture.ById(u8"c");
    auto &o = fixture.ById(u8"o");
    auto &n = fixture.ById(u8"n");
    auto &b = fixture.ById(u8"b");
    REQUIRE(Rendered(c).Color() != Blue);

    SECTION("Adding a class invalidates the descendants and siblings it may affect")
    {
      REQUIRE_FALSE(d.SetAttribute(u8"class", u8"x").HasException());
      CHECK(c.StyleValidity() == StyleValidity::ElementInvalid);
      CHECK(o.StyleValidity() == StyleValidity::Valid);
      CHECK(n.StyleValidity() == StyleValidity::ElementInvalid);
      CHECK(d.StyleValidity() == StyleValidity::Valid);

      document.UpdateStyleIfNeeded();
      CHECK(Rendered(c).Color() == Blue);
      CHECK(ResolverFixture::Serialised(Rendered(n), Rendered(n).Width()) == "5px");

      SECTION("Removing it too")
      {
        d.RemoveAttribute(u8"class");
        CHECK(c.StyleValidity() == StyleValidity::ElementInvalid);
        document.UpdateStyleIfNeeded();
        CHECK(Rendered(c).Color() != Blue);
        CHECK(ResolverFixture::Serialised(Rendered(n), Rendered(n).Width()) == "auto");
      }
    }

    SECTION("Classes no rule uses don't invalidate")
    {
      REQUIRE_FALSE(d.SetAttribute(u8"class", u8"unused other").HasException());
      CHECK(c.StyleValidity() == StyleValidity::Valid);
      CHECK(n.StyleValidity() == StyleValidity::Valid);
    }

    SECTION("Negated classes invalidate when they're added")
    {
      REQUIRE(ResolverFixture::Serialised(Rendered(b), Rendered(b).Height()) == "5px");
      REQUIRE_FALSE(c.SetAttribute(u8"class", u8"c y").HasException());
      CHECK(b.StyleValidity() == StyleValidity::ElementInvalid);
      document.UpdateStyleIfNeeded();
      CHECK(ResolverFixture::Serialised(Rendered(b), Rendered(b).Height()) == "auto");
    }
  }

  TEST_CASE("IdChangeInvalidation: ID changes", "[Style][Invalidation]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { color: rgb(0, 0, 255) }
      #b p { width: 5px }
    </style><div id=d><p id=p></p></div>)"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();
    auto &d = fixture.ById(u8"d");
    auto &p = fixture.ById(u8"p");

    REQUIRE_FALSE(d.SetAttribute(u8"id", u8"a").HasException());
    CHECK(d.StyleValidity() == StyleValidity::ElementInvalid);
    CHECK(p.StyleValidity() == StyleValidity::Valid);
    document.UpdateStyleIfNeeded();
    CHECK(Rendered(d).Color() == Blue);

    // IDs matching ancestors invalidate the subtree.
    REQUIRE_FALSE(d.SetAttribute(u8"id", u8"b").HasException());
    CHECK(d.StyleValidity() == StyleValidity::SubtreeInvalid);
    document.UpdateStyleIfNeeded();
    CHECK(Rendered(d).Color() != Blue);
    CHECK(ResolverFixture::Serialised(Rendered(p), Rendered(p).Width()) == "5px");

    // IDs no rule uses don't.
    REQUIRE_FALSE(p.SetAttribute(u8"id", u8"unused").HasException());
    CHECK(p.StyleValidity() == StyleValidity::Valid);

    {
      IdChangeInvalidation invalidation(d, u8"b", u8"b");
    }
    CHECK(d.StyleValidity() == StyleValidity::Valid);
  }

  TEST_CASE("AttributeChangeInvalidation: attribute changes", "[Style][Invalidation]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      [data-v="1"] ~ p { color: rgb(0, 0, 255) }
      [style] + i { width: 5px }
    </style><div id=d></div><p id=p></p><b id=b></b><i id=i></i>)"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();
    auto &d = fixture.ById(u8"d");
    auto &p = fixture.ById(u8"p");

    SECTION("Changes that change what the attribute selectors match invalidate")
    {
      REQUIRE_FALSE(d.SetAttribute(u8"data-v", u8"1").HasException());
      CHECK(p.StyleValidity() == StyleValidity::ElementInvalid);
      document.UpdateStyleIfNeeded();
      CHECK(Rendered(p).Color() == Blue);

      REQUIRE_FALSE(d.SetAttribute(u8"data-v", u8"2").HasException());
      CHECK(p.StyleValidity() == StyleValidity::ElementInvalid);
      document.UpdateStyleIfNeeded();
      CHECK(Rendered(p).Color() != Blue);

      // Neither value matches.
      REQUIRE_FALSE(d.SetAttribute(u8"data-v", u8"3").HasException());
      CHECK(p.StyleValidity() == StyleValidity::Valid);
    }

    SECTION("Attributes no rule uses don't invalidate")
    {
      REQUIRE_FALSE(d.SetAttribute(u8"title", u8"1").HasException());
      CHECK(p.StyleValidity() == StyleValidity::Valid);
      CHECK(d.StyleValidity() == StyleValidity::Valid);
    }

    SECTION("Inline style changes synchronise the style attribute for non-subject [style] selectors")
    {
      auto &b = Downcast<StyledElement>(fixture.ById(u8"b"));
      auto &i = fixture.ById(u8"i");
      REQUIRE(b.SetInlineStyleProperty(css::PropertyId::Color, CSSOMString(u8"red")));
      CHECK(b.HasAttribute(u8"style"));
      CHECK(i.StyleValidity() == StyleValidity::ElementInvalid);
      document.UpdateStyleIfNeeded();
      CHECK(ResolverFixture::Serialised(Rendered(i), Rendered(i).Width()) == "5px");
    }
  }

  TEST_CASE("AttributeChangeInvalidation: attributes generated content reads", "[Style][Invalidation]")
  {
    ResolverFixture fixture {
      u8R"(<!DOCTYPE html><style>p::before { content: attr(data-x) }</style><p id=p data-x=a></p>)"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();
    auto &p = fixture.ById(u8"p");
    auto &ruleSets = fixture.GetResolver().RuleSets();
    REQUIRE(ruleSets.Features().ContentAttributeNamesInRules.contains(Atom(u8"data-x")));

    // A new style sheet collects the features again without restyling the element: the registration stays.
    auto style = CreateStyle(document, u8".unrelated { color: red }");
    REQUIRE_FALSE(document.Body()->AppendChild(*style).HasException());
    document.UpdateStyleIfNeeded();
    CHECK(p.StyleValidity() == StyleValidity::Valid);
    CHECK(ruleSets.Features().ContentAttributeNamesInRules.contains(Atom(u8"data-x")));

    REQUIRE_FALSE(p.SetAttribute(u8"data-x", u8"b").HasException());
    CHECK(p.StyleValidity() != StyleValidity::Valid);
  }
}
