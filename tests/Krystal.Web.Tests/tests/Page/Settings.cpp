#include "Krystal.Web/Page/Settings.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ResolverTestUtils.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/Css/Modules/Selectors/SelectorParserContext.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Dom/Nodes/DOMImplementation.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include <algorithm>

namespace krys::web::tests
{
  using style::tests::ResolverFixture;

  TEST_CASE_METHOD(css::tests::ValueFixture, "Settings: defaults and documents", "[Page][Settings]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><p id=p>x</p>)"};
    auto &document = *fixture.Document;

    SECTION("Documents share the default settings")
    {
      CHECK(&document.GetSettings() == &Settings::Default());
      auto &settings = Settings::Default();
      CHECK_FALSE(settings.CSSColorLayersEnabled);
      CHECK_FALSE(settings.SpringTimingFunctionEnabled);
      CHECK(settings.Values.DefaultFontSize == 16);
      CHECK(settings.Values.DefaultFixedFontSize == 13);
    }

    SECTION("Parser contexts take the document's settings")
    {
      auto settings = Settings::Create();
      settings->SpringTimingFunctionEnabled = true;
      settings->CSSColorLayersEnabled = true;
      settings->ThumbAndTrackPseudoElementsEnabled = true;
      document.SetSettings(Ref<Settings>(settings));

      auto &context = document.CssParserContext();
      CHECK(context.springTimingFunctionEnabled);
      CHECK(context.colorLayersEnabled);
      CHECK(context.thumbAndTrackPseudoElementsEnabled);
      CHECK(css::SelectorParserContext(document).thumbAndTrackPseudoElementsEnabled);

      document.SetSettings(Settings::Create());
      CHECK_FALSE(document.CssParserContext().springTimingFunctionEnabled);
    }

    SECTION("Style resolution reads the settings values")
    {
      document.UpdateStyleIfNeeded();
      auto fontSize = [&]
      {
        auto *style = fixture.ById(u8"p").GetRenderStyle();
        REQUIRE(style);
        return style->ComputedFontSize();
      };
      CHECK(fontSize() == 16.f);

      auto settings = Settings::Create();
      settings->Values.DefaultFontSize = 20;
      document.SetSettings(krys::move(settings));
      CHECK(document.HasPendingFullStyleRebuild());
      document.UpdateStyleIfNeeded();
      CHECK(fontSize() == 20.f);
    }

    SECTION("Documents a document creates share its settings")
    {
      auto settings = Settings::Create();
      document.SetSettings(Ref<Settings>(settings));

      auto created = document.Implementation().CreateHTMLDocument(null);
      REQUIRE_FALSE(created.HasException());
      auto createdDocument = created.ReleaseValue();
      CHECK(&createdDocument->GetSettings() == settings.get());
      CHECK(createdDocument->Body());

      auto clone = document.CloneNode();
      REQUIRE_FALSE(clone.HasException());
      CHECK(&Downcast<Document>(*clone.ReleaseValue()).GetSettings() == settings.get());
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Settings: standard features are always on", "[Page][Settings]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      @position-try --a { top: 0 }
      #p { display: grid-lanes; width: calc(random(1px, 1px)); color: contrast-color(black);
           text-box: trim-both cap alphabetic; overflow-anchor: none }
      ::target-text { color: red }
      :popover-open { color: red }
    </style><p id=p>x</p>)"};
    auto &document = *fixture.Document;
    auto &contents = document.StyleScope().ActiveStyleSheets().front()->Contents();
    // Every rule parsed.
    CHECK(contents.RuleCount() == 4);

    document.UpdateStyleIfNeeded();
    auto *style = fixture.ById(u8"p").GetRenderStyle();
    REQUIRE(style);
    CHECK(style->Display() == css::computed::Display::GridLanes);
    CHECK(ResolverFixture::Serialised(*style, style->Width()) == "1px");
    CHECK(style->Color() == Colour::white);
  }
}
