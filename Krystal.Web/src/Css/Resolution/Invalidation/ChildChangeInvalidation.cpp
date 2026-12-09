/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Resolution/Invalidation/ChildChangeInvalidation.hpp"
#include "Krystal.Web/Css/Resolution/Invalidation/PseudoClassChangeInvalidation.hpp"
#include "Krystal.Web/Css/Resolution/Rules/ScopeRuleSets.hpp"
#include "Krystal.Web/Css/Resolution/StyleResolver.hpp"
#include "Krystal.Web/Css/Selectors/SelectorChecker.hpp"
#include "Krystal.Web/Dom/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Dom/Trees/TreeQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

namespace krys::web::css
{
  using ChildChange = ContainerNode::ChildChange;

  namespace
  {
    KRYS_NODISCARD bool NeedsDescendantTraversal(const RuleFeatureSet &features) noexcept
    {
      return features.UsesMatchElement(MatchElement::HasNonSubject)
             || features.UsesMatchElement(MatchElement::HasScopeBreaking)
             || features.UsesMatchElement(MatchElement::HasDescendant)
             || features.UsesMatchElement(MatchElement::HasSiblingDescendant);
    }

    /// @brief Calls @p function for each element descendant of @p root, in tree order.
    template <typename TFunction>
    void ForEachDescendantElement(Element &root, TFunction function) noexcept
    {
      for (auto *node = dom::TreeQueries::Next(root, &root); node;
           node = dom::TreeQueries::Next(*node, &root))
      {
        if (auto *element = DynamicDowncast<Element>(*node))
        {
          Ref<Element> protectedElement = ShareRef(*element);
          function(*element);
        }
      }
    }

    void CheckForEmptyStyleChange(Element &element) noexcept
    {
      if (!element.StyleAffectedByEmpty())
      {
        return;
      }

      auto *style = element.GetRenderStyle();
      if (!style || (!style->EmptyState() || element.HasChildNodes()))
      {
        element.InvalidateStyleForSubtree();
      }
    }

    void InvalidateForForwardPositionalRules(Element &parent, Element *elementAfterChange) noexcept
    {
      bool childrenAffected = parent.ChildrenAffectedByForwardPositionalRules();
      bool descendantsAffected = parent.DescendantsAffectedByForwardPositionalRules();

      if (!childrenAffected && !descendantsAffected)
      {
        return;
      }

      for (auto *sibling = elementAfterChange; sibling;
           sibling = dom::TreeTraversal::NextElementSibling(*sibling))
      {
        if (childrenAffected)
        {
          sibling->InvalidateStyleInternal();
        }
        if (descendantsAffected)
        {
          for (auto *siblingChild = dom::TreeTraversal::FirstElementChild(*sibling); siblingChild;
               siblingChild = dom::TreeTraversal::NextElementSibling(*siblingChild))
          {
            siblingChild->InvalidateStyleForSubtreeInternal();
          }
        }
      }
    }

    void InvalidateForBackwardPositionalRules(Element &parent, Element *elementBeforeChange) noexcept
    {
      bool childrenAffected = parent.ChildrenAffectedByBackwardPositionalRules();
      bool descendantsAffected = parent.DescendantsAffectedByBackwardPositionalRules();

      if (!childrenAffected && !descendantsAffected)
      {
        return;
      }

      for (auto *sibling = elementBeforeChange; sibling;
           sibling = dom::TreeTraversal::PreviousElementSibling(*sibling))
      {
        if (childrenAffected)
        {
          sibling->InvalidateStyleInternal();
        }
        if (descendantsAffected)
        {
          for (auto *siblingChild = dom::TreeTraversal::FirstElementChild(*sibling); siblingChild;
               siblingChild = dom::TreeTraversal::NextElementSibling(*siblingChild))
          {
            siblingChild->InvalidateStyleForSubtreeInternal();
          }
        }
      }
    }

    void InvalidateForFirstChildState(Element &child, bool state) noexcept
    {
      auto *style = child.GetRenderStyle();
      if (!style || style->FirstChildState() == state)
      {
        child.InvalidateStyleForSubtreeInternal();
      }
    }

    void InvalidateForLastChildState(Element &child, bool state) noexcept
    {
      auto *style = child.GetRenderStyle();
      if (!style || style->LastChildState() == state)
      {
        child.InvalidateStyleForSubtreeInternal();
      }
    }
  }

