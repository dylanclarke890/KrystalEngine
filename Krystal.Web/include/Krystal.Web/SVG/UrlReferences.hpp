#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"

namespace krys::web
{
  class Document;
  class DocumentOrShadowRoot;
  class Element;
}

namespace krys::web::css::computed
{
  struct SVGMarkerResource;
  struct Url;
}

namespace krys::web::svg
{
  /// @brief Whether @p url references a document other than @p document: whether, apart from its fragment,
  /// it differs from the document base URL. A fragment-only URL never does.
  /// @see https://svgwg.org/svg2-draft/linking.html#processingURL-absolute
  KRYS_NODISCARD bool IsExternalReference(DOMStringView url, const Document &document) noexcept;

  /// @brief The target fragment of @p url if it's a same-document reference, otherwise empty.
  KRYS_NODISCARD DOMStringAtom FragmentIdentifier(DOMStringView url, const Document &document) noexcept;

  KRYS_NODISCARD DOMStringAtom FragmentIdentifier(const css::computed::Url &url,
                                                  const Document &document) noexcept;

  KRYS_NODISCARD DOMStringAtom FragmentIdentifier(const css::computed::SVGMarkerResource &markerResource,
                                                  const Document &document) noexcept;

  /// @brief The element a URL reference identifies, and the identifier it was looked up by.
  struct ReferenceTarget
  {
    RefPtr<web::Element> Element;
    DOMStringAtom Identifier {null};
  };

  /// @brief Identifies the element @p url targets: by its fragment, in @p externalDocument if one was
  /// fetched for it, otherwise in @p treeScope (or, inside a `<use>` element's shadow tree, the tree of the
  /// `<use>` element) if it's a same-document reference.
  /// @note A URL without a fragment identifies no element, as in Chrome; SVG 2 says it's the root element.
  /// @see https://svgwg.org/svg2-draft/linking.html#processingURL-target
  KRYS_NODISCARD ReferenceTarget TargetElement(DOMStringView url, const DocumentOrShadowRoot &treeScope,
                                               Document *externalDocument = nullptr) noexcept;

  KRYS_NODISCARD ReferenceTarget TargetElement(const css::computed::Url &url,
                                               const DocumentOrShadowRoot &treeScope,
                                               Document *externalDocument = nullptr) noexcept;
}
