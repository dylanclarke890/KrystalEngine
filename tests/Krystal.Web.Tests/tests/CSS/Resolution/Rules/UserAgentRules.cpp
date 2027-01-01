#include "Krystal.Web/CSS/Resolution/Rules/UserAgentRules.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/Animations/KeyframesRule.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSComputedStyleDeclaration.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleProperties.hpp"
#include "Krystal.Web/CSS/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/UserAgentStyleSheets.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/XMLDocument.hpp"
#include "Krystal.Web/HTML/Window.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"

namespace krys::web::css::tests
{
  using css::tests::ToNarrow;

  namespace
  {
    /// @brief The number of top-level rules in a minified style sheet: blocks, and at-rule statements.
    KRYS_NODISCARD uint32 CountTopLevelRules(CSSOMStringView text)
    {
      uint32 count = 0;
      uint32 depth = 0;
      for (size_t i = 0; i < text.size(); ++i)
      {
        auto c = text[i];
        if (c == u8'"' || c == u8'\'')
        {
          i = text.find(c, i + 1);
          continue;
        }
        if (c == u8'{')
        {
          if (depth++ == 0)
          {
            ++count;
          }
        }
        else if (c == u8'}')
        {
          --depth;
        }
        else if (c == u8';' && depth == 0)
        {
          ++count;
        }
      }
      return count;
    }

    /// @brief Style rules in @p rules (recursively) with no declarations.
    void CollectEmptyStyleRules(const List<Ref<css::Rule>> &rules, List<std::string> &empty)
    {
      for (auto &rule : rules)
      {
        if (auto *styleRule = DynamicDowncast<css::StyleRule>(*rule))
        {
          if (!styleRule->Properties().size())
          {
            empty.push_back(ToNarrow(styleRule->GetSelectorList().SelectorsText()));
          }
        }
        if (auto *groupRule = DynamicDowncast<css::GroupRule>(*rule))
        {
          CollectEmptyStyleRules(groupRule->ChildRules(), empty);
        }
      }
    }

    /// @brief Checks that every rule of @p text survived parsing into @p sheet, and that only the rules in
    /// @p expectedEmpty lost all their declarations.
    void RequireFullyParsed(CSSOMStringView text, const css::StyleSheetContents *sheet,
                            const List<std::string> &expectedEmpty = {})
    {
      REQUIRE(sheet);
      REQUIRE(sheet->RuleCount() == CountTopLevelRules(text));
      List<std::string> empty;
      CollectEmptyStyleRules(sheet->ChildRules(), empty);
      REQUIRE(empty == expectedEmpty);
    }
  }

  TEST_CASE("UserAgentRules: the default style sheets", "[Style][UserAgentRules]")
  {
    auto &rules = UserAgentRules::Singleton();
    REQUIRE(rules.Version() >= 1u);

    SECTION("Every rule of the sheets parses")
    {
      // The HTML sheet is followed by the theme's.
      RequireFullyParsed(CSSOMString(css::HTMLUserAgentStyleSheet)
                           + CSSOMString(RenderTheme::Singleton().ExtraDefaultStyleSheet()),
                         rules.Sheet(UserAgentSheet::HTML));
      RequireFullyParsed(css::QuirksUserAgentStyleSheet, rules.Sheet(UserAgentSheet::Quirks));
      RequireFullyParsed(css::CounterStylesUserAgentStyleSheet, rules.Sheet(UserAgentSheet::CounterStyles));
    }

    SECTION("The rule sets hold the sheets' rules")
    {
      REQUIRE(rules.ScreenRules().RuleCount() > 100u);
      REQUIRE(rules.PrintRules().RuleCount() > 100u);
      REQUIRE(rules.QuirksRules().RuleCount() > 0u);
      REQUIRE(rules.ScreenRules().Rules(KeyedRuleBucket::TagNameLowercase, u8"div"));
      REQUIRE(rules.QuirksRules().Rules(KeyedRuleBucket::TagNameLowercase, u8"table"));
      // The user agent sheets don't use IDs.
      REQUIRE(rules.ScreenRules().Features().IdsInRules.empty());
    }

    SECTION("Rules under media queries that depend on the document are kept for it to evaluate")
    {
      REQUIRE(rules.DocumentMediaRules().RuleCount() > 0u);
      for (auto &rule : rules.DocumentMediaRules().ChildRules())
      {
        REQUIRE(rule->Type() == css::RuleType::Media);
      }
    }

    SECTION("The rules are shared")
    {
      REQUIRE(&UserAgentRules::Singleton() == &rules);
    }
  }