  void ChildChangeInvalidation::InvalidateForChangedElement(
    Element &changedElement, MatchingHasSelectors &matchingHasSelectors,
    ChangedElementRelation changedElementRelation) noexcept
  {
    auto &ruleSets = ParentElement().StyleResolver().RuleSets();

    StyleInvalidator::MatchElementRuleSets matchElementRuleSets;

    bool isChild = changedElement.ParentElement() == &ParentElement();

    auto canAffectElementsWithStyle = [&](MatchElement matchElement)
    {
      switch (matchElement)
      {
        case MatchElement::HasSibling:
        case MatchElement::HasAnySibling:
        case MatchElement::HasChild:
        case MatchElement::HasChildAncestor:
        case MatchElement::HasChildParent:       return isChild;
        case MatchElement::HasDescendant:
        case MatchElement::HasSiblingDescendant:
        case MatchElement::HasDescendantParent:
        case MatchElement::HasNonSubject:
        case MatchElement::HasScopeBreaking:     return true;
        default:                                 krys_debug_assert(false); return false;
      }
    };

    bool isFirst =
      isChild
      && _childChange.PreviousSiblingElement == dom::TreeTraversal::PreviousElementSibling(changedElement)
      && changedElementRelation == ChangedElementRelation::SelfOrDescendant;

    auto hasMatchingInvalidationSelector = [&](const InvalidationRuleSet &invalidationRuleSet)
    {
      css::SelectorChecker selectorChecker(changedElement.NodeDocument());
      css::SelectorChecker::CheckingContext checkingContext(css::SelectorChecker::Mode::StyleInvalidation);
      checkingContext.MatchesAllHasScopes = true;

      for (auto &selector : invalidationRuleSet.InvalidationSelectors)
      {
        if (isFirst && invalidationRuleSet.IsNegation == IsNegation::No)
        {
          // If this :has() matches ignoring this mutation, nothing actually changes and we don't need to
          // invalidate.
          // FIXME: We could cache this state across invalidations instead of just testing a single sibling.
          auto *sibling = _childChange.PreviousSiblingElement ? _childChange.PreviousSiblingElement
                                                              : _childChange.NextSiblingElement;
          if (sibling && selectorChecker.Match(selector, *sibling, checkingContext))
          {
            matchingHasSelectors.insert(&selector);
            continue;
          }
        }

        if (matchingHasSelectors.contains(&selector))
        {
          continue;
        }

        if (selectorChecker.Match(selector, changedElement, checkingContext))
        {
          matchingHasSelectors.insert(&selector);
          return true;
        }
      }
      return false;
    };

    auto addHasInvalidation = [&](const List<InvalidationRuleSet> *invalidationRuleSets)
    {
      if (!invalidationRuleSets)
      {
        return;
      }
      for (auto &invalidationRuleSet : *invalidationRuleSets)
      {
        if (!canAffectElementsWithStyle(invalidationRuleSet.MatchElement))
        {
          continue;
        }
        if (!hasMatchingInvalidationSelector(invalidationRuleSet))
        {
          continue;
        }
        StyleInvalidator::AddToMatchElementRuleSetsRespectingNegation(matchElementRuleSets,
                                                                      invalidationRuleSet);
      }
    };

    for (auto &key : MakePseudoClassInvalidationKeys(css::SelectorPseudoClass::Has, changedElement))
    {
      addHasInvalidation(ruleSets.HasPseudoClassInvalidationRuleSets(key));
    }

    StyleInvalidator::InvalidateWithMatchElementRuleSets(changedElement, matchElementRuleSets);
  }

  void ChildChangeInvalidation::InvalidateForChangeOutsideHasScope() noexcept
  {
    // FIXME: This is a performance footgun. Any mutation will trigger a full document traversal.
    if (auto *invalidationRuleSet =
          ParentElement().StyleResolver().RuleSets().ScopeBreakingHasPseudoClassInvalidationRuleSet())
    {
      StyleInvalidator::InvalidateWithScopeBreakingHasPseudoClassRuleSet(ParentElement(),
                                                                         invalidationRuleSet);
    }
  }

