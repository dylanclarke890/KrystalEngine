#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Value.hpp"
#include <string>

namespace krys::web::css::tests
{
  /// @brief Converts a CSSOM string to a narrow string, so Catch2 can print it.
  KRYS_NODISCARD inline std::string ToNarrow(CSSOMStringView str) noexcept
  {
    return std::string(reinterpret_cast<const char *>(str.data()), str.size());
  }

  /// @brief Serialises `value` with the default serialisation context.
  KRYS_NODISCARD inline std::string CssText(const Value &value) noexcept
  {
    return ToNarrow(value.CssText(DefaultSerialisationContext()));
  }

  /// @brief An image value for `https://example.com/<name>.png`, for tests that need some image.
  KRYS_NODISCARD inline Ref<TypedValue<css::specified::Image>> TestImage(utf8_stringview name) noexcept
  {
    return TypedValue<css::specified::Image>::Create(
      css::specified::ImageAtUrl(net::Url {u8"https://example.com/" + utf8_string {name} + u8".png"}));
  }

  /// @brief Collects the values `VisitChildren` visits, in order.
  KRYS_NODISCARD inline List<const Value *> Children(const Value &value) noexcept
  {
    List<const Value *> children;
    std::ignore = value.VisitChildren(
      [&](Value &child)
      {
        children.push_back(&child);
        return IterationStatus::Continue;
      });
    return children;
  }

  /// @brief @p value serialised with the default context.
  template <typename T>
  KRYS_NODISCARD CSSOMString SerialiseForTest(const T &value)
  {
    return Serialise(DefaultSerialisationContext(), value);
  }

  /// @brief A length of @p value pixels.
  KRYS_NODISCARD inline Ref<TypedValue<specified::Length<>>> Px(double value) noexcept
  {
    return TypedValue<specified::Length<>>::Create({LengthUnit::Px, value});
  }
}
