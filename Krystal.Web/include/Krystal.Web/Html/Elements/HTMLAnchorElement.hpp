#pragma once

#include "Krystal.Web/Dom/Types/USVString.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"

namespace krys::web
{
  /// @see https://html.spec.whatwg.org/multipage/text-level-semantics.html#the-a-element
  class HTMLAnchorElement : public HTMLElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(HTMLAnchorElement);

  private:
    UniquePtr<DOMTokenList> _relList;
    /// @brief Whether the shift key was down when the mouse was last pressed on the link, for a drag it
    /// starts.
    bool _wasShiftKeyDownOnMouseDown {false};

  public:
    HTMLAnchorElement(Document &document) noexcept;

    ~HTMLAnchorElement() noexcept override;

#pragma region HTMLAnchorElement - https://html.spec.whatwg.org/multipage/text-level-semantics.html#htmlanchorelement

    /// @see https://html.spec.whatwg.org/multipage/text-level-semantics.html#dom-a-download
    KRYS_NODISCARD DOMString Download() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/text-level-semantics.html#dom-a-download
    void Download(DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/text-level-semantics.html#dom-a-ping
    KRYS_NODISCARD USVString Ping() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/text-level-semantics.html#dom-a-ping
    void Ping(USVString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/text-level-semantics.html#dom-a-rel
    KRYS_NODISCARD DOMString Rel() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/text-level-semantics.html#dom-a-rel
    void Rel(DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/text-level-semantics.html#dom-a-rellist
    KRYS_NODISCARD DOMTokenList &RelList() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/text-level-semantics.html#dom-a-text
    KRYS_NODISCARD DOMString Text() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/text-level-semantics.html#dom-a-text
    ExceptionOr<void> Text(DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/text-level-semantics.html#dom-a-referrerpolicy
    KRYS_NODISCARD DOMString ReferrerPolicy() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/text-level-semantics.html#dom-a-referrerpolicy
    void ReferrerPolicy(DOMString value) noexcept;

#pragma endregion

#pragma region HTMLAnchorElement (Obsolete methods) - https://html.spec.whatwg.org/multipage/obsolete.html#HTMLAnchorElement-partial

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-a-coords
    KRYS_NODISCARD DOMString Coords() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-a-coords
    void Coords(DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-a-charset
    KRYS_NODISCARD DOMString Charset() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-a-charset
    void Charset(DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-a-name
    KRYS_NODISCARD DOMString Name() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-a-name
    void Name(DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-a-rev
    KRYS_NODISCARD DOMString Rev() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-a-rev
    void Rev(DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-a-shape
    KRYS_NODISCARD DOMString Shape() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-a-shape
    void Shape(DOMString value) noexcept;

#pragma endregion

#pragma region HyperlinkElementUtils Mixin - https://html.spec.whatwg.org/multipage/links.html#hyperlinkelementutils

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-origin
    KRYS_NODISCARD USVString Origin() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-protocol
    KRYS_NODISCARD USVString Protocol() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-protocol
    void Protocol(DOMStringView value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-username
    KRYS_NODISCARD USVString Username() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-username
    void Username(DOMStringView user) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-password
    KRYS_NODISCARD USVString Password() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-password
    void Password(DOMStringView password) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-host
    KRYS_NODISCARD USVString Host() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-host
    void Host(DOMStringView value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-hostname
    KRYS_NODISCARD USVString Hostname() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-hostname
    void Hostname(DOMStringView host) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-port
    KRYS_NODISCARD USVString Port() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-port
    void Port(DOMStringView value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-pathname
    KRYS_NODISCARD USVString Pathname() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-pathname
    void Pathname(DOMStringView value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-search
    KRYS_NODISCARD USVString Search() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-search
    void Search(DOMStringView value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-hash
    KRYS_NODISCARD USVString Hash() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-hash
    void Hash(DOMStringView value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-a-hreflang
    KRYS_NODISCARD DOMString HrefLang() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-a-hreflang
    void HrefLang(DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-a-type
    KRYS_NODISCARD DOMString Type() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-a-type
    void Type(DOMString value) noexcept;

#pragma endregion

#pragma region HTMLHyperlinkElementUtils Mixin - https://html.spec.whatwg.org/multipage/links.html#htmlhyperlinkelementutils

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-href
    KRYS_NODISCARD USVString Href() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-href
    void Href(USVString value) noexcept;

    /// @brief The `href` stringifier.
    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-hyperlink-href
    KRYS_NODISCARD USVString ToString() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-a-target
    KRYS_NODISCARD DOMString Target() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/links.html#dom-a-target
    void Target(DOMString value) noexcept;

#pragma endregion

    /// @brief Links start a selection only when editable.
    KRYS_NODISCARD bool CanStartSelection() const noexcept final;

    /// @brief Follows the link, if it is one.
    /// @see https://html.spec.whatwg.org/#the-a-element:activation-behaviour
    void ActivationBehavior(Event &event) noexcept override;

    /// @brief Follows a focused link on Enter (as a simulated click), and on a click of the middle button.
    void DefaultEventHandler(Event &event) noexcept override;

    /// @brief Whether the link is followed by a click with or without @p shiftKey: always outside editable
    /// content, and inside it as `Settings::EditableLinkBehavior` says.
    KRYS_NODISCARD bool TreatLinkAsLive(bool shiftKey) const noexcept;

    /// @brief Whether the element is a link that acts as one for the last mouse press on it.
    KRYS_NODISCARD bool IsLiveLink() const noexcept;

    /// @brief A link is interactive content.
    KRYS_NODISCARD bool IsInteractiveContent() const noexcept override;

  protected:
    void OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                            Maybe<DOMStringView> value, const DOMStringAtom &namespaceURI) noexcept override;

  private:
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::HTMLAnchorElement)
  KRYS_NODISCARD static bool IsType(const krys::web::Node &target) noexcept
  {
    return target.IsHTMLElement() && Downcast<krys::web::HTMLElement>(target).IsHTMLAnchorElement();
  }

  KRYS_NODISCARD static bool IsType(const krys::web::HTMLElement &target) noexcept
  {
    return target.IsHTMLAnchorElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
