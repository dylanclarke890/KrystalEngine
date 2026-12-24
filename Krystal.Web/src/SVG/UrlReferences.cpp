#include "Krystal.Web/SVG/UrlReferences.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGMarkerResource.hpp"
#include "Krystal.Web/CSS/Values/Computed/Url.hpp"
#include "Krystal.Web/DOM/Mixins/DocumentOrShadowRoot.hpp"
#include "Krystal.Web/DOM/Mixins/NonElementParentNode.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/SVG/Elements/SVGUseElement.hpp"

namespace krys::web::svg
{
  namespace
  {
    /// @brief @p url without the whitespace around it, which isn't part of it.
    /// @see https://svgwg.org/svg2-draft/linking.html#processingURL
    KRYS_NODISCARD DOMStringView StripReference(DOMStringView url) noexcept
    {
      constexpr auto whitespace = DOMStringView(u8" \t\n\f\r");
      auto start = url.find_first_not_of(whitespace);
      return start == DOMStringView::npos ? DOMStringView {}
                                          : url.substr(start, url.find_last_not_of(whitespace) + 1 - start);
    }
  }

  bool IsExternalReference(DOMStringView url, const Document &document) noexcept
  {
    url = StripReference(url);
    if (url.starts_with(u8'#'))
    {
      return false;
    }
    return !net::EqualIgnoringFragmentIdentifier(document.CompleteUrl(url), document.BaseUrl());
  }

  DOMStringAtom FragmentIdentifier(DOMStringView url, const Document &document) noexcept
  {
    url = StripReference(url);
    auto start = url.find(u8'#');
    if (start == DOMStringView::npos || IsExternalReference(url, document))
    {
      return DOMStringAtom::Empty();
    }
    return DOMStringAtom(url.substr(start + 1));
  }

  DOMStringAtom FragmentIdentifier(const css::computed::Url &url, const Document &document) noexcept
  {
    return FragmentIdentifier(url.Resolved.String(), document);
  }

  DOMStringAtom FragmentIdentifier(const css::computed::SVGMarkerResource &markerResource,
                                   const Document &document) noexcept
  {
    if (auto url = markerResource.TryUrl())
    {
      return FragmentIdentifier(*url, document);
    }
    return DOMStringAtom::Empty();
  }

  ReferenceTarget TargetElement(DOMStringView url, const DocumentOrShadowRoot &treeScope,
                                Document *externalDocument) noexcept
  {
    url = StripReference(url);
    auto start = url.find(u8'#');
    if (start == DOMStringView::npos)
    {
      return {};
    }
    auto id = DOMStringAtom(url.substr(start + 1));
    if (id.View().empty())
    {
      return {};
    }

    if (externalDocument)
    {
      return {externalDocument->GetElementById(id.View()), krys::move(id)};
    }

    // A reference to another document needs that document fetched.
    auto &document = treeScope.RootNode().NodeDocument();
    if (IsExternalReference(url, document))
    {
      return {nullptr, krys::move(id)};
    }

    // References from a `<use>` element's shadow tree are to the tree it's in.
    auto *shadowHost = dom::TreeTraversal::ShadowHost(treeScope.RootNode());
    if (auto *svgHost = DynamicDowncast<SVGElement>(shadowHost); svgHost && Is<SVGUseElement>(*svgHost))
    {
      return {
        dom::mixins::NonElementParentNode::GetElementById(shadowHost->TreeScope().RootNode(), id.View()),
        krys::move(id)};
    }
    return {dom::mixins::NonElementParentNode::GetElementById(treeScope.RootNode(), id.View()),
            krys::move(id)};
  }

  ReferenceTarget TargetElement(const css::computed::Url &url, const DocumentOrShadowRoot &treeScope,
                                Document *externalDocument) noexcept
  {
    return TargetElement(url.Resolved.String(), treeScope, externalDocument);
  }
}
