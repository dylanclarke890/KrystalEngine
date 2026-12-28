#include "Krystal.Gfx/Render2D/PlaneTransform.hpp"
#include <algorithm>

namespace krys::gfx
{
  PlaneTransform PlaneTransform::Of(const TransformationMatrix &matrix) noexcept
  {
    auto transform = PlaneTransform {.Affine = AffineTransform(matrix.M11(), matrix.M12(), matrix.M21(),
                                                               matrix.M22(), matrix.M41(), matrix.M42()),
                                     .Perspective = {matrix.M14(), matrix.M24(), matrix.M44()}};
    const auto depth = matrix.M44();
    if (matrix.M14() == 0. && matrix.M24() == 0. && depth > 0. && depth != 1.)
    {
      const auto &affine = transform.Affine;
      transform.Affine = AffineTransform(affine.A() / depth, affine.B() / depth, affine.C() / depth,
                                         affine.D() / depth, affine.E() / depth, affine.F() / depth);
      transform.Perspective = {0., 0., 1.};
    }
    return transform;
  }

  PlaneTransform PlaneTransform::operator*(const AffineTransform &transform) const noexcept
  {
    const auto [x, y, w] = Perspective;
    return {.Affine = Affine * transform,
            .Perspective = {x * transform.A() + y * transform.B(), x * transform.C() + y * transform.D(),
                            x * transform.E() + y * transform.F() + w}};
  }

  double PlaneTransform::Determinant() const noexcept
  {
    const auto &m = Affine;
    const auto [x, y, w] = Perspective;
    return m.A() * (m.D() * w - m.F() * y) - m.C() * (m.B() * w - m.F() * x)
           + m.E() * (m.B() * y - m.D() * x);
  }

  Maybe<PlaneTransform> PlaneTransform::Inverse() const noexcept
  {
    if (!HasPerspective())
    {
      const auto inverse = Affine.Inverse();
      return inverse ? Maybe<PlaneTransform>(PlaneTransform {.Affine = *inverse}) : null;
    }
    const auto determinant = Determinant();
    if (determinant == 0.)
    {
      return null;
    }
    const auto &m = Affine;
    const auto [x, y, w] = Perspective;
    const auto scale = 1. / determinant;
    return PlaneTransform {.Affine =
                             AffineTransform((m.D() * w - m.F() * y) * scale, (m.F() * x - m.B() * w) * scale,
                                             (m.E() * y - m.C() * w) * scale, (m.A() * w - m.E() * x) * scale,
                                             (m.C() * m.F() - m.E() * m.D()) * scale,
                                             (m.E() * m.B() - m.A() * m.F()) * scale),
                           .Perspective = {(m.B() * y - m.D() * x) * scale, (m.C() * x - m.A() * y) * scale,
                                           (m.A() * m.D() - m.B() * m.C()) * scale}};
  }

  Maybe<RectF> PlaneTransform::SeenBounds(const RectF &rect) const noexcept
  {
    struct Seen
    {
      double X;
      double Y;
      double Depth;
    };

    const auto see = [&](double x, double y)
    {
      return Seen {.X = Affine.A() * x + Affine.C() * y + Affine.E(),
                   .Y = Affine.B() * x + Affine.D() * y + Affine.F(),
                   .Depth = Perspective[0] * x + Perspective[1] * y + Perspective[2]};
    };
    const auto left = static_cast<double>(rect.X());
    const auto top = static_cast<double>(rect.Y());
    const auto right = left + static_cast<double>(rect.Width());
    const auto bottom = top + static_cast<double>(rect.Height());
    const auto corners =
      Array<Seen, 4> {see(left, top), see(right, top), see(right, bottom), see(left, bottom)};

    // As near as anything's seen from: closer, it's too large to tell where it ends.
    constexpr auto Nearest = 1e-5;
    // Beyond any target, and still a whole number in float.
    constexpr auto Furthest = 1e6;
    auto low = Array<double, 2> {Furthest, Furthest};
    auto high = Array<double, 2> {-Furthest, -Furthest};
    auto isSeen = false;
    const auto add = [&](const Seen &point)
    {
      isSeen = true;
      const auto at = Array<double, 2> {std::clamp(point.X / point.Depth, -Furthest, Furthest),
                                        std::clamp(point.Y / point.Depth, -Furthest, Furthest)};
      for (size_t axis = 0u; axis < 2u; ++axis)
      {
        low[axis] = std::min(low[axis], at[axis]);
        high[axis] = std::max(high[axis], at[axis]);
      }
    };
    for (size_t index = 0u; index < corners.size(); ++index)
    {
      const auto &corner = corners[index];
      const auto &next = corners[(index + 1u) % corners.size()];
      if (corner.Depth >= Nearest)
      {
        add(corner);
      }
      if ((corner.Depth >= Nearest) != (next.Depth >= Nearest))
      {
        const auto along = (Nearest - corner.Depth) / (next.Depth - corner.Depth);
        add({.X = corner.X + (next.X - corner.X) * along,
             .Y = corner.Y + (next.Y - corner.Y) * along,
             .Depth = Nearest});
      }
    }
    if (!isSeen)
    {
      return null;
    }
    return RectF(static_cast<float>(low[0]), static_cast<float>(low[1]), static_cast<float>(high[0] - low[0]),
                 static_cast<float>(high[1] - low[1]));
  }

  Array<float, 3> PlaneTransform::PerspectiveF() const noexcept
  {
    return {static_cast<float>(Perspective[0]), static_cast<float>(Perspective[1]),
            static_cast<float>(Perspective[2])};
  }
}
