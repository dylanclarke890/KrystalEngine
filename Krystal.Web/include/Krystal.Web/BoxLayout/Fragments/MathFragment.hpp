#pragma once

#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Rendering/MathML/MathOperator.hpp"

namespace krys::web::layout
{
  /// @brief A horizontal line a formula draws: a fraction's bar or a radical's overbar.
  struct MathRule
  {
    /// @brief The middle of its left end, relative to the border box.
    LayoutPoint Start;

    LayoutUnit Length;

    LayoutUnit Thickness;

    /// @brief Whether its ends are snapped to device pixels: a fraction's bar's are.
    bool SnapsToPixels {false};
  };

  /// @brief What a MathML element's box draws besides its children, laid out with it.
  struct MathDrawing
  {
    /// @brief The glyphs of a stretched, large or minus sign operator, or of a radical sign.
    Maybe<MathOperator> Operator;

    /// @brief Their top left, relative to the border box.
    LayoutPoint OperatorOffset;

    /// @brief Whether its content isn't painted: an operator's drawn by its own glyphs instead, or
    /// invisible.
    bool HidesContent {false};

    Maybe<MathRule> Rule;

    /// @brief What a `<menclose>`'s notations are drawn around, relative to the border box.
    Maybe<LayoutRect> EnclosedRect;
  };

  /// @brief A drawing the copies of a fragment share.
  class MathFragment final : public RefCounted<MathFragment>
  {
  public:
    const MathDrawing Drawing;

    explicit MathFragment(MathDrawing drawing) noexcept : Drawing(krys::move(drawing))
    {
    }
  };
}
