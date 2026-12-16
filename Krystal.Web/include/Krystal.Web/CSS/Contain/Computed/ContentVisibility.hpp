#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css::computed
{
  /// @brief Whether an element renders its contents: always, only when they're relevant to the user, or
  /// never.
  /// @see https://drafts.csswg.org/css-contain-2/#propdef-content-visibility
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
      {ContentVisibility::Visible, KeywordId::Visible},
      {ContentVisibility::Auto, KeywordId::Auto},
      {ContentVisibility::Hidden, KeywordId::Hidden},
    });
  }

  KRYS_NODISCARD constexpr ContentVisibility InitialContentVisibility() noexcept
  {
    return ContentVisibility::Visible;
  }
}

namespace krys::web::css::traits
{
  /// @brief Discrete, except that `hidden` holds only at its own end.
  /// @see https://drafts.csswg.org/css-contain-2/#content-visibility-animation
  template <>
  struct Blend<computed::ContentVisibility>
  {
    constexpr static bool HasOwnDiscreteSteps = true;

    KRYS_NODISCARD static bool CanBlend(computed::ContentVisibility, computed::ContentVisibility) noexcept
    {
      return false;
    }

    KRYS_NODISCARD computed::ContentVisibility operator()(computed::ContentVisibility from,
                                                          computed::ContentVisibility to,
                                                          const BlendingContext &context) noexcept;
  };
}
