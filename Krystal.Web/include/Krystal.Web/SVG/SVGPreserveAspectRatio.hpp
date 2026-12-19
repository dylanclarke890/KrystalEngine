#pragma once

#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include "Krystal.Web/SVG/PreserveAspectRatio.hpp"
#include "Krystal.Web/SVG/Properties/ValueProperty.hpp"

namespace krys::web
{
  /// @brief A `preserveAspectRatio` value exposed to the DOM, reflecting the attribute.
  /// @see https://svgwg.org/svg2-draft/coords.html#InterfaceSVGPreserveAspectRatio
  class SVGPreserveAspectRatio : public svg::ValueProperty<svg::PreserveAspectRatio>
  {
    using Base = svg::ValueProperty<svg::PreserveAspectRatio>;
    using Base::_value;
    using Base::Base;

  public:
    enum : uint16
    {
      SVG_PRESERVEASPECTRATIO_UNKNOWN = 0,
      SVG_PRESERVEASPECTRATIO_NONE = 1,
      SVG_PRESERVEASPECTRATIO_XMINYMIN = 2,
      SVG_PRESERVEASPECTRATIO_XMIDYMIN = 3,
      SVG_PRESERVEASPECTRATIO_XMAXYMIN = 4,
      SVG_PRESERVEASPECTRATIO_XMINYMID = 5,
      SVG_PRESERVEASPECTRATIO_XMIDYMID = 6,
      SVG_PRESERVEASPECTRATIO_XMAXYMID = 7,
      SVG_PRESERVEASPECTRATIO_XMINYMAX = 8,
      SVG_PRESERVEASPECTRATIO_XMIDYMAX = 9,
      SVG_PRESERVEASPECTRATIO_XMAXYMAX = 10,
    };

    enum : uint16
    {
      SVG_MEETORSLICE_UNKNOWN = 0,
      SVG_MEETORSLICE_MEET = 1,
      SVG_MEETORSLICE_SLICE = 2,
    };

    KRYS_NODISCARD static Ref<SVGPreserveAspectRatio> Create(svg::PropertyOwner *owner,
                                                             svg::PropertyAccess access,
                                                             svg::PreserveAspectRatio value = {}) noexcept
    {
      return AdoptRef(*new SVGPreserveAspectRatio(owner, access, value));
    }

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGPreserveAspectRatio__align
    KRYS_NODISCARD uint16 Align() const noexcept
    {
      // 1. Let value reflect the base value of a preserveAspectRatio attribute.
      // 2. Return the constant value as specified in the alignment constant table above for the alignment
      //    keyword in value.
      return static_cast<uint16>(_value.Align()) + SVG_PRESERVEASPECTRATIO_NONE;
    }

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGPreserveAspectRatio__align
    ExceptionOr<void> SetAlign(uint16 value) noexcept;

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGPreserveAspectRatio__meetOrSlice
    KRYS_NODISCARD uint16 MeetOrSlice() const noexcept
    {
      // 1. Let value be a preserveAspectRatio value that reflects the base value of a preserveAspectRatio
      //    attribute value is the current non-animated value of the attribute.
      // 2. If the meet-or-slice value is not present in value, then return SVG_MEETORSLICE_MEET.
      // 3. Otherwise, the meet-or-slice value is present. Return the constant value as specified in the
      //    meet-or-slice constant table above for the meet-or-slice keyword in value.
      return static_cast<uint16>(_value.MeetOrSlice()) + SVG_MEETORSLICE_MEET;
    }

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGPreserveAspectRatio__meetOrSlice
    ExceptionOr<void> SetMeetOrSlice(uint16 value) noexcept;

    KRYS_NODISCARD DOMString ValueAsString() const noexcept override
    {
      return _value.ToString();
    }
  };
}
