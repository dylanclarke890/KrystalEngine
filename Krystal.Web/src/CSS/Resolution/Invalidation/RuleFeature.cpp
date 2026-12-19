#include "Krystal.Web/CSS/Resolution/Invalidation/RuleFeature.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleEntry.hpp"
#include "Krystal.Web/CSS/Selectors/Selector.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorList.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"

namespace krys::web::css
{
  namespace
  {
    /// @brief Whether @p matchElement is for an element in the same list of siblings as the subject, or
    /// reached through a shadow boundary, rather than an ancestor of the subject.
    KRYS_NODISCARD bool IsAtSubjectLevel(MatchElement matchElement) noexcept
    {
      switch (matchElement)
      {
        case MatchElement::Subject:
        case MatchElement::DirectSibling:
        case MatchElement::IndirectSibling:
        case MatchElement::AnySibling:
        case MatchElement::Host:
        case MatchElement::HostChild:       return true;
        default:                            return false;
      }
    }

    /// @brief The match element of the compound selector left of @p relation, given @p right's for the one
    /// right of it, outside `:has()`.
    KRYS_NODISCARD MatchElement AcrossCombinator(MatchElement right, SelectorRelation relation) noexcept
    {
      krys_debug_assert(!IsHasPseudoClassMatchElement(right));
      bool atSubjectLevel = IsAtSubjectLevel(right);
      switch (relation)
      {
        case SelectorRelation::Compounding:          return right;
        case SelectorRelation::ShadowDescendant:
        case SelectorRelation::ShadowPartDescendant: return MatchElement::Host;
        case SelectorRelation::ShadowSlotted:        return MatchElement::HostChild;
        case SelectorRelation::Descendant:           return MatchElement::Ancestor;
        case SelectorRelation::Child:                return atSubjectLevel ? MatchElement::Parent : MatchElement::Ancestor;
        case SelectorRelation::NextSibling:
        case SelectorRelation::SubsequentSibling:
          if (!atSubjectLevel)
          {
            return right == MatchElement::Parent ? MatchElement::ParentSibling
                                                 : MatchElement::AncestorSibling;
          }
          if (right == MatchElement::AnySibling)
          {
            return MatchElement::AnySibling;
          }
          // Only the subject's own previous sibling is a direct one; past another sibling it could be any.
          return relation == SelectorRelation::NextSibling && right == MatchElement::Subject
                   ? MatchElement::DirectSibling
                   : MatchElement::IndirectSibling;
      }
      krys_debug_assert(false);
      return right;
    }

    /// @brief As `AcrossCombinator()`, inside a `:has()` argument, where only combinators in a selector
    /// argument (@p inSelectorArgument) can reach outside the argument.
    KRYS_NODISCARD MatchElement AcrossCombinatorInHas(MatchElement right, SelectorRelation relation,
                                                      CanBreakScope inSelectorArgument) noexcept
    {
      krys_debug_assert(IsHasPseudoClassMatchElement(right));
      if (inSelectorArgument == CanBreakScope::No)
      {
        return right;
      }
      switch (relation)
      {
        case SelectorRelation::Child:
          // In `:has(> :is(.a > .b))`, `.a` is the anchor's child at most, still inside.
          return right == MatchElement::HasChild ? right : MatchElement::HasScopeBreaking;
        case SelectorRelation::Descendant: return MatchElement::HasScopeBreaking;
        case SelectorRelation::NextSibling:
        case SelectorRelation::SubsequentSibling:
          // In `:has(~ :is(.a ~ .b))`, `.a` can be a sibling before the anchor too.
          if (right == MatchElement::HasSibling)
          {
            return MatchElement::HasAnySibling;
          }
          return right == MatchElement::HasNonSubject ? MatchElement::HasScopeBreaking : right;
        default: return right;
      }
    }

