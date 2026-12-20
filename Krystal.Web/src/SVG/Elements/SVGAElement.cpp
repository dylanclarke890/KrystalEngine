#include "Krystal.Web/SVG/Elements/SVGAElement.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/DOM/Collections/DOMTokenList.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Mixins/NonElementParentNode.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/HTML/Elements/Algorithms/HyperlinkAlgorithms.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "Krystal.Web/Loader/FrameLoader.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGTransformableContainer.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGInline.hpp"
#include "Krystal.Web/SVG/Animation/SVGSMILElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextContentElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGAElement::SVGAElement(Document &document) noexcept
      : SVGGraphicsElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::A),
        SVGURIReference(this), _target(SVGAnimatedString::Create(this))
  {
    _eventTargetFlags.Add(dom::EventTargetFlag::HasActivationBehavior);

    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGAElement::_target>(SVGNames::TargetAttr());
    }
  }

  SVGAElement::~SVGAElement() noexcept = default;

#pragma region SVGAElement

  DOMString SVGAElement::Download() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"download").value_or(u8"");
  }

  void SVGAElement::Download(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"download", krys::move(value));
  }

  USVString SVGAElement::Ping() const noexcept
  {
    return html::Reflect<USVString>(*this, u8"ping");
  }

  void SVGAElement::Ping(USVString value) noexcept
  {
    html::Reflect<USVString>(*this, u8"ping", krys::move(value));
  }

  DOMString SVGAElement::Rel() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"rel").value_or(u8"");
  }

  void SVGAElement::Rel(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"rel", krys::move(value));
  }

  DOMTokenList &SVGAElement::RelList() noexcept
  {
    if (!_relList)
    {
      _relList = DOMTokenList::Create(*this, SVGNames::RelAttr().LocalName(),
                                      [](Document &, DOMStringView token)
                                      {
                                        return text::IsASCIICaselessEqual(token, u8"noreferrer")
                                               || text::IsASCIICaselessEqual(token, u8"noopener")
                                               || text::IsASCIICaselessEqual(token, u8"opener");
                                      });
    }
    return *_relList;
  }

  DOMString SVGAElement::HrefLang() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"hreflang").value_or(u8"");
  }

  void SVGAElement::HrefLang(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"hreflang", krys::move(value));
  }

  DOMString SVGAElement::Type() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"type").value_or(u8"");
  }

  void SVGAElement::Type(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"type", krys::move(value));
  }

  DOMString SVGAElement::ReferrerPolicy() const noexcept
  {
    return html::ReflectEnumerated<"referrerpolicy">(*this);
  }

  void SVGAElement::ReferrerPolicy(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"referrerpolicy", krys::move(value));
  }

#pragma endregion

  void SVGAElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                     Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::TargetAttr())
    {
      _target->SetBaseValInternal(DOMString {value.value_or(DOMStringView {})});
    }
    else if (name == SVGNames::RelAttr() && _relList)
    {
      _relList->AssociatedAttributeValueChanged();
    }
    SVGURIReference::ParseAttribute(name, value);
    SVGGraphicsElement::AttributeChanged(name, oldValue, value);
  }

  void SVGAElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    // Whether the element is a link follows from its href (css::IsLink), which the style reads.
    if (SVGURIReference::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      return;
    }
    SVGGraphicsElement::SVGAttributeChanged(attributeName);
  }

  RenderPtr<RenderElement> SVGAElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    // Inside text, the link is an inline around its text; elsewhere it's a group.
    auto *svgParent = DynamicDowncast<SVGElement>(ParentNode());
    if (svgParent && Is<SVGTextContentElement>(*svgParent))
    {
      return CreateRenderer<RenderSVGInline>(RenderObject::Type::SVGInline, *this, krys::move(style));
    }
    return CreateRenderer<LegacyRenderSVGTransformableContainer>(*this, krys::move(style));
  }

  bool SVGAElement::ChildShouldCreateRenderer(const Node &child) const noexcept
  {
    // An <a> may contain what its parent may, except another <a>.
    // @see https://svgwg.org/svg2-draft/linking.html#AElement
    if (auto *svgChild = DynamicDowncast<SVGElement>(child); svgChild && Is<SVGAElement>(*svgChild))
    {
      return false;
    }
    if (auto *svgParent = DynamicDowncast<SVGElement>(ParentElement()))
    {
      return svgParent->ChildShouldCreateRenderer(child);
    }
    return SVGElement::ChildShouldCreateRenderer(child);
  }

  void SVGAElement::ActivationBehavior(Event &event) noexcept
  {
    if (css::IsLink(*this))
    {
      FollowTheHyperlink(event);
    }
  }

  void SVGAElement::DefaultEventHandler(Event &event) noexcept
  {
    if (css::IsLink(*this))
    {
      if (Focused() && html::HyperlinkAlgorithms::IsEnterKeyKeydownEvent(event))
      {
        event.SetDefaultHandled();
        (void)DispatchSimulatedClick(&event);
        return;
      }
      // A click is followed as the activation behaviour; other buttons' clicks (the middle button opening the
      // link elsewhere) are followed here, and the host decides from the button.
      if (event.Type() == event_names::AuxClick && MouseEvent::CanTriggerActivationBehavior(event))
      {
        FollowTheHyperlink(event);
        return;
      }
    }
    SVGGraphicsElement::DefaultEventHandler(event);
  }

  bool SVGAElement::CanStartSelection() const noexcept
  {
    // Dragging a link drags it rather than selecting, unless it's editable.
    return css::IsLink(*this) ? HasEditableStyle() : SVGElement::CanStartSelection();
  }

  void SVGAElement::FollowTheHyperlink(Event &event) noexcept
  {
    auto url = infra::StringAlgorithms::StripLeadingAndTrailingWhitespace(Href());

    // A link to an animation element in the document begins it.
    // @see https://svgwg.org/specs/animations/#HyperlinkActivation
    if (url.starts_with(u8'#'))
    {
      auto target = dom::mixins::NonElementParentNode::GetElementById(TreeScope().RootNode(), url.substr(1));
      if (RefPtr animation = ShareRefPtr(DynamicDowncast<SVGSMILElement>(target.get())))
      {
        animation->BeginByLinkActivation();
        event.SetDefaultHandled();
        return;
      }
    }

    // Otherwise the frame navigates to the URL in the target, `_blank` for SVG 1.1's xlink:show="new".
    Ref<Document> document = ShareRef(NodeDocument());
    auto target = Target();
    const auto &show = svg::XLinkNames::ShowAttr();
    if (target.View().empty() && GetAttributeNS(show.NamespaceURI(), show.LocalName()) == u8"new")
    {
      target = u8"_blank";
    }
    event.SetDefaultHandled();
    if (RefPtr<Frame> frame = ShareRefPtr(document->Frame()))
    {
      frame->Loader().ChangeLocation(document->CompleteUrl(url), target, &event,
                                     html::HyperlinkAlgorithms::HyperlinkReferrerPolicy(*this), null, this);
    }
  }
}
