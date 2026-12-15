#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/Types/PhysicalAreaX.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/Types/PhysicalAreaY.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  /// @brief An area given by physical axes.
  struct PhysicalArea : AnyOf<PhysicalAreaX, PhysicalAreaY>
  {
    using AnyOf::AnyOf;

    KRYS_NODISCARD constexpr const Maybe<PhysicalAreaX> &X() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD constexpr const Maybe<PhysicalAreaY> &Y() const noexcept
    {
      return Get<1>();
    }
  };
}

namespace krys::web::css::traits
{
  /// @brief The shortest serialisation: `span-all` beside a keyword explicit about its axis, and a keyword
  /// given twice, are left out.
  template <>
  struct Serialise<specified::PhysicalArea>
  {
    void operator()(StringBuilder &, const specified::PhysicalArea &) noexcept;
  };
}