    /// @brief The match element of a selector argument @p argument of @p pseudo, given @p outer for the
    /// compound selector @p pseudo is in.
    KRYS_NODISCARD MatchElement InArgument(MatchElement outer, const Selector &pseudo,
                                           const Selector &argument) noexcept
    {
      if (pseudo.Match() == SelectorMatch::PseudoElement)
      {
        return pseudo.PseudoElement() == SelectorPseudoElement::Slotted ? MatchElement::Host : outer;
      }
      if (pseudo.Match() != SelectorMatch::PseudoClass)
      {
        return outer;
      }
      switch (pseudo.PseudoClass())
      {
        // An element's position among its siblings depends on all of them.
        case SelectorPseudoClass::NthChild:
        case SelectorPseudoClass::NthLastChild:
          switch (outer)
          {
            case MatchElement::Parent:   return MatchElement::ParentAnySibling;
            case MatchElement::Ancestor: return MatchElement::AncestorAnySibling;
            default:                     return MatchElement::AnySibling;
          }
        case SelectorPseudoClass::Host: return MatchElement::Host;
        case SelectorPseudoClass::Has:
        {
          auto inHas = ComputeHasPseudoClassMatchElement(argument);
          if (outer == MatchElement::Subject)
          {
            return inHas;
          }
          if (inHas == MatchElement::HasChild && outer == MatchElement::Parent)
          {
            return MatchElement::HasChildParent;
          }
          if (inHas == MatchElement::HasChild && outer == MatchElement::Ancestor)
          {
            return MatchElement::HasChildAncestor;
          }
          if (inHas == MatchElement::HasDescendant && outer == MatchElement::Parent)
          {
            return MatchElement::HasDescendantParent;
          }
          return MatchElement::HasNonSubject;
        }
        default: return outer;
      }
    }

    /// @brief The key for @p pseudoClass in the compound selector @p component is in: by its id, else an
    /// attribute, else a class, else its type, else none.
    KRYS_NODISCARD PseudoClassInvalidationKey KeyForCompound(SelectorPseudoClass pseudoClass,
                                                             const Selector &component) noexcept
    {
      CSSOMStringAtom attribute = null;
      CSSOMStringAtom className = null;
      CSSOMStringAtom tag = null;
      for (const auto *simple = component.LastInCompoundSelector(); simple;
           simple = simple->Relation() == SelectorRelation::Compounding
                      ? simple->PrecedingComplexSelectorComponent()
                      : nullptr)
      {
        switch (simple->Match())
        {
          case SelectorMatch::Id:
            return MakePseudoClassInvalidationKey(pseudoClass, InvalidationKeyType::Id, simple->Value());
          case SelectorMatch::Class:
            if (className == null)
            {
              className = simple->Value();
            }
            break;
          case SelectorMatch::Type: tag = simple->TagLocalNameLower(); break;
          default:
            if (simple->IsAttributeSelector()
                && !UnlikelyToHaveSelectorForAttribute(simple->Attribute().LocalNameLower()))
            {
              attribute = simple->Attribute().LocalNameLower();
            }
            break;
        }
      }
      if (!attribute.View().empty())
      {
        return MakePseudoClassInvalidationKey(pseudoClass, InvalidationKeyType::Attribute, attribute);
      }
      if (!className.View().empty())
      {
        return MakePseudoClassInvalidationKey(pseudoClass, InvalidationKeyType::Class, className);
      }
      if (!tag.View().empty() && tag != dom::StarAtom())
      {
        return MakePseudoClassInvalidationKey(pseudoClass, InvalidationKeyType::Tag, tag);
      }
      return MakePseudoClassInvalidationKey(pseudoClass, InvalidationKeyType::Universal);
    }

    /// @brief Walks one rule's selectors, recording each simple selector that invalidation looks up with its
    /// match element, then adds them to a feature set.
    class FeatureCollector
    {
      struct Found
      {
        const Selector *Simple;
        MatchElement Match;
        IsNegation Negation;
      };

      struct FoundHas
      {
        const Selector *Argument;
        MatchElement Match;
        IsNegation Negation;
        DoesBreakScope BreaksScope;
      };

