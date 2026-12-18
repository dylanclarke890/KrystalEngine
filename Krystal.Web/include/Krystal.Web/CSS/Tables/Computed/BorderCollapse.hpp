#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether a table's cells share their borders (`collapse`) or each draws its own, apart
  /// (`separate`).
  /// @see https://drafts.csswg.org/css-tables-3/#propdef-border-collapse
  enum class BorderCollapse : bool
  {
    Separate,
    Collapse,
  };

  consteval BorderCollapse MaxEnumValue(BorderCollapse) noexcept
  {
    return BorderCollapse::Collapse;
  }

  consteval auto EnumKeywords(BorderCollapse) noexcept
  {
    return KeywordTable<BorderCollapse>({
      {BorderCollapse::Separate, KeywordId::Separate},
      {BorderCollapse::Collapse, KeywordId::Collapse},
    });
  }

  KRYS_NODISCARD constexpr BorderCollapse InitialBorderCollapse() noexcept
  {
    return BorderCollapse::Separate;
  }
}
