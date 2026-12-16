#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether the user can edit the content of an element.
  enum class UserModify : uint8
  {
    ReadOnly,
    ReadWrite,
    ReadWritePlaintextOnly,
  };

  consteval UserModify MaxEnumValue(UserModify) noexcept
  {
    return UserModify::ReadWritePlaintextOnly;
  }

  consteval auto EnumKeywords(UserModify) noexcept
  {
    return KeywordTable<UserModify>({
      {UserModify::ReadOnly, KeywordId::ReadOnly},
      {UserModify::ReadWrite, KeywordId::ReadWrite},
      {UserModify::ReadWritePlaintextOnly, KeywordId::ReadWritePlaintextOnly},
    });
  }

  KRYS_NODISCARD constexpr UserModify InitialUserModify() noexcept
  {
    return UserModify::ReadOnly;
  }
}
