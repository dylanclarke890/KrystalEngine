#include "Krystal.Web/CSS/Cascade/MatchedDeclarationsCollector.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/StyleTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web/CSS/Animations/KeyframeRule.hpp"
#include "Krystal.Web/CSS/Cascade/DeclarationOrigin.hpp"
#include "Krystal.Web/CSS/Cascade/MatchResult.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/CSS/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/SelectorMatchingState.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/TreeScopeRuleSets.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Syntax/Parser.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/StyledElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLStyleElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/HTML/Parser/DocumentParser.hpp"
#include <string>
#include <vector>

namespace krys::web::css::tests
{
  using css::tests::ToNarrow;
  using web::tests::ById;
  using web::tests::CreateElement;
  using web::tests::RunTasks;

  namespace
  {
    KRYS_NODISCARD Ref<ShadowRoot> AttachShadow(web::Element &host, DOMString &&styleText,
                                                dom::ShadowRootMode mode = dom::ShadowRootMode::Open)
    {
      auto shadow = host.AttachShadow({.Mode = mode}).ReleaseValue();
      REQUIRE_FALSE(
        shadow->AppendChild(*CreateStyle(host.NodeDocument(), krys::move(styleText))).HasException());
      shadow->TreeScopeStyle().FlushPendingUpdate();
      return shadow;
    }

    KRYS_NODISCARD TreeScopeRuleSets &RuleSetsFor(web::Element &element)
    {
      return TreeScopeStyle::ForNode(element).GetResolver().RuleSets();
    }

    KRYS_NODISCARD Ref<MatchResult> MatchAll(web::Element &element,
                                             const Maybe<PseudoElementRequest> &request = {})
    {
      MatchedDeclarationsCollector collector(element, RuleSetsFor(element), nullptr);
      collector.SetPseudoElementRequest(request);
      collector.MatchAllRules(true, false);
      return collector.ReleaseMatchResult();
    }

    /// @brief The value of `--n` in each declaration block that sets it, in order.
    KRYS_NODISCARD std::vector<std::string> MatchedNames(const List<MatchedProperties> &declarations)
    {
      std::vector<std::string> names;
      for (auto &matchedProperties : declarations)
      {
        auto value = matchedProperties.Properties->GetCustomPropertyValue(u8"--n");
        if (!value.empty())
        {
          names.push_back(ToNarrow(value));
        }
      }
      return names;
    }

    KRYS_NODISCARD const MatchedProperties *Find(const List<MatchedProperties> &declarations,
                                                 utf8_stringview name)
    {
      for (auto &matchedProperties : declarations)
      {
        if (matchedProperties.Properties->GetCustomPropertyValue(u8"--n") == name)
        {
          return &matchedProperties;
        }
      }
      return nullptr;
    }

    using Strings = std::vector<std::string>;
  }

