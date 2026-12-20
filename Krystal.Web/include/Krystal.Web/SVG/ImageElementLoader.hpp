#pragma once

#include "Krystal.Web/Loader/ImageLoader.hpp"

namespace krys::web
{
  class SVGImageElement;
}

namespace krys::web::svg
{
  /// @brief The image loader of `<image>`: once the image has loaded, fires `error` at the element if it
  /// failed, or else `load` once the element's required resources have loaded.
  class ImageElementLoader final : public ImageLoader
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(ImageElementLoader);

  public:
    explicit ImageElementLoader(SVGImageElement &element) noexcept;

    ~ImageElementLoader() noexcept override;

  private:
    void DispatchLoadEvent() noexcept override;
  };
}
