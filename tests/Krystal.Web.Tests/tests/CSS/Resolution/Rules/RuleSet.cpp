#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/StyleTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/Animations/KeyframeRule.hpp"
#include "Krystal.Web/CSS/Cascade/ImportRule.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSetBuilder.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Selectors/Selector.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorChecker.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include <string>

namespace krys::web::css::tests
{
  using css::tests::ToNarrow;

  namespace
  {
    /// @brief The rule set of @p sheet, built for a screen.
    KRYS_NODISCARD Ref<RuleSet> Build(const css::StyleSheetContents &sheet)
    {
      static const css::mq::MediaQueryEvaluator screen {CSSOMStringAtom(u8"screen")};
      auto ruleSet = RuleSet::Create();
      {
        RuleSetBuilder builder(*ruleSet, screen);
        builder.AddSheet(sheet);
        (void)builder.Finish();
      }
      return ruleSet;
    }

    KRYS_NODISCARD std::string Text(const RuleEntry &ruleEntry)
    {
      return ToNarrow(ruleEntry.Selector()->SelectorText());
    }

    /// @brief The selectors of @p rules, in order.
    KRYS_NODISCARD List<std::string> Texts(const RuleSet::RuleEntryList *rules)
    {
      List<std::string> texts;
      if (rules)
      {
        for (auto &ruleEntry : *rules)
        {
          texts.push_back(Text(ruleEntry));
        }
      }
      return texts;
    }

    /// @brief The only rule entry in @p ruleSet whose selector is @p text, in any bucket.
    KRYS_NODISCARD const RuleEntry &Find(const RuleSet &ruleSet, utf8_stringview selector)
    {
      const RuleEntry *found = nullptr;
      auto search = [&](const RuleSet::RuleEntryList *rules)
      {
        if (!rules)
        {
          return;
        }
        for (auto &ruleEntry : *rules)
        {
          if (ruleEntry.Selector()->SelectorText() == selector)
          {
            REQUIRE_FALSE(found);
            found = &ruleEntry;
          }
        }
      };
      search(&ruleSet.Rules(RuleBucket::Universal));
      search(&ruleSet.Rules(RuleBucket::Root));
      search(&ruleSet.Rules(RuleBucket::Link));
      search(&ruleSet.Rules(RuleBucket::Focus));
      search(&ruleSet.Rules(RuleBucket::Host));
      search(&ruleSet.Rules(RuleBucket::Slotted));
      search(&ruleSet.Rules(RuleBucket::Part));
      search(&ruleSet.Rules(RuleBucket::Cue));
      for (auto name : {u8"x", u8"a", u8"b", u8"c", u8"div", u8"span", u8"p", u8"title", u8"cue"})
      {
        search(ruleSet.Rules(KeyedRuleBucket::Id, Atom(name)));
        search(ruleSet.Rules(KeyedRuleBucket::Class, Atom(name)));
        search(ruleSet.Rules(KeyedRuleBucket::TagNameLowercase, Atom(name)));
        search(ruleSet.Rules(KeyedRuleBucket::AttributeNameLowercase, Atom(name)));
        search(ruleSet.Rules(KeyedRuleBucket::UserAgentPart, Atom(name)));
      }
      REQUIRE(found);
      return *found;
    }
  }

