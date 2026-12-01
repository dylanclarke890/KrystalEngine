#include "Krystal.Web/ClipboardApi/ClipboardAlgorithms.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web/ClipboardApi/ClipboardEvent.hpp"
#include "Krystal.Web/ClipboardApi/SystemClipboard.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/Html/Interaction/DragAndDrop/DataTransfer.hpp"
#include "Krystal.Web/Html/Interaction/DragAndDrop/DataTransferItemList.hpp"
#include "Krystal.Web/Platform/Pasteboard/PasteboardCustomData.hpp"

namespace krys::web::tests
{
  namespace
  {
    /// @brief What the element a clipboard event fired at is called: its id, or its tag name.
    KRYS_NODISCARD utf8_string ClipboardEventTargetName(Event &event) noexcept
    {
      auto *node = DynamicDowncast<Node>(event.Target().get());
      auto *element = node ? DynamicDowncast<Element>(*node) : nullptr;
      if (!element)
      {
        return u8"-";
      }
      auto id = element->Id();
      return id.empty() ? utf8_string(element->LocalName().View()) : utf8_string(id);
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture,
                   "ClipboardAlgorithms::FireClipboardEvent: the event and its target",
                   "[ClipboardApi][clipboard-apis:fire-a-clipboard-event]")
  {
    EditorFixture fixture(u8"<p id=p>The <span id=s>quick</span> fox</p><button id=b>button</button>"
                          u8"<div id=e contenteditable>abc</div>");
    auto &document = *fixture.Document;
    utf8_string target;
    int32 events = 0;
    for (auto *type : {event_names::Copy, event_names::Cut, event_names::Paste})
    {
      ListenWith(fixture, type,
                 [&](Event &event)
                 {
                   ++events;
                   target = ClipboardEventTargetName(event);
                 });
    }
    auto copy = fixture.Listen(event_names::Copy);

    SECTION("A trusted event that bubbles, can be cancelled and crosses shadow boundaries")
    {
      fixture.Select(fixture.TextIn(u8"p"), 0, 3);
      CHECK(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy));
      CHECK(copy->Count == 1);
      CHECK(copy->LastWasTrustedClipboardEvent);
    }

