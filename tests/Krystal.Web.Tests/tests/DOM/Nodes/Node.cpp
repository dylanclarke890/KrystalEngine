#include "Krystal.Web/DOM/Nodes/Node.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/DOM/TestElement.hpp"
#include "Krystal.Web/DOM/Collections/NodeList.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/CDATASection.hpp"
#include "Krystal.Web/DOM/Nodes/Comment.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/DocumentType.hpp"
#include "Krystal.Web/DOM/Nodes/DOMImplementation.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/ProcessingInstruction.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Nodes/XMLDocument.hpp"
#include "Krystal.Web/DOM/Ranges/Range.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"

namespace krys::web::dom::tests
{
  namespace
  {
    struct NodeTestData
    {
      Ref<Document> Document;
      Ref<TestElement> Node;

      NodeTestData() : Document(CreateRef<web::Document>()), Node(CreateRef<TestElement>(*Document))
      {
      }
    };

    class NamespaceTestElement : public Element
    {
      KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(NamespaceTestElement);

    public:
      NamespaceTestElement(Document &document, DOMStringAtom namespacePrefix) noexcept
          : Element(document, {u8"http://a", krys::move(namespacePrefix), u8"test-element"}, {})
      {
      }
    };
  }

  TEST_CASE("Create a node: a new node belongs to the document it's created with",
            "[DOM][Node][dom:interface-node][dom:create-a-node][dom:concept-node-document]")
  {
    auto document = CreateRef<HTMLDocument>();
    CHECK(&document->NodeDocument() == document.get());
    CHECK(&document->CreateElement(u8"div").ReleaseValue()->NodeDocument() == document.get());
    CHECK(&document->CreateTextNode(u8"text")->NodeDocument() == document.get());
    CHECK(&document->CreateAttribute(u8"a").ReleaseValue()->NodeDocument() == document.get());
    CHECK(&document->CreateDocumentFragment()->NodeDocument() == document.get());
  }

  TEST_CASE(
    "Node.nodeType: each interface's constant",
    "[DOM][Node][dom:dom-node-nodetype][dom:dom-node-element_node][dom:dom-node-attribute_node]"
    "[dom:dom-node-text_node][dom:dom-node-cdata_section_node][dom:dom-node-processing_instruction_node]"
    "[dom:dom-node-comment_node][dom:dom-node-document_node][dom:dom-node-document_type_node]"
    "[dom:dom-node-document_fragment_node]")
  {
    auto document = CreateRef<XMLDocument>();
    CHECK(document->CreateElement(u8"a").ReleaseValue()->NodeType() == NodeType::ELEMENT_NODE);
    CHECK(document->CreateAttribute(u8"a").ReleaseValue()->NodeType() == NodeType::ATTRIBUTE_NODE);
    CHECK(document->CreateTextNode(u8"a")->NodeType() == NodeType::TEXT_NODE);
    CHECK(document->CreateCDATASection(u8"a").ReleaseValue()->NodeType() == NodeType::CDATA_SECTION_NODE);
    CHECK(document->CreateProcessingInstruction(u8"a", u8"b").ReleaseValue()->NodeType()
          == NodeType::PROCESSING_INSTRUCTION_NODE);
    CHECK(document->CreateComment(u8"a")->NodeType() == NodeType::COMMENT_NODE);
    CHECK(document->NodeType() == NodeType::DOCUMENT_NODE);
    CHECK(document->Implementation().CreateDocumentType(u8"a", u8"", u8"").ReleaseValue()->NodeType()
          == NodeType::DOCUMENT_TYPE_NODE);
    CHECK(document->CreateDocumentFragment()->NodeType() == NodeType::DOCUMENT_FRAGMENT_NODE);

    CHECK(std::to_underlying(NodeType::ELEMENT_NODE) == 1);
    CHECK(std::to_underlying(NodeType::ATTRIBUTE_NODE) == 2);
    CHECK(std::to_underlying(NodeType::TEXT_NODE) == 3);
    CHECK(std::to_underlying(NodeType::CDATA_SECTION_NODE) == 4);
    CHECK(std::to_underlying(NodeType::PROCESSING_INSTRUCTION_NODE) == 7);
    CHECK(std::to_underlying(NodeType::COMMENT_NODE) == 8);
    CHECK(std::to_underlying(NodeType::DOCUMENT_NODE) == 9);
    CHECK(std::to_underlying(NodeType::DOCUMENT_TYPE_NODE) == 10);
    CHECK(std::to_underlying(NodeType::DOCUMENT_FRAGMENT_NODE) == 11);
  }

