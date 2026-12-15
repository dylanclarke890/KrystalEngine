#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether a command is relative (`by`) or absolute (`to`).
  // <by-to> = by | to
  // https://drafts.csswg.org/css-shapes-1/#typedef-shape-by-to
  enum class CommandAffinity : bool
  {
    By,
    To,
  };

  consteval CommandAffinity MaxEnumValue(CommandAffinity) noexcept
  {
    return CommandAffinity::To;
  }

  consteval auto EnumKeywords(CommandAffinity) noexcept
  {
    return KeywordTable<CommandAffinity>({
      {CommandAffinity::By, KeywordId::By},
      {CommandAffinity::To, KeywordId::To},
    });
  }
}