      RuleFeatureSet &_features;
      List<Found> _ids;
      List<Found> _classes;
      List<Found> _attributes;
      List<Found> _pseudoClasses;
      List<FoundHas> _hasArguments;

    public:
      explicit FeatureCollector(RuleFeatureSet &features) noexcept : _features(features)
      {
      }

      /// @brief Collects @p rightmost's complex selector, whose subject has @p match.
      /// @return Whether a `:has()` argument in it reaches outside the argument.
      DoesBreakScope Collect(const Selector &rightmost, MatchElement match, IsNegation negation,
                             CanBreakScope inSelectorArgument) noexcept
      {
        auto breaksScope = DoesBreakScope::No;
        for (const auto *component = &rightmost; component;)
        {
          if (CollectComponent(*component, match, negation, inSelectorArgument) == DoesBreakScope::Yes)
          {
            breaksScope = DoesBreakScope::Yes;
          }

          const auto *left = component->PrecedingComplexSelectorComponent();
          if (!left)
          {
            break;
          }
          match = IsHasPseudoClassMatchElement(match)
                    ? AcrossCombinatorInHas(match, component->Relation(), inSelectorArgument)
                    : AcrossCombinator(match, component->Relation());
          if (match == MatchElement::HasAnySibling || match == MatchElement::HasScopeBreaking)
          {
            breaksScope = DoesBreakScope::Yes;
          }
          component = left;
        }
        return breaksScope;
      }

      void AddTo(const RuleEntry &entry) noexcept
      {
        auto add = [&](auto &map, const auto &key, auto &&...featureArguments)
        {
          auto &features = map[key];
          if (!features)
          {
            features = CreateUnique<remove_cvref_t<decltype(*features)>>();
          }
          features->emplace_back(entry, featureArguments...);
        };

        for (auto &[simple, match, negation] : _ids)
        {
          add(_features.IdRules, simple->Value(), match, negation);
          _features.SetUsesMatchElement(match);
        }
        for (auto &[simple, match, negation] : _classes)
        {
          add(_features.ClassRules, simple->Value(), match, negation);
          if (match == MatchElement::Host)
          {
            _features.ClassesAffectingHost.insert(simple->Value());
          }
          _features.SetUsesMatchElement(match);
        }
        for (auto &[simple, match, negation] : _attributes)
        {
          const auto &name = simple->Attribute().LocalNameLower();
          add(_features.AttributeRules, name, match, negation, SelectorList::CopySimple(*simple));
          if (match == MatchElement::Host)
          {
            _features.AttributesAffectingHost.insert(name);
          }
          _features.SetUsesMatchElement(match);
        }
        for (auto &[simple, match, negation] : _pseudoClasses)
        {
          add(_features.PseudoClassRules, KeyForCompound(simple->PseudoClass(), *simple), match, negation);
          if (match == MatchElement::Host)
          {
            _features.PseudoClassesAffectingHost.insert(simple->PseudoClass());
          }
          _features.PseudoClasses.insert(simple->PseudoClass());
          _features.SetUsesMatchElement(match);
        }
        for (auto &[argument, match, negation, breaksScope] : _hasArguments)
        {
          add(_features.HasPseudoClassRules, KeyForCompound(SelectorPseudoClass::Has, *argument), match,
              negation, SelectorList::CopyComplex(*argument));
          if (breaksScope == DoesBreakScope::Yes)
          {
            _features.ScopeBreakingHasPseudoClassRules.emplace_back(entry, match, negation);
          }
          _features.SetUsesMatchElement(match);
        }
      }

