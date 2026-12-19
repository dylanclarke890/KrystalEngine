#include "Krystal.Web/CSS/Resolution/Rules/TreeScopeRuleSets.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/CSS/Animations/KeyframesRule.hpp"
#include "Krystal.Web/CSS/Cascade/DeclarationOrigin.hpp"
#include "Krystal.Web/CSS/Conditional/ContainerQuery.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRule.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSetBuilder.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordLookup.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include <algorithm>

namespace krys::web::css
{
  namespace
  {
    /// @brief A rule set of the rules of @p features, or none without any.
    KRYS_NODISCARD RefPtr<RuleSet> RuleSetOf(const List<RuleFeature> &features) noexcept
    {
      if (features.empty())
      {
        return nullptr;
      }
      auto ruleSet = RuleSet::Create();
      for (auto &feature : features)
      {
        ruleSet->AddRule(*feature.StyleRule, feature.SelectorIndex, feature.SelectorListIndex);
      }
      ruleSet->ShrinkToFit();
      return ruleSet;
    }

    /// @brief The invalidation rule sets for @p key: its features' rules in one rule set per match element
    /// and negation, built the first time they're asked for.
    template <typename TCache, typename TFeatures, typename TKey>
    const List<InvalidationRuleSet> *InvalidationRuleSetsFor(TCache &cache, const TFeatures &featureMap,
                                                             const TKey &key) noexcept
    {
      if (auto it = cache.find(key); it != cache.end())
      {
        return it->second.get();
      }
      auto &cached = cache[key];
      auto features = featureMap.find(key);
      if (features == featureMap.end())
      {
        return nullptr;
      }

      using Feature = remove_cvref_t<decltype(features->second->front())>;
      constexpr bool hasInvalidationSelectors = SameType<Feature, RuleFeatureWithInvalidationSelector>;

      struct Group
      {
        Ref<RuleSet> Rules;
        List<const SelectorList *> Selectors;
        MatchElement Match;
        IsNegation Negation;
      };

      List<Group> groups;
      for (auto &feature : *features->second)
      {
        auto group = std::ranges::find_if(
          groups, [&](const Group &group)
          { return group.Match == feature.MatchElement && group.Negation == feature.IsNegation; });
        if (group == groups.end())
        {
          groups.push_back(
            {.Rules = RuleSet::Create(), .Match = feature.MatchElement, .Negation = feature.IsNegation});
          group = groups.end() - 1;
        }
        group->Rules->AddRule(*feature.StyleRule, feature.SelectorIndex, feature.SelectorListIndex);

        if constexpr (hasInvalidationSelectors)
        {
          // Repeats are usually close together, so only the last few are compared.
          constexpr size_t recentCount = 8;
          auto &selectors = group->Selectors;
          auto recent =
            std::ranges::subrange(selectors.end() - std::min(selectors.size(), recentCount), selectors.end());
          if (std::ranges::none_of(recent, [&](const SelectorList *selector)
                                   { return *selector == feature.InvalidationSelector; }))
          {
            selectors.push_back(&feature.InvalidationSelector);
          }
        }
      }

      cached = CreateUnique<List<InvalidationRuleSet>>();
      for (auto &group : groups)
      {
        group.Rules->ShrinkToFit();
        cached->push_back({.RuleSet = krys::move(group.Rules),
                           .InvalidationSelectors = SelectorList::Join(group.Selectors),
                           .MatchElement = group.Match,
                           .IsNegation = group.Negation});
      }
      return cached.get();
    }
  }

  TreeScopeRuleSets::TreeScopeRuleSets(StyleResolver &resolver) noexcept
      : _resolver(resolver), _authorRules(RuleSet::Create())
  {
  }

  TreeScopeRuleSets::~TreeScopeRuleSets() noexcept
  {
    krys_assert(!_isInvalidatingStyleWithRuleSets);
  }

  RuleSet *TreeScopeRuleSets::UserAgentMediaRules() const noexcept
  {
    auto &userAgentRules = UserAgentRules::Singleton();
    if (!_userAgentMediaRules || _userAgentMediaRulesVersion != userAgentRules.Version())
    {
      // Like author sheets, these are evaluated for the document.
      _userAgentMediaRulesVersion = userAgentRules.Version();
      _userAgentMediaRules = RuleSet::Create();
      RuleSetBuilder builder(*_userAgentMediaRules, _resolver.MediaQueryEvaluator());
      builder.AddSheet(userAgentRules.DocumentMediaRules());
      auto atRules = builder.Finish();
      krys_debug_assert_msg(atRules.empty(), "The user agent sheets have no at-rules under @media.");
    }
    return _userAgentMediaRules.get();
  }

