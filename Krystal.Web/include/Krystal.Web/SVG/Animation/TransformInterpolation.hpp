#pragma once

#include "Krystal.Web/SVG/Transform.hpp"

namespace krys::web::svg
{
  /// @brief The transform between @p from and @p to at @p progress, parameter by parameter (`translate`'s tx
  /// and ty, `scale`'s sx and sy, `rotate`'s angle and centre, a skew's angle), as `<animateTransform>`
  /// interpolates.
  /// @p from and @p to have the same type, which isn't `matrix`.
  /// @see https://svgwg.org/specs/animations/#AnimateTransformElement
  KRYS_NODISCARD Transform InterpolateTransforms(const Transform &from, const Transform &to,
                                                 float progress) noexcept;

  /// @brief @p first plus @p count times @p second, parameter by parameter, as `<animateTransform>`
  /// accumulates.
  /// @p first and @p second have the same type, which isn't `matrix`.
  /// @see https://svgwg.org/specs/animations/#AccumulateAttribute
  KRYS_NODISCARD Transform AddTransforms(const Transform &first, const Transform &second,
                                         uint32 count = 1) noexcept;

  /// @brief The distance between @p from and @p to for a paced `<animateTransform>`: of the translations, the
  /// scales, or the angles of a rotation (not its centre) or skew. @p from and @p to have the same type,
  /// which isn't `matrix`.
  /// @see https://svgwg.org/specs/animations/#complexDistances
  KRYS_NODISCARD float TransformDistance(const Transform &from, const Transform &to) noexcept;
}
