#include "Krystal.Web/SVG/Elements/SVGTextContentElement.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Geometry/DOMPoint.hpp"
#include "Krystal.Web/Geometry/DOMRect.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"

namespace krys::web::svg::tests
{
  using Catch::Approx;
  using css::tests::ResolverFixture;

  namespace
  {
    KRYS_NODISCARD SVGTextContentElement &TextById(Document &document, DOMStringView id) noexcept
    {
      auto element = document.GetElementById(id);
      krys_assert(element);
      return Downcast<SVGTextContentElement>(Downcast<SVGElement>(*element));
    }
  }

  TEST_CASE("SVGTextContentElement: the queries",
            "[SVG][SVGTextContentElement][svg:InterfaceSVGTextContentElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=200 height=100>)html"
      u8R"html(<text id=t x=10 y=20 rotate="0 30">a&#xE9;&#x20AC;b</text></svg></body>)html"};
    auto &text = TextById(*fixture.Document, u8"t");

    // Characters are counted as the DOM counts them, in UTF-8 code units: "é" is two and "€" three.
    CHECK(text.GetNumberOfChars() == 7);
    CHECK(text.GetComputedTextLength() == Approx(35.59375));
    CHECK(text.GetSubStringLength(1, 2).ReleaseValue() == Approx(8.8984375));

    auto start = text.GetStartPositionOfChar(0).ReleaseValue();
    auto end = text.GetEndPositionOfChar(0).ReleaseValue();
    CHECK(start->X() == Approx(10));
    CHECK(start->Y() == Approx(20));
    CHECK(end->X() == Approx(18.8984375));
    CHECK(end->Y() == Approx(20));
    CHECK(text.GetRotationOfChar(0).ReleaseValue() == 0);

    auto extent = text.GetExtentOfChar(0).ReleaseValue();
    CHECK(extent->X() == Approx(10));
    CHECK(extent->Width() == Approx(8.8984375));
    CHECK(extent->Height() == Approx(17.875));

    // The rotate list has a value for each character, the last one repeating for the rest. A code unit inside
    // a character answers for the whole character.
    for (uint32 charnum : {1u, 2u})
    {
      CAPTURE(charnum);
      CHECK(text.GetRotationOfChar(charnum).ReleaseValue() == 30);
      auto rotatedStart = text.GetStartPositionOfChar(charnum).ReleaseValue();
      auto rotatedEnd = text.GetEndPositionOfChar(charnum).ReleaseValue();
      CHECK(rotatedStart->X() == Approx(18.8984375));
      CHECK(rotatedStart->Y() == Approx(20));
      CHECK(rotatedEnd->X() == Approx(26.60471));
      CHECK(rotatedEnd->Y() == Approx(24.449219));
    }
    CHECK(text.GetRotationOfChar(6).ReleaseValue() == 30);
    CHECK(text.GetStartPositionOfChar(3).ReleaseValue()->X() == Approx(27.796875));
    CHECK(text.GetStartPositionOfChar(6).ReleaseValue()->X() == Approx(36.6953125));

    CHECK(text.GetCharNumAtPosition({15, 15}) == 0);
    CHECK(text.GetCharNumAtPosition({0, 0}) == -1);

