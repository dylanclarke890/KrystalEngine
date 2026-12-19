#include "Krystal.Web/CSS/Resolution/Invalidation/RuleFeature.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/StyleTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSetBuilder.hpp"
#include "Krystal.Web/CSS/Selectors/Selector.hpp"
#include <string>

namespace krys::web::css::tests
{
  namespace
  {
    /// @brief The rule set of the style sheet @p text, built for a screen.
    KRYS_NODISCARD Ref<RuleSet> RuleFeatureTestRuleSet(utf8_stringview text)
    {
      static const css::mq::MediaQueryEvaluator screen {CSSOMStringAtom(u8"screen")};
      auto sheet = ParseSheet(text);
      auto ruleSet = RuleSet::Create();
      {
        RuleSetBuilder builder(*ruleSet, screen);
        builder.AddSheet(*sheet);
        (void)builder.Finish();
      }
      return ruleSet;
    }

    /// @brief The only feature collected for the class @p name.
    KRYS_NODISCARD const RuleFeature &RuleFeatureTestClass(const RuleFeatureSet &features,
                                                           utf8_stringview name)
    {
      auto it = features.ClassRules.find(Atom(name));
      REQUIRE(it != features.ClassRules.end());
      REQUIRE(it->second->size() == 1uz);
      return it->second->front();
    }
  }

  TEST_CASE("RuleFeature: which elements a change can affect", "[Style][RuleFeature]")
  {
    auto ruleSet = RuleFeatureTestRuleSet(
      u8".p1 > .s {} .d1 + .s {} .i1 ~ .s {} :nth-child(2 of .n1) {} .ps1 ~ .t > .s {} .as1 ~ .t .s {}"
      u8":nth-last-child(2 of .pa1) > .s {} :nth-last-child(2 of .aa1) .s {}"
      u8":has(.hd1) {} :has(~ .hs1) {} :has(~ .t .hsd1) {} :has(~ :is(.has1 ~ .hx)) {}"
      u8":has(> .hcp1) > .s {} :has(> .hca1) .s {} :has(.hdp1) > .s {} ::slotted(.sl1) {}"
      u8":not(:not(.nn1)) {} :not(.n2) {}");
    auto &features = ruleSet->Features();
    auto matchElement = [&](utf8_stringview name)
    {
      return RuleFeatureTestClass(features, name).MatchElement;
    };

    CHECK(matchElement(u8"p1") == MatchElement::Parent);
    CHECK(matchElement(u8"d1") == MatchElement::DirectSibling);
    CHECK(matchElement(u8"i1") == MatchElement::IndirectSibling);
    CHECK(matchElement(u8"n1") == MatchElement::AnySibling);
    CHECK(matchElement(u8"ps1") == MatchElement::ParentSibling);
    CHECK(matchElement(u8"as1") == MatchElement::AncestorSibling);
    CHECK(matchElement(u8"pa1") == MatchElement::ParentAnySibling);
    CHECK(matchElement(u8"aa1") == MatchElement::AncestorAnySibling);
    CHECK(matchElement(u8"hd1") == MatchElement::HasDescendant);
    CHECK(matchElement(u8"hs1") == MatchElement::HasSibling);
    CHECK(matchElement(u8"hsd1") == MatchElement::HasSiblingDescendant);
    CHECK(matchElement(u8"has1") == MatchElement::HasAnySibling);
    CHECK(matchElement(u8"hx") == MatchElement::HasSibling);
    CHECK(matchElement(u8"hcp1") == MatchElement::HasChildParent);
    CHECK(matchElement(u8"hca1") == MatchElement::HasChildAncestor);
    CHECK(matchElement(u8"hdp1") == MatchElement::HasDescendantParent);
    CHECK(matchElement(u8"sl1") == MatchElement::Host);

    CHECK(RuleFeatureTestClass(features, u8"nn1").IsNegation == IsNegation::No);
    CHECK(RuleFeatureTestClass(features, u8"n2").IsNegation == IsNegation::Yes);

    // `:has(~ :is(.has1 ~ .hx))` looks at siblings before the `:has()` subject too.
    CHECK(features.ScopeBreakingHasPseudoClassRules.size() == 1uz);
    CHECK(features.UsesMatchElement(MatchElement::HasAnySibling));
    CHECK_FALSE(features.UsesMatchElement(MatchElement::HostChild));
  }