  TEST_CASE("MatchedDeclarationsCollector: declarations in cascade order",
            "[Style][MatchedDeclarationsCollector][css-cascade-5:cascade-sort]")
  {
    RunTasks();
    auto document = ParseWithStyleSheets(u8R"(<!DOCTYPE html><style>
      #b { --n: id; }
      .a { --n: class; }
      p { --n: tag; }
      * { --n: universal; }
      [data-x] { --n: attribute; }
      p.a { --n: tag-class-1; }
      p.a { --n: tag-class-2; }
      div { --n: other; }
      .a { }
    </style><p id=b class=a data-x></p>)");
    auto &p = ById(*document, u8"b");

    auto result = MatchAll(p);
    // Lower specificity first; equal specificity in document order.
    REQUIRE(MatchedNames(result->AuthorDeclarations)
            == Strings {"universal", "tag", "class", "attribute", "tag-class-1", "tag-class-2", "id"});
    // The user agent sheet styles p.
    REQUIRE_FALSE(result->UserAgentDeclarations.empty());
    REQUIRE(result->UserDeclarations.empty());
    REQUIRE_FALSE(result->IsForLink);
    REQUIRE_FALSE(result->IsCompletelyNonCacheable);

    for (auto &matchedProperties : result->AuthorDeclarations)
    {
      REQUIRE(matchedProperties.TreeContext == TreeContext::Element);
      REQUIRE(matchedProperties.CascadeLayerPriority == RuleSet::CascadeLayerPriorityForUnlayered);
      REQUIRE(matchedProperties.FromStyleAttribute == FromStyleAttribute::No);
      REQUIRE(matchedProperties.IsCacheable == IsCacheable::Yes);
      REQUIRE(matchedProperties.AllowlistType == PropertyAllowlist::None);
    }

    SECTION("Empty rules are skipped")
    {
      MatchedDeclarationsCollector collector(p, RuleSetsFor(p), nullptr,
                                             css::SelectorChecker::Mode::CollectingRules);
      collector.MatchAuthorRules();
      REQUIRE(collector.MatchedRuleList().size() == 7u);
    }

    SECTION("Author rules only")
    {
      MatchedDeclarationsCollector collector(p, RuleSetsFor(p), nullptr);
      REQUIRE(collector.MatchesAnyAuthorRules());
      collector.MatchAuthorRules();
      REQUIRE(collector.GetMatchResult().UserAgentDeclarations.empty());
      REQUIRE(MatchedNames(collector.GetMatchResult().AuthorDeclarations).size() == 7u);

      auto div = CreateElement(*document, u8"div");
      REQUIRE_FALSE(document->Body()->AppendChild(*div).HasException());
      MatchedDeclarationsCollector divCollector(*div, RuleSetsFor(*div), nullptr);
      REQUIRE(divCollector.MatchesAnyAuthorRules());

      auto span = CreateElement(*document, u8"span");
      REQUIRE_FALSE(document->Body()->AppendChild(*span).HasException());
      // The universal rule matches every element.
      MatchedDeclarationsCollector spanCollector(*span, RuleSetsFor(*span), nullptr);
      spanCollector.MatchAuthorRules();
      REQUIRE(MatchedNames(spanCollector.GetMatchResult().AuthorDeclarations) == Strings {"universal"});
    }

    SECTION("Without author and user styles only the user agent rules match")
    {
      MatchedDeclarationsCollector collector(p, RuleSetsFor(p), nullptr);
      collector.MatchAllRules(false, false);
      REQUIRE(collector.GetMatchResult().AuthorDeclarations.empty());
      REQUIRE_FALSE(collector.GetMatchResult().UserAgentDeclarations.empty());
    }

    SECTION("A rule set of its own")
    {
      auto &ruleSets = RuleSetsFor(p).AuthorRules();
      MatchedDeclarationsCollector collector(p, ruleSets, nullptr);
      collector.MatchAuthorRules();
      REQUIRE(MatchedNames(collector.GetMatchResult().AuthorDeclarations).size() == 7u);
    }
  }

