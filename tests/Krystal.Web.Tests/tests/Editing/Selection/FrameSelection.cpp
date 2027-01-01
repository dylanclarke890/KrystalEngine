#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web/DOM/Collections/HTMLCollection.hpp"
#include "Krystal.Web/DOM/Events/Event.hpp"
#include "Krystal.Web/DOM/Events/EventListener.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Ranges/SimpleRange.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Selection/CaretRectComputation.hpp"
#include <cstdlib>
#include <format>
#include <string>

namespace krys::web::tests
{
  namespace
  {
    struct FrameSelectionFixture : PaintFixture
    {
      explicit FrameSelectionFixture(utf8_stringview markup) noexcept
          : PaintFixture(u8"<!DOCTYPE html><style>body{margin:0;font:10px/20px sans-serif}</style>"
                           + utf8_string(markup),
                         {400, 300})
      {
        (void)Document->UpdateLayout();
      }

      KRYS_NODISCARD Text &TextIn(DOMStringView id) noexcept
      {
        return Downcast<Text>(*ById(id).FirstChild());
      }

      KRYS_NODISCARD FrameSelection &Selection() noexcept
      {
        return Document->Selection();
      }

      /// @brief What the rendering update does for the selection: lays out, then sets the render tree's.
      void UpdateRendering() noexcept
      {
        (void)Document->UpdateLayout();
        Selection().UpdateAppearanceAfterUpdatingRendering();
      }
    };
  }

  TEST_CASE("FrameSelection: setting the selection", "[Editing][FrameSelection]")
  {
    FrameSelectionFixture fixture(u8"<p id=a>First paragraph.</p><p id=b>Second paragraph.</p>");
    auto &selection = fixture.Selection();
    auto &first = fixture.TextIn(u8"a");
    auto &second = fixture.TextIn(u8"b");

    CHECK(selection.IsNone());
    CHECK(selection.IsFocusedAndActive());

    selection.MoveTo(At(first, 6), At(second, 6), Affinity::Downstream);
    CHECK(selection.IsRange());
    CHECK(selection.Selection().Start().DeprecatedNode() == &first);
    CHECK(selection.Selection().End().DeprecatedNode() == &second);
    CHECK(first.ContainsSelectionEndPoint());
    CHECK(fixture.Document->Body()->ContainsSelectionEndPoint());

    // The render tree's selection follows at the rendering update.
    fixture.UpdateRendering();
    const auto &renderSelection = fixture.Document->GetRenderView()->Selection();
    CHECK(renderSelection.Start() == first.Renderer());
    CHECK(renderSelection.End() == second.Renderer());
    CHECK(renderSelection.StartOffset() == 6);
    CHECK(renderSelection.EndOffset() == 6);

    // Extending moves the focus.
    selection.SetExtent(VisiblePosition(At(second, 10)));
    CHECK(selection.Selection().End().DeprecatedEditingOffset() == 10);
    selection.SetBase(VisiblePosition(At(second, 10)));
    CHECK(selection.IsCaret());

    // A caret has no render tree selection.
    fixture.UpdateRendering();
    CHECK(!renderSelection.Start());

    selection.Clear();
    CHECK(selection.IsNone());
    CHECK(!first.ContainsSelectionEndPoint());
    CHECK(!fixture.Document->Body()->ContainsSelectionEndPoint());
  }

  TEST_CASE("FrameSelection: selecting all and by the mouse", "[Editing][FrameSelection]")
  {
    FrameSelectionFixture fixture(u8"<p id=a>First paragraph.</p><p id=b>Second paragraph.</p>");
    auto &selection = fixture.Selection();
    auto &first = fixture.TextIn(u8"a");
    auto &second = fixture.TextIn(u8"b");

    selection.SelectAll();
    CHECK(selection.IsRange());
    CHECK(selection.Selection().VisibleStart() == VisiblePosition(At(first, 0)));
    CHECK(selection.Selection().VisibleEnd() == VisiblePosition(At(second, 17)));
    CHECK(selection.IsAll(EditingBoundaryCrossingRule::CanCrossEditingBoundary));

    // Setting the same selection by the mouse changes nothing; a different one replaces it at its
    // granularity.
    VisibleSelection word(At(first, 2), Affinity::Downstream);
    word.ExpandUsingGranularity(TextGranularity::WordGranularity);
    selection.SetSelectionByMouseIfDifferent(word, TextGranularity::WordGranularity);
    CHECK(selection.Granularity() == TextGranularity::WordGranularity);
    CHECK(selection.Selection().Start().DeprecatedEditingOffset() == 0);
    CHECK(selection.Selection().End().DeprecatedEditingOffset() == 5);
    // On Windows the selection is directional.
    CHECK(selection.Selection().GetDirectionality() == Directionality::Strong);

    // The point is over the selected word, and not over the rest.
    fixture.UpdateRendering();
    CHECK(selection.Contains(LayoutPoint(10_lu, 20_lu)));
    CHECK(!selection.Contains(LayoutPoint(10_lu, 70_lu)));
    CHECK(!selection.SelectionBounds().IsEmpty());
  }

