#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"

namespace krys::web::css::computed
{
  /// @brief A counter and the integer that `counter-reset`, `counter-increment` or `counter-set` gives it.
  struct CounterDirective
  {
    CSSOMStringAtom Name;
    int32 Value {0};

    KRYS_NODISCARD bool operator==(const CounterDirective &) const noexcept = default;
  };

  // <'counter-reset'>, <'counter-increment'>, <'counter-set'> = none | [ <counter-name> <integer>? ]+
  /// @brief The computed value of one of the counter properties, in the order written: `none` is empty, and
  /// each counter appears once.
  // https://drafts.csswg.org/css-lists-3/#auto-numbering
  using CounterDirectives = List<CounterDirective>;

  /// @brief What an element's counter properties do to one counter: each is the value its property gives the
  /// counter, if it names it.
  struct CounterEffects
  {
    Maybe<int32> Reset;
    Maybe<int32> Increment;
    Maybe<int32> Set;

    KRYS_NODISCARD constexpr bool operator==(const CounterEffects &) const noexcept = default;
  };

  /// @brief An element's `counter-reset`, `counter-increment` and `counter-set`.
  struct Counters
  {
    CounterDirectives Reset;
    CounterDirectives Increment;
    CounterDirectives Set;

    /// @brief Whether all three are `none`.
    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return Reset.empty() && Increment.empty() && Set.empty();
    }

    /// @brief What the properties do to the counter called @p name.
    KRYS_NODISCARD CounterEffects EffectsOn(CSSOMStringView name) const noexcept;

    /// @brief The counters the properties name, each once, in the order reset, increment and set name them.
    KRYS_NODISCARD List<CSSOMStringAtom> Names() const noexcept;

    KRYS_NODISCARD bool operator==(const Counters &) const noexcept = default;
  };
}
