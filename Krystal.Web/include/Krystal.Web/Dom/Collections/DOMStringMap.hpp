#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"

namespace krys::web
{
  class Element;

  /// @brief An element's `data-*` attributes, named as properties: `data-foo-bar` is `fooBar`.
  /// @see https://html.spec.whatwg.org/multipage/dom.html#embedding-custom-non-visible-data-with-the-data-*-attributes
  class DOMStringMap
  {
    KRYS_NON_COPY_MOVABLE(DOMStringMap);

  private:
    Element &_element;

  public:
    explicit DOMStringMap(Element &element) noexcept : _element(element)
    {
    }

#pragma region DOMStringMap - https://html.spec.whatwg.org/multipage/dom.html#domstringmap

    /// @brief The value of the `data-*` attribute with the property name @p name, if there is one.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-domstringmap-nameditem
    KRYS_NODISCARD Maybe<DOMString> NamedItem(DOMStringView name) const noexcept;

    /// @brief Sets the `data-*` attribute with the property name @p name to @p value: a `SyntaxError` if
    /// @p name has a `-` before an ASCII lowercase letter, an `InvalidCharacterError` if the attribute name
    /// isn't valid.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-domstringmap-setitem
    ExceptionOr<void> SetNamedItem(DOMStringView name, DOMString value) noexcept;

    /// @brief Removes the `data-*` attribute with the property name @p name.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-domstringmap-removeitem
    void DeleteNamedProperty(DOMStringView name) noexcept;

#pragma endregion

    /// @brief Whether a `data-*` attribute of the element has the property name @p name.
    /// @see https://webidl.spec.whatwg.org/#dfn-supported-property-names
    KRYS_NODISCARD bool IsSupportedPropertyName(DOMStringView name) const noexcept;

    /// @brief The property names of the element's `data-*` attributes, in the order of its attribute list.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#concept-domstringmap-pairs
    KRYS_NODISCARD List<DOMString> SupportedPropertyNames() const noexcept;
  };
}
