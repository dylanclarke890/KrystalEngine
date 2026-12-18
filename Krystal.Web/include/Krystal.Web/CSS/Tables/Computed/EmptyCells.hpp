#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether an empty cell draws its borders and background, when the table's borders are separate.
  /// @see https://drafts.csswg.org/css-tables-3/#propdef-empty-cells
  enum class EmptyCells : bool
  {
    Show,
    Hide,
  };

  consteval EmptyCells MaxEnumValue(EmptyCells) noexcept
  {
    return EmptyCells::Hide;
  }

  consteval auto EnumKeywords(EmptyCells) noexcept
  {
    return KeywordTable<EmptyCells>({
      {EmptyCells::Show, KeywordId::Show},
      {EmptyCells::Hide, KeywordId::Hide},
    });
  }

  KRYS_NODISCARD constexpr EmptyCells InitialEmptyCells() noexcept
  {
    return EmptyCells::Show;
  }
}
