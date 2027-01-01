#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Image/ImageDecoder.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/Viewport/Used/Zoom.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/SubtreeRanges.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/DOM/Types/LayoutMark.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"
#include "Krystal.Web/HTML/Attributes/EnumeratedAttributes.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLMapElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLPictureElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSourceElement.hpp"
#include "Krystal.Web/HTML/Images/HTMLImageLoader.hpp"
#include "Krystal.Web/HTML/Images/SizesAttributeParser.hpp"
#include "Krystal.Web/HTML/Images/SrcsetParser.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/Numbers.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Painting/Placement/ElementMetrics.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderImage.hpp"
#include <limits>

namespace krys::web
{
  /// @see https://html.spec.whatwg.org/multipage/embedded-content.html#attr-img-decoding
  template <>
  struct html::EnumeratedAttributeTraits<"decoding", HTMLImageElement>
  {
    using State = html::DecodingAttributeState;
    static inline const html::KeywordStateMapping<State> StateMappings[] = {
      {u8"sync", State::Sync}, {u8"async", State::Async}, {u8"auto", State::Auto}};

    constexpr static State MissingValueDefault = State::Auto;
    constexpr static State InvalidValueDefault = State::Auto;
  };

  namespace
  {
    KRYS_NODISCARD DOMStringView
      ExtractMimeTypeFromTypeAttributeForLookup(DOMStringView typeAttribute) noexcept
    {
      auto semicolonIndex = typeAttribute.find(u8';');
      if (semicolonIndex == DOMStringView::npos)
      {
        return infra::StringAlgorithms::StripLeadingAndTrailingWhitespace(typeAttribute);
      }
      return infra::StringAlgorithms::StripLeadingAndTrailingWhitespace(
        typeAttribute.substr(0, semicolonIndex));
    }

    KRYS_NODISCARD uint32 ClampedAttributeLength(uint64 value) noexcept
    {
      return static_cast<uint32>(std::min<uint64>(value, std::numeric_limits<int32>::max()));
    }
  }

  HTMLImageElement::HTMLImageElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::Image),
        _imageLoader(CreateUnique<html::HTMLImageLoader>(*this))
  {
  }

  HTMLImageElement::~HTMLImageElement() noexcept
  {
    SetForm(nullptr);
  }

