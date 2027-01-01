#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/WeakSet.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"

namespace krys::web
{
  class Document;
  class SVGElement;
  class SVGResourcesCache;
  class SVGSvgElement;
}

namespace krys::web::svg
{
  /// @brief What a document keeps for its SVG content, which it creates on first use: the renderers' resource
  /// cache, the elements whose URL references wait to be resolved again, and the `<svg>` elements whose time
  /// containers run its SMIL animations.
  class DocumentExtensions final
  {
    KRYS_NON_COPY_MOVABLE(DocumentExtensions);

  private:
    WeakPtr<Document> _document;
    UniquePtr<SVGResourcesCache> _resourcesCache;
    List<Ref<SVGElement>> _elementsToRebuild;
    WeakSet<SVGSvgElement> _timeContainers;
    bool _animationsPaused;

  public:
    explicit DocumentExtensions(Document &document) noexcept;

    ~DocumentExtensions() noexcept;

    KRYS_NODISCARD SVGResourcesCache &ResourcesCache() noexcept
    {
      return *_resourcesCache;
    }

#pragma region URL references

    /// @brief Remembers @p element, whose reference target left the document, to resolve its reference again
    /// once the tree mutation is done (`RebuildElements`).
    void AddElementToRebuild(SVGElement &element) noexcept;

    void RemoveElementToRebuild(SVGElement &element) noexcept;

    /// @brief Resolves again the references of the elements remembered since the last call.
    void RebuildElements() noexcept;

    /// @brief Resolves again the references of the elements that refer to @p target, as its id changed.
    static void RebuildReferencesTo(SVGElement &target) noexcept;

#pragma endregion

#pragma region SMIL animation

    /// @brief Adds @p element, a connected `<svg>`, to the time containers, pausing it if animations are.
    void AddTimeContainer(SVGSvgElement &element) noexcept;

    void RemoveTimeContainer(SVGSvgElement &element) noexcept;

    /// @brief Begins every time container's animations, once the document has loaded.
    void StartAnimations() noexcept;

    void PauseAnimations() noexcept;

    /// @brief Unpauses the animations, unless the document's frame has none or doesn't animate images.
    void UnpauseAnimations() noexcept;

    KRYS_NODISCARD bool AnimationsPaused() const noexcept
    {
      return _animationsPaused;
    }

    /// @brief Samples the time containers' animations, in the rendering update.
    void ServiceAnimations() noexcept;

#pragma endregion

    /// @brief Fires `load` at each outermost `<svg>` whose resources have loaded, as the document's does.
    void DispatchLoadEventToOutermostSVGElements() noexcept;
  };
}