  TEST_CASE("MatchedDeclarationsCollector: cascade layers and inline style",
            "[Style][MatchedDeclarationsCollector][css-cascade-5:cascade-sort]")
  {
    RunTasks();
    auto document = ParseWithStyleSheets(u8R"(<!DOCTYPE html><style>
      @layer one, two;
      #p { --n: unlayered; }
      @layer two { #p#p { --n: two; } }
      @layer one { #p#p#p { --n: one; } }
    </style><p id=p style="--n: inline"></p>)");
    auto &p = ById(*document, u8"p");

    auto result = MatchAll(p);
    // Layer order beats specificity; unlayered rules come after the layers and inline style after every rule.
    REQUIRE(MatchedNames(result->AuthorDeclarations) == Strings {"one", "two", "unlayered", "inline"});

    auto *one = Find(result->AuthorDeclarations, u8"one");
    auto *two = Find(result->AuthorDeclarations, u8"two");
    REQUIRE(one->CascadeLayerPriority < two->CascadeLayerPriority);
    REQUIRE(two->CascadeLayerPriority < RuleSet::CascadeLayerPriorityForUnlayered);

    auto *inlineStyle = Find(result->AuthorDeclarations, u8"inline");
    REQUIRE(inlineStyle->FromStyleAttribute == FromStyleAttribute::Yes);
    REQUIRE(inlineStyle->CascadeLayerPriority == RuleSet::CascadeLayerPriorityForUnlayered);
    REQUIRE(inlineStyle->Properties.get() == Downcast<StyledElement>(p).InlineStyle());
    // Inline style parsed from the attribute is immutable, so it can be cached.
    REQUIRE(inlineStyle->IsCacheable == IsCacheable::Yes);
    REQUIRE_FALSE(result->IsCompletelyNonCacheable);

    SECTION("Mutable inline style can't be cached")
    {
      REQUIRE(Downcast<StyledElement>(p).SetInlineStyleProperty(css::PropertyId::Color, css::KeywordId::Red));
      auto mutableResult = MatchAll(p);
      REQUIRE(Find(mutableResult->AuthorDeclarations, u8"inline")->IsCacheable == IsCacheable::No);
      REQUIRE(mutableResult->IsCompletelyNonCacheable);
      REQUIRE(mutableResult->NonCacheablePropertyIds.empty());
    }
  }

  TEST_CASE("MatchedDeclarationsCollector: user agent rules",
            "[Style][MatchedDeclarationsCollector][css-cascade-5:cascading-origins]")
  {
    RunTasks();

    SECTION("Quirks mode adds the quirks sheet")
    {
      auto standards = ParseWithStyleSheets(u8"<!DOCTYPE html><table id=t></table>");
      auto quirks = ParseWithStyleSheets(u8"<table id=t></table>");
      REQUIRE(quirks->InQuirksMode());
      auto standardsResult = MatchAll(ById(*standards, u8"t"));
      auto quirksResult = MatchAll(ById(*quirks, u8"t"));
      REQUIRE(quirksResult->UserAgentDeclarations.size() > standardsResult->UserAgentDeclarations.size());
    }

    SECTION("The user agent's rule sets are sorted together, by specificity first")
    {
      auto quirks = ParseWithStyleSheets(u8"<table><form id=f></form></table>");
      REQUIRE(quirks->InQuirksMode());
      auto &form = ById(*quirks, u8"f");
      MatchedDeclarationsCollector collector(form, RuleSetsFor(form), nullptr,
                                             css::SelectorChecker::Mode::CollectingRules);
      collector.MatchUserAgentRules();
      Strings selectors;
      for (auto &rule : collector.MatchedRuleList())
      {
        selectors.push_back(ToNarrow(rule->GetSelectorList().SelectorsText()));
      }
      // The quirks sheet's `form` comes after the default sheet's, but before the default sheet's more
      // specific rule.
      REQUIRE(selectors.size() == 3uz);
      CHECK(selectors[0] == "form");
      CHECK(selectors[1] == "form");
      CHECK(selectors[2].find("> form") != std::string::npos);
    }

    SECTION("Links")
    {
      auto document = ParseWithStyleSheets(u8"<!DOCTYPE html><style>:link { --n: link; } :visited { --n: "
                                           u8"visited; }</style><a id=a href=x></a><a id=b></a>");
      auto link = MatchAll(ById(*document, u8"a"));
      REQUIRE(link->IsForLink);
      // Links aren't visited: `:visited` is in the link bucket, but doesn't match from it.
      REQUIRE(MatchedNames(link->AuthorDeclarations) == Strings {"link"});

      auto anchor = MatchAll(ById(*document, u8"b"));
      REQUIRE_FALSE(anchor->IsForLink);
      REQUIRE(MatchedNames(anchor->AuthorDeclarations).empty());
    }

    SECTION("dir adds no author declarations")
    {
      auto document = ParseWithStyleSheets(
        u8"<!DOCTYPE html><style>p { --n: p; }</style><p id=auto dir=auto></p><p id=ltr dir=ltr></p>");
      for (auto id : {u8"auto", u8"ltr"})
      {
        auto result = MatchAll(ById(*document, id));
        REQUIRE(result->AuthorDeclarations.size() == 1u);
        REQUIRE(MatchedNames(result->AuthorDeclarations) == Strings {"p"});
      }
    }
  }

  TEST_CASE("MatchedDeclarationsCollector: shadow trees",
            "[Style][MatchedDeclarationsCollector][css-cascade-5:cascade-sort]")
  {
    RunTasks();
    auto document = ParseWithStyleSheets(u8R"(<!DOCTYPE html><style>
      #host { --n: document; }
      #host::part(inner) { --n: part; }
      #slotted { --n: light; }
    </style><div id=host style="--n: inline"><span id=slotted></span></div>)");
    auto &host = ById(*document, u8"host");
    auto mode = GENERATE(dom::ShadowRootMode::Open, dom::ShadowRootMode::Closed);
    auto shadow = AttachShadow(host, u8R"(
      :host { --n: host; }
      ::slotted(span) { --n: slotted; }
      span { --n: shadow; }
    )",
                               mode);
    REQUIRE(shadow->Mode() == mode);
    // Closed shadow roots are hidden from the web-exposed getter but still style their host.
    REQUIRE(static_cast<bool>(host.ShadowRoot()) == (mode == dom::ShadowRootMode::Open));
    auto slot = CreateElement(*document, u8"slot");
    auto inner = CreateElement(*document, u8"span");
    REQUIRE_FALSE(inner->SetAttribute(u8"part", u8"inner").HasException());
    REQUIRE_FALSE(shadow->AppendChild(*slot).HasException());
    REQUIRE_FALSE(shadow->AppendChild(*inner).HasException());

    SECTION(":host rules")
    {
      auto result = MatchAll(host);
      // Rules from the host's shadow tree come before the host's own scope; inline style after both.
      REQUIRE(MatchedNames(result->AuthorDeclarations) == Strings {"host", "document", "inline"});
      REQUIRE(Find(result->AuthorDeclarations, u8"host")->TreeContext == TreeContext::Shadow);
    }

    SECTION("::slotted() rules")
    {
      auto result = MatchAll(ById(*document, u8"slotted"));
      REQUIRE(MatchedNames(result->AuthorDeclarations) == Strings {"slotted", "light"});
      REQUIRE(Find(result->AuthorDeclarations, u8"slotted")->TreeContext == TreeContext::FirstSlot);
    }

    SECTION("::part() rules")
    {
      auto result = MatchAll(*inner);
      // Rules from the host's scope override the shadow tree's own.
      REQUIRE(MatchedNames(result->AuthorDeclarations) == Strings {"shadow", "part"});
      REQUIRE(Find(result->AuthorDeclarations, u8"part")->TreeContext == TreeContext::ContainingHost);
      REQUIRE(Find(result->AuthorDeclarations, u8"shadow")->TreeContext == TreeContext::Element);
    }
  }

  TEST_CASE("MatchedDeclarationsCollector: parts exported with exportparts",
            "[Style][MatchedDeclarationsCollector]")
  {
    RunTasks();
    auto document = ParseWithStyleSheets(u8R"(<!DOCTYPE html><style>
      #outer::part(exported) { --n: exported; }
      #outer::part(inner) { --n: unexported; }
    </style><div id=outer></div>)");
    auto &outer = ById(*document, u8"outer");
    auto outerShadow = AttachShadow(outer, u8"#mid::part(inner) { --n: mid; }");
    auto mid = CreateElement(*document, u8"div");
    REQUIRE_FALSE(mid->SetAttribute(u8"id", u8"mid").HasException());
    REQUIRE_FALSE(mid->SetAttribute(u8"exportparts", u8"inner : exported, other").HasException());
    REQUIRE_FALSE(outerShadow->AppendChild(*mid).HasException());
    auto midShadow = AttachShadow(*mid, u8"");
    auto inner = CreateElement(*document, u8"span");
    REQUIRE_FALSE(inner->SetAttribute(u8"part", u8"inner").HasException());
    REQUIRE_FALSE(midShadow->AppendChild(*inner).HasException());

    auto names = [&]
    {
      return MatchedNames(MatchAll(*inner)->AuthorDeclarations);
    };

    // The mid host's scope sees the part by its own name, and the outer one by the name it's exported as.
    CHECK(names() == Strings {"mid", "exported"});

    SECTION("The mappings follow the attribute")
    {
      REQUIRE_FALSE(mid->SetAttribute(u8"exportparts", u8"inner").HasException());
      CHECK(names() == Strings {"mid", "unexported"});
      mid->RemoveAttribute(u8"exportparts");
      CHECK(names() == Strings {"mid"});
    }

    SECTION("Mappings are parsed as names, optionally exported under another name")
    {
      REQUIRE_FALSE(mid->SetAttribute(u8"exportparts", u8" a , b:c, b : d, bad:, :bad, e f,").HasException());
      const auto &mappings = midShadow->GetPartMappings();
      REQUIRE(mappings.size() == 2uz);
      CHECK(mappings.at(u8"a") == SmallList<DOMStringAtom, 1> {DOMStringAtom(u8"a")});
      CHECK(mappings.at(u8"b") == SmallList<DOMStringAtom, 1> {DOMStringAtom(u8"c"), u8"d"});
    }
  }

  TEST_CASE("MatchedDeclarationsCollector: @scope", "[Style][MatchedDeclarationsCollector]")
  {
    RunTasks();
    auto document = ParseWithStyleSheets(u8R"(<!DOCTYPE html><style>
      @scope (.outer) { p { --n: outer; } }
      @scope (.inner) { p { --n: inner; } }
      @scope (.s) to (.e) { p { --n: donut; } }
      @scope (.inner) { :scope { --n: root; } }
    </style>
    <div class="inner" id=i1><div class="outer"><p id=a></p></div></div>
    <div class="outer"><div class="inner" id=i2><p id=b></p></div></div>
    <div class="s"><p id=c></p><div class="e"><p id=d></p></div></div>
    <div><style>@scope { p { --n: implicit; } }</style><p id=e></p></div>
    <p id=f></p>)");

    // With equal specificity, the rule with the nearer scoping root wins.
    REQUIRE(MatchedNames(MatchAll(ById(*document, u8"a"))->AuthorDeclarations) == Strings {"inner", "outer"});
    REQUIRE(MatchedNames(MatchAll(ById(*document, u8"b"))->AuthorDeclarations) == Strings {"outer", "inner"});

    // Scoping limits.
    REQUIRE(MatchedNames(MatchAll(ById(*document, u8"c"))->AuthorDeclarations) == Strings {"donut"});
    REQUIRE(MatchedNames(MatchAll(ById(*document, u8"d"))->AuthorDeclarations).empty());

    // The implicit scoping root is the parent of the sheet's owner node.
    REQUIRE(MatchedNames(MatchAll(ById(*document, u8"e"))->AuthorDeclarations) == Strings {"implicit"});
    REQUIRE(MatchedNames(MatchAll(ById(*document, u8"f"))->AuthorDeclarations).empty());

    // :scope matches the scoping root.
    REQUIRE(MatchedNames(MatchAll(ById(*document, u8"i1"))->AuthorDeclarations) == Strings {"root"});

    SECTION("An ancestor matching several <scope-start> selectors is one scoping root")
    {
      auto both = ParseWithStyleSheets(
        u8"<!DOCTYPE html><style>@scope (.a, div) { p { --n: x; } }</style><div class=a><p id=p></p></div>");
      auto &p = ById(*both, u8"p");
      MatchedDeclarationsCollector collector(p, RuleSetsFor(p), nullptr,
                                             css::SelectorChecker::Mode::CollectingRules);
      collector.MatchAuthorRules();
      REQUIRE(collector.MatchedRuleList().size() == 1uz);
    }

    SECTION("Rules of one sheet share its implicit scoping root, and nest scopes in it")
    {
      auto nested = ParseWithStyleSheets(
        u8"<!DOCTYPE html><div><style>@scope { p { --n: one; } } @scope { @scope (.y) { p { --n: two; } } }"
        u8"</style><div class=y><p id=p></p></div></div><div class=y><p id=q></p></div>");
      // The nearer root wins: `.y` is one up, the style's parent two.
      REQUIRE(MatchedNames(MatchAll(ById(*nested, u8"p"))->AuthorDeclarations) == Strings {"one", "two"});
      // `.y` outside the implicit scope isn't a root.
      REQUIRE(MatchedNames(MatchAll(ById(*nested, u8"q"))->AuthorDeclarations).empty());
    }

    SECTION("A sheet with no parent element scopes to its tree: the shadow host, or the document")
    {
      auto host = CreateElement(*document, u8"div");
      REQUIRE_FALSE(document->Body()->AppendChild(*host).HasException());
      auto shadow = AttachShadow(*host, u8"@scope { p { --n: shadow; } :scope { --n: host; } }");
      auto inner = CreateElement(*document, u8"p");
      REQUIRE_FALSE(shadow->AppendChild(*inner).HasException());
      REQUIRE(MatchedNames(MatchAll(*inner)->AuthorDeclarations) == Strings {"shadow"});
      REQUIRE(MatchedNames(MatchAll(*host)->AuthorDeclarations) == Strings {"host"});

      // A constructed sheet adopted by the document scopes the whole document; the nearer implicit scope
      // still wins.
      auto sheet = CSSStyleSheet::Create(*document, {}).ReleaseValue();
      REQUIRE_FALSE(sheet->ReplaceSync(u8"@scope { p { --n: adopted; } }").HasException());
      REQUIRE_FALSE(document->SetAdoptedStyleSheets({sheet}).HasException());
      document->TreeScopeStyle().FlushPendingUpdate();
      REQUIRE(MatchedNames(MatchAll(ById(*document, u8"f"))->AuthorDeclarations) == Strings {"adopted"});
      REQUIRE(MatchedNames(MatchAll(ById(*document, u8"e"))->AuthorDeclarations)
              == Strings {"adopted", "implicit"});
    }
  }

  TEST_CASE("MatchedDeclarationsCollector: @container rules match when their queries are true",
            "[Style][MatchedDeclarationsCollector]")
  {
    // Shown in a view and laid out, so the size container has a box to query.
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #c { container-type: inline-size; --x: 1; }
      @container (width >= 0px) { p { --n: wide; } }
      @container (width < 0px) { p { --n: narrow; } }
      @container style(--x: 1) { p { --n: styled; } }
      @container style(--x: 2) { p { --n: unstyled; } }
      p { --n: plain; }
    </style><div id=c><p id=p></p></div><p id=o></p>)"};
    (void)fixture.Document->UpdateLayout();

    REQUIRE(MatchedNames(MatchAll(fixture.ById(u8"p"))->AuthorDeclarations)
            == Strings {"wide", "styled", "plain"});

    // Outside the container, size queries have no container and style queries are false.
    REQUIRE(MatchedNames(MatchAll(fixture.ById(u8"o"))->AuthorDeclarations) == Strings {"plain"});
  }

