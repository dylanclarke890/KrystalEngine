#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"

namespace krys::web::css
{
  /// @brief What goes between the items of a list of component values when it's serialised.
  enum class ValueSeparator : uint8
  {
    /// @brief `a b`
    Space,
    /// @brief `a, b`
    Comma,
    /// @brief `a / b`
    Slash,
  };

  consteval ValueSeparator MaxEnumValue(ValueSeparator) noexcept
  {
    return ValueSeparator::Slash;
  }

  /// @brief @p separator as it's serialised between two values.
  KRYS_NODISCARD constexpr utf8_stringview ToCssText(ValueSeparator separator) noexcept
  {
    switch (separator)
    {
      case ValueSeparator::Space: return u8" ";
      case ValueSeparator::Comma: return u8", ";
      case ValueSeparator::Slash: return u8" / ";
    }
    krys_unreachable();
  }

  /// @brief What goes between the members of a tuple-like or range-like @p T when it's serialised; null for
  /// nothing.
  template <typename T>
  constexpr Maybe<ValueSeparator> SerialisationSeparator = null;

  /// @brief Whether a tuple-like @p T of two or four members leaves out those that repeat the others when
  /// it's serialised, as `margin` does.
  template <typename T>
  constexpr bool SerialisationCoalescing = false;

  /// @brief `SerialisationSeparator<T>` as text.
  template <typename T>
  constexpr CSSOMStringView SerialisationSeparatorString =
    SerialisationSeparator<T> ? CSSOMStringView {ToCssText(*SerialisationSeparator<T>)} : CSSOMStringView {};
}

/// @brief Defines what goes between the members of a type when it's serialised.
#define KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, separator)                                           \
  template <>                                                                                                \
  constexpr inline ::krys::Maybe<::krys::web::css::ValueSeparator>                                           \
    krys::web::css::SerialisationSeparator<T> = separator;
