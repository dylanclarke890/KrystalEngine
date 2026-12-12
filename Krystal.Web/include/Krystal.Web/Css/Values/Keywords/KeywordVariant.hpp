#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Keywords/Keyword.hpp"
#include <cstddef>
#include <utility>

namespace krys::web::css
{
  /// @brief Whether @p T is a variant of keywords, or of keywords and such variants (as a bracketed group of
  /// keywords nests in a grammar: `[ <self-position> | left | right ]`).
  template <typename T>
  constexpr inline bool IsKeywordVariant = false;

  namespace detail
  {
    template <typename T>
    constexpr inline bool IsKeywordOrKeywordVariant = IsKeywordVariant<T>;

    template <KeywordId C>
    constexpr inline bool IsKeywordOrKeywordVariant<Keyword<C>> = true;
  }

  template <typename... Ts>
  constexpr inline bool IsKeywordVariant<Variant<Ts...>> = (detail::IsKeywordOrKeywordVariant<Ts> && ...);

  template <DerivedFromVariant T>
  constexpr inline bool IsKeywordVariant<T> = IsKeywordVariant<VariantBase<T>>;

  /// @brief The alternative of the keyword variant @p V that is, or holds, @p keyword, if it has one.
  template <typename V>
  requires IsKeywordVariant<V>
  KRYS_NODISCARD constexpr Maybe<V> FromKeywordId(KeywordId keyword) noexcept
  {
    Maybe<V> result;
    [&]<size_t... I>(std::index_sequence<I...>)
    {
      (void)(
        [&]
        {
          using A = std::variant_alternative_t<I, VariantBase<V>>;
          if constexpr (IsKeywordVariant<A>)
          {
            if (auto nested = FromKeywordId<A>(keyword))
            {
              result = V {std::in_place_index<I>, *nested};
              return true;
            }
            return false;
          }
          else
          {
            if (A::Value != keyword)
            {
              return false;
            }
            result = V {std::in_place_index<I>, A {}};
            return true;
          }
        }()
        || ...);
    }(std::make_index_sequence<std::variant_size_v<VariantBase<V>>> {});
    return result;
  }

  /// @brief The keyword @p value holds.
  template <typename V>
  requires IsKeywordVariant<V>
  KRYS_NODISCARD constexpr KeywordId ToKeywordId(const V &value) noexcept
  {
    return krys::SwitchOn(value,
                          []<typename A>(const A &alternative)
                          {
                            if constexpr (IsKeywordVariant<A>)
                            {
                              return ToKeywordId(alternative);
                            }
                            else
                            {
                              return A::Value;
                            }
                          });
  }
}
