#pragma once

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"

#define KRYS_COMPUTED_STYLE_PROPERTIES_SETTERS_INLINES_INCLUDE_TRAP 1
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleProperties+SettersInlines.hpp"
#undef KRYS_COMPUTED_STYLE_PROPERTIES_SETTERS_INLINES_INCLUDE_TRAP

namespace krys::web::css
{
  inline void ComputedStyle::AddToTextDecorationLineInEffect(computed::TextDecorationLine line) noexcept
  {
    auto lines = TextDecorationLineInEffect();
    lines.AddOrReplaceIfNotNone(line);
    SetTextDecorationLineInEffect(lines);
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
    if (_nonInheritedData->RareData->Grid.GridAutoFlow.GetDirection() != direction)
    {
      _nonInheritedData.Access().RareData.Access().Grid.GridAutoFlow.SetDirection(direction);
    }
  }
}