  TEST_CASE("Node.nodeName: each interface's name", "[DOM][Node][dom:dom-node-nodename]")
  {
    auto document = CreateRef<XMLDocument>();
    CHECK(document->NodeName() == u8"#document");
    CHECK(CreateRef<HTMLDocument>()->NodeName() == u8"#document");
    // An element's is its qualified name, uppercased if it's an HTML element in an HTML document.
    CHECK(CreateRef<TestElement>(*CreateRef<HTMLDocument>())->NodeName() == u8"TEST-ELEMENT");
    CHECK(document->CreateAttributeNS(u8"http://example.com/ns", u8"ns:test-attr").ReleaseValue()->NodeName()
          == u8"ns:test-attr");
    CHECK(document->CreateTextNode(u8"a")->NodeName() == u8"#text");
    CHECK(document->CreateCDATASection(u8"a").ReleaseValue()->NodeName() == u8"#cdata-section");
    CHECK(document->CreateProcessingInstruction(u8"test-target", u8"b").ReleaseValue()->NodeName()
          == u8"test-target");
    CHECK(document->CreateComment(u8"a")->NodeName() == u8"#comment");
    CHECK(document->Implementation().CreateDocumentType(u8"html", u8"", u8"").ReleaseValue()->NodeName()
          == u8"html");
    CHECK(document->CreateDocumentFragment()->NodeName() == u8"#document-fragment");
  }

  TEST_CASE("Node.baseURI: the node document's base URL, serialised", "[DOM][Node][dom:dom-node-baseuri]")
  {
    SECTION("the document's URL without a base element")
    {
      auto document = CreateRef<Document>();
      auto element = CreateRef<TestElement>(*document);
      CHECK(element->BaseURI() == u8"about:blank");
      document->SetUrl(net::Url(u8"https://example.test/a/b?c"));
      CHECK(element->BaseURI() == u8"https://example.test/a/b?c");
      CHECK(document->BaseURI() == u8"https://example.test/a/b?c");
    }

    SECTION("a base element's URL")
    {
      auto context = CreateRef<HTMLDocument>();
      auto document =
        Document::ParseHTMLUnsafe(*context, u8"<!DOCTYPE html><base href='https://example.test/dir/'><p>")
          .ReleaseValue();
      CHECK(document->BaseURI() == u8"https://example.test/dir/");
    }
  }

  TEST_CASE("Connected: a node whose shadow-including root is a document",
            "[DOM][Node][dom:connected][dom:dom-node-isconnected]")
  {
    SECTION("A document and its descendants")
    {
      NodeTestData data;

      REQUIRE(data.Document->IsConnected());
      REQUIRE_FALSE(data.Node->IsConnected());

      REQUIRE_FALSE(data.Document->AppendChild(*data.Node).HasException());

      REQUIRE(data.Document->IsConnected());
      REQUIRE(data.Node->IsConnected());
    }

    SECTION("Through nested shadow hosts, until the outermost host is removed")
    {
      auto doc = CreateRef<HTMLDocument>();
      auto outerHost = doc->CreateElement(u8"div").ReleaseValue();
      auto outer = outerHost->AttachShadow({.Mode = ShadowRootMode::Open}).ReleaseValue();
      auto innerHost = doc->CreateElement(u8"div").ReleaseValue();
      REQUIRE_FALSE(outer->AppendChild(*innerHost).HasException());
      auto inner = innerHost->AttachShadow({.Mode = ShadowRootMode::Open}).ReleaseValue();
      auto child = doc->CreateElement(u8"span").ReleaseValue();
      REQUIRE_FALSE(inner->AppendChild(*child).HasException());
      CHECK_FALSE(child->IsConnected());

      REQUIRE_FALSE(doc->AppendChild(*outerHost).HasException());
      CHECK(outer->IsConnected());
      CHECK(inner->IsConnected());
      CHECK(child->IsConnected());

      REQUIRE_FALSE(outerHost->Remove().HasException());
      CHECK_FALSE(inner->IsConnected());
      CHECK_FALSE(child->IsConnected());
    }
  }

