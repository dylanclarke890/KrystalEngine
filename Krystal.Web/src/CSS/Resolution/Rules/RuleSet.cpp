#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/Selectors/Selector.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorList.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include <algorithm>

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD bool IsPseudoClass(const Selector &component, SelectorPseudoClass pseudoClass) noexcept
    {
      return component.Match() == SelectorMatch::PseudoClass && component.PseudoClass() == pseudoClass;
    }

    /// @brief Whether `:host` in @p rightmost's complex selector, or in a selector argument, is in the
    /// leftmost of several compound selectors, as in `:host .a`: it then matches the host while an element
    /// of its shadow tree is matched.
    KRYS_NODISCARD bool HostMatchesFromShadowTree(const Selector &rightmost) noexcept
    {
      bool severalCompounds = false;
      bool hostInCompound = false;
      for (const auto *component = &rightmost; component;
           component = component->PrecedingComplexSelectorComponent())
      {
        if (IsPseudoClass(*component, SelectorPseudoClass::Host))
        {
          hostInCompound = true;
        }
        if (const auto *arguments = component->SubSelectors();
            arguments && std::ranges::any_of(*arguments, HostMatchesFromShadowTree))
        {
          return true;
        }
        if (component->PrecedingComplexSelectorComponent()
            && component->Relation() != SelectorRelation::Compounding)
        {
          severalCompounds = true;
          hostInCompound = false;
        }
      }
      return severalCompounds && hostInCompound;
    }

    /// @brief Whether a selector of @p arguments, or of their own arguments, has `:host` or `:scope` as its
    /// rightmost component.
    KRYS_NODISCARD bool ArgumentsHaveHostOrScopeSubject(const SelectorList *arguments) noexcept
    {
      return arguments
             && std::ranges::any_of(*arguments,
                                    [](const Selector &selector)
                                    {
                                      return selector.IsHostPseudoClass() || selector.IsScopePseudoClass()
                                             || ArgumentsHaveHostOrScopeSubject(selector.SubSelectors());
                                    });
    }

    /// @brief Whether an attribute selector can key a bucket. Elements don't keep `style` and animated SVG
    /// attributes up to date until asked, so matching doesn't look up buckets by them.
    KRYS_NODISCARD bool HasAttributeBucket(const Selector &attributeSelector) noexcept
    {
      const auto &name = attributeSelector.Attribute();
      return name.LocalNameLower().View() != u8"style"
             && SVGElement::AnimatableAttributeForName(name.LocalName().View()) == dom::NullQualifiedName();
    }

    KRYS_NODISCARD bool IsAttributeSelector(const Selector &component) noexcept
    {
      switch (component.Match())
      {
        case SelectorMatch::AttributeEquals:
        case SelectorMatch::AttributeExists:
        case SelectorMatch::AttributeIncludes:
        case SelectorMatch::AttributeDash:
        case SelectorMatch::AttributeSubstring:
        case SelectorMatch::AttributePrefix:
        case SelectorMatch::AttributeSuffix:    return true;
        default:                                return false;
      }
    }

    /// @brief The components of a subject that can choose its bucket, in the order they're preferred.
    struct SubjectBuckets
    {
      const Selector *Cue {nullptr};
      const Selector *Slotted {nullptr};
      const Selector *Part {nullptr};
      const Selector *UserAgentPart {nullptr};
      const Selector *Host {nullptr};
      const Selector *Id {nullptr};
      const Selector *Class {nullptr};
      size_t ClassRuleCount {0};
      const Selector *Attribute {nullptr};
      const Selector *Link {nullptr};
      const Selector *Focus {nullptr};
      const Selector *FocusVisible {nullptr};
      const Selector *Root {nullptr};
      const Selector *Tag {nullptr};
    };
  }

  RuleSet::RuleSet() noexcept = default;

  RuleSet::~RuleSet() noexcept = default;

  Ref<RuleSet> RuleSet::Create() noexcept
  {
    return AdoptRef(*new RuleSet);
  }

  void RuleSet::AddRule(const StyleRule &rule, uint32 selectorIndex, uint32 selectorListIndex) noexcept
  {
    AddRule(rule, selectorIndex, selectorListIndex, {}, {}, nullptr);
  }

  RuleContextId RuleSet::ContextIdFor(RuleContext context) noexcept
  {
    if (context == RuleContext {})
    {
      return 0;
    }
    if (_ruleContexts.back() != context)
    {
      _ruleContexts.push_back(context);
    }
    return static_cast<RuleContextId>(_ruleContexts.size() - 1);
  }

  void RuleSet::AddRule(const StyleRule &rule, uint32 selectorIndex, uint32 selectorListIndex,
                        EnumSet<UsedRuleType> usedRuleTypes, RuleContext context,
                        RuleFeatureSet::CollectionContext *featureCollectionContext) noexcept
  {
    RuleEntry entry(rule, selectorIndex, selectorListIndex, _ruleCount, ContextIdFor(context), usedRuleTypes);
    ++_ruleCount;

    if (featureCollectionContext)
    {
      _features.CollectFeatures(*featureCollectionContext, entry, ScopeRulesFor(entry));
    }
    if (!_hasHostPseudoClassRulesMatchingInShadowTree)
    {
      _hasHostPseudoClassRulesMatchingInShadowTree = HostMatchesFromShadowTree(*entry.Selector());
    }
    AddToBucket(krys::move(entry));
  }

  void RuleSet::AddToBucket(RuleEntry entry) noexcept
  {
    auto &classRules = _keyedRules[static_cast<size_t>(KeyedRuleBucket::Class)];
    auto classRuleCount = [&](const CSSOMStringAtom &name) -> size_t
    {
      auto it = classRules.find(name);
      return it == classRules.end() ? 0 : it->second.size();
    };

    // Look at the subject's components, stopping at the first combinator.
    SubjectBuckets subject;
    for (const auto *component = entry.Selector(); component;
         component = component->Relation() == SelectorRelation::Compounding
                       ? component->PrecedingComplexSelectorComponent()
                       : nullptr)
    {
      switch (component->Match())
      {
        case SelectorMatch::Id: subject.Id = component; break;
        case SelectorMatch::Class:
          // The class with the fewest rules so far keeps buckets even; one with none can't be beaten.
          if (!subject.Class
              || (subject.ClassRuleCount && classRuleCount(component->Value()) < subject.ClassRuleCount))
          {
            subject.Class = component;
            subject.ClassRuleCount = classRuleCount(component->Value());
          }
          break;
        case SelectorMatch::Type:
          if (component->TagQualifiedName().LocalName() != dom::StarAtom())
          {
            subject.Tag = component;
          }
          break;
        case SelectorMatch::PseudoElement:
          switch (component->PseudoElement())
          {
            case SelectorPseudoElement::Cue:           subject.Cue = component; break;
            case SelectorPseudoElement::Slotted:       subject.Slotted = component; break;
            case SelectorPseudoElement::Part:          subject.Part = component; break;
            case SelectorPseudoElement::UserAgentPart: subject.UserAgentPart = component; break;
            default:                                   break;
          }
          break;
        case SelectorMatch::PseudoClass:
          switch (component->PseudoClass())
          {
            case SelectorPseudoClass::Link:
            case SelectorPseudoClass::Visited:
            case SelectorPseudoClass::AnyLink:      subject.Link = component; break;
            case SelectorPseudoClass::Focus:        subject.Focus = component; break;
            case SelectorPseudoClass::FocusVisible: subject.FocusVisible = component; break;
            case SelectorPseudoClass::Root:         subject.Root = component; break;
            case SelectorPseudoClass::Host:         subject.Host = component; break;
            case SelectorPseudoClass::Scope:        _hasHostOrScopePseudoClassRulesInUniversalBucket = true; break;
            default:
              if (ArgumentsHaveHostOrScopeSubject(component->SubSelectors()))
              {
                _hasHostOrScopePseudoClassRulesInUniversalBucket = true;
              }
              break;
          }
          break;
        default:
          if (IsAttributeSelector(*component) && HasAttributeBucket(*component))
          {
            subject.Attribute = component;
          }
          break;
      }
    }

    auto add = [&](RuleBucket bucket)
    {
      _rules[static_cast<size_t>(bucket)].push_back(krys::move(entry));
    };
    auto addKeyed = [&](KeyedRuleBucket bucket, const CSSOMStringAtom &key)
    {
      if (key != null)
      {
        _keyedRules[static_cast<size_t>(bucket)][key].push_back(entry);
      }
    };

    // The selector filter holds the ancestors in the element's own tree, so it can't reject selectors that
    // match across shadow boundaries.
    if (subject.Cue)
    {
      add(RuleBucket::Cue);
    }
    else if (subject.Slotted)
    {
      entry.DisableAncestorFilter();
      add(RuleBucket::Slotted);
    }
    else if (subject.Part)
    {
      entry.DisableAncestorFilter();
      add(RuleBucket::Part);
    }
    else if (subject.UserAgentPart)
    {
      entry.DisableAncestorFilter();
      addKeyed(KeyedRuleBucket::UserAgentPart, subject.UserAgentPart->Value());
      // FIXME: Clone `::cue` rules into rules for the cue background box (`::-internal-cue-background`), once
      // there are WebVTT cues.
    }
    else if (subject.Host)
    {
      add(RuleBucket::Host);
    }
    else if (subject.Id)
    {
      addKeyed(KeyedRuleBucket::Id, subject.Id->Value());
    }
    else if (subject.Class)
    {
      addKeyed(KeyedRuleBucket::Class, subject.Class->Value());
    }
    else if (subject.Attribute)
    {
      addKeyed(KeyedRuleBucket::AttributeName, subject.Attribute->Attribute().LocalName());
      addKeyed(KeyedRuleBucket::AttributeNameLowercase, subject.Attribute->Attribute().LocalNameLower());
    }
    else if (subject.Link)
    {
      add(RuleBucket::Link);
    }
    else if (subject.Focus)
    {
      add(RuleBucket::Focus);
    }
    else if (subject.FocusVisible)
    {
      add(RuleBucket::FocusVisible);
    }
    else if (subject.Root)
    {
      add(RuleBucket::Root);
    }
    else if (subject.Tag)
    {
      addKeyed(KeyedRuleBucket::TagName, subject.Tag->TagQualifiedName().LocalName());
      addKeyed(KeyedRuleBucket::TagNameLowercase, subject.Tag->TagLocalNameLower());
    }
    else
    {
      add(RuleBucket::Universal);
    }
  }

  void RuleSet::ShrinkToFit() noexcept
  {
    auto shrink = [](RuleEntryList &rules)
    {
      if (rules.capacity() != rules.size())
      {
        RuleEntryList shrunk(rules.begin(), rules.end());
        rules.swap(shrunk);
      }
    };
    for (auto &bucket : _keyedRules)
    {
      for (auto &[key, rules] : bucket)
      {
        shrink(rules);
      }
    }
    for (auto &rules : _rules)
    {
      shrink(rules);
    }

    _features.ShrinkToFit();
    _ruleContexts.shrink_to_fit();
    _cascadeLayers.shrink_to_fit();
    _containerRules.shrink_to_fit();
    _scopeRules.shrink_to_fit();
    _layeredAtRules.shrink_to_fit();
    _changeableMediaQueries.shrink_to_fit();
  }

  bool RuleSet::MediaQueryResultsChanged(const mq::MediaQueryEvaluator &evaluator) const noexcept
  {
    return std::ranges::any_of(_changeableMediaQueries, [&](const EvaluatedMediaQuery &query)
                               { return evaluator.Evaluate(query.Queries) != query.Result; });
  }

  SmallList<const cq::ContainerQueryList *, 4>
    RuleSet::ContainerQueriesFor(const RuleEntry &entry) const noexcept
  {
    SmallList<const cq::ContainerQueryList *, 4> queries;
    for (auto id = _ruleContexts[entry.ContextId()].ContainerRule; id; id = _containerRules[id - 1].Parent)
    {
      queries.push_back(&_containerRules[id - 1].Rule->ContainerQueries());
    }
    return queries;
  }

  List<Ref<const ContainerRule>> RuleSet::ContainerQueryRules() const noexcept
  {
    List<Ref<const ContainerRule>> rules;
    rules.reserve(_containerRules.size());
    for (auto &containerRule : _containerRules)
    {
      rules.push_back(containerRule.Rule);
    }
    return rules;
  }

  SmallList<const ScopeRule *, 4> RuleSet::ScopeRulesFor(const RuleEntry &entry) const noexcept
  {
    SmallList<const ScopeRule *, 4> scopes;
    for (auto id = _ruleContexts[entry.ContextId()].ScopeRule; id; id = _scopeRules[id - 1].Parent)
    {
      scopes.push_back(&*_scopeRules[id - 1].Rule);
    }
    std::ranges::reverse(scopes);
    return scopes;
  }

  RefPtr<const PositionTryRule> RuleSet::PositionTryRuleForName(const CSSOMStringAtom &name) const noexcept
  {
    auto it = _positionTryRules.find(name);
    return it == _positionTryRules.end() ? nullptr : it->second;
  }
}
