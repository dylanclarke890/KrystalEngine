#include "Krystal.Web/ClipboardApi/Clipboard.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web/ClipboardApi/ClipboardAlgorithms.hpp"
#include "Krystal.Web/ClipboardApi/ClipboardItem.hpp"
#include "Krystal.Web/FileApi/Blob.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Html/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/Html/Window.hpp"

namespace krys::web::tests
{
  namespace
  {
    /// @brief How a promise settled: whether it was fulfilled, or the exception's code.
    struct ClipboardTestOutcome
    {
      bool Fulfilled {false};
      Maybe<ExceptionCode> Rejected;
    };

    KRYS_NODISCARD ClipboardTestOutcome ClipboardTestSettle(const Ref<Promise<void>> &promise) noexcept
    {
      ClipboardTestOutcome outcome;
      promise->Then([&] { outcome.Fulfilled = true; },
                    [&](const Exception &exception) { outcome.Rejected = exception.Code(); });
      html::EventLoop::Current().RunUntilIdle();
      return outcome;
    }

    template <typename T>
    KRYS_NODISCARD ClipboardTestOutcome ClipboardTestSettle(const Ref<Promise<T>> &promise,
                                                            Maybe<T> &value) noexcept
    {
      ClipboardTestOutcome outcome;
      promise->Then(
        [&](const T &fulfilled)
        {
          outcome.Fulfilled = true;
          value = fulfilled;
        },
        [&](const Exception &exception) { outcome.Rejected = exception.Code(); });
      html::EventLoop::Current().RunUntilIdle();
      return outcome;
    }

    KRYS_NODISCARD utf8_string ClipboardTestBlobText(const Ref<Promise<Ref<Blob>>> &promise) noexcept
    {
      Maybe<Ref<Blob>> blob;
      auto outcome = ClipboardTestSettle(promise, blob);
      return outcome.Fulfilled ? (*blob)->ReadText().ReleaseValue() : utf8_string(u8"<rejected>");
    }

    KRYS_NODISCARD utf8_string ClipboardTestText(const SharedBuffer &buffer) noexcept
    {
      auto span = buffer.GetSpan();
      return utf8_string(reinterpret_cast<const char8_t *>(span.data()), span.size());
    }

    KRYS_NODISCARD const SystemClipboardRepresentation *
      ClipboardTestOther(const RecordingSystemClipboard &clipboard, utf8_stringview name) noexcept
    {
      for (auto &representation : clipboard.Others)
      {
        if (representation.Name == name)
        {
          return &representation;
        }
      }
      return nullptr;
    }

    KRYS_NODISCARD ClipboardItemData ClipboardTestString(Document &document, utf8_stringview string) noexcept
    {
      return Promise<ClipboardItemValue>::CreateResolved(document, DOMString(string));
    }
  }

