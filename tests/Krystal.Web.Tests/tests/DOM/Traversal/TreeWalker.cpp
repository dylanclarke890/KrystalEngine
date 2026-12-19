#include "Krystal.Web/DOM/Traversal/TreeWalker.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Traversal/NodeFilter.hpp"

namespace krys::web::dom::tests
{
  using web::tests::TextNodeFilter;

  namespace
  {
    /// @brief div#d > (b#b > "bb", i#i > (em#em > "e", "ii"), u#u), in a body.
    struct WalkTestData
    {
      Ref<web::Document> Document;
      Ref<Element> Div;
      Ref<Element> B;
      Ref<Element> I;
      Ref<Element> Em;
      Ref<Element> U;
      Node *BText;
      Node *EmText;
      Node *IText;

      WalkTestData()
          : Document(web::Document::ParseHTMLUnsafe(
                       *CreateRef<HTMLDocument>(),
                       u8"<!DOCTYPE html><body><div id=d><b id=b>bb</b><i id=i><em id=em>e</em>"
                       u8"ii</i><u id=u></u></div>")
                       .ReleaseValue()),
            Div(ShareRef(*Document->GetElementById(u8"d"))), B(ShareRef(*Document->GetElementById(u8"b"))),
            I(ShareRef(*Document->GetElementById(u8"i"))), Em(ShareRef(*Document->GetElementById(u8"em"))),
            U(ShareRef(*Document->GetElementById(u8"u"))), BText(B->FirstChild()), EmText(Em->FirstChild()),
            IText(I->LastChild())
      {
      }
    };

    /// @brief Returns what its function returns for each node.
    class FunctionNodeFilter : public NodeFilter
    {
    public:
      Func<FilterResult(const Node &)> Function;

      explicit FunctionNodeFilter(Func<FilterResult(const Node &)> function) noexcept
          : Function(krys::move(function))
      {
      }

      KRYS_NODISCARD ExceptionOr<FilterResult> AcceptNode(const Node &node) const noexcept override
      {
        return Function(node);
      }
    };

    Ref<TreeWalker> CreateWalker(WalkTestData &data, Node &root, Func<FilterResult(const Node &)> function)
    {
      return data.Document->CreateTreeWalker(root, ShowAll,
                                             CreateRefPtr<FunctionNodeFilter>(krys::move(function)));
    }
  }

  TEST_CASE(
    "TreeWalker: its root, whatToShow and filter, starting at its root",
    "[DOM][TreeWalker][dom:interface-treewalker][dom:dom-treewalker-root][dom:dom-treewalker-currentnode]"
    "[dom:dom-treewalker-whattoshow][dom:dom-treewalker-filter][dom:concept-traverse-children]"
    "[dom:concept-traverse-siblings]")
  {
    WalkTestData data;
    auto all = data.Document->CreateTreeWalker(*data.Div, ShowAll, nullptr);
    CHECK(&all->Root() == data.Div.get());
    CHECK(&all->CurrentNode() == data.Div.get());

    // Only the nodes whatToShow shows are returned...
    auto elements = data.Document->CreateTreeWalker(*data.I, WhatToShowFlag::SHOW_ELEMENT, nullptr);
    CHECK(elements->WhatToShow() == WhatToShowFlag::SHOW_ELEMENT);
    CHECK(elements->FirstChild().ReleaseValue() == data.Em.get());
    CHECK(elements->NextSibling().ReleaseValue() == nullptr);

    // ... and that its filter accepts.
    auto filter = CreateRef<TextNodeFilter>();
    auto texts = data.Document->CreateTreeWalker(*data.B, ShowAll, filter);
    CHECK(texts->Filter() == filter.get());
    CHECK(texts->FirstChild().ReleaseValue() == data.BText);
    CHECK(texts->NextSibling().ReleaseValue() == nullptr);
  }

  TEST_CASE(
    "TreeWalker: moving to children, siblings and parents with no filter",
    "[DOM][TreeWalker][dom:dom-treewalker-firstchild][dom:dom-treewalker-lastchild]"
    "[dom:dom-treewalker-nextsibling][dom:dom-treewalker-previoussibling][dom:dom-treewalker-parentnode]")
  {
    WalkTestData data;
    auto walker = data.Document->CreateTreeWalker(*data.Div, ShowAll, nullptr);
    CHECK(walker->FirstChild().ReleaseValue() == data.B.get());
    CHECK(&walker->CurrentNode() == data.B.get());
    CHECK(walker->NextSibling().ReleaseValue() == data.I.get());
    CHECK(walker->PreviousSibling().ReleaseValue() == data.B.get());
    CHECK(walker->ParentNode().ReleaseValue() == data.Div.get());
    CHECK(walker->LastChild().ReleaseValue() == data.U.get());
  }