#pragma region HTMLImageElement

  DOMString HTMLImageElement::Alt() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"alt").value_or(u8"");
  }

  void HTMLImageElement::Alt(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"alt", krys::move(value));
  }

  USVString HTMLImageElement::Src() const noexcept
  {
    return html::ReflectUrl<USVString>(*this, u8"src");
  }

  void HTMLImageElement::Src(USVString value) noexcept
  {
    return html::ReflectUrl<USVString>(*this, u8"src", krys::move(value));
  }

  USVString HTMLImageElement::SrcSet() const noexcept
  {
    return html::Reflect<USVString>(*this, u8"srcset");
  }

  void HTMLImageElement::SrcSet(USVString value) noexcept
  {
    return html::Reflect<USVString>(*this, u8"srcset", krys::move(value));
  }

  DOMString HTMLImageElement::Sizes() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"sizes").value_or(u8"");
  }

  void HTMLImageElement::Sizes(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"sizes", krys::move(value));
  }

  Maybe<DOMString> HTMLImageElement::CrossOrigin() const noexcept
  {
    return html::ReflectEnumerated<"crossorigin", HTMLElement, Maybe<DOMString>>(*this);
  }

  void HTMLImageElement::CrossOrigin(Maybe<DOMString> value) noexcept
  {
    html::Reflect<Maybe<DOMString>>(*this, u8"crossorigin", krys::move(value));
  }

  DOMString HTMLImageElement::UseMap() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"usemap").value_or(u8"");
  }

  void HTMLImageElement::UseMap(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"usemap", krys::move(value));
  }

  bool HTMLImageElement::IsMap() const noexcept
  {
    return html::Reflect<bool>(*this, u8"ismap");
  }

  void HTMLImageElement::IsMap(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"ismap", krys::move(value));
  }

  bool HTMLImageElement::Controls() const noexcept
  {
    return html::Reflect<bool>(*this, u8"controls");
  }

  void HTMLImageElement::Controls(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"controls", krys::move(value));
  }

  uint32 HTMLImageElement::Width() const noexcept
  {
    if (IsConnected())
    {
      (void)NodeDocument().UpdateLayoutIgnorePendingStylesheets(
        {layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible,
         layout::LayoutOptions::TreatContentVisibilityAutoAsVisible},
        this);
    }

    if (!RenderedStyleOf(*this))
    {
      // Without a box, the width attribute, or else the image's own width.
      if (auto width = html::Numbers::ParseNonNegativeInteger(AttributeOrEmpty(u8"width")); width.Success())
      {
        return ClampedAttributeLength(width.Value);
      }

      if (auto *image = _imageLoader->Image())
      {
        return image->ImageSizeForRenderer(nullptr, 1.0f).Width().ToUnsigned();
      }
    }

    if (const auto *placement = painting::PlacementOf(*this))
    {
      auto size = painting::ContentSizeOf(*placement, *this);
      return size ? static_cast<uint32>(
                      css::used::AdjustLayoutUnitForAbsoluteZoom(
                        size->Width(), placement->FragmentsOf(*this).front().GeneratingBox().Style())
                        .Round())
                  : 0;
    }
    auto *box = DynamicDowncast<RenderBox>(Renderer());
    if (!box)
    {
      return 0;
    }
    LayoutRect contentRect = box->ContentBoxRect();
    return static_cast<uint32>(
      css::used::AdjustLayoutUnitForAbsoluteZoom(contentRect.Width(), box->Style()).Round());
  }

  void HTMLImageElement::Width(uint32 value) noexcept
  {
    html::Reflect<uint32>(*this, u8"width", krys::move(value));
  }

  uint32 HTMLImageElement::Height() const noexcept
  {
    if (IsConnected())
    {
      (void)NodeDocument().UpdateLayoutIgnorePendingStylesheets(
        {layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible,
         layout::LayoutOptions::TreatContentVisibilityAutoAsVisible},
        this);
    }

    if (!RenderedStyleOf(*this))
    {
      // Without a box, the height attribute, or else the image's own height.
      if (auto height = html::Numbers::ParseNonNegativeInteger(AttributeOrEmpty(u8"height"));
          height.Success())
      {
        return ClampedAttributeLength(height.Value);
      }

      if (auto *image = _imageLoader->Image())
      {
        return image->ImageSizeForRenderer(nullptr, 1.0f).Height().ToUnsigned();
      }
    }

    if (const auto *placement = painting::PlacementOf(*this))
    {
      auto size = painting::ContentSizeOf(*placement, *this);
      return size ? static_cast<uint32>(
                      css::used::AdjustLayoutUnitForAbsoluteZoom(
                        size->Height(), placement->FragmentsOf(*this).front().GeneratingBox().Style())
                        .Round())
                  : 0;
    }
    auto *box = DynamicDowncast<RenderBox>(Renderer());
    if (!box)
    {
      return 0;
    }
    LayoutRect contentRect = box->ContentBoxRect();
    return static_cast<uint32>(
      css::used::AdjustLayoutUnitForAbsoluteZoom(contentRect.Height(), box->Style()).Round());
  }

  void HTMLImageElement::Height(uint32 value) noexcept
  {
    html::Reflect<uint32>(*this, u8"height", krys::move(value));
  }

  namespace
  {
    /// @brief The size of @p image, @p element's, by itself: @p density CSS pixels for each of its own, and
    /// for what an SVG image doesn't say, CSS's default size.
    /// @see https://html.spec.whatwg.org/multipage/embedded-content.html#dom-img-naturalwidth
    KRYS_NODISCARD LayoutSize NaturalSizeOf(const HTMLImageElement &element, CachedImage *image,
                                            float density) noexcept
    {
      const auto *decoded = image && !image->ErrorOccurred() ? image->GetImage() : nullptr;
      if (!decoded)
      {
        return {};
      }
      if (decoded->DrawsSVGImage())
      {
        return LayoutSize(image->NaturalDimensions().ScaledBy(density).SizeFor(null, null, {300, 150}));
      }
      const auto *style = RenderedStyleOf(element);
      auto size =
        decoded->Size(style ? css::ToPlatform<css::computed::ImageOrientation> {}(style->ImageOrientation())
                            : img::ImageOrientation(img::ImageOrientation::Orientation::FromImage));
      size.Scale(density);
      return LayoutSize(size);
    }
  }

  uint32 HTMLImageElement::NaturalWidth() const noexcept
  {
    return NaturalSizeOf(*this, _imageLoader->Image(), EffectiveImageDevicePixelRatio()).Width().ToUnsigned();
  }

  uint32 HTMLImageElement::NaturalHeight() const noexcept
  {
    return NaturalSizeOf(*this, _imageLoader->Image(), EffectiveImageDevicePixelRatio())
      .Height()
      .ToUnsigned();
  }

  bool HTMLImageElement::Complete() const noexcept
  {
    return _imageLoader->ImageComplete();
  }

  USVString HTMLImageElement::CurrentSrc() const noexcept
  {
    // The currentSrc IDL attribute must return the img element's current request's current URL.
    return USVString(CurrentUrl().String());
  }

  DOMString HTMLImageElement::ReferrerPolicy() const noexcept
  {
    return html::ReflectEnumerated<"referrerpolicy">(*this);
  }

  void HTMLImageElement::ReferrerPolicy(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"referrerpolicy", krys::move(value));
  }

  DOMString HTMLImageElement::Decoding() const noexcept
  {
    return html::ReflectEnumerated<"decoding", HTMLImageElement>(*this);
  }

  void HTMLImageElement::Decoding(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"decoding", krys::move(value));
  }

  DOMString HTMLImageElement::Loading() const noexcept
  {
    return html::ReflectEnumerated<"loading">(*this);
  }

  void HTMLImageElement::Loading(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"loading", krys::move(value));
  }

  DOMString HTMLImageElement::FetchPriority() const noexcept
  {
    return html::ReflectEnumerated<"fetchpriority">(*this);
  }

  void HTMLImageElement::FetchPriority(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"fetchpriority", krys::move(value));
  }

  void HTMLImageElement::Decode(ImageLoader::DecodePromise promise) noexcept
  {
    GetImageLoader().Decode(krys::move(promise));
  }

