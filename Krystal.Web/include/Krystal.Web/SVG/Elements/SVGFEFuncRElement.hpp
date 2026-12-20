#pragma once

#include "Krystal.Web/SVG/Elements/SVGComponentTransferFunctionElement.hpp"

namespace krys::web
{
  /// @brief The `<feFuncR>` element: how its `<feComponentTransfer>` transfers the red channel.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEFuncRElement
  class SVGFEFuncRElement final : public SVGComponentTransferFunctionElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEFuncRElement);

  public:
    explicit SVGFEFuncRElement(Document &document) noexcept
        : SVGComponentTransferFunctionElement(document, svg::ElementInterface::FEFuncR)
    {
    }

    KRYS_NODISCARD ComponentTransferChannel Channel() const noexcept final
    {
      return ComponentTransferChannel::Red;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEFuncRElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEFuncRElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
