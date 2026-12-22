#include "Krystal.Web/Layout/FormattingContexts/Block/FileInputLayout.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Layout/LayoutTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/FileApi/File.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"

namespace krys::web::layout::tests
{
  using css::tests::ResolverFixture;

  TEST_CASE("FileInputLayout: file inputs", "[Layout][FileInputLayout][html-file-inputs]")
  {
    // Ahem's glyphs are 10 pixels wide, and 8 above the baseline and 2 below.
    ResolverFixture fixture {AhemDocument(u8"#many { line-height: 25px }",
                                          u8"<input type=file id=one><input type=file id=many multiple>"
                                          u8"<input id=text><p id=p></p>")};
    (void)fixture.Document->UpdateLayout();
    CHECK_FALSE(FileInputOf(nullptr));
    CHECK_FALSE(FileInputOf(&fixture.ById(u8"text")));
    CHECK_FALSE(FileInputOf(&fixture.ById(u8"p")));
    const auto *one = FileInputOf(&fixture.ById(u8"one"));
    const auto *many = FileInputOf(&fixture.ById(u8"many"));
    REQUIRE(one);
    REQUIRE(many);
    const auto &style = *one->ExistingComputedStyle();
    CHECK(FileInputButton(*one)->ParentNode() == one->UserAgentShadowRoot());

    // "no file selected" is 16 characters, and "no files selected" 17.
    CHECK(FileInputTextStart(LayoutUnit(100.4)) == 104_lu);
    CHECK(FileInputContentWidth(*one, style, 176_lu) == 340_lu);
    CHECK(FileInputContentWidth(*one, style, 177_lu) == 341_lu);
    CHECK(FileInputContentWidth(*many, style, 177_lu) == 351_lu);

    CHECK(FileInputText(*one, style, 0_lu).empty());
    CHECK(FileInputText(*one, style, -20_lu).empty());
    CHECK(FileInputText(*one, style, 160_lu) == u8"no file selected");
    CHECK(FileInputText(*many, style, 170_lu) == u8"no files selected");

    CHECK(FileInputLineBaseline(style) == 8_lu);
    CHECK(FileInputLineBaseline(*many->ExistingComputedStyle()) == 15_lu);

    // A chosen file's name, if there's any room for it.
    List<Ref<File>> files;
    files.push_back(File::Create(u8"C:/drops/a.txt"));
    Downcast<HTMLInputElement>(fixture.ById(u8"one")).SetFiles(FileList::Create(krys::move(files)));
    CHECK(FileInputText(*one, style, 160_lu) == u8"a.txt");
    CHECK(FileInputText(*one, style, 0_lu).empty());
    CHECK(FileInputText(*one, style, -20_lu).empty());
  }
}