#pragma endregion

#pragma region HTMLImageElement (Obsolete methods)

  DOMString HTMLImageElement::Name() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"name").value_or(u8"");
  }

  void HTMLImageElement::Name(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"name", krys::move(value));
  }

  USVString HTMLImageElement::LowSrc() const noexcept
  {
    return html::ReflectUrl<USVString>(*this, u8"lowsrc");
  }

  void HTMLImageElement::LowSrc(USVString value) noexcept
  {
    return html::ReflectUrl<USVString>(*this, u8"lowsrc", krys::move(value));
  }

  DOMString HTMLImageElement::Align() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"align").value_or(u8"");
  }

  void HTMLImageElement::Align(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"align", krys::move(value));
  }

  uint32 HTMLImageElement::HSpace() const noexcept
  {
    return html::Reflect<uint32>(*this, u8"hspace");
  }

  void HTMLImageElement::HSpace(uint32 value) noexcept
  {
    html::Reflect<uint32>(*this, u8"hspace", krys::move(value));
  }

  uint32 HTMLImageElement::VSpace() const noexcept
  {
    return html::Reflect<uint32>(*this, u8"vspace");
  }

  void HTMLImageElement::VSpace(uint32 value) noexcept
  {
    html::Reflect<uint32>(*this, u8"vspace", krys::move(value));
  }

  USVString HTMLImageElement::LongDesc() const noexcept
  {
    return html::ReflectUrl<USVString>(*this, u8"longdesc");
  }

  void HTMLImageElement::LongDesc(USVString value) noexcept
  {
    return html::ReflectUrl<USVString>(*this, u8"longdesc", krys::move(value));
  }

  DOMString HTMLImageElement::Border() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"border").value_or(u8"");
  }

  void HTMLImageElement::Border(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"border", krys::move(value));
  }

