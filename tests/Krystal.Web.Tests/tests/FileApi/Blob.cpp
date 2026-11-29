#include "Krystal.Web/FileApi/Blob.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web.Tests/StringTestUtils.hpp"
#include "Krystal.Web/Dom/Types/Promise.hpp"
#include "Krystal.Web/FileApi/File.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

namespace krys::web::tests
{
  namespace
  {
    KRYS_NODISCARD std::string BlobText(const Blob &blob) noexcept
    {
      auto text = blob.ReadText();
      REQUIRE(text.HasValue());
      return Narrow(text.Value());
    }

    KRYS_NODISCARD List<uint8> Bytes(std::string_view text) noexcept
    {
      return List<uint8>(text.begin(), text.end());
    }

    /// @brief A file in the temporary directory with the given contents, removed when it goes.
    struct TemporaryFile
    {
      std::filesystem::path Path;

      TemporaryFile(std::string_view name, std::string_view contents) noexcept
          : Path(std::filesystem::temp_directory_path() / "Krystal.Web.Tests" / name)
      {
        std::filesystem::create_directories(Path.parent_path());
        std::ofstream file(Path, std::ios::binary);
        file.write(contents.data(), static_cast<std::streamsize>(contents.size()));
      }

      ~TemporaryFile() noexcept
      {
        std::error_code error;
        std::filesystem::remove(Path, error);
      }

      KRYS_NODISCARD utf8_string PathString() const noexcept
      {
        return Path.u8string();
      }
    };
  }

  TEST_CASE(
    "Blob: parts, types and slices",
    "[FileApi][fileapi:dom-blob-blob][fileapi:process-blob-parts][fileapi:convert-line-endings-to-native]"
    "[fileapi:dfn-slice][fileapi:slice-blob][fileapi:dfn-size][fileapi:dfn-type]")
  {
    SECTION("Empty")
    {
      auto blob = Blob::Create();
      CHECK(blob->Size() == 0);
      CHECK(blob->Type().empty());
      CHECK(BlobText(*blob).empty());
      CHECK_FALSE(blob->IsFile());
    }

    SECTION("Parts: bytes, strings and other blobs, in order")
    {
      auto inner = Blob::Create(Bytes("inner"), u8"text/plain");
      List<BlobPartVariant> parts;
      parts.emplace_back(Bytes("ab"));
      parts.emplace_back(u8"cd");
      parts.emplace_back(RefPtr<Blob>(inner));
      parts.emplace_back(u8"é");
      auto blob = Blob::Create(krys::move(parts), {.Type = u8"Text/Plain;Charset=UTF-8"});
      CHECK(BlobText(*blob) == "abcdinner\xC3\xA9");
      CHECK(blob->Size() == 11);
      CHECK(blob->MemoryCost() == 11);
      // The neighbouring bytes and strings are one item; the blob's are its own.
      CHECK(blob->Data().Items().size() == 3);
      // The type is lowercased.
      CHECK(blob->Type() == u8"text/plain;charset=utf-8");
    }

    SECTION("Types outside printable ASCII are dropped")
    {
      // The user agent's blobs are typed as a page's are.
      CHECK(Blob::Create(Bytes("x"), u8"Image/PNG")->Type() == u8"image/png");
      CHECK(Blob::Create(Bytes("x"), u8"image/p\u00E9ng")->Type().empty());
      CHECK(Blob::NormalizedContentType(u8"text/pl\tain").empty());
      CHECK(Blob::NormalizedContentType(u8"text/pl\u00E9in").empty());
      CHECK(Blob::NormalizedContentType(u8"IMAGE/PNG") == u8"image/png");
    }

    SECTION("Native line endings")
    {
      List<BlobPartVariant> parts;
      parts.emplace_back(u8"a\nb\r\nc\rd");
      parts.emplace_back(Bytes("e\nf"));
      auto blob = Blob::Create(krys::move(parts), {.Endings = EndingType::Native});
      // On Windows, CRLF; bytes are left alone.
      CHECK(BlobText(*blob) == "a\r\nb\r\nc\r\nde\nf");

      List<BlobPartVariant> transparent;
      transparent.emplace_back(u8"a\nb");
      CHECK(BlobText(*Blob::Create(krys::move(transparent), {})) == "a\nb");
    }

    SECTION("Slices")
    {
      List<BlobPartVariant> parts;
      parts.emplace_back(Bytes("0123"));
      parts.emplace_back(RefPtr<Blob>(Blob::Create(Bytes("4567"), {})));
      parts.emplace_back(u8"89");
      auto blob = Blob::Create(krys::move(parts), {.Type = u8"text/plain"});

      // Across items.
      auto middle = blob->Slice(2, 7, u8"TEXT/X");
      CHECK(BlobText(*middle) == "23456");
      CHECK(middle->Size() == 5);
      CHECK(middle->Type() == u8"text/x");
      CHECK(middle->MemoryCost() == 5);

      // From the end.
      CHECK(BlobText(*blob->Slice(-3, -1, {})) == "78");
      CHECK(BlobText(*blob->Slice(-100, 2, {})) == "01");

      // Clamped.
      CHECK(BlobText(*blob->Slice(8, 100, {})) == "89");
      CHECK(blob->Slice(6, 3, {})->Size() == 0);
      CHECK(blob->Slice(10, 12, {})->Size() == 0);

      // A slice of a slice.
      CHECK(BlobText(*middle->Slice(1, 3, {})) == "34");

      // Without a start, from the first byte; without an end, to the last; without a type, untyped.
      auto whole = blob->Slice();
      CHECK(BlobText(*whole) == "0123456789");
      CHECK(whole->Type().empty());
      CHECK(BlobText(*blob->Slice(7)) == "789");
      CHECK(BlobText(*blob->Slice(null, 2)) == "01");

      // A slice from the start keeps the memory of its span.
      CHECK(blob->Slice(0, 4)->MemoryCost() == 4);
      CHECK(blob->Slice(0, 0)->MemoryCost() == 0);
    }

    SECTION("Text decodes UTF-8")
    {
      // A byte order mark is dropped, and invalid bytes become replacement characters.
      auto blob = Blob::Create(Bytes("\xEF\xBB\xBF"
                                     "a\xFF"
                                     "b"),
                               {});
      CHECK(BlobText(*blob)
            == "a\xEF\xBF\xBD"
               "b");
      auto bytes = blob->ReadBytes();
      REQUIRE(bytes.HasValue());
      CHECK(bytes.Value().size() == 6);
    }
  }

