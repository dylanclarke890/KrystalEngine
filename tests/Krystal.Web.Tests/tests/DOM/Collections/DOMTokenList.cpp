#include "Krystal.Web/DOM/Collections/DOMTokenList.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAnchorElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAreaElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLIFrameElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLLinkElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOutputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLScriptElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLStyleElement.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"
#include "Krystal.Web/SVG/Elements/SVGAElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"

namespace krys::web::dom::tests
{
  namespace
  {
    struct DOMTokenListTestData
    {
      Ref<Document> Document;
      Ref<Element> Element;
      DOMTokenList &TokenList;

      DOMTokenListTestData()
          : Document(CreateRef<web::Document>()), Element(Document->CreateElement(u8"div").Value()),
            TokenList(Element->ClassList())
      {
      }
    };
  }

  TEST_CASE(
    "DOMTokenList.length, item() and contains(): the size of its token set, the token at the index "
    "or null past the end, which its indexed getter gives too, and whether the token is in it",
    "[DOM][DOMTokenList][dom:interface-domtokenlist][dom:dom-domtokenlist-length][dom:concept-dtl-tokens]"
    "[dom:dom-domtokenlist-item][dom:dom-domtokenlist-contains]")
  {
    DOMTokenListTestData data;
    auto &list = data.TokenList;
    CHECK(list.Length() == 0uz);
    CHECK_FALSE(list.Item(0).has_value());
    CHECK_FALSE(list[0].has_value());
    CHECK_FALSE(list.Contains(u8"foo"));

    REQUIRE_FALSE(list.Add(u8"foo").HasException());
    CHECK(list.Length() == 1uz);
    REQUIRE_FALSE(list.Add(u8"bar").HasException());
    CHECK(list.Length() == 2uz);
    CHECK(list.Item(0) == u8"foo");
    CHECK(list.Item(1) == u8"bar");
    CHECK_FALSE(list.Item(2).has_value());
    CHECK(list[0] == u8"foo");
    CHECK(list[1] == u8"bar");
    CHECK_FALSE(list[2].has_value());
    CHECK(list.Contains(u8"foo"));
    CHECK(list.Contains(u8"bar"));
    CHECK_FALSE(list.Contains(u8"baz"));
  }

  TEST_CASE("DOMTokenList.add(), remove(), toggle() and replace(): change the token set, then update the "
            "attribute",
            "[DOM][DOMTokenList][dom:dom-domtokenlist-add][dom:dom-domtokenlist-remove]"
            "[dom:dom-domtokenlist-toggle][dom:dom-domtokenlist-replace][dom:concept-dtl-update]")
  {
    DOMTokenListTestData data;
    auto &list = data.TokenList;
    auto classIs = [&](DOMStringView value)
    {
      return data.Element->GetAttribute(u8"class") == value;
    };

    SECTION("add() appends each token not already in it")
    {
      REQUIRE_FALSE(list.Add(u8"foo").HasException());
      CHECK(list.Item(0) == u8"foo");
      CHECK(classIs(u8"foo"));
      REQUIRE_FALSE(list.Add(u8"foo").HasException());
      CHECK(list.Length() == 1uz);
      REQUIRE_FALSE(list.Add(u8"bar").HasException());
      CHECK(list.Length() == 2uz);
      CHECK(classIs(u8"foo bar"));
    }

    SECTION("remove() removes each token")
    {
      REQUIRE_FALSE(list.Add(u8"foo").HasException());
      REQUIRE_FALSE(list.Remove(u8"foo").HasException());
      CHECK(list.Length() == 0uz);
      CHECK_FALSE(list.Contains(u8"foo"));
      CHECK(classIs(u8""));
      REQUIRE_FALSE(list.Remove(u8"foo").HasException());
      CHECK(list.Length() == 0uz);
    }

    SECTION("toggle() removes or appends the token, or as force says")
    {
      auto onlyBar = [&]
      {
        return list.Length() == 1uz && list.Item(0) == u8"bar";
      };
      REQUIRE_FALSE(list.Toggle(u8"bar").HasException());
      CHECK(onlyBar());
      REQUIRE_FALSE(list.Toggle(u8"bar", true).HasException());
      CHECK(onlyBar());
      REQUIRE_FALSE(list.Remove(u8"bar").HasException());
      REQUIRE_FALSE(list.Toggle(u8"bar", true).HasException());
      CHECK(onlyBar());
      REQUIRE_FALSE(list.Toggle(u8"bar").HasException());
      CHECK(list.Length() == 0uz);
      REQUIRE_FALSE(list.Toggle(u8"bar", false).HasException());
      CHECK(list.Length() == 0uz);
      REQUIRE_FALSE(list.Add(u8"bar").HasException());
      REQUIRE_FALSE(list.Toggle(u8"bar", false).HasException());
      CHECK(list.Length() == 0uz);
    }

    SECTION("replace() replaces the token with the new one")
    {
      REQUIRE_FALSE(list.Add(List<DOMString> {u8"foo", u8"bar"}).HasException());
      REQUIRE_FALSE(list.Replace(u8"foo", u8"baz").HasException());
      CHECK(list.Length() == 2uz);
      CHECK_FALSE(list.Contains(u8"foo"));
      CHECK(list.Contains(u8"baz"));
      CHECK(classIs(u8"baz bar"));
    }

    SECTION("An empty token throws a SyntaxError, and one with whitespace an InvalidCharacterError")
    {
      CHECK(list.Add(u8"foo bar") == ExceptionCode::InvalidCharacterError);
      CHECK(list.Add(u8"") == ExceptionCode::SyntaxError);
      CHECK(list.Remove(u8"foo bar") == ExceptionCode::InvalidCharacterError);
      CHECK(list.Remove(u8"") == ExceptionCode::SyntaxError);
      CHECK(list.Toggle(u8"foo bar") == ExceptionCode::InvalidCharacterError);
      CHECK(list.Toggle(u8"") == ExceptionCode::SyntaxError);
      CHECK(list.Replace(u8"foo bar", u8"foo") == ExceptionCode::InvalidCharacterError);
      CHECK(list.Replace(u8"", u8"foo") == ExceptionCode::SyntaxError);
      CHECK(list.Replace(u8"foo", u8"foo bar") == ExceptionCode::InvalidCharacterError);
      CHECK(list.Replace(u8"foo", u8"") == ExceptionCode::SyntaxError);
      CHECK(list.Length() == 0uz);
    }
  }

