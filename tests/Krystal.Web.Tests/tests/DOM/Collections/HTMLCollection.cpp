#include "Krystal.Web/DOM/Collections/HTMLCollection.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/DOM/TestElement.hpp"
#include "Krystal.Web/DOM/Collections/LiveHTMLCollection.hpp"
#include "Krystal.Web/DOM/Collections/StaticHTMLCollection.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"

namespace krys::web::dom::tests
{
  namespace
  {
    auto DefaultFilter = [](const Element &)
    {
      return true;
    };

    /// @brief Two empty Text children, then two named elements with IDs, in a connected element.
    struct HTMLCollectionTestData
    {
      Ref<Document> Document;
      Ref<TestElement> Element;
      Ref<TestElement> ElementChild1;
      Ref<TestElement> ElementChild2;
      Ref<HTMLCollection> Collection;

      HTMLCollectionTestData() noexcept
          : Document(CreateRef<HTMLDocument>()), Element(CreateRef<TestElement>(*Document)),
            ElementChild1(CreateRef<TestElement>(*Document)),
            ElementChild2(CreateRef<TestElement>(*Document)),
            Collection(CreateRef<LiveHTMLCollection>(*Element, DefaultFilter))
      {
        REQUIRE_FALSE(Document->AppendChild(*Element).HasException());
        REQUIRE_FALSE(Element->AppendChild(*CreateRef<Text>(*Document, u8"")).HasException());
        REQUIRE_FALSE(Element->AppendChild(*CreateRef<Text>(*Document, u8"")).HasException());
        REQUIRE_FALSE(Element->AppendChild(*ElementChild1).HasException());
        REQUIRE_FALSE(Element->AppendChild(*ElementChild2).HasException());
        REQUIRE_FALSE(ElementChild1->SetAttribute(u8"name", u8"element-name-1").HasException());
        REQUIRE_FALSE(ElementChild1->SetAttribute(u8"id", u8"element-id-1").HasException());
        REQUIRE_FALSE(ElementChild2->SetAttribute(u8"name", u8"element-name-2").HasException());
        REQUIRE_FALSE(ElementChild2->SetAttribute(u8"id", u8"element-id-2").HasException());
      }
    };
  }

  TEST_CASE("HTMLCollection.length and item(): the number of elements and the indexth, or null, which its "
            "indexed getter gives too",
            "[DOM][HTMLCollection][dom:interface-htmlcollection][dom:dom-htmlcollection-length]"
            "[dom:dom-htmlcollection-item]")
  {
    HTMLCollectionTestData data;
    auto &collection = *data.Collection;
    CHECK(collection.Length() == 2uz);
    CHECK(collection.Item(0uz) == data.ElementChild1);
    CHECK(collection.Item(1uz) == data.ElementChild2);
    CHECK(collection.Item(2uz) == nullptr);
    CHECK(collection[0uz] == data.ElementChild1);
    CHECK(collection[1uz] == data.ElementChild2);
    CHECK(collection[2uz] == nullptr);

    REQUIRE_FALSE(data.Element->RemoveChild(*data.ElementChild1).HasException());
    CHECK(collection.Length() == 1uz);
  }

  TEST_CASE("HTMLCollection.namedItem(): the first element with the key as its ID or name, which its named "
            "getter gives too",
            "[DOM][HTMLCollection][dom:dom-htmlcollection-nameditem-key]")
  {
    HTMLCollectionTestData data;
    auto &collection = *data.Collection;
    for (auto [key, element] : {std::pair {u8"element-name-1", data.ElementChild1.get()},
                                {u8"element-name-2", data.ElementChild2.get()},
                                {u8"element-id-1", data.ElementChild1.get()},
                                {u8"element-id-2", data.ElementChild2.get()},
                                {u8"non-existent", static_cast<TestElement *>(nullptr)}})
    {
      CHECK(collection.NamedItem(key) == element);
      CHECK(collection[key] == element);
    }
  }

  TEST_CASE("HTMLCollection.namedItem(): null for the empty string, and name only in the HTML namespace",
            "[DOM][HTMLCollection][dom:dom-htmlcollection-nameditem-key]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto root = document->CreateElement(u8"div").ReleaseValue();
    auto unnamed = document->CreateElement(u8"span").ReleaseValue();
    auto svg = document->CreateElementNS(infra::namespaces::SVG, u8"svg").ReleaseValue();
    REQUIRE_FALSE(svg->SetAttribute(u8"name", u8"n").HasException());
    REQUIRE_FALSE(svg->SetAttribute(u8"id", u8"i").HasException());
    REQUIRE_FALSE(root->AppendChild(*unnamed).HasException());
    REQUIRE_FALSE(root->AppendChild(*svg).HasException());

    auto live = CreateRef<LiveHTMLCollection>(*root, DefaultFilter);
    auto staticCollection = CreateRef<StaticHTMLCollection>(SmallElementList {unnamed, svg});
    for (HTMLCollection *collection :
         {static_cast<HTMLCollection *>(live.get()), static_cast<HTMLCollection *>(staticCollection.get())})
    {
      CHECK(collection->NamedItem(u8"") == nullptr);
      CHECK(collection->NamedItem(u8"n") == nullptr);
      CHECK(collection->NamedItem(u8"i") == svg);
    }
  }

  TEST_CASE(
    "HTMLCollection: the supported property names are the IDs and HTML names, once each, in tree order",
    "[DOM][HTMLCollection][dom:dom-htmlcollection-item]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto root = document->CreateElement(u8"div").ReleaseValue();
    auto newElement = [&](DOMStringView id, DOMStringView name)
    {
      auto element = document->CreateElement(u8"span").ReleaseValue();
      if (!id.empty())
      {
        REQUIRE_FALSE(element->SetAttribute(u8"id", DOMString(id)).HasException());
      }
      REQUIRE_FALSE(element->SetAttribute(u8"name", DOMString(name)).HasException());
      REQUIRE_FALSE(root->AppendChild(*element).HasException());
      return element;
    };
    auto first = newElement(u8"a", u8"b");
    auto second = newElement(u8"b", u8"c");
    auto third = newElement(u8"", u8"");

    auto live = CreateRef<LiveHTMLCollection>(*root, DefaultFilter);
    auto staticCollection = CreateRef<StaticHTMLCollection>(SmallElementList {first, second, third});
    CHECK(live->SupportedPropertyNames() == List<DOMString> {u8"a", u8"b", u8"c"});
    CHECK(staticCollection->SupportedPropertyNames() == List<DOMString> {u8"a", u8"b", u8"c"});
  }
}
