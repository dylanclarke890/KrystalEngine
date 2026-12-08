#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/MinimallySerialisingSpaceSeparatedPair.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <'initial-letter'> = normal | <number [0,∞]>{1,2}
  // https://drafts.csswg.org/css-inline-3/#propdef-initial-letter
  /// @brief `normal`, or the letter's size in lines and how many it sinks (its size when left out).
  struct InitialLetter
  {
    Variant<keywords::Normal, MinimallySerialisingSpaceSeparatedPair<Number<NonNegative>>> Value;

    KRYS_NODISCARD bool operator==(const InitialLetter &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(InitialLetter, Value);
}

namespace krys::web::css
{
  // Instantiated in InitialLetter.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::InitialLetter>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::InitialLetter);
