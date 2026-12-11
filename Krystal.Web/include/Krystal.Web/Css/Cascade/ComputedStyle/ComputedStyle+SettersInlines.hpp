#pragma once

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"

#define KRYS_COMPUTED_STYLE_PROPERTIES_SETTERS_INLINES_INCLUDE_TRAP 1
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleProperties+SettersInlines.hpp"
#undef KRYS_COMPUTED_STYLE_PROPERTIES_SETTERS_INLINES_INCLUDE_TRAP

namespace krys::web::css
{
  inline void ComputedStyle::InheritColumnPropertiesFrom(const ComputedStyle &parent) noexcept
  {
    _nonInheritedData.Access().MiscData.Access().MultiCol = parent._nonInheritedData->MiscData->MultiCol;
  }

  inline void ComputedStyle::AddToTextDecorationLineInEffect(computed::TextDecorationLine line) noexcept
  {
    _inheritedFlags.TextDecorationLineInEffect = TextDecorationLineInEffect().AddOrReplaceIfNotNone(line);
  }

  inline void ComputedStyle::ContainIntrinsicWidthAddAuto() noexcept
  {
    SetContainIntrinsicWidth(ContainIntrinsicWidth().AddingAuto());
  }

  inline void ComputedStyle::ContainIntrinsicHeightAddAuto() noexcept
  {
    SetContainIntrinsicHeight(ContainIntrinsicHeight().AddingAuto());
  }

  inline void ComputedStyle::SetGridAutoFlowDirection(computed::GridAutoFlow::Direction direction) noexcept
  {
    if (_nonInheritedData->RareData->Grid->GridAutoFlow.GetDirection() != direction)
    {
      _nonInheritedData.Access().RareData.Access().Grid.Access().GridAutoFlow.SetDirection(direction);
    }
  }
}
