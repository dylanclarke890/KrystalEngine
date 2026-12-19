#include "Krystal.Web/DOM/Mixins/ParentNode.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/DOM/Collections/HTMLCollection.hpp"
#include "Krystal.Web/DOM/Collections/NodeList.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/CharacterData.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/DocumentFragment.hpp"
#include "Krystal.Web/DOM/Nodes/DocumentType.hpp"
#include "Krystal.Web/DOM/Nodes/DOMImplementation.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"

namespace krys::web::dom::tests
{
  TEST_CASE("Convert nodes into a node: strings become text, and more than one node a fragment",
            "[DOM][ParentNode][dom:interface-parentnode][dom:convert-nodes-into-a-node]")
  {
    auto document = CreateRef<HTMLDocument>();

    SECTION("returns the single node if the list contains only one node")
    {
      SECTION("element node")
      {
        List<NodeOrString> nodes;
        nodes.emplace_back(document->CreateElement(u8"div").Value());

        auto result = mixins::ParentNode::ConvertNodesIntoNode(nodes, *document);
        REQUIRE_FALSE(result.HasException());

        REQUIRE(Is<Element>(result.Value()));
        auto &element = Downcast<Element>(*result.Value());
        REQUIRE(element.TagName() == u8"DIV");
      }

      SECTION("text node")
      {
        List<NodeOrString> nodes;
        nodes.emplace_back(u8"Hello");

        auto result = mixins::ParentNode::ConvertNodesIntoNode(nodes, *document);
        REQUIRE_FALSE(result.HasException());

        auto &textNode = result.Value();
        REQUIRE(Is<krys::web::Text>(textNode));
        REQUIRE(Downcast<krys::web::Text>(*textNode).Data() == u8"Hello");
      }
    }

    SECTION("returns a DocumentFragment containing all nodes if the list contains more than one node")
    {
      List<NodeOrString> nodes;
      nodes.emplace_back(document->CreateElement(u8"div").Value());
      nodes.emplace_back(u8"Hello");

      auto result = mixins::ParentNode::ConvertNodesIntoNode(nodes, *document);
      REQUIRE_FALSE(result.HasException());

      REQUIRE(Is<DocumentFragment>(result.Value()));
      auto &fragment = Downcast<DocumentFragment>(*result.Value());

      REQUIRE(Is<Element>(fragment.FirstChild()));
      auto &element = Downcast<Element>(*fragment.FirstChild());
      REQUIRE(element.TagName() == u8"DIV");

      REQUIRE(Is<krys::web::Text>(fragment.LastChild()));
      auto &textNode = Downcast<krys::web::Text>(*fragment.LastChild());
      REQUIRE(textNode.Data() == u8"Hello");
    }
  }

  TEST_CASE("firstElementChild, lastElementChild and childElementCount: the first and last children that are "
            "elements, and how many there are",
            "[DOM][ParentNode][dom:dom-parentnode-firstelementchild][dom:dom-parentnode-lastelementchild]"
            "[dom:dom-parentnode-childelementcount]")
  {
    auto document = CreateRef<HTMLDocument>();
    Ref<Element> parent = document->CreateElement(u8"div").Value();
    auto check = [&](const Element *first, const Element *last, size_t count)
    {
      CHECK(mixins::ParentNode::FirstElementChild(*parent).get() == first);
      CHECK(mixins::ParentNode::LastElementChild(*parent).get() == last);
      CHECK(mixins::ParentNode::ChildElementCount(*parent) == count);
    };
    check(nullptr, nullptr, 0);

    REQUIRE_FALSE(parent->AppendChild(*document->CreateTextNode(u8"Hello")).HasException());
    check(nullptr, nullptr, 0);

    Ref<Element> span = document->CreateElement(u8"span").Value();
    REQUIRE_FALSE(parent->AppendChild(*span).HasException());
    check(span.get(), span.get(), 1);

    Ref<Element> p = document->CreateElement(u8"p").Value();
    REQUIRE_FALSE(parent->AppendChild(*p).HasException());
    check(span.get(), p.get(), 2);
  }

