#include "Krystal.Web/SVG/SVGURIReference.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/SVGPropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGURIReference::SVGURIReference(SVGElement *contextElement) noexcept
      : _href(SVGAnimatedString::Create(contextElement))
  {
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<&SVGURIReference::_href>(SVGNames::HrefAttr());
      PropertyRegistry::RegisterProperty<&SVGURIReference::_href>(svg::XLinkNames::HrefAttr());
    }
  }

  bool SVGURIReference::IsKnownAttribute(const QualifiedName &attributeName) noexcept
  {
    return PropertyRegistry::IsKnownAttribute(attributeName);
  }

  SVGElement &SVGURIReference::ContextElement() const noexcept
  {
    return *_href->ContextElement();
  }

  void SVGURIReference::ParseAttribute(const QualifiedName &name, Maybe<DOMStringView> value) noexcept
  {
    // `xlink:href` is used only if there's no `href`.
    const auto &xlinkHref = svg::XLinkNames::HrefAttr();
    if (name.Matches(SVGNames::HrefAttr()))
    {
      _href->SetBaseValInternal(value ? DOMString {*value}
                                      : ContextElement()
                                          .GetAttributeNS(xlinkHref.NamespaceURI(), xlinkHref.LocalName())
                                          .value_or(DOMString {}));
    }
    else if (name.Matches(xlinkHref)
             && !ContextElement().HasAttributeNS(null, SVGNames::HrefAttr().LocalName()))
    {
      _href->SetBaseValInternal(DOMString {value.value_or(DOMStringView {})});
    }
  }

  bool SVGURIReference::HaveLoadedRequiredResources() const noexcept
  {
    if (Href().empty())
    {
      return true;
    }
    auto &document = ContextElement().NodeDocument();
    if (document.CompleteUrl(Href()).ProtocolIsData() || !svg::IsExternalReference(Href(), document))
    {
      return true;
    }
    return ErrorOccurred() || HaveFiredLoadEvent();
  }

  void SVGURIReference::DispatchLoadEvent() noexcept
  {
    if (HaveFiredLoadEvent())
    {
      return;
    }

    SetHaveFiredLoadEvent(true);
    krys_assert(ContextElement().HaveLoadedRequiredResources());
    ContextElement().SendLoadEventIfPossible();
  }
}