  TEST_CASE("DOMTokenList.value: gets its attribute value, unparsed, and sets it",
            "[DOM][DOMTokenList][dom:dom-domtokenlist-value][dom:concept-dtl-serialize]")
  {
    DOMTokenListTestData data;
    CHECK(data.TokenList.Value().empty());
    REQUIRE_FALSE(data.TokenList.Add(List<DOMString> {u8"foo", u8"bar"}).HasException());
    CHECK(data.TokenList.Value() == u8"foo bar");

    data.TokenList.Value(u8" b  a b ");
    CHECK(data.TokenList.Value() == u8" b  a b ");
    CHECK(data.Element->GetAttribute(u8"class") == u8" b  a b ");
    CHECK(data.TokenList.Length() == 2uz);
  }

  namespace
  {
    /// @brief The tokens of @p list, joined by spaces.
    DOMString Joined(DOMTokenList &list)
    {
      DOMString joined;
      for (auto &token : list)
      {
        joined += joined.empty() ? u8"" : u8" ";
        joined += token;
      }
      return joined;
    }

    /// @brief Checks that @p list, read before its attribute @p attribute changes, follows each change.
    void CheckFollowsAttribute(Element &element, DOMTokenList &list, const DOMStringAtom &attribute)
    {
      REQUIRE(list.Length() == 0);

      REQUIRE_FALSE(element.SetAttribute(attribute, u8"a b a").HasException());
      CHECK(Joined(list) == u8"a b");
      CHECK(list.Contains(u8"b"));

      REQUIRE_FALSE(element.SetAttribute(attribute, u8"  c ").HasException());
      CHECK(Joined(list) == u8"c");
      CHECK(list.Length() == 1);

      element.RemoveAttribute(attribute);
      CHECK(list.Length() == 0);
      CHECK_FALSE(list.Contains(u8"c"));
    }

    template <typename TElement>
    TElement &CreateHTML(Document &document, DOMStringAtom localName)
    {
      auto element = document.CreateElement(krys::move(localName));
      REQUIRE_FALSE(element.HasException());
      REQUIRE_FALSE(document.AppendChild(*element.Value()).HasException());
      if constexpr (SameType<TElement, Element>)
      {
        return *element.Value();
      }
      else
      {
        return Downcast<TElement>(Downcast<HTMLElement>(*element.Value()));
      }
    }
  }