  TEST_CASE("Node.getRootNode(): the root, or the shadow-including root when composed",
            "[DOM][Node][dom:dom-node-getrootnode]")
  {
    NodeTestData data;

    REQUIRE(&data.Node->GetRootNode({.Composed = false}) == data.Node.get());
    REQUIRE(&data.Node->GetRootNode({.Composed = true}) == data.Node.get());

    REQUIRE_FALSE(data.Document->AppendChild(*data.Node).HasException());

    REQUIRE(&data.Node->GetRootNode({.Composed = false}) == data.Document.get());
    REQUIRE(&data.Node->GetRootNode({.Composed = true}) == data.Document.get());

    auto shadow = data.Node->AttachShadow({}).ReleaseValue();
    auto inShadow = CreateRef<TestElement>(*data.Document);
    REQUIRE_FALSE(shadow->AppendChild(*inShadow).HasException());
    CHECK(&inShadow->GetRootNode({.Composed = false}) == shadow.get());
    CHECK(&inShadow->GetRootNode({.Composed = true}) == data.Document.get());
  }

  TEST_CASE("Node: its document, parent, children and siblings",
            "[DOM][Node][dom:dom-node-ownerdocument][dom:dom-node-parentnode][dom:dom-node-parentelement]"
            "[dom:parent-element][dom:dom-node-haschildnodes][dom:dom-node-childnodes]"
            "[dom:concept-tree-first-child][dom:dom-node-firstchild][dom:concept-tree-last-child]"
            "[dom:dom-node-lastchild][dom:concept-tree-next-sibling][dom:concept-tree-previous-sibling]"
            "[dom:dom-node-nextsibling][dom:dom-node-previoussibling]")
  {
    NodeTestData data;
    CHECK(data.Node->OwnerDocument() == data.Document.get());
    CHECK(data.Document->OwnerDocument() == nullptr);

    // Without a parent or children.
    CHECK(data.Node->ParentNode() == nullptr);
    CHECK(data.Node->ParentElement() == nullptr);
    CHECK_FALSE(data.Node->HasChildNodes());
    CHECK_FALSE(data.Document->HasChildNodes());
    CHECK(data.Node->FirstChild() == nullptr);
    CHECK(data.Node->LastChild() == nullptr);
    CHECK(data.Node->NextSibling() == nullptr);
    CHECK(data.Node->PreviousSibling() == nullptr);
    Ref<NodeList> childNodes = data.Node->ChildNodes();
    CHECK(data.Node->ChildNodes().get() == childNodes.get());
    CHECK(childNodes->Length() == 0uz);
    CHECK(childNodes->Item(0uz) == nullptr);

    // A document is a parent node, but not a parent element.
    REQUIRE_FALSE(data.Document->AppendChild(*data.Node).HasException());
    CHECK(data.Node->ParentNode() == data.Document.get());
    CHECK(data.Node->ParentElement() == nullptr);
    CHECK(data.Document->HasChildNodes());

    auto first = CreateRef<TestElement>(*data.Document);
    auto second = CreateRef<TestElement>(*data.Document);
    auto third = CreateRef<TestElement>(*data.Document);
    REQUIRE_FALSE(data.Node->AppendChild(*first).HasException());
    CHECK(data.Node->HasChildNodes());
    CHECK(first->ParentNode() == data.Node.get());
    CHECK(first->ParentElement() == data.Node.get());
    CHECK(childNodes->Length() == 1uz);
    CHECK(childNodes->Item(0uz) == first.get());
    CHECK(childNodes->Item(1uz) == nullptr);

    REQUIRE_FALSE(data.Node->AppendChild(*third).HasException());
    REQUIRE_FALSE(data.Node->InsertBefore(*second, third.get()).HasException());
    CHECK(childNodes->Length() == 3uz);
    CHECK(childNodes->Item(0uz) == first.get());
    CHECK(childNodes->Item(1uz) == second.get());
    CHECK(childNodes->Item(2uz) == third.get());
    CHECK(data.Node->FirstChild() == first.get());
    CHECK(data.Node->LastChild() == third.get());
    CHECK(first->PreviousSibling() == nullptr);
    CHECK(first->NextSibling() == second.get());
    CHECK(second->PreviousSibling() == first.get());
    CHECK(second->NextSibling() == third.get());
    CHECK(third->PreviousSibling() == second.get());
    CHECK(third->NextSibling() == nullptr);

    // Removing a child unlinks it from its siblings.
    REQUIRE_FALSE(second->Remove().HasException());
    CHECK(first->NextSibling() == third.get());
    CHECK(third->PreviousSibling() == first.get());
    CHECK(second->NextSibling() == nullptr);
    CHECK(second->PreviousSibling() == nullptr);

    REQUIRE_FALSE(first->Remove().HasException());
    CHECK(data.Node->FirstChild() == third.get());
    CHECK(data.Node->LastChild() == third.get());
    REQUIRE_FALSE(third->Remove().HasException());
    CHECK(data.Node->FirstChild() == nullptr);
    CHECK(data.Node->LastChild() == nullptr);
  }