  TEST_CASE("RuleFeature: combinators in selector arguments and past siblings", "[Style][RuleFeature]")
  {
    auto ruleSet = RuleFeatureTestRuleSet(
      u8".x1 + .t + .s {} .x2 + .t > .s {} :has(> :is(.x3 > .t)) {} :has(:is(.x4 .t)) {} :has(.x5) .s {}"
      u8":host(.x6) .s {} :has(~ :is(.x7 ~ .t)) .s {}");
    auto &features = ruleSet->Features();
    auto matchElement = [&](utf8_stringview name)
    {
      return RuleFeatureTestClass(features, name).MatchElement;
    };

    // Past another sibling, any earlier sibling can be the one.
    CHECK(matchElement(u8"x1") == MatchElement::IndirectSibling);
    CHECK(matchElement(u8"x2") == MatchElement::ParentSibling);
    // A child combinator in an argument of `:has(> ...)` stays inside it; a descendant one doesn't.
    CHECK(matchElement(u8"x3") == MatchElement::HasChild);
    CHECK(matchElement(u8"x4") == MatchElement::HasScopeBreaking);
    CHECK(matchElement(u8"x5") == MatchElement::HasNonSubject);
    CHECK(matchElement(u8"x6") == MatchElement::Host);
    CHECK(matchElement(u8"x7") == MatchElement::HasScopeBreaking);
    CHECK(features.ScopeBreakingHasPseudoClassRules.size() == 2uz);
  }

  TEST_CASE("RuleFeature: :has() arguments", "[Style][RuleFeature]")
  {
    auto ruleSet = RuleFeatureTestRuleSet(u8".a:has(> .b) {} :has(.c ~ .d) {}");
    auto &features = ruleSet->Features();

    auto hasArguments = [&](utf8_stringview className)
    {
      auto it = features.HasPseudoClassRules.find(MakePseudoClassInvalidationKey(
        SelectorPseudoClass::Has, InvalidationKeyType::Class, Atom(className)));
      REQUIRE(it != features.HasPseudoClassRules.end());
      REQUIRE(it->second->size() == 1uz);
      return &it->second->front();
    };

    auto *child = hasArguments(u8"b");
    CHECK(child->MatchElement == MatchElement::HasChild);
    // The invalidation selector is the argument, to test whether a changed node can affect the match.
    CHECK(ToNarrow(child->InvalidationSelector.SelectorsText()) == "> .b");

    // The argument is keyed by its subject.
    auto *descendant = hasArguments(u8"d");
    CHECK(descendant->MatchElement == MatchElement::HasDescendant);
    CHECK(ToNarrow(descendant->InvalidationSelector.SelectorsText()) == ".c ~ .d");
  }

  TEST_CASE("RuleFeature: pseudo-class invalidation keys", "[Style][RuleFeature]")
  {
    auto ruleSet = RuleFeatureTestRuleSet(u8"#k.c[data-a]:hover {} .c[data-a]:focus {} [class].c:active {}"
                                          u8"span.c:checked {} span:enabled {} :disabled {}");
    auto &rules = ruleSet->Features().PseudoClassRules;
    auto has = [&](SelectorPseudoClass pseudoClass, InvalidationKeyType type, utf8_stringview name = u8"*")
    {
      return rules.contains(MakePseudoClassInvalidationKey(pseudoClass, type, Atom(name)));
    };

    // The most specific part of the compound is the key: an id, then an attribute, a class and a tag.
    CHECK(has(SelectorPseudoClass::Hover, InvalidationKeyType::Id, u8"k"));
    CHECK(has(SelectorPseudoClass::Focus, InvalidationKeyType::Attribute, u8"data-a"));
    // `class`, `id` and `style` attributes aren't keys: rules rarely select them.
    CHECK(has(SelectorPseudoClass::Active, InvalidationKeyType::Class, u8"c"));
    CHECK(has(SelectorPseudoClass::Checked, InvalidationKeyType::Class, u8"c"));
    CHECK(has(SelectorPseudoClass::Enabled, InvalidationKeyType::Tag, u8"span"));
    CHECK(has(SelectorPseudoClass::Disabled, InvalidationKeyType::Universal));
    CHECK(IsUniversalInvalidation(
      MakePseudoClassInvalidationKey(SelectorPseudoClass::Disabled, InvalidationKeyType::Universal)));

    CHECK(UnlikelyToHaveSelectorForAttribute(Atom(u8"class")));
    CHECK(UnlikelyToHaveSelectorForAttribute(Atom(u8"id")));
    CHECK(UnlikelyToHaveSelectorForAttribute(Atom(u8"style")));
    CHECK_FALSE(UnlikelyToHaveSelectorForAttribute(Atom(u8"data-a")));
  }