  TEST_CASE("TreeWalker.currentNode: setting it moves the walker to any node, even outside its root",
            "[DOM][TreeWalker][dom:dom-treewalker-currentnode][dom:treewalker-current]")
  {
    WalkTestData data;
    auto walker = data.Document->CreateTreeWalker(*data.I);
    walker->CurrentNode(*data.B);
    CHECK(&walker->CurrentNode() == data.B.get());
    CHECK(walker->NextNode().ReleaseValue() == data.BText);
  }

  TEST_CASE("TreeWalker.parentNode(): the closest ancestor the filter accepts, up to its root",
            "[DOM][TreeWalker][dom:dom-treewalker-parentnode]")
  {
    WalkTestData data;
    auto walker = CreateWalker(
      data, *data.Div, [&](const Node &node)
      { return &node == data.Em.get() ? FilterResult::FILTER_REJECT : FilterResult::FILTER_ACCEPT; });
    walker->CurrentNode(*data.EmText);
    CHECK(walker->ParentNode().ReleaseValue() == data.I.get());
    CHECK(walker->ParentNode().ReleaseValue() == data.Div.get());
    CHECK(walker->ParentNode().ReleaseValue() == nullptr);
    CHECK(&walker->CurrentNode() == data.Div.get());

    // Not past its root, even when the filter rejects it.
    auto rejectingRoot = CreateWalker(
      data, *data.I, [&](const Node &node)
      { return &node == data.I.get() ? FilterResult::FILTER_REJECT : FilterResult::FILTER_ACCEPT; });
    rejectingRoot->CurrentNode(*data.Em);
    CHECK(rejectingRoot->ParentNode().ReleaseValue() == nullptr);
    CHECK(&rejectingRoot->CurrentNode() == data.Em.get());
  }

  TEST_CASE(
    "TreeWalker.firstChild() and lastChild(): skipped nodes' children are searched, rejected ones' aren't",
    "[DOM][TreeWalker][dom:concept-traverse-children][dom:dom-treewalker-firstchild]"
    "[dom:dom-treewalker-lastchild]")
  {
    WalkTestData data;

    SECTION("firstChild()")
    {
      auto walker =
        CreateWalker(data, *data.Div,
                     [&](const Node &node)
                     {
                       if (&node == data.B.get())
                       {
                         return FilterResult::FILTER_REJECT;
                       }
                       return &node == data.I.get() ? FilterResult::FILTER_SKIP : FilterResult::FILTER_ACCEPT;
                     });
      CHECK(walker->FirstChild().ReleaseValue() == data.Em.get());
      CHECK(&walker->CurrentNode() == data.Em.get());
    }

    SECTION("lastChild()")
    {
      auto walker = CreateWalker(data, *data.Div,
                                 [](const Node &node)
                                 {
                                   return (node.NodeType() == NodeType::ELEMENT_NODE)
                                            ? FilterResult::FILTER_SKIP
                                            : FilterResult::FILTER_ACCEPT;
                                 });
      CHECK(walker->LastChild().ReleaseValue() == data.IText);
    }

    SECTION("Nothing accepted: it stops at the current node, leaving it unchanged")
    {
      auto walker = CreateWalker(data, *data.Div,
                                 [](const Node &node)
                                 {
                                   return (node.NodeType() == NodeType::ELEMENT_NODE)
                                            ? FilterResult::FILTER_SKIP
                                            : FilterResult::FILTER_REJECT;
                                 });
      walker->CurrentNode(*data.I);
      CHECK(walker->FirstChild().ReleaseValue() == nullptr);
      CHECK(&walker->CurrentNode() == data.I.get());
    }
  }

