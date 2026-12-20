#pragma once

#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Web/SVG/SVGURIReference.hpp"

namespace krys::web
{
  class CachedImage;

  namespace svg
  {
    class ImageElementLoader;
  }

  /// @brief The `<image>` element: an image drawn into a rectangle, fitted by `preserveAspectRatio`.
  /// @see https://svgwg.org/svg2-draft/embedded.html#InterfaceSVGImageElement
  class SVGImageElement final : public SVGGraphicsElement, public SVGURIReference
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGImageElement);

  private:
    Ref<SVGAnimatedLength> _x;
    Ref<SVGAnimatedLength> _y;
    Ref<SVGAnimatedLength> _width;
    Ref<SVGAnimatedLength> _height;
    Ref<SVGAnimatedPreserveAspectRatio> _preserveAspectRatio;
    const UniquePtr<svg::ImageElementLoader> _imageLoader;

  public:
    explicit SVGImageElement(Document &document) noexcept;

    ~SVGImageElement() noexcept override;

#pragma region SVGImageElement

    /// @see https://svgwg.org/svg2-draft/embedded.html#__svg__SVGImageElement__x
    KRYS_NODISCARD SVGAnimatedLength &XAnimated() noexcept
    {
      return *_x;
    }

    /// @see https://svgwg.org/svg2-draft/embedded.html#__svg__SVGImageElement__y
    KRYS_NODISCARD SVGAnimatedLength &YAnimated() noexcept
    {
      return *_y;
    }

    /// @see https://svgwg.org/svg2-draft/embedded.html#__svg__SVGImageElement__width
    KRYS_NODISCARD SVGAnimatedLength &WidthAnimated() noexcept
    {
      return *_width;
    }

    /// @see https://svgwg.org/svg2-draft/embedded.html#__svg__SVGImageElement__height
    KRYS_NODISCARD SVGAnimatedLength &HeightAnimated() noexcept
    {
      return *_height;
    }

    /// @see https://svgwg.org/svg2-draft/embedded.html#__svg__SVGImageElement__preserveAspectRatio
    KRYS_NODISCARD SVGAnimatedPreserveAspectRatio &PreserveAspectRatioAnimated() noexcept
    {
      return *_preserveAspectRatio;
    }

    /// @brief The `crossorigin` attribute, limited to only known values.
    /// @see https://svgwg.org/svg2-draft/embedded.html#__svg__SVGImageElement__crossOrigin
    KRYS_NODISCARD Maybe<DOMString> CrossOrigin() const noexcept;

    /// @see https://svgwg.org/svg2-draft/embedded.html#__svg__SVGImageElement__crossOrigin
    void CrossOrigin(Maybe<DOMString> value) noexcept;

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

    KRYS_NODISCARD const svg::PreserveAspectRatio &PreserveAspectRatio() const noexcept
    {
      return _preserveAspectRatio->CurrentValue();
    }

    KRYS_NODISCARD CachedImage *GetCachedImage() const noexcept;

    /// @brief The `href` attribute, or else `xlink:href`: the URL the image is loaded from.
    KRYS_NODISCARD Maybe<DOMString> ImageSourceUrl() const noexcept final;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGImageElement, SVGGraphicsElement, SVGURIReference>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    void OnInsert() noexcept final;

    void OnAdopt(Document &oldDocument) noexcept final;

    void DidAttachRenderers() noexcept final;

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;

    KRYS_NODISCARD bool HaveLoadedRequiredResources() noexcept final;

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

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGImageElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGImageElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
