#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Which container queries an element answers: none (`normal`), its size, or its inline size.
  // <'container-type'> = normal | size | inline-size
  // https://drafts.csswg.org/css-conditional-5/#propdef-container-type
  enum class ContainerType : uint8
  {
    Normal,
    Size,
    InlineSize,
  };

  consteval ContainerType MaxEnumValue(ContainerType) noexcept
  {
    return ContainerType::InlineSize;
  }

  consteval auto EnumKeywords(ContainerType) noexcept
  {
    return KeywordTable<ContainerType>({
      {ContainerType::Normal, KeywordId::Normal},
      {ContainerType::Size, KeywordId::Size},
      {ContainerType::InlineSize, KeywordId::InlineSize},
    });
  }
}
