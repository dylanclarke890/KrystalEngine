#pragma once

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

#define KRYS_COMPUTED_STYLE_PROPERTIES_GETTERS_INLINES_INCLUDE_TRAP 1
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleProperties+GettersInlines.hpp"
#undef KRYS_COMPUTED_STYLE_PROPERTIES_GETTERS_INLINES_INCLUDE_TRAP

namespace krys::web::css
{
  // Each comparison is true without reading the values when the styles share the group they're in.

  inline bool ComputedStyle::ColumnSpanEqual(const ComputedStyle &other) const noexcept
  {
    const auto &multiCol = _nonInheritedData->MiscData->MultiCol;
    const auto &otherMultiCol = other._nonInheritedData->MiscData->MultiCol;
    return multiCol.get() == otherMultiCol.get() || multiCol->ColumnSpan == otherMultiCol->ColumnSpan;
  }

  inline bool ComputedStyle::ContainerTypeAndNamesEqual(const ComputedStyle &other) const noexcept
  {
    return _nonInheritedData->RareData.get() == other._nonInheritedData->RareData.get()
           || (ContainerType() == other.ContainerType() && ContainerNames() == other.ContainerNames());
  }

  inline bool ComputedStyle::ScrollPaddingEqual(const ComputedStyle &other) const noexcept
  {
    const auto &rareData = _nonInheritedData->RareData;
    const auto &otherRareData = other._nonInheritedData->RareData;
    return rareData.get() == otherRareData.get() || rareData->ScrollPadding == otherRareData->ScrollPadding;
  }

  inline bool ComputedStyle::FontCascadeEqual(const ComputedStyle &other) const noexcept
  {
    const auto &fontData = _inheritedData->FontData;
    const auto &otherFontData = other._inheritedData->FontData;
    return fontData.get() == otherFontData.get() || fontData->FontCascade == otherFontData->FontCascade;
  }
}
