#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether an element renders its contents: always, only when they're relevant to the user, or
  /// never.
  // <'content-visibility'> = visible | auto | hidden
  // https://drafts.csswg.org/css-contain-2/#propdef-content-visibility
  enum class ContentVisibility : uint8
  {
    Visible,
    Auto,
    Hidden,
  };

  consteval ContentVisibility MaxEnumValue(ContentVisibility) noexcept
  {
    return ContentVisibility::Hidden;
  }

  consteval auto EnumKeywords(ContentVisibility) noexcept
  {
    return KeywordTable<ContentVisibility>({
      {ContentVisibility::Visible, ValueId::Visible},
      {ContentVisibility::Auto, ValueId::Auto},
      {ContentVisibility::Hidden, ValueId::Hidden},
    });
  }
}
