#include "Krystal.Web/DOM/Traversal/NodeIterator.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web.Tests/DOM/TestElement.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/Node.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Traversal/NodeFilter.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"

namespace krys::web::dom::tests
{
  using web::tests::TextNodeFilter;

  namespace
  {
    /// @brief Checks that a step of @p iterator returns @p expected and leaves the pointer before or after
    /// it.
    void CheckIteratorStep(NodeIterator &iterator, bool forward, const Node *expected)
    {
      auto result = forward ? iterator.NextNode() : iterator.PreviousNode();
      REQUIRE_FALSE(result.HasException());
      CHECK(result.Value().get() == expected);
      CHECK(iterator.PointerBeforeReferenceNode() == !forward);
    }
  }

  TEST_CASE(
    "NodeIterator: its root and reference, initially before its root",
    "[DOM][NodeIterator][dom:interface-nodeiterator][dom:dom-nodeiterator-root]"
    "[dom:dom-nodeiterator-referencenode][dom:dom-nodeiterator-pointerbeforereferencenode]"
    "[dom:nodeiterator-reference][dom:node-pointer][dom:node-pointer-node][dom:node-pointer-pointer-before]")
  {
    TestElementFixture data;
    auto nodeIterator = data.Document->CreateNodeIterator(*data.Node, ShowAll, nullptr);
    CHECK(&nodeIterator->Root() == data.Node);
    CHECK(&nodeIterator->ReferenceNode() == data.Node);
    CHECK(nodeIterator->PointerBeforeReferenceNode());
  }

  TEST_CASE("NodeIterator.nextNode() and previousNode(): traverse its iterator collection in tree order",
            "[DOM][NodeIterator][dom:dom-nodeiterator-nextnode][dom:dom-nodeiterator-previousnode]"
            "[dom:concept-nodeiterator-traverse][dom:iterator-collection]")
  {
    TestElementFixture data;

    SECTION("root with no children")
    {
      auto nodeIterator = data.Document->CreateNodeIterator(*data.Node, ShowAll, nullptr);
      CheckIteratorStep(*nodeIterator, true, data.Node.get());
      CheckIteratorStep(*nodeIterator, true, nullptr);
      CheckIteratorStep(*nodeIterator, false, data.Node.get());
    }

    SECTION("root with children")
    {
      auto first = data.Document->CreateElement(u8"sibling1").ReleaseValue();
      auto second = data.Document->CreateElement(u8"sibling2").ReleaseValue();
      REQUIRE_FALSE(data.Node->AppendChild(*first).HasException());
      REQUIRE_FALSE(data.Node->AppendChild(*second).HasException());

      auto nodeIterator = data.Document->CreateNodeIterator(*data.Node, ShowAll, nullptr);
      CheckIteratorStep(*nodeIterator, true, data.Node.get());
      CheckIteratorStep(*nodeIterator, true, first.get());
      CheckIteratorStep(*nodeIterator, true, second.get());
      CheckIteratorStep(*nodeIterator, false, second.get());
      CheckIteratorStep(*nodeIterator, false, first.get());
      CheckIteratorStep(*nodeIterator, false, data.Node.get());
      CheckIteratorStep(*nodeIterator, false, nullptr);
    }

    SECTION("Nothing precedes the root, even when it has a previous sibling")
    {
      auto parent = CreateRef<TestElement>(*data.Document);
      REQUIRE_FALSE(parent->AppendChild(*CreateRef<TestElement>(*data.Document)).HasException());
      REQUIRE_FALSE(parent->AppendChild(*data.Node).HasException());

      auto nodeIterator = data.Document->CreateNodeIterator(*data.Node, ShowAll, nullptr);
      CHECK(nodeIterator->PreviousNode().ReleaseValue() == nullptr);
      CHECK(&nodeIterator->ReferenceNode() == data.Node.get());
    }
  }

  TEST_CASE("NodeIterator traversal: only nodes its whatToShow shows and its filter accepts are returned",
            "[DOM][NodeIterator][dom:concept-nodeiterator-traverse][dom:dom-nodeiterator-whattoshow]"
            "[dom:dom-nodeiterator-filter]")
  {
    TestElementFixture data;
    REQUIRE_FALSE(
      data.Node->AppendChild(*data.Document->CreateElement(u8"sibling1").ReleaseValue()).HasException());
    auto text = data.Document->CreateTextNode(u8"sibling2");
    REQUIRE_FALSE(data.Node->AppendChild(*text).HasException());

    auto shown = data.Document->CreateNodeIterator(*data.Node, WhatToShowFlag::SHOW_TEXT);
    CHECK(shown->WhatToShow() == WhatToShowFlag::SHOW_TEXT);

    RefPtr<NodeFilter> filter = CreateRefPtr<TextNodeFilter>();
    auto accepted = data.Document->CreateNodeIterator(*data.Node, ShowAll, RefPtr {filter});
    CHECK(accepted->Filter() == filter.get());

    for (auto *iterator : {shown.get(), accepted.get()})
    {
      CheckIteratorStep(*iterator, true, text.get());
      CheckIteratorStep(*iterator, true, nullptr);
      CheckIteratorStep(*iterator, false, text.get());
      CheckIteratorStep(*iterator, false, nullptr);
    }
  }

