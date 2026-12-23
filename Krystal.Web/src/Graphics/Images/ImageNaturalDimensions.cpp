#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD float WidthAtRatio(float height, SizeF ratio) noexcept
    {
      return height * ratio.Width() / ratio.Height();
    }

    KRYS_NODISCARD float HeightAtRatio(float width, SizeF ratio) noexcept
    {
      return width * ratio.Height() / ratio.Width();
    }
  }

  SizeF ImageNaturalDimensions::SizeFor(Maybe<float> width, Maybe<float> height,
                                        SizeF defaultSize) const noexcept
  {
    if (!width && !height)
    {
      // It's as if the dimensions it has were given.
      width = Width;
      height = Height;
    }
    if (!width && !height)
    {
      return ContainedIn(defaultSize);
    }
    if (!height)
    {
      height = Ratio.IsEmpty() ? Height.value_or(defaultSize.Height()) : HeightAtRatio(*width, Ratio);
    }
    else if (!width)
    {
      width = Ratio.IsEmpty() ? Width.value_or(defaultSize.Width()) : WidthAtRatio(*height, Ratio);
    }
    return {*width, *height};
  }

  SizeF ImageNaturalDimensions::ContainedIn(SizeF area) const noexcept
  {
    if (Ratio.IsEmpty())
    {
      return area;
    }
    auto height = HeightAtRatio(area.Width(), Ratio);
    return height <= area.Height() ? SizeF(area.Width(), height)
                                   : SizeF(WidthAtRatio(area.Height(), Ratio), area.Height());
  }

  SizeF ImageNaturalDimensions::Covering(SizeF area) const noexcept
  {
    if (Ratio.IsEmpty())
    {
      return area;
    }
    auto height = HeightAtRatio(area.Width(), Ratio);
    return height >= area.Height() ? SizeF(area.Width(), height)
                                   : SizeF(WidthAtRatio(area.Height(), Ratio), area.Height());
  }

  ImageNaturalDimensions ImageNaturalDimensions::ScaledBy(float scale) const noexcept
  {
    auto scaled = *this;
    for (auto *dimension : {&scaled.Width, &scaled.Height})
    {
      if (*dimension)
      {
        **dimension *= scale;
      }
    }
    return scaled;
  }
}
