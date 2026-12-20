#include "Krystal.Web/SVG/DocumentExtensions.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResourcesCache.hpp"
#include "Krystal.Web/SVG/Animation/SMILTimeContainer.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web::svg
{
  namespace
  {
    // A document's animations stay paused while it has no frame, its frame is hidden or doesn't animate
    // images.
    KRYS_NODISCARD bool DocumentKeepsSVGAnimationsPaused(Document &document) noexcept
    {
      auto *frame = document.Frame();
      return !frame || !frame->IsVisible() || !frame->ImageAnimationEnabled();
    }
  }

  DocumentExtensions::DocumentExtensions(Document &document) noexcept
      : _document(CreateWeakPtr(&document)), _resourcesCache(CreateUnique<SVGResourcesCache>()),
        _animationsPaused(DocumentKeepsSVGAnimationsPaused(document))
  {
  }

  DocumentExtensions::~DocumentExtensions() noexcept = default;

#pragma region URL references

  void DocumentExtensions::AddElementToRebuild(SVGElement &element) noexcept
  {
    _elementsToRebuild.push_back(ShareRef(element));
  }

  void DocumentExtensions::RemoveElementToRebuild(SVGElement &element) noexcept
  {
    RemoveFirstMatching(_elementsToRebuild,
                        [&](const Ref<SVGElement> &item) { return item.get() == &element; });
  }

  void DocumentExtensions::RebuildElements() noexcept
  {
    // Resolving a reference can remember more elements, which wait for the next call.
    auto elements = std::exchange(_elementsToRebuild, {});
    for (auto &element : elements)
    {
      element->SVGAttributeChanged(SVGNames::HrefAttr());
    }
  }

  void DocumentExtensions::RebuildReferencesTo(SVGElement &target) noexcept
  {
    for (auto &element : target.ReferencingElements())
    {
      element->SVGAttributeChanged(SVGNames::HrefAttr());
    }
  }

#pragma endregion

#pragma region SMIL animation

  void DocumentExtensions::AddTimeContainer(SVGSvgElement &element) noexcept
  {
    _timeContainers.Add(element);
    if (_animationsPaused)
    {
      element.PauseAnimations();
    }
  }

  void DocumentExtensions::RemoveTimeContainer(SVGSvgElement &element) noexcept
  {
    _timeContainers.Remove(element);
  }

  void DocumentExtensions::StartAnimations() noexcept
  {
    for (auto &element : _timeContainers.Items())
    {
      element->TimeContainer().Begin();
    }
  }

  void DocumentExtensions::PauseAnimations() noexcept
  {
    for (auto &element : _timeContainers.Items())
    {
      element->PauseAnimations();
    }
    _animationsPaused = true;
  }

  void DocumentExtensions::UnpauseAnimations() noexcept
  {
    RefPtr document = ShareRefPtr(_document.get());
    if (!document || DocumentKeepsSVGAnimationsPaused(*document))
    {
      return;
    }
    for (auto &element : _timeContainers.Items())
    {
      element->UnpauseAnimations();
    }
    _animationsPaused = false;
  }

  void DocumentExtensions::ServiceAnimations() noexcept
  {
    for (auto &element : _timeContainers.Items())
    {
      element->TimeContainer().ServiceAnimations();
    }
  }

#pragma endregion

  void DocumentExtensions::DispatchLoadEventToOutermostSVGElements() noexcept
  {
    for (auto &element : _timeContainers.Items())
    {
      if (element->IsOutermostSVGSVGElement())
      {
        element->SendLoadEventIfPossible();
      }
    }
  }
}