    // Character numbers past the text throw.
    CHECK(text.GetStartPositionOfChar(7).GetException().Code() == ExceptionCode::IndexSizeError);
    CHECK(text.GetEndPositionOfChar(7).GetException().Code() == ExceptionCode::IndexSizeError);
    CHECK(text.GetExtentOfChar(7).GetException().Code() == ExceptionCode::IndexSizeError);
    CHECK(text.GetRotationOfChar(7).GetException().Code() == ExceptionCode::IndexSizeError);
    CHECK(text.GetSubStringLength(7, 1).GetException().Code() == ExceptionCode::IndexSizeError);
    CHECK(text.SelectSubString(7, 1).GetException().Code() == ExceptionCode::IndexSizeError);
  }

  TEST_CASE("SVGTextContentElement: selectSubString", "[SVG][SVGTextContentElement]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=200 height=100>)html"
                             u8R"html(<text id=t x=10 y=20>abcd</text></svg></body>)html"};
    auto &text = TextById(*fixture.Document, u8"t");

    REQUIRE_FALSE(text.SelectSubString(1, 2).HasException());
    auto &selection = fixture.Document->Selection().Selection();
    CHECK(selection.IsRange());
    CHECK(selection.Start().DeprecatedEditingOffset() == 1);
    CHECK(selection.End().DeprecatedEditingOffset() == 3);
  }

  TEST_CASE("SVGTextContentElement: textLength and lengthAdjust", "[SVG][SVGTextContentElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=200 height=100>)html"
      u8R"html(<text id=a x=10 y=20>abc</text>)html"
      u8R"html(<text id=b x=10 y=40 textLength=100 lengthAdjust=spacingAndGlyphs>abc</text></svg></body>)html"};

    // Without textLength, the textLength property reads as the computed length; lengthAdjust defaults to
    // spacing.
    auto &a = TextById(*fixture.Document, u8"a");
    CHECK(a.TextLengthAnimated().BaseVal()->Value().Value(svg::LengthContext(&a))
          == Approx(a.GetComputedTextLength()));
    CHECK(a.LengthAdjust() == svg::LengthAdjust::Spacing);
    CHECK(a.DesiredTextLength() == 0);

    // With it, the glyphs are stretched to fill it, but the computed length is still the unstretched
    // advances'.
    auto &b = TextById(*fixture.Document, u8"b");
    CHECK(b.DesiredTextLength() == Approx(100));
    CHECK(b.LengthAdjust() == svg::LengthAdjust::SpacingAndGlyphs);
    CHECK(b.GetComputedTextLength() == Approx(a.GetComputedTextLength()));
  }

  TEST_CASE("SVGTextContentElement: textLength and lengthAdjust reflect their attributes",
            "[SVG][SVGTextContentElement][svg:__svg__SVGTextContentElement__textLength]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=200 height=100>)html"
      u8R"html(<text id=t x=10 y=20 textLength=0 lengthAdjust=spacingAndGlyphs>abc</text></svg></body>)html"};
    auto &text = TextById(*fixture.Document, u8"t");

    // A textLength of 0 is a length like any other, not the computed length the absent attribute reads as.
    CHECK(text.TextLengthAnimated().BaseVal()->Value().Value(svg::LengthContext(&text)) == 0);
    CHECK(text.DesiredTextLength() == 0);
    REQUIRE_FALSE(text.SetAttribute(u8"textLength", u8"50").HasException());
    CHECK(text.DesiredTextLength() == Approx(50));
    text.RemoveAttribute(u8"textLength");
    CHECK(text.DesiredTextLength() == 0);
    CHECK(text.TextLengthAnimated().BaseVal()->Value().Value(svg::LengthContext(&text))
          == Approx(text.GetComputedTextLength()));

    // An invalid or absent lengthAdjust is the initial value, spacing.
    REQUIRE_FALSE(text.SetAttribute(u8"lengthAdjust", u8"bogus").HasException());
    CHECK(text.LengthAdjust() == svg::LengthAdjust::Spacing);
    REQUIRE_FALSE(text.SetAttribute(u8"lengthAdjust", u8"spacingAndGlyphs").HasException());
    CHECK(text.LengthAdjust() == svg::LengthAdjust::SpacingAndGlyphs);
    text.RemoveAttribute(u8"lengthAdjust");
    CHECK(text.LengthAdjust() == svg::LengthAdjust::Spacing);
  }

  TEST_CASE("SVGTextContentElement: an element that isn't rendered has no characters",
            "[SVG][SVGTextContentElement][svg:__svg__SVGTextContentElement__getNumberOfChars]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body><svg><text id=t style="display: none">abc</text></svg></body>)html"};
    auto &text = TextById(*fixture.Document, u8"t");
    CHECK(text.GetNumberOfChars() == 0);
    CHECK(text.GetComputedTextLength() == 0);
    CHECK(text.GetStartPositionOfChar(0).GetException().Code() == ExceptionCode::IndexSizeError);
  }
}
