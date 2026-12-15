#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief Exactly one of @p Ts: the `|` of a grammar, such as `normal | <self-position>`. A bracketed group
  /// nests as another (`[ <self-position> | left | right ]`).
  /// @note It derives from `Variant`, which the variant helpers and traits handle it as, so that specified
  /// values made of it need nothing else. A property's value is a strong type derived from it:
  /// `struct AlignContent : OneOf<...> { using OneOf::OneOf; };`. Values that only store one of several
  /// things, such as computed ones, use `Variant` itself.
  /// @see https://drafts.csswg.org/css-values-4/#comb-one
  template <typename... Ts>
  struct OneOf : Variant<Ts...>
  {
    using Variant<Ts...>::Variant;
  };
}
