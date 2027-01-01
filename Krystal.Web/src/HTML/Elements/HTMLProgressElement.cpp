#include "Krystal.Web/HTML/Elements/HTMLProgressElement.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/PseudoClassChangeInvalidation.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/ProgressShadowElement.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/ParserIdioms.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderProgress.hpp"
#include <cmath>

namespace krys::web
{
  HTMLProgressElement::HTMLProgressElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::Progress, {},
                    dom::NodeFlag::HasCustomStyleResolveCallbacks),
        _animationTimer(*this, &HTMLProgressElement::AnimationTimerFired)
  {
  }

  HTMLProgressElement::~HTMLProgressElement() noexcept = default;

  Ref<HTMLProgressElement> HTMLProgressElement::Create(Document &document) noexcept
  {
    auto progress = CreateRef<HTMLProgressElement>(document);
    progress->EnsureUserAgentShadowRoot();
    return progress;
  }

#pragma region HTMLProgressElement

  // https://html.spec.whatwg.org/multipage/form-elements.html#dom-progress-value
  // https://html.spec.whatwg.org/multipage/form-elements.html#concept-progress-current-value
  double HTMLProgressElement::Value() const noexcept
  {
    // An indeterminate progress bar has no value attribute, so its value is 0 too.
    double value = html::ParseHTMLFloatingPointNumberValue(GetAttribute(u8"value").value_or(DOMString()));
    return !std::isfinite(value) || value < 0 ? 0 : std::min(value, Max());
  }

  void HTMLProgressElement::Value(double value) noexcept
  {
    html::Reflect<double>(*this, u8"value", krys::move(value));
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#concept-progress-maximum
  double HTMLProgressElement::Max() const noexcept
  {
    double max = html::ParseHTMLFloatingPointNumberValue(GetAttribute(u8"max").value_or(DOMString()));
    return !std::isfinite(max) || max <= 0 ? 1 : max;
  }

  void HTMLProgressElement::Max(double value) noexcept
  {
    if (value > 0)
    {
      html::Reflect<double>(*this, u8"max", krys::move(value));
    }
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#dom-progress-position
  double HTMLProgressElement::Position() const noexcept
  {
    if (!IsDeterminate())
    {
      return HTMLProgressElement::IndeterminatePosition;
    }
    return Value() / Max();
  }

#pragma endregion

  bool HTMLProgressElement::MatchesIndeterminatePseudoClass() const noexcept
  {
    return !IsDeterminate();
  }

  RenderProgress *HTMLProgressElement::GetRenderProgress() const noexcept
  {
    if (auto *renderProgress = DynamicDowncast<RenderProgress>(Renderer()))
    {
      return renderProgress;
    }

    auto *root = UserAgentShadowRoot();
    auto *inner = root ? root->FirstChild() : nullptr;
    auto *renderer = inner ? inner->Renderer() : nullptr;
    return renderer ? DynamicDowncast<RenderProgress>(*renderer) : nullptr;
  }

  void HTMLProgressElement::ScheduleAnimationFrame() noexcept
  {
    const auto *frame = NodeDocument().Frame();
    if (!_isDeterminate && frame && !_animationTimer.IsActive())
    {
      _animationTimer.StartOneShot(frame->PreferredRenderingUpdateInterval());
    }
  }

  void HTMLProgressElement::AnimationTimerFired() noexcept
  {
    if (!_isDeterminate && BoxStyle())
    {
      MarkForLayout(dom::LayoutMark::NeedsRepaint);
    }
  }

  void HTMLProgressElement::OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                                               Maybe<DOMStringView> value,
                                               const DOMStringAtom &namespaceURI) noexcept
  {
    HTMLElement::OnAttributeChanged(localName, oldValue, value, namespaceURI);
    if (namespaceURI != null)
    {
      return;
    }

    if (localName == u8"value")
    {
      UpdateDeterminateState();
      DidElementStateChange();
    }
    else if (localName == u8"max")
    {
      DidElementStateChange();
    }
  }

  RenderPtr<RenderElement> HTMLProgressElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    if (!css::computed::IsNativeAppearance(style.UsedAppearance()))
    {
      return RenderElement::CreateFor(*this, krys::move(style));
    }

    return CreateRenderer<RenderProgress>(*this, krys::move(style));
  }

  void HTMLProgressElement::DidAttachRenderers() noexcept
  {
    if (auto *renderer = GetRenderProgress())
    {
      MarkForLayout(dom::LayoutMark::NeedsRepaint);
      renderer->UpdateFromElement();
    }
  }

  void HTMLProgressElement::UpdateDeterminateState() noexcept
  {
    bool newIsDeterminate = HasAttribute(u8"value");
    if (_isDeterminate == newIsDeterminate)
    {
      return;
    }

    css::PseudoClassChangeInvalidation styleInvalidation(*this, css::SelectorPseudoClass::Indeterminate,
                                                         !newIsDeterminate);
    _isDeterminate = newIsDeterminate;
    if (!_isDeterminate)
    {
      _animationStartTime = MonotonicTime::Now();
    }
  }

  void HTMLProgressElement::DidElementStateChange() noexcept
  {
    if (auto *valueElement = _valueElement.get())
    {
      valueElement->SetInlineSizePercentage(Position() * 100);
    }
    if (BoxStyle())
    {
      MarkForLayout(dom::LayoutMark::NeedsRepaint);
    }
    if (auto *renderer = GetRenderProgress())
    {
      renderer->UpdateFromElement();
    }
    if (auto *cache = NodeDocument().ExistingAXObjectCache())
    {
      cache->ValueChanged(*this);
    }
  }

  void HTMLProgressElement::DidAddUserAgentShadowRoot(web::ShadowRoot &root) noexcept
  {
    krys_debug_assert(!_valueElement);

    auto &document = NodeDocument();
    auto inner = html::ProgressInnerElement::Create(document);
    (void)root.AppendChild(*inner);

    auto bar = html::ProgressBarElement::Create(document);
    auto valueElement = html::ProgressValueElement::Create(document);
    valueElement->SetInlineSizePercentage(HTMLProgressElement::IndeterminatePosition * 100);
    (void)bar->AppendChild(*valueElement);
    _valueElement = CreateWeakPtr(valueElement.get());

    (void)inner->AppendChild(*bar);
  }
}