  TEST_CASE("DOMTokenList: its token set follows its attribute",
            "[DOM][DOMTokenList][dom:concept-dtl-serialize][dom:domtokenlist-element]"
            "[dom:domtokenlist-attribute-name]")
  {
    auto document = CreateRef<HTMLDocument>();

    SECTION("classList")
    {
      auto &element = CreateHTML<Element>(*document, u8"div");
      CheckFollowsAttribute(element, element.ClassList(), u8"class");
    }
    SECTION("part")
    {
      auto &element = CreateHTML<Element>(*document, u8"div");
      CheckFollowsAttribute(element, element.Part(), u8"part");
    }
    SECTION("a's relList")
    {
      auto &element = CreateHTML<HTMLAnchorElement>(*document, u8"a");
      CheckFollowsAttribute(element, element.RelList(), u8"rel");
    }
    SECTION("area's relList")
    {
      auto &element = CreateHTML<HTMLAreaElement>(*document, u8"area");
      CheckFollowsAttribute(element, element.RelList(), u8"rel");
    }
    SECTION("form's relList")
    {
      auto &element = CreateHTML<HTMLFormElement>(*document, u8"form");
      CheckFollowsAttribute(element, element.RelList(), u8"rel");
    }
    SECTION("link's relList, sizes and blocking")
    {
      auto &element = CreateHTML<HTMLLinkElement>(*document, u8"link");
      CheckFollowsAttribute(element, element.RelList(), u8"rel");
      CheckFollowsAttribute(element, element.Sizes(), u8"sizes");
      CheckFollowsAttribute(element, element.Blocking(), u8"blocking");
    }
    SECTION("output's htmlFor")
    {
      auto &element = CreateHTML<HTMLOutputElement>(*document, u8"output");
      CheckFollowsAttribute(element, element.HtmlFor(), u8"for");
    }
    SECTION("script's blocking")
    {
      auto &element = CreateHTML<HTMLScriptElement>(*document, u8"script");
      CheckFollowsAttribute(element, element.Blocking(), u8"blocking");
    }
    SECTION("style's blocking")
    {
      auto &element = CreateHTML<HTMLStyleElement>(*document, u8"style");
      CheckFollowsAttribute(element, element.Blocking(), u8"blocking");
    }
    SECTION("SVG a's relList")
    {
      auto element = document->CreateElementNS(infra::namespaces::SVG, u8"a");
      REQUIRE_FALSE(element.HasException());
      auto &anchor = Downcast<SVGAElement>(Downcast<SVGElement>(*element.Value()));
      CheckFollowsAttribute(anchor, anchor.RelList(), u8"rel");
    }
  }

  TEST_CASE("DOMTokenList: its token set when it's created and as it updates its attribute",
            "[DOM][DOMTokenList][dom:sets][dom:concept-dtl-serialize][dom:concept-dtl-update]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto &element = CreateHTML<Element>(*document, u8"div");

    SECTION("An attribute set before the list is read")
    {
      REQUIRE_FALSE(element.SetAttribute(u8"class", u8"x y").HasException());
      CHECK(Joined(element.ClassList()) == u8"x y");
    }

    SECTION("The list's own changes keep its tokens")
    {
      auto &list = element.ClassList();
      REQUIRE_FALSE(list.Add(List<DOMString> {u8"a", u8"b"}).HasException());
      CHECK(element.GetAttribute(u8"class") == u8"a b");
      CHECK(Joined(list) == u8"a b");
      REQUIRE_FALSE(list.Remove(u8"a").HasException());
      CHECK(element.GetAttribute(u8"class") == u8"b");
      CHECK(Joined(list) == u8"b");
    }

    SECTION("An attribute of the same name in another namespace")
    {
      auto &list = element.ClassList();
      REQUIRE_FALSE(element.SetAttribute(u8"class", u8"a").HasException());
      REQUIRE_FALSE(element.SetAttributeNS(u8"urn:x", u8"x:class", u8"b").HasException());
      CHECK(Joined(list) == u8"a");
    }
  }

  TEST_CASE("DOMTokenList.replace(): a new token already in the set takes the place of the first of the two",
            "[DOM][DOMTokenList][dom:dom-domtokenlist-replace]")
  {
    DOMTokenListTestData data;
    data.TokenList.Value(u8"a b c");

    SECTION("After the token: the token's place")
    {
      CHECK(data.TokenList.Replace(u8"a", u8"c").ReleaseValue());
      CHECK(data.TokenList.Value() == u8"c b");
      CHECK(data.TokenList.Length() == 2uz);
    }

    SECTION("Before the token: its own place")
    {
      CHECK(data.TokenList.Replace(u8"c", u8"a").ReleaseValue());
      CHECK(data.TokenList.Value() == u8"a b");
    }

    SECTION("The token itself")
    {
      CHECK(data.TokenList.Replace(u8"b", u8"b").ReleaseValue());
      CHECK(data.TokenList.Value() == u8"a b c");
    }

    SECTION("A token not in the set changes nothing")
    {
      CHECK_FALSE(data.TokenList.Replace(u8"d", u8"a").ReleaseValue());
      CHECK(data.TokenList.Value() == u8"a b c");
    }

    SECTION("An empty token is checked for before whitespace in either")
    {
      auto result = data.TokenList.Replace(u8"a b", u8"");
      REQUIRE(result.HasException());
      CHECK(result.GetException().Code() == ExceptionCode::SyntaxError);
    }
  }