  TEST_CASE("Node.nodeValue and textContent: null for a document, doctype, element or fragment, and setting "
            "nodeValue does nothing",
            "[DOM][Node][dom:dom-node-nodevalue][dom:dom-node-textcontent][dom:get-text-content]"
            "[dom:set-text-content]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto doctype = document->Implementation().CreateDocumentType(u8"html", u8"", u8"").ReleaseValue();
    REQUIRE_FALSE(document->AppendChild(*doctype).HasException());
    REQUIRE_FALSE(document->AppendChild(*document->CreateElement(u8"html").ReleaseValue()).HasException());

    // Setting a document's or doctype's textContent does nothing too.
    for (Node *node : {static_cast<Node *>(document.get()), static_cast<Node *>(doctype.get())})
    {
      CHECK(node->NodeValue() == null);
      CHECK(node->TextContent() == null);
      REQUIRE_FALSE(node->NodeValue(u8"value").HasException());
      REQUIRE_FALSE(node->TextContent(u8"value").HasException());
      CHECK(node->NodeValue() == null);
      CHECK(node->TextContent() == null);
    }
    CHECK(document->ChildNodes()->Length() == 2u);

    auto element = CreateRef<TestElement>(*document);
    auto fragment = document->CreateDocumentFragment();
    for (Node *node : {static_cast<Node *>(element.get()), static_cast<Node *>(fragment.get())})
    {
      CHECK(node->NodeValue() == null);
      REQUIRE_FALSE(node->NodeValue(u8"test value").HasException());
      CHECK(node->NodeValue() == null);
      CHECK_FALSE(node->HasChildNodes());
    }
  }

  TEST_CASE("Node.normalize(): empty exclusive Text nodes go, and contiguous ones merge into the first",
            "[DOM][Node][dom:dom-node-normalize]")
  {
    NodeTestData data;
    auto text = [&](DOMString &&value)
    {
      return CreateRef<Text>(*data.Document, krys::move(value));
    };
    auto childData = [](Node &parent)
    {
      List<DOMString> values;
      for (auto *child = parent.FirstChild(); child; child = child->NextSibling())
      {
        values.push_back(child->NodeValue().value_or(child->NodeName()));
      }
      return values;
    };

    SECTION("no children")
    {
      REQUIRE_FALSE(data.Node->Normalize().HasException());
      CHECK_FALSE(data.Node->HasChildNodes());
    }

    SECTION("an empty text node is removed")
    {
      REQUIRE_FALSE(data.Node->AppendChild(*text(u8"")).HasException());
      REQUIRE_FALSE(data.Node->Normalize().HasException());
      CHECK_FALSE(data.Node->HasChildNodes());
    }

    SECTION("contiguous text nodes merge into the first")
    {
      auto first = text(u8"Hello");
      REQUIRE_FALSE(data.Node->AppendChild(*first).HasException());
      REQUIRE_FALSE(data.Node->AppendChild(*text(u8" ")).HasException());
      REQUIRE_FALSE(data.Node->AppendChild(*text(u8"world")).HasException());

      REQUIRE_FALSE(data.Node->Normalize().HasException());
      CHECK(data.Node->FirstChild() == first.get());
      CHECK(childData(*data.Node) == List<DOMString> {u8"Hello world"});
    }

    SECTION("an empty text node doesn't end the walk")
    {
      REQUIRE_FALSE(data.Node->AppendChild(*text(u8"")).HasException());
      REQUIRE_FALSE(data.Node->AppendChild(*text(u8"a")).HasException());
      REQUIRE_FALSE(data.Node->AppendChild(*text(u8"b")).HasException());
      auto inner = CreateRef<TestElement>(*data.Document);
      REQUIRE_FALSE(inner->AppendChild(*text(u8"")).HasException());
      REQUIRE_FALSE(inner->AppendChild(*text(u8"c")).HasException());
      REQUIRE_FALSE(inner->AppendChild(*text(u8"d")).HasException());
      REQUIRE_FALSE(data.Node->AppendChild(*inner).HasException());
      REQUIRE_FALSE(data.Node->AppendChild(*text(u8"e")).HasException());
      REQUIRE_FALSE(data.Node->AppendChild(*text(u8"")).HasException());

      REQUIRE_FALSE(data.Node->Normalize().HasException());
      CHECK(childData(*data.Node) == List<DOMString> {u8"ab", u8"test-element", u8"e"});
      CHECK(childData(*inner) == List<DOMString> {u8"cd"});
    }

    SECTION("CDATA sections aren't exclusive Text nodes")
    {
      auto document = CreateRef<XMLDocument>();
      auto element = document->CreateElement(u8"e").ReleaseValue();
      REQUIRE_FALSE(element->AppendChild(*document->CreateTextNode(u8"a")).HasException());
      REQUIRE_FALSE(element->AppendChild(*document->CreateCDATASection(u8"b").ReleaseValue()).HasException());
      REQUIRE_FALSE(element->AppendChild(*document->CreateTextNode(u8"c")).HasException());
      REQUIRE_FALSE(element->Normalize().HasException());
      CHECK(element->ChildNodes()->Length() == 3u);
    }

    SECTION("live ranges in the merged nodes move into the first")
    {
      auto first = text(u8"ab");
      auto second = text(u8"cd");
      auto third = text(u8"ef");
      REQUIRE_FALSE(data.Node->AppendChild(*first).HasException());
      REQUIRE_FALSE(data.Node->AppendChild(*second).HasException());
      REQUIRE_FALSE(data.Node->AppendChild(*third).HasException());

      // 6a. and 6b. Boundary points in a merged node.
      auto inText = data.Document->CreateRange();
      REQUIRE_FALSE(inText->SetStart(*second, 1).HasException());
      REQUIRE_FALSE(inText->SetEnd(*third, 2).HasException());

      // 6c. and 6d. Boundary points in the parent, before a merged node.
      auto inParent = data.Document->CreateRange();
      REQUIRE_FALSE(inParent->SetStart(*data.Node, 1).HasException());
      REQUIRE_FALSE(inParent->SetEnd(*data.Node, 2).HasException());

      REQUIRE_FALSE(data.Node->Normalize().HasException());
      CHECK(inText->StartContainer() == first.get());
      CHECK(inText->StartOffset() == 3u);
      CHECK(inText->EndContainer() == first.get());
      CHECK(inText->EndOffset() == 6u);
      CHECK(inParent->StartContainer() == first.get());
      CHECK(inParent->StartOffset() == 2u);
      CHECK(inParent->EndContainer() == first.get());
      CHECK(inParent->EndOffset() == 4u);
    }
  }

