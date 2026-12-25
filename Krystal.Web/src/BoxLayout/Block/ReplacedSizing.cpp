#include "Krystal.Web/BoxLayout/Block/ReplacedSizing.hpp"

namespace krys::web::layout
{
  KRYS_NODISCARD LayoutSize ReplacedNaturalSize(const ElementBox &box, WritingMode writingMode) noexcept
  {
    auto size = LayoutSize(box.HasIntrinsicWidth() ? box.IntrinsicWidth() : 0_lu,
                           box.HasIntrinsicHeight() ? box.IntrinsicHeight() : 0_lu);
    return writingMode.IsVertical() ? size.TransposedSize() : size;
  }

  KRYS_NODISCARD Maybe<double> ReplacedNaturalRatio(const ElementBox &box, WritingMode writingMode) noexcept
  {
    auto ratio = box.NaturalRatio();
    return ratio && writingMode.IsVertical() ? Maybe<double>(1 / *ratio) : ratio;
  }
}
