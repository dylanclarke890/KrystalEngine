#include "Krystal.Web/ClipboardApi/ClipboardChangeEvent.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web/ClipboardApi/ClipboardAlgorithms.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/Html/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/Html/Window.hpp"

namespace krys::web::tests
{
  namespace
  {
    /// @brief The `clipboardchange` events fired at a window: their types and change ids.
    struct ClipboardChangeRecord
    {
      int32 Count {0};
      List<DOMString> Types;
      uint64 ChangeId {0};
      bool Bubbles {true};
      bool Trusted {false};
    };

    void RecordClipboardChanges(Window &window, ClipboardChangeRecord &record) noexcept
    {
      window.AddEventListener(DOMStringAtom(event_names::ClipboardChange),
                              Ref<EventListenerCallback>(CreateRef<FunctionListener>(
                                [&record](Event &event)
                                {
                                  auto *change = DynamicDowncast<ClipboardChangeEvent>(event);
                                  REQUIRE(change);
                                  ++record.Count;
                                  record.Types = change->Types();
                                  record.ChangeId = change->ChangeId();
                                  record.Bubbles = event.Bubbles();
                                  record.Trusted = event.IsTrusted();
                                })),
                              false);
    }
  }

  TEST_CASE("ClipboardChangeEvent: constructing one",
            "[ClipboardApi][clipboard-apis:clipboardchangeevent-clipboardchangeevent-type-eventinitdict]")
  {
    ClipboardChangeEventInit init;
    init.Types = {u8"text/plain"};
    init.ChangeId = 7;
    auto event = CreateRef<ClipboardChangeEvent>(DOMStringAtom(event_names::ClipboardChange), init);
    CHECK(event->Types() == List<DOMString> {u8"text/plain"});
    CHECK(event->ChangeId() == 7);
    CHECK(CreateRef<ClipboardChangeEvent>(DOMStringAtom(event_names::ClipboardChange))->Types().empty());
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "ClipboardAlgorithms::FireClipboardChangeEvent",
                   "[ClipboardApi][clipboard-apis:fire-a-clipboardchange-event]"
                   "[clipboard-apis:h-document-focus-steps][clipboard-apis:generate-a-changeid]")
  {
    EditorFixture fixture(u8"<p>x</p>");
    auto &document = *fixture.Document;
    auto &window = *document.Window();
    ClipboardChangeRecord record;
    RecordClipboardChanges(window, record);
    fixture.Pasteboard.Text = u8"text";
    fixture.Pasteboard.Markup = u8"<b>text</b>";
    fixture.Pasteboard.Others.push_back(
      {u8"Web Custom Format0", RecordingSystemClipboard::BufferFromText(u8"c")});
    fixture.Pasteboard.Changes = 5;

    SECTION("A document without a sticky activation that can't read the clipboard isn't told")
    {
      ClipboardAlgorithms::FireClipboardChangeEvent(document);
      CHECK(record.Count == 0);
      CHECK_FALSE(document.IsClipboardChangePending());
    }

    SECTION("With a sticky activation, the window gets the mandatory types and the change count")
    {
      window.NotifyActivated();
      ClipboardAlgorithms::FireClipboardChangeEvent(document);
      CHECK(record.Count == 1);
      CHECK(record.Types == List<DOMString> {u8"text/plain", u8"text/html"});
      CHECK(record.ChangeId == 5);
      CHECK_FALSE(record.Bubbles);
      CHECK(record.Trusted);
    }

    SECTION("A document that may paste is told without an activation")
    {
      fixture.Client->AllowsPaste = true;
      ClipboardAlgorithms::FireClipboardChangeEvent(document);
      CHECK(record.Count == 1);
    }

    SECTION("Without system focus, the event waits until the window gains it, and fires once")
    {
      window.NotifyActivated();
      html::FocusAlgorithms::SystemFocusChanged(document, false);
      ClipboardAlgorithms::FireClipboardChangeEvent(document);
      ClipboardAlgorithms::FireClipboardChangeEvent(document);
      CHECK(record.Count == 0);
      CHECK(document.IsClipboardChangePending());

      fixture.Pasteboard.Changes = 6;
      html::FocusAlgorithms::SystemFocusChanged(document, true);
      CHECK(record.Count == 1);
      CHECK(record.ChangeId == 6);
      CHECK_FALSE(document.IsClipboardChangePending());

      html::FocusAlgorithms::SystemFocusChanged(document, false);
      html::FocusAlgorithms::SystemFocusChanged(document, true);
      CHECK(record.Count == 1);
    }
  }
}
