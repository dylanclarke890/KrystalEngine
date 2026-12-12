#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Masking/Specified/GeometryBox.hpp"
#include "Krystal.Web/Css/Motion/Specified/RayFunction.hpp"
#include "Krystal.Web/Css/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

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

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::OffsetPath>
  {
    KRYS_NODISCARD Maybe<specified::OffsetPath> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::OffsetPath::PathAndBox> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::OffsetPath::PathAndBox, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::OffsetPath);
