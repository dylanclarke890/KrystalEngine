#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css
{
  namespace detail
  {
    template <typename T>
    struct KeywordVariantFrom;

    template <ValueId... Cs>
    struct KeywordVariantFrom<Variant<KeywordValueConstant<Cs>...>>
    {
      using T = Variant<KeywordValueConstant<Cs>...>;

      KRYS_NODISCARD constexpr Maybe<T> operator()(ValueId id) const noexcept
      {
        Maybe<T> result;
        (void)((id == Cs && (result.emplace(KeywordValueConstant<Cs> {}), true)) || ...);
        return result;
      }
    };
  }

  /// @brief The keyword @p id as a @p T, a variant of keywords, or null if it isn't one of them.
  template <typename T>
  KRYS_NODISCARD constexpr Maybe<T> KeywordVariantFromId(ValueId id) noexcept
  {
    return detail::KeywordVariantFrom<T> {}(id);
  }
}
