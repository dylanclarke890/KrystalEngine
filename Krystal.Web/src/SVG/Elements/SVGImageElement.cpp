#include "Krystal.Web/SVG/Elements/SVGImageElement.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderImageResource.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGImage.hpp"
#include "Krystal.Web/SVG/ImageElementLoader.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGImageElement::SVGImageElement(Document &document) noexcept
      : SVGGraphicsElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Image),
        SVGURIReference(this), _x(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _y(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _width(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _height(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _preserveAspectRatio(SVGAnimatedPreserveAspectRatio::Create(this)),
        _imageLoader(CreateUnique<svg::ImageElementLoader>(*this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGImageElement::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGImageElement::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGImageElement::_width>(SVGNames::WidthAttr());
      PropertyRegistry::RegisterProperty<&SVGImageElement::_height>(SVGNames::HeightAttr());
      PropertyRegistry::RegisterProperty<&SVGImageElement::_preserveAspectRatio>(
        SVGNames::PreserveAspectRatioAttr());
    }
  }

  SVGImageElement::~SVGImageElement() noexcept = default;

#pragma region SVGImageElement

  Maybe<DOMString> SVGImageElement::CrossOrigin() const noexcept
  {
    return html::ReflectEnumerated<"crossorigin", HTMLElement, Maybe<DOMString>>(*this);
  }

  void SVGImageElement::CrossOrigin(Maybe<DOMString> value) noexcept
  {
    html::Reflect<Maybe<DOMString>>(*this, u8"crossorigin", krys::move(value));
  }

#pragma endregion

  CachedImage *SVGImageElement::GetCachedImage() const noexcept
  {
    return _imageLoader->Image();
  }

  Maybe<DOMString> SVGImageElement::ImageSourceUrl() const noexcept
  {
    if (auto href = GetAttribute(SVGNames::HrefAttr().LocalName()))
    {
      return href;
    }
    const auto &xlinkHref = svg::XLinkNames::HrefAttr();
    return GetAttributeNS(xlinkHref.NamespaceURI(), xlinkHref.LocalName());
  }

  void SVGImageElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                         Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::XAttr())
    {
      _x->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string));
    }
    else if (name == SVGNames::YAttr())
    {
      _y->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string));
    }
    else if (name == SVGNames::WidthAttr())
    {
      _width->SetBaseValInternal(
        svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string, svg::NegativeLengths::Forbid));
    }
    else if (name == SVGNames::HeightAttr())
    {
      _height->SetBaseValInternal(
        svg::Length::FromAttribute(svg::LengthDirection::Vertical, string, svg::NegativeLengths::Forbid));
    }
    else if (name == SVGNames::PreserveAspectRatioAttr())
    {
      _preserveAspectRatio->SetBaseValInternal(svg::PreserveAspectRatio::FromAttribute(string));
    }
    SVGURIReference::ParseAttribute(name, value);
    SVGGraphicsElement::AttributeChanged(name, oldValue, value);
  }

  void SVGImageElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::XAttr() || attributeName == SVGNames::YAttr())
    {
      // The renderer places the image by x and y itself.
      InstanceInvalidationGuard guard(*this);
      UpdateRelativeLengthsInformation();
      auto *image = DynamicDowncast<LegacyRenderSVGImage>(Renderer());
      if (image && image->UpdateImageViewport())
      {
        UpdateSVGRendererForElementChange();
      }
      return;
    }
    if (attributeName == SVGNames::WidthAttr() || attributeName == SVGNames::HeightAttr())
    {
      // They size the image through the style, being presentation attributes.
      InstanceInvalidationGuard guard(*this);
      SetPresentationalHintStyleIsDirty();
      return;
    }
    if (attributeName == SVGNames::PreserveAspectRatioAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    if (SVGURIReference::IsKnownAttribute(attributeName))
    {
      _imageLoader->UpdateFromElementIgnoringPreviousError();
      return;
    }
    SVGGraphicsElement::SVGAttributeChanged(attributeName);
  }

  void SVGImageElement::OnInsert() noexcept
  {
    SVGGraphicsElement::OnInsert();
    // The URL resolves against the document's base URL only once the element is connected.
    if (IsConnected())
    {
      _imageLoader->UpdateFromElement();
    }
  }

  void SVGImageElement::OnAdopt(Document &oldDocument) noexcept
  {
    _imageLoader->ElementDidMoveToNewDocument(oldDocument);
    SVGGraphicsElement::OnAdopt(oldDocument);
  }

  void SVGImageElement::DidAttachRenderers() noexcept
  {
    SVGGraphicsElement::DidAttachRenderers();
    // A renderer made after the load started shows the loader's image.
    auto *image = DynamicDowncast<LegacyRenderSVGImage>(Renderer());
    if (image && !image->ImageResource().GetCachedImage())
    {
      image->ImageResource().SetCachedImage(CachedResourceHandle<CachedImage>(_imageLoader->Image()));
    }
  }

  RenderPtr<RenderElement> SVGImageElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGImage>(*this, krys::move(style));
  }

  bool SVGImageElement::HaveLoadedRequiredResources() noexcept
  {
    return !_imageLoader->HasPendingActivity();
  }
}
