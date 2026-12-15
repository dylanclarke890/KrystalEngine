#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @brief `<counter-name> <integer>?`, the integer filled in with the property's default when left out (1
  /// for `counter-increment`, 0 otherwise).
  /// @see https://drafts.csswg.org/css-lists-3/#propdef-counter-reset
  struct CounterDirective
  {
    CustomIdentifier Name;
    Integer<> Value;

    KRYS_NODISCARD bool operator==(const CounterDirective &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::CounterDirective> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Shape<specified::CounterDirective>
      : TupleShape<&specified::CounterDirective::Name, &specified::CounterDirective::Value>
  {
  };
}
