#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/SVG/Specified/Types/PaintOrderKeyword.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar fill || stroke || markers
  /// @see https://svgwg.org/svg2-draft/painting.html#PaintOrderProperty
  /// @brief The first of the order, and the second when it isn't the one that follows the first by default;
  /// the rest follow in the default order (fill, stroke, markers).
  struct PaintOrderKeywords
  {
    PaintOrderKeyword First;
    Maybe<PaintOrderKeyword> Second;

    KRYS_NODISCARD bool operator==(const PaintOrderKeywords &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::PaintOrderKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Shape<specified::PaintOrderKeywords>
      : TupleShape<&specified::PaintOrderKeywords::First, &specified::PaintOrderKeywords::Second>
  {
  };
}