  TEST_CASE("Node.cloneNode(): a clone of the node, and of its subtree if asked, but never of a shadow root",
            "[DOM][Node][dom:dom-node-clonenode]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto element = document->CreateElement(u8"div").ReleaseValue();
    REQUIRE_FALSE(element->AppendChild(*document->CreateTextNode(u8"text")).HasException());

    auto shallow = element->CloneNode().ReleaseValue();
    CHECK(shallow.get() != element.get());
    CHECK_FALSE(shallow->HasChildNodes());

    auto deep = element->CloneNode(true).ReleaseValue();
    CHECK(deep->IsEqualNode(element.get()));

    auto shadow = element->AttachShadow({.Clonable = Clonable::Yes}).ReleaseValue();
    auto result = shadow->CloneNode(true);
    REQUIRE(result.HasException());
    CHECK(result.GetException().Code() == ExceptionCode::NotSupportedError);
  }

  TEST_CASE(
    "Node.isEqualNode() and isSameNode(): false for null, else whether the nodes are equal, or the same",
    "[DOM][Node][dom:dom-node-isequalnode][dom:dom-node-issamenode]")
  {
    NodeTestData data;
    auto equalNode = CreateRef<TestElement>(*data.Document);

    CHECK_FALSE(data.Node->IsEqualNode(nullptr));
    CHECK(data.Node->IsEqualNode(data.Node.get()));
    CHECK(data.Node->IsEqualNode(equalNode.get()));
    CHECK_FALSE(data.Node->IsEqualNode(data.Document.get()));

    CHECK_FALSE(data.Node->IsSameNode(nullptr));
    CHECK(data.Node->IsSameNode(data.Node.get()));
    CHECK_FALSE(data.Node->IsSameNode(data.Document.get()));
    CHECK_FALSE(data.Node->IsSameNode(equalNode.get()));
  }

