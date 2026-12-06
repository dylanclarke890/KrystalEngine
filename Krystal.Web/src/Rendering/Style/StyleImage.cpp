#include "Krystal.Web/Rendering/Style/StyleImage.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"

namespace krys::web
{
  Ref<css::Value> StyleImage::ComputedStyleValue(const RenderStyle &style) const noexcept
  {
    return css::TypedValue<css::specified::Image>::Create(ToSpecified(style));
  }
}