  TEST_CASE("FrameSelection: selecting all in a focused list box", "[Editing][FrameSelection]")
  {
    FrameSelectionFixture fixture(u8"<p id=a>Text.</p><select id=multiple multiple><option>a</option>"
                                  u8"<option>b</option></select><select id=single size=2><option>a</option>"
                                  u8"<option>b</option></select>");
    auto &selection = fixture.Selection();
    auto &multiple = Downcast<HTMLSelectElement>(fixture.ById(u8"multiple"));
    auto &single = Downcast<HTMLSelectElement>(fixture.ById(u8"single"));

    // A focused list box that can select several options selects them all, and the document's selection
    // stays as it was.
    multiple.Focus();
    selection.SelectAll();
    CHECK(multiple.SelectedOptions()->Length() == 2u);
    CHECK(selection.IsNone());

    // One that can't select several options takes the select-all too, and selects nothing.
    single.Focus();
    selection.SelectAll();
    CHECK(single.SelectedOptions()->Length() == 0u);
    CHECK(selection.IsNone());
  }

  TEST_CASE("FrameSelection: DOM changes", "[Editing][FrameSelection]")
  {
    FrameSelectionFixture fixture(u8"<p id=a>First <span id=s>middle</span> last.</p>");
    auto &selection = fixture.Selection();
    auto &first = fixture.TextIn(u8"a");
    auto &middle = fixture.TextIn(u8"s");

    SECTION("Replacing text before the selection moves it")
    {
      selection.MoveTo(At(first, 2), At(first, 4), Affinity::Downstream);
      REQUIRE_FALSE(first.ReplaceData(0, 1, u8"XYZ").HasException());
      CHECK(selection.Selection().Start().DeprecatedEditingOffset() == 4);
      CHECK(selection.Selection().End().DeprecatedEditingOffset() == 6);
    }

    SECTION("Removing the node an end point is in moves it out")
    {
      selection.MoveTo(At(first, 2), At(middle, 3), Affinity::Downstream);
      fixture.UpdateRendering();
      // Removing the span drops the tree's references to it and its text.
      Ref<Node> span = ShareRef<Node>(fixture.ById(u8"s"));
      Ref<Node> keepMiddle = ShareRef<Node>(middle);
      REQUIRE_FALSE(Downcast<Element>(*span).Remove().HasException());
      CHECK(selection.Selection().Start().DeprecatedNode() == &first);
      CHECK(!middle.ContainsSelectionEndPoint());
      // The render tree's selection is cleared, to be set again at the next update.
      CHECK(!fixture.Document->GetRenderView()->Selection().Start());
      fixture.UpdateRendering();
      CHECK(fixture.Document->GetRenderView()->Selection().Start() == first.Renderer());
    }

    SECTION("Removing everything selected collapses it where it was")
    {
      selection.MoveTo(At(middle, 1), At(middle, 3), Affinity::Downstream);
      Ref<Node> paragraph = ShareRef<Node>(fixture.ById(u8"a"));
      REQUIRE_FALSE(Downcast<Element>(*paragraph).Remove().HasException());
      CHECK(selection.IsCaret());
      CHECK(selection.Selection().Start().DeprecatedNode() == fixture.Document->Body());
    }
  }