  TEST_CASE(
    "File: files on disk and from parts",
    "[FileApi][fileapi:dfn-file][fileapi:dfn-name][fileapi:dfn-lastModified][fileapi:file-error-read]")
  {
    SECTION("A file on disk")
    {
      TemporaryFile temporary("notes.txt", "hello, file");
      auto file = File::Create(temporary.PathString());
      CHECK(file->IsFile());
      CHECK(file->Name() == u8"notes.txt");
      CHECK(file->Path() == temporary.PathString());
      CHECK(file->Type() == u8"text/plain");
      CHECK(file->Size() == 11);
      CHECK(BlobText(*file) == "hello, file");
      CHECK_FALSE(file->IsDirectory());

      // Its modification time, in milliseconds since the epoch.
      using namespace std::chrono;
      auto now = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
      CHECK(file->LastModified() <= now);
      CHECK(file->LastModified() > now - 60'000);

      // Slices read their range of the file.
      CHECK(BlobText(*file->Slice(7, 11, {})) == "file");

      // A name of its own.
      auto renamed = File::Create(temporary.PathString(), u8"shown.PNG");
      CHECK(renamed->Name() == u8"shown.PNG");
      CHECK(renamed->Type() == u8"image/png");
      CHECK(BlobText(*renamed) == "hello, file");
    }

    SECTION("A file that's gone")
    {
      utf8_string path;
      RefPtr<File> file;
      {
        TemporaryFile temporary("gone.dat", "x");
        path = temporary.PathString();
        file = File::Create(path);
      }
      CHECK(file->Type().empty());
      CHECK(file->Size() == 0);
      auto bytes = file->ReadBytes();
      REQUIRE(bytes.HasException());
      CHECK(bytes.GetException().Code() == ExceptionCode::NotFoundError);
    }

    SECTION("A directory")
    {
      auto directory = File::Create(std::filesystem::temp_directory_path().u8string());
      CHECK(directory->IsDirectory());
    }

    SECTION("From parts")
    {
      List<BlobPartVariant> parts;
      parts.emplace_back(u8"made");
      auto file = File::Create(krys::move(parts), u8"made.txt", {{.Type = u8"text/plain"}, 1'234});
      CHECK(file->Name() == u8"made.txt");
      CHECK(file->Path().empty());
      CHECK(file->Type() == u8"text/plain");
      CHECK(file->LastModified() == 1'234);
      CHECK(BlobText(*file) == "made");

      // Without a time, it's now.
      List<BlobPartVariant> moreParts;
      auto now = File::Create(krys::move(moreParts), u8"now", {});
      CHECK(now->LastModifiedOverride());
      CHECK(*now->LastModifiedOverride() > 0);
    }

    SECTION("From a blob or another file")
    {
      auto blob = Blob::Create(Bytes("data"), u8"application/x-test");
      auto file = File::Create(*blob, u8"named");
      CHECK(file->Name() == u8"named");
      CHECK(file->Type() == u8"application/x-test");
      CHECK(BlobText(*file) == "data");

      auto copy = File::Create(*file, std::nullopt);
      CHECK(copy->Name() == u8"named");
      CHECK(copy->LastModifiedOverride() == file->LastModifiedOverride());
      auto renamed = File::Create(*file, Maybe<utf8_stringview>(u8"other"));
      CHECK(renamed->Name() == u8"other");
      CHECK(BlobText(*renamed) == "data");
    }

    SECTION("Types by extension")
    {
      CHECK(File::ContentTypeForFile(u8"C:/a/b.HTML") == u8"text/html");
      CHECK(File::ContentTypeForFile(u8"photo.jpeg") == u8"image/jpeg");
      CHECK(File::ContentTypeForFile(u8"archive.unknown").empty());
      CHECK(File::ContentTypeForFile(u8"noextension").empty());
    }
  }

  TEST_CASE("FileList: items and paths", "[FileApi][fileapi:dfn-length][fileapi:dfn-item]")
  {
    auto empty = FileList::Create();
    CHECK(empty->IsEmpty());
    CHECK(empty->Length() == 0);
    CHECK(empty->Item(0) == nullptr);

    List<Ref<File>> files;
    files.push_back(File::Create(u8"C:/one.txt"));
    files.push_back(File::Create(u8"C:/two.png"));
    auto list = FileList::Create(krys::move(files));
    CHECK(list->Length() == 2);
    REQUIRE(list->Item(1));
    CHECK(list->Item(1)->Name() == u8"two.png");
    CHECK(list->Item(2) == nullptr);
    CHECK(list->Paths() == List<utf8_string> {u8"C:/one.txt", u8"C:/two.png"});
  }

  TEST_CASE("Blob: text() and bytes() promise the blob's contents",
            "[FileApi][fileapi:dom-blob-text][fileapi:dom-blob-bytes]")
  {
    PaintFixture fixture(u8"<!DOCTYPE html><p>x</p>");
    auto &document = *fixture.Document;
    auto blob = Blob::Create(Bytes("caf\xC3\xA9"), {});

    Maybe<utf8_string> text;
    Maybe<List<uint8>> bytes;
    blob->Text(document)->Then([&](const utf8_string &value) { text = value; }, [](const Exception &) {});
    blob->Bytes(document)->Then([&](const List<uint8> &value) { bytes = value; }, [](const Exception &) {});
    // They're settled in a task on the file reading task source.
    CHECK_FALSE(text);
    html::EventLoop::Current().RunUntilIdle();
    CHECK(text == utf8_string(u8"café"));
    CHECK(bytes == Bytes("caf\xC3\xA9"));

    SECTION("A file that's gone rejects them with a NotFoundError")
    {
      utf8_string path;
      {
        TemporaryFile temporary("gone-later.txt", "x");
        path = temporary.PathString();
      }
      Maybe<ExceptionCode> rejected;
      File::Create(path)->Text(document)->Then([](const utf8_string &) {}, [&](const Exception &exception)
                                               { rejected = exception.Code(); });
      html::EventLoop::Current().RunUntilIdle();
      CHECK(rejected == ExceptionCode::NotFoundError);
    }
  }
}
