#pragma once

#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/Values/Computed/FunctionNotation.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/RangeLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include <string>

namespace krys::web::css::tests
{
  /// @brief Converts a CSSOM string to a narrow string, so Catch2 can print it.
  KRYS_NODISCARD inline std::string ToNarrow(CSSOMStringView str) noexcept
  {
    return std::string(reinterpret_cast<const char *>(str.data()), str.size());
  }

  /// @brief Serialises `value` with the default serialisation context.
  KRYS_NODISCARD inline std::string CssText(const Property &value) noexcept
  {
    return ToNarrow(value.CssText());
  }

  /// @brief @p value serialised with the default context.
  template <typename T>
  KRYS_NODISCARD CSSOMString SerialiseForTest(const T &value)
  {
    return Serialise(value);
  }
}