  TEST_CASE("FrameSelection: focus", "[Editing][FrameSelection]")
  {
    FrameSelectionFixture fixture(u8"<p id=a>Text</p>");
    auto &selection = fixture.Selection();

    CHECK(selection.IsFocused());
    fixture.Document->SetFocusedAndActive(false);
    CHECK(!selection.IsFocusedAndActive());
    fixture.Document->SetFocusedAndActive(true);
    CHECK(selection.IsFocusedAndActive());
  }

  namespace
  {
    using Alteration = FrameSelection::Alteration;

    /// @brief Counts `selectstart` events, cancelling them if asked.
    struct ModifySelectStartListener : public EventListenerCallback
    {
      int32 Count {0};
      bool Cancel {false};

      void HandleEvent(Event &event) noexcept override
      {
        ++Count;
        if (Cancel)
        {
          event.PreventDefault();
        }
      }
    };
  }

  TEST_CASE("FrameSelection: modifying by character and word", "[Editing][FrameSelection]")
  {
    FrameSelectionFixture fixture(u8"<p id=a>The quick brown fox</p>");
    auto &selection = fixture.Selection();
    auto &text = fixture.TextIn(u8"a");

    selection.MoveTo(At(text, 4), Affinity::Downstream);
    REQUIRE(selection.IsCaret());

    // Extending keeps the base and moves the extent.
    CHECK(
      selection.Modify(Alteration::Extend, SelectionDirection::Right, TextGranularity::CharacterGranularity));
    CHECK(selection.Selection().Start().DeprecatedEditingOffset() == 4);
    CHECK(selection.Selection().End().DeprecatedEditingOffset() == 5);
    CHECK(
      selection.Modify(Alteration::Extend, SelectionDirection::Left, TextGranularity::CharacterGranularity));
    CHECK(
      selection.Modify(Alteration::Extend, SelectionDirection::Left, TextGranularity::CharacterGranularity));
    CHECK(!selection.Selection().IsBaseFirst());
    CHECK(selection.Selection().Start().DeprecatedEditingOffset() == 3);
    CHECK(selection.Selection().End().DeprecatedEditingOffset() == 4);

    // Words: moving right skips the spaces after a word, as Windows does.
    selection.MoveTo(At(text, 0), Affinity::Downstream);
    CHECK(selection.Modify(Alteration::Extend, SelectionDirection::Right, TextGranularity::WordGranularity));
    CHECK(selection.Selection().End().DeprecatedEditingOffset() == 4);
    CHECK(selection.Modify(Alteration::Extend, SelectionDirection::Right, TextGranularity::WordGranularity));
    CHECK(selection.Selection().End().DeprecatedEditingOffset() == 10);
    CHECK(selection.Modify(Alteration::Extend, SelectionDirection::Left, TextGranularity::WordGranularity));
    CHECK(selection.Selection().End().DeprecatedEditingOffset() == 4);

    // Moving collapses a range to its end in the direction moved.
    selection.MoveTo(At(text, 4), At(text, 9), Affinity::Downstream);
    CHECK(
      selection.Modify(Alteration::Move, SelectionDirection::Right, TextGranularity::CharacterGranularity));
    CHECK(selection.IsCaret());
    CHECK(selection.Selection().Start().DeprecatedEditingOffset() == 9);
    selection.MoveTo(At(text, 4), At(text, 9), Affinity::Downstream);
    CHECK(
      selection.Modify(Alteration::Move, SelectionDirection::Left, TextGranularity::CharacterGranularity));
    CHECK(selection.Selection().Start().DeprecatedEditingOffset() == 4);
  }