  TEST_CASE(
    "NodeIterator pre-remove steps: run for every iterator of the document, following its root",
    "[DOM][NodeIterator][dom:nodeiterator-pre-removing-steps][dom:nodeiterator-adjust-a-node-pointer]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto root = document->CreateElement(u8"div").ReleaseValue();
    auto first = document->CreateElement(u8"span").ReleaseValue();
    auto second = document->CreateElement(u8"span").ReleaseValue();
    REQUIRE_FALSE(root->AppendChild(*first).HasException());
    REQUIRE_FALSE(root->AppendChild(*second).HasException());
    auto iterator = document->CreateNodeIterator(*root);

    SECTION("With the pointer before the reference, it moves to the next node that isn't removed")
    {
      REQUIRE(iterator->NextNode().Value().get() == root.get());
      REQUIRE(iterator->NextNode().Value().get() == first.get());
      REQUIRE(iterator->PreviousNode().Value().get() == first.get());
      REQUIRE(iterator->PointerBeforeReferenceNode());

      REQUIRE_FALSE(first->Remove().HasException());
      CHECK(&iterator->ReferenceNode() == second.get());
      CHECK(iterator->PointerBeforeReferenceNode());
      CHECK(iterator->NextNode().Value().get() == second.get());
    }

    SECTION("After its root is adopted into another document")
    {
      auto other = CreateRef<HTMLDocument>();
      REQUIRE_FALSE(other->AdoptNode(*root).HasException());
      REQUIRE(iterator->NextNode().Value().get() == root.get());
      REQUIRE(iterator->NextNode().Value().get() == first.get());

      REQUIRE_FALSE(first->Remove().HasException());
      CHECK(&iterator->ReferenceNode() == root.get());
      CHECK(iterator->NextNode().Value().get() == second.get());
    }
  }

  namespace
  {
    /// @brief body > div#d > (b#b > "bb", i#i > (em#em, "ii"), u#u).
    struct AdjustTestData
    {
      Ref<web::Document> Document;
      Ref<Element> Body;
      Ref<Element> Div;
      Ref<Element> B;
      Ref<Element> I;
      Ref<Element> Em;
      Ref<Text> IText;
      Ref<Element> U;

      AdjustTestData()
          : Document(web::Document::ParseHTMLUnsafe(
                       *CreateRef<HTMLDocument>(),
                       u8"<!DOCTYPE html><body><div id=d><b id=b>bb</b><i id=i><em id=em></em>"
                       u8"ii</i><u id=u></u></div>")
                       .ReleaseValue()),
            Body(ShareRef(*Document->Body())), Div(ShareRef(*Document->GetElementById(u8"d"))),
            B(ShareRef(*Document->GetElementById(u8"b"))), I(ShareRef(*Document->GetElementById(u8"i"))),
            Em(ShareRef(*Document->GetElementById(u8"em"))), IText(ShareRef(Downcast<Text>(*I->LastChild()))),
            U(ShareRef(*Document->GetElementById(u8"u")))
      {
      }
    };

    /// @brief Calls a function on each node it's given, then returns a fixed result.
    class CallbackNodeFilter : public NodeFilter
    {
    public:
      Func<void(const Node &)> Callback;
      FilterResult Result {FilterResult::FILTER_SKIP};

      KRYS_NODISCARD ExceptionOr<FilterResult> AcceptNode(const Node &node) const noexcept override
      {
        Callback(node);
        return Result;
      }
    };

    /// @brief Moves the iterator forward until its reference is the node, after it.
    void AdvanceTo(NodeIterator &iterator, const Node &node)
    {
      while (&iterator.ReferenceNode() != &node || iterator.PointerBeforeReferenceNode())
      {
        REQUIRE(iterator.NextNode().ReleaseValue() != nullptr);
      }
    }
  }

  TEST_CASE("Adjust a node pointer: nothing changes when the removed node contains the root",
            "[DOM][NodeIterator][dom:nodeiterator-adjust-a-node-pointer]")
  {
    AdjustTestData data;
    auto iterator = data.Document->CreateNodeIterator(*data.I);
    AdvanceTo(*iterator, *data.Em);

    SECTION("The root's ancestor")
    {
      REQUIRE_FALSE(data.Body->RemoveChild(*data.Div).HasException());
      CHECK(&iterator->ReferenceNode() == data.Em.get());
      CHECK_FALSE(iterator->PointerBeforeReferenceNode());
      CHECK(iterator->NextNode().ReleaseValue() == data.IText.get());
    }

    SECTION("The root")
    {
      REQUIRE_FALSE(data.Div->RemoveChild(*data.I).HasException());
      CHECK(&iterator->ReferenceNode() == data.Em.get());
      CHECK_FALSE(iterator->PointerBeforeReferenceNode());
    }

    SECTION("A node that doesn't contain its reference")
    {
      REQUIRE_FALSE(data.I->RemoveChild(*data.IText).HasException());
      CHECK(&iterator->ReferenceNode() == data.Em.get());
    }
  }