  TEST_CASE("RuleFeature: ids", "[Style][RuleFeature]")
  {
    auto ruleSet =
      RuleFeatureTestRuleSet(u8"#subject {} #ancestor .x {} :has(#inside) {} :nth-child(1 of #sibling) {}");
    auto &features = ruleSet->Features();

    for (auto name : {u8"subject", u8"ancestor", u8"inside", u8"sibling"})
    {
      CHECK(features.IdsInRules.contains(Atom(name)));
    }
    CHECK(features.IdsMatchingAncestorsInRules.contains(Atom(u8"ancestor")));
    CHECK_FALSE(features.IdsMatchingAncestorsInRules.contains(Atom(u8"subject")));

    // Only ids whose change can affect elements other than their own (and its ancestors') get features.
    CHECK_FALSE(features.IdRules.contains(Atom(u8"subject")));
    CHECK_FALSE(features.IdRules.contains(Atom(u8"ancestor")));
    CHECK(features.IdRules.at(Atom(u8"inside"))->front().MatchElement == MatchElement::HasDescendant);
    CHECK(features.IdRules.at(Atom(u8"sibling"))->front().MatchElement == MatchElement::AnySibling);
  }

  TEST_CASE("RuleFeature: attributes", "[Style][RuleFeature]")
  {
    auto ruleSet = RuleFeatureTestRuleSet(u8"[Data-V=a] {} [data-v] p {}");
    auto &features = ruleSet->Features();

    CHECK(features.AttributeLowercaseLocalNamesInRules.contains(Atom(u8"data-v")));
    CHECK(features.AttributeLocalNamesInRules.contains(Atom(u8"Data-V")));

    // Keyed by the lowercase name, each with its simple selector to test a change against.
    auto &rules = *features.AttributeRules.at(Atom(u8"data-v"));
    REQUIRE(rules.size() == 2uz);
    CHECK(rules[0].MatchElement == MatchElement::Subject);
    CHECK(ToNarrow(rules[0].InvalidationSelector.SelectorsText()) == "[Data-V=\"a\"]");
    CHECK(rules[1].MatchElement == MatchElement::Ancestor);
    CHECK(ToNarrow(rules[1].InvalidationSelector.SelectorsText()) == "[data-v]");

    SECTION("Attributes content uses are registered")
    {
      RuleFeatureSet registered;
      registered.RegisterContentAttribute(Atom(u8"Data-C"));
      CHECK(registered.ContentAttributeNamesInRules.contains(Atom(u8"data-c")));
      CHECK(registered.AttributeLocalNamesInRules.contains(Atom(u8"Data-C")));
    }
  }

  TEST_CASE("RuleFeature: @scope", "[Style][RuleFeature]")
  {
    auto ruleSet = RuleFeatureTestRuleSet(u8"@scope (.start) to (.end) { .in {} }");
    auto &features = ruleSet->Features();

    // The scope's selectors are collected both as ancestors and as the subject: the scoping root and limit
    // may be the element itself.
    for (auto name : {u8"start", u8"end"})
    {
      auto &rules = *features.ClassRules.at(Atom(name));
      REQUIRE(rules.size() == 2uz);
      CHECK(rules[0].MatchElement == MatchElement::Ancestor);
      CHECK(rules[1].MatchElement == MatchElement::Subject);
    }
    CHECK(RuleFeatureTestClass(features, u8"in").MatchElement == MatchElement::Subject);
  }
}