  RuleSet *TreeScopeRuleSets::RulesForOrigin(DeclarationOrigin origin) noexcept
  {
    switch (origin)
    {
      case DeclarationOrigin::Author:    return &*_authorRules;
      case DeclarationOrigin::User:      return nullptr;
      case DeclarationOrigin::UserAgent: return UserAgentMediaRules();
    }
    krys_debug_assert(false);
    return nullptr;
  }

  SmallList<RuleSet *, 2> TreeScopeRuleSets::RuleSets() const noexcept
  {
    return {&*_authorRules, UserAgentMediaRules()};
  }

  void TreeScopeRuleSets::ResetAuthorRules() noexcept
  {
    _isAuthorStyleDefined = true;
    _authorRules = RuleSet::Create();
    _shadowTreeCounterStyles.ClearAuthorCounterStyles();
  }

  void TreeScopeRuleSets::ResetUserAgentMediaRules() noexcept
  {
    _userAgentMediaRules = nullptr;
  }

  bool TreeScopeRuleSets::HasViewportDependentMediaQueries() const noexcept
  {
    return std::ranges::any_of(RuleSets(), &RuleSet::HasViewportDependentMediaQueries);
  }

  bool TreeScopeRuleSets::HasContainerQueries() const noexcept
  {
    return std::ranges::any_of(RuleSets(), &RuleSet::HasContainerQueries);
  }

  bool TreeScopeRuleSets::HasScopeRules() const noexcept
  {
    return std::ranges::any_of(RuleSets(), &RuleSet::HasScopeRules);
  }

  bool TreeScopeRuleSets::MediaQueryResultsChanged(const mq::MediaQueryEvaluator &evaluator) noexcept
  {
    return std::ranges::any_of(RuleSets(), [&](const RuleSet *ruleSet)
                               { return ruleSet->MediaQueryResultsChanged(evaluator); });
  }

  void TreeScopeRuleSets::AppendAuthorStyleSheets(Span<const RefPtr<CSSStyleSheet>> styleSheets,
                                                  const mq::MediaQueryEvaluator &mediaQueryEvaluator) noexcept
  {
    // Shrinking copies every bucket, so only a rule set built from scratch is shrunk; one appended to keeps
    // its spare capacity for the next append.
    auto shrinkToFit =
      _authorRules->RuleCount() ? RuleSetBuilder::ShrinkToFit::No : RuleSetBuilder::ShrinkToFit::Yes;
    RuleSetBuilder builder(*_authorRules, mediaQueryEvaluator);
    CSSStyleSheet *previous = nullptr;
    for (auto &sheet : styleSheets)
    {
      krys_debug_assert(!sheet->Disabled());
      // Pages can repeat the same <style> many times over; a repeat right after itself adds nothing.
      bool repeatsPrevious = previous && &previous->Contents() == &sheet->Contents()
                             && previous->MediaQueries().empty() && sheet->MediaQueries().empty();
      if (repeatsPrevious)
      {
        continue;
      }
      builder.AddSheet(sheet->Contents(), sheet->MediaQueries());
      previous = sheet.get();
    }
    RegisterAtRules(builder.Finish(shrinkToFit));
    CollectFeatures();
  }

  void TreeScopeRuleSets::RegisterAtRules(const List<Ref<Rule>> &atRules) noexcept
  {
    bool isShadowTree = _resolver.GetScopeType() == StyleResolver::ScopeType::ShadowTree;
    auto &document = _resolver.Document();
    for (auto &atRule : atRules)
    {
      if (auto *fontFaceRule = DynamicDowncast<FontFaceRule>(*atRule))
      {
        document.GetFontSelector().AddFontFaceRule(*fontFaceRule, false);
        _resolver.InvalidateMatchedDeclarationsCache();
      }
      else if (auto *fontPaletteValuesRule = DynamicDowncast<FontPaletteValuesRule>(*atRule))
      {
        document.GetFontSelector().AddFontPaletteValuesRule(*fontPaletteValuesRule);
        _resolver.InvalidateMatchedDeclarationsCache();
      }
      else if (auto *fontFeatureValuesRule = DynamicDowncast<FontFeatureValuesRule>(*atRule))
      {
        document.GetFontSelector().AddFontFeatureValuesRule(*fontFeatureValuesRule);
        _resolver.InvalidateMatchedDeclarationsCache();
      }
      else if (auto *keyframesRule = DynamicDowncast<KeyframesRule>(*atRule))
      {
        _resolver.AddKeyframeStyle(ShareRef(*keyframesRule));
      }
      else if (auto *counterStyleRule = DynamicDowncast<CounterStyleRule>(*atRule))
      {
        // Counter style names are tree-scoped: a shadow tree's are its own.
        // @see https://drafts.csswg.org/css-scoping/#shadow-names
        auto &registry =
          isShadowTree ? _shadowTreeCounterStyles : document.TreeScopeStyle().GetCounterStyleRegistry();
        registry.AddCounterStyle(counterStyleRule->Descriptors());
      }
      else if (auto *propertyRule = DynamicDowncast<PropertyRule>(*atRule))
      {
        // "A @property is invalid if it occurs in a stylesheet inside of a shadow tree, and must be ignored."
        // @see https://drafts.css-houdini.org/css-properties-values-api/#at-property-rule
        if (!isShadowTree)
        {
          document.TreeScopeStyle().GetCustomPropertyRegistry().RegisterFromStylesheet(
            propertyRule->GetDescriptor());
        }
      }
    }
  }