  TEST_CASE("RuleSet: rules are bucketed by their subject", "[Style][RuleSet]")
  {
    auto sheet =
      ParseSheet(u8"#x {} .a.b {} .b {} [title] {} div {} * {} :link {} :focus {} :focus-visible {}"
                 u8":root {} :host {} ::slotted(p) {} ::part(p) {} ::cue {} ::cue(b) {}"
                 u8"[style] {}"
                 u8".a span {} p, span {} :scope {} :is(:host) {}");
    auto ruleSet = Build(*sheet);

    REQUIRE(ruleSet->RuleCount() == 21u);

    REQUIRE(Texts(ruleSet->Rules(KeyedRuleBucket::Id, Atom(u8"x"))) == List<std::string> {"#x"});
    // The class bucket with fewer rules is chosen: .b had none when .a.b was added, so it went into .a.
    REQUIRE(Texts(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"a"))) == List<std::string> {".a.b"});
    REQUIRE(Texts(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"b"))) == List<std::string> {".b"});
    REQUIRE(Texts(ruleSet->Rules(KeyedRuleBucket::AttributeNameLowercase, Atom(u8"title")))
            == List<std::string> {"[title]"});
    REQUIRE(Texts(ruleSet->Rules(KeyedRuleBucket::AttributeName, Atom(u8"title")))
            == List<std::string> {"[title]"});
    REQUIRE(Texts(ruleSet->Rules(KeyedRuleBucket::TagNameLowercase, Atom(u8"div")))
            == List<std::string> {"div"});
    // Only the subject (rightmost compound) is bucketed.
    REQUIRE(Texts(ruleSet->Rules(KeyedRuleBucket::TagNameLowercase, Atom(u8"span")))
            == List<std::string> {".a span", "span"});
    REQUIRE(Texts(ruleSet->Rules(KeyedRuleBucket::TagNameLowercase, Atom(u8"p"))) == List<std::string> {"p"});
    REQUIRE(Texts(&ruleSet->Rules(RuleBucket::Link)) == List<std::string> {":link"});
    REQUIRE(Texts(&ruleSet->Rules(RuleBucket::Focus)) == List<std::string> {":focus"});
    REQUIRE(Texts(&ruleSet->Rules(RuleBucket::FocusVisible)) == List<std::string> {":focus-visible"});
    REQUIRE(Texts(&ruleSet->Rules(RuleBucket::Root)) == List<std::string> {":root"});
    REQUIRE(Texts(&ruleSet->Rules(RuleBucket::Host)) == List<std::string> {":host"});
    REQUIRE(Texts(&ruleSet->Rules(RuleBucket::Slotted)) == List<std::string> {"::slotted(p)"});
    REQUIRE(Texts(&ruleSet->Rules(RuleBucket::Part)) == List<std::string> {"::part(p)"});
    REQUIRE(Texts(ruleSet->Rules(KeyedRuleBucket::UserAgentPart, Atom(u8"cue")))
            == List<std::string> {"::cue"});
    REQUIRE(Texts(&ruleSet->Rules(RuleBucket::Cue)) == List<std::string> {"::cue(b)"});
    // `[style]` isn't bucketed: the style attribute is synchronised lazily.
    REQUIRE(Texts(&ruleSet->Rules(RuleBucket::Universal))
            == List<std::string> {"*", "[style]", ":scope", ":is(:host)"});

    REQUIRE(ruleSet->HasRules(KeyedRuleBucket::AttributeName));
    REQUIRE(ruleSet->HasRules(KeyedRuleBucket::UserAgentPart));
    REQUIRE(ruleSet->HasHostOrScopePseudoClassRulesInUniversalBucket());
    REQUIRE_FALSE(ruleSet->HasHostPseudoClassRulesMatchingInShadowTree());

    SECTION("Rules keep their position and index in their rule")
    {
      auto &p = Find(*ruleSet, u8"p");
      auto &span = *ruleSet->Rules(KeyedRuleBucket::TagNameLowercase, Atom(u8"span"))->begin();
      REQUIRE(Text(span) == ".a span");
      REQUIRE(p.SelectorListIndex() == 0u);
      REQUIRE(p.SelectorIndex() == 0u);
      auto &secondSpan = (*ruleSet->Rules(KeyedRuleBucket::TagNameLowercase, Atom(u8"span")))[1];
      REQUIRE(secondSpan.SelectorListIndex() == 1u);
      REQUIRE(&secondSpan.StyleRule() == &p.StyleRule());
      REQUIRE(secondSpan.Position() == p.Position() + 1);
    }

    SECTION(":host followed by a combinator matches in the shadow tree")
    {
      auto hostSheet = ParseSheet(u8":host > p {}");
      REQUIRE(Build(*hostSheet)->HasHostPseudoClassRulesMatchingInShadowTree());
    }
  }

  TEST_CASE("RuleSet: rule entries", "[Style][RuleSet]")
  {
    auto sheet = ParseSheet(u8"* {} div {} #x {} .a {} :link {} div span {} span::marker {} ::cue {}"
                            u8"::cue(b) {} .a > .b span {} :visited {} p::before {}");
    auto ruleSet = Build(*sheet);

    SECTION("Rules that can match on their subject alone are flagged")
    {
      REQUIRE(Find(*ruleSet, u8"*").BucketMatch() == BucketMatch::Universal);
      REQUIRE(Find(*ruleSet, u8"div").BucketMatch() == BucketMatch::Type);
      REQUIRE(Find(*ruleSet, u8"#x").BucketMatch() == BucketMatch::Id);
      REQUIRE(Find(*ruleSet, u8".a").BucketMatch() == BucketMatch::Class);
      REQUIRE(Find(*ruleSet, u8":link").BucketMatch() == BucketMatch::Class);
      // Only the selector checker knows whether a link is visited.
      REQUIRE(Find(*ruleSet, u8":visited").BucketMatch() == BucketMatch::None);
      REQUIRE(Find(*ruleSet, u8"div span").BucketMatch() == BucketMatch::None);
    }

    SECTION("Pseudo-element rules")
    {
      REQUIRE(Find(*ruleSet, u8"p::before").CanMatchPseudoElement());
      REQUIRE_FALSE(Find(*ruleSet, u8"div").CanMatchPseudoElement());
      REQUIRE(Find(*ruleSet, u8"span::marker").GetPropertyAllowlist() == PropertyAllowlist::Marker);
      REQUIRE(Find(*ruleSet, u8"::cue").GetPropertyAllowlist() == PropertyAllowlist::Cue);
      REQUIRE(Find(*ruleSet, u8"::cue(b)").GetPropertyAllowlist() == PropertyAllowlist::CueSelector);
      REQUIRE(Find(*ruleSet, u8"div").GetPropertyAllowlist() == PropertyAllowlist::None);
    }

    SECTION("Pseudo-elements in a selector's arguments don't set its allow-list")
    {
      // `:is(li::marker, .x) .y`: the pseudo-element matches nothing in `:is()`, so the rule styles elements.
      auto nested = ParseSheet(u8"li::marker, .x { & .y:hover {} }");
      auto nestedRuleSet = Build(*nested);
      auto &rule = nestedRuleSet->Rules(KeyedRuleBucket::Class, Atom(u8"y"))->front();
      CAPTURE(Text(rule));
      REQUIRE(rule.GetPropertyAllowlist() == PropertyAllowlist::None);
    }

    SECTION("Ancestor identifiers are kept for the selector filter")
    {
      REQUIRE(Find(*ruleSet, u8"div").AncestorHashes()[0] == 0u);
      auto &hashes = Find(*ruleSet, u8"div span").AncestorHashes();
      REQUIRE(hashes[0] != 0u);
      REQUIRE(hashes[1] == 0u);
      // Classes are preferred over tags, and every ancestor compound is collected.
      auto &deep = Find(*ruleSet, u8".a > .b span").AncestorHashes();
      REQUIRE(deep[0] != 0u);
      REQUIRE(deep[1] != 0u);
      REQUIRE(deep[2] == 0u);
    }
  }

  TEST_CASE("RuleSet: cascade layers",
            "[Style][RuleSet][css-cascade-5:layer-ordering][css-cascade-5:unnamed-layers]"
            "[css-cascade-5:layer-declaration][css-cascade-5:at-import]")
  {
    auto sheet = ParseSheet(u8"@layer a, b; @layer b { .x {} } @layer a { .y {} @layer c { .z {} } }"
                            u8"@layer { .anon {} } @layer a.c { .w {} } .u {}");
    auto ruleSet = Build(*sheet);

    auto priority = [&](utf8_stringview className)
    {
      auto *rules = ruleSet->Rules(KeyedRuleBucket::Class, Atom(className));
      REQUIRE(rules);
      REQUIRE(rules->size() == 1uz);
      return ruleSet->CascadeLayerPriorityFor(rules->front());
    };

    // Unlayered rules have the highest priority, and later sibling layers beat earlier ones.
    REQUIRE(priority(u8"u") == RuleSet::CascadeLayerPriorityForUnlayered);
    REQUIRE(priority(u8"x") > priority(u8"y"));
    REQUIRE(priority(u8"anon") > priority(u8"x"));
    // A parent layer beats its nested layers.
    REQUIRE(priority(u8"y") > priority(u8"z"));
    // The same layer name is the same layer.
    REQUIRE(priority(u8"w") == priority(u8"z"));
    REQUIRE(priority(u8"z") > RuleSet::CascadeLayerPriorityForPresentationalHints);

    SECTION("Anonymous layers are distinct")
    {
      auto anonymous = ParseSheet(u8"@layer { .a {} } @layer { .b {} }");
      auto anonymousRuleSet = Build(*anonymous);
      auto a = anonymousRuleSet->CascadeLayerPriorityFor(
        anonymousRuleSet->Rules(KeyedRuleBucket::Class, Atom(u8"a"))->front());
      auto b = anonymousRuleSet->CascadeLayerPriorityFor(
        anonymousRuleSet->Rules(KeyedRuleBucket::Class, Atom(u8"b"))->front());
      REQUIRE(b > a);
    }

    SECTION("A layered import declares its layer even when its style sheet isn't loaded")
    {
      auto imports =
        ParseSheet(u8"@import url(unloaded.css) layer(b); @import url(hidden.css) print layer(c);"
                   u8"@layer a { .a {} } @layer b { .b {} } @layer c { .c {} }");
      REQUIRE_FALSE(imports->ImportRules().front()->StyleSheet());
      auto importsRuleSet = Build(*imports);
      auto layerPriority = [&](utf8_stringview className)
      {
        return importsRuleSet->CascadeLayerPriorityFor(
          importsRuleSet->Rules(KeyedRuleBucket::Class, Atom(className))->front());
      };
      // b is declared by the import, before a.
      REQUIRE(layerPriority(u8"a") > layerPriority(u8"b"));
      // The print import's conditions are false, so c is declared by its @layer rule, after a.
      REQUIRE(layerPriority(u8"c") > layerPriority(u8"a"));
    }
  }

  TEST_CASE("RuleSet: rules share the context of their grouping rules", "[Style][RuleSet]")
  {
    auto sheet = ParseSheet(u8"@layer l { .a {} .b {} } .c {} @container (width > 1px) { @layer l { .d {} } }"
                            u8"@scope (.s) { .e {} } @layer l { .f {} }");
    auto ruleSet = Build(*sheet);
    auto context = [&](utf8_stringview className)
    {
      return ruleSet->Rules(KeyedRuleBucket::Class, Atom(className))->front().ContextId();
    };

    // Rules with no grouping rules around them have none.
    REQUIRE(context(u8"c") == 0u);
    // Rules next to each other in the same grouping rules share one.
    REQUIRE(context(u8"a") != 0u);
    REQUIRE(context(u8"a") == context(u8"b"));
    // Each kind of grouping rule is kept apart.
    REQUIRE(context(u8"d") != context(u8"a"));
    REQUIRE(
      ruleSet->CascadeLayerPriorityFor(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"d"))->front())
      == ruleSet->CascadeLayerPriorityFor(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"a"))->front()));
    REQUIRE(ruleSet->ContainerQueriesFor(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"d"))->front()).size()
            == 1uz);
    REQUIRE(ruleSet->ScopeRulesFor(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"e"))->front()).size()
            == 1uz);
    REQUIRE(ruleSet->CascadeLayerPriorityFor(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"e"))->front())
            == RuleSet::CascadeLayerPriorityForUnlayered);
    // The same layer again later is the same layer.
    REQUIRE(
      ruleSet->CascadeLayerPriorityFor(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"f"))->front())
      == ruleSet->CascadeLayerPriorityFor(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"a"))->front()));
    REQUIRE(
      ruleSet->ContainerQueriesFor(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"f"))->front()).empty());
  }

  TEST_CASE("RuleSet: conditional rules", "[Style][RuleSet]")
  {
    SECTION("Media queries are evaluated")
    {
      auto sheet =
        ParseSheet(u8"@media print { .a {} } @media screen { .b {} } @media (min-width: 1px) { .c {} }");
      auto ruleSet = Build(*sheet);
      REQUIRE_FALSE(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"a")));
      REQUIRE(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"b")));
      // Without a view, viewport features don't match.
      REQUIRE_FALSE(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"c")));
      REQUIRE(ruleSet->HasViewportDependentMediaQueries());
    }

    SECTION("Supports conditions are evaluated")
    {
      auto sheet = ParseSheet(u8"@supports (display: grid) { .a {} } @supports (nonsense: 1) { .b {} }");
      auto ruleSet = Build(*sheet);
      REQUIRE(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"a")));
      REQUIRE_FALSE(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"b")));
    }

    SECTION("Container queries are recorded")
    {
      auto sheet =
        ParseSheet(u8"@container card (min-width: 1px) { @container (min-height: 1px) { .a {} } } .b {}");
      auto ruleSet = Build(*sheet);
      REQUIRE(ruleSet->HasContainerQueries());
      REQUIRE(ruleSet->ContainerQueryRules().size() == 2uz);
      auto queries =
        ruleSet->ContainerQueriesFor(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"a"))->front());
      REQUIRE(queries.size() == 2uz);
      // Innermost first.
      REQUIRE(queries[0]->front().Name == null);
      REQUIRE(queries[1]->front().Name == Atom(u8"card"));
      REQUIRE(
        ruleSet->ContainerQueriesFor(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"b"))->front()).empty());
    }

    SECTION("Starting style rules are marked")
    {
      auto sheet = ParseSheet(u8"@starting-style { .a {} } .b {}");
      auto ruleSet = Build(*sheet);
      REQUIRE(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"a"))
                ->front()
                .UsedRuleTypes()
                .contains(UsedRuleType::StartingStyle));
      REQUIRE_FALSE(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"b"))
                      ->front()
                      .UsedRuleTypes()
                      .contains(UsedRuleType::StartingStyle));
      REQUIRE(ruleSet->Features().HasStartingStyleRules);
    }
  }

  TEST_CASE("RuleSet: nesting and scopes", "[Style][RuleSet]")
  {
    SECTION("Nested style rules are resolved against their parents")
    {
      auto sheet = ParseSheet(u8".a { color: red; .b { } & > .c { } color: blue; }");
      auto ruleSet = Build(*sheet);
      REQUIRE(Texts(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"b"))) == List<std::string> {".a .b"});
      REQUIRE(Texts(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"c"))) == List<std::string> {".a > .c"});
      // The parent rule and the declarations after the nested rules both use the parent's selector.
      REQUIRE(Texts(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"a"))) == List<std::string> {".a", ".a"});
    }

    SECTION("@scope rules are recorded")
    {
      auto sheet = ParseSheet(u8"@scope (.s) to (.e) { .a {} color: red; } .b {}");
      auto ruleSet = Build(*sheet);
      REQUIRE(ruleSet->HasScopeRules());
      auto scopes = ruleSet->ScopeRulesFor(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"a"))->front());
      REQUIRE(scopes.size() == 1uz);
      REQUIRE(ToNarrow(scopes[0]->ScopeStart().SelectorsText()) == ".s");
      REQUIRE(ToNarrow(scopes[0]->ScopeEnd().SelectorsText()) == ".e");
      REQUIRE(ruleSet->ScopeRulesFor(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"b"))->front()).empty());
      // Declarations directly in @scope apply to the scoping root.
      REQUIRE(Texts(&ruleSet->Rules(RuleBucket::Universal)) == List<std::string> {":where(:scope)"});
    }
  }

  TEST_CASE("RuleSet: features", "[Style][RuleSet][RuleFeature]")
  {
    auto sheet = ParseSheet(u8"#i .a [data-x] :hover {} .b:has(> .c) {} :has(.d) .e {} #j > p {}"
                            u8".f::first-line {} :not(.g) {} .h::first-letter {} :host(.k) p {}"
                            u8":has(:is(.m .n)) {}");
    auto ruleSet = Build(*sheet);
    auto &features = ruleSet->Features();

    REQUIRE(features.IdsInRules.contains(Atom(u8"i")));
    REQUIRE(features.IdsMatchingAncestorsInRules.contains(Atom(u8"i")));
    REQUIRE(features.IdsMatchingAncestorsInRules.contains(Atom(u8"j")));
    REQUIRE(features.AttributeLowercaseLocalNamesInRules.contains(Atom(u8"data-x")));
    REQUIRE(features.ClassRules.contains(Atom(u8"a")));
    REQUIRE(features.ClassRules.at(Atom(u8"a"))->front().MatchElement == MatchElement::Ancestor);
    REQUIRE(features.ClassRules.at(Atom(u8"e"))->front().MatchElement == MatchElement::Subject);
    REQUIRE(features.ClassRules.at(Atom(u8"c"))->front().MatchElement == MatchElement::HasChild);
    REQUIRE(features.ClassRules.at(Atom(u8"d"))->front().MatchElement == MatchElement::HasNonSubject);
    REQUIRE(features.ClassRules.at(Atom(u8"g"))->front().IsNegation == IsNegation::Yes);
    REQUIRE(features.ClassRules.at(Atom(u8"k"))->front().MatchElement == MatchElement::Host);
    REQUIRE(features.ClassesAffectingHost.contains(Atom(u8"k")));
    REQUIRE(features.AttributeRules.contains(Atom(u8"data-x")));
    REQUIRE(features.PseudoClasses.contains(css::SelectorPseudoClass::Hover));
    REQUIRE(features.PseudoClassRules.contains(
      MakePseudoClassInvalidationKey(css::SelectorPseudoClass::Hover, InvalidationKeyType::Universal)));
    REQUIRE(features.HasPseudoClassRules.contains(MakePseudoClassInvalidationKey(
      css::SelectorPseudoClass::Has, InvalidationKeyType::Class, Atom(u8"c"))));
    REQUIRE(features.UsesHasPseudoClass());
    REQUIRE(features.UsesMatchElement(MatchElement::HasScopeBreaking));
    REQUIRE(features.ScopeBreakingHasPseudoClassRules.size() == 1uz);
    REQUIRE(features.UsesFirstLineRules);
    REQUIRE(features.UsesFirstLetterRules);

    SECTION("Features add up and clear")
    {
      RuleFeatureSet combined;
      combined.Add(features);
      combined.Add(features);
      REQUIRE(combined.ClassRules.at(Atom(u8"a"))->size() == 2uz);
      REQUIRE(combined.UsesFirstLineRules);
      REQUIRE(combined.UsesHasPseudoClass());

      combined.Clear();
      REQUIRE(combined.ClassRules.empty());
      REQUIRE(combined.IdsInRules.empty());
      REQUIRE_FALSE(combined.UsesFirstLineRules);
      REQUIRE_FALSE(combined.UsesHasPseudoClass());
      for (uint32 i = 0; i < MatchElementCount; ++i)
      {
        REQUIRE_FALSE(combined.UsesMatchElement(static_cast<MatchElement>(i)));
      }
    }

    SECTION("Selectors that differ only by a pseudo-element are collected once")
    {
      auto duplicates = ParseSheet(u8".z {} .z::before {} .z::after {}");
      auto duplicateRuleSet = Build(*duplicates);
      REQUIRE(duplicateRuleSet->Features().ClassRules.at(Atom(u8"z"))->size() == 1uz);
    }
  }

  TEST_CASE("RuleSet: at-rules", "[Style][RuleSet]")
  {
    // At-rules aren't style rules; `@position-try` rules are kept by name.
    auto sheet = ParseSheet(u8"@keyframes k { from {} } @position-try --p { top: 0; } .a {}");
    auto ruleSet = Build(*sheet);
    REQUIRE(ruleSet->PositionTryRuleForName(Atom(u8"--p")));
    REQUIRE(ruleSet->RuleCount() == 1u);
  }

  TEST_CASE("RuleSet: at-rules in layers follow the layer order", "[Style][RuleSet][css-cascade-5:layering]")
  {
    css::tests::ResolverFixture fixture {
      u8"<!DOCTYPE html><style>@keyframes k { from { --n: unlayered; } }</style>"
      u8"<body></body>"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();

    auto keyframesText = [&]
    {
      auto keyframes = fixture.GetResolver().KeyframeRulesForName(Atom(u8"k"), nullptr);
      REQUIRE(keyframes.size() == 1uz);
      return ToNarrow(keyframes.front()->Properties().AsText());
    };
    REQUIRE(keyframesText() == "--n: unlayered;");

    // A later style sheet's layered keyframes lose to the earlier unlayered ones, also when the sheet is
    // added to the existing rule set rather than rebuilding it.
    auto style = document.CreateElement(u8"style").ReleaseValue();
    REQUIRE_FALSE(
      style->TextContent(u8"@layer a { @keyframes k { from { --n: layered; } } }").HasException());
    REQUIRE_FALSE(document.Body()->AppendChild(*style).HasException());
    document.UpdateStyleIfNeeded();
    CHECK(keyframesText() == "--n: unlayered;");

    SECTION("Earlier at-rules are registered again only to stay ahead of new ones")
    {
      auto &fontSelector = document.GetFontSelector();
      auto append = [&](utf8_stringview text)
      {
        auto sheet = document.CreateElement(u8"style").ReleaseValue();
        REQUIRE_FALSE(sheet->TextContent(DOMString(text)).HasException());
        REQUIRE_FALSE(document.Body()->AppendChild(*sheet).HasException());
        document.UpdateStyleIfNeeded();
      };
      append(u8"@layer b { @font-face { font-family: f; src: local(f); } }");
      auto version = fontSelector.Version();

      // No new at-rules: nothing is registered.
      append(u8".x { color: red; }");
      CHECK(fontSelector.Version() == version);

      // An unlayered @font-face wins over the layered one by coming later.
      append(u8"@font-face { font-family: g; src: local(g); }");
      CHECK(fontSelector.Version() == version + 1);
    }
  }
}
