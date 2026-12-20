#include "Krystal.Web/SVG/ImageElementLoader.hpp"
#include "Krystal.Web/DOM/Events/EventDispatcher.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/SVG/Elements/SVGImageElement.hpp"

namespace krys::web::svg
{
  ImageElementLoader::ImageElementLoader(SVGImageElement &element) noexcept : ImageLoader(element)
  {
  }

  ImageElementLoader::~ImageElementLoader() noexcept = default;

  void ImageElementLoader::DispatchLoadEvent() noexcept
  {
    if (Image()->ErrorOccurred())
    {
      (void)dom::EventDispatcher::FireEvent(event_names::Error, GetElement());
      return;
    }
    Ref element = ShareRef(Downcast<SVGImageElement>(Downcast<SVGElement>(GetElement())));
    element->SendLoadEventIfPossible();
  }
}