  TEST_CASE("Node.compareDocumentPosition(): where the other node is relative to this one",
            "[DOM][Node][dom:dom-node-comparedocumentposition][dom:dom-node-document_position_disconnected]"
            "[dom:dom-node-document_position_preceding][dom:dom-node-document_position_following]"
            "[dom:dom-node-document_position_contains][dom:dom-node-document_position_contained_by]"
            "[dom:dom-node-document_position_implementation_specific]")
  {
    using enum DocumentPosition;
    using DocumentPositions = EnumSet<DocumentPosition>;

    SECTION("the same node, nodes in one tree, and disconnected nodes")
    {
      NodeTestData data;
      CHECK(data.Node->CompareDocumentPosition(*data.Node) == DocumentPositions {});

      auto first = CreateRef<TestElement>(*data.Document);
      auto second = CreateRef<TestElement>(*data.Document);
      REQUIRE_FALSE(data.Node->AppendChild(*first).HasException());
      REQUIRE_FALSE(data.Node->AppendChild(*second).HasException());
      for (auto *child : {first.get(), second.get()})
      {
        CHECK(data.Node->CompareDocumentPosition(*child)
              == DocumentPositions {DOCUMENT_POSITION_CONTAINED_BY, DOCUMENT_POSITION_FOLLOWING});
        CHECK(child->CompareDocumentPosition(*data.Node)
              == DocumentPositions {DOCUMENT_POSITION_CONTAINS, DOCUMENT_POSITION_PRECEDING});
      }
      CHECK(first->CompareDocumentPosition(*second) == DOCUMENT_POSITION_FOLLOWING);
      CHECK(second->CompareDocumentPosition(*first) == DOCUMENT_POSITION_PRECEDING);

      // Disconnected: preceding one way and following the other, consistently.
      REQUIRE_FALSE(data.Document->AppendChild(*data.Node).HasException());
      auto disconnected = CreateRef<TestElement>(*data.Document);
      auto forward = data.Node->CompareDocumentPosition(*disconnected);
      auto backward = disconnected->CompareDocumentPosition(*data.Node);
      for (auto position : {forward, backward})
      {
        CHECK(
          position.ContainsAll({DOCUMENT_POSITION_DISCONNECTED, DOCUMENT_POSITION_IMPLEMENTATION_SPECIFIC}));
        CHECK(position.contains(DOCUMENT_POSITION_PRECEDING)
              != position.contains(DOCUMENT_POSITION_FOLLOWING));
      }
      CHECK(forward.contains(DOCUMENT_POSITION_PRECEDING) != backward.contains(DOCUMENT_POSITION_PRECEDING));
    }

    SECTION("attributes")
    {
      auto document = CreateRef<HTMLDocument>();
      auto element = document->CreateElement(u8"div").ReleaseValue();
      auto child = document->CreateElement(u8"span").ReleaseValue();
      REQUIRE_FALSE(element->AppendChild(*child).HasException());
      REQUIRE_FALSE(element->SetAttribute(u8"a", u8"1").HasException());
      REQUIRE_FALSE(element->SetAttribute(u8"b", u8"2").HasException());
      auto a = element->GetAttributeNode(u8"a");
      auto b = element->GetAttributeNode(u8"b");

      // 5b. Two attributes of the same element: by their order in its attribute list.
      CHECK(b->CompareDocumentPosition(*a)
            == DocumentPositions {DOCUMENT_POSITION_IMPLEMENTATION_SPECIFIC, DOCUMENT_POSITION_PRECEDING});
      CHECK(a->CompareDocumentPosition(*b)
            == DocumentPositions {DOCUMENT_POSITION_IMPLEMENTATION_SPECIFIC, DOCUMENT_POSITION_FOLLOWING});

      // 7. and 8. An attribute is inside its element, and before its element's children.
      CHECK(a->CompareDocumentPosition(*element)
            == DocumentPositions {DOCUMENT_POSITION_CONTAINS, DOCUMENT_POSITION_PRECEDING});
      CHECK(element->CompareDocumentPosition(*a)
            == DocumentPositions {DOCUMENT_POSITION_CONTAINED_BY, DOCUMENT_POSITION_FOLLOWING});
      CHECK(a->CompareDocumentPosition(*child) == DOCUMENT_POSITION_FOLLOWING);
      CHECK(child->CompareDocumentPosition(*a) == DOCUMENT_POSITION_PRECEDING);
    }

    SECTION("attributes without an element are disconnected, consistently")
    {
      auto document = CreateRef<HTMLDocument>();
      auto a = document->CreateAttribute(u8"a").ReleaseValue();
      auto b = document->CreateAttribute(u8"b").ReleaseValue();
      auto element = document->CreateElement(u8"div").ReleaseValue();

      for (auto [first, second] : {std::pair<Node *, Node *> {a.get(), b.get()}, {a.get(), element.get()}})
      {
        auto forward = first->CompareDocumentPosition(*second);
        auto backward = second->CompareDocumentPosition(*first);
        CHECK(
          forward.ContainsAll({DOCUMENT_POSITION_DISCONNECTED, DOCUMENT_POSITION_IMPLEMENTATION_SPECIFIC}));
        CHECK(
          backward.ContainsAll({DOCUMENT_POSITION_DISCONNECTED, DOCUMENT_POSITION_IMPLEMENTATION_SPECIFIC}));
        CHECK(forward.contains(DOCUMENT_POSITION_PRECEDING)
              == backward.contains(DOCUMENT_POSITION_FOLLOWING));
        CHECK(forward.contains(DOCUMENT_POSITION_PRECEDING) != forward.contains(DOCUMENT_POSITION_FOLLOWING));
      }
    }
  }