    SECTION("Each kind fires its event")
    {
      fixture.SetCaret(fixture.TextIn(u8"e"), 1);
      (void)ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Cut);
      (void)ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Paste);
      (void)ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::PasteAsPlainText);
      CHECK(events == 3);
      CHECK(copy->Count == 0);
    }

    SECTION("It fires at the element where the selection starts, as in Chrome")
    {
      fixture.Select(*fixture.ById(u8"s").FirstChild(), 1, 3);
      (void)ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy);
      CHECK(target == u8"s");

      fixture.SetCaret(fixture.TextIn(u8"e"), 1);
      (void)ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Paste);
      CHECK(target == u8"e");
    }

    SECTION("Outside an editable context it ignores the focus, as in Chrome")
    {
      Downcast<HTMLElement>(fixture.ById(u8"b")).Focus();
      fixture.Select(*fixture.ById(u8"s").FirstChild(), 1, 3);
      REQUIRE(document.FocusedElement() == &fixture.ById(u8"b"));
      (void)ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy);
      CHECK(target == u8"s");
    }

    SECTION("Without a selection, it fires at the body, whatever has focus")
    {
      Downcast<HTMLElement>(fixture.ById(u8"b")).Focus();
      fixture.Selection().Clear();
      (void)ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy);
      CHECK(target == u8"body");
    }

    SECTION("It returns whether the event wasn't cancelled")
    {
      fixture.Select(fixture.TextIn(u8"p"), 0, 3);
      copy->Cancel = true;
      CHECK_FALSE(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy));
    }
  }

  TEST_CASE_METHOD(
    css::tests::ValueFixture, "ClipboardAlgorithms::FireClipboardEvent: the clipboard event data",
    "[ClipboardApi][clipboard-apis:fire-a-clipboard-event][clipboard-apis:process-an-html-paste-event]")
  {
    EditorFixture fixture(u8"<div id=e contenteditable>abc</div><p id=p>The quick brown fox</p>");
    auto &document = *fixture.Document;

    SECTION("A cancelled copy puts what its listeners wrote on the clipboard")
    {
      RefPtr<DataTransfer> clipboardData;
      ListenWith(fixture, event_names::Copy,
                 [&](Event &event)
                 {
                   clipboardData = ShareRefPtr(Downcast<ClipboardEvent>(event).ClipboardData());
                   REQUIRE(clipboardData);
                   CHECK(clipboardData->CanWriteData());
                   clipboardData->SetData(document, u8"text/plain", u8"written");
                   clipboardData->SetData(document, u8"text/html", u8"<b>written</b><script>x</script>");
                   clipboardData->SetData(document, u8"application/x-custom", u8"custom");
                   event.PreventDefault();
                 });
      fixture.Select(fixture.TextIn(u8"p"), 4, 9);
      CHECK_FALSE(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy));

      CHECK(fixture.Pasteboard.Writes == 1);
      CHECK(fixture.Pasteboard.Text == u8"written");
      CHECK(Narrow(fixture.Pasteboard.Markup).contains("written"));
      CHECK_FALSE(Narrow(fixture.Pasteboard.Markup).contains("script"));
      REQUIRE(fixture.Pasteboard.CustomData);
      auto customData = PasteboardCustomData::FromSharedBuffer(*fixture.Pasteboard.CustomData);
      CHECK(customData.Origin() == document.OriginIdentifierForPasteboard());
      CHECK(customData.ReadStringInCustomData(u8"application/x-custom") == u8"custom");

      // The data can't be used once the event is over.
      CHECK(clipboardData->Types(document).empty());
    }

    SECTION("An uncancelled copy leaves the clipboard to the copy action")
    {
      ListenWith(
        fixture, event_names::Copy, [&](Event &event)
        { Downcast<ClipboardEvent>(event).ClipboardData()->SetData(document, u8"text", u8"ignored"); });
      fixture.Select(fixture.TextIn(u8"p"), 4, 9);
      CHECK(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy));
      CHECK(fixture.Pasteboard.Writes == 0);
    }

    SECTION("Paste listeners read the clipboard")
    {
      fixture.Pasteboard.Text = u8"pasted";
      fixture.Pasteboard.Markup = u8"<i>pasted</i>";
      List<DOMString> types;
      DOMString text;
      DOMString markup;
      ListenWith(fixture, event_names::Paste,
                 [&](Event &event)
                 {
                   auto *clipboardData = Downcast<ClipboardEvent>(event).ClipboardData();
                   REQUIRE(clipboardData);
                   CHECK_FALSE(clipboardData->CanWriteData());
                   types = clipboardData->Types(document);
                   text = clipboardData->GetData(document, u8"text");
                   markup = clipboardData->GetData(document, u8"text/html");
                   event.PreventDefault();
                 });
      fixture.SetCaret(fixture.TextIn(u8"e"), 1);
      CHECK_FALSE(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Paste));
      CHECK(types == List<DOMString> {u8"text/plain", u8"text/html"});
      CHECK(text == u8"pasted");
      // Markup from another application is sanitised: parsed apart, and serialised with its styles inlined.
      CHECK(Narrow(markup).starts_with("<i style=\""));
      CHECK(Narrow(markup).ends_with("\">pasted</i>"));
    }

    SECTION("Pasting as plain text gives its listeners only the plain text")
    {
      fixture.Pasteboard.Text = u8"pasted";
      fixture.Pasteboard.Markup = u8"<i>pasted</i>";
      List<DOMString> types;
      DOMString text;
      ListenWith(fixture, event_names::Paste,
                 [&](Event &event)
                 {
                   auto *clipboardData = Downcast<ClipboardEvent>(event).ClipboardData();
                   CHECK_FALSE(clipboardData->CanWriteData());
                   types = clipboardData->Types(document);
                   text = clipboardData->GetData(document, u8"text/plain");
                 });
      fixture.SetCaret(fixture.TextIn(u8"e"), 1);
      CHECK(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::PasteAsPlainText));
      CHECK(types == List<DOMString> {u8"text/plain"});
      CHECK(text == u8"pasted");
    }

    SECTION("A page reads back the custom types it copied, and other pages don't")
    {
      ListenWith(fixture, event_names::Copy,
                 [&](Event &event)
                 {
                   auto *clipboardData = Downcast<ClipboardEvent>(event).ClipboardData();
                   clipboardData->SetData(document, u8"application/x-custom", u8"custom");
                   event.PreventDefault();
                 });
      DOMString custom;
      List<DOMString> types;
      ListenWith(fixture, event_names::Paste,
                 [&](Event &event)
                 {
                   auto *clipboardData = Downcast<ClipboardEvent>(event).ClipboardData();
                   types = clipboardData->Types(document);
                   custom = clipboardData->GetData(document, u8"application/x-custom");
                 });
      fixture.Select(fixture.TextIn(u8"p"), 4, 9);
      CHECK_FALSE(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy));
      fixture.SetCaret(fixture.TextIn(u8"e"), 1);
      CHECK(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Paste));
      CHECK(types == List<DOMString> {u8"application/x-custom"});
      CHECK(custom == u8"custom");

      EditorFixture other(u8"<div contenteditable>x</div>");
      auto otherData = DataTransfer::CreateForCopyAndPaste(*other.Document, DataTransfer::StoreMode::Readonly,
                                                           Pasteboard::CreateForCopyAndPaste());
      other.Pasteboard.CustomData = fixture.Pasteboard.CustomData;
      CHECK(otherData->Types(*other.Document).empty());
      CHECK(otherData->GetData(*other.Document, u8"application/x-custom").empty());
    }

    SECTION("Files on the clipboard are given to paste listeners")
    {
      fixture.Pasteboard.FilePaths = {u8"C:\\files\\notes.txt"};
      utf8_string name;
      ListenWith(fixture, event_names::Paste,
                 [&](Event &event)
                 {
                   auto &files = Downcast<ClipboardEvent>(event).ClipboardData()->Files(document);
                   REQUIRE(files.Length() == 1);
                   name = files.Item(0)->Name();
                   event.PreventDefault();
                 });
      fixture.SetCaret(fixture.TextIn(u8"e"), 1);
      CHECK_FALSE(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Paste));
      CHECK(name == u8"notes.txt");
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "ClipboardAlgorithms::WriteContentToClipboard: nothing to write",
                   "[ClipboardApi][clipboard-apis:write-content-to-the-clipboard]")
  {
    EditorFixture fixture(u8"<p id=p>The quick brown fox</p>");
    auto &document = *fixture.Document;
    fixture.Pasteboard.Text = u8"before";
    fixture.Select(fixture.TextIn(u8"p"), 4, 9);

    // A cancelled copy whose listeners wrote nothing leaves the clipboard alone.
    auto copy = fixture.Listen(event_names::Copy);
    copy->Cancel = true;
    CHECK_FALSE(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy));
    CHECK(fixture.Pasteboard.Writes == 0);
    CHECK(fixture.Pasteboard.Text == u8"before");
  }

  TEST_CASE_METHOD(
    css::tests::ValueFixture,
    "ClipboardAlgorithms::WriteContentToClipboard: a cancelled copy that clears the data clears "
    "the clipboard",
    "[ClipboardApi][clipboard-apis:write-content-to-the-clipboard]")
  {
    EditorFixture fixture(u8"<p id=p>The quick brown fox</p>");
    auto &document = *fixture.Document;
    fixture.Pasteboard.Text = u8"before";
    fixture.Select(fixture.TextIn(u8"p"), 4, 9);
    ListenWith(fixture, event_names::Copy,
               [&](Event &event)
               {
                 Downcast<ClipboardEvent>(event).ClipboardData()->ClearData();
                 event.PreventDefault();
               });
    CHECK_FALSE(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy));
    CHECK(fixture.Pasteboard.Text.empty());
  }

  TEST_CASE_METHOD(
    css::tests::ValueFixture,
    "ClipboardAlgorithms::WriteContentToClipboard: a cancelled copy that clears a type removes "
    "only that type",
    "[ClipboardApi][clipboard-apis:write-content-to-the-clipboard]")
  {
    EditorFixture fixture(u8"<p id=p>The quick brown fox</p>");
    auto &document = *fixture.Document;
    fixture.Pasteboard.Text = u8"before";
    fixture.Pasteboard.Markup = u8"<b>before</b>";
    fixture.Select(fixture.TextIn(u8"p"), 4, 9);
    ListenWith(fixture, event_names::Copy,
               [&](Event &event)
               {
                 Downcast<ClipboardEvent>(event).ClipboardData()->ClearData(u8"text/html");
                 event.PreventDefault();
               });
    CHECK_FALSE(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy));
    CHECK(fixture.Pasteboard.Writes == 0);
    CHECK(fixture.Pasteboard.RemovedNames == List<utf8_string> {u8"HTML Format"});
    CHECK(fixture.Pasteboard.Markup.empty());
    CHECK(fixture.Pasteboard.Text == u8"before");
  }

  TEST_CASE_METHOD(css::tests::ValueFixture,
                   "ClipboardAlgorithms::FireClipboardEvent: clear-was-called and types-to-clear follow the "
                   "listeners' calls",
                   "[ClipboardApi][clipboard-apis:fire-a-clipboard-event]")
  {
    EditorFixture fixture(u8"<p id=p>The quick brown fox</p>");
    auto &document = *fixture.Document;
    fixture.Select(fixture.TextIn(u8"p"), 4, 9);

    SECTION("Setting a type that was cleared takes it off the list, and the last one clears the flag")
    {
      ListenWith(fixture, event_names::Copy,
                 [&](Event &event)
                 {
                   auto clipboardData = Downcast<ClipboardEvent>(event).ClipboardData();
                   clipboardData->ClearData(u8"text/plain");
                   clipboardData->ClearData(u8"text/html");
                   CHECK(clipboardData->ClearWasCalled());
                   clipboardData->SetData(document, u8"text/plain", u8"after");
                   CHECK(clipboardData->ClearWasCalled());
                   CHECK(clipboardData->TypesToClear() == List<DOMString> {u8"text/html"});
                   clipboardData->SetData(document, u8"text/html", u8"<b>after</b>");
                   CHECK_FALSE(clipboardData->ClearWasCalled());
                 });
      CHECK(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy));
    }

    SECTION("Setting anything after clearing everything clears the flag")
    {
      ListenWith(fixture, event_names::Copy,
                 [&](Event &event)
                 {
                   auto clipboardData = Downcast<ClipboardEvent>(event).ClipboardData();
                   clipboardData->Items(document).Clear();
                   CHECK(clipboardData->ClearWasCalled());
                   CHECK(clipboardData->TypesToClear().empty());
                   clipboardData->SetData(document, u8"text/plain", u8"after");
                   CHECK_FALSE(clipboardData->ClearWasCalled());
                 });
      CHECK(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy));
    }

    SECTION("A paste's listeners can't clear its data")
    {
      ListenWith(fixture, event_names::Paste,
                 [&](Event &event)
                 {
                   auto clipboardData = Downcast<ClipboardEvent>(event).ClipboardData();
                   clipboardData->ClearData();
                   CHECK_FALSE(clipboardData->ClearWasCalled());
                 });
      CHECK(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Paste));
    }
  }

  TEST_CASE("ClipboardAlgorithms::OsSpecificWellKnownFormat",
            "[ClipboardApi][clipboard-apis:os-specific-well-known-format]")
  {
    using enum ClipboardConvention;
    CHECK(ClipboardAlgorithms::OsSpecificWellKnownFormat(Windows, u8"text/plain") == u8"UnicodeText");
    CHECK(ClipboardAlgorithms::OsSpecificWellKnownFormat(Windows, u8"Text/HTML; charset=utf-8")
          == u8"HTML Format");
    CHECK(ClipboardAlgorithms::OsSpecificWellKnownFormat(Windows, u8"image/png") == u8"PNG");
    CHECK(ClipboardAlgorithms::OsSpecificWellKnownFormat(Windows, u8"image/svg+xml") == u8"image/svg+xml");
    CHECK(ClipboardAlgorithms::OsSpecificWellKnownFormat(MacOS, u8"text/plain")
          == u8"public.utf8-plain-text");
    CHECK(ClipboardAlgorithms::OsSpecificWellKnownFormat(MacOS, u8"image/png") == u8"public.png");
    CHECK(ClipboardAlgorithms::OsSpecificWellKnownFormat(Linux, u8"text/html") == u8"text/html");
    CHECK(ClipboardAlgorithms::OsSpecificWellKnownFormat(Windows, u8"image/jpeg").empty());
  }

  TEST_CASE("ClipboardAlgorithms: the custom format names",
            "[ClipboardApi][clipboard-apis:to-os-specific-custom-map-name]"
            "[clipboard-apis:to-os-specific-custom-name]")
  {
    using enum ClipboardConvention;
    CHECK(ClipboardAlgorithms::OsSpecificCustomMapName(Windows) == u8"Web Custom Format Map");
    CHECK(ClipboardAlgorithms::OsSpecificCustomMapName(MacOS) == u8"org.w3.web-custom-format.map");
    CHECK(ClipboardAlgorithms::OsSpecificCustomMapName(Linux)
          == u8"application/web;type=\"custom/formatmap\"");
    CHECK(ClipboardAlgorithms::OsSpecificCustomName(Windows) == u8"Web Custom Format");
    CHECK(ClipboardAlgorithms::OsSpecificCustomName(MacOS) == u8"org.w3.web-custom-format.type-");
    CHECK(ClipboardAlgorithms::OsSpecificCustomName(Linux) == u8"application/web;type=\"custom/format");
  }

  TEST_CASE("ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat",
            "[ClipboardApi][clipboard-apis:to-well-known-mime-type-from-os-specific-format]")
  {
    using enum ClipboardConvention;
    CHECK(ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat(Windows, u8"UnicodeText")
          == u8"text/plain");
    CHECK(ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat(Windows, u8"HTML Format")
          == u8"text/html");
    CHECK(ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat(Windows, u8"PNG") == u8"image/png");
    CHECK(ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat(MacOS, u8"public.html")
          == u8"text/html");
    CHECK(ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat(Linux, u8"image/svg+xml")
          == u8"image/svg+xml");
    CHECK_FALSE(ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat(Windows, u8"FileDrop"));
    CHECK_FALSE(ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat(Windows, u8"text/plain"));
  }

  TEST_CASE_METHOD(css::tests::ValueFixture,
                   "ClipboardAlgorithms::WriteContentToClipboard: clearing a page's own type removes it from "
                   "its custom data",
                   "[ClipboardApi][clipboard-apis:write-content-to-the-clipboard]")
  {
    EditorFixture fixture(u8"<p id=p>The quick brown fox</p><div id=e contenteditable>x</div>");
    auto &document = *fixture.Document;
    fixture.Select(fixture.TextIn(u8"p"), 4, 9);

    // A first copy writes text and two types of the page's own, and a second clears one of them.
    bool clear = false;
    ListenWith(fixture, event_names::Copy,
               [&](Event &event)
               {
                 auto *clipboardData = Downcast<ClipboardEvent>(event).ClipboardData();
                 if (clear)
                 {
                   clipboardData->ClearData(u8"application/x-one");
                 }
                 else
                 {
                   clipboardData->SetData(document, u8"text/plain", u8"text");
                   clipboardData->SetData(document, u8"application/x-one", u8"one");
                   clipboardData->SetData(document, u8"application/x-two", u8"two");
                 }
                 event.PreventDefault();
               });
    CHECK_FALSE(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy));
    clear = true;
    CHECK_FALSE(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Copy));
    CHECK(fixture.Pasteboard.Text == u8"text");
    REQUIRE(fixture.Pasteboard.CustomData);
    CHECK(PasteboardCustomData::FromSharedBuffer(*fixture.Pasteboard.CustomData).OrderedTypes()
          == List<utf8_string> {u8"text/plain", u8"application/x-two"});

    List<DOMString> types;
    ListenWith(fixture, event_names::Paste, [&](Event &event)
               { types = Downcast<ClipboardEvent>(event).ClipboardData()->Types(document); });
    fixture.SetCaret(fixture.TextIn(u8"e"), 1);
    CHECK(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Paste));
    CHECK(types == List<DOMString> {u8"text/plain", u8"application/x-two"});
  }

  TEST_CASE_METHOD(
    css::tests::ValueFixture,
    "ClipboardAlgorithms::FireClipboardEvent: a paste listener can't read the clipboard once it "
    "has changed",
    "[ClipboardApi][clipboard-apis:fire-a-clipboard-event]")
  {
    EditorFixture fixture(u8"<div id=e contenteditable>x</div>");
    auto &document = *fixture.Document;
    fixture.Pasteboard.Text = u8"pasted";
    DOMString before;
    DOMString after;
    List<DOMString> typesAfter;
    ListenWith(fixture, event_names::Paste,
               [&](Event &event)
               {
                 auto *clipboardData = Downcast<ClipboardEvent>(event).ClipboardData();
                 before = clipboardData->GetData(document, u8"text/plain");
                 // Another application copies something.
                 fixture.Pasteboard.Text = u8"changed";
                 ++fixture.Pasteboard.Changes;
                 after = clipboardData->GetData(document, u8"text/plain");
                 typesAfter = clipboardData->Types(document);
               });
    fixture.SetCaret(fixture.TextIn(u8"e"), 1);
    CHECK(ClipboardAlgorithms::FireClipboardEvent(document, ClipboardEventKind::Paste));
    CHECK(before == u8"pasted");
    CHECK(after.empty());
    // Its data is protected: the types can still be seen.
    CHECK(typesAfter == List<DOMString> {u8"text/plain"});
  }
}
