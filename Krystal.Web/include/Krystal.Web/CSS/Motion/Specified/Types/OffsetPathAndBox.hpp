#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Masking/Specified/Types/GeometryBox.hpp"
#include "Krystal.Web/CSS/Motion/Specified/Types/OffsetPathShape.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `<offset-path> || <coord-box>`: at least one is set. A `border-box` beside a path is left out,
  /// as it's the default.
  // FIXME: The box is a <geometry-box>, which adds margin-box to <coord-box>: the spec's examples use
  // margin-box. A <url> takes no box yet.
  // @see https://github.com/w3c/fxtf-drafts/issues/481
  struct OffsetPathAndBox : AnyOf<OffsetPathShape, GeometryBox>
  {
    using Kind = OffsetPathShape;

    using AnyOf::AnyOf;

    KRYS_NODISCARD const Maybe<Kind> &Path() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<GeometryBox> &Box() const noexcept
    {
      return Get<1>();
    }
  };
}
