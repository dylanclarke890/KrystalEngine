#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordValueConstant.hpp"
#include <cstddef>
#include <utility>

namespace krys::web::css
{
  /// @brief Whether @p T is a variant of keywords.
  template <typename T>
  constexpr inline bool IsKeywordVariant = false;

  template <KeywordId... Cs>
  constexpr inline bool IsKeywordVariant<Variant<KeywordValueConstant<Cs>...>> = true;

  /// @brief The alternative of the keyword variant @p V that is @p keyword, if it has one.
  template <typename V>
  requires IsKeywordVariant<V>
  KRYS_NODISCARD constexpr Maybe<V> FromKeywordId(KeywordId keyword) noexcept
  {
    Maybe<V> result;
    [&]<size_t... I>(std::index_sequence<I...>)
    {
      (void)((std::variant_alternative_t<I, V>::Value == keyword
                ? (result = V {std::variant_alternative_t<I, V> {}}, true)
                : false)
             || ...);
    }(std::make_index_sequence<std::variant_size_v<V>> {});
    return result;
  }

  /// @brief The keyword @p value holds.
  template <typename V>
  requires IsKeywordVariant<V>
  KRYS_NODISCARD constexpr KeywordId ToKeywordId(const V &value) noexcept
  {
    return krys::SwitchOn(value, [](auto keyword) { return keyword.Value; });
  }
}
