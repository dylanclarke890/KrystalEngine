#include "Krystal.Web/CSS/Resolution/Rules/ScopeRuleSets.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/StyleTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/DeclarationOrigin.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    /// @brief A document styled by the style sheet @p text.
    KRYS_NODISCARD css::tests::ResolverFixture ScopeRuleSetsTestDocument(utf8_stringview text)
    {
      utf8_string markup = u8"<!DOCTYPE html><style>";
      markup += text;
      markup += u8"</style><body></body>";
      return css::tests::ResolverFixture {krys::move(markup), css::tests::WithView::No};
    }
  }

  TEST_CASE("ScopeRuleSets: the rule sets of each origin", "[Style][ScopeRuleSets]")
  {
    auto fixture =
      ScopeRuleSetsTestDocument(u8".a {} @scope (.s) { .b {} } @container (min-width: 1px) { .c {} }"
                                u8"@media (min-width: 1px) { .d {} }");
    auto &ruleSets = fixture.GetResolver().RuleSets();

    CHECK(ruleSets.IsAuthorStyleDefined());
    CHECK(ruleSets.AuthorStyle().Rules(KeyedRuleBucket::Class, Atom(u8"a")));
    CHECK(ruleSets.StyleForDeclarationOrigin(DeclarationOrigin::Author) == &ruleSets.AuthorStyle());
    // There are no user style sheets.
    CHECK_FALSE(ruleSets.UserStyle());
    CHECK_FALSE(ruleSets.StyleForDeclarationOrigin(DeclarationOrigin::User));

    CHECK(ruleSets.HasScopeRules());
    CHECK(ruleSets.HasContainerQueries());
    CHECK(ruleSets.HasViewportDependentMediaQueries());

    // The features include the default style's.
    CHECK(ruleSets.Features().ClassRules.contains(Atom(u8"a")));
    CHECK(ruleSets.Features().AttributeLowercaseLocalNamesInRules.contains(Atom(u8"hidden")));

    SECTION("A document without them")
    {
      auto plain = ScopeRuleSetsTestDocument(u8".a {}");
      auto &plainRuleSets = plain.GetResolver().RuleSets();
      CHECK_FALSE(plainRuleSets.HasScopeRules());
      CHECK_FALSE(plainRuleSets.HasContainerQueries());
      CHECK_FALSE(plainRuleSets.HasViewportDependentMediaQueries());
    }
  }

  TEST_CASE("ScopeRuleSets: identical style sheets in a row are added once", "[Style][ScopeRuleSets]")
  {
    css::tests::ResolverFixture fixture {u8"<!DOCTYPE html><style>.a {}</style><style>.a {}</style>"
                                         u8"<style>.b {}</style><style>.a {}</style><body></body>",
                                         css::tests::WithView::No};
    auto &authorStyle = fixture.GetResolver().RuleSets().AuthorStyle();
    CHECK(authorStyle.Rules(KeyedRuleBucket::Class, Atom(u8"a"))->size() == 2uz);
    CHECK(authorStyle.RuleCount() == 3u);
  }

  TEST_CASE("ScopeRuleSets: invalidation rule sets", "[Style][ScopeRuleSets]")
  {
    auto fixture = ScopeRuleSetsTestDocument(u8".a .x {} .a {} .a.y {} :not(.a) {} :has(#i) {}"
                                             u8"[data-v=a] {} [data-v=b] .z {} [data-v=a] p {}"
                                             u8":has(> .h) {} .hv:hover {}");
    auto &ruleSets = fixture.GetResolver().RuleSets();

    SECTION("Classes: a rule set per way a change can affect elements")
    {
      auto *sets = ruleSets.ClassInvalidationRuleSets(Atom(u8"a"));
      REQUIRE(sets);
      REQUIRE(sets->size() == 3uz);
      CHECK((*sets)[0].MatchElement == MatchElement::Ancestor);
      CHECK((*sets)[0].RuleSet->RuleCount() == 1u);
      CHECK((*sets)[1].MatchElement == MatchElement::Subject);
      CHECK((*sets)[1].IsNegation == IsNegation::No);
      CHECK((*sets)[1].RuleSet->RuleCount() == 2u);
      CHECK((*sets)[2].MatchElement == MatchElement::Subject);
      CHECK((*sets)[2].IsNegation == IsNegation::Yes);
      CHECK((*sets)[2].InvalidationSelectors.IsEmpty());

      // The same list is given each time.
      CHECK(ruleSets.ClassInvalidationRuleSets(Atom(u8"a")) == sets);
      CHECK_FALSE(ruleSets.ClassInvalidationRuleSets(Atom(u8"unused")));
    }

    SECTION("Ids")
    {
      auto *sets = ruleSets.IdInvalidationRuleSets(Atom(u8"i"));
      REQUIRE(sets);
      REQUIRE(sets->size() == 1uz);
      CHECK(sets->front().MatchElement == MatchElement::HasDescendant);
    }

    SECTION("Attributes keep their selectors to test a change against")
    {
      auto *sets = ruleSets.AttributeInvalidationRuleSets(Atom(u8"data-v"));
      REQUIRE(sets);
      REQUIRE(sets->size() == 2uz);
      CHECK((*sets)[0].MatchElement == MatchElement::Subject);
      CHECK(ToNarrow((*sets)[0].InvalidationSelectors.SelectorsText()) == "[data-v=\"a\"]");
      CHECK((*sets)[1].MatchElement == MatchElement::Ancestor);
      // Repeated selectors are listed once.
      CHECK(ToNarrow((*sets)[1].InvalidationSelectors.SelectorsText()) == "[data-v=\"b\"], [data-v=\"a\"]");
    }

    SECTION(":has() arguments")
    {
      auto *sets = ruleSets.HasPseudoClassInvalidationRuleSets(
        MakePseudoClassInvalidationKey(SelectorPseudoClass::Has, InvalidationKeyType::Class, Atom(u8"h")));
      REQUIRE(sets);
      REQUIRE(sets->size() == 1uz);
      CHECK(sets->front().MatchElement == MatchElement::HasChild);
      CHECK(ToNarrow(sets->front().InvalidationSelectors.SelectorsText()) == "> .h");
      CHECK_FALSE(ruleSets.ScopeBreakingHasPseudoClassInvalidationRuleSet());
    }

    SECTION("Pseudo-classes")
    {
      auto *sets = ruleSets.PseudoClassInvalidationRuleSets(
        MakePseudoClassInvalidationKey(SelectorPseudoClass::Hover, InvalidationKeyType::Class, Atom(u8"hv")));
      REQUIRE(sets);
      CHECK(sets->front().RuleSet->RuleCount() == 1u);
    }
  }

  TEST_CASE("ScopeRuleSets: :has() arguments that reach outside it", "[Style][ScopeRuleSets]")
  {
    auto fixture = ScopeRuleSetsTestDocument(u8":has(:is(.m .n)) {} .p {}");
    auto *ruleSet = fixture.GetResolver().RuleSets().ScopeBreakingHasPseudoClassInvalidationRuleSet();
    REQUIRE(ruleSet);
    CHECK(ruleSet->RuleCount() == 1u);
  }

  TEST_CASE("ScopeRuleSets: selectors for the style attribute", "[Style][ScopeRuleSets]")
  {
    auto selectorsFor = [](utf8_stringview text)
    {
      auto fixture = ScopeRuleSetsTestDocument(text);
      return fixture.GetResolver().RuleSets().GetSelectorsForStyleAttribute();
    };
    CHECK(selectorsFor(u8".a {}") == SelectorsForStyleAttribute::None);
    CHECK(selectorsFor(u8"[style] {}") == SelectorsForStyleAttribute::SubjectPositionOnly);
    CHECK(selectorsFor(u8"[style] {} [style] p {}") == SelectorsForStyleAttribute::NonSubjectPosition);
  }

  TEST_CASE("ScopeRuleSets: custom properties in style container queries", "[Style][ScopeRuleSets]")
  {
    auto fixture =
      ScopeRuleSetsTestDocument(u8"@container style(--foo: 1) { .a {} } @container (min-width: 1px) {}");
    auto &names = fixture.GetResolver().RuleSets().CustomPropertyNamesInStyleContainerQueries();
    CHECK(names.size() == 1uz);
    CHECK(names.contains(Atom(u8"--foo")));
  }
}
