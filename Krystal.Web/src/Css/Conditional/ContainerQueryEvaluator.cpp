/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Conditional/ContainerQueryEvaluator.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Resolution/StyleScope.hpp"
#include "Krystal.Web/Css/Resolution/StyleUpdate.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Dom/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Dom/Trees/SlotAlgorithms.hpp"
#include "Krystal.Web/Html/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include <algorithm>
#include <ranges>

namespace krys::web::css
{
  ContainerQueryEvaluator::ContainerQueryEvaluator(const Element &element, SelectionMode selectionMode,
                                                   ScopeOrdinal scopeOrdinal,
                                                   ContainerQueryEvaluationState *evaluationState) noexcept
      : _element(ShareRef(element)), _selectionMode(selectionMode), _scopeOrdinal(scopeOrdinal),
        _evaluationState(evaluationState)
  {
  }

  bool ContainerQueryEvaluator::Evaluate(const cq::ContainerQuery &containerQuery) const noexcept
  {
    auto context = FeatureEvaluationContextForQuery(containerQuery);
    if (!context)
    {
      return false;
    }

    if (containerQuery.Condition.Queries.empty() && !containerQuery.Name.View().empty())
    {
      return true;
    }

    return EvaluateCondition(containerQuery.Condition, *context) == mq::EvaluationResult::True;
  }

  static const ComputedStyle *StyleForContainer(const Element &container, EnumSet<cq::Axis> requiredAxes,
                                                const ContainerQueryEvaluationState *evaluationState) noexcept
  {
    // Any element can be a style container and we haven't necessarily committed the style to render tree yet.
    // Look it up from the currently computed style update instead.
    if (requiredAxes.empty() && evaluationState && evaluationState->StyleUpdate)
    {
      return evaluationState->StyleUpdate->ElementStyle(container);
    }

    return container.ExistingComputedStyle();
  }

  Maybe<mq::FeatureEvaluationContext> ContainerQueryEvaluator::FeatureEvaluationContextForQuery(
    const cq::ContainerQuery &containerQuery) const noexcept
  {
    // "For each element, the query container to be queried is selected from among the element’s
    // ancestor query containers that have a valid container-type for all the container features
    // in the <container-condition>. The optional <container-name> filters the set of query containers
    // considered to just those with a matching query container name."
    // @see https://drafts.csswg.org/css-conditional-5/#container-rule

    // "If the <container-query> contains unknown or unsupported container features, no query container will
    // be selected."
    if (containerQuery.ContainsUnknownFeature == cq::ContainsUnknownFeature::Yes)
    {
      return null;
    }

    auto container = SelectContainer(containerQuery.RequiredAxes, containerQuery.Name.ToString(), *_element,
                                     _selectionMode, _scopeOrdinal, _evaluationState);
    if (!container)
    {
      return null;
    }

    auto *containerStyle = StyleForContainer(*container, containerQuery.RequiredAxes, _evaluationState);
    if (!containerStyle)
    {
      return null;
    }

    auto containerParent = ShareRefPtr<const Element>(container->ParentElementInComposedTree());
    auto *containerParentStyle =
      containerParent ? StyleForContainer(*containerParent, containerQuery.RequiredAxes, _evaluationState)
                      : containerStyle;

    auto &document = _element->NodeDocument();
    auto *rootStyle = document.DocumentElement()->BoxStyle();

    return mq::FeatureEvaluationContext {CreateWeakRef(document),
                                         ToLengthConversionData {*containerStyle, rootStyle,
                                                                 containerParentStyle,
                                                                 document.GetRenderView(), container.get()},
                                         ShareCheckedPtr<const RenderElement>(container->Renderer())};
  }