  TEST_CASE("FrameSelection: modifying by line, paragraph and document", "[Editing][FrameSelection]")
  {
    FrameSelectionFixture fixture(
      u8"<p id=a style=margin:0>The quick brown fox</p><p id=b style=margin:0>ab</p>"
      u8"<p id=c style=margin:0>jumps over the lazy dog</p>");
    auto &selection = fixture.Selection();
    auto &first = fixture.TextIn(u8"a");
    auto &second = fixture.TextIn(u8"b");
    auto &third = fixture.TextIn(u8"c");

    SECTION("Line boundaries")
    {
      selection.MoveTo(At(first, 4), Affinity::Downstream);
      CHECK(selection.Modify(Alteration::Extend, SelectionDirection::Forward, TextGranularity::LineBoundary));
      CHECK(selection.Selection().End().DeprecatedEditingOffset() == 19);
      CHECK(
        selection.Modify(Alteration::Extend, SelectionDirection::Backward, TextGranularity::LineBoundary));
      CHECK(selection.Selection().Start().DeprecatedEditingOffset() == 0);
    }

    SECTION("Lines keep their horizontal position across a shorter line")
    {
      selection.MoveTo(At(first, 10), Affinity::Downstream);
      CHECK(
        selection.Modify(Alteration::Extend, SelectionDirection::Forward, TextGranularity::LineGranularity));
      CHECK(selection.Selection().End().DeprecatedNode() == &second);
      CHECK(selection.Selection().End().DeprecatedEditingOffset() == 2);
      CHECK(
        selection.Modify(Alteration::Extend, SelectionDirection::Forward, TextGranularity::LineGranularity));
      CHECK(selection.Selection().End().DeprecatedNode() == &third);
      auto offset = selection.Selection().End().DeprecatedEditingOffset();
      CHECK(offset >= 9);
      CHECK(offset <= 11);
      CHECK(
        selection.Modify(Alteration::Extend, SelectionDirection::Backward, TextGranularity::LineGranularity));
      CHECK(selection.Selection().End().DeprecatedNode() == &second);
    }

    SECTION("Paragraphs")
    {
      selection.MoveTo(At(first, 2), Affinity::Downstream);
      CHECK(selection.Modify(Alteration::Extend, SelectionDirection::Forward,
                             TextGranularity::ParagraphBoundary));
      CHECK(selection.Selection().End().DeprecatedNode() == &first);
      CHECK(selection.Selection().End().DeprecatedEditingOffset() == 19);
    }

    SECTION("The document")
    {
      selection.MoveTo(At(second, 1), Affinity::Downstream);
      CHECK(
        selection.Modify(Alteration::Extend, SelectionDirection::Forward, TextGranularity::DocumentBoundary));
      CHECK(selection.Selection().End().DeprecatedNode() == &third);
      CHECK(selection.Selection().End().DeprecatedEditingOffset() == 23);
      CHECK(selection.Modify(Alteration::Extend, SelectionDirection::Backward,
                             TextGranularity::DocumentBoundary));
      CHECK(selection.Selection().Start().DeprecatedNode() == &first);
      CHECK(selection.Selection().Start().DeprecatedEditingOffset() == 0);
    }

    SECTION("A vertical distance")
    {
      selection.MoveTo(At(first, 1), Affinity::Downstream);
      CHECK(selection.Modify(Alteration::Extend, 40, FrameSelection::VerticalDirection::Down));
      CHECK(selection.Selection().End().DeprecatedNode() == &third);
      CHECK(selection.Modify(Alteration::Extend, 20, FrameSelection::VerticalDirection::Up));
      CHECK(selection.Selection().End().DeprecatedNode() == &second);
      CHECK_FALSE(selection.Modify(Alteration::Extend, 0, FrameSelection::VerticalDirection::Up));
    }
  }

