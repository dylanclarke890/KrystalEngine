#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief Exactly one of @p Ts: the `|` of a grammar, such as `normal | <self-position>`. A bracketed group
  /// nests as another (`[ <self-position> | left | right ]`).
  /// @note It's a `Variant`, and brings the traits for parsing, serialising, converting and blending one, so
  /// that specified values made of it need nothing else. Values that only store one of several things, such
  /// as computed ones, use `Variant` itself.
  // https://drafts.csswg.org/css-values-4/#comb-one
  template <typename... Ts>
  using OneOf = Variant<Ts...>;
}
