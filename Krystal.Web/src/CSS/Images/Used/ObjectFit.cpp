#include "Krystal.Web/CSS/Images/Used/ObjectFit.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"

namespace krys::web::css::used
{
  RectF ObjectFitRect(const ComputedStyle &style, const RectF &box,
                      const ImageNaturalDimensions &natural) noexcept
  {
    auto size = box.Size();
    switch (style.ObjectFit())
    {
      case computed::ObjectFit::Fill:    break;
      case computed::ObjectFit::Contain: size = natural.ContainedIn(size); break;
      case computed::ObjectFit::Cover:   size = natural.Covering(size); break;
      case computed::ObjectFit::None:    size = natural.SizeFor(null, null, size); break;
      case computed::ObjectFit::ScaleDown:
      {
        // Whichever of `none` and `contain` is smaller.
        auto contained = natural.ContainedIn(size);
        size = natural.SizeFor(null, null, size);
        if (size.Width() > contained.Width() || size.Height() > contained.Height())
        {
          size = contained;
        }
        break;
      }
    }
    const auto &position = style.ObjectPosition();
    auto zoom = style.UsedZoomForLength();
    return {box.X() + ToUsed<float>(position.X, box.Width() - size.Width(), zoom),
            box.Y() + ToUsed<float>(position.Y, box.Height() - size.Height(), zoom), size.Width(),
            size.Height()};
  }
}
