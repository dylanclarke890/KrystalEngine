#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Images/Specified/Gradient.hpp"
#include "Krystal.Web/Css/Images/Specified/Types/ImageUrl.hpp"
#include "Krystal.Web/Css/Values/Generic/Indirect.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  // Defined once their parameters are, which hold images.
  struct CrossFadeFunction;
  struct FilterImageFunction;
  struct ImageSetFunction;

  /// @grammar <image> = <url> | <image()> | <image-set()> | <cross-fade()> | <element()> | <gradient>
  /// @see https://drafts.csswg.org/css-images-4/#image-values
  /// @brief Also a `filter()` image, from Filter Effects. Every kind is held on the heap: a `url()` or a
  /// gradient would make it more than ten times bigger.
  // FIXME: Support image(<color>) and element().
  struct Image : OneOf<Indirect<ImageUrl>, Indirect<Gradient>, Indirect<ImageSetFunction>,
                       Indirect<CrossFadeFunction>, Indirect<FilterImageFunction>>
  {
    using OneOf::OneOf;

    // Defined once every kind of image is.
    Image(ImageUrl url) noexcept;

    Image(Gradient gradient) noexcept;
  };

  /// @brief The image at @p url, which is already resolved and is also its text.
  /// @param initiatorType As `ImageUrl::InitiatorType`.
  KRYS_NODISCARD Image ImageAtUrl(net::Url url, CSSOMStringAtom initiatorType = null) noexcept;
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Image>
  {
    KRYS_NODISCARD Maybe<specified::Image> operator()(TokenRange &, PropertyParserState &,
                                                      const NumberParsingOptions &) noexcept;
  };
}

// The functions hold images, so they're defined once Image is.
#include "Krystal.Web/Css/Images/Specified/Types/CrossFadeFunction.hpp"
#include "Krystal.Web/Css/Images/Specified/Types/FilterImageFunction.hpp"
#include "Krystal.Web/Css/Images/Specified/Types/ImageSetFunction.hpp"

namespace krys::web::css::specified
{
  inline Image::Image(ImageUrl url) noexcept : OneOf {Indirect<ImageUrl> {krys::move(url)}}
  {
  }

  inline Image::Image(Gradient gradient) noexcept : OneOf {Indirect<Gradient> {krys::move(gradient)}}
  {
  }
}
