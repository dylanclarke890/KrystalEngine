#pragma once

#include "Krystal.Web/SVG/Elements/SVGComponentTransferFunctionElement.hpp"

namespace krys::web
{
  /// @brief The `<feFuncB>` element: how its `<feComponentTransfer>` transfers the blue channel.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEFuncBElement
  class SVGFEFuncBElement final : public SVGComponentTransferFunctionElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEFuncBElement);

  public:
    explicit SVGFEFuncBElement(Document &document) noexcept
        : SVGComponentTransferFunctionElement(document, svg::ElementInterface::FEFuncB)
    {
    }

    KRYS_NODISCARD ComponentTransferChannel Channel() const noexcept final
    {
      return ComponentTransferChannel::Blue;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEFuncBElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEFuncBElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
