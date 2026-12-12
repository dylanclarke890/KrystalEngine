/*
 * Copyright (C) 2016 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Resolution/StyleRelations.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Resolution/StyleUpdate.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"

namespace krys::web::css
{
  UniquePtr<StyleRelationList> CommitRelationsToRenderStyle(ComputedStyle &style, const web::Element &element,
                                                            const StyleRelationList &relations) noexcept
  {
    UniquePtr<StyleRelationList> remainingRelations;

    auto appendStyleRelation = [&remainingRelations](const StyleRelation &relation)
    {
      if (!remainingRelations)
      {
        remainingRelations = CreateUnique<StyleRelationList>();
      }
      remainingRelations->push_back(relation);
    };

    for (auto &relation : relations)
    {
      if (relation.Element != &element)
      {
        appendStyleRelation(relation);
        continue;
      }
      switch (relation.RelationType)
      {
        case StyleRelation::AffectedByEmpty:
        {
          style.SetEmptyState(relation.Value);
          appendStyleRelation(relation);
          break;
        }
        case StyleRelation::FirstChild:
        {
          style.SetFirstChildState();
          break;
        }
        case StyleRelation::LastChild:
        {
          style.SetLastChildState();
          break;
        }
        case StyleRelation::AffectedByPreviousSibling:
        case StyleRelation::DescendantsAffectedByPreviousSibling:
        case StyleRelation::AffectsNextSibling:
        case StyleRelation::ChildrenAffectedByForwardPositionalRules:
        case StyleRelation::DescendantsAffectedByForwardPositionalRules:
        case StyleRelation::ChildrenAffectedByBackwardPositionalRules:
        case StyleRelation::DescendantsAffectedByBackwardPositionalRules:
        case StyleRelation::ChildrenAffectedByFirstChildRules:
        case StyleRelation::ChildrenAffectedByLastChildRules:
        case StyleRelation::NthChildIndex:
        case StyleRelation::AffectedByHasWithPositionalPseudoClass:
        {
          appendStyleRelation(relation);
          break;
        }
      }
    }
    return remainingRelations;
  }

  void CommitRelations(UniquePtr<StyleRelationList> relations, StyleUpdate &update) noexcept
  {
    if (!relations)
    {
      return;
    }
    for (auto &relation : *relations)
    {
      auto &element = const_cast<web::Element &>(*relation.Element);
      switch (relation.RelationType)
      {
        case StyleRelation::AffectedByEmpty:           element.SetStyleAffectedByEmpty(); break;
        case StyleRelation::AffectedByPreviousSibling: element.SetStyleIsAffectedByPreviousSibling(); break;
        case StyleRelation::DescendantsAffectedByPreviousSibling:
          element.SetDescendantsAffectedByPreviousSibling();
          break;
        case StyleRelation::AffectsNextSibling:
        {
          auto sibling = ShareRefPtr(&element);
          for (uint32 i = 0; i < relation.Value && sibling; ++i, sibling = sibling->NextElementSibling())
          {
            sibling->SetAffectsNextSiblingElementStyle();
          }
          break;
        }
        case StyleRelation::ChildrenAffectedByForwardPositionalRules:
          element.SetChildrenAffectedByForwardPositionalRules();
          break;
        case StyleRelation::DescendantsAffectedByForwardPositionalRules:
          element.SetDescendantsAffectedByForwardPositionalRules();
          break;
        case StyleRelation::ChildrenAffectedByBackwardPositionalRules:
          element.SetChildrenAffectedByBackwardPositionalRules();
          break;
        case StyleRelation::DescendantsAffectedByBackwardPositionalRules:
          element.SetDescendantsAffectedByBackwardPositionalRules();
          break;
        case StyleRelation::ChildrenAffectedByFirstChildRules:
          element.SetChildrenAffectedByFirstChildRules();
          break;
        case StyleRelation::ChildrenAffectedByLastChildRules:
          element.SetChildrenAffectedByLastChildRules();
          break;
        case StyleRelation::AffectedByHasWithPositionalPseudoClass:
          element.SetAffectedByHasWithPositionalPseudoClass();
          break;
        case StyleRelation::FirstChild:
          if (auto *style = update.ElementStyle(element))
          {
            style->SetFirstChildState();
          }
          break;
        case StyleRelation::LastChild:
          if (auto *style = update.ElementStyle(element))
          {
            style->SetLastChildState();
          }
          break;
        case StyleRelation::NthChildIndex: element.SetChildIndex(relation.Value); break;
      }
    }
  }

  void CopyRelations(ComputedStyle &to, const ComputedStyle &from) noexcept
  {
    if (from.EmptyState())
    {
      to.SetEmptyState(true);
    }
    if (from.FirstChildState())
    {
      to.SetFirstChildState();
    }
    if (from.LastChildState())
    {
      to.SetLastChildState();
    }
  }
}
