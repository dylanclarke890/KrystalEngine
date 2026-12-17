#include "Krystal.Web/CSS/Values/Specified/Calc/ElementFunctions.hpp"
#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderState.hpp"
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

    KRYS_NODISCARD Maybe<SiblingPosition> FindSiblingPosition(StyleBuilderState *state) noexcept
    {
      const auto *element = state ? state->GetElement() : nullptr;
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
      state->Style().SetUsesTreeCountingFunctions();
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

  Maybe<double> EvaluateSiblingCount(StyleBuilderState *state) noexcept
  {
    auto position = FindSiblingPosition(state);
    return position ? Maybe<double> {position->Index + position->Following} : null;
  }

  Maybe<double> EvaluateSiblingIndex(StyleBuilderState *state) noexcept
  {
    auto position = FindSiblingPosition(state);
    return position ? Maybe<double> {position->Index} : null;
  }

  Maybe<double> RandomBaseValue(const StyleBuilderState &state, const RandomCachingKey &key,
                                Maybe<keywords::ElementShared> elementShared) noexcept
  {
    if (elementShared)
    {
      return state.GetDocument().LookupCSSRandomBaseValue(key);
    }
    const auto *element = state.GetElement();
    return element ? Maybe<double> {element->LookupCSSRandomBaseValue(
                       state.Style().GetPseudoElementIdentifier(), key)}
                   : null;
  }
}
