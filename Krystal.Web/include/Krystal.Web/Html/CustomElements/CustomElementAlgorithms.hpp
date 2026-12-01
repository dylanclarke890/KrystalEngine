#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"

namespace krys::web
{
  class Document;
  class Node;
}

namespace krys::web::html
{
  class CustomElementInterface;
  class CustomElementRegistry;

  class CustomElementAlgorithms
  {
  public:
    /// @see https://dom.spec.whatwg.org/#is-a-global-custom-element-registry
    KRYS_NODISCARD static bool IsGlobalCustomElementRegistry(const CustomElementRegistry *registry) noexcept;

    /// @see https://dom.spec.whatwg.org/#effective-global-custom-element-registry
    KRYS_NODISCARD static CustomElementRegistry *
      EffectiveGlobalCustomElementRegistry(CustomElementRegistry *registry) noexcept;

    /// @brief @p document's custom element registry's effective global custom element registry.
    /// @see https://dom.spec.whatwg.org/#effective-global-custom-element-registry
    KRYS_NODISCARD static CustomElementRegistry *
      EffectiveGlobalCustomElementRegistry(Document &document) noexcept;

    /// @note Customized built-in elements aren't supported: a definition is found by its local name alone.
    /// @see https://html.spec.whatwg.org/multipage/custom-elements.html#look-up-a-custom-element-definition
    KRYS_NODISCARD static CustomElementInterface *
      LookupCustomElementDefinition(CustomElementRegistry *registry, const DOMStringAtom &namespaceURI,
                                    DOMStringAtom localName) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/custom-elements.html#look-up-a-custom-element-registry
    KRYS_NODISCARD static CustomElementRegistry *LookUpCustomElementRegistry(Node &node) noexcept;

    /// @brief The registry @p element would have from where it is: its parent's, or its document's.
    /// @see https://html.spec.whatwg.org/multipage/parsing.html#get-the-inherited-custom-element-registry
    KRYS_NODISCARD static CustomElementRegistry *
      InheritedCustomElementRegistry(const Element &element) noexcept;
  };
}
