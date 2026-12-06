#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Gradient.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"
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

  // <image> = <url> | <image()> | <image-set()> | <cross-fade()> | <element()> | <gradient>
  // https://drafts.csswg.org/css-images-4/#image-values
  // FIXME: image-set(), cross-fade() and filter() images, which are still Values.
  struct Image
  {
    Variant<ImageUrl, Gradient> Value;

    KRYS_NODISCARD bool operator==(const Image &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(Image, Value);

  /// @brief The image at @p url, which is already resolved and is also its text.
  /// @param initiatorType As `ImageUrl::InitiatorType`.
  KRYS_NODISCARD Image ImageAtUrl(net::Url url, CSSOMStringAtom initiatorType = null) noexcept;

  /// @brief Whether @p value is an image, typed or not.
  // FIXME: Only the typed check, once every image is typed.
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
