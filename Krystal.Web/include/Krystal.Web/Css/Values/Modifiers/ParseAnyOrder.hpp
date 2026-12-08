#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include <cstddef>
#include <tuple>
#include <utility>

namespace krys::web::css::traits
{
  /// @brief Parses a @p T that is `A || B || ...`: at least one of its members, each at most once, in any
  /// order. They're all a `Maybe`. `ParseParts` is for members that have to be in order.
  template <typename T>
  struct ParseAnyOrder
  {
    KRYS_NODISCARD Maybe<T> operator()(TokenRange &tokens, PropertyParserState &state,
                                       const NumberParsingOptions &) noexcept
    {
      return ParseAll(tokens, state, std::make_index_sequence<std::tuple_size_v<T>> {});
    }

  private:
    template <size_t... I>
    KRYS_NODISCARD static Maybe<T> ParseAll(TokenRange &tokens, PropertyParserState &state,
                                            std::index_sequence<I...>) noexcept
    {
      std::tuple<remove_cvref_t<std::tuple_element_t<I, T>>...> parts;
      if (!parse_property::ConsumeAnyOrder(tokens, state, std::get<I>(parts)...))
      {
        return null;
      }
      return T {krys::move(std::get<I>(parts))...};
    }
  };
}
