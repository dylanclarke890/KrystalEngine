#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether the user can drag an element.
  // <'-internal-user-drag'> = auto | none | element
  enum class UserDrag : uint8
  {
    Auto,
    None,
    Element,
  };

  consteval UserDrag MaxEnumValue(UserDrag) noexcept
  {
    return UserDrag::Element;
  }

  consteval auto EnumKeywords(UserDrag) noexcept
  {
    return KeywordTable<UserDrag>({
      {UserDrag::Auto, KeywordId::Auto},
      {UserDrag::None, KeywordId::None},
      {UserDrag::Element, KeywordId::Element},
    });
  }
}
