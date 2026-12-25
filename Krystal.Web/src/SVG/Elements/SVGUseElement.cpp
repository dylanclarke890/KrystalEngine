#include "Krystal.Web/SVG/Elements/SVGUseElement.hpp"
#include "Krystal.Web/DOM/Events/Event.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Nodes/Algorithms/NodeAlgorithms.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/ElementFactory.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/MutationAlgorithms.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceLoader.hpp"
#include "Krystal.Web/Loader/Cache/CachedSVGDocument.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/SVGGeometry.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGTransformableContainer.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSymbolElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  namespace
  {
    // Whether a `<use>` may instance @p element: SVG 1.1's template elements (the structural and graphics
    // elements and the text content elements), as in Chrome. SVG 2 allows any SVG element.
    KRYS_NODISCARD bool IsUseTemplateElement(const Element &element) noexcept
    {
      auto *svgElement = DynamicDowncast<SVGElement>(element);
      if (!svgElement)
      {
        return false;
      }
      switch (svgElement->TagQualifiedName().TagName())
      {
        case TagName::a:
        case TagName::circle:
        case TagName::desc:
        case TagName::ellipse:
        case TagName::g:
        case TagName::image:
        case TagName::line:
        case TagName::metadata:
        case TagName::path:
        case TagName::polygon:
        case TagName::polyline:
        case TagName::rect:
        case TagName::svg:
        case TagName::switch_:
        case TagName::symbol:
        case TagName::text:
        case TagName::textPath:
        case TagName::title:
        case TagName::tspan:
        case TagName::use:      return true;
        default:                return false;
      }
    }

    // Whether a `<use>` in a `<clipPath>` may reference @p element: a basic shape, `<path>` or `<text>`.
    // Indirect references are an error.
    KRYS_NODISCARD bool IsUseClipChild(const SVGElement &element) noexcept
    {
      switch (element.TagQualifiedName().TagName())
      {
        case TagName::circle:
        case TagName::ellipse:
        case TagName::line:
        case TagName::path:
        case TagName::polygon:
        case TagName::polyline:
        case TagName::rect:
        case TagName::text:     return true;
        default:                return false;
      }
    }

    // Whether @p use gives its width or height (@p name) as a length, rather than `auto` (absent, `auto` or
    // otherwise invalid, or negative).
    KRYS_NODISCARD bool IsUseSizeGiven(const SVGUseElement &use, const QualifiedName &name,
                                       svg::LengthDirection direction) noexcept
    {
      auto value = use.GetAttribute(name.LocalName());
      if (!value)
      {
        return false;
      }
      auto length = svg::Length::Parse(direction, *value);
      return length && length->Factor() >= 0;
    }

    // Each element of @p subtree that @p predicate matches, not looking inside them.
    template <typename TPredicate>
    KRYS_NODISCARD List<Ref<Element>> UseInstancesMatching(SVGElement &subtree, TPredicate predicate) noexcept
    {
      List<Ref<Element>> elements;
      auto *node = subtree.FirstChild();
      while (node)
      {
        auto *element = DynamicDowncast<Element>(node);
        if (element && predicate(*element))
        {
          elements.push_back(ShareRef(*element));
          node = dom::TreeTraversal::NextSkippingChildren(*node, &subtree);
        }
        else
        {
          node = dom::TreeQueries::Next(*node, &subtree);
        }
      }
      return elements;
    }

    // Removes @p instances from their tree, no longer instances of anything.
    void RemoveUseInstances(const List<Ref<Element>> &instances) noexcept
    {
      for (const auto &instance : instances)
      {
        if (auto *svgInstance = DynamicDowncast<SVGElement>(*instance))
        {
          svgInstance->SetCorrespondingElement(nullptr);
        }
        for (auto *node = instance->FirstChild(); node; node = dom::TreeQueries::Next(*node, instance.get()))
        {
          if (auto *descendant = DynamicDowncast<SVGElement>(node))
          {
            descendant->SetCorrespondingElement(nullptr);
          }
        }
        (void)dom::MutationAlgorithms::Remove(*instance);
      }
    }

    // Calls @p function with each SVG element of @p clone and the element in the same place in @p original,
    // which has the same shape.
    template <typename TFunction>
    void ForEachUseClonePair(SVGElement &clone, SVGElement &original, TFunction function) noexcept
    {
      Node *cloneNode = clone.FirstChild();
      Node *originalNode = original.FirstChild();
      while (cloneNode && originalNode)
      {
        auto *cloneElement = DynamicDowncast<SVGElement>(cloneNode);
        auto *originalElement = DynamicDowncast<SVGElement>(originalNode);
        if (cloneElement && originalElement)
        {
          function(*cloneElement, *originalElement);
        }
        cloneNode = dom::TreeQueries::Next(*cloneNode, &clone);
        originalNode = dom::TreeQueries::Next(*originalNode, &original);
      }
    }

    // Makes @p clone, a fresh deep clone of @p original, and its descendants instances of @p original's.
    void MakeUseInstances(SVGElement &clone, SVGElement &original) noexcept
    {
      krys_debug_assert(!clone.ParentNode());
      clone.SetCorrespondingElement(&original);
      ForEachUseClonePair(clone, original, [](SVGElement &cloneElement, SVGElement &originalElement)
                          { cloneElement.SetCorrespondingElement(&originalElement); });
    }

    // Makes @p replacement, a fresh copy of the instance @p replaced, and its descendants instances in their
    // place.
    void MoveUseInstances(SVGElement &replacement, SVGElement &replaced) noexcept
    {
      krys_debug_assert(!replacement.ParentNode());
      auto move = [](SVGElement &to, SVGElement &from)
      {
        RefPtr<SVGElement> corresponding = ShareRefPtr(from.CorrespondingElement());
        krys_debug_assert(corresponding);
        from.SetCorrespondingElement(nullptr);
        to.SetCorrespondingElement(corresponding.get());
      };
      move(replacement, replaced);
      ForEachUseClonePair(replacement, replaced, move);
    }

    // Copies the attributes and children of the instance @p replaced to the new element @p replacement, which
    // takes its place as an instance.
    void CopyUseInstance(SVGElement &replacement, SVGElement &replaced) noexcept
    {
      krys_debug_assert(!replacement.ParentNode());
      replaced.SynchronizeAllAttributes();
      for (const auto &attribute : replaced.AttributeList())
      {
        (void)replacement.SetAttributeNS(attribute->NamespaceURI(), DOMStringAtom(attribute->Name()),
                                         DOMString(attribute->Value()));
      }
      for (auto *child = replaced.FirstChild(); child; child = child->NextSibling())
      {
        krys_assert(!dom::NodeAlgorithms::CloneNode(*child, &replacement.NodeDocument(), true, &replacement)
                       .HasException());
      }
      MoveUseInstances(replacement, replaced);
      RemoveUseInstances(UseInstancesMatching(replacement, [](const Element &element)
                                              { return !IsUseTemplateElement(element); }));
    }

    // The SVG element @p localName in @p document.
    KRYS_NODISCARD Ref<SVGElement> CreateUseReplacement(Document &document, utf8_stringview localName,
                                                        TagName tagName) noexcept
    {
      return Downcast<SVGElement>(dom::ElementFactory::Create(
        document,
        QualifiedName(infra::namespaces::SVG, null, DOMStringAtom(localName), tagName, Namespace::SVG)));
    }

    // Calls @p function with each @p T in @p root, in tree order; it returns the node to carry on after (the
    // element itself, or what replaced it).
    template <typename T, typename TFunction>
    void ForEachUseInstanceOfType(ContainerNode &root, TFunction function) noexcept
    {
      auto *node = root.FirstChild();
      while (node)
      {
        auto *svgElement = DynamicDowncast<SVGElement>(node);
        T *element = nullptr;
        if constexpr (SameType<T, SVGElement>)
        {
          element = svgElement;
        }
        else
        {
          element = svgElement ? DynamicDowncast<T>(*svgElement) : nullptr;
        }
        if (element)
        {
          node = &function(*element);
        }
        node = dom::TreeQueries::Next(*node, &root);
      }
    }
  }

  SVGUseElement::SVGUseElement(Document &document) noexcept
      : SVGGraphicsElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Use),
        SVGURIReference(this), _x(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _y(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _width(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _height(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical))
  {
    krys_debug_assert(HasCustomStyleResolveCallbacks());

    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGUseElement::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGUseElement::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGUseElement::_width>(SVGNames::WidthAttr());
      PropertyRegistry::RegisterProperty<&SVGUseElement::_height>(SVGNames::HeightAttr());
    }
  }

  SVGUseElement::~SVGUseElement() noexcept
  {
    if (CachedResourceHandle externalDocument = _externalDocument)
    {
      externalDocument->RemoveClient(*this);
    }
  }

#pragma region SVGUseElement

  RefPtr<SVGElement> SVGUseElement::InstanceRoot() const noexcept
  {
    auto *root = UserAgentShadowRoot();
    return root ? ShareRefPtr(DynamicDowncast<SVGElement>(root->FirstChild())) : nullptr;
  }

#pragma endregion

  RefPtr<SVGElement> SVGUseElement::ClipChild() const noexcept
  {
    auto instanceRoot = InstanceRoot();
    return instanceRoot && IsUseClipChild(*instanceRoot) ? instanceRoot : nullptr;
  }

  RenderElement *SVGUseElement::RendererClipChild() const noexcept
  {
    auto child = ClipChild();
    return child ? child->Renderer() : nullptr;
  }

  void SVGUseElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                       Maybe<DOMStringView> value) noexcept
  {
    // A negative width or height is invalid and ignored.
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
    SVGURIReference::ParseAttribute(name, value);
    SVGGraphicsElement::AttributeChanged(name, oldValue, value);
  }

  void SVGUseElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    InstanceInvalidationGuard guard(*this);
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      UpdateRelativeLengthsInformation();
      if (attributeName == SVGNames::WidthAttr() || attributeName == SVGNames::HeightAttr())
      {
        if (auto instanceRoot = InstanceRoot())
        {
          TransferSizeToInstanceRoot(*instanceRoot);
        }
      }
      UpdateSVGRendererForElementChange();
      return;
    }
    if (SVGURIReference::IsKnownAttribute(attributeName))
    {
      UpdateExternalDocument();
      InvalidateShadowTree();
      return;
    }
    SVGGraphicsElement::SVGAttributeChanged(attributeName);
  }

  void SVGUseElement::OnInsert() noexcept
  {
    SVGGraphicsElement::OnInsert();
    if (!IsConnected())
    {
      return;
    }
    // A tree still to be built was dropped from the document's list when this element left it.
    if (_shadowTreeNeedsUpdate)
    {
      NodeDocument().AddElementWithPendingUserAgentShadowTreeUpdate(*this);
    }
    InvalidateShadowTree();
  }

  void SVGUseElement::OnPostConnection() noexcept
  {
    SVGGraphicsElement::OnPostConnection();
    UpdateExternalDocument();
  }

  void SVGUseElement::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    // Read whether the tree was waiting before the base invalidates instances, which marks it again.
    bool disconnected = oldAncestor.IsConnected() && !IsConnected();
    if (disconnected && _shadowTreeNeedsUpdate)
    {
      NodeDocument().RemoveElementWithPendingUserAgentShadowTreeUpdate(*this);
    }
    SVGGraphicsElement::OnRemove(isSubtreeRoot, oldAncestor);
    if (disconnected)
    {
      ClearShadowTree();
      UpdateExternalDocument();
    }
  }

  void SVGUseElement::BuildPendingResource() noexcept
  {
    InvalidateShadowTree();
  }

  void SVGUseElement::NotifyFinished(CachedResource &resource) noexcept
  {
    InvalidateShadowTree();
    if (resource.ErrorOccurred())
    {
      SetErrorOccurred(true);
      (void)DispatchEvent(*Event::Create(event_names::Error, false, false));
    }
    else if (!resource.GetResourceError().IsCancellation())
    {
      SVGURIReference::DispatchLoadEvent();
    }
  }

  RenderPtr<RenderElement> SVGUseElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGTransformableContainer>(*this, krys::move(style));
  }

  RectF SVGUseElement::GetBBox(StyleUpdateStrategy strategy) noexcept
  {
    // The box is in the use's user space, which x and y translate after its transform.
    auto box = SVGGraphicsElement::GetBBox(strategy);
    if (box.IsEmpty())
    {
      return {};
    }
    if (const auto *placement = painting::PlacementOf(*this))
    {
      box.Move(ToSizeF(painting::SVGFragmentOf(*placement, *this)->UseOffset));
      return box;
    }
    auto *container = DynamicDowncast<LegacyRenderSVGTransformableContainer>(Renderer());
    krys_debug_assert(container && container->IsObjectBoundingBoxValid());
    box.Move(container->AdditionalTranslation());
    return box;
  }

  Path SVGUseElement::ToClipPath() noexcept
  {
    auto *child = DynamicDowncast<SVGGraphicsElement>(ClipChild().get());
    if (!child)
    {
      return {};
    }
    // x and y translate after the transform.
    auto path = child->ToClipPath();
    svg::LengthContext context(this);
    path.Translate(SizeF(X().Value(context), Y().Value(context)));
    path.Transform(AnimatedLocalTransform());
    return path;
  }

  bool SVGUseElement::SelfHasRelativeLengths() const noexcept
  {
    if (X().IsRelative() || Y().IsRelative() || Width().IsRelative() || Height().IsRelative())
    {
      return true;
    }
    auto instanceRoot = InstanceRoot();
    return instanceRoot && instanceRoot->HasRelativeLengths();
  }

  Document *SVGUseElement::ExternalDocument() const noexcept
  {
    return _externalDocument ? _externalDocument->Document() : nullptr;
  }

  void SVGUseElement::UpdateExternalDocument() noexcept
  {
    Ref<Document> document = ShareRef(NodeDocument());
    auto url = document->CompleteUrl(Href());
    // Data URL resource requests aren't allowed in `use`.
    if (url.ProtocolIsData())
    {
      return;
    }

    // FIXME: SVG 2 lets an href without a fragment reference the other file's root element.
    net::Url externalUrl;
    if (IsConnected() && svg::IsExternalReference(Href(), *document) && url.HasFragmentIdentifier())
    {
      externalUrl = krys::move(url);
    }
    if (externalUrl == (_externalDocument ? _externalDocument->Url() : net::Url()))
    {
      return;
    }

    if (CachedResourceHandle externalDocument = _externalDocument)
    {
      externalDocument->RemoveClient(*this);
    }
    _externalDocument = nullptr;
    if (!externalUrl.IsNull())
    {
      // No fetch mode, destination or sniffing policy: there are no origins or HTTP semantics.
      CachedResourceRequest request(net::ResourceRequest(krys::move(externalUrl)),
                                    CachedResourceLoader::DefaultCachedResourceOptions());
      if (auto requested = document->GetCachedResourceLoader().RequestSVGDocument(krys::move(request)))
      {
        _externalDocument = *requested;
      }
      if (CachedResourceHandle externalDocument = _externalDocument)
      {
        externalDocument->AddClient(*this);
      }
    }
    InvalidateShadowTree();
  }

  RefPtr<SVGElement> SVGUseElement::ReferencedElement(DOMStringAtom *pendingId) const noexcept
  {
    // An instance of a use resolves its corresponding element's href.
    auto *corresponding = CorrespondingElement();
    const auto &original = corresponding ? Downcast<SVGUseElement>(*corresponding) : *this;

    auto target = svg::TargetElement(original.Href(), original.TreeScope(), original.ExternalDocument());
    if (pendingId)
    {
      // A missing element of another file isn't waited for in this document.
      *pendingId = svg::IsExternalReference(original.Href(), original.NodeDocument())
                     ? DOMStringAtom(null)
                     : krys::move(target.Identifier);
    }

    // A reference to anything but an SVG element (here, anything but a template element) is invalid.
    RefPtr<SVGElement> referenced = DynamicDowncast<SVGElement>(target.Element);
    if (!referenced || !referenced->IsConnected() || !IsUseTemplateElement(*referenced))
    {
      return nullptr;
    }

    // A reference to an ancestor is an invalid circular reference; in a shadow tree, to the element an
    // ancestor is an instance of.
    if (corresponding)
    {
      for (const SVGElement *ancestor = this; ancestor;
           ancestor = DynamicDowncast<SVGElement>(ancestor->ParentNode()))
      {
        if (ancestor->CorrespondingElement() == referenced.get())
        {
          return nullptr;
        }
      }
    }
    else if (dom::TreeQueries::IsInclusiveAncestor(*referenced, *this))
    {
      return nullptr;
    }
    return referenced;
  }

  void SVGUseElement::UpdateUserAgentShadowTree() noexcept
  {
    _shadowTreeNeedsUpdate = false;
    // FIXME: Clone only what changed, rather than the whole tree each time.
    ClearShadowTree();
    if (!IsConnected())
    {
      return;
    }
    NodeDocument().RemoveElementWithPendingUserAgentShadowTreeUpdate(*this);

    // An unresolved reference waits for an element to take the id.
    DOMStringAtom pendingId = null;
    auto referenced = ReferencedElement(&pendingId);
    if (!referenced)
    {
      TreeScopeForSVGReferences().AddPendingSVGResource(pendingId, *this);
      return;
    }

    krys_assert(!dom::TreeQueries::IsDescendant(*this, *referenced));
    AppendInstances(EnsureUserAgentShadowRoot(), *referenced);
    ExpandUseInstances();
    ExpandSymbolInstances();
    UpdateRelativeLengthsInformation();
    CopyEventListenersToInstances();

    // Rebuild the uses that instance this one; marking this tree as waiting meanwhile stops a cycle coming
    // back to it.
    _shadowTreeNeedsUpdate = true;
    InvalidateDependentShadowTrees();
    _shadowTreeNeedsUpdate = false;
  }

  void SVGUseElement::AppendInstances(ContainerNode &parent, SVGElement &referenced) const noexcept
  {
    auto clone = dom::NodeAlgorithms::CloneNode(referenced, &NodeDocument(), true);
    krys_assert(!clone.HasException());
    Ref<SVGElement> instanceRoot = ShareRef(Downcast<SVGElement>(*clone.ReleaseValue()));
    MakeUseInstances(*instanceRoot, referenced);

    // Elements a use can't instance are removed after cloning, as they're rare. So are symbols inside the
    // referenced element: they draw nothing, and would otherwise be expanded into <svg>s.
    RemoveUseInstances(UseInstancesMatching(*instanceRoot, [](const Element &element)
                                            { return !IsUseTemplateElement(element); }));
    RemoveUseInstances(UseInstancesMatching(*instanceRoot,
                                            [](const Element &element)
                                            {
                                              auto *svgElement = DynamicDowncast<SVGElement>(element);
                                              return svgElement && Is<SVGSymbolElement>(*svgElement);
                                            }));
    TransferSizeToInstanceRoot(*instanceRoot);
    (void)parent.AppendChild(*instanceRoot);
  }

  void SVGUseElement::ExpandUseInstances() const noexcept
  {
    // Each use in the tree becomes a <g> with its attributes but x, y, width, height and href, holding its
    // own referenced element's instances.
    ForEachUseInstanceOfType<SVGUseElement>(
      *UserAgentShadowRoot(),
      [&](SVGUseElement &element) -> Node &
      {
        Ref<SVGUseElement> use = ShareRef(element);
        auto referenced = use->ReferencedElement();
        auto group = CreateUseReplacement(NodeDocument(), u8"g", TagName::g);
        CopyUseInstance(*group, *use);
        for (const auto *name : {&SVGNames::XAttr(), &SVGNames::YAttr(), &SVGNames::WidthAttr(),
                                 &SVGNames::HeightAttr(), &SVGNames::HrefAttr()})
        {
          group->RemoveAttribute(name->LocalName());
        }
        group->RemoveAttributeNS(svg::XLinkNames::HrefAttr().NamespaceURI(),
                                 svg::XLinkNames::HrefAttr().LocalName());
        if (referenced)
        {
          use->AppendInstances(*group, *referenced);
        }
        (void)use->ParentNode()->ReplaceChild(*group, *use);
        return *group;
      });
  }

  void SVGUseElement::ExpandSymbolInstances() const noexcept
  {
    // A symbol's instance is an <svg>, sized by the use (see TransferSizeToInstanceRoot).
    ForEachUseInstanceOfType<SVGSymbolElement>(*UserAgentShadowRoot(),
                                               [&](SVGSymbolElement &element) -> Node &
                                               {
                                                 Ref<SVGSymbolElement> symbol = ShareRef(element);
                                                 auto svg = CreateUseReplacement(NodeDocument(), u8"svg",
                                                                                 TagName::svg);
                                                 CopyUseInstance(*svg, *symbol);
                                                 (void)symbol->ParentNode()->ReplaceChild(*svg, *symbol);
                                                 return *svg;
                                               });
  }

  void SVGUseElement::CopyEventListenersToInstances() const noexcept
  {
    // Any event listeners on an element in the referenced graphics also listen on each of its instances.
    // FIXME: Share the corresponding element's listeners rather than copying them.
    ForEachUseInstanceOfType<SVGElement>(
      *UserAgentShadowRoot(),
      [](SVGElement &instance) -> Node &
      {
        for (auto &listener : instance.CorrespondingElement()->EventListeners())
        {
          instance.AddEventListener(
            listener->Type(), ShareRef(*listener->Callback()),
            AddEventListenerOptions {
              {listener->Capture()}, listener->Once(), listener->Passive(), listener->Signal()});
        }
        return instance;
      });
  }

  void SVGUseElement::TransferSizeToInstanceRoot(SVGElement &instanceRoot) const noexcept
  {
    // The width and height on the use override those on a referenced <svg> or <symbol>, unless they're auto;
    // the instance root is checked, as a <symbol>'s may already be an <svg>.
    if (!Is<SVGSymbolElement>(instanceRoot) && !Is<SVGSvgElement>(instanceRoot))
    {
      return;
    }
    RefPtr<SVGElement> corresponding = ShareRefPtr(instanceRoot.CorrespondingElement());
    auto transfer = [&](const svg::Length &length, const QualifiedName &name, svg::LengthDirection direction)
    {
      Maybe<DOMString> value;
      if (IsUseSizeGiven(*this, name, direction))
      {
        value = length.ToString();
      }
      else if (corresponding)
      {
        value = corresponding->GetAttribute(name.LocalName());
      }
      if (value)
      {
        (void)instanceRoot.SetAttribute(name.LocalName(), krys::move(*value));
      }
      else
      {
        instanceRoot.RemoveAttribute(name.LocalName());
      }
    };
    transfer(Width(), SVGNames::WidthAttr(), svg::LengthDirection::Horizontal);
    transfer(Height(), SVGNames::HeightAttr(), svg::LengthDirection::Vertical);
  }

  void SVGUseElement::ClearShadowTree() noexcept
  {
    if (RefPtr<web::ShadowRoot> root = ShareRefPtr(UserAgentShadowRoot()))
    {
      (void)dom::MutationAlgorithms::ReplaceAll(nullptr, *root);
    }
  }

  void SVGUseElement::InvalidateShadowTree() noexcept
  {
    if (_shadowTreeNeedsUpdate)
    {
      return;
    }
    _shadowTreeNeedsUpdate = true;
    InvalidateStyleAndRenderersForSubtree();
    InvalidateDependentShadowTrees();
    if (IsConnected())
    {
      NodeDocument().AddElementWithPendingUserAgentShadowTreeUpdate(*this);
    }
  }

  void SVGUseElement::InvalidateDependentShadowTrees() noexcept
  {
    for (auto &instance : Instances())
    {
      if (RefPtr<SVGUseElement> use = ShareRefPtr(instance->CorrespondingUseElement()))
      {
        use->InvalidateShadowTree();
      }
    }
  }
}
