#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/GeometryBox.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/RayFunction.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"

namespace krys::web::css::specified
{
  // <'offset-path'> = none | <offset-path> || <coord-box>
  // <offset-path> = <ray()> | <url> | <basic-shape>
  // https://drafts.csswg.org/motion-1/#propdef-offset-path
  struct OffsetPath
  {
    /// @brief `<offset-path> || <coord-box>`: at least one is set. A `border-box` beside a path is left out,
    /// as it's the default.
    // FIXME: The box is a <geometry-box>, which adds margin-box to <coord-box>: the spec's examples use
    // margin-box (https://github.com/w3c/fxtf-drafts/issues/481). A <url> takes no box yet.
    struct PathAndBox
    {
      /// @brief An `<offset-path>`.
      using Kind = Variant<RayFunction, Url, BasicShape>;

      Maybe<Kind> Path;
      Maybe<GeometryBox> Box;

      KRYS_NODISCARD bool operator==(const PathAndBox &) const noexcept = default;
    };

    Variant<keywords::None, PathAndBox> Value;

    KRYS_NODISCARD bool operator==(const OffsetPath &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const OffsetPath::PathAndBox &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Path;
    }
    else if constexpr (I == 1)
    {
      return value.Box;
    }
  }

  KRYS_DEFINE_TYPE_WRAPPER_GET(OffsetPath, Value);
}

namespace krys::web::css
{
  // Instantiated in OffsetPath.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::OffsetPath>;
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::OffsetPath::PathAndBox, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::OffsetPath);
