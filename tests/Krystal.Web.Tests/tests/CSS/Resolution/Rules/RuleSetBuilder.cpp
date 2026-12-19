#include "Krystal.Web/CSS/Resolution/Rules/RuleSetBuilder.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/StyleTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionTryRule.hpp"
#include "Krystal.Web/CSS/Animations/KeyframesRule.hpp"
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

    /// @brief Adds @p sheet to @p ruleSet, returning the at-rules to register.
    List<Ref<Rule>>
      RuleSetBuilderTestAdd(RuleSet &ruleSet, const StyleSheetContents &sheet,
                            const mq::MediaQueryEvaluator &evaluator = RuleSetBuilderTestScreen())
    {
      RuleSetBuilder builder(ruleSet, evaluator);
      builder.AddSheet(sheet);
      return builder.Finish();
    }

    KRYS_NODISCARD const RuleEntry &RuleSetBuilderTestClassRule(const RuleSet &ruleSet, utf8_stringview name)
    {
      auto *rules = ruleSet.Rules(KeyedRuleBucket::Class, Atom(name));
      REQUIRE(rules);
      REQUIRE(rules->size() == 1uz);
      return rules->front();
    }

    /// @brief The names of @p rules, all `@keyframes`.
    KRYS_NODISCARD List<std::string> RuleSetBuilderTestKeyframesNames(const List<Ref<Rule>> &rules)
    {
      List<std::string> names;
      for (auto &rule : rules)
      {
        names.push_back(css::tests::ToNarrow(Downcast<KeyframesRule>(*rule).Name().View()));
      }
      return names;
    }
  }

  TEST_CASE("RuleSetBuilder: media queries", "[Style][RuleSetBuilder]")
  {
    SECTION("Rules are added while their queries match")
    {
      auto sheet =
        ParseSheet(u8"@media (min-width: 1px) { .a {} @layer x { .b {} } .c { @layer y { .d {} } } }"
                   u8".e {}");
      auto ruleSet = RuleSet::Create();
      (void)RuleSetBuilderTestAdd(*ruleSet, *sheet);
      CHECK_FALSE(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"a")));
      CHECK_FALSE(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"b")));
      CHECK_FALSE(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"d")));
      CHECK(ruleSet->Rules(KeyedRuleBucket::Class, Atom(u8"e")));

      auto matching = RuleSet::Create();
      (void)RuleSetBuilderTestAdd(*matching, *sheet, RuleSetBuilderTestMatchingScreen());
      CHECK(matching->Rules(KeyedRuleBucket::Class, Atom(u8"a")));
      // The layers in them, nested in style rules too, are declared only then.
      CHECK(matching->CascadeLayerPriorityFor(RuleSetBuilderTestClassRule(*matching, u8"b"))
            < RuleSet::CascadeLayerPriorityForUnlayered);
      CHECK(matching->CascadeLayerPriorityFor(RuleSetBuilderTestClassRule(*matching, u8"d"))
            > matching->CascadeLayerPriorityFor(RuleSetBuilderTestClassRule(*matching, u8"b")));
    }

    SECTION("A changed result means building the rule set again")
    {
      auto sheet = ParseSheet(u8"@media (min-width: 1px) { .a {} } @media screen { .b {} }");
      auto ruleSet = RuleSet::Create();
      (void)RuleSetBuilderTestAdd(*ruleSet, *sheet);
      CHECK(ruleSet->HasViewportDependentMediaQueries());
      CHECK_FALSE(ruleSet->MediaQueryResultsChanged(RuleSetBuilderTestScreen()));
      CHECK(ruleSet->MediaQueryResultsChanged(RuleSetBuilderTestMatchingScreen()));
    }

    SECTION("Media types can't change")
    {
      auto sheet = ParseSheet(u8"@media screen { .b {} }");
      auto ruleSet = RuleSet::Create();
      (void)RuleSetBuilderTestAdd(*ruleSet, *sheet);
      CHECK_FALSE(ruleSet->HasViewportDependentMediaQueries());
      CHECK_FALSE(ruleSet->MediaQueryResultsChanged(RuleSetBuilderTestMatchingScreen()));
    }
  }

  TEST_CASE("RuleSetBuilder: at-rules to register come in layer order",
            "[Style][RuleSetBuilder][css-cascade-5:layering]")
  {
    auto ruleSet = RuleSet::Create();
    auto first = ParseSheet(u8"@layer a, b; @keyframes k1 {} @layer b { @keyframes k2 {} }"
                            u8"@layer a { @keyframes k3 {} }");
    CHECK(RuleSetBuilderTestKeyframesNames(RuleSetBuilderTestAdd(*ruleSet, *first))
          == List<std::string> {"k3", "k2", "k1"});

    // Earlier ones from layers above the new ones come again after them, to keep winning.
    auto second = ParseSheet(u8"@layer a { @keyframes k4 {} }");
    CHECK(RuleSetBuilderTestKeyframesNames(RuleSetBuilderTestAdd(*ruleSet, *second))
          == List<std::string> {"k4", "k2", "k1"});

    // Nothing new, nothing to register.
    auto third = ParseSheet(u8".x {}");
    CHECK(RuleSetBuilderTestAdd(*ruleSet, *third).empty());
  }

  TEST_CASE("RuleSetBuilder: adding to a rule set keeps its layers", "[Style][RuleSetBuilder]")
  {
    auto ruleSet = RuleSet::Create();
    auto first = ParseSheet(u8"@layer a, b; @layer a { .a {} }");
    auto second = ParseSheet(u8"@layer b { .b {} } @layer a { .a2 {} } @layer c { .c {} }");
    (void)RuleSetBuilderTestAdd(*ruleSet, *first);
    (void)RuleSetBuilderTestAdd(*ruleSet, *second);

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
    auto sheet = ParseSheet(u8"@position-try --p { top: 1px; } @position-try --p { top: 2px; }");
    auto ruleSet = RuleSet::Create();
    (void)RuleSetBuilderTestAdd(*ruleSet, *sheet);

    // The last one in document order wins.
    auto rule = ruleSet->PositionTryRuleForName(Atom(u8"--p"));
    REQUIRE(rule);
    CHECK(static_cast<const void *>(rule.get()) == static_cast<const void *>(sheet->ChildRules()[1].get()));
    CHECK_FALSE(ruleSet->PositionTryRuleForName(Atom(u8"--q")));
  }
}
