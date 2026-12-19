#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/DOM/TestElement.hpp"
#include "Krystal.Web/DOM/MutationObserver/MutationObserver.hpp"
#include "Krystal.Web/DOM/MutationObserver/MutationRecord.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"

namespace krys::web::dom::tests
{
  TEST_CASE("Create an attribute: the document, qualified name and value it's given, with no element",
            "[DOM][Attr][dom:create-an-attribute][dom:interface-attr][dom:concept-attribute]"
            "[dom:concept-attribute-element]")
  {
    TestElementFixture data;
    auto attr = data.Document->CreateAttributeNS(u8"urn:x", u8"x:a").ReleaseValue();
    CHECK(&attr->NodeDocument() == data.Document.get());
    CHECK(attr->Value().empty());
    CHECK(attr->OwnerElement() == nullptr);
    CHECK_FALSE(attr->HasChildNodes());

    // One created by setAttribute() is given its value.
    REQUIRE_FALSE(data.Node->SetAttribute(u8"b", u8"value").HasException());
    CHECK(data.Node->GetAttributeNode(u8"b")->Value() == u8"value");
  }

  TEST_CASE("Attr: namespaceURI, prefix, localName and name are its qualified name and its parts",
            "[DOM][Attr][dom:dom-attr-namespaceuri][dom:dom-attr-prefix][dom:dom-attr-localname]"
            "[dom:dom-attr-name][dom:concept-attribute-namespace][dom:concept-attribute-namespace-prefix]"
            "[dom:concept-attribute-local-name][dom:concept-attribute-qualified-name]"
            "[dom:concept-named-attribute]")
  {
    TestElementFixture data;

    SECTION("With a prefix, the name is the prefix, a colon and the local name")
    {
      auto attr =
        data.Document->CreateAttributeNS(u8"http://example.com/ns", u8"ns:test-attr").ReleaseValue();
      CHECK(attr->NamespaceURI() == u8"http://example.com/ns");
      CHECK(attr->Prefix() == u8"ns");
      CHECK(attr->LocalName() == u8"test-attr");
      CHECK(attr->Name() == u8"ns:test-attr");
    }

    SECTION("Without one, the name is the local name")
    {
      auto attr = data.Document->CreateAttributeNS(u8"http://example.com/ns", u8"test-attr").ReleaseValue();
      CHECK(attr->Prefix() == null);
      CHECK(attr->Name() == u8"test-attr");
    }

    SECTION("A named attribute has no namespace or prefix")
    {
      auto attr = data.Document->CreateAttribute(u8"test-attr").ReleaseValue();
      CHECK(attr->NamespaceURI() == null);
      CHECK(attr->Prefix() == null);
      CHECK(attr->LocalName() == u8"test-attr");
    }
  }

  TEST_CASE(
    "Attr.value: its value, which is set as an existing attribute value",
    "[DOM][Attr][dom:dom-attr-value][dom:concept-attribute-value][dom:set-an-existing-attribute-value]")
  {
    TestElementFixture data;
    auto attr = data.Document->CreateAttribute(u8"test-attr").ReleaseValue();

    SECTION("Without an element, it's just set")
    {
      attr->Value(u8"test-value");
      CHECK(attr->Value() == u8"test-value");
    }

    SECTION("With an element, the attribute is changed")
    {
      REQUIRE_FALSE(data.Node->SetAttributeNode(*attr).HasException());
      auto observer =
        CreateRef<MutationObserver>([](const List<Ref<MutationRecord>> &, MutationObserver &) {});
      REQUIRE_FALSE(
        observer->Observe(*data.Node, MutationObserverInit {.Attributes = true, .AttributeOldValue = true})
          .HasException());

      attr->Value(u8"test-value");
      CHECK(data.Node->GetAttribute(u8"test-attr") == u8"test-value");
      auto records = observer->TakeRecords();
      REQUIRE(records.size() == 1uz);
      CHECK(records[0]->AttributeName() == u8"test-attr");
      CHECK(records[0]->OldValue() == u8"");
    }
  }

  TEST_CASE("Attr.ownerElement, specified, nodeValue and textContent: its element, always true, and its "
            "value, which setting either sets",
            "[DOM][Attr][dom:dom-attr-ownerelement][dom:dom-attr-specified][dom:dom-node-nodevalue]"
            "[dom:dom-node-textcontent][dom:get-text-content][dom:set-text-content]")
  {
    TestElementFixture data;
    auto attr = data.Document->CreateAttribute(u8"test-attr").ReleaseValue();
    CHECK(attr->OwnerElement() == nullptr);
    CHECK(attr->Specified());
    CHECK(attr->NodeValue() == u8"");
    CHECK(attr->TextContent() == u8"");

    REQUIRE_FALSE(data.Node->SetAttributeNode(*attr).HasException());
    CHECK(attr->OwnerElement() == data.Node.get());
    CHECK(attr->Specified());
    REQUIRE_FALSE(attr->NodeValue(u8"test-value").HasException());
    CHECK(attr->NodeValue() == u8"test-value");
    CHECK(data.Node->GetAttribute(u8"test-attr") == u8"test-value");
    REQUIRE_FALSE(attr->TextContent(u8"other").HasException());
    CHECK(attr->TextContent() == u8"other");
    CHECK(data.Node->GetAttribute(u8"test-attr") == u8"other");

    REQUIRE_FALSE(data.Node->RemoveAttributeNode(*attr).HasException());
    CHECK(attr->OwnerElement() == nullptr);
  }
}
