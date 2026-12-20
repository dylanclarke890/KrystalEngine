#pragma once

#include "Krystal.Web/DOM/Types/USVString.hpp"
#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Web/SVG/SVGURIReference.hpp"

namespace krys::web
{
  class DOMTokenList;

  /// @brief The `<a>` element: a hyperlink around graphics or text, followed as HTML's are.
  /// @see https://svgwg.org/svg2-draft/linking.html#InterfaceSVGAElement
  class SVGAElement final : public SVGGraphicsElement, public SVGURIReference
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGAElement);

  private:
    Ref<SVGAnimatedString> _target;
    UniquePtr<DOMTokenList> _relList;

  public:
    explicit SVGAElement(Document &document) noexcept;

    ~SVGAElement() noexcept override;

#pragma region SVGAElement

    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__target
    KRYS_NODISCARD SVGAnimatedString &TargetAnimated() noexcept
    {
      return *_target;
    }

    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__download
    KRYS_NODISCARD DOMString Download() const noexcept;

    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__download
    void Download(DOMString value) noexcept;

    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__ping
    KRYS_NODISCARD USVString Ping() const noexcept;

    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__ping
    void Ping(USVString value) noexcept;

    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__rel
    KRYS_NODISCARD DOMString Rel() const noexcept;

    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__rel
    void Rel(DOMString value) noexcept;

    /// @brief The `rel` attribute's tokens; those that change how the link is followed are supported.
    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__relList
    KRYS_NODISCARD DOMTokenList &RelList() noexcept;

    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__hreflang
    KRYS_NODISCARD DOMString HrefLang() const noexcept;

    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__hreflang
    void HrefLang(DOMString value) noexcept;

    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__type
    KRYS_NODISCARD DOMString Type() const noexcept;

    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__type
    void Type(DOMString value) noexcept;

    /// @brief The `referrerpolicy` attribute, limited to only known values.
    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__referrerPolicy
    KRYS_NODISCARD DOMString ReferrerPolicy() const noexcept;

    /// @see https://svgwg.org/svg2-draft/linking.html#__svg__SVGAElement__referrerPolicy
    void ReferrerPolicy(DOMString value) noexcept;

#pragma endregion

    /// @brief The browsing context the link navigates: `target`'s current value.
    KRYS_NODISCARD DOMStringAtom Target() const noexcept
    {
      return DOMStringAtom {_target->CurrentValue()};
    }

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGAElement, SVGGraphicsElement, SVGURIReference>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;

    KRYS_NODISCARD bool ChildShouldCreateRenderer(const Node &child) const noexcept final;

    KRYS_NODISCARD bool IsValid() const noexcept final
    {
      return SVGTests::IsValid();
    }

    void ActivationBehavior(Event &event) noexcept final;

    void DefaultEventHandler(Event &event) noexcept final;

    KRYS_NODISCARD bool CanStartSelection() const noexcept final;

    /// @brief Follows the link: begins the SMIL animation a same-document link names, or navigates.
    void FollowTheHyperlink(Event &event) noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGAElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGAElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
