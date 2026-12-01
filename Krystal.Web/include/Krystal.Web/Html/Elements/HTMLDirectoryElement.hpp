#pragma once

#include "Krystal.Web/Html/Elements/HTMLElement.hpp"

namespace krys::web
{
  /// @brief The obsolete `dir` element.
  /// @see https://html.spec.whatwg.org/multipage/obsolete.html#other-elements%2C-attributes-and-apis
  class HTMLDirectoryElement final : public HTMLElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(HTMLDirectoryElement);

  public:
    explicit HTMLDirectoryElement(Document &document) noexcept;

#pragma region HTMLDirectoryElement - https://html.spec.whatwg.org/multipage/obsolete.html#htmldirectoryelement

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-dir-compact
    KRYS_NODISCARD bool Compact() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-dir-compact
    void Compact(bool value) noexcept;

#pragma endregion
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::HTMLDirectoryElement)
  KRYS_NODISCARD static bool IsType(const krys::web::HTMLElement &target) noexcept
  {
    return target.IsHTMLDirectoryElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
