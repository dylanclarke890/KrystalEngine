#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/Svg/SVGUnitTypes.hpp"

namespace krys::web
{
  /// @brief The size of each of the three box blurs approximating a Gaussian blur with @p deviation: none for
  /// none, else at least 2 and at most 500 (more barely changes the result but spreads it a long way).
  /// @see https://drafts.csswg.org/filter-effects-1/#feGaussianBlurElement
  KRYS_NODISCARD int32 BoxBlurSize(float deviation) noexcept;

  /// @brief How far a Gaussian blur with @p deviation spreads, across and down: three half box blurs.
  KRYS_NODISCARD SizeI BlurSpread(const SizeF &deviation) noexcept;

  /// @brief How far a Gaussian blur with @p deviation draws past its input.
  KRYS_NODISCARD IntOutsets BlurOutsets(const SizeF &deviation) noexcept;

  /// @brief How far a drop shadow moved by @p offset and blurred by @p deviation draws past its input.
  KRYS_NODISCARD IntOutsets DropShadowOutsets(const SizeF &offset, const SizeF &deviation) noexcept;

  /// @brief How far moving the input by @p offset draws past it.
  KRYS_NODISCARD IntOutsets OffsetOutsets(const SizeF &offset) noexcept;

  /// @brief How far a displacement map moving pixels at most @p maxDisplacement draws past its input.
  KRYS_NODISCARD IntOutsets DisplacementOutsets(const SizeF &maxDisplacement) noexcept;

  /// @brief @p size in user space: a fraction of @p referenceBox's size in object bounding box units.
  KRYS_NODISCARD SizeF ResolvedPrimitiveSize(const SizeF &size, const RectF &referenceBox,
                                             SVGUnitTypes::SVGUnitType primitiveUnits) noexcept;
}
