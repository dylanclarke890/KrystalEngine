#include "Krystal.Web/SelectionApi/Selection.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web/Dom/Events/Event.hpp"
#include "Krystal.Web/Dom/Events/EventListener.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/DocumentType.hpp"
#include "Krystal.Web/Dom/Nodes/DOMImplementation.hpp"
#include "Krystal.Web/Dom/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/Dom/Nodes/Text.hpp"
#include "Krystal.Web/Dom/Ranges/Range.hpp"
#include "Krystal.Web/Dom/Ranges/StaticRange.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Html/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Web/Page/Frame.hpp"

namespace krys::web::tests
{
  namespace
  {
    /// @brief Counts the events it hears.
    struct EventCounter : public EventListenerCallback
    {
      int32 Count {0};

      void HandleEvent(Event &) noexcept override
      {
        ++Count;
      }
    };

    struct DOMSelectionFixture : PaintFixture
    {
      explicit DOMSelectionFixture(utf8_stringview markup) noexcept
          : PaintFixture(u8"<!DOCTYPE html><style>body{margin:0;font:10px/20px sans-serif}</style>"
                           + utf8_string(markup),
                         {400, 300})
      {
        (void)Document->UpdateLayout();
      }

      ~DOMSelectionFixture() noexcept
      {
        Document->Selection().DisassociateLiveRange();
        html::EventLoop::Current().RunUntilIdle();
      }

      KRYS_NODISCARD Selection &Selection() noexcept
      {
        return *Document->GetSelection();
      }

      KRYS_NODISCARD Text &TextIn(DOMStringView id) noexcept
      {
        return Downcast<Text>(*ById(id).FirstChild());
      }
    };
  }

  TEST_CASE_METHOD(
    css::tests::ValueFixture, "Selection: attributes",
    "[SelectionApi][Selection][selection-api:definition][selection-api:dom-selection-anchornode]"
    "[selection-api:dom-selection-anchoroffset][selection-api:dom-selection-focusnode]"
    "[selection-api:dom-selection-focusoffset][selection-api:dom-selection-iscollapsed]"
    "[selection-api:dom-selection-rangecount][selection-api:dom-selection-type]"
    "[selection-api:dom-selection-direction][selection-api:dom-selection-containsnode]"
    "[selection-api:dom-selection-stringifier][selection-api:dom-document-getselection]")
  {
    DOMSelectionFixture fixture(u8"<p id=a>The quick brown fox</p><p id=b>jumps</p>");
    auto &selection = fixture.Selection();
    auto &text = fixture.TextIn(u8"a");
    auto &second = fixture.TextIn(u8"b");

    // The same object every time.
    CHECK(fixture.Document->GetSelection() == &selection);

    CHECK(selection.Type() == u8"None");
    CHECK(selection.Direction() == u8"none");
    CHECK(selection.RangeCount() == 0);
    CHECK(!selection.AnchorNode());
    CHECK(selection.IsCollapsed());
    CHECK(selection.ToString().empty());

    REQUIRE(!selection.SetBaseAndExtent(text, 4, text, 9).HasException());
    CHECK(selection.Type() == u8"Range");
    CHECK(selection.Direction() == u8"forward");
    CHECK(selection.AnchorNode().get() == &text);
    CHECK(selection.AnchorOffset() == 4);
    CHECK(selection.FocusNode().get() == &text);
    CHECK(selection.FocusOffset() == 9);
    CHECK(!selection.IsCollapsed());
    CHECK(selection.RangeCount() == 1);
    CHECK(selection.ToString() == u8"quick");
    CHECK(selection.ContainsNode(text, true));
    CHECK_FALSE(selection.ContainsNode(text));
    CHECK_FALSE(selection.ContainsNode(second, true));

    // Backwards: the anchor is after the focus.
    REQUIRE(!selection.SetBaseAndExtent(text, 9, text, 4).HasException());
    CHECK(selection.Direction() == u8"backward");
    CHECK(selection.AnchorOffset() == 9);
    CHECK(selection.FocusOffset() == 4);

    // Across paragraphs.
    REQUIRE(!selection.SetBaseAndExtent(text, 16, second, 2).HasException());
    // The paragraphs' margins add a blank line.
    CHECK(selection.ToString() == u8"fox\n\nju");
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Selection: collapsing and extending",
                   "[SelectionApi][Selection][selection-api:dom-selection-collapse]"
                   "[selection-api:dom-selection-setposition][selection-api:dom-selection-extend]"
                   "[selection-api:dom-selection-collapsetostart][selection-api:dom-selection-collapsetoend]"
                   "[selection-api:dom-selection-empty][selection-api:dom-selection-selectallchildren]"
                   "[selection-api:dom-selection-modify][selection-api:dom-selection-getrangeat]"
                   "[selection-api:dom-selection-removerange]")
  {
    DOMSelectionFixture fixture(u8"<p id=a>The quick brown fox</p>");
    auto &selection = fixture.Selection();
    auto &text = fixture.TextIn(u8"a");
    auto &paragraph = fixture.ById(u8"a");

    SECTION("collapse, setPosition and extend")
    {
      REQUIRE(!selection.Collapse(&text, 4).HasException());
      CHECK(selection.Type() == u8"Caret");
      CHECK(selection.IsCollapsed());
      REQUIRE(!selection.Extend(text, 9).HasException());
      CHECK(selection.ToString() == u8"quick");
      REQUIRE(!selection.SetPosition(&text, 2).HasException());
      CHECK(selection.AnchorOffset() == 2);
      REQUIRE(!selection.Collapse(nullptr).HasException());
      CHECK(selection.Type() == u8"None");
    }

    SECTION("collapseToStart and collapseToEnd")
    {
      REQUIRE(!selection.SetBaseAndExtent(text, 4, text, 9).HasException());
      REQUIRE(!selection.CollapseToEnd().HasException());
      CHECK(selection.AnchorOffset() == 9);
      REQUIRE(!selection.SetBaseAndExtent(text, 4, text, 9).HasException());
      REQUIRE(!selection.CollapseToStart().HasException());
      CHECK(selection.AnchorOffset() == 4);
      selection.Empty();
      CHECK(selection.CollapseToStart() == ExceptionCode::InvalidStateError);
    }

    SECTION("selectAllChildren and modify")
    {
      REQUIRE(!selection.SelectAllChildren(paragraph).HasException());
      CHECK(selection.AnchorNode().get() == &paragraph);
      CHECK(selection.ToString() == u8"The quick brown fox");

      REQUIRE(!selection.Collapse(&text, 4).HasException());
      selection.Modify(u8"extend", u8"forward", u8"word");
      CHECK(selection.ToString() == u8"quick ");
      selection.Modify(u8"EXTEND", u8"Backward", u8"Character");
      CHECK(selection.ToString() == u8"quick");
      // The anchor stays, so the selection is still forwards.
      CHECK(selection.AnchorOffset() == 4);
      CHECK(selection.Direction() == u8"forward");
      selection.Modify(u8"move", u8"forward", u8"lineboundary");
      CHECK(selection.IsCollapsed());
      CHECK(selection.FocusOffset() == 19);
      // Unknown values do nothing.
      selection.Modify(u8"jump", u8"forward", u8"word");
      selection.Modify(u8"move", u8"up", u8"word");
      selection.Modify(u8"move", u8"forward", u8"page");
      CHECK(selection.FocusOffset() == 19);
    }

    SECTION("Errors")
    {
      CHECK(selection.Collapse(&text, 100) == ExceptionCode::IndexSizeError);
      CHECK(selection.Extend(text, 1) == ExceptionCode::InvalidStateError);
      CHECK(selection.GetRangeAt(0) == ExceptionCode::IndexSizeError);
      auto other = CreateRef<dom::Range>(dom::BoundaryPoint {ShareRef<Node>(text), 0},
                                         dom::BoundaryPoint {ShareRef<Node>(text), 1});
      CHECK(selection.RemoveRange(*other) == ExceptionCode::NotFoundError);
    }
  }

