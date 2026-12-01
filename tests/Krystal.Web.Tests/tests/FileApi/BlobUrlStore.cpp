#include "Krystal.Web/FileApi/BlobUrlStore.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Image.Tests/TestImages.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web.Tests/Loader/TestLoader.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web.Tests/StringTestUtils.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/FileApi/Blob.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"
#include <regex>

namespace krys::web::tests
{
  namespace
  {
    KRYS_NODISCARD Ref<Blob> BlobUrlStoreTestBlob(utf8_stringview text, utf8_stringview type) noexcept
    {
      return Blob::Create(List<uint8>(text.begin(), text.end()), type);
    }

    KRYS_NODISCARD StyleImage *BlobUrlStoreTestBackground(Element &element) noexcept
    {
      auto *renderer = element.Renderer();
      REQUIRE(renderer);
      return renderer->Style().BackgroundLayers().UsedValues().begin()->GetImage().TryStyleImage().get();
    }
  }

  TEST_CASE("BlobUrlStore: creating and revoking blob URLs",
            "[FileApi][fileapi:dfn-createObjectURL][fileapi:dfn-revokeObjectURL][fileapi:add-an-entry]"
            "[fileapi:removeTheEntry][fileapi:unicodeBlobURL][fileapi:blob-url-resolve]"
            "[fileapi:blob-url-obtain-object]")
  {
    PaintFixture fixture(u8"<!DOCTYPE html><p>x</p>");
    auto &document = *fixture.Document;
    auto blob = BlobUrlStoreTestBlob(u8"hello", u8"text/plain");

    auto url = BlobUrlStore::CreateObjectUrl(document, *blob);
    // There are no origins, so its origin is "null".
    CHECK(std::regex_match(Narrow(url),
                           std::regex("blob:null/[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-"
                                      "[0-9a-f]{12}")));
    CHECK(BlobUrlStore::CreateObjectUrl(document, *blob) != url);

    // A load of it reads the blob; a fragment doesn't matter.
    CHECK(BlobUrlStore::ObtainBlobObject(net::Url(url)).get() == blob.get());
    CHECK(BlobUrlStore::ObtainBlobObject(net::Url(url + u8"#part")).get() == blob.get());
    auto response = BlobUrlStore::Fetch(net::Url(url));
    REQUIRE(response);
    CHECK(response->MimeType == u8"text/plain");
    CHECK(response->Data->Size() == 5);

    // Revoking it leaves nothing to load; revoking anything else does nothing.
    BlobUrlStore::RevokeObjectUrl(u8"https://example.com/");
    BlobUrlStore::RevokeObjectUrl(u8"not a url");
    BlobUrlStore::RevokeObjectUrl(url);
    CHECK_FALSE(BlobUrlStore::ObtainBlobObject(net::Url(url)));
    CHECK_FALSE(BlobUrlStore::Fetch(net::Url(url)));
  }

  TEST_CASE("BlobUrlStore: a blob's type is the response's", "[FileApi][fileapi:blob-url-resolve]")
  {
    PaintFixture fixture(u8"<!DOCTYPE html><p>x</p>");
    auto blob = BlobUrlStoreTestBlob(u8"p {}", u8"text/css;charset=utf-8");
    auto url = BlobUrlStore::CreateObjectUrl(*fixture.Document, *blob);
    auto response = BlobUrlStore::Fetch(net::Url(url));
    REQUIRE(response);
    CHECK(response->MimeType == u8"text/css");
    CHECK(response->Charset == u8"utf-8");
    BlobUrlStore::RevokeObjectUrl(url);
  }

  TEST_CASE("BlobUrlStore: a document's blob URLs are revoked as it unloads", "[FileApi][fileapi:lifeTime]")
  {
    PaintFixture fixture(u8"<!DOCTYPE html><p>x</p>");
    PaintFixture other(u8"<!DOCTYPE html><p>y</p>");
    auto blob = BlobUrlStoreTestBlob(u8"x", {});
    auto mine = BlobUrlStore::CreateObjectUrl(*fixture.Document, *blob);
    auto theirs = BlobUrlStore::CreateObjectUrl(*other.Document, *blob);

    BlobUrlStore::DocumentWillUnload(*fixture.Document);
    CHECK_FALSE(BlobUrlStore::ObtainBlobObject(net::Url(mine)));
    CHECK(BlobUrlStore::ObtainBlobObject(net::Url(theirs)));
    BlobUrlStore::RevokeObjectUrl(theirs);
  }

  TEST_CASE("BlobUrlStore: a page loads an image from a blob URL", "[FileApi][Loader]")
  {
    LoaderFixture loader;
    PaintFixture fixture(u8"<!DOCTYPE html><div id=box style='width: 6px; height: 4px'>");
    auto blob = Blob::Create(List<uint8>(img::tests::images::PNG.begin(), img::tests::images::PNG.end()),
                             u8"image/png");
    auto url = BlobUrlStore::CreateObjectUrl(*fixture.Document, *blob);
    auto &box = *fixture.Document->GetElementById(u8"box");
    REQUIRE_FALSE(box.SetAttribute(u8"style", u8"width: 6px; height: 4px; background: url(" + url + u8")")
                    .HasException());
    (void)fixture.Painted();
    RunNetworkingTasks();

    // It doesn't ask the host.
    CHECK(loader.Strategy.Requests.empty());
    auto *image = BlobUrlStoreTestBackground(box);
    REQUIRE(image);
    CHECK(image->HasImage());
    CHECK(Contains(fixture.Painted(), u8"draw-pattern-native-image"));
    BlobUrlStore::RevokeObjectUrl(url);
  }
}
