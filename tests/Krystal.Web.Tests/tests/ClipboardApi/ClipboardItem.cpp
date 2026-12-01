#include "Krystal.Web/ClipboardApi/ClipboardItem.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web/FileApi/Blob.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"

namespace krys::web::tests
{
  namespace
  {
    KRYS_NODISCARD ClipboardItemData ClipboardItemTestString(Document &document,
                                                             utf8_stringview string) noexcept
    {
      return Promise<ClipboardItemValue>::CreateResolved(document, DOMString(string));
    }

    /// @brief What a blob promise settles with: the blob's type and text, or the exception's code.
    struct ClipboardItemTestBlob
    {
      Maybe<utf8_string> Type;
      Maybe<utf8_string> Text;
      Maybe<ExceptionCode> Rejected;
    };

    KRYS_NODISCARD ClipboardItemTestBlob
      ClipboardItemTestSettle(const Ref<Promise<Ref<Blob>>> &promise) noexcept
    {
      ClipboardItemTestBlob result;
      promise->Then(
        [&](const Ref<Blob> &blob)
        {
          result.Type = utf8_string(blob->Type());
          result.Text = blob->ReadText().ReleaseValue();
        },
        [&](const Exception &exception) { result.Rejected = exception.Code(); });
      html::EventLoop::Current().RunUntilIdle();
      return result;
    }
  }

  TEST_CASE_METHOD(
    css::tests::ValueFixture, "ClipboardItem: constructing one",
    "[ClipboardApi][clipboard-apis:dom-clipboarditem-clipboarditem]"
    "[clipboard-apis:dom-clipboarditem-presentationstyle][clipboard-apis:dom-clipboarditem-types]")
  {
    EditorFixture fixture(u8"<p>x</p>");
    auto &document = *fixture.Document;

    SECTION("Its types are the keys' MIME types, serialized, web custom formats with their prefix")
    {
      auto item =
        ClipboardItem::Create(document,
                              {{u8"TEXT/Plain", ClipboardItemTestString(document, u8"a")},
                               {u8"web Application/X-Custom;A=B", ClipboardItemTestString(document, u8"b")}},
                              {ClipboardPresentationStyle::Attachment});
      REQUIRE_FALSE(item.HasException());
      CHECK(item.Value()->Types() == List<DOMString> {u8"text/plain", u8"web application/x-custom;a=B"});
      CHECK(item.Value()->PresentationStyle() == ClipboardPresentationStyle::Attachment);
    }

    SECTION("No items, a key that isn't a MIME type, or the same type twice is a TypeError")
    {
      CHECK(ClipboardItem::Create(document, {}).GetException().Code() == ExceptionCode::TypeError);
      CHECK(ClipboardItem::Create(document, {{u8"text", ClipboardItemTestString(document, u8"a")}})
              .GetException()
              .Code()
            == ExceptionCode::TypeError);
      CHECK(ClipboardItem::Create(document, {{u8"text/plain", ClipboardItemTestString(document, u8"a")},
                                             {u8"Text/Plain", ClipboardItemTestString(document, u8"b")}})
              .GetException()
              .Code()
            == ExceptionCode::TypeError);
      // A web custom format isn't the same type as the well-known one.
      CHECK_FALSE(
        ClipboardItem::Create(document, {{u8"text/plain", ClipboardItemTestString(document, u8"a")},
                                         {u8"web text/plain", ClipboardItemTestString(document, u8"b")}})
          .HasException());
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "ClipboardItem::GetType",
                   "[ClipboardApi][clipboard-apis:dom-clipboarditem-gettype]")
  {
    EditorFixture fixture(u8"<p>x</p>");
    auto &document = *fixture.Document;
    auto rejected =
      Promise<ClipboardItemValue>::CreateRejected(document, Exception {ExceptionCode::AbortError});
    rejected->MarkAsHandled();
    auto item =
      ClipboardItem::Create(
        document, {{u8"text/plain", ClipboardItemTestString(document, u8"plain")},
                   {u8"image/png", Promise<ClipboardItemValue>::CreateResolved(
                                     document, Blob::Create(List<uint8> {u8'p', u8'n', u8'g'}, u8"x/y"))},
                   {u8"web application/x-custom", ClipboardItemTestString(document, u8"custom")},
                   {u8"text/html", krys::move(rejected)}})
        .ReleaseValue();

    SECTION("A string becomes a blob of the type")
    {
      auto blob = ClipboardItemTestSettle(item->GetType(u8"text/plain").Value());
      CHECK(blob.Type == utf8_string(u8"text/plain"));
      CHECK(blob.Text == utf8_string(u8"plain"));
    }

    SECTION("A blob is given as it is")
    {
      auto blob = ClipboardItemTestSettle(item->GetType(u8"image/png").Value());
      CHECK(blob.Type == utf8_string(u8"x/y"));
      CHECK(blob.Text == utf8_string(u8"png"));
    }

    SECTION("A web custom format is asked for with its prefix")
    {
      CHECK(ClipboardItemTestSettle(item->GetType(u8"web application/x-custom").Value()).Text
            == utf8_string(u8"custom"));
      CHECK(ClipboardItemTestSettle(item->GetType(u8"application/x-custom").Value()).Rejected
            == ExceptionCode::NotFoundError);
    }

    SECTION("Data that's rejected, or a type the item doesn't have, is a NotFoundError")
    {
      CHECK(ClipboardItemTestSettle(item->GetType(u8"text/html").Value()).Rejected
            == ExceptionCode::NotFoundError);
      CHECK(ClipboardItemTestSettle(item->GetType(u8"image/svg+xml").Value()).Rejected
            == ExceptionCode::NotFoundError);
    }

    SECTION("A type that isn't a MIME type is a TypeError")
    {
      CHECK(item->GetType(u8"plain").GetException().Code() == ExceptionCode::TypeError);
    }
  }

  TEST_CASE("ClipboardItem::Supports", "[ClipboardApi][clipboard-apis:dom-clipboarditem-supports]")
  {
    CHECK(ClipboardItem::Supports(u8"text/plain"));
    CHECK(ClipboardItem::Supports(u8"text/html"));
    CHECK(ClipboardItem::Supports(u8"image/png"));
    CHECK(ClipboardItem::Supports(u8"image/svg+xml"));
    CHECK(ClipboardItem::Supports(u8"text/uri-list"));
    CHECK(ClipboardItem::Supports(u8"web application/x-custom"));
    CHECK_FALSE(ClipboardItem::Supports(u8"application/json"));
    CHECK_FALSE(ClipboardItem::Supports(u8"web nonsense"));
    CHECK_FALSE(ClipboardItem::Supports(u8"text"));
  }
}
