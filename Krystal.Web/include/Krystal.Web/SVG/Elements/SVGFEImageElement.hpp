#pragma once

#include "Krystal.Web/Loader/Cache/CachedImageClient.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceHandle.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"
#include "Krystal.Web/SVG/SVGURIReference.hpp"

namespace krys::web
{
  class CachedImage;
  class ImageBuffer;

  /// @brief The `<feImage>` element: an external image, or an element of the document, drawn into its
  /// subregion.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEImageElement
  class SVGFEImageElement final : public SVGFilterPrimitiveStandardAttributes,
                                  public SVGURIReference,
                                  private CachedImageClient
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEImageElement);

  private:
    Ref<SVGAnimatedPreserveAspectRatio> _preserveAspectRatio;
    Ref<SVGAnimatedString> _crossOrigin;
    CachedResourceHandle<CachedImage> _cachedImage;

  public:
    explicit SVGFEImageElement(Document &document) noexcept;

    ~SVGFEImageElement() noexcept override;

#pragma region SVGFEImageElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeimageelement-preserveaspectratio
    KRYS_NODISCARD SVGAnimatedPreserveAspectRatio &PreserveAspectRatioAnimated() noexcept
    {
      return *_preserveAspectRatio;
    }

    /// @brief The `crossorigin` attribute, limited to only known values.
    /// @note FIXME: The image request doesn't use it yet.
    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeimageelement-crossorigin
    KRYS_NODISCARD SVGAnimatedString &CrossOriginAnimated() noexcept
    {
      return *_crossOrigin;
    }

#pragma endregion

    KRYS_NODISCARD const svg::PreserveAspectRatio &PreserveAspectRatio() const noexcept
    {
      return _preserveAspectRatio->CurrentValue();
    }

    /// @brief Whether drawing the image taints the canvas it's drawn into.
    KRYS_NODISCARD bool RenderingTaintsOrigin() const noexcept;

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFEImageElement, SVGFilterPrimitiveStandardAttributes, SVGURIReference>;

  private:
    // An element the `href` points at, drawn into an image buffer, and where it's drawn.
    struct RenderedElement
    {
      RefPtr<ImageBuffer> Buffer;
      RectF ImageRect;
    };

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    void OnPostConnection() noexcept final;

    void OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept final;

    void NotifyFinished(CachedResource &) noexcept final;

    void BuildPendingResource() noexcept final;

    // Stops loading or referencing what `href` pointed at.
    void ClearResourceReferences() noexcept;

    // Loads the image `href` points at, when it isn't an element of the document.
    void RequestImageResource() noexcept;

    KRYS_NODISCARD RenderedElement
      RenderTargetElement(const GraphicsContext &destinationContext) const noexcept;

    KRYS_NODISCARD Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEImageElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEImageElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
