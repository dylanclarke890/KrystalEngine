#include "Krystal.Booey/SystemClipboard.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.PAL/Clipboard.hpp"
#include "Krystal.PAL/IWindow.hpp"
#include <algorithm>

#ifdef _WIN32
  #undef CreateWindow
#endif

namespace krys::boo::tests
{
  namespace
  {
    KRYS_NODISCARD List<uint8> ClipboardTestBytes(utf8_stringview text) noexcept
    {
      const auto *bytes = reinterpret_cast<const uint8 *>(text.data());
      return List<uint8>(bytes, bytes + text.size());
    }
  }

  // Hidden, as it replaces what's on the system clipboard: run it with "[SystemClipboard]".
  TEST_CASE("SystemClipboard: Krystal.PAL's clipboard round trip", "[.][SystemClipboard]")
  {
    auto window = pal::CreateWindow({.Title = "Clipboard", .Size = {100, 100}, .Visible = false});
    REQUIRE(window);
    auto windowHandle = (*window)->GetWindowHandle();

    auto textName = utf8_string(pal::ClipboardFormatName(pal::StandardClipboardFormat::Text));
    auto htmlName = utf8_string(pal::ClipboardFormatName(pal::StandardClipboardFormat::HTML));
    auto filesName = utf8_string(pal::ClipboardFormatName(pal::StandardClipboardFormat::Files));
    utf8_string customName = u8"Krystal Clipboard Test Format";
    List<uint8> customBytes {1, 2, 0, 3};

    pal::ClipboardItem item;
    item.Representations.push_back({textName, ClipboardTestBytes(u8"line one\nline two")});
    item.Representations.push_back({htmlName, ClipboardTestBytes(u8"<b>bold</b>")});
    item.Representations.push_back({filesName, ClipboardTestBytes(u8"C:\\one.txt\nC:\\two words.txt")});
    item.Representations.push_back({customName, customBytes});
    REQUIRE(pal::WriteClipboard(Span<const pal::ClipboardItem>(&item, 1), windowHandle));
    auto changeCount = pal::GetClipboardChangeCount();

    // The names listed are the ones written.
    auto items = pal::GetClipboardItems();
    REQUIRE(items.size() == 1);
    for (auto &name : {textName, htmlName, filesName, customName})
    {
      CHECK(std::ranges::find(items[0].RepresentationNames, name) != items[0].RepresentationNames.end());
    }

    // Each reads back in the form it was written in.
    CHECK(pal::ReadClipboardRepresentation(textName) == ClipboardTestBytes(u8"line one\nline two"));
    CHECK(pal::ReadClipboardRepresentation(htmlName) == ClipboardTestBytes(u8"<b>bold</b>"));
    CHECK(pal::ReadClipboardRepresentation(filesName)
          == ClipboardTestBytes(u8"C:\\one.txt\nC:\\two words.txt"));
    auto custom = pal::ReadClipboardRepresentation(customName);
    REQUIRE(custom);
    REQUIRE(custom->size() >= customBytes.size());
    CHECK(List<uint8>(custom->begin(), custom->begin() + 4) == customBytes);
    CHECK(pal::GetClipboardText() == utf8_string(u8"line one\nline two"));
    CHECK(pal::GetClipboardFiles() == List<utf8_string> {u8"C:\\one.txt", u8"C:\\two words.txt"});

    // A read for a change count that's gone reads nothing.
    CHECK(pal::ReadClipboardRepresentation(textName, 0, changeCount));
    CHECK_FALSE(pal::ReadClipboardRepresentation(textName, 0, changeCount + 1));
    CHECK_FALSE(pal::ReadClipboardRepresentation(textName, 1));

    // Removing a representation keeps the rest.
    REQUIRE(pal::RemoveClipboardRepresentations(Span<const utf8_string>(&htmlName, 1), windowHandle));
    CHECK(pal::GetClipboardChangeCount() != changeCount);
    CHECK_FALSE(pal::HasClipboardRepresentation(htmlName));
    CHECK(pal::GetClipboardText() == utf8_string(u8"line one\nline two"));
    CHECK(pal::HasClipboardRepresentation(customName));

    // Setting a representation replaces it and keeps the rest.
    pal::ClipboardRepresentation replacement {customName, {4, 5, 6}};
    REQUIRE(pal::SetClipboardRepresentations(Span<const pal::ClipboardRepresentation>(&replacement, 1),
                                             windowHandle));
    custom = pal::ReadClipboardRepresentation(customName);
    REQUIRE(custom);
    REQUIRE(custom->size() >= 3);
    CHECK(List<uint8>(custom->begin(), custom->begin() + 3) == List<uint8> {4, 5, 6});
    CHECK(pal::GetClipboardText() == utf8_string(u8"line one\nline two"));

    // Krystal.Web's system clipboard reads the same.
    SystemClipboard systemClipboard;
    CHECK(systemClipboard.Convention() == web::ClipboardConvention::Windows);
    auto buffer = systemClipboard.ReadRepresentation(0, textName);
    REQUIRE(buffer);
    CHECK(buffer->GetSpan().size() == 17);

    REQUIRE(pal::ClearClipboard(windowHandle));
    CHECK(pal::GetClipboardItems().empty());
  }
}
