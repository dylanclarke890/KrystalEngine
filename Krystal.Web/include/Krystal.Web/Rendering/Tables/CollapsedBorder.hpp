#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/Css/Borders/Computed/BorderSide.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberEvaluation.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web
{
  /// @brief The box a collapsed border comes from, from the lowest priority to the highest.
  // https://drafts.csswg.org/css-tables-3/#border-conflict-resolution-algorithm
  enum class BorderPrecedence : uint8
  {
    Off,
    Table,
    ColumnGroup,
    Column,
    RowGroup,
    Row,
    Cell,
  };

  /// @brief The border that wins at an edge in the collapsing border model, and the box it comes from.
  /// @note A default-constructed one is no border: it doesn't exist.
  // https://drafts.csswg.org/css-tables-3/#border-conflict-resolution-algorithm
  class CollapsedBorder
  {
  private:
    Colour _colour;
    // Whether the border's colour is transparent, which `_colour` (resolved by the caller) doesn't keep.
    bool _transparent {false};
    css::computed::BorderStyle _style {css::computed::BorderStyle::None};
    BorderPrecedence _precedence {BorderPrecedence::Off};
    // The width when the style draws a line; see `Width()`.
    LayoutUnit _width;

  public:
    CollapsedBorder() noexcept = default;

    /// @brief The border that @p side gives, drawn in @p colour, from a box of @p precedence.
    CollapsedBorder(const css::computed::BorderSide &side, Colour colour, BorderPrecedence precedence,
                    css::ZoomFactor zoom) noexcept
        : _colour(krys::move(colour)), _transparent(side.IsTransparent()), _style(side.GetStyle()),
          _precedence(precedence), _width(side.NonZero() ? css::ToUsed<LayoutUnit>(side.Width, zoom) : 0_lu)
    {
    }

    /// @brief Whether a box gave this border; the default doesn't.
    KRYS_NODISCARD bool Exists() const noexcept
    {
      return _precedence != BorderPrecedence::Off;
    }

    /// @brief The width the border takes: 0 for `none` and `hidden`.
    KRYS_NODISCARD LayoutUnit Width() const noexcept
    {
      return _style > css::computed::BorderStyle::Hidden ? _width : 0_lu;
    }

    KRYS_NODISCARD css::computed::BorderStyle Style() const noexcept
    {
      return _style;
    }

    KRYS_NODISCARD const Colour &GetColor() const noexcept
    {
      return _colour;
    }

    KRYS_NODISCARD bool IsTransparent() const noexcept
    {
      return _transparent;
    }

    KRYS_NODISCARD BorderPrecedence Precedence() const noexcept
    {
      return _precedence;
    }

    /// @brief Whether the two borders differ at most in colour.
    KRYS_NODISCARD bool IsSameIgnoringColor(const CollapsedBorder &other) const noexcept
    {
      return Width() == other.Width() && _style == other._style && _precedence == other._precedence;
    }

    /// @brief The part of a collapsed border of @p borderWidth that lies on one side of the grid line: half,
    /// floored to device pixels, with the odd device pixel going to the side that @p roundUp is set for.
    KRYS_NODISCARD static LayoutUnit AdjustedCollapsedBorderWidth(float borderWidth, float deviceScaleFactor,
                                                                  bool roundUp) noexcept
    {
      float onePixel = 1 / deviceScaleFactor;
      return LayoutUnit {FloorToDevicePixel((borderWidth + (roundUp ? onePixel : 0)) / 2, deviceScaleFactor)};
    }
  };

  /// @brief The style a collapsed border is drawn in: `outset` and `inset` draw as `groove` and `ridge`.
  // https://drafts.csswg.org/css-tables-3/#collapsing-borders
  KRYS_NODISCARD constexpr css::computed::BorderStyle
    CollapsedBorderStyle(css::computed::BorderStyle style) noexcept
  {
    switch (style)
    {
      case css::computed::BorderStyle::Outset: return css::computed::BorderStyle::Groove;
      case css::computed::BorderStyle::Inset:  return css::computed::BorderStyle::Ridge;
      default:                                 return style;
    }
  }
}
