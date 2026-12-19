#include "Krystal.Web/CSS/Resolution/Rules/RuleSetBuilder.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/StyleTestUtils.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionTryRule.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    /// @brief Evaluates media types for a screen, and every media feature as false.
    KRYS_NODISCARD const mq::MediaQueryEvaluator &RuleSetBuilderTestScreen()
    {
      static const mq::MediaQueryEvaluator screen {CSSOMStringAtom(u8"screen")};
      return screen;
    }

    /// @brief Evaluates media types for a screen, and every media feature as true.
    KRYS_NODISCARD const mq::MediaQueryEvaluator &RuleSetBuilderTestMatchingScreen()
    {
      static const mq::MediaQueryEvaluator screen {CSSOMStringAtom(u8"screen"), mq::EvaluationResult::True};
      return screen;
    }

    /// @brief Adds @p sheet to @p ruleSet as a resolver does.
    void RuleSetBuilderTestAdd(RuleSet &ruleSet, const StyleSheetContents &sheet, StyleResolver &resolver)
    {
      RuleSetBuilder builder(ruleSet, RuleSetBuilderTestScreen(), &resolver);
      builder.AddRulesFromSheet(sheet);
    }

    KRYS_NODISCARD const RuleEntry &RuleSetBuilderTestClassRule(const RuleSet &ruleSet, utf8_stringview name)
    {
      auto *rules = ruleSet.ClassRules(Atom(name));
      REQUIRE(rules);
      REQUIRE(rules->size() == 1uz);
      return rules->front();
    }
  }

  TEST_CASE("RuleSetBuilder: media queries that can change", "[Style][RuleSetBuilder]")
  {
    css::tests::ResolverFixture fixture {u8"<!DOCTYPE html><body></body>", css::tests::WithView::No};
    auto &resolver = fixture.GetResolver();

    SECTION("Rules in them are added, and enabled while the queries are true")
    {
      auto sheet = ParseSheet(u8"@media (min-width: 1px) { .a {} .b {} } .c {}");
      auto ruleSet = RuleSet::Create();
      RuleSetBuilderTestAdd(*ruleSet, *sheet, resolver);

      CHECK_FALSE(RuleSetBuilderTestClassRule(*ruleSet, u8"a").IsEnabled());
      CHECK_FALSE(RuleSetBuilderTestClassRule(*ruleSet, u8"b").IsEnabled());
      CHECK(RuleSetBuilderTestClassRule(*ruleSet, u8"c").IsEnabled());

      auto changes = ruleSet->EvaluateDynamicMediaQueryRules(RuleSetBuilderTestMatchingScreen());
      REQUIRE(changes);
      CHECK(changes->ChangeType == DynamicMediaQueryEvaluationChanges::Type::InvalidateStyle);
      CHECK(RuleSetBuilderTestClassRule(*ruleSet, u8"a").IsEnabled());
      CHECK(RuleSetBuilderTestClassRule(*ruleSet, u8"b").IsEnabled());

      // The changes carry a rule set of the affected rules, to find the elements to restyle.
      REQUIRE(changes->InvalidationRuleSets.size() == 1uz);
      auto &invalidation = *changes->InvalidationRuleSets.front().RuleSet;
      CHECK(invalidation.ClassRules(Atom(u8"a")));
      CHECK(invalidation.ClassRules(Atom(u8"b")));
      CHECK_FALSE(invalidation.ClassRules(Atom(u8"c")));

      // Nothing changes when the queries give the same results.
      CHECK_FALSE(ruleSet->EvaluateDynamicMediaQueryRules(RuleSetBuilderTestMatchingScreen()));

      // Changing back uses the same invalidation rule set.
      auto changesBack = ruleSet->EvaluateDynamicMediaQueryRules(RuleSetBuilderTestScreen());
      REQUIRE(changesBack);
      CHECK_FALSE(RuleSetBuilderTestClassRule(*ruleSet, u8"a").IsEnabled());
      CHECK(changesBack->InvalidationRuleSets.front().RuleSet
            == changes->InvalidationRuleSets.front().RuleSet);
    }

    SECTION("Layers in them need the style to be reset")
    {
      auto sheet = ParseSheet(u8"@media (min-width: 1px) { @layer x { .a {} } } .b {}");
      auto ruleSet = RuleSet::Create();
      RuleSetBuilderTestAdd(*ruleSet, *sheet, resolver);

      // The queries are evaluated once instead, and are false.
      CHECK_FALSE(ruleSet->ClassRules(Atom(u8"a")));
      CHECK(ruleSet->ClassRules(Atom(u8"b")));

      auto changes = ruleSet->EvaluateDynamicMediaQueryRules(RuleSetBuilderTestMatchingScreen());
      REQUIRE(changes);
      CHECK(changes->ChangeType == DynamicMediaQueryEvaluationChanges::Type::ResetStyle);
      CHECK(changes->InvalidationRuleSets.empty());
    }

    SECTION("Layers in nested style rules need the style to be reset too")
    {
      auto sheet = ParseSheet(u8"@media (min-width: 1px) { .a { @layer x { .b {} } } } .c {}");
      auto ruleSet = RuleSet::Create();
      RuleSetBuilderTestAdd(*ruleSet, *sheet, resolver);

      CHECK_FALSE(ruleSet->ClassRules(Atom(u8"a")));
      CHECK_FALSE(ruleSet->ClassRules(Atom(u8"b")));
      CHECK(ruleSet->ClassRules(Atom(u8"c")));

      auto changes = ruleSet->EvaluateDynamicMediaQueryRules(RuleSetBuilderTestMatchingScreen());
      REQUIRE(changes);
      CHECK(changes->ChangeType == DynamicMediaQueryEvaluationChanges::Type::ResetStyle);
    }

    SECTION("Without a resolver they're evaluated once, and a change resets the style")
    {
      auto sheet = ParseSheet(u8"@media (min-width: 1px) { .a {} }");
      auto ruleSet = RuleSet::Create();
      {
        RuleSetBuilder builder(*ruleSet, RuleSetBuilderTestScreen());
        builder.AddRulesFromSheet(*sheet);
      }
      CHECK_FALSE(ruleSet->ClassRules(Atom(u8"a")));
      auto changes = ruleSet->EvaluateDynamicMediaQueryRules(RuleSetBuilderTestMatchingScreen());
      REQUIRE(changes);
      CHECK(changes->ChangeType == DynamicMediaQueryEvaluationChanges::Type::ResetStyle);
    }
  }

  TEST_CASE("RuleSetBuilder: adding to a rule set keeps its layers", "[Style][RuleSetBuilder]")
  {
    css::tests::ResolverFixture fixture {u8"<!DOCTYPE html><body></body>", css::tests::WithView::No};
    auto ruleSet = RuleSet::Create();
    auto first = ParseSheet(u8"@layer a, b; @layer a { .a {} }");
    auto second = ParseSheet(u8"@layer b { .b {} } @layer a { .a2 {} } @layer c { .c {} }");
    RuleSetBuilderTestAdd(*ruleSet, *first, fixture.GetResolver());
    RuleSetBuilderTestAdd(*ruleSet, *second, fixture.GetResolver());

    auto priority = [&](utf8_stringview name)
    {
      return ruleSet->CascadeLayerPriorityFor(RuleSetBuilderTestClassRule(*ruleSet, name));
    };
    CHECK(priority(u8"a2") == priority(u8"a"));
    CHECK(priority(u8"b") > priority(u8"a"));
    CHECK(priority(u8"c") > priority(u8"b"));
    CHECK(RuleSetBuilderTestClassRule(*ruleSet, u8"c").Position() == 3u);
  }

  TEST_CASE("RuleSetBuilder: @position-try", "[Style][RuleSetBuilder][css-anchor-position-1:fallback-rule]")
  {
    css::tests::ResolverFixture fixture {u8"<!DOCTYPE html><body></body>", css::tests::WithView::No};
    auto sheet = ParseSheet(u8"@position-try --p { top: 1px; } @position-try --p { top: 2px; }");
    auto ruleSet = RuleSet::Create();
    RuleSetBuilderTestAdd(*ruleSet, *sheet, fixture.GetResolver());

    // The last one in document order wins.
    auto rule = ruleSet->PositionTryRuleForName(Atom(u8"--p"));
    REQUIRE(rule);
    CHECK(static_cast<const void *>(rule.get()) == static_cast<const void *>(sheet->ChildRules()[1].get()));
    CHECK_FALSE(ruleSet->PositionTryRuleForName(Atom(u8"--q")));
  }
}