  TEST_CASE(
    "prepend(), append(), replaceChildren() and moveBefore(): the nodes, with strings as text, before "
    "the first child, after the last, or in place of all of them; or the node moved before the child",
    "[DOM][ParentNode][dom:dom-parentnode-prepend][dom:dom-parentnode-append]"
    "[dom:dom-parentnode-replacechildren][dom:dom-parentnode-movebefore]")
  {
    auto document = CreateRef<HTMLDocument>();
    Ref<Element> parent = document->CreateElement(u8"div").Value();
    Ref<Element> span = document->CreateElement(u8"span").Value();
    Ref<Element> p = document->CreateElement(u8"p").Value();
    auto lastIsText = [&](DOMStringView data)
    {
      return parent->LastChild()->NodeType() == NodeType::TEXT_NODE
             && parent->LastChild()->NodeValue() == data;
    };

    REQUIRE_FALSE(mixins::ParentNode::Append(*parent, {span, u8"text"}).HasException());
    CHECK(parent->FirstChild() == span);
    CHECK(lastIsText(u8"text"));

    REQUIRE_FALSE(mixins::ParentNode::Prepend(*parent, {p, u8"first"}).HasException());
    CHECK(parent->FirstChild() == p);
    CHECK(p->NextSibling()->NodeValue() == u8"first");
    CHECK(lastIsText(u8"text"));

    REQUIRE_FALSE(mixins::ParentNode::ReplaceChildren(*parent, {span, u8"text"}).HasException());
    CHECK(parent->FirstChild() == span);
    CHECK(lastIsText(u8"text"));
    CHECK(parent->ChildNodes()->Length() == 2u);

    REQUIRE_FALSE(mixins::ParentNode::ReplaceChildren(*parent, {p, span}).HasException());
    CHECK(parent->FirstChild() == p);
    CHECK(parent->LastChild() == span);

    REQUIRE_FALSE(mixins::ParentNode::MoveBefore(*parent, *span, p.get()).HasException());
    CHECK(parent->FirstChild() == span);
    CHECK(parent->LastChild() == p);
  }

  TEST_CASE("children: a live collection of the element children",
            "[DOM][ParentNode][dom:dom-parentnode-children]")
  {
    // Rare data is created on first use.
    auto document = CreateRef<HTMLDocument>();
    auto div = document->CreateElement(u8"div").Value();
    auto span = document->CreateElement(u8"span").Value();
    REQUIRE_FALSE(document->AppendChild(*div).HasException());
    REQUIRE_FALSE(div->AppendChild(*span).HasException());
    CHECK(document->Children()->Length() == 1u);
    CHECK(span->Children()->Length() == 0u);
    CHECK(document->CreateDocumentFragment()->Children()->Length() == 0u);

    auto children = div->Children();
    REQUIRE(children->Length() == 1u);
    REQUIRE_FALSE(div->AppendChild(*document->CreateTextNode(u8"text")).HasException());
    REQUIRE_FALSE(div->AppendChild(*document->CreateElement(u8"b").Value()).HasException());
    CHECK(children->Length() == 2u);
    CHECK(children->Item(0) == span.get());
  }