  TEST_CASE("Adjust a node pointer: a pointer after a removed node moves after the node before it",
            "[DOM][NodeIterator][dom:nodeiterator-adjust-a-node-pointer]")
  {
    AdjustTestData data;
    auto iterator = data.Document->CreateNodeIterator(*data.Div);

    SECTION("Its previous sibling's last inclusive descendant")
    {
      AdvanceTo(*iterator, *data.IText);
      REQUIRE_FALSE(data.Div->RemoveChild(*data.I).HasException());
      CHECK(&iterator->ReferenceNode() == data.B->FirstChild());
      CHECK_FALSE(iterator->PointerBeforeReferenceNode());
      CHECK(iterator->NextNode().ReleaseValue() == data.U.get());
    }

    SECTION("Its parent, when it has no previous sibling")
    {
      AdvanceTo(*iterator, *data.Em);
      REQUIRE_FALSE(data.I->RemoveChild(*data.Em).HasException());
      CHECK(&iterator->ReferenceNode() == data.I.get());
      CHECK_FALSE(iterator->PointerBeforeReferenceNode());
    }
  }

  TEST_CASE("Adjust a node pointer: a pointer before a removed node moves before the next node in the root",
            "[DOM][NodeIterator][dom:nodeiterator-adjust-a-node-pointer]")
  {
    AdjustTestData data;
    auto iterator = data.Document->CreateNodeIterator(*data.Div);
    AdvanceTo(*iterator, *data.Em);
    REQUIRE(iterator->PreviousNode().ReleaseValue() == data.Em.get());
    REQUIRE(iterator->PointerBeforeReferenceNode());

    SECTION("The node after it and its descendants")
    {
      REQUIRE_FALSE(data.Div->RemoveChild(*data.I).HasException());
      CHECK(&iterator->ReferenceNode() == data.U.get());
      CHECK(iterator->PointerBeforeReferenceNode());
    }

    SECTION("Or, with no node after it in the root, after the node before it")
    {
      REQUIRE_FALSE(data.Div->RemoveChild(*data.U).HasException());
      REQUIRE_FALSE(data.Div->RemoveChild(*data.I).HasException());
      CHECK(&iterator->ReferenceNode() == data.B->FirstChild());
      CHECK_FALSE(iterator->PointerBeforeReferenceNode());
    }
  }

  TEST_CASE(
    "NodeIterator traversal: its candidate reference moves when the filter removes the node it's given",
    "[DOM][NodeIterator][dom:concept-nodeiterator-traverse][dom:nodeiterator-candidate-reference]"
    "[dom:nodeiterator-pre-removing-steps]")
  {
    AdjustTestData data;
    auto filter = CreateRef<CallbackNodeFilter>();
    auto iterator = data.Document->CreateNodeIterator(*data.Div, ShowAll, filter);
    List<const Node *> seen;
    filter->Callback = [&](const Node &node)
    {
      seen.push_back(&node);
      if (&node == data.I.get())
      {
        REQUIRE_FALSE(data.Div->RemoveChild(*data.I).HasException());
      }
    };

    SECTION("Skipped, the traversal goes on from where it was, not from inside the removed node")
    {
      CHECK(iterator->NextNode().ReleaseValue() == nullptr);
      CHECK(seen
            == List<const Node *> {data.Div.get(), data.B.get(), data.B->FirstChild(), data.I.get(),
                                   data.U.get()});
    }

    SECTION("Accepted, it becomes the reference")
    {
      filter->Result = FilterResult::FILTER_ACCEPT;
      AdvanceTo(*iterator, *data.B->FirstChild());
      CHECK(iterator->NextNode().ReleaseValue() == data.I.get());
      CHECK(&iterator->ReferenceNode() == data.B->FirstChild());
      CHECK_FALSE(iterator->PointerBeforeReferenceNode());
      CHECK(iterator->NextNode().ReleaseValue() == data.U.get());
    }
  }

  TEST_CASE("NodeIterator traversal: from inside its own filter it throws, even at the end of its collection",
            "[DOM][NodeIterator][dom:concept-nodeiterator-traverse]")
  {
    AdjustTestData data;
    auto filter = CreateRef<CallbackNodeFilter>();
    filter->Result = FilterResult::FILTER_ACCEPT;
    auto iterator = data.Document->CreateNodeIterator(*data.U, ShowAll, filter);
    filter->Callback = [](const Node &) {};
    REQUIRE(iterator->NextNode().ReleaseValue() == data.U.get());

    // Its reference is after its last node, so a traversal forward would find nothing to filter.
    Maybe<ExceptionCode> reentry;
    filter->Callback = [&](const Node &)
    {
      auto result = iterator->NextNode();
      reentry = result.HasException() ? Maybe<ExceptionCode> {result.GetException().Code()} : null;
    };
    CHECK(iterator->PreviousNode().ReleaseValue() == data.U.get());
    CHECK(reentry == ExceptionCode::InvalidStateError);
    CHECK(&iterator->ReferenceNode() == data.U.get());
    CHECK(iterator->PointerBeforeReferenceNode());
  }
}
