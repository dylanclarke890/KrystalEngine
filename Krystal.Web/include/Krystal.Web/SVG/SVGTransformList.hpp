#pragma once

#include "Krystal.Web/Geometry/DOMMatrix2DInit.hpp"
#include "Krystal.Web/SVG/Properties/ValuePropertyList.hpp"
#include "Krystal.Web/SVG/SVGTransform.hpp"

namespace krys::web
{
  /// @brief A list of `SVGTransform`s: the transform functions of a `transform` attribute.
  /// @see https://svgwg.org/svg2-draft/coords.html#InterfaceSVGTransformList
  class SVGTransformList final : public svg::ValuePropertyList<SVGTransform>
  {
    using Base = svg::ValuePropertyList<SVGTransform>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<SVGTransformList> Create() noexcept
    {
      return AdoptRef(*new SVGTransformList());
    }

    KRYS_NODISCARD static Ref<SVGTransformList> Create(svg::PropertyOwner *owner,
                                                       svg::PropertyAccess access) noexcept
    {
      return AdoptRef(*new SVGTransformList(owner, access));
    }

    KRYS_NODISCARD static Ref<SVGTransformList> Create(const SVGTransformList &other,
                                                       svg::PropertyAccess access) noexcept
    {
      return AdoptRef(*new SVGTransformList(other, access));
    }

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGTransformList__createSVGTransformFromMatrix
    KRYS_NODISCARD static ExceptionOr<Ref<SVGTransform>>
      CreateSVGTransformFromMatrix(DOMMatrix2DInit &&matrixInit) noexcept;

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGTransformList__consolidate
    ExceptionOr<RefPtr<SVGTransform>> Consolidate() noexcept;

    /// @brief The matrices of the transforms multiplied in order.
    KRYS_NODISCARD AffineTransform Concatenate() const noexcept;

    /// @brief Sets the list to the transforms of a `transform` attribute's @p value, or empties it if the
    /// value is in error. Items whose transform function stays the same are kept, changed in place.
    void Parse(DOMStringView value) noexcept;

    KRYS_NODISCARD DOMString ValueAsString() const noexcept override;
  };
}
