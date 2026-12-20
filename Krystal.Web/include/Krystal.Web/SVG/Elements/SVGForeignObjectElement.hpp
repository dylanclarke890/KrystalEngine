#pragma once

#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"

namespace krys::web
{
  /// @brief The `<foreignObject>` element: content from other namespaces (HTML) laid out in a rectangle of an
  /// SVG drawing.
  /// @see https://svgwg.org/svg2-draft/embedded.html#InterfaceSVGForeignObjectElement
  class SVGForeignObjectElement final : public SVGGraphicsElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGForeignObjectElement);

  private:
    Ref<SVGAnimatedLength> _x;
    Ref<SVGAnimatedLength> _y;
    Ref<SVGAnimatedLength> _width;
    Ref<SVGAnimatedLength> _height;

  public:
    explicit SVGForeignObjectElement(Document &document) noexcept;

#pragma region SVGForeignObjectElement

    /// @see https://svgwg.org/svg2-draft/embedded.html#__svg__SVGForeignObjectElement__x
    KRYS_NODISCARD SVGAnimatedLength &XAnimated() noexcept
    {
      return *_x;
    }

    /// @see https://svgwg.org/svg2-draft/embedded.html#__svg__SVGForeignObjectElement__y
    KRYS_NODISCARD SVGAnimatedLength &YAnimated() noexcept
    {
      return *_y;
    }

    /// @see https://svgwg.org/svg2-draft/embedded.html#__svg__SVGForeignObjectElement__width
    KRYS_NODISCARD SVGAnimatedLength &WidthAnimated() noexcept
    {
      return *_width;
    }

    /// @see https://svgwg.org/svg2-draft/embedded.html#__svg__SVGForeignObjectElement__height
    KRYS_NODISCARD SVGAnimatedLength &HeightAnimated() noexcept
    {
      return *_height;
    }

#pragma endregion

    KRYS_NODISCARD const svg::Length &X() const noexcept
    {
      return _x->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Y() const noexcept
    {
      return _y->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Width() const noexcept
    {
      return _width->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Height() const noexcept
    {
      return _height->CurrentValue();
    }

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGForeignObjectElement, SVGGraphicsElement>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &style) noexcept final;

    KRYS_NODISCARD bool ChildShouldCreateRenderer(const Node &child) const noexcept final;

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;

    KRYS_NODISCARD bool IsValid() const noexcept final
    {
      return SVGTests::IsValid();
    }

    // The rectangle's lengths can be relative to the viewport.
    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept final
    {
      return true;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGForeignObjectElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGForeignObjectElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
