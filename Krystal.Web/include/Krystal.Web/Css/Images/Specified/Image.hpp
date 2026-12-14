#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/Css/Images/Specified/Gradient.hpp"
#include "Krystal.Web/Css/Values/Generic/Indirect.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief An image named by a `url()`.
  /// @see https://drafts.csswg.org/css-images-4/#url-notation
  struct ImageUrl
  {
    Url Location;
    /// @brief What asked for the image, as Resource Timing reports it: null for `css`, or the element whose
    /// attribute (`<body background>`, say) gave it. It's neither compared nor serialised.
    /// @see https://w3c.github.io/resource-timing/#dom-performanceresourcetiming-initiatortype
    CSSOMStringAtom InitiatorType;

    /// @brief The computed value of an image that can't be shown, which has no URL and serialises as nothing.
    KRYS_NODISCARD static ImageUrl Invalid() noexcept
    {
      return {.Location = Url::None(), .InitiatorType = {}};
    }

    KRYS_NODISCARD bool IsInvalid() const noexcept
    {
      return Location.IsNone();
    }

    KRYS_NODISCARD bool operator==(const ImageUrl &other) const noexcept
    {
      return Location == other.Location;
    }
  };

  struct CrossFade;
  struct FilterImage;
  struct ImageSet;

  // Defined once their parameters are, which hold images.
  struct CrossFadeFunction;
  struct FilterImageFunction;
  struct ImageSetFunction;

  // <image> = <url> | <image()> | <image-set()> | <cross-fade()> | <element()> | <gradient>
  // https://drafts.csswg.org/css-images-4/#image-values
  /// @brief Also a `filter()` image, from Filter Effects.
  struct Image : OneOf<ImageUrl, Gradient, Indirect<ImageSetFunction>, Indirect<CrossFadeFunction>,
                       Indirect<FilterImageFunction>>
  {
    using OneOf::OneOf;
  };

  // type(<string>)
  struct ImageSetTypeFunction : Function<keywords::Type, CSSOMString>
  {
  };

  // <image-set-option> = [ <image> | <string> ] [ <resolution> || type(<string>) ]?
  // https://drafts.csswg.org/css-images-4/#typedef-image-set-option
  /// @brief A `<string>` is held as the `url()` image it names, and a missing resolution as `1x`.
  struct ImageSetOption
  {
    Image Source;
    Resolution<> Density;
    Maybe<ImageSetTypeFunction> Type;

    KRYS_NODISCARD bool operator==(const ImageSetOption &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ImageSetOption &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Source;
    }
    else if constexpr (I == 1)
    {
      return value.Density;
    }
    else if constexpr (I == 2)
    {
      return value.Type;
    }
  }

  // <image-set()> = image-set( <image-set-option># )
  // https://drafts.csswg.org/css-images-4/#funcdef-image-set
  struct ImageSet
  {
    CommaSeparated<SmallList<ImageSetOption, 0>> Options;

    KRYS_NODISCARD bool operator==(const ImageSet &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ImageSet, Options);

  // <cf-image> = <percentage [0,100]>? && [ <image> | <color> ]
  // https://drafts.csswg.org/css-images-4/#typedef-cf-image
  struct CrossFadeImage
  {
    Variant<Image, Color> Source;
    Maybe<Percentage<ClosedPercentageRange>> Weight;

    KRYS_NODISCARD bool operator==(const CrossFadeImage &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const CrossFadeImage &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Source;
    }
    else if constexpr (I == 1)
    {
      return value.Weight;
    }
  }

  // cross-fade() = cross-fade( <cf-image># )
  // https://drafts.csswg.org/css-images-4/#funcdef-cross-fade
  struct CrossFade
  {
    CommaSeparated<SmallList<CrossFadeImage, 0>> Images;

    KRYS_NODISCARD bool operator==(const CrossFade &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(CrossFade, Images);

  // filter() = filter( [ <image> | <string> ], <filter-value-list> )
  // https://drafts.csswg.org/filter-effects-1/#funcdef-filter
  /// @brief A `<string>` is held as the `url()` image it names; the filter isn't `none`.
  struct FilterImage
  {
    Image Source;
    Filter Effects;

    KRYS_NODISCARD bool operator==(const FilterImage &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const FilterImage &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Source;
    }
    else if constexpr (I == 1)
    {
      return value.Effects;
    }
  }

  // cross-fade(), filter() and image-set() as images.
  struct CrossFadeFunction : Function<keywords::CrossFade, CrossFade>
  {
  };

  struct FilterImageFunction : Function<keywords::Filter, FilterImage>
  {
  };

  struct ImageSetFunction : Function<keywords::ImageSet, ImageSet>
  {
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

  template <>
  struct Parse<specified::CrossFadeImage>
  {
    KRYS_NODISCARD Maybe<specified::CrossFadeImage> operator()(TokenRange &, PropertyParserState &,
                                                               const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::CrossFade> : ParseParts<specified::CrossFade>
  {
  };

  template <>
  struct Parse<specified::FilterImage>
  {
    KRYS_NODISCARD Maybe<specified::FilterImage> operator()(TokenRange &, PropertyParserState &,
                                                            const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::ImageSetOption> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Serialise<specified::CrossFadeImage> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Serialise<specified::FilterImage> : SerialiseSeparated<ValueSeparator::Comma>
  {
  };

  template <>
  struct Serialise<specified::ImageUrl>
  {
    void operator()(StringBuilder &builder, const specified::ImageUrl &value) noexcept;
  };

  /// @brief Depends on no computed style.
  template <>
  struct CollectDependencies<specified::ImageUrl>
  {
    void operator()(ComputedStyleDependencies &, const specified::ImageUrl &) noexcept
    {
    }
  };

  template <>
  struct MayDependOnBaseUrlIn<specified::ImageUrl>
  {
    KRYS_NODISCARD bool operator()(const specified::ImageUrl &value) const noexcept
    {
      return !value.IsInvalid() && specified::MayDependOnBaseUrl(value.Location);
    }
  };
}
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ImageSetOption, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ImageSet);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CrossFadeImage, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CrossFade);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FilterImage, 2)
