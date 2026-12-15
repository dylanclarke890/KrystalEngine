#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <cf-image> = [ <image> | <color> ] && <percentage [0,100]>?
  /// @see https://drafts.csswg.org/css-images-4/#typedef-cf-image
  struct CrossFadeImage
  {
    Variant<Image, Color> Source;
    Maybe<Percentage<ClosedPercentageRange>> Weight;

    KRYS_NODISCARD bool operator==(const CrossFadeImage &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::CrossFadeImage>
  {
    KRYS_NODISCARD Maybe<specified::CrossFadeImage> operator()(TokenRange &, PropertyParserState &,
                                                               const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::CrossFadeImage> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Shape<specified::CrossFadeImage>
      : TupleShape<&specified::CrossFadeImage::Source, &specified::CrossFadeImage::Weight>
  {
  };
}
