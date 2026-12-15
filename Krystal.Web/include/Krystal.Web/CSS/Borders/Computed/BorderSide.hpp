#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderStyle.hpp"
#include "Krystal.Web/CSS/Borders/Computed/LineWidth.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"

namespace krys::web::css::computed
{
  /// @brief One side of a box's border: `border-<side>-color`, `-style` and `-width`, which start as their
  /// initial values.
  /// @note `Width` is the width before the style is taken into account (`ComputedWidth` gives the computed
  /// value), so that changing the style back from `none` keeps it.
  /// @see https://drafts.csswg.org/css-backgrounds-3/#border-shorthands
  struct BorderSide
  {
    // In the order of their properties, which the generated storage initialises them in.
    computed::Color Color {computed::Color::GetCurrentColor()};
    uint8 Style : EnumBitWidth<BorderStyle> {ToUnderlying(BorderStyle::None)};
    LineWidth Width {LineWidth::Length {3.0f}};

    /// @brief The computed `border-<side>-width`: 0 when the style is `none` or `hidden`.
    /// @see https://drafts.csswg.org/css-backgrounds-3/#border-width
    KRYS_NODISCARD LineWidth ComputedWidth() const noexcept
    {
      return HasVisibleStyle() ? Width : LineWidth {0.0f};
    }

    /// @brief The style, which is stored in fewer bits.
    KRYS_NODISCARD BorderStyle GetStyle() const noexcept
    {
      return static_cast<BorderStyle>(Style);
    }

    /// @brief Whether the style draws a line: anything but `none` and `hidden`.
    KRYS_NODISCARD bool HasVisibleStyle() const noexcept
    {
      return GetStyle() > BorderStyle::Hidden;
    }

    KRYS_NODISCARD bool HasHiddenStyle() const noexcept
    {
      return GetStyle() == BorderStyle::Hidden;
    }

    /// @brief Whether the border takes up space: a width, and a style other than `none`.
    KRYS_NODISCARD bool NonZero() const noexcept
    {
      return Width && GetStyle() != BorderStyle::None;
    }

    /// @brief Whether the colour is known to be fully transparent; `currentcolor` isn't known here.
    KRYS_NODISCARD bool IsTransparent() const noexcept
    {
      return Color.IsResolvedColor() && Color.GetResolvedColor().IsValid()
             && !Color.GetResolvedColor().IsVisible();
    }

    /// @brief Whether the border paints anything.
    KRYS_NODISCARD bool IsVisible() const noexcept
    {
      return NonZero() && !IsTransparent() && !HasHiddenStyle();
    }

    KRYS_NODISCARD bool operator==(const BorderSide &) const noexcept = default;
  };
}