  TEST_CASE("replaceChildren(): the children being replaced don't count against the document's constraints",
            "[DOM][ParentNode][dom:dom-parentnode-replacechildren]")
  {
    auto document = CreateRef<HTMLDocument>();
    REQUIRE_FALSE(
      document->AppendChild(*document->Implementation().CreateDocumentType(u8"html", u8"", u8"").Value())
        .HasException());
    REQUIRE_FALSE(document->AppendChild(*document->CreateElement(u8"html").Value()).HasException());

    SECTION("A new document element replaces them")
    {
      auto html = document->CreateElement(u8"html").Value();
      REQUIRE_FALSE(document->ReplaceChildren({Ref<Node>(html)}).HasException());
      CHECK(document->FirstChild() == html.get());
      CHECK(document->LastChild() == html.get());
    }

    SECTION("A doctype can't come with it, as converting the nodes puts them in a fragment")
    {
      auto doctype = document->Implementation().CreateDocumentType(u8"html", u8"", u8"").Value();
      auto html = document->CreateElement(u8"html").Value();
      CHECK(document->ReplaceChildren({Ref<Node>(doctype), Ref<Node>(html)}).HasException());
    }

    SECTION("Two elements are still refused, leaving the children as they were")
    {
      auto first = document->CreateElement(u8"html").Value();
      auto second = document->CreateElement(u8"html").Value();
      CHECK(document->ReplaceChildren({Ref<Node>(first), Ref<Node>(second)}).HasException());
      CHECK(document->ChildElementCount() == 1u);
      CHECK(document->FirstChild()->NodeType() == NodeType::DOCUMENT_TYPE_NODE);
    }
  }

  TEST_CASE(
    "querySelector() and querySelectorAll(): the first or all descendants that match, as a static list",
    "[DOM][ParentNode][dom:dom-parentnode-queryselector][dom:dom-parentnode-queryselectorall]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto root = document->CreateElement(u8"div").Value();
    auto first = document->CreateElement(u8"p").Value();
    auto second = document->CreateElement(u8"p").Value();
    REQUIRE_FALSE(root->AppendChild(*first).HasException());
    REQUIRE_FALSE(root->AppendChild(*second).HasException());

    CHECK(root->QuerySelector(u8"p").Value() == first);
    CHECK(root->QuerySelector(u8"span").Value() == nullptr);
    CHECK(root->QuerySelector(u8"div").Value() == nullptr);
    CHECK(root->QuerySelector(u8"(").HasException());

    auto all = root->QuerySelectorAll(u8"p").ReleaseValue();
    REQUIRE(all->Length() == 2u);
    CHECK(all->Item(1) == second);

    // A static list doesn't change with the tree.
    REQUIRE_FALSE(root->AppendChild(*document->CreateElement(u8"p").Value()).HasException());
    CHECK(all->Length() == 2u);
  }

  template <typename T>
  concept ParentNodeMixin = requires(T &node, const T &constNode, const List<NodeOrString> &nodes,
                                     Node *optionalNode, DOMString selectors) {
    { node.Children() } -> SameType<Ref<HTMLCollection>>;
    { constNode.FirstElementChild() } -> SameType<RefPtr<const Element>>;
    { node.FirstElementChild() } -> SameType<RefPtr<Element>>;
    { constNode.LastElementChild() } -> SameType<RefPtr<const Element>>;
    { node.LastElementChild() } -> SameType<RefPtr<Element>>;
    { node.ChildElementCount() } -> SameType<size_t>;

    { node.Prepend(nodes) } -> SameType<ExceptionOr<void>>;
    { node.Append(nodes) } -> SameType<ExceptionOr<void>>;
    { node.ReplaceChildren(nodes) } -> SameType<ExceptionOr<void>>;

    { node.MoveBefore(node, optionalNode) } -> SameType<ExceptionOr<void>>;

    { node.QuerySelector(selectors) } -> SameType<ExceptionOr<RefPtr<Element>>>;
    { node.QuerySelectorAll(selectors) } -> SameType<ExceptionOr<Ref<NodeList>>>;
  };

  TEST_CASE("Mixin::ParentNode", "[HTML][Mixins][dom:interface-parentnode]")
  {
    STATIC_REQUIRE(ParentNodeMixin<Element>);
    STATIC_REQUIRE(ParentNodeMixin<Document>);
    STATIC_REQUIRE(ParentNodeMixin<DocumentFragment>);
  }
}
