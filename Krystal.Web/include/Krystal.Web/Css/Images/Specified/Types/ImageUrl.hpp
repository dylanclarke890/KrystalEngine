#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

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
}

namespace krys::web::css::traits
{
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