  TEST_CASE("UserAgentRules: hidden elements", "[Style][UserAgentRules][html:hidden-elements]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>.revert { display: revert; }</style>
      <p id=hidden hidden></p><p id=reverted class=revert hidden></p><p id=found hidden=UNTIL-FOUND></p>
      <embed id=embed hidden><input id=input type=HIDDEN style="display: block">)"};
    auto style = [&](DOMStringView id)
    {
      return fixture.Resolve(fixture.ById(id)).Style;
    };

    CHECK(style(u8"hidden")->Display() == computed::Display::None);
    // `revert` rolls back to the user agent's rules, which keep the element hidden.
    CHECK(style(u8"reverted")->Display() == computed::Display::None);

    auto found = style(u8"found");
    CHECK(found->Display() == computed::Display::Block);
    CHECK(ResolverFixture::Serialised(*found, found->ContentVisibility()) == "hidden");

    auto embed = style(u8"embed");
    CHECK(embed->Display() == computed::Display::Inline);
    CHECK(ResolverFixture::Serialised(*embed, embed->Width()) == "0px");
    CHECK(ResolverFixture::Serialised(*embed, embed->Height()) == "0px");

    // Hidden inputs stay hidden: the rule is important.
    CHECK(style(u8"input")->Display() == computed::Display::None);
  }

  TEST_CASE("UserAgentRules: sheets added for elements", "[Style][UserAgentRules]")
  {
    auto &rules = UserAgentRules::Singleton();
    auto document = CreateRef<HTMLDocument>();

    SECTION("SVG and MathML")
    {
      auto svg = document->CreateElementNS(infra::namespaces::SVG, u8"svg").ReleaseValue();
      rules.LoadSheetsFor(*svg);
      RequireFullyParsed(css::SVGUserAgentStyleSheet, rules.Sheet(UserAgentSheet::SVG));

      auto version = rules.Version();
      rules.LoadSheetsFor(*svg);
      REQUIRE(rules.Version() == version);

      auto math = document->CreateElementNS(infra::namespaces::MathML, u8"math").ReleaseValue();
      rules.LoadSheetsFor(*math);
      RequireFullyParsed(css::MathMLUserAgentStyleSheet, rules.Sheet(UserAgentSheet::MathML));
      RequireFullyParsed(css::MathMLCoreExtrasUserAgentStyleSheet,
                         rules.Sheet(UserAgentSheet::MathMLCoreExtras));
      RequireFullyParsed(css::MathMLFontSizeMathUserAgentStyleSheet,
                         rules.Sheet(UserAgentSheet::MathMLFontSizeMath));
    }

    SECTION("Form controls and popovers")
    {
      auto input = document->CreateElement(u8"input").ReleaseValue();
      rules.LoadSheetsFor(*input);
      RequireFullyParsed(css::HorizontalFormControlsUserAgentStyleSheet,
                         rules.Sheet(UserAgentSheet::FormControls));

      auto popover = document->CreateElement(u8"div").ReleaseValue();
      REQUIRE_FALSE(popover->SetAttribute(u8"popover", u8"").HasException());
      rules.LoadSheetsFor(*popover);
      RequireFullyParsed(css::PopoverUserAgentStyleSheet, rules.Sheet(UserAgentSheet::Popover));
    }
  }

  TEST_CASE("UserAgentRules: sheets added for elements keep a fixed order", "[Style][UserAgentRules]")
  {
    auto &rules = UserAgentRules::Singleton();
    auto document = CreateRef<HTMLDocument>();

    // Loaded the other way round from their order: the popover sheet comes after the form controls sheet.
    auto popover = document->CreateElement(u8"div").ReleaseValue();
    REQUIRE_FALSE(popover->SetAttribute(u8"popover", u8"").HasException());
    rules.LoadSheetsFor(*popover);
    rules.LoadSheetsFor(*document->CreateElement(u8"input").ReleaseValue());

    auto positions = [](const RuleSet::RuleEntryList *rules, const css::StyleSheetContents &sheet)
    {
      REQUIRE(rules);
      List<uint32> found;
      for (auto &ruleEntry : *rules)
      {
        for (auto &rule : sheet.ChildRules())
        {
          if (static_cast<const void *>(rule.get()) == static_cast<const void *>(&ruleEntry.StyleRule()))
          {
            found.push_back(ruleEntry.Position());
          }
        }
      }
      REQUIRE_FALSE(found.empty());
      return found;
    };
    auto &defaultStyle = rules.ScreenRules();
    auto html = positions(defaultStyle.Rules(KeyedRuleBucket::TagNameLowercase, u8"textarea"),
                          *rules.Sheet(UserAgentSheet::HTML));
    auto formControls = positions(defaultStyle.Rules(KeyedRuleBucket::TagNameLowercase, u8"textarea"),
                                  *rules.Sheet(UserAgentSheet::FormControls));
    auto popovers = positions(defaultStyle.Rules(KeyedRuleBucket::AttributeNameLowercase, u8"popover"),
                              *rules.Sheet(UserAgentSheet::Popover));
    CHECK(std::ranges::max(html) < std::ranges::min(formControls));
    CHECK(std::ranges::max(formControls) < std::ranges::min(popovers));
  }

  TEST_CASE("UserAgentRules: a form that's a child of a table part isn't rendered",
            "[Style][UserAgentRules][html:tables-2]")
  {
    ResolverFixture fixture(
      u8"<!DOCTYPE html><table><form id=a></form><tr><td><form id=b></form></td></tr></table>", WithView::No);
    auto &tableForm = fixture.ById(u8"a");
    REQUIRE(tableForm.ParentElement()->LocalName() == u8"table");
    CHECK(fixture.Resolve(tableForm).Style->Display() == css::computed::Display::None);
    CHECK(fixture.Resolve(fixture.ById(u8"b")).Style->Display() == css::computed::Display::Block);

    // Only in HTML documents: an XML document's tables can hold forms.
    auto document = CreateRef<XMLDocument>();
    auto table = document->CreateElementNS(infra::namespaces::HTML, u8"table").ReleaseValue();
    auto form = document->CreateElementNS(infra::namespaces::HTML, u8"form").ReleaseValue();
    REQUIRE_FALSE(document->AppendChild(*table).HasException());
    REQUIRE_FALSE(table->AppendChild(*form).HasException());
    auto &resolver = document->TreeScopeStyle().GetResolver();
    auto tableStyle = resolver.StyleForElement(*table, {document->InitialContainingBlockStyle()}).Style;
    auto formStyle =
      resolver
        .StyleForElement(*form, {.ParentStyle = tableStyle.get(), .DocumentElementStyle = tableStyle.get()})
        .Style;
    CHECK(formStyle->Display() == css::computed::Display::Block);
  }

  TEST_CASE("UserAgentRules: the quirks mode rules",
            "[Style][UserAgentRules][html:flow-content-3][html:lists][html:tables-2][html:form-controls]["
            "html:images-3]")
  {
    const utf8_string markup =
      u8"<body style='font: italic bold 20px/30px serif; white-space: pre; text-align: center; color: "
      u8"rgb(255, 0, 0)'>"
      u8"<form id=form></form><li id=orphan><ul id=nested><li id=inner></li></ul></li><ul><li "
      u8"id=listed></li></ul>"
      u8"<div style='color: rgb(0, 0, 255)'><table id=table></table></div><input id=text><input id=image "
      u8"type=IMAGE><textarea id=area></textarea>"
      u8"<img id=left align=LEFT><img id=right align=right>";
    ResolverFixture quirks {utf8_string(markup)};
    ResolverFixture standards(u8"<!DOCTYPE html>" + markup);
    REQUIRE(quirks.Document->InQuirksMode());
    REQUIRE_FALSE(standards.Document->InQuirksMode());
    auto computed = [](ResolverFixture &fixture, DOMStringView id, utf8_stringview property)
    {
      auto style = fixture.Document->Window()->GetComputedStyle(fixture.ById(id));
      return ToNarrow(style->GetPropertyValue(CSSOMString(property)));
    };

    CHECK(computed(quirks, u8"form", u8"margin-block-end") == "20px");
    CHECK(computed(standards, u8"form", u8"margin-block-end") == "0px");

    CHECK(computed(quirks, u8"orphan", u8"list-style-position") == "inside");
    CHECK(computed(quirks, u8"nested", u8"list-style-position") == "outside");
    CHECK(computed(quirks, u8"inner", u8"list-style-position") == "outside");
    CHECK(computed(quirks, u8"listed", u8"list-style-position") == "outside");
    CHECK(computed(standards, u8"orphan", u8"list-style-position") == "outside");

    for (utf8_stringview property : {u8"font-weight", u8"font-style", u8"font-size", u8"line-height",
                                     u8"white-space", u8"text-align", u8"color"})
    {
      CAPTURE(ToNarrow(property));
      CHECK(computed(quirks, u8"table", property) != computed(standards, u8"table", property));
    }
    CHECK(computed(quirks, u8"table", u8"font-size") == "16px");
    CHECK(computed(quirks, u8"table", u8"text-align") == "start");
    // Not in the specification: the table takes the body's colour.
    CHECK(computed(quirks, u8"table", u8"color") == "rgb(255, 0, 0)");

    CHECK(computed(quirks, u8"text", u8"box-sizing") == "border-box");
    CHECK(computed(quirks, u8"area", u8"box-sizing") == "border-box");
    CHECK(computed(quirks, u8"image", u8"box-sizing") == "content-box");
    CHECK(computed(standards, u8"text", u8"box-sizing") == "content-box");

    CHECK(computed(quirks, u8"left", u8"margin-right") == "3px");
    CHECK(computed(quirks, u8"right", u8"margin-left") == "3px");
    CHECK(computed(standards, u8"left", u8"margin-right") == "0px");
  }

  TEST_CASE("UserAgentRules: xml:space", "[Style][UserAgentRules]")
  {
    ResolverFixture fixture {
      u8"<!DOCTYPE html><div style='white-space: pre'><svg id=svg><text id=plain></text></svg></div>"
      u8"<svg><g xml:space=preserve><text id=inherited><tspan id=reset xml:space=default></tspan></text></g>"
      u8"<text id=text xml:space=preserve style='white-space: pre-line'><a id=link "
      u8"xml:space=preserve></a></text>"
      u8"<rect id=other xml:space=other /></svg><p id=html xml:space=preserve></p>"};
    auto whiteSpace = [&](DOMStringView id)
    {
      auto style = fixture.Document->Window()->GetComputedStyle(fixture.ById(id));
      return ToNarrow(style->GetPropertyValue(u8"white-space"));
    };

    // SVG text's white space is that of what it's in, unless xml:space says otherwise.
    CHECK(whiteSpace(u8"plain") == "pre");
    CHECK(whiteSpace(u8"inherited") == "preserve-spaces");
    CHECK(whiteSpace(u8"reset") == "normal");
    // The author's white-space overrides it.
    CHECK(whiteSpace(u8"text") == "pre-line");
    CHECK(whiteSpace(u8"link") == "preserve-spaces");
    CHECK(whiteSpace(u8"other") == "normal");
    // It's no attribute of HTML's.
    CHECK(whiteSpace(u8"html") == "normal");

    REQUIRE_FALSE(fixture.ById(u8"svg")
                    .SetAttributeNS(infra::namespaces::XML, u8"xml:space", u8"preserve")
                    .HasException());
    CHECK(whiteSpace(u8"plain") == "preserve-spaces nowrap");
  }
}