  TEST_CASE("Node.contains(): whether the other node is an inclusive descendant",
            "[DOM][Node][dom:dom-node-contains]")
  {
    NodeTestData data;
    auto grandchild = CreateRef<TestElement>(*data.Document);

    CHECK_FALSE(data.Node->Contains(nullptr));
    CHECK(data.Node->Contains(data.Node.get()));
    CHECK_FALSE(data.Node->Contains(data.Document.get()));
    CHECK_FALSE(data.Document->Contains(data.Node.get()));
    CHECK_FALSE(data.Node->Contains(grandchild.get()));
    CHECK_FALSE(data.Document->Contains(grandchild.get()));

    REQUIRE_FALSE(data.Document->AppendChild(*data.Node).HasException());
    REQUIRE_FALSE(data.Node->AppendChild(*grandchild).HasException());

    CHECK(data.Document->Contains(data.Node.get()));
    CHECK(data.Node->Contains(grandchild.get()));
    CHECK(data.Document->Contains(grandchild.get()));
    CHECK_FALSE(grandchild->Contains(data.Node.get()));
    CHECK_FALSE(grandchild->Contains(data.Document.get()));
    CHECK_FALSE(data.Node->Contains(data.Document.get()));
  }

  TEST_CASE("Node.lookupPrefix(): null for no namespace, else located from the relevant element",
            "[DOM][Node][dom:dom-node-lookupprefix]")
  {
    NodeTestData data;
    auto prefixed = CreateRef<NamespaceTestElement>(*data.Document, u8"testprefix");

    // A null or empty namespace has no prefix.
    CHECK(prefixed->LookupPrefix(null) == null);
    CHECK(prefixed->LookupPrefix(DOMStringAtom::Empty()) == null);

    // An element's own prefix, if it has one and its namespace matches.
    CHECK(prefixed->LookupPrefix(u8"http://a") == u8"testprefix");
    CHECK(prefixed->LookupPrefix(u8"http://b") == null);
    CHECK(CreateRef<NamespaceTestElement>(*data.Document, null)->LookupPrefix(u8"http://a") == null);

    // A document's document element's, if it has one.
    CHECK(data.Document->LookupPrefix(u8"foo") == null);
    auto documentElement = CreateRef<NamespaceTestElement>(*data.Document, u8"testprefix");
    REQUIRE_FALSE(data.Document->AppendChild(*documentElement).HasException());
    CHECK(data.Document->LookupPrefix(u8"http://a") == u8"testprefix");

    // None for a fragment or doctype.
    CHECK(data.Document->CreateDocumentFragment()->LookupPrefix(u8"foo") == null);
    CHECK(data.Document->Implementation()
            .CreateDocumentType(u8"test", u8"", u8"")
            .ReleaseValue()
            ->LookupPrefix(u8"foo")
          == null);

    // An attribute's element's, if it has one.
    auto attr = data.Document->CreateAttribute(u8"test").ReleaseValue();
    CHECK(attr->LookupPrefix(u8"foo") == null);
    REQUIRE_FALSE(prefixed->SetAttributeNode(*attr).HasException());
    CHECK(attr->LookupPrefix(u8"http://a") == u8"testprefix");

    // Any other node's parent element's, if it has one.
    auto textNode = CreateRef<Text>(*data.Document, u8"");
    CHECK(textNode->LookupPrefix(u8"foo") == null);
    REQUIRE_FALSE(prefixed->AppendChild(*textNode).HasException());
    CHECK(textNode->LookupPrefix(u8"http://a") == u8"testprefix");
  }