  TEST_CASE("DOMTokenList update steps: an absent attribute stays absent while the token set is empty",
            "[DOM][DOMTokenList][dom:concept-dtl-update]")
  {
    DOMTokenListTestData data;
    REQUIRE_FALSE(data.TokenList.Remove(u8"a").HasException());
    CHECK_FALSE(data.Element->HasAttribute(u8"class"));
    CHECK_FALSE(data.TokenList.Toggle(u8"a", false).ReleaseValue());
    CHECK_FALSE(data.Element->HasAttribute(u8"class"));

    // Once it's there, it's set to the serialized set, even when that's empty.
    REQUIRE_FALSE(data.Element->SetAttribute(u8"class", u8" a  a ").HasException());
    REQUIRE_FALSE(data.TokenList.Remove(u8"b").HasException());
    CHECK(data.Element->GetAttribute(u8"class") == u8"a");
    REQUIRE_FALSE(data.TokenList.Remove(u8"a").HasException());
    CHECK(data.Element->GetAttribute(u8"class") == u8"");
  }

  TEST_CASE("DOMTokenList.supports(): an element's supported tokens, compared ASCII case-insensitively",
            "[DOM][DOMTokenList][dom:dom-domtokenlist-supports][dom:concept-domtokenlist-validation]"
            "[dom:concept-supported-tokens]")
  {
    // A document can have only one element child, so each element gets its own.
    auto newDocument = []
    {
      return CreateRef<HTMLDocument>();
    };

    SECTION("a's relList")
    {
      auto document = newDocument();
      auto &anchor = CreateHTML<HTMLAnchorElement>(*document, u8"a");
      CHECK(anchor.RelList().Supports(u8"NoOpener").ReleaseValue());
      CHECK(anchor.RelList().Supports(u8"noreferrer").ReleaseValue());
      CHECK_FALSE(anchor.RelList().Supports(u8"stylesheet").ReleaseValue());
    }

    SECTION("area's and form's relList")
    {
      auto areaDocument = newDocument();
      auto &area = CreateHTML<HTMLAreaElement>(*areaDocument, u8"area");
      CHECK(area.RelList().Supports(u8"opener").ReleaseValue());

      auto formDocument = newDocument();
      auto &form = CreateHTML<HTMLFormElement>(*formDocument, u8"form");
      CHECK_FALSE(form.RelList().Supports(u8"icon").ReleaseValue());
    }

    SECTION("blocking")
    {
      auto styleDocument = newDocument();
      auto &style = CreateHTML<HTMLStyleElement>(*styleDocument, u8"style");
      CHECK(style.Blocking().Supports(u8"RENDER").ReleaseValue());
      CHECK_FALSE(style.Blocking().Supports(u8"paint").ReleaseValue());

      auto scriptDocument = newDocument();
      auto &script = CreateHTML<HTMLScriptElement>(*scriptDocument, u8"script");
      CHECK(script.Blocking().Supports(u8"render").ReleaseValue());

      auto linkDocument = newDocument();
      auto &link = CreateHTML<HTMLLinkElement>(*linkDocument, u8"link");
      CHECK(link.Blocking().Supports(u8"render").ReleaseValue());
    }

    SECTION("link's relList: the link types Krystal.Web processes")
    {
      auto linkDocument = newDocument();
      auto &link = CreateHTML<HTMLLinkElement>(*linkDocument, u8"link");
      CHECK(link.RelList().Supports(u8"stylesheet").ReleaseValue());
      CHECK(link.RelList().Supports(u8"Alternate").ReleaseValue());
      CHECK_FALSE(link.RelList().Supports(u8"nonsense").ReleaseValue());
      CHECK_FALSE(link.RelList().Supports(u8"preload").ReleaseValue());
    }

    SECTION("No supported tokens throws a TypeError: classList, part, link's sizes and output's htmlFor")
    {
      auto classDocument = newDocument();
      CHECK(CreateHTML<Element>(*classDocument, u8"div").ClassList().Supports(u8"foo")
            == ExceptionCode::TypeError);

      auto divDocument = newDocument();
      CHECK(CreateHTML<Element>(*divDocument, u8"div").Part().Supports(u8"a").HasException());

      auto linkDocument = newDocument();
      CHECK(CreateHTML<HTMLLinkElement>(*linkDocument, u8"link").Sizes().Supports(u8"any").HasException());

      auto outputDocument = newDocument();
      auto &output = CreateHTML<HTMLOutputElement>(*outputDocument, u8"output");
      CHECK(output.HtmlFor().Supports(u8"a").HasException());
    }
  }
}