    private:
      DoesBreakScope CollectComponent(const Selector &component, MatchElement match, IsNegation negation,
                                      CanBreakScope inSelectorArgument) noexcept
      {
        switch (component.Match())
        {
          case SelectorMatch::Id:
            _features.IdsInRules.insert(component.Value());
            if (match == MatchElement::Parent || match == MatchElement::Ancestor)
            {
              _features.IdsMatchingAncestorsInRules.insert(component.Value());
            }
            else if (IsHasPseudoClassMatchElement(match) || match == MatchElement::AnySibling
                     || match == MatchElement::Host || match == MatchElement::HostChild)
            {
              _ids.push_back({&component, match, negation});
            }
            break;
          case SelectorMatch::Class: _classes.push_back({&component, match, negation}); break;
          case SelectorMatch::PseudoClass:
            if (IsLogicalCombinationPseudoClass(component.PseudoClass()))
            {
              // `:has(:is(.a .b))`: the argument's combinators can reach outside the `:has()` argument.
              if (IsHasPseudoClassMatchElement(match))
              {
                inSelectorArgument = CanBreakScope::Yes;
              }
            }
            else
            {
              _pseudoClasses.push_back({&component, match, negation});
            }
            break;
          // Selectors differing only in pseudo-elements are collected once; see CollectPseudoElements().
          case SelectorMatch::PseudoElement: break;
          default:
            if (component.IsAttributeSelector())
            {
              _features.AttributeLowercaseLocalNamesInRules.insert(component.Attribute().LocalNameLower());
              _features.AttributeLocalNamesInRules.insert(component.Attribute().LocalName());
              _attributes.push_back({&component, match, negation});
            }
            break;
        }

        const auto *arguments = component.SubSelectors();
        if (!arguments)
        {
          return DoesBreakScope::No;
        }
        bool isHas = component.Match() == SelectorMatch::PseudoClass
                     && component.PseudoClass() == SelectorPseudoClass::Has;
        auto argumentNegation = negation;
        if (component.Match() == SelectorMatch::PseudoClass
            && component.PseudoClass() == SelectorPseudoClass::Not)
        {
          argumentNegation = negation == IsNegation::Yes ? IsNegation::No : IsNegation::Yes;
        }
        auto breaksScope = DoesBreakScope::No;
        for (auto &argument : *arguments)
        {
          auto argumentMatch = InArgument(match, component, argument);
          auto argumentBreaksScope = Collect(argument, argumentMatch, argumentNegation, inSelectorArgument);
          if (isHas)
          {
            _hasArguments.push_back({&argument, argumentMatch, negation, argumentBreaksScope});
          }
          if (argumentBreaksScope == DoesBreakScope::Yes)
          {
            breaksScope = DoesBreakScope::Yes;
          }
        }
        return breaksScope;
      }
    };

    /// @brief Records the `::first-line` and `::first-letter` in @p rightmost's complex selector.
    void CollectPseudoElements(RuleFeatureSet &features, const Selector &rightmost) noexcept
    {
      for (const auto *component = &rightmost; component;
           component = component->PrecedingCompoundSelectorComponent())
      {
        if (component->Match() != SelectorMatch::PseudoElement)
        {
          continue;
        }
        if (component->PseudoElement() == SelectorPseudoElement::FirstLine)
        {
          features.UsesFirstLineRules = true;
        }
        else if (component->PseudoElement() == SelectorPseudoElement::FirstLetter)
        {
          features.UsesFirstLetterRules = true;
        }
      }
    }

    /// @brief Calls @p function with each map of rule features of @p a and the same map of @p b.
    template <typename TA, typename TB, typename TFunction>
    void ForEachFeatureMap(TA &a, TB &b, TFunction function) noexcept
    {
      function(a.IdRules, b.IdRules);
      function(a.ClassRules, b.ClassRules);
      function(a.AttributeRules, b.AttributeRules);
      function(a.PseudoClassRules, b.PseudoClassRules);
      function(a.HasPseudoClassRules, b.HasPseudoClassRules);
    }

    /// @brief Calls @p function with each set of names of @p a and the same set of @p b.
    template <typename TA, typename TB, typename TFunction>
    void ForEachNameSet(TA &a, TB &b, TFunction function) noexcept
    {
      function(a.IdsInRules, b.IdsInRules);
      function(a.IdsMatchingAncestorsInRules, b.IdsMatchingAncestorsInRules);
      function(a.AttributeLowercaseLocalNamesInRules, b.AttributeLowercaseLocalNamesInRules);
      function(a.AttributeLocalNamesInRules, b.AttributeLocalNamesInRules);
      function(a.ContentAttributeNamesInRules, b.ContentAttributeNamesInRules);
      function(a.ClassesAffectingHost, b.ClassesAffectingHost);
      function(a.AttributesAffectingHost, b.AttributesAffectingHost);
      function(a.PseudoClassesAffectingHost, b.PseudoClassesAffectingHost);
      function(a.PseudoClasses, b.PseudoClasses);
    }
  }

