#pragma once

#include "Krystal.Web/HTML/Elements/InlineStyleSheetOwner.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"

namespace krys::web
{
  class CSSStyleSheet;

  /// @brief The `<style>` element in SVG: a style sheet made from its text, as HTML's is.
  /// @see https://svgwg.org/svg2-draft/styling.html#InterfaceSVGStyleElement
  class SVGStyleElement final : public SVGElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGStyleElement);

  private:
    html::InlineStyleSheetOwner _styleSheetOwner;

  public:
    explicit SVGStyleElement(Document &document) noexcept;

    ~SVGStyleElement() noexcept override;

#pragma region SVGStyleElement

    /// @see https://svgwg.org/svg2-draft/styling.html#__svg__SVGStyleElement__type
    KRYS_NODISCARD DOMString Type() const noexcept;

    /// @see https://svgwg.org/svg2-draft/styling.html#__svg__SVGStyleElement__type
    void Type(DOMString value) noexcept;

    /// @see https://svgwg.org/svg2-draft/styling.html#__svg__SVGStyleElement__media
    KRYS_NODISCARD DOMString Media() const noexcept;

    /// @see https://svgwg.org/svg2-draft/styling.html#__svg__SVGStyleElement__media
    void Media(DOMString value) noexcept;

    /// @see https://svgwg.org/svg2-draft/styling.html#__svg__SVGStyleElement__title
    KRYS_NODISCARD DOMString Title() const noexcept;

    /// @see https://svgwg.org/svg2-draft/styling.html#__svg__SVGStyleElement__title
    void Title(DOMString value) noexcept;

    /// @brief Whether the element's style sheet is disabled, as HTML's `<style>`.
    /// @see https://svgwg.org/svg2-draft/styling.html#__svg__SVGStyleElement__disabled
    /// @see https://html.spec.whatwg.org/multipage/semantics.html#dom-style-disabled
    KRYS_NODISCARD bool Disabled() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/semantics.html#dom-style-disabled
    void Disabled(bool value) noexcept;

#pragma endregion

#pragma region LinkStyle - https://drafts.csswg.org/cssom/#the-linkstyle-interface

    /// @brief The associated CSS style sheet, if any.
    /// @see https://drafts.csswg.org/cssom/#dom-linkstyle-sheet
    KRYS_NODISCARD CSSStyleSheet *Sheet() const noexcept
    {
      return _styleSheetOwner.Sheet();
    }

#pragma endregion

    bool SheetLoaded() noexcept final
    {
      return _styleSheetOwner.SheetLoaded(*this);
    }

    void StartLoadingDynamicSheet() noexcept final
    {
      _styleSheetOwner.StartLoadingDynamicSheet(*this);
    }

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void OnInsert() noexcept final;

    void OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept final;

    void OnChildrenChanged() noexcept final;

    void FinishParsingChildren() noexcept final;

    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept final
    {
      return false;
    }

    void NotifyLoadedSheetAndAllCriticalSubresources(bool errorOccurred) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGStyleElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGStyleElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
