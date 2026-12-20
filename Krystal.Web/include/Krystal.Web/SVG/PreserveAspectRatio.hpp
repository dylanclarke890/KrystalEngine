#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/GeometryForward.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"

namespace krys
{
  class AffineTransform;
}

namespace krys::web::svg
{
  /// @brief The `<align>` of `preserveAspectRatio`: no uniform scaling, or which edges or midpoints of the
  /// viewBox line up with the SVG viewport's.
  /// @see https://svgwg.org/svg2-draft/coords.html#PreserveAspectRatioAttribute
  enum class Alignment : uint8
  {
    None,
    XMinYMin,
    XMidYMin,
    XMaxYMin,
    XMinYMid,
    XMidYMid,
    XMaxYMid,
    XMinYMax,
    XMidYMax,
    XMaxYMax,
  };

  consteval Alignment MaxEnumValue(Alignment) noexcept
  {
    return Alignment::XMaxYMax;
  }

  /// @brief The `<meetOrSlice>` of `preserveAspectRatio`: whether the viewBox fits in the SVG viewport or
  /// covers it.
  /// @see https://svgwg.org/svg2-draft/coords.html#PreserveAspectRatioAttribute
  enum class MeetOrSlice : uint8
  {
    Meet,
    Slice,
  };

  consteval MeetOrSlice MaxEnumValue(MeetOrSlice) noexcept
  {
    return MeetOrSlice::Slice;
  }

  /// @brief A `preserveAspectRatio` value: how a viewBox (or an image) scales into the SVG viewport (or its
  /// reference rectangle).
  /// @see https://svgwg.org/svg2-draft/coords.html#PreserveAspectRatioAttribute
  class PreserveAspectRatio
  {
  private:
    svg::Alignment _align {svg::Alignment::XMidYMid};
    svg::MeetOrSlice _meetOrSlice {svg::MeetOrSlice::Meet};

  public:
    /// @brief The initial value, `xMidYMid meet`.
    constexpr PreserveAspectRatio() noexcept = default;

    constexpr PreserveAspectRatio(svg::Alignment align, svg::MeetOrSlice meetOrSlice) noexcept
        : _align(align), _meetOrSlice(meetOrSlice)
    {
    }

    /// @brief Parses @p string as `<align> <meetOrSlice>?`.
    /// @return The value, or null if @p string isn't one.
    KRYS_NODISCARD static Maybe<PreserveAspectRatio> Parse(DOMStringView string) noexcept;

    /// @brief Parses `<align> <meetOrSlice>?` from the start of @p buffer, consuming it and the whitespace
    /// after it.
    /// @return The value, or null if @p buffer doesn't start with one.
    KRYS_NODISCARD static Maybe<PreserveAspectRatio> ParsePrefix(DOMStringView &buffer) noexcept;

    /// @brief @p string's value, or the initial value if it isn't one.
    KRYS_NODISCARD static PreserveAspectRatio FromAttribute(DOMStringView string) noexcept
    {
      return Parse(string).value_or(PreserveAspectRatio {});
    }

    KRYS_NODISCARD constexpr svg::Alignment Align() const noexcept
    {
      return _align;
    }

    KRYS_NODISCARD constexpr svg::MeetOrSlice MeetOrSlice() const noexcept
    {
      return _meetOrSlice;
    }

    /// @brief The transform from @p viewBox to an SVG viewport of @p viewportSize at the origin; the identity
    /// if either is empty.
    /// @see https://svgwg.org/svg2-draft/coords.html#ComputingAViewportsTransform
    KRYS_NODISCARD AffineTransform ViewBoxTransform(const RectF &viewBox, SizeF viewportSize) const noexcept;

    /// @brief Fits an image of @p sourceRect into @p destinationRect: shrinks @p destinationRect to the
    /// image's area for `meet`, or @p sourceRect to the part that's drawn for `slice`.
    /// @see https://svgwg.org/svg2-draft/coords.html#PreserveAspectRatioAttribute
    void FitImage(RectF &destinationRect, RectF &sourceRect) const noexcept;

    KRYS_NODISCARD DOMString ToString() const noexcept;

    KRYS_NODISCARD friend constexpr bool operator==(const PreserveAspectRatio &,
                                                    const PreserveAspectRatio &) noexcept = default;
  };
}