  bool IsHasPseudoClassMatchElement(MatchElement matchElement) noexcept
  {
    switch (matchElement)
    {
      case MatchElement::HasChild:
      case MatchElement::HasDescendant:
      case MatchElement::HasSibling:
      case MatchElement::HasSiblingDescendant:
      case MatchElement::HasAnySibling:
      case MatchElement::HasChildParent:
      case MatchElement::HasChildAncestor:
      case MatchElement::HasDescendantParent:
      case MatchElement::HasNonSubject:
      case MatchElement::HasScopeBreaking:     return true;
      default:                                 return false;
    }
  }

  MatchElement ComputeHasPseudoClassMatchElement(const Selector &hasSelector) noexcept
  {
    // Where the argument's rightmost compound is relative to the anchor, which is left of the leftmost.
    auto match = MatchElement::Subject;
    for (const auto *component = &hasSelector; component->PrecedingComplexSelectorComponent();
         component = component->PrecedingComplexSelectorComponent())
    {
      match = AcrossCombinator(match, component->Relation());
    }
    switch (match)
    {
      case MatchElement::Subject:
      case MatchElement::Parent:             return MatchElement::HasChild;
      case MatchElement::Ancestor:           return MatchElement::HasDescendant;
      case MatchElement::DirectSibling:
      case MatchElement::IndirectSibling:
      case MatchElement::AnySibling:         return MatchElement::HasSibling;
      case MatchElement::ParentSibling:
      case MatchElement::AncestorSibling:
      case MatchElement::ParentAnySibling:
      case MatchElement::AncestorAnySibling: return MatchElement::HasSiblingDescendant;
      default:                               krys_debug_assert(false); return MatchElement::HasChild;
    }
  }

  RuleFeature::RuleFeature(const RuleEntry &entry, css::MatchElement matchElement,
                           css::IsNegation isNegation) noexcept
      : StyleRule(ShareRefPtr(&entry.StyleRule())), SelectorIndex(static_cast<uint16>(entry.SelectorIndex())),
        SelectorListIndex(static_cast<uint16>(entry.SelectorListIndex())), MatchElement(matchElement),
        IsNegation(isNegation)
  {
  }

  RuleFeatureWithInvalidationSelector::RuleFeatureWithInvalidationSelector(
    const RuleEntry &entry, css::MatchElement matchElement, css::IsNegation isNegation,
    SelectorList invalidationSelector) noexcept
      : RuleFeature(entry, matchElement, isNegation), InvalidationSelector(krys::move(invalidationSelector))
  {
  }

  SelectorDeduplicationKey::SelectorDeduplicationKey(const css::Selector &selector) noexcept
      : Selector(&selector), CachedHash(HashComplexSelector(
                               selector, ComplexSelectorsEqualMode::IgnoreNonElementBackedPseudoElements))
  {
  }

  bool SelectorDeduplicationKey::operator==(const SelectorDeduplicationKey &other) const noexcept
  {
    return ComplexSelectorsEqual(*Selector, *other.Selector,
                                 ComplexSelectorsEqualMode::IgnoreNonElementBackedPseudoElements);
  }

  PseudoClassInvalidationKey MakePseudoClassInvalidationKey(SelectorPseudoClass pseudoClass,
                                                            InvalidationKeyType keyType,
                                                            const CSSOMStringAtom &keyString) noexcept
  {
    krys_debug_assert(keyType != InvalidationKeyType::Universal || keyString == dom::StarAtom());
    return {ToUnderlying(pseudoClass), static_cast<uint8>(keyType), keyString};
  }

