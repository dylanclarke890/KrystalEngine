#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether a table sizes its columns from all its cells (`auto`) or from its first row (`fixed`).
  /// @see https://drafts.csswg.org/css-tables-3/#propdef-table-layout
  enum class TableLayout : bool
  {
    Auto,
    Fixed,
  };

  consteval TableLayout MaxEnumValue(TableLayout) noexcept
  {
    return TableLayout::Fixed;
  }

  consteval auto EnumKeywords(TableLayout) noexcept
  {
    return KeywordTable<TableLayout>({
      {TableLayout::Auto, KeywordId::Auto},
      {TableLayout::Fixed, KeywordId::Fixed},
    });
  }

  KRYS_NODISCARD constexpr TableLayout InitialTableLayout() noexcept
  {
    return TableLayout::Auto;
  }
}
