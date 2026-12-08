#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  /// @brief `<counter-name> <integer>?`, the integer filled in with the property's default when left out (1
  /// for `counter-increment`, 0 otherwise).
  struct CounterDirective
  {
    CustomIdentifier Name;
    Integer<> Value;

    KRYS_NODISCARD bool operator==(const CounterDirective &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const CounterDirective &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Name;
    }
    else if constexpr (I == 1)
    {
      return value.Value;
    }
  }

  // <'counter-reset'> = [ <counter-name> <integer>? | <reversed-counter-name> <integer>? ]+ | none
  // <'counter-increment'> = <'counter-set'> = [ <counter-name> <integer>? ]+ | none
  // https://drafts.csswg.org/css-lists/#propdef-counter-reset
  /// @brief `counter-reset`'s, `counter-increment`'s and `counter-set`'s value.
  struct CounterDirectives
  {
    Variant<keywords::None, SpaceSeparated<SmallList<CounterDirective, 0>>> Value;

    KRYS_NODISCARD bool operator==(const CounterDirectives &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(CounterDirectives, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::CounterDirective> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in CounterDirectives.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::CounterDirectives>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CounterDirective, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CounterDirectives);
