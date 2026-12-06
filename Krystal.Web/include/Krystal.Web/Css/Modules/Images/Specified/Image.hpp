#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Gradient.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/Indirect.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"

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

  using CrossFadeFunction = FunctionNotation<ValueId::CrossFade, CrossFade>;
  using FilterImageFunction = FunctionNotation<ValueId::Filter, FilterImage>;
  using ImageSetFunction = FunctionNotation<ValueId::ImageSet, ImageSet>;

  // <image> = <url> | <image()> | <image-set()> | <cross-fade()> | <element()> | <gradient>
  // https://drafts.csswg.org/css-images-4/#image-values
  /// @brief Also a `filter()` image, from Filter Effects.
  struct Image
  {
    Variant<ImageUrl, Gradient, Indirect<ImageSetFunction>, Indirect<CrossFadeFunction>,
            Indirect<FilterImageFunction>>
      Value;

    KRYS_NODISCARD bool operator==(const Image &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(Image, Value);

  // type(<string>)
  using ImageSetTypeFunction = FunctionNotation<ValueId::Type, CSSOMString>;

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
    CommaSeparatedList<ImageSetOption> Options;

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
    CommaSeparatedList<CrossFadeImage> Images;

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

  /// @brief The image at @p url, which is already resolved and is also its text.
  /// @param initiatorType As `ImageUrl::InitiatorType`.
  KRYS_NODISCARD Image ImageAtUrl(net::Url url, CSSOMStringAtom initiatorType = null) noexcept;

  /// @brief Whether @p value is an image.
  KRYS_NODISCARD bool IsImage(const css::Value &value) noexcept;
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::ImageUrl>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::ImageUrl &value) noexcept;
  };

  /// @brief Depends on no computed style.
  template <>
  struct ComputedStyleDependenciesCollector<specified::ImageUrl>
  {
    void operator()(ComputedStyleDependencies &, const specified::ImageUrl &) noexcept
    {
    }
  };

  template <>
  struct ValueChildrenVisitor<specified::ImageUrl>
  {
    IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &,
                               const specified::ImageUrl &) noexcept
    {
      return IterationStatus::Continue;
    }
  };

  template <>
  struct BaseUrlDependency<specified::ImageUrl>
  {
    KRYS_NODISCARD bool operator()(const specified::ImageUrl &value) const noexcept
    {
      return !value.IsInvalid() && specified::MayDependOnBaseUrl(value.Location);
    }
  };

  // Instantiated in Image.cpp, with the serialisation and visitation of the types it holds.
  extern template class TypedValue<specified::Image>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::Image);
KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ImageSetOption, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ImageSet);
KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CrossFadeImage, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CrossFade);
KRYS_DEFINE_COMMA_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FilterImage, 2)