  void ChildChangeInvalidation::InvalidateForHasBeforeMutation() noexcept
  {
    krys_debug_assert(_needsHasInvalidation);

    InvalidateForChangeOutsideHasScope();

    MatchingHasSelectors matchingHasSelectors;

    TraverseRemovedElements(
      [&](Element &changedElement)
      {
        InvalidateForChangedElement(changedElement, matchingHasSelectors,
                                    ChangedElementRelation::SelfOrDescendant);
      });

    // :empty is affected by text changes.
    if (_childChange.ChangeType == ChildChange::Type::TextRemoved)
    {
      InvalidateForChangedElement(ParentElement(), matchingHasSelectors,
                                  ChangedElementRelation::SelfOrDescendant);
    }

    auto firstChildStateWillStopMatching = [&]
    {
      if (!_childChange.NextSiblingElement)
      {
        return false;
      }

      if (!ParentElement().ChildrenAffectedByFirstChildRules())
      {
        return false;
      }

      if (_childChange.IsInsertion()
          && !dom::TreeTraversal::PreviousElementSibling(*_childChange.NextSiblingElement))
      {
        return true;
      }

      return false;
    };

    auto lastChildStateWillStopMatching = [&]
    {
      if (!_childChange.PreviousSiblingElement)
      {
        return false;
      }

      if (!ParentElement().ChildrenAffectedByLastChildRules())
      {
        return false;
      }

      if (_childChange.IsInsertion()
          && !dom::TreeTraversal::NextElementSibling(*_childChange.PreviousSiblingElement))
      {
        return true;
      }

      return false;
    };

    if (ParentElement().AffectedByHasWithPositionalPseudoClass())
    {
      TraverseRemainingExistingSiblings(
        [&](Element &changedElement)
        {
          InvalidateForChangedElement(changedElement, matchingHasSelectors, ChangedElementRelation::Sibling);
        });
    }
    else
    {
      if (firstChildStateWillStopMatching())
      {
        InvalidateForChangedElement(*_childChange.NextSiblingElement, matchingHasSelectors,
                                    ChangedElementRelation::Sibling);
      }

      if (lastChildStateWillStopMatching())
      {
        InvalidateForChangedElement(*_childChange.PreviousSiblingElement, matchingHasSelectors,
                                    ChangedElementRelation::Sibling);
      }
    }
  }

  void ChildChangeInvalidation::InvalidateForHasAfterMutation() noexcept
  {
    krys_debug_assert(_needsHasInvalidation);

    InvalidateForChangeOutsideHasScope();

    MatchingHasSelectors matchingHasSelectors;

    TraverseAddedElements(
      [&](Element &changedElement)
      {
        InvalidateForChangedElement(changedElement, matchingHasSelectors,
                                    ChangedElementRelation::SelfOrDescendant);
      });

    // :empty is affected by text changes.
    if (_childChange.ChangeType == ChildChange::Type::TextInserted && _wasEmpty)
    {
      InvalidateForChangedElement(ParentElement(), matchingHasSelectors,
                                  ChangedElementRelation::SelfOrDescendant);
    }

    auto firstChildStateWillStartMatching = [&](Element *elementAfterChange)
    {
      if (!elementAfterChange)
      {
        return false;
      }

      if (!ParentElement().ChildrenAffectedByFirstChildRules())
      {
        return false;
      }

      if (!_childChange.IsInsertion() && !dom::TreeTraversal::PreviousElementSibling(*elementAfterChange))
      {
        return true;
      }

      return false;
    };

    auto lastChildStateWillStartMatching = [&](Element *elementBeforeChange)
    {
      if (!elementBeforeChange)
      {
        return false;
      }

      if (!ParentElement().ChildrenAffectedByLastChildRules())
      {
        return false;
      }

      if (!_childChange.IsInsertion() && !dom::TreeTraversal::NextElementSibling(*elementBeforeChange))
      {
        return true;
      }

      return false;
    };

    if (ParentElement().AffectedByHasWithPositionalPseudoClass())
    {
      TraverseRemainingExistingSiblings(
        [&](Element &changedElement)
        {
          InvalidateForChangedElement(changedElement, matchingHasSelectors, ChangedElementRelation::Sibling);
        });
    }
    else
    {
      if (firstChildStateWillStartMatching(_childChange.NextSiblingElement))
      {
        InvalidateForChangedElement(*_childChange.NextSiblingElement, matchingHasSelectors,
                                    ChangedElementRelation::Sibling);
      }

      if (lastChildStateWillStartMatching(_childChange.PreviousSiblingElement))
      {
        InvalidateForChangedElement(*_childChange.PreviousSiblingElement, matchingHasSelectors,
                                    ChangedElementRelation::Sibling);
      }
    }
  }

  template <typename TFunction>
  void ChildChangeInvalidation::TraverseRemovedElements(TFunction function) noexcept
  {
    if (_childChange.IsInsertion())
    {
      return;
    }

    auto &features = ParentElement().StyleResolver().RuleSets().Features();
    bool needsDescendantTraversal = NeedsDescendantTraversal(features);

    RefPtr<Element> firstToRemove =
      ShareRefPtr(_childChange.PreviousSiblingElement
                    ? dom::TreeTraversal::NextElementSibling(*_childChange.PreviousSiblingElement)
                    : dom::TreeTraversal::FirstElementChild(ParentElement()));

    for (RefPtr<Element> toRemove = firstToRemove; toRemove.get() != _childChange.NextSiblingElement;
         toRemove = ShareRefPtr(dom::TreeTraversal::NextElementSibling(*toRemove)))
    {
      function(*toRemove);

      if (!needsDescendantTraversal)
      {
        continue;
      }

      ForEachDescendantElement(*toRemove, function);
    }
  }

