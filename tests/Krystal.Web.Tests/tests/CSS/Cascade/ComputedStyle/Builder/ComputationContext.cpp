#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/ElementFunctions.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/HTML/Parser/DocumentParser.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;
  using web::tests::ById;

  namespace
  {
    KRYS_NODISCARD Ref<HTMLDocument> ParseDocument(utf8_string &&input) noexcept
    {
      auto document = CreateRef<HTMLDocument>();
      auto parser = CreateRef<html::DocumentParser>(*document);
      parser->InputStream().Append(krys::move(input), IsEOF::Yes);
      parser->PumpTokenizer();
      return document;
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "ComputationContext", "[Style][ComputationContext]")
  {
    SECTION("Styles, document and element")
    {
      CHECK(&Context->Style() == &Style);
      CHECK(&Context->ParentStyle() == &ParentStyle);
      CHECK_FALSE(Context->RootElementStyle());
      CHECK(&Context->GetDocument() == Document.get());
      CHECK_FALSE(Context->GetElement());
      CHECK(Context->ToLengthConversionData().Style() == &Style);
      CHECK(Context->ToLengthConversionData().ParentStyle() == &ParentStyle);
      CHECK(Context->TextZoomFactor() == 1.f);
    }

    SECTION("Without a current property")
    {
      // Only `ComputedStyleBuilder` sets the current property (see the builder tests for the current
      // property's origin and scope, and invalidity per property).
      CHECK(Context->CssPropertyId() == PropertyId::Invalid);
      CHECK_FALSE(Context->IsAuthorOrigin());

      CHECK_FALSE(Context->IsCurrentPropertyInvalidAtComputedValueTime());
      Context->SetCurrentPropertyInvalidAtComputedValueTime();
      CHECK(Context->IsCurrentPropertyInvalidAtComputedValueTime());
    }

    SECTION("Content attributes are registered for ::before and ::after")
    {
      Context->RegisterContentAttribute(u8"title");
      CHECK(Context->RegisteredContentAttributes().empty());

      Style.SetPseudoElementIdentifier(PseudoElementIdentifier {css::PseudoElementType::Before});
      Context->RegisterContentAttribute(u8"title");
      Style.SetPseudoElementIdentifier(PseudoElementIdentifier {css::PseudoElementType::Marker});
      Context->RegisterContentAttribute(u8"alt");
      Style.SetPseudoElementIdentifier(PseudoElementIdentifier {css::PseudoElementType::After});
      Context->RegisterContentAttribute(u8"lang");

      REQUIRE(Context->RegisteredContentAttributes().size() == 2);
      CHECK(Context->RegisteredContentAttributes()[0] == u8"title");
      CHECK(Context->RegisteredContentAttributes()[1] == u8"lang");
    }

    SECTION("Unit usage")
    {
      Context->SetUsesViewportUnits();
      Context->SetUsesContainerUnits();
      CHECK(Style.UsesViewportUnits());
      CHECK(Style.UsesContainerUnits());
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "ComputationContext: elements", "[Style][ComputationContext]")
  {
    auto document = ParseDocument(u8"<!DOCTYPE html><body><p id=a></p><p id=b></p>text<p id=c></p>"
                                  u8"<svg id=outer><svg id=inner></svg><circle id=circle /></svg></body>");

    SECTION("Sibling count and index")
    {
      Reset(&ById(*document, u8"b"));
      CHECK(css::specified::calc::EvaluateSiblingCount(&*Context) == 4);
      CHECK(css::specified::calc::EvaluateSiblingIndex(&*Context) == 2);
      CHECK(Style.UsesTreeCountingFunctions());

      Reset(&ById(*document, u8"a"));
      CHECK(css::specified::calc::EvaluateSiblingIndex(&*Context) == 1);
    }

    SECTION("The root element has no siblings to count")
    {
      Reset(document->DocumentElement().get());
      CHECK(css::specified::calc::EvaluateSiblingCount(&*Context) == 1);
      CHECK(css::specified::calc::EvaluateSiblingIndex(&*Context) == 1);
      CHECK_FALSE(Style.UsesTreeCountingFunctions());
    }

    SECTION("SVG zoom rules")
    {
      Reset(&ById(*document, u8"a"));
      CHECK_FALSE(Context->UseSVGZoomRules());
      CHECK_FALSE(Context->UseSVGZoomRulesForLength());

      Reset(&ById(*document, u8"circle"));
      CHECK(Context->UseSVGZoomRules());
      CHECK(Context->UseSVGZoomRulesForLength());

      // An `<svg>` with a parent is laid out like CSS boxes.
      Reset(&ById(*document, u8"inner"));
      CHECK(Context->UseSVGZoomRules());
      CHECK_FALSE(Context->UseSVGZoomRulesForLength());
    }
  }

  TEST_CASE("ComputedStyle: writing mode", "[Style][ComputedStyle]")
  {
    ComputedStyle style {ComputedStyle::Create()};
    CHECK(style.GetWritingMode().IsHorizontal());
    CHECK(style.GetWritingMode().IsBidiLTR());

    CHECK(style.SetWritingMode(StyleWritingMode::VerticalRl));
    CHECK_FALSE(style.SetWritingMode(StyleWritingMode::VerticalRl));
    CHECK(style.SetTextOrientation(TextOrientation::Upright));
    CHECK(style.SetDirection(text::TextDirection::RTL));

    auto mode = style.GetWritingMode();
    CHECK(mode.ComputedWritingMode() == StyleWritingMode::VerticalRl);
    CHECK(mode.ComputedTextOrientation() == TextOrientation::Upright);
    CHECK(mode.ComputedTextDirection() == text::TextDirection::RTL);

    // Changing the orientation keeps the writing mode.
    CHECK(style.SetTextOrientation(TextOrientation::Sideways));
    CHECK(style.GetWritingMode().ComputedWritingMode() == StyleWritingMode::VerticalRl);
    CHECK(style.GetWritingMode().ComputedTextOrientation() == TextOrientation::Sideways);
  }
}
