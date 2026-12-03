#include "Krystal.Web/Graphics/Filters/FilterOutsets.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace krys::web
{
  int32 BoxBlurSize(float deviation) noexcept
  {
    if (!deviation)
    {
      return 0;
    }
    const float factor = 3 / 4.f * std::sqrt(2 * std::numbers::pi_v<float>);
    const auto size = std::max<uint32>(2, static_cast<uint32>(std::floor(deviation * factor + 0.5f)));
    return static_cast<int32>(std::min<uint32>(size, 500));
  }

  SizeI BlurSpread(const SizeF &deviation) noexcept
  {
    return {3 * BoxBlurSize(deviation.Width()) / 2, 3 * BoxBlurSize(deviation.Height()) / 2};
  }

  IntOutsets BlurOutsets(const SizeF &deviation) noexcept
  {
    const auto spread = BlurSpread(deviation);
    return {spread.Height(), spread.Width(), spread.Height(), spread.Width()};
  }

  IntOutsets DropShadowOutsets(const SizeF &offset, const SizeF &deviation) noexcept
  {
    // The blurred shadow, moved: further on the side it moves to.
    const auto spread = BlurSpread(deviation);
    auto side = [](float value)
    {
      return std::max(0, static_cast<int32>(value));
    };
    return {side(spread.Height() - offset.Height()), side(spread.Width() + offset.Width()),
            side(spread.Height() + offset.Height()), side(spread.Width() - offset.Width())};
  }

  IntOutsets OffsetOutsets(const SizeF &offset) noexcept
  {
    const auto expanded = ExpandedSizeI(offset);
    IntOutsets outsets;
    if (expanded.Height() < 0)
    {
      outsets.SetTop(-expanded.Height());
    }
    else
    {
      outsets.SetBottom(expanded.Height());
    }
    if (expanded.Width() < 0)
    {
      outsets.SetLeft(-expanded.Width());
    }
    else
    {
      outsets.SetRight(expanded.Width());
    }
    return outsets;
  }

  IntOutsets DisplacementOutsets(const SizeF &maxDisplacement) noexcept
  {
    const auto expanded = ExpandedSizeI(maxDisplacement);
    return {expanded.Height(), expanded.Width(), expanded.Height(), expanded.Width()};
  }

  SizeF ResolvedPrimitiveSize(const SizeF &size, const RectF &referenceBox,
                              SVGUnitTypes::SVGUnitType primitiveUnits) noexcept
  {
    return primitiveUnits == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX ? size * referenceBox.Size()
                                                                           : size;
  }
}
