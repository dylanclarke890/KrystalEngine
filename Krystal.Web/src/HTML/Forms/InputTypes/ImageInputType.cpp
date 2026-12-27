#include "Krystal.Web/HTML/Forms/InputTypes/ImageInputType.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Viewport/Used/Zoom.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Types/LayoutMark.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Forms/DOMFormData.hpp"
#include "Krystal.Web/HTML/Images/HTMLImageLoader.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/Numbers.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Painting/Placement/ElementMetrics.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderImage.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderImageResource.hpp"
#include <algorithm>
#include <limits>
#include <string>

namespace krys::web::html
{
  namespace
  {
    KRYS_NODISCARD DOMString ToDecimalString(int32 value) noexcept
    {
      auto string = std::to_string(value);
      return DOMString(reinterpret_cast<const char8 *>(string.data()), string.size());
    }

    /// @brief The width (or height, if @p height) of the dimensions of the image button @p element.
    /// @see https://html.spec.whatwg.org/multipage/embedded-content-other.html#determine-dimensions
    KRYS_NODISCARD uint32 ImageButtonDimension(HTMLInputElement &element, bool height) noexcept
    {
      if (element.IsConnected())
      {
        (void)element.NodeDocument().UpdateLayoutIgnorePendingStylesheets(
          {layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible,
           layout::LayoutOptions::TreatContentVisibilityAutoAsVisible},
          &element);
      }

      // 1. If element is being rendered, then return the width and height of element's content box, in CSS
      //    pixels.
      if (const auto *placement = painting::PlacementOf(element))
      {
        if (auto size = painting::ContentSizeOf(*placement, element))
        {
          return static_cast<uint32>(css::used::AdjustLayoutUnitForAbsoluteZoom(
                                       height ? size->Height() : size->Width(), *RenderedStyleOf(element))
                                       .Round());
        }
      }
      else if (auto *box = DynamicDowncast<RenderBox>(element.Renderer()))
      {
        auto contentRect = box->ContentBoxRect();
        return static_cast<uint32>(css::used::AdjustLayoutUnitForAbsoluteZoom(
                                     height ? contentRect.Height() : contentRect.Width(), box->Style())
                                     .Round());
      }

      // 2. Let width and height be 0.
      // 3. If naturalDimensions is not null, then set width to naturalDimensions's width and height to
      //    naturalDimensions's height.
      // 4. If element has a width attribute:
      // 4a. Let attributeWidth be the result of parsing that attribute's value.
      // 4b. If attributeWidth is not an error, then set width to attributeWidth.
      // 5. If element has a height attribute:
      // 5a. Let attributeHeight be the result of parsing that attribute's value.
      // 5b. If attributeHeight is not an error, then set height to attributeHeight.
      auto attribute = element.GetAttribute(height ? u8"height" : u8"width");
      if (auto value = Numbers::ParseNonNegativeInteger(attribute.value_or(DOMString())); value.Success())
      {
        return static_cast<uint32>(std::min<uint64>(value.Value, std::numeric_limits<int32>::max()));
      }

      // 6. Return a width of width and a height of height, in CSS pixels.
      if (auto *loader = element.ImageLoaderIfExists(); loader && loader->Image())
      {
        auto naturalDimensions = loader->Image()->ImageSizeForRenderer(nullptr, 1.f);
        return (height ? naturalDimensions.Height() : naturalDimensions.Width()).ToUnsigned();
      }
      return 0;
    }
  }

  uint32 ImageInputType::Height() const noexcept
  {
    krys_debug_assert(Element());
    return ImageButtonDimension(*Element(), true);
  }

  uint32 ImageInputType::Width() const noexcept
  {
    krys_debug_assert(Element());
    return ImageButtonDimension(*Element(), false);
  }

  bool ImageInputType::IsFormDataAppendable() const noexcept
  {
    return true;
  }

  Maybe<DOMString> ImageInputType::ResultForDialogSubmit() const noexcept
  {
    return ToDecimalString(_clickLocation.X()) + u8"," + ToDecimalString(_clickLocation.Y());
  }

