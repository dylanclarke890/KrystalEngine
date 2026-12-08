#pragma once

#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
#include <tuple>

namespace krys::web::css
{
  /// @brief Whether properties take comma-separated lists of @p T that are read an item at a time, such as
  /// the layers of `background-image`. Their specified type is `CommaSeparatedList<T>`.
  template <typename T>
  constexpr inline bool IsListItem = false;

  namespace detail
  {
    template <typename T>
    constexpr inline bool IsItemList = false;

    template <typename T>
    constexpr inline bool IsItemList<CommaSeparatedList<T>> = IsListItem<T>;
  }

  template <ValueId C>
  KRYS_NODISCARD constexpr ValueId SpecifiedKeyword(const KeywordValueConstant<C> &) noexcept
  {
    return C;
  }

  /// @brief A function isn't a keyword, even when its only argument is.
  template <ValueId C, typename T>
  KRYS_NODISCARD constexpr ValueId SpecifiedKeyword(const FunctionNotation<C, T> &) noexcept
  {
    return ValueId::Invalid;
  }

  /// @brief The keyword @p value is, if it's only a keyword (through variants and single-value wrappers);
  /// otherwise `ValueId::Invalid`.
  template <typename T>
  KRYS_NODISCARD ValueId SpecifiedKeyword(const T &value) noexcept
  {
    if constexpr (requires { value.Keyword(); })
    {
      auto keyword = value.Keyword();
      return keyword ? keyword->Value : ValueId::Invalid;
    }
    else if constexpr (detail::IsItemList<T>)
    {
      return value.size() == 1uz ? SpecifiedKeyword(value[0]) : ValueId::Invalid;
    }
    else if constexpr (VariantLike<T>)
    {
      return krys::SwitchOn(value, [](const auto &alternative) { return SpecifiedKeyword(alternative); });
    }
    else if constexpr (TupleLike<T>)
    {
      if constexpr (std::tuple_size_v<T> == 1uz)
      {
        return SpecifiedKeyword(get<0>(value));
      }
      else
      {
        return ValueId::Invalid;
      }
    }
    else
    {
      return ValueId::Invalid;
    }
  }
}