  template <typename TFunction>
  void ChildChangeInvalidation::TraverseAddedElements(TFunction function) noexcept
  {
    if (!_childChange.IsInsertion())
    {
      return;
    }

    RefPtr<Element> newElement = [&]
    {
      auto *previous = _childChange.PreviousSiblingElement;
      auto *candidate = previous ? dom::TreeTraversal::NextElementSibling(*previous)
                                 : dom::TreeTraversal::FirstElementChild(ParentElement());
      if (candidate == _childChange.NextSiblingElement)
      {
        candidate = nullptr;
      }
      return ShareRefPtr(candidate);
    }();

    if (!newElement)
    {
      return;
    }

    function(*newElement);

    auto &features = ParentElement().StyleResolver().RuleSets().Features();
    if (!NeedsDescendantTraversal(features))
    {
      return;
    }

    ForEachDescendantElement(*newElement, function);
  }

  template <typename TFunction>
  void ChildChangeInvalidation::TraverseRemainingExistingSiblings(TFunction function) noexcept
  {
    for (RefPtr<Element> child = ShareRefPtr(_childChange.PreviousSiblingElement); child;
         child = ShareRefPtr(dom::TreeTraversal::PreviousElementSibling(*child)))
    {
      function(*child);
    }

    for (RefPtr<Element> child = ShareRefPtr(_childChange.NextSiblingElement); child;
         child = ShareRefPtr(dom::TreeTraversal::NextElementSibling(*child)))
    {
      function(*child);
    }
  }

  void ChildChangeInvalidation::InvalidateAfterChange() noexcept
  {
    CheckForEmptyStyleChange(ParentElement());

    if (_childChange.ChangeSource == ChildChange::Source::Parser)
    {
      return;
    }

    CheckForSiblingStyleChanges();
  }

  void ChildChangeInvalidation::InvalidateAfterFinishedParsingChildren(Element &parent) noexcept
  {
    if (!parent.NeedsStyleInvalidation())
    {
      return;
    }

    CheckForEmptyStyleChange(parent);

    auto *lastChildElement = dom::TreeTraversal::LastElementChild(parent);
    if (!lastChildElement)
    {
      return;
    }

    if (parent.ChildrenAffectedByLastChildRules())
    {
      InvalidateForLastChildState(*lastChildElement, false);
    }

    InvalidateForBackwardPositionalRules(parent, lastChildElement);
  }

  void ChildChangeInvalidation::CheckForSiblingStyleChanges() noexcept
  {
    auto &parent = ParentElement();
    auto *elementBeforeChange = _childChange.PreviousSiblingElement;
    auto *elementAfterChange = _childChange.NextSiblingElement;

    // :first-child. In the parser callback case, we don't have to check anything, since we were right the
    // first time. In the DOM case, we only need to do something if |afterChange| is not 0. |afterChange| is 0
    // in the parser case, so it works out that we'll skip this block.
    if (parent.ChildrenAffectedByFirstChildRules() && elementAfterChange)
    {
      // Find our new first child.
      auto *newFirstElement = dom::TreeTraversal::FirstElementChild(parent);

      // This is the insert/append case.
      if (newFirstElement != elementAfterChange)
      {
        InvalidateForFirstChildState(*elementAfterChange, true);
      }

      // We also have to handle node removal.
      if (_childChange.ChangeType == ChildChange::Type::ElementRemoved
          && newFirstElement == elementAfterChange)
      {
        InvalidateForFirstChildState(*newFirstElement, false);
      }
    }

    // :last-child. In the parser callback case, we don't have to check anything, since we were right the
    // first time. In the DOM case, we only need to do something if |afterChange| is not 0.
    if (parent.ChildrenAffectedByLastChildRules() && elementBeforeChange)
    {
      // Find our new last child.
      auto *newLastElement = dom::TreeTraversal::LastElementChild(parent);

      if (newLastElement != elementBeforeChange)
      {
        InvalidateForLastChildState(*elementBeforeChange, true);
      }

      // We also have to handle node removal.
      if (_childChange.ChangeType == ChildChange::Type::ElementRemoved
          && newLastElement == elementBeforeChange)
      {
        InvalidateForLastChildState(*newLastElement, false);
      }
    }

    dom::InvalidateForSiblingCombinators(elementAfterChange);

    InvalidateForForwardPositionalRules(parent, elementAfterChange);
    InvalidateForBackwardPositionalRules(parent, elementBeforeChange);
  }
}
