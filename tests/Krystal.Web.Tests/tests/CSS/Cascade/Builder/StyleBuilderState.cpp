#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderState.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderStateInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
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

  TEST_CASE_METHOD(BuilderFixture, "StyleBuilderState", "[Style][StyleBuilderState]")
  {
    SECTION("Styles, document and element")
    {
      CHECK(&State->Style() == &Style);
      CHECK(&State->ParentStyle() == &ParentStyle);
      CHECK_FALSE(State->RootElementStyle());
      CHECK(&State->GetDocument() == Document.get());
      CHECK_FALSE(State->GetElement());
      CHECK(State->CssToLengthConversionData().Style() == &Style);
      CHECK(State->CssToLengthConversionData().ParentStyle() == &ParentStyle);
      CHECK(State->TextZoomFactor() == 1.f);
    }

    SECTION("Without a current property")
    {
      // Only `StyleBuilder` sets the current property (see the builder tests for the current property's
      // origin and scope, and invalidity per property).
      CHECK(State->CssPropertyId() == PropertyId::Invalid);
      CHECK_FALSE(State->IsAuthorOrigin());

      CHECK_FALSE(State->IsCurrentPropertyInvalidAtComputedValueTime());
      State->SetCurrentPropertyInvalidAtComputedValueTime();
      CHECK(State->IsCurrentPropertyInvalidAtComputedValueTime());
    }

    SECTION("Content attributes are registered for ::before and ::after")
    {
      State->RegisterContentAttribute(u8"title");
      CHECK(State->RegisteredContentAttributes().empty());

      Style.SetPseudoElementIdentifier(PseudoElementIdentifier {css::PseudoElementType::Before});
      State->RegisterContentAttribute(u8"title");
      Style.SetPseudoElementIdentifier(PseudoElementIdentifier {css::PseudoElementType::Marker});
      State->RegisterContentAttribute(u8"alt");
      Style.SetPseudoElementIdentifier(PseudoElementIdentifier {css::PseudoElementType::After});
      State->RegisterContentAttribute(u8"lang");

      REQUIRE(State->RegisteredContentAttributes().size() == 2);
      CHECK(State->RegisteredContentAttributes()[0] == u8"title");
      CHECK(State->RegisteredContentAttributes()[1] == u8"lang");
    }

    SECTION("Unit usage")
    {
      State->SetUsesViewportUnits();
      State->SetUsesContainerUnits();
      CHECK(Style.UsesViewportUnits());
      CHECK(Style.UsesContainerUnits());
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "StyleBuilderState: elements", "[Style][StyleBuilderState]")
  {
    auto document = ParseDocument(u8"<!DOCTYPE html><body><p id=a></p><p id=b></p>text<p id=c></p>"
                                  u8"<svg id=outer><svg id=inner></svg><circle id=circle /></svg></body>");

    SECTION("Sibling count and index")
    {
      Reset(&ById(*document, u8"b"));
      CHECK(State->SiblingCount() == 4);
      CHECK(State->SiblingIndex() == 2);
      CHECK(Style.UsesTreeCountingFunctions());

      Reset(&ById(*document, u8"a"));
      CHECK(State->SiblingIndex() == 1);
    }

    SECTION("The root element has no siblings to count")
    {
      Reset(document->DocumentElement().get());
      CHECK(State->SiblingCount() == 1);
      CHECK(State->SiblingIndex() == 1);
      CHECK_FALSE(Style.UsesTreeCountingFunctions());
    }

    SECTION("SVG zoom rules")
    {
      Reset(&ById(*document, u8"a"));
      CHECK_FALSE(State->UseSVGZoomRules());
      CHECK_FALSE(State->UseSVGZoomRulesForLength());

      Reset(&ById(*document, u8"circle"));
      CHECK(State->UseSVGZoomRules());
      CHECK(State->UseSVGZoomRulesForLength());

      // An `<svg>` with a parent is laid out like CSS boxes.
      Reset(&ById(*document, u8"inner"));
      CHECK(State->UseSVGZoomRules());
      CHECK_FALSE(State->UseSVGZoomRulesForLength());
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "StyleBuilderState: font description", "[Style][StyleBuilderState]")
  {
    CHECK_FALSE(State->FontDirty());
    CHECK(State->GetFontDescription().ComputedSize == 16);
    CHECK(State->ParentFontDescription().ComputedSize == 16);

    SECTION("Setting a value that's already set leaves the font clean")
    {
      State->SetFontDescriptionKeywordSizeFromIdentifier(css::KeywordId::Medium);
      State->SetFontDescriptionIsAbsoluteSize(false);
      State->SetFontDescriptionFontSize(css::computed::FontSize {16});
      CHECK_FALSE(State->FontDirty());
    }

    SECTION("The font size sets the specified and computed sizes")
    {
      State->SetFontDescriptionFontSize(css::computed::FontSize {20});
      CHECK(State->FontDirty());
      CHECK(Style.GetFontDescription().SpecifiedSize == 20);
      CHECK(Style.GetFontDescription().ComputedSize == 20);
    }

    SECTION("The computed size follows the zoom")
    {
      State->SetUsedZoom(2);
      CHECK(State->FontDirty());
      State->SetFontDescriptionFontSize(css::computed::FontSize {10});
      CHECK(Style.GetFontDescription().SpecifiedSize == 10);
      CHECK(Style.GetFontDescription().ComputedSize == 20);
      CHECK(Style.GetFontDescription().UsedZoomFactor == 2);

      FontCascadeDescription description;
      State->SetFontSize(description, css::computed::FontSize {5});
      CHECK(description.SpecifiedSize == 5);
      CHECK(description.ComputedSize == 10);
    }

    SECTION("Keyword sizes")
    {
      State->SetFontDescriptionKeywordSizeFromIdentifier(css::KeywordId::Large);
      CHECK(State->FontDirty());
      CHECK(Style.GetFontDescription().KeywordSizeAsIdentifier() == css::KeywordId::Large);
    }

    SECTION("Variant groups set each of their parts")
    {
      State->SetFontDescriptionVariantLigatures(
        css::computed::FontVariantLigatures {FontVariantLigaturesValues {
          .Common = web::FontVariantLigatures::No, .Contextual = web::FontVariantLigatures::Yes}});
      CHECK(State->FontDirty());
      CHECK(Style.GetFontDescription().Variants.CommonLigatures == web::FontVariantLigatures::No);
      CHECK(Style.GetFontDescription().Variants.DiscretionaryLigatures == web::FontVariantLigatures::Normal);
      CHECK(Style.GetFontDescription().Variants.ContextualAlternates == web::FontVariantLigatures::Yes);
    }

    SECTION("The writing mode dirties the font")
    {
      State->SetWritingMode(StyleWritingMode::VerticalRl);
      CHECK(State->FontDirty());
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "StyleBuilderState: native appearance", "[Style][StyleBuilderState]")
  {
    auto document = ParseDocument(u8"<!DOCTYPE html><body><button id=button></button><p id=p></p></body>");

    Reset(&ById(*document, u8"p"));
    State->DisableNativeAppearanceIfNeeded(PropertyId::BackgroundColor, PropertyCascade::Origin::Author);
    CHECK_FALSE(Style.NativeAppearanceDisabled());

    Reset(&ById(*document, u8"button"));
    State->DisableNativeAppearanceIfNeeded(PropertyId::BackgroundColor, PropertyCascade::Origin::UserAgent);
    CHECK_FALSE(Style.NativeAppearanceDisabled());
    State->DisableNativeAppearanceIfNeeded(PropertyId::Color, PropertyCascade::Origin::Author);
    CHECK_FALSE(Style.NativeAppearanceDisabled());
    State->DisableNativeAppearanceIfNeeded(PropertyId::BackgroundColor, PropertyCascade::Origin::Author);
    CHECK(Style.NativeAppearanceDisabled());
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