  TEST_CASE("MatchedDeclarationsCollector: pseudo-elements", "[Style][MatchedDeclarationsCollector]")
  {
    RunTasks();
    auto document = ParseWithStyleSheets(u8R"(<!DOCTYPE html><style>
      p { --n: element; }
      p::before { --n: before; }
      p::marker { --n: marker; }
      p::highlight(one) { --n: one; }
      p::highlight(two) { --n: two; }
    </style><p id=p></p>)");
    auto &p = ById(*document, u8"p");

    SECTION("Without a request, the pseudo-elements that have rules are reported")
    {
      MatchedDeclarationsCollector collector(p, RuleSetsFor(p), nullptr);
      collector.MatchAllRules(true, false);
      REQUIRE(MatchedNames(collector.GetMatchResult().AuthorDeclarations) == Strings {"element"});
      REQUIRE(collector.MatchedPseudoElements().contains(css::PseudoElementType::Before));
      REQUIRE(collector.MatchedPseudoElements().contains(css::PseudoElementType::Marker));
      REQUIRE(collector.MatchedPseudoElements().contains(css::PseudoElementType::Highlight));
      REQUIRE_FALSE(collector.MatchedPseudoElements().contains(css::PseudoElementType::After));
    }

    SECTION("A requested pseudo-element")
    {
      auto before = MatchAll(p, PseudoElementRequest(css::PseudoElementType::Before));
      REQUIRE(MatchedNames(before->AuthorDeclarations) == Strings {"before"});

      auto marker = MatchAll(p, PseudoElementRequest(css::PseudoElementType::Marker));
      REQUIRE(MatchedNames(marker->AuthorDeclarations) == Strings {"marker"});
      REQUIRE(Find(marker->AuthorDeclarations, u8"marker")->AllowlistType == PropertyAllowlist::Marker);

      auto two = MatchAll(p, PseudoElementRequest(css::PseudoElementType::Highlight, u8"two"));
      REQUIRE(MatchedNames(two->AuthorDeclarations) == Strings {"two"});
    }

    SECTION("Keyframes")
    {
      auto keyframes = css::Parser::ParseKeyframeRule(u8"from { color: red }", css::ParserContext(*document));
      REQUIRE(keyframes);

      MatchedDeclarationsCollector collector(p, RuleSetsFor(p), nullptr);
      collector.SetPseudoElementRequest(PseudoElementRequest(css::PseudoElementType::Marker));
      collector.AddAuthorKeyframeRules(*keyframes);
      auto &declarations = collector.GetMatchResult().AuthorDeclarations;
      REQUIRE(declarations.size() == 1u);
      REQUIRE(declarations.front().Properties.get() == &keyframes->Properties());
      REQUIRE(declarations.front().AllowlistType == PropertyAllowlist::Marker);
    }
  }