  TEST_CASE("Node.lookupNamespaceURI() and isDefaultNamespace(): the empty prefix or namespace is null",
            "[DOM][Node][dom:dom-node-lookupnamespaceuri][dom:dom-node-isdefaultnamespace]")
  {
    NodeTestData data;
    auto unprefixed = CreateRef<NamespaceTestElement>(*data.Document, null);
    CHECK(unprefixed->LookupNamespaceURI(DOMStringAtom::Empty()) == u8"http://a");
    CHECK(unprefixed->LookupNamespaceURI(null) == u8"http://a");
    CHECK(unprefixed->LookupNamespaceURI(u8"other") == null);
    CHECK(unprefixed->IsDefaultNamespace(u8"http://a"));
    CHECK_FALSE(unprefixed->IsDefaultNamespace(DOMStringAtom::Empty()));

    auto prefixed = CreateRef<NamespaceTestElement>(*data.Document, u8"testprefix");
    CHECK_FALSE(prefixed->IsDefaultNamespace(u8"foo"));
    CHECK_FALSE(prefixed->IsDefaultNamespace(u8"http://a"));
    CHECK(prefixed->IsDefaultNamespace(null));
    CHECK(prefixed->IsDefaultNamespace(DOMStringAtom::Empty()));
  }

  TEST_CASE("Node.insertBefore(), appendChild(), replaceChild() and removeChild(): pre-insert, append, "
            "replace or pre-remove, returning the node or the replaced child",
            "[DOM][Node][dom:dom-node-insertbefore][dom:dom-node-appendchild][dom:dom-node-replacechild]"
            "[dom:dom-node-removechild]")
  {
    NodeTestData data;
    auto first = CreateRef<TestElement>(*data.Document);
    auto second = CreateRef<TestElement>(*data.Document);
    auto third = CreateRef<TestElement>(*data.Document);

    CHECK(&data.Node->InsertBefore(*second, nullptr).Value() == second.get());
    CHECK(&data.Node->InsertBefore(*first, second.get()).Value() == first.get());
    CHECK(&data.Node->AppendChild(*third).Value() == third.get());
    CHECK(data.Node->FirstChild() == first.get());
    CHECK(data.Node->LastChild() == third.get());

    auto replacement = CreateRef<TestElement>(*data.Document);
    CHECK(&data.Node->ReplaceChild(*replacement, *third).Value() == third.get());
    CHECK(data.Node->LastChild() == replacement.get());
    CHECK(third->ParentNode() == nullptr);

    CHECK(&data.Node->RemoveChild(*first).Value() == first.get());
    CHECK(data.Node->FirstChild() == second.get());

    // A node that can't have children throws as the validity checks do; so does removing a non-child.
    auto text = data.Document->CreateTextNode(u8"text");
    CHECK(text->InsertBefore(*CreateRef<TestElement>(*data.Document), nullptr)
          == ExceptionCode::HierarchyRequestError);
    CHECK(text->AppendChild(*CreateRef<TestElement>(*data.Document)) == ExceptionCode::HierarchyRequestError);
    CHECK(text->ReplaceChild(*first, *second) == ExceptionCode::HierarchyRequestError);
    CHECK(data.Node->RemoveChild(*first) == ExceptionCode::NotFoundError);
    CHECK(text->RemoveChild(*first) == ExceptionCode::NotFoundError);
  }

  TEST_CASE("Introduction to the DOM: markup goes in, a tree of nodes comes out",
            "[DOM][Node][dom:introduction-to-the-dom]")
  {
    auto context = CreateRef<HTMLDocument>();
    auto result = Document::ParseHTMLUnsafe(*context, u8"<!DOCTYPE html>\n"
                                                      u8"<html class=e>\n"
                                                      u8" <head><title>Aliens?</title></head>\n"
                                                      u8" <body>Why yes.</body>\n"
                                                      u8"</html>");
    REQUIRE_FALSE(result.HasException());

    // Each node on a line, indented by its depth: its name, then an element's class or a text's data.
    DOMString tree;
    Func<void(const Node &, uint32)> dump = [&](const Node &node, uint32 depth)
    {
      tree += DOMString(depth * 2, u8' ') + node.NodeName();
      if (auto *element = DynamicDowncast<Element>(node); element && element->HasAttribute(u8"class"))
      {
        tree += u8" class=\"" + *element->GetAttribute(u8"class") + u8"\"";
      }
      if (auto value = node.NodeValue())
      {
        tree += u8" " + *value;
      }
      tree += u8"|";
      for (auto *child = node.FirstChild(); child; child = child->NextSibling())
      {
        dump(*child, depth + 1);
      }
    };
    dump(*result.Value(), 0);

    CHECK(tree
          == u8"#document|"
             u8"  html|"
             u8"  HTML class=\"e\"|"
             u8"    HEAD|"
             u8"      TITLE|"
             u8"        #text Aliens?|"
             u8"    #text \n |"
             u8"    BODY|"
             u8"      #text Why yes.\n|");
  }
}