  TEST_CASE(
    "TreeWalker.nextSibling() and previousSibling(): into skipped siblings, and out of skipped parents",
    "[DOM][TreeWalker][dom:concept-traverse-siblings][dom:dom-treewalker-nextsibling]"
    "[dom:dom-treewalker-previoussibling]")
  {
    WalkTestData data;
    FilterResult forI = FilterResult::FILTER_SKIP;
    auto walker = CreateWalker(data, *data.Div,
                               [&](const Node &node)
                               {
                                 if (&node == data.I.get())
                                 {
                                   return forI;
                                 }
                                 return (node.NodeType() == NodeType::ELEMENT_NODE)
                                          ? FilterResult::FILTER_ACCEPT
                                          : FilterResult::FILTER_REJECT;
                               });

    SECTION("A skipped sibling's children are its siblings")
    {
      walker->CurrentNode(*data.B);
      CHECK(walker->NextSibling().ReleaseValue() == data.Em.get());
      walker->CurrentNode(*data.U);
      CHECK(walker->PreviousSibling().ReleaseValue() == data.Em.get());
    }

    SECTION("A rejected sibling's aren't")
    {
      forI = FilterResult::FILTER_REJECT;
      walker->CurrentNode(*data.B);
      CHECK(walker->NextSibling().ReleaseValue() == data.U.get());
    }

    SECTION("Past the last child of a skipped parent, its parent's siblings")
    {
      walker->CurrentNode(*data.Em);
      CHECK(walker->NextSibling().ReleaseValue() == data.U.get());
    }

    SECTION("But not of an accepted parent")
    {
      forI = FilterResult::FILTER_ACCEPT;
      walker->CurrentNode(*data.Em);
      CHECK(walker->NextSibling().ReleaseValue() == nullptr);
      CHECK(&walker->CurrentNode() == data.Em.get());
    }

    SECTION("The root has none")
    {
      CHECK(walker->NextSibling().ReleaseValue() == nullptr);
    }
  }

  TEST_CASE("TreeWalker.previousNode() and nextNode(): in tree order within its root",
            "[DOM][TreeWalker][dom:dom-treewalker-previousnode][dom:dom-treewalker-nextnode]")
  {
    WalkTestData data;
    auto walker = data.Document->CreateTreeWalker(*data.Div);
    List<Node *> order {data.B.get(), data.BText, data.I.get(), data.Em.get(),
                        data.EmText,  data.IText, data.U.get()};
    for (auto *node : order)
    {
      CHECK(walker->NextNode().ReleaseValue() == node);
    }
    CHECK(walker->NextNode().ReleaseValue() == nullptr);

    for (auto it = order.rbegin() + 1; it != order.rend(); ++it)
    {
      CHECK(walker->PreviousNode().ReleaseValue() == *it);
    }
    CHECK(walker->PreviousNode().ReleaseValue() == data.Div.get());
    CHECK(walker->PreviousNode().ReleaseValue() == nullptr);

    SECTION("Rejected nodes' descendants are passed over")
    {
      auto rejecting = CreateWalker(
        data, *data.Div, [&](const Node &node)
        { return &node == data.I.get() ? FilterResult::FILTER_REJECT : FilterResult::FILTER_ACCEPT; });
      rejecting->CurrentNode(*data.BText);
      CHECK(rejecting->NextNode().ReleaseValue() == data.U.get());
      CHECK(rejecting->PreviousNode().ReleaseValue() == data.BText);
    }

    SECTION("Skipped nodes' descendants aren't")
    {
      auto skipping = CreateWalker(
        data, *data.Div, [&](const Node &node)
        { return &node == data.I.get() ? FilterResult::FILTER_SKIP : FilterResult::FILTER_ACCEPT; });
      skipping->CurrentNode(*data.BText);
      CHECK(skipping->NextNode().ReleaseValue() == data.Em.get());
      skipping->CurrentNode(*data.Em);
      CHECK(skipping->PreviousNode().ReleaseValue() == data.BText);
    }
  }

  TEST_CASE("TreeWalker.nextNode(): from a node outside its root with nothing after it, null",
            "[DOM][TreeWalker][dom:dom-treewalker-nextnode]")
  {
    WalkTestData data;
    auto walker = data.Document->CreateTreeWalker(*data.B);
    // <u> has no children and neither it nor its ancestors have a next sibling, and <b> isn't one of them.
    walker->CurrentNode(*data.U);
    CHECK(walker->NextNode().ReleaseValue() == nullptr);
    CHECK(&walker->CurrentNode() == data.U.get());
  }
}
