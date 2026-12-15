#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Masking/Specified/Types/GeometryBox.hpp"
#include "Krystal.Web/Css/Motion/Specified/RayFunction.hpp"
#include "Krystal.Web/Css/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `<offset-path> || <coord-box>`: at least one is set. A `border-box` beside a path is left out,
  /// as it's the default.
  // FIXME: The box is a <geometry-box>, which adds margin-box to <coord-box>: the spec's examples use
  // margin-box (https://github.com/w3c/fxtf-drafts/issues/481). A <url> takes no box yet.
  struct OffsetPathAndBox : AnyOf<Variant<RayFunction, Url, BasicShape>, GeometryBox>
  {
    using Kind = Variant<RayFunction, Url, BasicShape>;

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

  // <'offset-path'> = none | <offset-path> || <coord-box>
  // <offset-path> = <ray()> | <url> | <basic-shape>
  // https://drafts.csswg.org/motion-1/#propdef-offset-path
  struct OffsetPath : OneOf<keywords::None, OffsetPathAndBox>
  {
    using PathAndBox = OffsetPathAndBox;

    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::OffsetPath>
  {
    KRYS_NODISCARD Maybe<specified::OffsetPath> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };
}