  TEST_CASE("MatchedDeclarationsCollector: matching state and relations",
            "[Style][MatchedDeclarationsCollector]")
  {
    RunTasks();
    auto document = ParseWithStyleSheets(u8R"(<!DOCTYPE html><style>
      .x p { --n: descendant; }
      .y p { --n: rejected; }
      p:nth-child(2) { --n: second; }
    </style><div class=x><span></span><p id=p></p></div>)");
    auto &p = ById(*document, u8"p");

    SelectorMatchingState state;
    state.SelectorFilter.PushParentInitializingIfNeeded(*p.ParentElement());
    MatchedDeclarationsCollector collector(p, RuleSetsFor(p), &state);
    collector.MatchAllRules(true, false);
    REQUIRE(MatchedNames(collector.GetMatchResult().AuthorDeclarations) == Strings {"descendant", "second"});
    REQUIRE_FALSE(collector.StyleRelations().empty());
  }

  TEST_CASE("MatchResult: cacheable properties", "[Style][MatchResult]")
  {
    auto a = css::MutableStyleProperties::Create();
    auto b = css::MutableStyleProperties::Create();

    auto first = MatchResult::Create();
    auto second = MatchResult::Create();
    REQUIRE(first->IsEmpty());
    REQUIRE(first->CacheablePropertiesEqual(*second));
    REQUIRE(FastHash<MatchResult> {}(*first) == FastHash<MatchResult> {}(*second));

    first->AuthorDeclarations.push_back({ShareRef<const css::StyleProperties>(*a)});
    REQUIRE_FALSE(first->IsEmpty());
    REQUIRE_FALSE(first->CacheablePropertiesEqual(*second));

    second->AuthorDeclarations.push_back({ShareRef<const css::StyleProperties>(*a)});
    REQUIRE(first->CacheablePropertiesEqual(*second));
    REQUIRE(FastHash<MatchResult> {}(*first) == FastHash<MatchResult> {}(*second));

    SECTION("Different declaration blocks")
    {
      second->AuthorDeclarations.back().Properties = ShareRef<const css::StyleProperties>(*b);
      REQUIRE_FALSE(first->CacheablePropertiesEqual(*second));
      REQUIRE_FALSE(first->AuthorDeclarations.back() == second->AuthorDeclarations.back());
    }

    SECTION("Partially cacheable declaration blocks compare equal")
    {
      first->AuthorDeclarations.back().IsCacheable = IsCacheable::Partially;
      second->AuthorDeclarations.back().IsCacheable = IsCacheable::Partially;
      second->AuthorDeclarations.back().Properties = ShareRef<const css::StyleProperties>(*b);
      REQUIRE(first->CacheablePropertiesEqual(*second));
      REQUIRE(FastHash<MatchResult> {}(*first) == FastHash<MatchResult> {}(*second));

      first->NonCacheablePropertyIds.push_back(css::PropertyId::Color);
      REQUIRE_FALSE(first->CacheablePropertiesEqual(*second));
      second->NonCacheablePropertyIds.push_back(css::PropertyId::Color);
      REQUIRE(first->CacheablePropertiesEqual(*second));

      // Custom properties never compare equal.
      first->NonCacheablePropertyIds.push_back(css::PropertyId::Custom);
      second->NonCacheablePropertyIds.push_back(css::PropertyId::Custom);
      REQUIRE_FALSE(first->CacheablePropertiesEqual(*second));
    }

    SECTION("User agent declarations must be identical")
    {
      first->UserAgentDeclarations.push_back({ShareRef<const css::StyleProperties>(*a)});
      REQUIRE_FALSE(first->CacheablePropertiesEqual(*second));
    }

    SECTION("Links")
    {
      auto link = MatchResult::Create(true);
      link->AuthorDeclarations.push_back({ShareRef<const css::StyleProperties>(*a)});
      REQUIRE(link->IsForLink);
      REQUIRE_FALSE(first->CacheablePropertiesEqual(*link));
    }
  }
}
