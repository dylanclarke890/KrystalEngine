#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Dom/Types/USVString.hpp"

namespace krys::net
{
  class Url;
}

namespace krys::web
{
  class HTMLElement;
}

namespace krys::web::html::mixins
{
  /// @brief The members `<a>` and `<area>` share to read and write the parts of their URL, with `hreflang`
  /// and `type`.
  /// @see https://html.spec.whatwg.org/multipage/links.html#api-for-hyperlink-elements
  class HyperlinkElementUtils
  {
  public:
#pragma region HyperlinkElementUtils Mixin - https://html.spec.whatwg.org/multipage/links.html#hyperlinkelementutils

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-origin
    KRYS_NODISCARD static USVString Origin(const HTMLElement &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-protocol
    KRYS_NODISCARD static USVString Protocol(const HTMLElement &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-protocol
    static void Protocol(HTMLElement &element, DOMStringView value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-username
    KRYS_NODISCARD static USVString Username(const HTMLElement &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-username
    static void Username(HTMLElement &element, DOMStringView user) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-password
    KRYS_NODISCARD static USVString Password(const HTMLElement &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-password
    static void Password(HTMLElement &element, DOMStringView password) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-host
    KRYS_NODISCARD static USVString Host(const HTMLElement &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-host
    static void Host(HTMLElement &element, DOMStringView value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-hostname
    KRYS_NODISCARD static USVString Hostname(const HTMLElement &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-hostname
    static void Hostname(HTMLElement &element, DOMStringView host) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-port
    KRYS_NODISCARD static USVString Port(const HTMLElement &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-port
    static void Port(HTMLElement &element, DOMStringView value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-pathname
    KRYS_NODISCARD static USVString Pathname(const HTMLElement &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-pathname
    static void Pathname(HTMLElement &element, DOMStringView value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-search
    KRYS_NODISCARD static USVString Search(const HTMLElement &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-search
    static void Search(HTMLElement &element, DOMStringView value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-hash
    KRYS_NODISCARD static USVString Hash(const HTMLElement &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-hash
    static void Hash(HTMLElement &element, DOMStringView value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-a-hreflang
    KRYS_NODISCARD static DOMString HrefLang(const HTMLElement &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-a-hreflang
    static void HrefLang(HTMLElement &element, DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-a-type
    KRYS_NODISCARD static DOMString Type(const HTMLElement &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-a-type
    static void Type(HTMLElement &element, DOMString value) noexcept;

#pragma endregion

    /// @brief The serialization of @p url's origin: `null` for an opaque origin.
    /// @see https://html.spec.whatwg.org/multipage/browsers.html#ascii-serialisation-of-an-origin
    KRYS_NODISCARD static USVString SerializedOrigin(const net::Url &url) noexcept;

    /// @brief Parses @p string as the port of a URL with the scheme @p protocol (the URL standard's port
    /// state with a state override).
    /// @return Null if it doesn't parse; a null port for no port (or the scheme's default port).
    KRYS_NODISCARD static Maybe<Maybe<uint16>> ParsePort(DOMStringView string,
                                                         DOMStringView protocol) noexcept;

  private:
    /// @brief Sets @p element's `href` attribute to @p url, serialized.
    /// @see https://html.spec.whatwg.org/multipage/links.html#update-href
    static void UpdateHref(HTMLElement &element, const net::Url &url) noexcept;
  };
}
