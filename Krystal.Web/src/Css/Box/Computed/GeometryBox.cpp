#include "Krystal.Web/Css/Box/Computed/GeometryBox.hpp"
#include "Krystal.Core/Assert.hpp"

namespace krys::web::css::computed
{
  GeometryBox ToGeometryBox(TransformBox transformBox) noexcept
  {
    switch (transformBox)
    {
      case TransformBox::ContentBox: return GeometryBox::ContentBox;
      case TransformBox::BorderBox:  return GeometryBox::BorderBox;
      case TransformBox::FillBox:    return GeometryBox::FillBox;
      case TransformBox::StrokeBox:  return GeometryBox::StrokeBox;
      case TransformBox::ViewBox:    return GeometryBox::ViewBox;
    }
    krys_debug_assert_msg(false, "Unknown transform box.");
    return GeometryBox::BorderBox;
  }
}