  TEST_CASE("FrameSelection: modifying as the user", "[Editing][FrameSelection]")
  {
    FrameSelectionFixture fixture(
      u8"<p id=a>The quick brown fox</p><div style=height:2000px></div><p id=z>The end</p>");
    auto &selection = fixture.Selection();
    auto &text = fixture.TextIn(u8"a");
    auto listener = CreateRef<ModifySelectStartListener>();
    fixture.Document->AddEventListener(u8"selectstart", listener, true);

    SECTION("Extending a caret fires selectstart, which can cancel it")
    {
      selection.MoveTo(At(text, 4), Affinity::Downstream);
      listener->Cancel = true;
      CHECK_FALSE(selection.Modify(Alteration::Extend, SelectionDirection::Right,
                                   TextGranularity::CharacterGranularity, UserTriggered::Yes));
      CHECK(listener->Count == 1);
      CHECK(selection.IsCaret());

      listener->Cancel = false;
      CHECK(selection.Modify(Alteration::Extend, SelectionDirection::Right,
                             TextGranularity::CharacterGranularity, UserTriggered::Yes));
      CHECK(listener->Count == 2);
      CHECK(selection.IsRange());

      // Extending a range doesn't fire it again.
      CHECK(selection.Modify(Alteration::Extend, SelectionDirection::Right,
                             TextGranularity::CharacterGranularity, UserTriggered::Yes));
      CHECK(listener->Count == 2);
    }

    SECTION("The extent is revealed")
    {
      selection.MoveTo(At(text, 0), Affinity::Downstream);
      auto *view = fixture.Document->View();
      CHECK(view->GetScrollPosition().Y() == 0);
      CHECK(selection.Modify(Alteration::Extend, SelectionDirection::Forward,
                             TextGranularity::DocumentBoundary, UserTriggered::Yes));
      fixture.UpdateRendering();
      CHECK(selection.Selection().End().DeprecatedNode() == &fixture.TextIn(u8"z"));
      CHECK(view->GetScrollPosition().Y() > 1'500);
    }
  }

  namespace
  {
    /// @brief A page showing @p markup (10px text on 20px lines, no body margin) in a 400x300 view.
    struct CaretFixture : PaintFixture
    {
      explicit CaretFixture(utf8_stringview markup) noexcept
          : PaintFixture(u8"<!DOCTYPE html><style>body{margin:0;font:10px/20px sans-serif}</style>"
                           + utf8_string(markup),
                         {400, 300})
      {
        Frame->UpdateRendering();
      }

      KRYS_NODISCARD FrameSelection &Selection() noexcept
      {
        return Document->Selection();
      }

      KRYS_NODISCARD Text &TextIn(DOMStringView id) noexcept
      {
        return Downcast<Text>(*ById(id).FirstChild());
      }

      /// @brief Whether the view paints a caret: a rect 1px wide, filled with @p colour.
      KRYS_NODISCARD bool PaintsCaret(utf8_stringview colour) noexcept
      {
        auto painted = Painted();
        auto colourText = utf8_string(u8"(color ") + utf8_string(colour) + u8")";
        for (auto at = painted.find(u8"(fill-rect-with-color"); at != utf8_string::npos;
             at = painted.find(u8"(fill-rect-with-color", at + 1))
        {
          auto end = painted.find(u8"(fill-rect", at + 1);
          auto fill = painted.substr(at, end == utf8_string::npos ? utf8_string::npos : end - at);
          if (fill.contains(u8" size 1x") && fill.contains(colourText))
          {
            return true;
          }
        }
        return false;
      }

      /// @brief Runs the event loop's timers up to @p delay from now, then the rendering update.
      void Advance(MonotonicTime::duration delay) noexcept
      {
        auto &loop = html::EventLoop::Current();
        loop.Run(loop.Now() + delay);
        Frame->UpdateRendering();
      }
    };
  }

  TEST_CASE("FrameSelection: the caret in editable content", "[Editing][FrameSelection][Caret]")
  {
    CaretFixture fixture(u8"<div id=e contenteditable style=caret-color:#FF0000>The quick brown fox</div>"
                         u8"<p id=p>Not editable</p>");
    auto &selection = fixture.Selection();
    auto &text = fixture.TextIn(u8"e");

    SECTION("A caret in editable text has a rect, and paints in the caret colour")
    {
      selection.MoveTo(CreateContainerOffsetPosition(ShareRefPtr(&text), 0), Affinity::Downstream);
      fixture.Frame->UpdateRendering();
      CHECK(selection.IsCaretVisible());
      auto bounds = selection.AbsoluteCaretBounds();
      CHECK(bounds.X() == 0);
      // As tall as the text, not the line.
      CHECK(bounds.Height() == 11);
      CHECK(bounds.Width() == 1);
      CHECK(fixture.PaintsCaret(u8"#FF0000"));

      // Moving the caret moves its rect.
      selection.MoveTo(CreateContainerOffsetPosition(ShareRefPtr(&text), 3), Affinity::Downstream);
      fixture.Frame->UpdateRendering();
      CHECK(selection.AbsoluteCaretBounds().X() > 10);
    }

    SECTION("A caret outside editable text isn't painted")
    {
      selection.MoveTo(CreateContainerOffsetPosition(ShareRefPtr(&fixture.TextIn(u8"p")), 2),
                       Affinity::Downstream);
      fixture.Frame->UpdateRendering();
      CHECK_FALSE(fixture.PaintsCaret(u8"#000000"));
    }

    SECTION("The caret blinks")
    {
      selection.MoveTo(CreateContainerOffsetPosition(ShareRefPtr(&text), 2), Affinity::Downstream);
      fixture.Frame->UpdateRendering();
      CHECK(selection.GetCaretAnimator().IsActive());
      CHECK(fixture.PaintsCaret(u8"#FF0000"));

      fixture.Advance(std::chrono::milliseconds(550));
      CHECK_FALSE(fixture.PaintsCaret(u8"#FF0000"));
      fixture.Advance(std::chrono::milliseconds(550));
      CHECK(fixture.PaintsCaret(u8"#FF0000"));

      // Moving the caret shows it again, and restarts the blinking.
      fixture.Advance(std::chrono::milliseconds(550));
      CHECK_FALSE(fixture.PaintsCaret(u8"#FF0000"));
      selection.MoveTo(CreateContainerOffsetPosition(ShareRefPtr(&text), 4), Affinity::Downstream);
      fixture.Frame->UpdateRendering();
      CHECK(fixture.PaintsCaret(u8"#FF0000"));

      // The event handler suspends the blinking while the mouse is down; the next blink, which takes its
      // suspension from the theme's interval, resumes it.
      selection.SetCaretBlinkingSuspended(true);
      CHECK(selection.IsCaretBlinkingSuspended());
      fixture.Advance(std::chrono::milliseconds(550));
      CHECK_FALSE(selection.IsCaretBlinkingSuspended());
    }

    SECTION("A page that prefers a caret that doesn't blink keeps it shown")
    {
      selection.MoveTo(CreateContainerOffsetPosition(ShareRefPtr(&text), 2), Affinity::Downstream);
      fixture.Frame->UpdateRendering();
      fixture.Advance(std::chrono::milliseconds(550));
      CHECK_FALSE(fixture.PaintsCaret(u8"#FF0000"));

      // A hidden caret is shown at its next blink, and stays shown.
      fixture.Frame->SetPrefersNonBlinkingCaret(true);
      CHECK(selection.IsCaretBlinkingSuspended());
      fixture.Advance(std::chrono::milliseconds(550));
      CHECK(fixture.PaintsCaret(u8"#FF0000"));
      fixture.Advance(std::chrono::milliseconds(550));
      CHECK(fixture.PaintsCaret(u8"#FF0000"));

      // It blinks again once the preference is gone.
      fixture.Frame->SetPrefersNonBlinkingCaret(false);
      fixture.Advance(std::chrono::milliseconds(550));
      CHECK_FALSE(fixture.PaintsCaret(u8"#FF0000"));
    }

    SECTION("An unfocused document hides the caret")
    {
      selection.MoveTo(CreateContainerOffsetPosition(ShareRefPtr(&text), 2), Affinity::Downstream);
      fixture.Frame->UpdateRendering();
      fixture.Document->SetFocusedAndActive(false);
      fixture.Frame->UpdateRendering();
      CHECK_FALSE(selection.IsCaretVisible());
      CHECK_FALSE(fixture.PaintsCaret(u8"#FF0000"));
      fixture.Document->SetFocusedAndActive(true);
      fixture.Frame->UpdateRendering();
      CHECK(selection.IsCaretVisible());
      CHECK(fixture.PaintsCaret(u8"#FF0000"));
    }

    SECTION("The arrows move a caret in editable text")
    {
      selection.MoveTo(CreateContainerOffsetPosition(ShareRefPtr(&text), 2), Affinity::Downstream);
      auto &editor = fixture.Document->GetEditor();
      CHECK(editor.GetCommand(u8"MoveRight").Execute());
      CHECK(selection.Selection().Start().DeprecatedEditingOffset() == 3);
      CHECK(editor.GetCommand(u8"MoveWordRight").Execute());
      CHECK(editor.GetCommand(u8"MoveToEndOfLine").Execute());
      CHECK(selection.Selection().Start().DeprecatedEditingOffset() == 19);
      CHECK(editor.GetCommand(u8"MoveToBeginningOfDocument").Execute());
      CHECK(selection.Selection().Start().DeprecatedEditingOffset() == 0);
    }

    SECTION("Removing the text the caret is in")
    {
      selection.MoveTo(CreateContainerOffsetPosition(ShareRefPtr(&text), 2), Affinity::Downstream);
      fixture.Frame->UpdateRendering();
      (void)fixture.ById(u8"e").RemoveChild(text);
      fixture.Frame->UpdateRendering();
      CHECK(selection.IsCaret());
      CHECK(selection.Selection().Start().DeprecatedNode() == &fixture.ById(u8"e"));
    }
  }

  TEST_CASE("FrameSelection: focusing an editing host", "[Editing][FrameSelection][Caret]")
  {
    CaretFixture fixture(u8"<div id=e contenteditable>Editable</div><button id=b>Button</button>");
    auto &selection = fixture.Selection();
    auto &host = fixture.ById(u8"e");

    SECTION("focus() places a caret at its start")
    {
      Downcast<HTMLElement>(host).Focus();
      CHECK(fixture.Document->FocusedElement() == &host);
      CHECK(selection.IsCaret());
      CHECK(selection.Selection().RootEditableElement() == &host);
      CHECK(selection.Selection().VisibleStart() == VisiblePosition(FirstPositionInOrBeforeNode(&host)));
    }

    SECTION("Focusing something else leaves the selection")
    {
      Downcast<HTMLElement>(fixture.ById(u8"b")).Focus();
      CHECK(selection.IsNone());
    }

    SECTION("Placing the selection in it focuses it")
    {
      selection.MoveTo(CreateContainerOffsetPosition(ShareRefPtr(fixture.ById(u8"e").FirstChild()), 3),
                       Affinity::Downstream);
      CHECK(fixture.Document->FocusedElement() == &host);
    }

    SECTION("Sequential navigation places a caret in it")
    {
      CHECK(html::FocusAlgorithms::SequentialNavigation(*fixture.Document, html::FocusDirection::Forward));
      CHECK(fixture.Document->FocusedElement() == &host);
      CHECK(selection.IsCaret());
    }
  }

  TEST_CASE("FrameSelection: the caret moves with a scrolled container", "[Editing][FrameSelection][Caret]")
  {
    CaretFixture fixture(u8"<div id=scroller style=height:40px;overflow:scroll><div style=height:20px></div>"
                         u8"<div id=e contenteditable>Text</div><div style=height:200px></div></div>");
    auto &selection = fixture.Selection();
    selection.MoveTo(CreateContainerOffsetPosition(ShareRefPtr(&fixture.TextIn(u8"e")), 0),
                     Affinity::Downstream);
    fixture.Frame->UpdateRendering();
    auto before = selection.AbsoluteCaretBounds();

    // Scrolling lays nothing out, so it's the scroll that makes the caret's rect stale.
    fixture.ById(u8"scroller").SetScrollTop(10);
    CHECK(selection.AbsoluteCaretBounds().Y() == before.Y() - 10);
  }

  TEST_CASE("RenderBlockFlow: room for the caret at the end of lines", "[Editing][Caret]")
  {
    CaretFixture fixture(
      u8"<div id=clipped contenteditable style=overflow:hidden>Text</div>"
      u8"<div id=padded contenteditable style='overflow:hidden;padding-right:4px'>Text</div>"
      u8"<div id=visible contenteditable>Text</div><div id=plain style=overflow:hidden>Text</div>");
    auto padding = [&](DOMStringView id)
    {
      return Downcast<RenderBlockFlow>(*fixture.ById(id).Renderer()).EndPaddingWidthForCaret();
    };
    CHECK(padding(u8"clipped") == LayoutUnit(CaretWidth()));
    CHECK(padding(u8"padded") == LayoutUnit(0));
    CHECK(padding(u8"visible") == LayoutUnit(0));
    CHECK(padding(u8"plain") == LayoutUnit(0));
  }

  TEST_CASE("FrameSelection: bounds are the same from the box layout", "[Editing][FrameSelection]")
  {
    // Each selects from the start of #a to the end of #b.
    auto page = GENERATE(
      as<utf8_string> {}, u8"<p>some <b id=a>bold</b> text and <b id=b>more</b></p>",
      u8"<p>one <b id=a>two</b></p><p>three</p><p>four <b id=b>five</b> six</p>",
      u8"<div style='width:90px'>some <b id=a>text</b> that wraps on to <b id=b>lines</b> and goes on</div>",
      u8"<div style='height:40px;width:100px;overflow:hidden'><b id=a>one</b><br>two<br>three<br><b "
      u8"id=b>four",
      u8"<div style='padding:10px'>a<img width=30 height=40><b id=a>c</b><img width=30 height=50><b "
      u8"id=b>d</b>",
      u8"<table><tr><td id=a>one</td><td>two</td></tr><tr><td>three</td><td id=b>four</td></tr></table>",
      u8"<div style='float:left;width:50px;height:30px'></div><p id=a>one</p><p>two</p><p id=b>three</p>",
      u8"<div style='writing-mode:vertical-rl;height:90px'><b id=a>some</b> text that <b id=b>wraps</b> "
      u8"on</div>",
      u8"<div style='position:relative;left:20px'><b id=a>one</b> <span>two</span></div><b id=b>three</b>");
    PageInFrameFixture fixture(
      u8"<!DOCTYPE html><style>body{font:16px/20px 'Liberation Sans'}</style>" + page, {400, 300});
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    INFO(std::string(page.begin(), page.end()));
    // The render tree rounds parts of pixels down.
    auto checkClose = [](const RectI &rect, const RectI &expected)
    {
      INFO(std::format("{} {} {} {} for {} {} {} {}", rect.X(), rect.Y(), rect.Width(), rect.Height(),
                       expected.X(), expected.Y(), expected.Width(), expected.Height()));
      CHECK(std::abs(rect.X() - expected.X()) <= 1);
      CHECK(std::abs(rect.Y() - expected.Y()) <= 1);
      CHECK(std::abs(rect.MaxX() - expected.MaxX()) <= 1);
      CHECK(std::abs(rect.MaxY() - expected.MaxY()) <= 1);
    };
    using Clip = FrameSelection::ClipToVisibleContent;
    auto measure = [&](Clip clip)
    {
      (void)document.UpdateLayout();
      document.Selection().MoveTo(FirstPositionInNode(&fixture.ById(u8"a")),
                                  LastPositionInNode(&fixture.ById(u8"b")), Affinity::Downstream);
      return EnclosingRectI(document.Selection().SelectionBounds(clip));
    };
    for (auto clip : {Clip::No, Clip::Yes})
    {
      settings.UsesBoxLayout = false;
      auto expected = measure(clip);
      settings.UsesBoxLayout = true;
      auto bounds = measure(clip);
      CHECK(!bounds.IsEmpty());
      checkClose(bounds, expected);
    }

    // Where an input method's window goes: beside the start, one piece of text, and all of it.
    auto rectsOfRanges = [&]
    {
      (void)document.UpdateLayout();
      auto start = dom::BoundaryPoint {ShareRef<Node>(*fixture.ById(u8"a").FirstChild()), 0};
      auto inText = dom::BoundaryPoint {start.Container, 2};
      auto end = dom::BoundaryPoint {ShareRef<Node>(*fixture.ById(u8"b").FirstChild()), 2};
      return List<RectI> {Editor::FirstRectForRange({start, start}),
                          Editor::FirstRectForRange({start, inText}),
                          Editor::FirstRectForRange({start, end})};
    };
    settings.UsesBoxLayout = false;
    auto expectedRects = rectsOfRanges();
    settings.UsesBoxLayout = true;
    auto rects = rectsOfRanges();
    for (size_t index = 0; index < rects.size(); ++index)
    {
      INFO("range " << index);
      checkClose(rects[index], expectedRects[index]);
    }
  }

  TEST_CASE("FrameSelection: focus() leaves a text field's caret at its start", "[Editing][FrameSelection]")
  {
    PageInFrameFixture fixture(u8"<!DOCTYPE html><input id=i value=text><input id=j>", {400, 300});
    (void)fixture.Document->UpdateLayout();
    auto &field = Downcast<HTMLInputElement>(fixture.ById(u8"i"));
    field.Focus();
    CHECK(field.HTMLTextFormControlElement::SelectionStart() == 0);
    CHECK(field.HTMLTextFormControlElement::SelectionEnd() == 0);

    // It gets back what it had.
    (void)field.SetSelectionRange(1, 3);
    Downcast<HTMLInputElement>(fixture.ById(u8"j")).Focus();
    field.Focus();
    CHECK(field.HTMLTextFormControlElement::SelectionStart() == 1);
    CHECK(field.HTMLTextFormControlElement::SelectionEnd() == 3);
  }
}
