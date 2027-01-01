#include "Krystal.Web/SVG/Elements/SVGFEImageElement.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceLoader.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceRequest.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResource.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderingContext.hpp"
#include "Krystal.Web/SVG/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEImageElement::SVGFEImageElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEImage),
        SVGURIReference(this), _preserveAspectRatio(SVGAnimatedPreserveAspectRatio::Create(this)),
        _crossOrigin(SVGAnimatedString::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEImageElement::_preserveAspectRatio>(
        SVGNames::PreserveAspectRatioAttr());
      PropertyRegistry::RegisterProperty<&SVGFEImageElement::_crossOrigin>(SVGNames::CrossoriginAttr());
    }
  }

  SVGFEImageElement::~SVGFEImageElement() noexcept
  {
    ClearResourceReferences();
  }

  bool SVGFEImageElement::RenderingTaintsOrigin() const noexcept
  {
    if (!_cachedImage)
    {
      return false;
    }
    auto *image = _cachedImage->GetImage();
    return image && image->RenderingTaintsOrigin();
  }

  void SVGFEImageElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                           Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::PreserveAspectRatioAttr())
    {
      _preserveAspectRatio->SetBaseValInternal(
        svg::PreserveAspectRatio::FromAttribute(value.value_or(DOMStringView {})));
    }
    else if (name == SVGNames::CrossoriginAttr())
    {
      // Reflects the attribute limited to only known values; the empty string when it's absent.
      _crossOrigin->SetBaseValInternal(
        html::ReflectEnumerated<"crossorigin", HTMLElement, Maybe<DOMString>>(*this).value_or(DOMString {}));
    }
    SVGURIReference::ParseAttribute(name, value);
    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEImageElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::PreserveAspectRatioAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    if (attributeName == SVGNames::CrossoriginAttr())
    {
      return;
    }
    if (SVGURIReference::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      BuildPendingResource();
      MarkFilterEffectForRebuild();
      return;
    }
    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  void SVGFEImageElement::OnPostConnection() noexcept
  {
    SVGFilterPrimitiveStandardAttributes::OnPostConnection();
    BuildPendingResource();
  }

  void SVGFEImageElement::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    bool disconnected = oldAncestor.IsConnected() && !IsConnected();
    SVGFilterPrimitiveStandardAttributes::OnRemove(isSubtreeRoot, oldAncestor);
    if (disconnected)
    {
      ClearResourceReferences();
    }
  }

  void SVGFEImageElement::NotifyFinished(CachedResource &) noexcept
  {
    // The loaded image changes the filter's output, so its users must repaint.
    if (!IsConnected())
    {
      return;
    }
    auto *filter = DynamicDowncast<SVGElement>(ParentElement());
    if (!filter || !Is<SVGFilterElement>(*filter))
    {
      return;
    }
    if (auto *filterRenderer = filter->Renderer())
    {
      LegacyRenderSVGResource::MarkForLayoutAndParentResourceInvalidation(*filterRenderer);
    }
    if (filter->BoxStyle())
    {
      filter->MarkForLayout(dom::LayoutMark::NeedsLayout);
    }
  }

  void SVGFEImageElement::BuildPendingResource() noexcept
  {
    ClearResourceReferences();
    if (!IsConnected())
    {
      return;
    }

    // An `href` to an element of the document draws that element; any other loads an image.
    auto target = svg::TargetElement(Href(), TreeScopeForSVGReferences());
    if (auto *element = DynamicDowncast<SVGElement>(target.Element.get()))
    {
      element->AddReferencingElement(*this);
    }
    else if (!target.Element)
    {
      if (target.Identifier.View().empty() || svg::IsExternalReference(Href(), NodeDocument()))
      {
        RequestImageResource();
      }
      else
      {
        // The element may be added later.
        TreeScopeForSVGReferences().AddPendingSVGResource(target.Identifier, *this);
        krys_debug_assert(HasPendingResources());
      }
    }
    UpdateSVGRendererForElementChange();
  }

  void SVGFEImageElement::ClearResourceReferences() noexcept
  {
    if (auto cachedImage = std::exchange(_cachedImage, CachedResourceHandle<CachedImage>()))
    {
      cachedImage->RemoveClient(*this);
    }
    RemoveElementReference();
  }

  void SVGFEImageElement::RequestImageResource() noexcept
  {
    auto options = CachedResourceLoader::DefaultCachedResourceOptions();
    options.ContentSecurityPolicy = IsInUserAgentShadowTree()
                                      ? ContentSecurityPolicyImposition::SkipPolicyCheck
                                      : ContentSecurityPolicyImposition::DoPolicyCheck;
    auto &document = NodeDocument();
    CachedResourceRequest request(net::ResourceRequest(document.CompleteUrl(Href())), options);
    request.SetInitiatorType(LocalName().View());
    auto requested = document.GetCachedResourceLoader().RequestImage(krys::move(request));
    _cachedImage = requested ? *requested : CachedResourceHandle<CachedImage>();
    if (_cachedImage)
    {
      _cachedImage->AddClient(*this);
    }
  }

  RefPtr<Image> SVGFEImageElement::LoadedImage() const noexcept
  {
    if (!_cachedImage || _cachedImage->ErrorOccurred())
    {
      return nullptr;
    }
    auto image = ShareRefPtr(_cachedImage->ImageForRenderer(Renderer()));
    return image && !image->IsNull() ? image : nullptr;
  }

  RefPtr<SVGElement> SVGFEImageElement::ReferencedElement() const noexcept
  {
    if (_cachedImage)
    {
      return nullptr;
    }
    auto target = svg::TargetElement(Href(), TreeScopeForSVGReferences());
    return ShareRefPtr(DynamicDowncast<SVGElement>(target.Element.get()));
  }

  void SVGFEImageElement::AddSource(FilterPrimitive::Image &image,
                                    const GraphicsContext &destinationContext) const noexcept
  {
    if (auto loaded = LoadedImage())
    {
      if (auto nativeImage = loaded->CurrentPreTransformedNativeImage())
      {
        image.Source = SourceImage(SourceImage::ImageVariant {Ref<NativeImage>(nativeImage)});
        image.SourceRect = RectF {{}, loaded->Size()};
      }
      return;
    }
    if (auto [buffer, imageRect] = RenderTargetElement(destinationContext); buffer)
    {
      image.Source = SourceImage(SourceImage::ImageVariant {Ref<ImageBuffer>(buffer)});
      image.SourceRect = imageRect;
    }
  }

  auto SVGFEImageElement::RenderTargetElement(const GraphicsContext &destinationContext) const noexcept
    -> RenderedElement
  {
    auto element = ReferencedElement();
    // An element containing this one would draw itself.
    if (!element || dom::TreeQueries::IsShadowIncludingDescendant(*this, element.get()))
    {
      return {};
    }
    auto *renderer = element->Renderer();
    if (!renderer)
    {
      return {};
    }

    // Draw at the element's scale on screen, so it isn't blurred; rotation doesn't change the size.
    auto transform = SVGRenderingContext::CalculateTransformationToOutermostCoordinateSystem(*renderer);
    if (!transform.IsInvertible())
    {
      return {};
    }
    SizeF scale(static_cast<float>(transform.XScale()), static_cast<float>(transform.YScale()));
    auto imageRect = renderer->RepaintRectInLocalCoordinates();
    auto buffer = destinationContext.CreateScaledImageBuffer(imageRect, scale);
    if (!buffer)
    {
      return {};
    }
    SVGRenderingContext::RenderSubtreeToContext(buffer->Context(), *renderer, AffineTransform());
    return {krys::move(buffer), imageRect};
  }

  FilterPrimitive::Effect SVGFEImageElement::CreateFilterPrimitive() const noexcept
  {
    return FilterPrimitive::Image {.PreserveAspectRatio = PreserveAspectRatio()};
  }
}
