#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css::specified
{
  struct CounterIncrement;
  struct CounterReset;
  struct CounterSet;
}

namespace krys::web::css::computed
{
  /// @brief A counter and the integer that `counter-reset`, `counter-increment` or `counter-set` gives it.
  struct CounterDirective
  {
    CSSOMStringAtom Name;
    int32 Value {0};

    KRYS_NODISCARD bool operator==(const CounterDirective &) const noexcept = default;
  };

  /// @brief The computed value of one of the counter properties, in the order written: `none` is empty, and
  /// each counter appears once.
  /// @see https://drafts.csswg.org/css-lists-3/#auto-numbering
  using CounterDirectives = List<CounterDirective>;

  /// @see https://drafts.csswg.org/css-lists-3/#propdef-counter-increment
  struct CounterIncrement
  {
    CounterDirectives Value;

    KRYS_NODISCARD bool operator==(const CounterIncrement &) const noexcept = default;
  };

  /// @see https://drafts.csswg.org/css-lists-3/#propdef-counter-reset
  struct CounterReset
  {
    CounterDirectives Value;

    KRYS_NODISCARD bool operator==(const CounterReset &) const noexcept = default;
  };

  /// @see https://drafts.csswg.org/css-lists-3/#propdef-counter-set
  struct CounterSet
  {
    CounterDirectives Value;

    KRYS_NODISCARD bool operator==(const CounterSet &) const noexcept = default;
  };

  KRYS_NODISCARD inline CounterIncrement InitialCounterIncrement() noexcept
  {
    return {};
  }

  KRYS_NODISCARD inline CounterReset InitialCounterReset() noexcept
  {
    return {};
  }

  KRYS_NODISCARD inline CounterSet InitialCounterSet() noexcept
  {
    return {};
  }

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
    CounterReset Reset {InitialCounterReset()};
    CounterIncrement Increment {InitialCounterIncrement()};
    CounterSet Set {InitialCounterSet()};

    /// @brief Whether all three are `none`.
    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return Reset.Value.empty() && Increment.Value.empty() && Set.Value.empty();
    }

    /// @brief What the properties do to the counter called @p name.
    KRYS_NODISCARD CounterEffects EffectsOn(CSSOMStringView name) const noexcept;

    /// @brief The counters the properties name, each once, in the order reset, increment and set name them.
    KRYS_NODISCARD List<CSSOMStringAtom> Names() const noexcept;

    KRYS_NODISCARD bool operator==(const Counters &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::CounterIncrement>
  {
    KRYS_NODISCARD computed::CounterIncrement operator()(const specified::CounterIncrement &,
                                                         const ComputationContext &) noexcept;
  };

  template <>
  struct Serialise<computed::CounterIncrement>
  {
    void operator()(StringBuilder &, const computed::CounterIncrement &, const ComputedStyle &) noexcept;
  };

  template <>
  struct ToComputed<computed::CounterReset>
  {
    KRYS_NODISCARD computed::CounterReset operator()(const specified::CounterReset &,
                                                     const ComputationContext &) noexcept;
  };

  template <>
  struct Serialise<computed::CounterReset>
  {
    void operator()(StringBuilder &, const computed::CounterReset &, const ComputedStyle &) noexcept;
  };

  template <>
  struct ToComputed<computed::CounterSet>
  {
    KRYS_NODISCARD computed::CounterSet operator()(const specified::CounterSet &,
                                                   const ComputationContext &) noexcept;
  };

  template <>
  struct Serialise<computed::CounterSet>
  {
    void operator()(StringBuilder &, const computed::CounterSet &, const ComputedStyle &) noexcept;
  };
}