#pragma endregion

  bool HTMLImageElement::CanStartSelection() const noexcept
  {
    if (ShadowRoot())
    {
      return HTMLElement::CanStartSelection();
    }
    return false;
  }

  HTMLMapElement *HTMLImageElement::AssociatedMapElement() const noexcept
  {
    // The rules for parsing a hash-name reference to a map element, given the image:
    // https://html.spec.whatwg.org/multipage/common-microsyntaxes.html#rules-for-parsing-a-hash-name-reference
    auto usemap = GetAttribute(u8"usemap");
    if (!usemap)
    {
      return nullptr;
    }

    // 1. If the string being parsed does not contain a U+0023 NUMBER SIGN character, or if the first such
    //    character in the string is the last character in the string, then return null.
    DOMStringView value = *usemap;
    auto numberSign = value.find(u8'#');
    if (numberSign == DOMStringView::npos || numberSign == value.size() - 1)
    {
      return nullptr;
    }

    // 2. Let s be the string from the character immediately after the first U+0023 NUMBER SIGN character in
    //    the string being parsed up to the end of that string.
    auto name = value.substr(numberSign + 1);

    // 3. Return the first element of type type in scope's tree, in tree order, that has an id or name
    //    attribute whose value is s, or null if there is no such element.
    // The tree scope maps them; a tree outside one has to look.
    if (IsConnected() || IsInShadowTree())
    {
      return TreeScope().FirstImageMap(name);
    }

    auto &root = dom::TreeQueries::Root(const_cast<HTMLImageElement &>(*this));
    for (auto &node : dom::DescendantRange(root))
    {
      auto *map = DynamicDowncast<HTMLMapElement>(node);
      if (!map)
      {
        continue;
      }
      if (map->Id() == name || map->Name() == name)
      {
        return map;
      }
    }
    return nullptr;
  }

  bool HTMLImageElement::IsServerMap() const noexcept
  {
    if (!HasAttribute(u8"ismap"))
    {
      return false;
    }

    auto usemap = GetAttribute(u8"usemap");
    if (!usemap)
    {
      return true;
    }
    // A usemap of the form #name refers to a map in the document.
    if (usemap->starts_with(u8'#'))
    {
      return false;
    }

    return NodeDocument().CompleteUrl(*usemap).IsEmpty();
  }

  DecodingMode HTMLImageElement::GetDecodingMode() const noexcept
  {
    auto decoding = Decoding();
    if (decoding == u8"sync")
    {
      return DecodingMode::Synchronous;
    }
    if (decoding == u8"async")
    {
      return DecodingMode::Asynchronous;
    }
    return DecodingMode::Auto;
  }

  bool HTMLImageElement::IsReplaced(const css::ComputedStyle *style) const noexcept
  {
    return !style || !style->Content().IsData();
  }

  Maybe<DOMString> HTMLImageElement::AltText() const noexcept
  {
    // The alt attribute, or else the title.
    if (auto alt = GetAttribute(u8"alt"))
    {
      return alt;
    }
    return GetAttribute(u8"title");
  }

  CachedImage *HTMLImageElement::GetCachedImage() const noexcept
  {
    return _imageLoader->Image();
  }

  Image *HTMLImageElement::GetImage() const noexcept
  {
    if (auto *cachedImage = GetCachedImage())
    {
      return cachedImage->GetImage();
    }
    return nullptr;
  }

  ImageLoader &HTMLImageElement::GetImageLoader() const noexcept
  {
    return *_imageLoader;
  }

  void HTMLImageElement::LoadDeferredImage() noexcept
  {
    _imageLoader->LoadDeferredImage();
  }

  bool HTMLImageElement::IsDeferred() const noexcept
  {
    return _imageLoader->IsDeferred();
  }

  bool HTMLImageElement::IsLazyLoadable() const noexcept
  {
    // 1. If scripting is disabled for element, then return false.
    //    (Scripting is enabled for any element in a frame: the application plays the part of scripts.)
    if (!NodeDocument().Frame())
    {
      return false;
    }

    // 2. If element's lazy loading attribute is in the Lazy state, then return true.
    // 3. Return false.
    return HasLazyLoadableAttributeValue(GetAttribute(u8"loading"));
  }

  bool HTMLImageElement::HasLazyLoadableAttributeValue(Maybe<DOMStringView> attributeValue) noexcept
  {
    return attributeValue && infra::StringAlgorithms::ASCIICaseInsensitiveMatch(*attributeValue, u8"lazy");
  }

  Maybe<DOMString> HTMLImageElement::ImageSourceUrl() const noexcept
  {
    if (_bestFitImageUrl.empty())
    {
      return GetAttribute(u8"src");
    }
    return _bestFitImageUrl;
  }

  HTMLPictureElement *HTMLImageElement::PictureElement() const noexcept
  {
    return _pictureElement.get();
  }

  void HTMLImageElement::SetPictureElement(HTMLPictureElement *pictureElement) noexcept
  {
    _pictureElement = CreateWeakPtr(pictureElement);
  }

  HTMLSourceElement *HTMLImageElement::SourceElement() const noexcept
  {
    return _sourceElement.get();
  }

  void HTMLImageElement::SetSourceElement(HTMLSourceElement *sourceElement) noexcept
  {
    if (_sourceElement.get() == sourceElement)
    {
      return;
    }
    _sourceElement = CreateWeakPtr(sourceElement);
    InvalidateAttributeMapping();
  }

  void HTMLImageElement::InvalidateAttributeMapping() noexcept
  {
    InvalidatePresentationalHintStyle();
    InvalidateStyle();
  }

  bool HTMLImageElement::UsesSrcsetOrPicture() const noexcept
  {
    return HasAttribute(u8"srcset") || PictureElement();
  }

  RenderPtr<RenderElement> HTMLImageElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    if (style.Content().IsData())
    {
      return RenderElement::CreateFor(*this, krys::move(style));
    }

    return CreateRenderer<RenderImage>(RenderObject::Type::Image, *this, krys::move(style), nullptr,
                                       _imageDevicePixelRatio);
  }

  void HTMLImageElement::DidAttachRenderers() noexcept
  {
    auto *renderImage = DynamicDowncast<RenderImage>(Renderer());
    if (!renderImage)
    {
      return;
    }

    auto &renderImageResource = renderImage->ImageResource();
    if (renderImageResource.GetCachedImage())
    {
      return;
    }
    renderImageResource.SetCachedImage(CachedResourceHandle<CachedImage>(_imageLoader->Image()));

    // Without an image (no src), the renderer is sized for the alt text.
    if (!_imageLoader->Image() && !renderImageResource.GetCachedImage())
    {
      (void)renderImage->SetImageSizeForAltText();
    }
  }

  float HTMLImageElement::EffectiveImageDevicePixelRatio() const noexcept
  {
    if (!_imageLoader->Image())
    {
      return 1.0f;
    }

    RefPtr<Image> image = ShareRefPtr(_imageLoader->Image()->GetImage());
    if (image && image->DrawsSVGImage())
    {
      return 1.0f;
    }

    return _imageDevicePixelRatio;
  }

  void HTMLImageElement::SetBestFitUrlAndDPRFromImageCandidate(const html::ImageCandidate &candidate) noexcept
  {
    _bestFitImageUrl = candidate.String;
    auto source = ImageSourceUrl();
    _currentUrl = source ? NodeDocument().CompleteUrl(*source) : net::Url();
    if (candidate.Density >= 0)
    {
      _imageDevicePixelRatio = 1 / candidate.Density;
    }
    if (auto *renderImage = DynamicDowncast<RenderImage>(Renderer()))
    {
      renderImage->SetImageDevicePixelRatio(_imageDevicePixelRatio);
    }
  }

  // Steps 3, 4 and 5b to 5o of updating the source set, for the picture's source elements:
  // https://html.spec.whatwg.org/multipage/images.html#update-the-source-set
  html::ImageCandidate HTMLImageElement::BestFitSourceFromPictureElement() noexcept
  {
    // 3. Let img be el if el is an img element, otherwise null.
    // 4. If img is not null:
    // 4a. Set img's dimension attribute source to img.
    // (SelectImageSource clears the source element when no source is chosen.)
    // 4b. If img's parent node is a picture element, then replace the contents of elements with img's parent
    //     node's child elements, retaining relative order.
    auto *picture = PictureElement();
    if (!picture)
    {
      return {};
    }

    html::ImageCandidate candidate;

    // 5. For each child of elements:
    // 5a. If child is el: (SelectImageSource, with the img's own attributes.)
    for (auto *child = picture->FirstChild(); child && child != this; child = child->NextSibling())
    {
      // 5b. If child is not a source element, then continue.
      auto *source = DynamicDowncast<HTMLSourceElement>(*child);
      if (!source)
      {
        continue;
      }

      // 5c. If child does not have a srcset attribute, continue to the next child.
      // 5e. If source set has zero image sources, continue to the next child.
      // (An empty srcset has none; another without any is skipped below.)
      auto srcset = source->GetAttribute(u8"srcset");
      if (!srcset || srcset->empty())
      {
        continue;
      }

      // 5k. If child has a type attribute, and its value is an unknown or unsupported MIME type, continue to
      //     the next child.
      if (auto typeAttribute = source->GetAttribute(u8"type"))
      {
        auto type = ExtractMimeTypeFromTypeAttributeForLookup(*typeAttribute);
        if (!type.empty() && !img::ImageDecoder::SupportsMimeType(type)
            && !text::IsASCIICaselessEqual(type, u8"image/svg+xml"))
        {
          continue;
        }
      }

      auto &document = NodeDocument();
      css::mq::MediaQueryEvaluator evaluator(
        document.Printing() ? css::mq::PrintAtom() : css::mq::ScreenAtom(), document);
      auto &queries = source->ParsedMediaAttribute(document);

      // 5f. If child has a media attribute, and its value does not match the environment, continue to the
      //     next child.
      // FIXME: Remember the queries that depend on the viewport, to select again when they change.
      if (!evaluator.Evaluate(queries))
      {
        continue;
      }

      // 5g. Let childSizes be null.
      // 5h. If child has a sizes attribute, then set childSizes to that attribute's value.
      // 5i. Otherwise, if img has a sizes attribute, then set childSizes to that attribute's value.
      auto childSizes = source->GetAttribute(u8"sizes");
      if (!childSizes)
      {
        childSizes = GetAttribute(u8"sizes");
      }

      // 5j. Set source set's source size to the result of parsing childSizes with img.
      html::SizesAttributeParser sizesParser(childSizes.value_or(DOMString()), document);
      auto sourceSize = sizesParser.Length();

      // 5d. Parse child's srcset attribute and let source set be the returned source set.
      // 5m. Normalize the source densities of source set.
      // (And select an image from it.)
      candidate = html::BestFitSourceForImageAttributes(document.DeviceScaleFactor(), null,
                                                        DOMStringView(*srcset), sourceSize);

      // 5l. If child has width or height attributes, set el's dimension attribute source to child.
      // (The source element is the dimension attribute source when it has them.)
      // 5n. Set el's source set to source set.
      // 5o. Return.
      if (!candidate.IsEmpty())
      {
        SetSourceElement(source);
        break;
      }
    }

    return candidate;
  }

  // https://html.spec.whatwg.org/multipage/images.html#select-an-image-source
  void HTMLImageElement::SelectImageSource(RelevantMutation relevantMutation) noexcept
  {
    // 1. Update the source set for el.
    // (A picture parent's sources first.)
    html::ImageCandidate candidate = BestFitSourceFromPictureElement();

    // 5a. If child is el: (Updating the source set, from the img's own attributes.)
    if (candidate.IsEmpty())
    {
      SetSourceElement(nullptr);
      auto srcAttribute = GetAttribute(u8"src");
      auto srcsetAttribute = GetAttribute(u8"srcset");
      // Without srcset (the common case), src is the only candidate and sizes isn't parsed.
      if (!srcsetAttribute)
      {
        if (srcAttribute)
        {
          candidate = html::ImageCandidate(*srcAttribute, html::DescriptorParsingResult(),
                                           html::ImageCandidate::OriginAttribute::Src);
        }
      }
      else
      {
        auto &document = NodeDocument();
        html::SizesAttributeParser sizesParser(AttributeOrEmpty(u8"sizes"), document);
        auto sourceSize = sizesParser.Length();
        candidate = html::BestFitSourceForImageAttributes(
          document.DeviceScaleFactor(), srcAttribute ? Maybe<DOMStringView>(*srcAttribute) : null,
          DOMStringView(*srcsetAttribute), sourceSize);
      }
    }
    // 2. Return the result of selecting an image source from a source set given el's source set and el's node
    //    document.
    SetBestFitUrlAndDPRFromImageCandidate(candidate);

    // Then update the image data.
    _imageLoader->UpdateFromElementIgnoringPreviousError(relevantMutation);
  }

  void HTMLImageElement::UpdatePictureElement() noexcept
  {
    auto *parentPicture = DynamicDowncast<HTMLPictureElement>(ParentElement());
    if (parentPicture == PictureElement())
    {
      return;
    }
    SetPictureElement(parentPicture);
    SelectImageSource(RelevantMutation::Yes);
  }

  void HTMLImageElement::OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                                            Maybe<DOMStringView> value,
                                            const DOMStringAtom &namespaceURI) noexcept
  {
    HTMLElement::OnAttributeChanged(localName, oldValue, value, namespaceURI);
    if (namespaceURI != null)
    {
      return;
    }

    if (localName == u8"alt" || localName == u8"title")
    {
      // Its box has the text, for while there's no image.
      ReportLayoutChange(dom::LayoutMark::NeedsBoxes);
    }
    if (localName == u8"alt")
    {
      if (auto *renderImage = DynamicDowncast<RenderImage>(Renderer()))
      {
        renderImage->UpdateForAltText();
      }
    }
    else if (localName == u8"src" || localName == u8"srcset" || localName == u8"sizes")
    {
      if (oldValue != value)
      {
        SelectImageSource(RelevantMutation::Yes);
      }
      else
      {
        _imageLoader->UpdateFromElementIgnoringPreviousErrorToSameValue();
      }
    }
    else if (localName == u8"loading")
    {
      // Becoming eager loads a deferred image; becoming lazy changes nothing.
      if (!HasLazyLoadableAttributeValue(value))
      {
        LoadDeferredImage();
      }
    }
  }

  void HTMLImageElement::FormOwnerRemovedFromTree(const Node &formRoot) noexcept
  {
    if (&dom::TreeQueries::Root(*this) != &formRoot)
    {
      SetForm(nullptr);
    }
  }

  // https://html.spec.whatwg.org/multipage/embedded-content.html#the-img-element:html-element-insertion-steps
  void HTMLImageElement::OnInsert() noexcept
  {
    html::FormAssociatedElement::ElementInsertedIntoAncestor(*this, IsConnected());
    if (!Form())
    {
      ResetFormOwner();
    }

    // Insert needs to complete first, before we start updating the loader. Loader dispatches events which
    // could result in callbacks back to this node.
    HTMLElement::OnInsert();

    // 1. If insertedNode's parent is a picture element, then, count this as a relevant mutation for
    //    insertedNode.
    if (DynamicDowncast<HTMLPictureElement>(ParentElement()) != PictureElement())
    {
      UpdatePictureElement();
      return;
    }

    // The image may not have been fetched while the element was outside a document.
    if (IsConnected() && !_imageLoader->Image())
    {
      _imageLoader->UpdateFromElement();
    }
  }

  // https://html.spec.whatwg.org/multipage/embedded-content.html#the-img-element:html-element-removing-steps
  void HTMLImageElement::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    // 1. If isSubtreeRoot is true and oldAncestor is a picture element, then count this as a relevant
    //    mutation for removedNode.
    // 2. Set removedNode's last auto-sizes width to null.
    // (There are no auto sizes.)
    if (isSubtreeRoot && Is<HTMLPictureElement>(oldAncestor))
    {
      krys_debug_assert(PictureElement() == &oldAncestor);
      SetPictureElement(nullptr);
      SelectImageSource(RelevantMutation::Yes);
    }

    html::FormAssociatedElement::ElementRemovedFromAncestor(*this, !IsConnected());

    HTMLElement::OnRemove(isSubtreeRoot, oldAncestor);
  }

  // https://html.spec.whatwg.org/multipage/embedded-content.html#the-img-element:html-element-moving-steps
  void HTMLImageElement::OnMove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    HTMLElement::OnMove(isSubtreeRoot, oldAncestor);

    ResetFormOwner();

    // 1. If isSubtreeRoot is true and oldAncestor is a picture element, then count this as a relevant
    //    mutation for movedNode.
    // (And moving into a picture, as inserting does.)
    UpdatePictureElement();
  }

  void HTMLImageElement::OnAdopt(Document &oldDocument) noexcept
  {
    HTMLElement::OnAdopt(oldDocument);
    SelectImageSource(RelevantMutation::No);
    _imageLoader->ElementDidMoveToNewDocument(oldDocument);
    if (auto *picture = PictureElement())
    {
      picture->SourcesChanged();
    }
  }

  bool HTMLImageElement::HasPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                            const DOMStringAtom &namespaceURI) const noexcept
  {
    if (namespaceURI == null
        && (localName == u8"width" || localName == u8"height" || localName == u8"border"
            || localName == u8"vspace" || localName == u8"hspace" || localName == u8"valign"))
    {
      return true;
    }
    return HTMLElement::HasPresentationalHintsForAttribute(localName, namespaceURI);
  }

  void HTMLImageElement::CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                                const DOMStringAtom &namespaceURI,
                                                                DOMStringView value,
                                                                css::MutableStyleProperties &style) noexcept
  {
    if (namespaceURI != null)
    {
      HTMLElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
      return;
    }
    if (localName == u8"width")
    {
      AddHTMLMultiLengthToStyle(style, css::PropertyId::Width, value);
      ApplyAspectRatioFromWidthAndHeightAttributesToStyle(value, AttributeOrEmpty(u8"height"), style);
      return;
    }
    if (localName == u8"height")
    {
      AddHTMLMultiLengthToStyle(style, css::PropertyId::Height, value);
      ApplyAspectRatioFromWidthAndHeightAttributesToStyle(AttributeOrEmpty(u8"width"), value, style);
      return;
    }
    if (localName == u8"border")
    {
      ApplyBorderAttributeToStyle(value, style);
      return;
    }
    if (localName == u8"vspace")
    {
      AddHTMLLengthToStyle(style, css::PropertyId::MarginTop, value);
      AddHTMLLengthToStyle(style, css::PropertyId::MarginBottom, value);
      return;
    }
    if (localName == u8"hspace")
    {
      AddHTMLLengthToStyle(style, css::PropertyId::MarginLeft, value);
      AddHTMLLengthToStyle(style, css::PropertyId::MarginRight, value);
      return;
    }
    if (localName == u8"align")
    {
      ApplyAlignmentAttributeToStyle(value, style);
      return;
    }
    if (localName == u8"valign")
    {
      AddPropertyToPresentationalHintStyle(style, css::PropertyId::VerticalAlign, value);
      return;
    }
    HTMLElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
  }

  void HTMLImageElement::CollectExtraStyleForPresentationalHints(css::MutableStyleProperties &style) noexcept
  {
    auto *sourceElement = SourceElement();
    if (!sourceElement)
    {
      return;
    }
    auto widthAttrFromSource = sourceElement->GetAttribute(u8"width");
    auto heightAttrFromSource = sourceElement->GetAttribute(u8"height");
    // A source with neither width nor height leaves the img's dimensions; with either, the source's replace
    // them both, and the aspect ratio.
    if (!widthAttrFromSource && !heightAttrFromSource)
    {
      return;
    }

    if (widthAttrFromSource)
    {
      AddHTMLLengthToStyle(style, css::PropertyId::Width, *widthAttrFromSource);
    }
    else
    {
      AddPropertyToPresentationalHintStyle(style, css::PropertyId::Width, css::KeywordId::Auto);
    }

    if (heightAttrFromSource)
    {
      AddHTMLLengthToStyle(style, css::PropertyId::Height, *heightAttrFromSource);
    }
    else
    {
      AddPropertyToPresentationalHintStyle(style, css::PropertyId::Height, css::KeywordId::Auto);
    }

    if (widthAttrFromSource && heightAttrFromSource)
    {
      ApplyAspectRatioFromWidthAndHeightAttributesToStyle(*widthAttrFromSource, *heightAttrFromSource, style);
    }
    else
    {
      AddPropertyToPresentationalHintStyle(style, css::PropertyId::AspectRatio, css::KeywordId::Auto);
    }
  }

  void HTMLImageElement::ResetFormOwner() noexcept
  {
    SetForm(HTMLFormElement::FindClosestFormAncestor(*this));
  }

  void HTMLImageElement::SetFormInternal(HTMLFormElement *newForm) noexcept
  {
    if (auto *form = Form())
    {
      form->UnregisterImageElement(*this);
    }
    html::FormAssociatedElement::SetFormInternal(newForm);
    if (newForm)
    {
      newForm->RegisterImageElement(*this);
    }
  }
}