  bool ImageInputType::DirAutoUsesValue() const noexcept
  {
    return false;
  }

  bool ImageInputType::AppendFormData(DOMFormData &formData) const noexcept
  {
    krys_debug_assert(Element());
    auto &element = *Element();
    if (!element.IsActivatedSubmit())
    {
      return false;
    }

    auto name = element.Name();
    if (name.empty())
    {
      formData.Append(u8"x", ToDecimalString(_clickLocation.X()));
      formData.Append(u8"y", ToDecimalString(_clickLocation.Y()));
      return true;
    }

    formData.Append(name + u8".x", ToDecimalString(_clickLocation.X()));
    formData.Append(name + u8".y", ToDecimalString(_clickLocation.Y()));

    return true;
  }

  void ImageInputType::HandleActivationBehavior(Event &event) noexcept
  {
    krys_debug_assert(Element());
    Ref<HTMLInputElement> element = ShareRef(*Element());
    if (element->IsDisabledFormControl() || !element->Form())
    {
      return;
    }

    Ref<HTMLFormElement> protectedForm = ShareRef(*element->Form());

    _clickLocation = PointI();
    if (auto *mouseEvent = DynamicDowncast<MouseEvent>(event))
    {
      if (!mouseEvent->IsSimulated())
      {
        _clickLocation =
          PointI(static_cast<int32>(mouseEvent->OffsetX()), static_cast<int32>(mouseEvent->OffsetY()));
      }
    }

    // Update layout before processing form actions in case the style changes the form or button
    // relationships.
    (void)element->NodeDocument().UpdateLayoutIgnorePendingStylesheets();

    if (RefPtr<HTMLFormElement> currentForm = ShareRefPtr(element->Form()))
    {
      currentForm->SubmitIfPossible(&event, element.get()); // Event handlers can run.
    }

    event.SetDefaultHandled();
  }

  bool ImageInputType::ShouldRespectHeightAndWidthAttributes() noexcept
  {
    return true;
  }

  bool ImageInputType::CanBeSuccessfulSubmitButton() noexcept
  {
    return true;
  }

  RenderPtr<RenderElement> ImageInputType::CreateInputRenderer(css::ComputedStyle &&style) noexcept
  {
    krys_debug_assert(Element());
    return CreateRenderer<RenderImage>(RenderObject::Type::Image, *Element(), krys::move(style));
  }

  void ImageInputType::DidBecomeElementType() noexcept
  {
    krys_debug_assert(Element());
    // The type was first set, or changed back, to this state. An unchanged src loads nothing new, as the
    // loader keeps its image while the element has another type.
    Element()->EnsureImageLoader().UpdateFromElement();
  }

  void ImageInputType::Attach() noexcept
  {
    krys_debug_assert(Element());
    auto *renderer = DynamicDowncast<RenderImage>(Element()->Renderer());
    if (!renderer)
    {
      return;
    }

    auto &imageResource = renderer->ImageResource();
    if (imageResource.GetCachedImage())
    {
      return;
    }

    auto *image = Element()->EnsureImageLoader().Image();
    imageResource.SetCachedImage(CachedResourceHandle<CachedImage>(image));

    // With no image at all because there's no src attribute, it's sized for its alt text instead.
    if (!image)
    {
      (void)renderer->SetImageSizeForAltText();
    }
  }

  void ImageInputType::AttributeChanged(const DOMStringAtom &localName) noexcept
  {
    krys_debug_assert(Element());
    if (localName == u8"alt" || localName == u8"title" || localName == u8"value")
    {
      // Its box has the text, for while there's no image.
      Element()->ReportLayoutChange(dom::LayoutMark::NeedsBoxes);
    }
    if (localName == u8"alt")
    {
      if (auto *renderer = DynamicDowncast<RenderImage>(Element()->Renderer()))
      {
        renderer->UpdateForAltText();
      }
    }
    else if (localName == u8"src")
    {
      Element()->EnsureImageLoader().UpdateFromElementIgnoringPreviousError();
    }
    BaseButtonInputType::AttributeChanged(localName);
  }
}
