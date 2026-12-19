#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/DOM/Types/QualifiedName.hpp"
#include "Krystal.Web/SVG/Properties/SVGAnimatedString.hpp"
#include "Krystal.Web/SVG/UrlReferences.hpp"

namespace krys::web
{
  class SVGElement;

  namespace svg
  {
    template <typename TOwner, typename... TBaseTypes>
    class PropertyOwnerRegistry;
  }

  /// @brief The `SVGURIReference` mixin: the `href` attribute of the elements that refer to a resource, or
  /// the deprecated `xlink:href` when there's no `href`.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGURIReference
  class SVGURIReference
  {
    KRYS_NON_COPYABLE(SVGURIReference);

  private:
    Ref<SVGAnimatedString> _href;

  public:
    virtual ~SVGURIReference() noexcept = default;

    void ParseAttribute(const QualifiedName &name, Maybe<DOMStringView> value) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGURIReference>;

    KRYS_NODISCARD const DOMString &Href() const noexcept
    {
      return _href->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGURIReference__href
    KRYS_NODISCARD SVGAnimatedString &HrefAnimated() noexcept
    {
      return *_href;
    }

  protected:
    explicit SVGURIReference(SVGElement *contextElement) noexcept;

    KRYS_NODISCARD static bool IsKnownAttribute(const QualifiedName &attributeName) noexcept;

    KRYS_NODISCARD virtual bool HaveFiredLoadEvent() const noexcept
    {
      return false;
    }

    virtual void SetHaveFiredLoadEvent(bool) noexcept
    {
    }

    KRYS_NODISCARD virtual bool ErrorOccurred() const noexcept
    {
      return false;
    }

    virtual void SetErrorOccurred(bool) noexcept
    {
    }

    /// @brief Whether the `href` is resolved, as far as the load event is concerned: it's empty, a data URL
    /// or a same-document reference, or the document it references has loaded or failed to.
    /// @see https://svgwg.org/svg2-draft/linking.html#processingURL
    KRYS_NODISCARD bool HaveLoadedRequiredResources() const noexcept;

    /// @brief Fires the element's load event, once.
    void DispatchLoadEvent() noexcept;

  private:
    KRYS_NODISCARD SVGElement &ContextElement() const noexcept;
  };
}