  void TreeScopeRuleSets::CollectFeatures() const noexcept
  {
    krys_assert(!_isInvalidatingStyleWithRuleSets);

    auto &userAgentRules = UserAgentRules::Singleton();
    _featuresUserAgentVersion = userAgentRules.Version();
    _features.Clear();
    _features.Add(userAgentRules.ScreenRules().Features());
    for (auto *ruleSet : RuleSets())
    {
      _features.Add(ruleSet->Features());
    }
    for (auto &attributeName : _contentAttributeNames)
    {
      _features.RegisterContentAttribute(attributeName);
    }
    _features.ShrinkToFit();

    _caches = {};
    _caches.ScopeBreakingHasRules = RuleSetOf(_features.ScopeBreakingHasPseudoClassRules);
  }

  void TreeScopeRuleSets::RegisterContentAttribute(const CSSOMStringAtom &attributeName) noexcept
  {
    if (_contentAttributeNames.insert(attributeName).second)
    {
      _features.RegisterContentAttribute(attributeName);
    }
  }

  const List<InvalidationRuleSet> *
    TreeScopeRuleSets::IdInvalidationRuleSets(const CSSOMStringAtom &id) const noexcept
  {
    return InvalidationRuleSetsFor(_caches.IdRules, _features.IdRules, id);
  }

  const List<InvalidationRuleSet> *
    TreeScopeRuleSets::ClassInvalidationRuleSets(const CSSOMStringAtom &className) const noexcept
  {
    return InvalidationRuleSetsFor(_caches.ClassRules, _features.ClassRules, className);
  }

  const List<InvalidationRuleSet> *
    TreeScopeRuleSets::AttributeInvalidationRuleSets(const CSSOMStringAtom &attributeName) const noexcept
  {
    return InvalidationRuleSetsFor(_caches.AttributeRules, _features.AttributeRules, attributeName);
  }

  const List<InvalidationRuleSet> *TreeScopeRuleSets::PseudoClassInvalidationRuleSets(
    const PseudoClassInvalidationKey &pseudoClassKey) const noexcept
  {
    return InvalidationRuleSetsFor(_caches.PseudoClassRules, _features.PseudoClassRules, pseudoClassKey);
  }

  const List<InvalidationRuleSet> *TreeScopeRuleSets::HasPseudoClassInvalidationRuleSets(
    const PseudoClassInvalidationKey &key) const noexcept
  {
    return InvalidationRuleSetsFor(_caches.HasPseudoClassRules, _features.HasPseudoClassRules, key);
  }

  const HashSet<CSSOMStringAtom> &
    TreeScopeRuleSets::CustomPropertyNamesInStyleContainerQueries() const noexcept
  {
    auto &names = _caches.CustomPropertyNamesInStyleContainerQueries;
    if (!names)
    {
      names.emplace();
      for (auto &rule : _authorRules->ContainerQueryRules())
      {
        for (const auto &query : rule->ContainerQueries())
        {
          mq::TraverseFeatures(query.Condition,
                               [&](const mq::Feature &feature)
                               {
                                 if (IsCustomPropertyName(feature.Name.View()))
                                 {
                                   names->insert(feature.Name);
                                 }
                               });
        }
      }
    }
    return *names;
  }

  SelectorsForStyleAttribute TreeScopeRuleSets::GetSelectorsForStyleAttribute() const noexcept
  {
    auto &cached = _caches.SelectorsForStyleAttribute;
    if (!cached)
    {
      auto *ruleSets = AttributeInvalidationRuleSets(u8"style");
      if (!ruleSets)
      {
        cached = SelectorsForStyleAttribute::None;
      }
      else if (std::ranges::all_of(*ruleSets, [](const InvalidationRuleSet &ruleSet)
                                   { return ruleSet.MatchElement == MatchElement::Subject; }))
      {
        cached = SelectorsForStyleAttribute::SubjectPositionOnly;
      }
      else
      {
        cached = SelectorsForStyleAttribute::NonSubjectPosition;
      }
    }
    return *cached;
  }
}