  TEST_CASE_METHOD(
    css::tests::ValueFixture, "Selection: the live range",
    "[SelectionApi][Selection][selection-api:definition][selection-api:dom-selection-getrangeat]"
    "[selection-api:dom-selection-addrange][selection-api:dom-selection-removerange]"
    "[selection-api:dom-selection-deletefromdocument]"
    "[selection-api:dom-selection-getcomposedranges]")
  {
    DOMSelectionFixture fixture(u8"<p id=a>The quick brown fox</p>");
    auto &selection = fixture.Selection();
    auto &text = fixture.TextIn(u8"a");

    SECTION("getRangeAt gives the same range, and setting it sets the selection")
    {
      REQUIRE(!selection.SetBaseAndExtent(text, 4, text, 9).HasException());
      auto range = selection.GetRangeAt(0);
      REQUIRE(!range.HasException());
      Ref<dom::Range> liveRange = range.ReleaseValue();
      CHECK(liveRange->StartOffset() == 4);
      CHECK(liveRange->EndOffset() == 9);
      CHECK(selection.GetRangeAt(0).Value().get() == liveRange.get());
      CHECK(liveRange->IsAssociatedWithSelection());

      REQUIRE(!liveRange->SetEnd(text, 15).HasException());
      CHECK(selection.ToString() == u8"quick brown");
      liveRange->Collapse(true);
      CHECK(selection.Type() == u8"Caret");

      // Changing the selection another way leaves the range behind.
      REQUIRE(!selection.SetBaseAndExtent(text, 0, text, 3).HasException());
      CHECK_FALSE(liveRange->IsAssociatedWithSelection());
      REQUIRE(!liveRange->SetEnd(text, 19).HasException());
      CHECK(selection.ToString() == u8"The");
      CHECK(selection.GetRangeAt(0).Value().get() != liveRange.get());
    }

    SECTION("addRange, removeRange and deleteFromDocument")
    {
      auto liveRange = CreateRef<dom::Range>(dom::BoundaryPoint {ShareRef<Node>(text), 4},
                                             dom::BoundaryPoint {ShareRef<Node>(text), 10});
      selection.AddRange(*liveRange);
      CHECK(selection.RangeCount() == 1);
      CHECK(selection.ToString() == u8"quick ");

      // A selection that's already there isn't replaced.
      auto second = CreateRef<dom::Range>(dom::BoundaryPoint {ShareRef<Node>(text), 0},
                                          dom::BoundaryPoint {ShareRef<Node>(text), 3});
      selection.AddRange(*second);
      CHECK(selection.ToString() == u8"quick ");

      selection.DeleteFromDocument();
      CHECK(text.Data() == u8"The brown fox");
      CHECK(selection.IsCollapsed());

      REQUIRE(!selection.RemoveRange(*liveRange).HasException());
      CHECK(selection.RangeCount() == 0);
      CHECK_FALSE(liveRange->IsAssociatedWithSelection());
    }

    SECTION("getComposedRanges")
    {
      REQUIRE(!selection.SetBaseAndExtent(text, 4, text, 9).HasException());
      auto ranges = selection.GetComposedRanges();
      REQUIRE(ranges.size() == 1);
      CHECK(ranges[0]->StartContainer() == &text);
      CHECK(ranges[0]->StartOffset() == 4);
      CHECK(ranges[0]->EndOffset() == 9);
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture,
                   "Selection: a range script moves out of the document stays its range",
                   "[SelectionApi][Selection][selection-api:definition]")
  {
    DOMSelectionFixture fixture(u8"<p id=a>The quick brown fox</p>");
    auto &selection = fixture.Selection();
    auto &text = fixture.TextIn(u8"a");
    REQUIRE(!selection.SetBaseAndExtent(text, 4, text, 9).HasException());
    Ref<dom::Range> range = selection.GetRangeAt(0).ReleaseValue();
    auto counter = CreateRef<EventCounter>();
    fixture.Document->AddEventListener(u8"selectionchange", counter, false);
    html::EventLoop::Current().RunUntilIdle();
    counter->Count = 0;

    // The range is still the selection's, but outside the document tree: the selection is empty, and the
    // frame shows nothing.
    auto checkOutside = [&]
    {
      CHECK(range->IsAssociatedWithSelection());
      CHECK(selection.RangeCount() == 0);
      CHECK(selection.Type() == u8"None");
      CHECK(selection.AnchorNode() == nullptr);
      CHECK(selection.GetRangeAt(0).HasException());
      CHECK(selection.ToString() == u8"");
      CHECK(fixture.Document->Selection().IsNone());
      html::EventLoop::Current().RunUntilIdle();
      CHECK(counter->Count == 1);
    };

    SECTION("Into a node outside the document")
    {
      auto detached = fixture.Document->CreateElement(u8"div").ReleaseValue();
      REQUIRE(!range->SetStart(*detached, 0).HasException());
      checkOutside();
    }

    SECTION("Into another document")
    {
      auto other = fixture.Document->Implementation().CreateHTMLDocument(u8"other").ReleaseValue();
      REQUIRE(!range->SetStart(*other->Body(), 0).HasException());
      checkOutside();
    }

    SECTION("And back again")
    {
      auto detached = fixture.Document->CreateElement(u8"div").ReleaseValue();
      REQUIRE(!range->SetStart(*detached, 0).HasException());
      checkOutside();

      REQUIRE(!range->SelectNodeContents(text).HasException());
      CHECK(selection.RangeCount() == 1);
      CHECK(selection.GetRangeAt(0).Value().get() == range.get());
      CHECK(selection.ToString() == u8"The quick brown fox");
      CHECK(fixture.Document->Selection().IsRange());
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Selection: selectionchange",
                   "[SelectionApi][Selection][selection-api:selectionchange-event]"
                   "[selection-api:dfn-schedule-a-selectionchange-event]"
                   "[selection-api:dfn-fire-a-selectionchange-event]")
  {
    DOMSelectionFixture fixture(u8"<p id=a>The quick brown fox</p>");
    auto &selection = fixture.Selection();
    auto &text = fixture.TextIn(u8"a");
    auto counter = CreateRef<EventCounter>();
    fixture.Document->AddEventListener(u8"selectionchange", counter, false);
    html::EventLoop::Current().RunUntilIdle();

    // Changes in a task fire one event, in a later task.
    REQUIRE(!selection.Collapse(&text, 4).HasException());
    REQUIRE(!selection.Extend(text, 9).HasException());
    CHECK(counter->Count == 0);
    html::EventLoop::Current().RunUntilIdle();
    CHECK(counter->Count == 1);

    // Setting the same selection again gives it a new range, but isn't a change (as in Chrome).
    REQUIRE(!selection.SetBaseAndExtent(text, 4, text, 9).HasException());
    html::EventLoop::Current().RunUntilIdle();
    CHECK(counter->Count == 1);

    // Nor is collapsing it where it's collapsed.
    REQUIRE(!selection.Collapse(&text, 4).HasException());
    html::EventLoop::Current().RunUntilIdle();
    CHECK(counter->Count == 2);
    REQUIRE(!selection.Collapse(&text, 4).HasException());
    html::EventLoop::Current().RunUntilIdle();
    CHECK(counter->Count == 2);

    // The frame's own changes count too.
    fixture.Document->Selection().SelectAll();
    html::EventLoop::Current().RunUntilIdle();
    CHECK(counter->Count == 3);
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Selection: selectionchange follows the selection's range",
                   "[SelectionApi][Selection][selection-api:selectionchange-event]"
                   "[selection-api:dom-selection-removeallranges]")
  {
    DOMSelectionFixture fixture(u8"<p id=a>The quick brown fox</p>");
    auto &selection = fixture.Selection();
    auto &text = fixture.TextIn(u8"a");
    REQUIRE(!selection.SetBaseAndExtent(text, 4, text, 9).HasException());
    Ref<dom::Range> range = selection.GetRangeAt(0).ReleaseValue();
    auto counter = CreateRef<EventCounter>();
    fixture.Document->AddEventListener(u8"selectionchange", counter, false);
    html::EventLoop::Current().RunUntilIdle();
    counter->Count = 0;

    SECTION("Script setting a boundary point of its range")
    {
      REQUIRE(!range->SetEnd(text, 15).HasException());
      html::EventLoop::Current().RunUntilIdle();
      CHECK(counter->Count == 1);
    }

    SECTION("Script setting a boundary point to where it is isn't a change")
    {
      REQUIRE(!range->SetEnd(text, 9).HasException());
      html::EventLoop::Current().RunUntilIdle();
      CHECK(counter->Count == 0);
    }

    SECTION("Script moving its range from one node outside the document to another isn't a change")
    {
      auto first = fixture.Document->CreateElement(u8"div").ReleaseValue();
      auto second = fixture.Document->CreateElement(u8"div").ReleaseValue();
      REQUIRE(!range->SetStart(*first, 0).HasException());
      html::EventLoop::Current().RunUntilIdle();
      counter->Count = 0;
      REQUIRE(!range->SetStart(*second, 0).HasException());
      html::EventLoop::Current().RunUntilIdle();
      CHECK(counter->Count == 0);
      // Nor is emptying it.
      selection.RemoveAllRanges();
      html::EventLoop::Current().RunUntilIdle();
      CHECK(counter->Count == 0);
    }

    SECTION("Emptying it")
    {
      selection.RemoveAllRanges();
      html::EventLoop::Current().RunUntilIdle();
      CHECK(counter->Count == 1);

      // An empty selection emptied again doesn't change.
      selection.RemoveAllRanges();
      html::EventLoop::Current().RunUntilIdle();
      CHECK(counter->Count == 1);
    }

    SECTION("The frame selecting what's already selected keeps the range")
    {
      fixture.Document->Selection().SelectAll();
      html::EventLoop::Current().RunUntilIdle();
      CHECK(counter->Count == 1);
      auto selected = selection.GetRangeAt(0).ReleaseValue();

      fixture.Document->Selection().SelectAll();
      html::EventLoop::Current().RunUntilIdle();
      CHECK(counter->Count == 1);
      CHECK(selection.GetRangeAt(0).Value().get() == selected.get());
    }
  }

  namespace
  {
    /// @brief A paragraph, and a host whose open shadow tree holds a text node, a span, and a host of its own
    /// whose shadow tree holds another text node.
    struct SelectionShadowFixture : DOMSelectionFixture
    {
      RefPtr<ShadowRoot> Outer;
      RefPtr<ShadowRoot> Inner;
      RefPtr<Text> OuterText;
      RefPtr<Element> OuterSpan;
      RefPtr<Text> InnerText;

      SelectionShadowFixture() noexcept
          : DOMSelectionFixture(u8"<p id=a>The quick brown fox</p><div id=host></div>")
      {
        auto &document = *Document;
        Outer = ById(u8"host").AttachShadow({}).ReleaseValue();
        OuterText = document.CreateTextNode(u8"outer text");
        OuterSpan = document.CreateElement(u8"span").ReleaseValue();
        auto innerHost = document.CreateElement(u8"div").ReleaseValue();
        (void)Outer->AppendChild(*OuterText);
        (void)Outer->AppendChild(*OuterSpan);
        (void)OuterSpan->AppendChild(*document.CreateTextNode(u8"span text"));
        (void)Outer->AppendChild(*innerHost);
        Inner = innerHost->AttachShadow({}).ReleaseValue();
        InnerText = document.CreateTextNode(u8"inner text");
        (void)Inner->AppendChild(*InnerText);
        (void)document.UpdateLayout();
      }
    };
  }

  TEST_CASE_METHOD(css::tests::ValueFixture,
                   "Selection: getComposedRanges keeps a shadow tree around a listed root",
                   "[SelectionApi][Selection][selection-api:dom-selection-getcomposedranges]")
  {
    SelectionShadowFixture fixture;
    auto &selection = fixture.Selection();
    REQUIRE(!selection.SetBaseAndExtent(*fixture.OuterText, 0, *fixture.OuterText, 5).HasException());
    REQUIRE(fixture.Document->Selection().Selection().Range()->Start.Container.get()
            == fixture.OuterText.get());

    // Unlisted, the outer tree is left for its host's place in the body.
    auto ranges = selection.GetComposedRanges();
    REQUIRE(ranges.size() == 1);
    CHECK(ranges[0]->StartContainer() == fixture.Document->Body());
    CHECK(ranges[0]->StartOffset() == 1);
    CHECK(ranges[0]->EndOffset() == 2);

    // The outer tree is a shadow-including ancestor of the listed inner one, so the range stays in it.
    ranges = selection.GetComposedRanges({ShareRef(*fixture.Inner)});
    REQUIRE(ranges.size() == 1);
    CHECK(ranges[0]->StartContainer() == fixture.OuterText.get());
    CHECK(ranges[0]->StartOffset() == 0);
    CHECK(ranges[0]->EndContainer() == fixture.OuterText.get());
    CHECK(ranges[0]->EndOffset() == 5);
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Selection: extend does nothing for a node outside the document",
                   "[SelectionApi][Selection][selection-api:dom-selection-extend]")
  {
    DOMSelectionFixture fixture(u8"<p id=a>The quick brown fox</p>");
    auto &selection = fixture.Selection();
    auto detached = fixture.Document->CreateTextNode(u8"detached");

    // The node is checked before the selection, so an empty selection doesn't throw.
    CHECK_FALSE(selection.Extend(*detached, 0).HasException());
    CHECK(selection.Type() == u8"None");
    CHECK(selection.Extend(fixture.TextIn(u8"a"), 0) == ExceptionCode::InvalidStateError);
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Selection: selectAllChildren needs a node in the document tree",
                   "[SelectionApi][Selection][selection-api:dom-selection-selectallchildren]")
  {
    SelectionShadowFixture fixture;
    auto &selection = fixture.Selection();

    REQUIRE(!selection.SelectAllChildren(*fixture.OuterSpan).HasException());
    CHECK(fixture.Document->Selection().IsNone());

    auto doctype = fixture.Document->DocType();
    REQUIRE(doctype);
    CHECK(selection.SelectAllChildren(*doctype) == ExceptionCode::InvalidNodeTypeError);
  }

  TEST_CASE_METHOD(css::tests::ValueFixture,
                   "Selection: deleteFromDocument needs the selection in the document tree",
                   "[SelectionApi][Selection][selection-api:dom-selection-deletefromdocument]")
  {
    SelectionShadowFixture fixture;
    auto &selection = fixture.Selection();
    REQUIRE(!selection.SetBaseAndExtent(*fixture.OuterText, 0, *fixture.OuterText, 6).HasException());
    REQUIRE(!fixture.Document->Selection().IsNone());

    selection.DeleteFromDocument();
    CHECK(fixture.OuterText->Data() == u8"outer text");
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Selection: addRange needs a range in the document",
                   "[SelectionApi][Selection][selection-api:dom-selection-addrange]")
  {
    SelectionShadowFixture fixture;
    auto &selection = fixture.Selection();

    SECTION("In a shadow tree")
    {
      auto range = CreateRef<dom::Range>(dom::BoundaryPoint {ShareRef<Node>(*fixture.OuterText), 0},
                                         dom::BoundaryPoint {ShareRef<Node>(*fixture.OuterText), 5});
      selection.AddRange(*range);
      CHECK_FALSE(range->IsAssociatedWithSelection());
      CHECK(fixture.Document->Selection().IsNone());
    }

    SECTION("In another document")
    {
      auto other = CreateRef<Document>();
      auto text = other->CreateTextNode(u8"text");
      auto range = CreateRef<dom::Range>(dom::BoundaryPoint {ShareRef<Node>(*text), 0},
                                         dom::BoundaryPoint {ShareRef<Node>(*text), 2});
      selection.AddRange(*range);
      CHECK_FALSE(range->IsAssociatedWithSelection());
      CHECK(fixture.Document->Selection().IsNone());
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture,
                   "Selection: a selection in a shadow tree isn't in the document tree",
                   "[SelectionApi][Selection][selection-api:dom-selection-anchornode]"
                   "[selection-api:dom-selection-rangecount][selection-api:dom-selection-type]"
                   "[selection-api:dom-selection-iscollapsed][selection-api:dom-selection-getrangeat]")
  {
    SelectionShadowFixture fixture;
    auto &selection = fixture.Selection();
    REQUIRE(!selection.SetBaseAndExtent(*fixture.OuterText, 6, *fixture.OuterText, 10).HasException());
    REQUIRE(!fixture.Document->Selection().IsNone());

    CHECK(selection.AnchorNode() == nullptr);
    CHECK(selection.AnchorOffset() == 0);
    CHECK(selection.FocusNode() == nullptr);
    CHECK(selection.FocusOffset() == 0);
    CHECK(selection.RangeCount() == 0);
    CHECK(selection.Type() == u8"None");
    CHECK(selection.GetRangeAt(0) == ExceptionCode::IndexSizeError);
    CHECK(selection.ContainsNode(fixture.ById(u8"host"), true) == false);

    // Its anchor and focus are still where they are, just not in the document tree.
    CHECK_FALSE(selection.IsCollapsed());
    CHECK(selection.ToString() == u8"text");

    // getComposedRanges sees into the trees it's given.
    auto ranges = selection.GetComposedRanges({ShareRef(*fixture.Outer)});
    REQUIRE(ranges.size() == 1);
    CHECK(ranges[0]->StartContainer() == fixture.OuterText.get());
    CHECK(ranges[0]->StartOffset() == 6);
    CHECK(ranges[0]->EndOffset() == 10);
  }

  TEST_CASE_METHOD(css::tests::ValueFixture,
                   "Selection: a selection in a focused text field isn't in the document tree",
                   "[SelectionApi][Selection][selection-api:dom-selection-anchornode]"
                   "[selection-api:dom-selection-rangecount][selection-api:dom-selection-type]"
                   "[selection-api:dom-selection-stringifier]")
  {
    DOMSelectionFixture fixture(u8"<p id=a>Name: <input id=field value=hello></p>");
    auto &selection = fixture.Selection();
    auto &field = Downcast<HTMLInputElement>(fixture.ById(u8"field"));

    // Unfocused, the field keeps its own selection, and the document's isn't moved into it.
    REQUIRE(!selection.SetBaseAndExtent(fixture.TextIn(u8"a"), 0, fixture.TextIn(u8"a"), 4).HasException());
    (void)field.SetSelectionRange(1, 4);
    CHECK(selection.Type() == u8"Range");
    CHECK(selection.ToString() == u8"Name");

    field.Focus();
    (void)field.SetSelectionRange(1, 4);
    REQUIRE(html::EnclosingTextFormControl(fixture.Document->Selection().Selection().Start()) == &field);
    CHECK(selection.Type() == u8"None");
    CHECK(selection.RangeCount() == 0);
    CHECK(selection.AnchorNode() == nullptr);
    CHECK(selection.FocusNode() == nullptr);
    CHECK_FALSE(selection.IsCollapsed());
    CHECK(selection.ToString() == u8"ell");
    CHECK(field.SelectionStart() == 1);
    CHECK(field.SelectionEnd() == 4);
  }

  namespace
  {
    /// @brief Checks the selection's range is exactly (@p start, @p startOffset) to (@p end, @p endOffset).
    void CheckSelectionRangeIs(Selection &selection, const Node &start, uint32 startOffset, const Node &end,
                               uint32 endOffset) noexcept
    {
      auto range = selection.GetRangeAt(0);
      REQUIRE(!range.HasException());
      CHECK(range.Value()->StartContainer() == &start);
      CHECK(range.Value()->StartOffset() == startOffset);
      CHECK(range.Value()->EndContainer() == &end);
      CHECK(range.Value()->EndOffset() == endOffset);
    }

    /// @brief Records the targets of the `selectionchange` events it hears.
    struct SelectionChangeTargets : public EventListenerCallback
    {
      List<RefPtr<EventTarget>> Targets;

      void HandleEvent(Event &event) noexcept override
      {
        Targets.push_back(event.Target());
      }
    };
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Selection: script gets exactly the range it set",
                   "[SelectionApi][Selection][selection-api:dom-selection-setbaseandextent]"
                   "[selection-api:dom-selection-collapse][selection-api:dom-selection-extend]"
                   "[selection-api:dom-selection-selectallchildren]")
  {
    DOMSelectionFixture fixture(u8"<p id=a>a   b<span id=hidden style=display:none>hidden</span>"
                                u8"<span id=unselectable style=user-select:none>unselectable</span></p>");
    auto &selection = fixture.Selection();
    auto &paragraph = fixture.ById(u8"a");
    auto &text = fixture.TextIn(u8"a");
    auto &hidden = fixture.TextIn(u8"hidden");
    auto &unselectable = fixture.TextIn(u8"unselectable");

    SECTION("An element's offsets, not its text's")
    {
      REQUIRE(!selection.SetBaseAndExtent(paragraph, 0, paragraph, 1).HasException());
      CHECK(selection.AnchorNode().get() == &paragraph);
      CHECK(selection.FocusOffset() == 1);
      CheckSelectionRangeIs(selection, paragraph, 0, paragraph, 1);
    }

    SECTION("Inside collapsed white space")
    {
      REQUIRE(!selection.SetBaseAndExtent(text, 2, text, 3).HasException());
      CHECK(selection.AnchorOffset() == 2);
      CHECK(selection.FocusOffset() == 3);
      CheckSelectionRangeIs(selection, text, 2, text, 3);
    }

    SECTION("In display: none content")
    {
      REQUIRE(!selection.SetBaseAndExtent(hidden, 1, hidden, 4).HasException());
      CHECK(selection.AnchorNode().get() == &hidden);
      CHECK(selection.Type() == u8"Range");
      CheckSelectionRangeIs(selection, hidden, 1, hidden, 4);
    }

    SECTION("In user-select: none content")
    {
      REQUIRE(!selection.SetBaseAndExtent(unselectable, 1, unselectable, 3).HasException());
      CHECK(selection.AnchorNode().get() == &unselectable);
      CheckSelectionRangeIs(selection, unselectable, 1, unselectable, 3);
    }

    SECTION("collapse in display: none content")
    {
      REQUIRE(!selection.Collapse(&hidden, 2).HasException());
      CHECK(selection.Type() == u8"Caret");
      CHECK(selection.AnchorNode().get() == &hidden);
      CheckSelectionRangeIs(selection, hidden, 2, hidden, 2);
    }

    SECTION("extend into display: none content")
    {
      REQUIRE(!selection.Collapse(&text, 0).HasException());
      REQUIRE(!selection.Extend(hidden, 3).HasException());
      CHECK(selection.FocusNode().get() == &hidden);
      CheckSelectionRangeIs(selection, text, 0, hidden, 3);
    }

    SECTION("selectAllChildren of display: none content")
    {
      auto &span = fixture.ById(u8"hidden");
      REQUIRE(!selection.SelectAllChildren(span).HasException());
      CheckSelectionRangeIs(selection, span, 0, span, 1);
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Selection: addRange keeps the range it's given as it is",
                   "[SelectionApi][Selection][selection-api:dom-selection-addrange]")
  {
    DOMSelectionFixture fixture(u8"<p id=a>a   b<span id=hidden style=display:none>hidden</span></p>");
    auto &selection = fixture.Selection();
    auto &hidden = fixture.TextIn(u8"hidden");
    auto range = CreateRef<dom::Range>(dom::BoundaryPoint {ShareRef<Node>(hidden), 1},
                                       dom::BoundaryPoint {ShareRef<Node>(hidden), 4});

    selection.AddRange(*range);
    REQUIRE(selection.RangeCount() == 1);
    CHECK(selection.GetRangeAt(0).Value().get() == range.get());
    CHECK(range->StartContainer() == &hidden);
    CHECK(range->StartOffset() == 1);
    CHECK(range->EndOffset() == 4);
    CHECK(selection.AnchorNode().get() == &hidden);
    CHECK(selection.FocusOffset() == 4);
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Selection: asking for the range keeps the caret where it is",
                   "[SelectionApi][Selection][selection-api:dom-selection-getrangeat]")
  {
    // The caret at the end of a line broken inside a word is upstream: drawn at the end of the first line,
    // not the start of the next, although both are the same offset.
    DOMSelectionFixture fixture(u8"<p id=a style=width:30px;word-break:break-all>aaaaaaaaaaaaaaaa</p>");
    auto &selection = fixture.Selection();
    auto &frameSelection = fixture.Document->Selection();
    REQUIRE(!selection.Collapse(&fixture.TextIn(u8"a"), 0).HasException());
    selection.Modify(u8"move", u8"forward", u8"lineboundary");
    auto before = frameSelection.Selection();
    auto caretBefore = frameSelection.AbsoluteCaretBounds();
    REQUIRE(before.GetAffinity() == Affinity::Upstream);

    REQUIRE(!selection.GetRangeAt(0).HasException());
    CHECK(frameSelection.Selection() == before);
    CHECK(frameSelection.Selection().GetAffinity() == Affinity::Upstream);
    CHECK(frameSelection.AbsoluteCaretBounds() == caretBefore);
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Selection: typing replaces the range script set",
                   "[SelectionApi][Selection]")
  {
    DOMSelectionFixture fixture(u8"<div id=e contenteditable>The quick brown fox</div>");
    auto &selection = fixture.Selection();
    auto &text = fixture.TextIn(u8"e");
    REQUIRE(!selection.SetBaseAndExtent(text, 4, text, 9).HasException());

    CHECK(fixture.Document->GetEditor().GetCommand(u8"InsertText").Execute(u8"slow"));
    CHECK(fixture.ById(u8"e").TextContent() == DOMString(u8"The slow brown fox"));
    CHECK(selection.Type() == u8"Caret");
    REQUIRE(selection.FocusNode());
    CHECK(Is<Text>(*selection.FocusNode()));
    CHECK(selection.FocusOffset() == 8);
  }

  TEST_CASE_METHOD(
    css::tests::ValueFixture, "Selection: the selectstart and selectionchange event handlers",
    "[SelectionApi][Selection][selection-api:dom-globaleventhandlers-onselectstart]"
    "[selection-api:dom-globaleventhandlers-onselectionchange][selection-api:selectstart-event]")
  {
    DOMSelectionFixture fixture(u8"<p id=a style=margin:0>The quick brown fox</p>");
    auto &selection = fixture.Selection();
    int32 selectStarts = 0;
    int32 selectionChanges = 0;
    bool cancelSelectStart = false;
    Downcast<HTMLElement>(fixture.ById(u8"a"))
      .SetOnSelectStart(
        [&](Event &event)
        {
          ++selectStarts;
          if (cancelSelectStart)
          {
            event.PreventDefault();
          }
        });
    fixture.Document->SetOnSelectionChange([&](Event &) { ++selectionChanges; });

    auto drag = [&]
    {
      auto &handler = fixture.Frame->GetEventHandler();
      auto mouse = [](PlatformEvent::Type type, double x, int32 clickCount)
      {
        return PlatformMouseEvent(PointD(x, 10), PointD(x, 10), MouseButton::Left, type, clickCount, {},
                                  MonotonicTime::Now());
      };
      (void)handler.HandleMousePressEvent(mouse(PlatformEvent::Type::MousePressed, 1, 1));
      (void)handler.MouseMoved(mouse(PlatformEvent::Type::MouseMoved, 300, 0));
      (void)handler.HandleMouseReleaseEvent(mouse(PlatformEvent::Type::MouseReleased, 300, 1));
      html::EventLoop::Current().RunUntilIdle();
    };

    SECTION("Both hear the user selecting")
    {
      drag();
      CHECK(selection.Type() == u8"Range");
      CHECK(selectStarts == 1);
      CHECK(selectionChanges == 1);
    }

    SECTION("Cancelling selectstart leaves the selection as it was")
    {
      cancelSelectStart = true;
      drag();
      CHECK(selectStarts == 1);
      CHECK(selection.Type() == u8"None");
      CHECK(selectionChanges == 0);
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Selection: a user's selection is a new range",
                   "[SelectionApi][Selection]")
  {
    DOMSelectionFixture fixture(u8"<p id=a style=margin:0>The quick brown fox</p>");
    auto &selection = fixture.Selection();
    auto &text = fixture.TextIn(u8"a");
    REQUIRE(!selection.SetBaseAndExtent(text, 0, text, 3).HasException());
    Ref<dom::Range> scriptRange = selection.GetRangeAt(0).ReleaseValue();

    auto &handler = fixture.Frame->GetEventHandler();
    auto mouse = [](PlatformEvent::Type type, double x, int32 clickCount)
    {
      return PlatformMouseEvent(PointD(x, 10), PointD(x, 10), MouseButton::Left, type, clickCount, {},
                                MonotonicTime::Now());
    };
    (void)handler.HandleMousePressEvent(mouse(PlatformEvent::Type::MousePressed, 1, 1));
    (void)handler.MouseMoved(mouse(PlatformEvent::Type::MouseMoved, 300, 0));
    (void)handler.HandleMouseReleaseEvent(mouse(PlatformEvent::Type::MouseReleased, 300, 1));
    REQUIRE(selection.Type() == u8"Range");

    // The script's range is left behind as it was.
    auto range = selection.GetRangeAt(0);
    REQUIRE(!range.HasException());
    CHECK(range.Value().get() != scriptRange.get());
    CHECK_FALSE(scriptRange->IsAssociatedWithSelection());
    CHECK(scriptRange->StartOffset() == 0);
    CHECK(scriptRange->EndOffset() == 3);
    CHECK(range.Value()->EndOffset() == 19);
  }

  TEST_CASE_METHOD(css::tests::ValueFixture,
                   "Selection: typing in a focused text field changes the field's selection",
                   "[SelectionApi][Selection][selection-api:selectionchange-event]")
  {
    DOMSelectionFixture fixture(u8"<p id=a>Name: <input id=field value=hello></p>");
    auto &selection = fixture.Selection();
    auto &field = Downcast<HTMLInputElement>(fixture.ById(u8"field"));
    auto targets = CreateRef<SelectionChangeTargets>();
    fixture.Document->AddEventListener(u8"selectionchange", targets, false);

    field.Focus();
    (void)field.SetSelectionRange(5, 5);
    html::EventLoop::Current().RunUntilIdle();
    targets->Targets.clear();

    CHECK(fixture.Document->GetEditor().GetCommand(u8"InsertText").Execute(u8"!"));
    html::EventLoop::Current().RunUntilIdle();
    CHECK(field.Value() == u8"hello!");
    CHECK(field.SelectionStart() == 6);
    CHECK(field.SelectionEnd() == 6);
    // Fired at the field (bubbling to the document), not at the document.
    REQUIRE(targets->Targets.size() == 1);
    CHECK(targets->Targets[0].get() == &field);
    CHECK(selection.Type() == u8"None");
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Selection: a document without a frame has none",
                   "[SelectionApi][Selection][selection-api:dom-document-getselection]")
  {
    auto document = CreateRef<Document>();
    CHECK(document->GetSelection() == nullptr);
  }
}
