#include "Krystal.Paint/DropShadow.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include <cmath>

namespace krys
{
  SizeF MapBlurRadius(const AffineTransform &transform, SizeF radius) noexcept
  {
    // A Gaussian's variance along each axis after the mapping, which a blur's radius is proportional to the
    // square root of.
    const auto a = static_cast<float>(transform.A());
    const auto b = static_cast<float>(transform.B());
    const auto c = static_cast<float>(transform.C());
    const auto d = static_cast<float>(transform.D());
    const float x = radius.Width() * radius.Width();
    const float y = radius.Height() * radius.Height();
    return {std::sqrt(a * a * x + c * c * y), std::sqrt(b * b * x + d * d * y)};
  }
}