  PseudoClassInvalidationKey MakePseudoClassInvalidationKey(SelectorPseudoClass pseudoClass,
                                                            InvalidationKeyType keyType) noexcept
  {
    return MakePseudoClassInvalidationKey(pseudoClass, keyType, dom::StarAtom());
  }

  bool UnlikelyToHaveSelectorForAttribute(const CSSOMStringAtom &name) noexcept
  {
    auto view = name.View();
    return view == u8"class" || view == u8"id" || view == u8"style";
  }

  void RuleFeatureSet::CollectFeatures(CollectionContext &collectionContext, const RuleEntry &entry,
                                       Span<const ScopeRule *const> scopeRules) noexcept
  {
    const auto &rightmost = *entry.Selector();
    FeatureCollector collector(*this);
    if (collectionContext.SelectorDeduplicationSet.insert(SelectorDeduplicationKey(rightmost)).second)
    {
      (void)collector.Collect(rightmost, MatchElement::Subject, IsNegation::No, CanBreakScope::No);
    }
    if (entry.CanMatchPseudoElement())
    {
      CollectPseudoElements(*this, rightmost);
    }

    // A scope's root and limits are matched as the subject (`:scope`) and as its ancestors.
    for (const auto *scopeRule : scopeRules)
    {
      for (const auto *selectors : {&scopeRule->ScopeStart(), &scopeRule->ScopeEnd()})
      {
        for (auto &selector : *selectors)
        {
          (void)collector.Collect(selector, MatchElement::Ancestor, IsNegation::No, CanBreakScope::No);
          (void)collector.Collect(selector, MatchElement::Subject, IsNegation::No, CanBreakScope::No);
        }
      }
    }

    if (entry.UsedRuleTypes().contains(UsedRuleType::StartingStyle))
    {
      HasStartingStyleRules = true;
    }
    collector.AddTo(entry);
  }

  void RuleFeatureSet::RegisterContentAttribute(const CSSOMStringAtom &attributeName) noexcept
  {
    ContentAttributeNamesInRules.insert(attributeName.ToASCIILower());
    AttributeLowercaseLocalNamesInRules.insert(attributeName);
    AttributeLocalNamesInRules.insert(attributeName);
  }

  void RuleFeatureSet::Add(const RuleFeatureSet &other) noexcept
  {
    ForEachFeatureMap(*this, other,
                      [](auto &map, const auto &otherMap)
                      {
                        for (auto &[key, features] : otherMap)
                        {
                          auto &into = map[key];
                          if (!into)
                          {
                            into = CreateUnique<remove_cvref_t<decltype(*features)>>();
                          }
                          into->insert(into->end(), features->begin(), features->end());
                        }
                      });
    ForEachNameSet(*this, other,
                   [](auto &set, const auto &otherSet) { set.insert(otherSet.begin(), otherSet.end()); });

    ScopeBreakingHasPseudoClassRules.insert(ScopeBreakingHasPseudoClassRules.end(),
                                            other.ScopeBreakingHasPseudoClassRules.begin(),
                                            other.ScopeBreakingHasPseudoClassRules.end());
    for (size_t i = 0; i < UsedMatchElements.size(); ++i)
    {
      UsedMatchElements[i] = UsedMatchElements[i] || other.UsedMatchElements[i];
    }
    UsesFirstLineRules = UsesFirstLineRules || other.UsesFirstLineRules;
    UsesFirstLetterRules = UsesFirstLetterRules || other.UsesFirstLetterRules;
    HasStartingStyleRules = HasStartingStyleRules || other.HasStartingStyleRules;
  }

  void RuleFeatureSet::Clear() noexcept
  {
    *this = {};
  }

  void RuleFeatureSet::ShrinkToFit() noexcept
  {
    ForEachFeatureMap(*this, *this,
                      [](auto &map, auto &)
                      {
                        for (auto &[key, features] : map)
                        {
                          features->shrink_to_fit();
                        }
                      });
    ScopeBreakingHasPseudoClassRules.shrink_to_fit();
  }
}
