#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Gfx/Render2D/AffineTransformFloats.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"

namespace krys::gfx
{
  /// @brief Where a plane in 3D is seen: a point's position by `Affine`, divided by its depth.
  struct PlaneTransform
  {
    AffineTransform Affine {};
    /// @brief The depth of the point x, y: `Perspective[0] x + Perspective[1] y + Perspective[2]`. What isn't
    /// above 0 is behind the viewer.
    Array<double, 3> Perspective {0., 0., 1.};

    /// @brief How @p matrix has the plane z = 0. One that's the same depth all over has no perspective left.
    KRYS_NODISCARD static PlaneTransform Of(const TransformationMatrix &matrix) noexcept;

    KRYS_NODISCARD constexpr bool HasPerspective() const noexcept
    {
      return Perspective != Array<double, 3> {0., 0., 1.};
    }

    /// @brief This after @p transform.
    KRYS_NODISCARD PlaneTransform operator*(const AffineTransform &transform) const noexcept;

    KRYS_NODISCARD double Determinant() const noexcept;

    /// @brief The transform from where it's seen back to the plane, whose depths are one over this one's; or
    /// null if it's seen edge on.
    KRYS_NODISCARD Maybe<PlaneTransform> Inverse() const noexcept;

    /// @brief The bounds of what's seen of @p rect, or null if it's all behind the viewer.
    KRYS_NODISCARD Maybe<RectF> SeenBounds(const RectF &rect) const noexcept;

    KRYS_NODISCARD Array<float, 3> PerspectiveF() const noexcept;
  };
}