  RefPtr<const Element>
    ContainerQueryEvaluator::SelectContainer(EnumSet<cq::Axis> requiredAxes, const CSSOMString &name,
                                             const Element &element, SelectionMode selectionMode,
                                             ScopeOrdinal scopeOrdinal,
                                             const ContainerQueryEvaluationState *evaluationState) noexcept
  {
    // "For each element, the query container to be queried is selected from among the element’s
    // ancestor query containers that have a valid container-type for all the container features
    // in the <container-condition>. The optional <container-name> filters the set of query containers
    // considered to just those with a matching query container name."
    // @see https://drafts.csswg.org/css-conditional-5/#container-rule

    auto isValidContainerForRequiredAxes =
      [&](computed::ContainerType containerType, const RenderElement *principalBox)
    {
      // Any container is valid for style queries.
      if (requiredAxes.empty())
      {
        return true;
      }

      switch (containerType)
      {
        case computed::ContainerType::Size: return true;
        case computed::ContainerType::InlineSize:
          // Without a principal box the container matches but the query against it will evaluate to Unknown.
          if (!principalBox)
          {
            return true;
          }
          return !requiredAxes.contains(principalBox->IsHorizontalWritingMode() ? cq::Axis::Height
                                                                                : cq::Axis::Width);
        case computed::ContainerType::Normal: return false;
      }
      krys_unreachable();
    };

    auto isContainerForQuery =
      [&](const Element &candidateElement, const Element *originatingElement = nullptr)
    {
      auto *style = StyleForContainer(candidateElement, requiredAxes, evaluationState);
      if (!style)
      {
        return false;
      }
      if (!isValidContainerForRequiredAxes(style->ContainerType(), candidateElement.Renderer()))
      {
        return false;
      }
      if (name.empty())
      {
        return true;
      }

      return std::ranges::any_of(style->ContainerNames(),
                                 [&](auto &scopedName)
                                 {
                                   auto isNameFromAllowedScope = [&](auto &scopedName)
                                   {
                                     // Names from :host rules are allowed when the candidate is the host
                                     // element.
                                     auto *host = originatingElement
                                                    ? dom::TreeTraversal::ShadowHost(*originatingElement)
                                                    : dom::TreeTraversal::ShadowHost(element);
                                     auto isHost = host == &candidateElement;
                                     if (scopedName.ScopeOrdinal == ScopeOrdinal::Shadow && isHost)
                                     {
                                       return true;
                                     }
                                     // Otherwise names from the inner scopes are ignored.
                                     return scopedName.ScopeOrdinal <= ScopeOrdinal::Element;
                                   };
                                   return isNameFromAllowedScope(scopedName)
                                          && scopedName.Name.View() == name;
                                 });
    };

    auto findOriginatingElement = [&]() -> const Element *
    {
      if (selectionMode == SelectionMode::PseudoElement)
      {
        return &element;
      }

      // ::part() selectors query the composed tree
      if (selectionMode == SelectionMode::PartPseudoElement)
      {
        return dom::SlotAlgorithms::GetAssignedSlot(element);
      }

      // ::slotted() selectors can query containers inside the shadow tree, including the slot itself.
      if (scopeOrdinal >= ScopeOrdinal::FirstSlot && scopeOrdinal <= ScopeOrdinal::SlotLimit)
      {
        return AssignedSlotForScopeOrdinal(element, scopeOrdinal);
      }

      if (scopeOrdinal == ScopeOrdinal::Element && dom::SlotAlgorithms::GetAssignedSlot(element))
      {
        return dom::SlotAlgorithms::GetAssignedSlot(element);
      }

      return nullptr;
    };

    if (auto originatingElement = ShareRefPtr(findOriginatingElement()))
    {
      // For the ::part() and ::slotted() pseudo-element selectors, which represent real elements in the DOM
      // tree, query containers can be established by flat tree ancestors of those elements. For other
      // pseudo-elements, query containers can be established by inclusive flat tree ancestors of their
      // originating element.
      // @see https://drafts.csswg.org/css-conditional-5/#container-queries
      for (auto ancestor = originatingElement; ancestor;
           ancestor = ShareRefPtr<const Element>(ancestor->ParentElementInComposedTree()))
      {
        if (isContainerForQuery(*ancestor, originatingElement.get()))
        {
          return ancestor;
        }
      }
      return nullptr;
    }

    if (evaluationState && !requiredAxes.empty())
    {
      for (auto &container : evaluationState->SizeQueryContainers | std::views::reverse)
      {
        if (isContainerForQuery(*container))
        {
          return container;
        }
      }
      return {};
    }

    for (auto ancestor = ShareRefPtr<const Element>(element.ParentElementInComposedTree()); ancestor;
         ancestor = ShareRefPtr<const Element>(ancestor->ParentElementInComposedTree()))
    {
      if (isContainerForQuery(*ancestor))
      {
        return ancestor;
      }
    }
    return {};
  }
}