  TEST_CASE_METHOD(
    css::tests::ValueFixture, "Clipboard::WriteText",
    "[ClipboardApi][clipboard-apis:dom-clipboard-writetext][clipboard-apis:check-clipboard-write-permission]")
  {
    EditorFixture fixture(u8"<p>x</p>");
    auto &document = *fixture.Document;
    auto clipboard = Clipboard::Create(document);
    fixture.Pasteboard.Text = u8"before";

    SECTION("Without a transient activation, it's not allowed")
    {
      auto outcome = ClipboardTestSettle(clipboard->WriteText(u8"after").Value());
      CHECK(outcome.Rejected == ExceptionCode::NotAllowedError);
      CHECK(fixture.Pasteboard.Text == u8"before");
    }

    SECTION("Without focus, it's not allowed")
    {
      document.Window()->NotifyActivated();
      html::FocusAlgorithms::SystemFocusChanged(document, false);
      CHECK(ClipboardTestSettle(clipboard->WriteText(u8"after").Value()).Rejected
            == ExceptionCode::NotAllowedError);
      CHECK(fixture.Pasteboard.Text == u8"before");
    }

    SECTION("With one, the text replaces what's on the clipboard")
    {
      document.Window()->NotifyActivated();
      auto outcome = ClipboardTestSettle(clipboard->WriteText(u8"after").Value());
      CHECK(outcome.Fulfilled);
      CHECK(fixture.Pasteboard.Writes == 1);
      CHECK(fixture.Pasteboard.Text == u8"after");
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Clipboard::Write",
                   "[ClipboardApi][clipboard-apis:dom-clipboard-write]"
                   "[clipboard-apis:write-blobs-and-option-to-the-clipboard]"
                   "[clipboard-apis:write-web-custom-formats]")
  {
    EditorFixture fixture(u8"<p>x</p>");
    auto &document = *fixture.Document;
    auto clipboard = Clipboard::Create(document);
    document.Window()->NotifyActivated();

    SECTION("Well-known types go under their names, and web custom formats under theirs with a map")
    {
      auto item = ClipboardItem::Create(
                    document, {{u8"text/plain", ClipboardTestString(document, u8"plain")},
                               {u8"text/html", ClipboardTestString(document, u8"<b>bold</b>")},
                               {u8"web application/x-custom", ClipboardTestString(document, u8"custom")}})
                    .ReleaseValue();
      auto outcome = ClipboardTestSettle(clipboard->Write({item}).Value());
      CHECK(outcome.Fulfilled);
      CHECK(fixture.Pasteboard.Text == u8"plain");
      CHECK(fixture.Pasteboard.Markup == u8"<b>bold</b>");
      auto *custom = ClipboardTestOther(fixture.Pasteboard, u8"Web Custom Format0");
      REQUIRE(custom);
      CHECK(ClipboardTestText(*custom->Data) == u8"custom");
      auto *map = ClipboardTestOther(fixture.Pasteboard, u8"Web Custom Format Map");
      REQUIRE(map);
      CHECK(ClipboardAlgorithms::ParseWebCustomFormatMap(ClipboardTestText(*map->Data))
            == List<Pair<utf8_string, utf8_string>> {{u8"application/x-custom", u8"Web Custom Format0"}});
    }

    SECTION("A type that isn't supported isn't allowed")
    {
      auto item =
        ClipboardItem::Create(document, {{u8"application/json", ClipboardTestString(document, u8"{}")}})
          .ReleaseValue();
      CHECK(ClipboardTestSettle(clipboard->Write({item}).Value()).Rejected == ExceptionCode::NotAllowedError);
      CHECK(fixture.Pasteboard.Writes == 0);
    }

    SECTION("Data that's rejected isn't allowed")
    {
      auto rejected =
        Promise<ClipboardItemValue>::CreateRejected(document, Exception {ExceptionCode::AbortError});
      rejected->MarkAsHandled();
      auto item = ClipboardItem::Create(document, {{u8"text/plain", krys::move(rejected)}}).ReleaseValue();
      CHECK(ClipboardTestSettle(clipboard->Write({item}).Value()).Rejected == ExceptionCode::NotAllowedError);
      CHECK(fixture.Pasteboard.Writes == 0);
    }

    SECTION("Data still pending is waited for")
    {
      auto pending = Promise<ClipboardItemValue>::Create(document);
      auto item =
        ClipboardItem::Create(document, {{u8"text/plain", ClipboardItemData(pending)}}).ReleaseValue();
      auto written = clipboard->Write({item}).ReleaseValue();
      html::EventLoop::Current().RunUntilIdle();
      CHECK(fixture.Pasteboard.Writes == 0);
      pending->Resolve(DOMString(u8"later"));
      CHECK(ClipboardTestSettle(written).Fulfilled);
      CHECK(fixture.Pasteboard.Text == u8"later");
    }

    SECTION("Without a transient activation, it's not allowed")
    {
      auto item = ClipboardItem::Create(document, {{u8"text/plain", ClipboardTestString(document, u8"a")}})
                    .ReleaseValue();
      EditorFixture inactive(u8"<p>y</p>");
      auto inactiveClipboard = Clipboard::Create(*inactive.Document);
      CHECK(ClipboardTestSettle(inactiveClipboard->Write({item}).Value()).Rejected
            == ExceptionCode::NotAllowedError);
    }
  }

  TEST_CASE_METHOD(
    css::tests::ValueFixture, "Clipboard::ReadText",
    "[ClipboardApi][clipboard-apis:dom-clipboard-readtext][clipboard-apis:check-clipboard-read-permission]")
  {
    EditorFixture fixture(u8"<p>x</p>");
    auto &document = *fixture.Document;
    auto clipboard = Clipboard::Create(document);
    fixture.Pasteboard.Text = u8"pasted";
    Maybe<DOMString> text;

    SECTION("It needs a transient activation and the editor client's permission to paste")
    {
      CHECK(ClipboardTestSettle(clipboard->ReadText().Value(), text).Rejected
            == ExceptionCode::NotAllowedError);
      document.Window()->NotifyActivated();
      CHECK(ClipboardTestSettle(clipboard->ReadText().Value(), text).Rejected
            == ExceptionCode::NotAllowedError);
    }

    SECTION("Allowed, it reads the clipboard's text")
    {
      document.Window()->NotifyActivated();
      fixture.Client->AllowsPaste = true;
      CHECK(ClipboardTestSettle(clipboard->ReadText().Value(), text).Fulfilled);
      CHECK(text == DOMString(u8"pasted"));

      fixture.Pasteboard.Clear();
      CHECK(ClipboardTestSettle(clipboard->ReadText().Value(), text).Rejected
            == ExceptionCode::NotFoundError);
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Clipboard::Read",
                   "[ClipboardApi][clipboard-apis:dom-clipboard-read]"
                   "[clipboard-apis:create-a-clipboarditem-object][clipboard-apis:read-web-custom-format]"
                   "[clipboard-apis:dom-clipboarditem-gettype]")
  {
    EditorFixture fixture(u8"<p>x</p>");
    auto &document = *fixture.Document;
    auto clipboard = Clipboard::Create(document);
    document.Window()->NotifyActivated();
    fixture.Client->AllowsPaste = true;
    fixture.Pasteboard.Text = u8"plain";
    fixture.Pasteboard.Markup = u8"<b>bold</b><script>x()</script>";
    fixture.Pasteboard.Others.push_back(
      {u8"Web Custom Format0", RecordingSystemClipboard::BufferFromText(u8"custom")});
    fixture.Pasteboard.Others.push_back(
      {u8"Web Custom Format Map",
       RecordingSystemClipboard::BufferFromText(u8"{\"application/x-custom\":\"Web Custom Format0\"}")});

    SECTION("An item lists the well-known types and the web custom formats, and reads their data")
    {
      Maybe<ClipboardItems> items;
      REQUIRE(ClipboardTestSettle(clipboard->Read().Value(), items).Fulfilled);
      REQUIRE(items->size() == 1);
      auto &item = items->front();
      CHECK(item->Types() == List<DOMString> {u8"text/plain", u8"text/html", u8"web application/x-custom"});
      CHECK(ClipboardTestBlobText(item->GetType(u8"text/plain").Value()) == u8"plain");
      CHECK(ClipboardTestBlobText(item->GetType(u8"web application/x-custom").Value()) == u8"custom");

      // HTML is sanitized.
      auto markup = ClipboardTestBlobText(item->GetType(u8"text/html").Value());
      CHECK(Narrow(markup).contains("bold"));
      CHECK_FALSE(Narrow(markup).contains("script"));

      // Asking again gives the same promise.
      auto first = item->GetType(u8"text/plain").ReleaseValue();
      CHECK(&*first == &*item->GetType(u8"text/plain").Value());
    }

    SECTION("HTML asked for unsanitized isn't sanitized")
    {
      Maybe<ClipboardItems> items;
      REQUIRE(
        ClipboardTestSettle(clipboard->Read({List<DOMString> {u8"text/html"}}).Value(), items).Fulfilled);
      CHECK(ClipboardTestBlobText(items->front()->GetType(u8"text/html").Value())
            == u8"<b>bold</b><script>x()</script>");
    }

    SECTION("Only optional unsanitized data types can be asked for unsanitized")
    {
      Maybe<ClipboardItems> items;
      CHECK(ClipboardTestSettle(clipboard->Read({List<DOMString> {u8"image/png"}}).Value(), items).Rejected
            == ExceptionCode::NotAllowedError);
    }

    SECTION("Once the clipboard changes, an item's data can't be read")
    {
      Maybe<ClipboardItems> items;
      REQUIRE(ClipboardTestSettle(clipboard->Read().Value(), items).Fulfilled);
      ++fixture.Pasteboard.Changes;
      Maybe<Ref<Blob>> blob;
      CHECK(ClipboardTestSettle(items->front()->GetType(u8"text/plain").Value(), blob).Rejected
            == ExceptionCode::InvalidStateError);
    }

    SECTION("A type the item doesn't have is a NotFoundError")
    {
      Maybe<ClipboardItems> items;
      REQUIRE(ClipboardTestSettle(clipboard->Read().Value(), items).Fulfilled);
      Maybe<Ref<Blob>> blob;
      CHECK(ClipboardTestSettle(items->front()->GetType(u8"image/png").Value(), blob).Rejected
            == ExceptionCode::NotFoundError);
    }

    SECTION("Without focus, it's not allowed")
    {
      html::FocusAlgorithms::SystemFocusChanged(document, false);
      Maybe<ClipboardItems> items;
      CHECK(ClipboardTestSettle(clipboard->Read().Value(), items).Rejected == ExceptionCode::NotAllowedError);
    }

    SECTION("Without permission, it's not allowed")
    {
      fixture.Client->AllowsPaste = false;
      Maybe<ClipboardItems> items;
      CHECK(ClipboardTestSettle(clipboard->Read().Value(), items).Rejected == ExceptionCode::NotAllowedError);
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Window::GetClipboard",
                   "[ClipboardApi][clipboard-apis:h-navigator-clipboard]")
  {
    EditorFixture fixture(u8"<p>x</p>");
    auto *window = fixture.Document->Window();
    REQUIRE(window);
    auto *clipboard = window->GetClipboard();
    REQUIRE(clipboard);
    CHECK(window->GetClipboard() == clipboard);

    // It's the document's: writing needs the window's transient activation.
    window->NotifyActivated();
    CHECK(ClipboardTestSettle(clipboard->WriteText(u8"from the window").Value()).Fulfilled);
    CHECK(fixture.Pasteboard.Text == u8"from the window");
  }
}
