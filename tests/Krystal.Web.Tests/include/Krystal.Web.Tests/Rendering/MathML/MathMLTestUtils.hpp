#pragma once

#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Types/SharedBuffer.hpp"
#include "Krystal.Text/WOFFFileFormat.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListItems.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDatabase.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace krys::web::tests
{
  /// @brief The box of the element of @p fixture's document with the id @p id, which must have one.
  KRYS_NODISCARD inline RenderBox &BoxById(css::tests::ResolverFixture &fixture, DOMStringView id) noexcept
  {
    auto *renderer = fixture.ById(id).Renderer();
    REQUIRE(renderer);
    return Downcast<RenderBox>(*renderer);
  }

  /// @brief Registers the web-platform-tests math font @p name (in `data/fonts/math`), whose family is its
  /// name.
  inline void RegisterMathFont(const char *name) noexcept
  {
    const auto *family = reinterpret_cast<const char8 *>(name);
    if (!FontDatabase::Singleton().FacesInFamily(utf8_stringview(family, std::strlen(name))).empty())
    {
      return;
    }
    std::ifstream stream(std::filesystem::path {KRYS_WEB_TESTS_DATA_DIR} / "fonts" / "math"
                           / (std::string {name} + ".woff"),
                         std::ios::binary);
    REQUIRE(stream);
    List<uint8> bytes {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
    RefPtr<SharedBuffer> buffer = SharedBuffer::Create(krys::move(bytes));
    REQUIRE(text::ConvertWOFFToSfntIfNecessary(buffer));
    auto span = buffer->GetSpan();
    const auto *data = reinterpret_cast<const byte *>(span.data());
    REQUIRE(FontDatabase::Singleton().AddFontData(List<byte>(data, data + span.size())) == 1u);
  }

  /// @brief Registers the "kern before degree" math font with a negative kern (-40px at 10px), which no
  /// web-platform-tests font has, as the family `radical-kernbeforedegree-400-rulethickness1000`.
  inline void RegisterNegativeKernMathFont() noexcept
  {
    std::ifstream stream(std::filesystem::path {KRYS_WEB_TESTS_DATA_DIR} / "fonts" / "math"
                           / "radical-kernbeforedegree4000-rulethickness1000.woff",
                         std::ios::binary);
    REQUIRE(stream);
    List<uint8> bytes {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
    RefPtr<SharedBuffer> buffer = SharedBuffer::Create(krys::move(bytes));
    REQUIRE(text::ConvertWOFFToSfntIfNecessary(buffer));
    auto span = buffer->GetSpan();
    std::string data(reinterpret_cast<const char *>(span.data()), span.size());
    // In its names, in ASCII and in UTF-16, and in the MATH table's constant, a big-endian 16-bit 4000.
    auto replaceAll = [&](const std::string &from, const std::string &to)
    {
      REQUIRE(data.find(from) != std::string::npos);
      for (auto at = data.find(from); at != std::string::npos; at = data.find(from, at + to.size()))
      {
        data.replace(at, from.size(), to);
      }
    };
    replaceAll("degree4000", "degree-400");
    replaceAll(std::string("e\x00\x34\x00\x30\x00\x30\x00\x30", 9),
               std::string("e\x00\x2D\x00\x34\x00\x30\x00\x30", 9));
    // The table directory's record has the table's offset 8 bytes after its tag.
    auto record = data.find("MATH");
    REQUIRE(record != std::string::npos);
    size_t table = 0;
    for (size_t index = 0; index < 4; ++index)
    {
      table = table << 8 | static_cast<uint8>(data[record + 8 + index]);
    }
    auto constant = data.find(std::string("\x0F\xA0", 2), table);
    REQUIRE(constant != std::string::npos);
    data.replace(constant, 2, std::string("\xF0\x60", 2));
    const auto *patched = reinterpret_cast<const byte *>(data.data());
    REQUIRE(FontDatabase::Singleton().AddFontData(List<byte>(patched, patched + data.size())) == 1u);
  }

  /// @brief A laid out document whose formulas are in the 10px web-platform-tests math font @p font (a
  /// hundredth of a pixel a font unit), with @p body as its body's content.
  KRYS_NODISCARD inline css::tests::ResolverFixture MathFontDocument(const char *font,
                                                                     utf8_stringview body) noexcept
  {
    RegisterMathFont(font);
    utf8_string style = u8"math { font-family: ";
    style += reinterpret_cast<const char8 *>(font);
    style += u8" } mspace { font-size: 10px }";
    css::tests::ResolverFixture fixture {layout::tests::AhemDocument(style, body)};
    layout::tests::CheckDocumentLayoutMatchesRenderTree(*fixture.Document);
    return fixture;
  }

  /// @brief A laid out document whose formulas are in 10px Ahem, with @p body as its body's content and
  /// spaces sized in 10px ems even in scripts.
  KRYS_NODISCARD inline css::tests::ResolverFixture AhemMathDocument(utf8_stringview body) noexcept
  {
    css::tests::ResolverFixture fixture {
      layout::tests::AhemDocument(u8"math { font-family: Ahem } mspace { font-size: 10px }", body)};
    layout::tests::CheckDocumentLayoutMatchesRenderTree(*fixture.Document);
    return fixture;
  }

  /// @brief The border box of the element @p id in @p fixture, relative to the viewport.
  KRYS_NODISCARD inline RectF MathMLBoxOf(css::tests::ResolverFixture &fixture, DOMStringView id) noexcept
  {
    layout::tests::CheckDocumentLayoutMatchesRenderTree(*fixture.Document);
    return fixture.ById(id).BoundingClientRect();
  }

  /// @brief The display list items of type @p TItem that @p fixture's view paints, in order.
  template <typename TItem>
  KRYS_NODISCARD List<TItem> PaintedItems(css::tests::ResolverFixture &fixture) noexcept
  {
    layout::tests::CheckDocumentLayoutMatchesRenderTree(*fixture.Document);
    DisplayListRecorder recorder(SizeF(800, 600));
    fixture.Frame->View()->Paint(recorder, RectI(0, 0, 800, 600));
    List<TItem> items;
    for (const auto &item : recorder.TakeDisplayList()->Items())
    {
      if (const auto *found = std::get_if<TItem>(&item))
      {
        items.push_back(*found);
      }
    }
    return items;
  }

  /// @brief Whether @p actual is within a pixel of @p expected, as web-platform-tests' MathML tests compare.
  KRYS_NODISCARD inline bool Near(float actual, float expected) noexcept
  {
    return std::abs(actual - expected) <= 1.0f;
  }
}
