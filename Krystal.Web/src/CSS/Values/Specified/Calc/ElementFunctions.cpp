#include "Krystal.Web/CSS/Values/Specified/Calc/ElementFunctions.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/RandomCachingKeyMap.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"

namespace krys::web::css::specified::calc
{
  namespace
  {
    /// @brief The element's number among its siblings, counting from 1, and how many come after it.
    struct SiblingPosition
    {
      uint32 Index {1};
      uint32 Following {0};
    };

    KRYS_NODISCARD Maybe<SiblingPosition> FindSiblingPosition(ComputationContext *context) noexcept
    {
      const auto *element = context ? context->GetElement() : nullptr;
      if (!element)
      {
        return null;
      }

      SiblingPosition position;
      auto *parent = element->ParentElement();
      if (!parent)
      {
        return position;
      }

      // Adding or removing a sibling on either side restyles the element.
      context->Style().SetUsesTreeCountingFunctions();
      parent->SetChildrenAffectedByForwardPositionalRules();
      parent->SetChildrenAffectedByBackwardPositionalRules();

      for (auto other = element->PreviousElementSibling(); other; other = other->PreviousElementSibling())
      {
        ++position.Index;
      }
      for (auto other = element->NextElementSibling(); other; other = other->NextElementSibling())
      {
        ++position.Following;
      }
      return position;
    }
  }

  Maybe<double> EvaluateSiblingCount(ComputationContext *context) noexcept
  {
    auto position = FindSiblingPosition(context);
    return position ? Maybe<double> {position->Index + position->Following} : null;
  }

  Maybe<double> EvaluateSiblingIndex(ComputationContext *context) noexcept
  {
    auto position = FindSiblingPosition(context);
    return position ? Maybe<double> {position->Index} : null;
  }

  Maybe<double> RandomBaseValue(const ComputationContext &context, const RandomCachingKey &key,
                                Maybe<keywords::ElementShared> elementShared) noexcept
  {
    if (elementShared)
    {
      return context.GetDocument().LookupCSSRandomBaseValue(key);
    }
    const auto *element = context.GetElement();
    return element ? Maybe<double> {element->LookupCSSRandomBaseValue(
                       context.Style().GetPseudoElementIdentifier(), key)}
                   : null;
  }
}
