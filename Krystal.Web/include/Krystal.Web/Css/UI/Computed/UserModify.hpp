#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether the user can edit the content of an element.
  // <'-internal-user-modify'> = read-only | read-write | read-write-plaintext-only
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
}
