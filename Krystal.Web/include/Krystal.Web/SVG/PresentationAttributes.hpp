#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"

namespace krys::web
{
  class SVGElement;
}

namespace krys::web::svg
{
  /// @brief The property the attribute @p localName in @p namespaceURI is a presentation attribute for on
  /// @p element, or `PropertyId::Invalid` if it isn't one there. Only attributes in no namespace are, and the
  /// geometry properties' and `fill`'s only on the elements the table gives them.
  /// @see https://svgwg.org/svg2-draft/styling.html#PresentationAttributes
  KRYS_NODISCARD css::PropertyId PresentationAttributeProperty(const SVGElement &element,
                                                               const DOMStringAtom &localName,
                                                               const DOMStringAtom &namespaceURI) noexcept;
}
