#include "Krystal.Web/HTML/Elements/HTMLAreaElement.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/DOM/Collections/DOMTokenList.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Nodes/Algorithms/ElementAlgorithms.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/HTML/Elements/Algorithms/HyperlinkAlgorithms.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLMapElement.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/Numbers.hpp"
#include "Krystal.Web/HTML/Mixins/HyperlinkElementUtils.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderImage.hpp"
#include <utility>

namespace krys::web
{
  HTMLAreaElement::HTMLAreaElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::Area)
  {
    _eventTargetFlags.Add(dom::EventTargetFlag::HasActivationBehavior);
  }

  HTMLAreaElement::~HTMLAreaElement() noexcept = default;

#pragma region HTMLAreaElement

  DOMString HTMLAreaElement::Alt() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"alt").value_or(u8"");
  }

  void HTMLAreaElement::Alt(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"alt", krys::move(value));
  }

  DOMString HTMLAreaElement::Coords() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"coords").value_or(u8"");
  }

  void HTMLAreaElement::Coords(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"coords", krys::move(value));
  }

  DOMString HTMLAreaElement::Shape() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"shape").value_or(u8"");
  }

  void HTMLAreaElement::Shape(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"shape", krys::move(value));
  }

  DOMString HTMLAreaElement::Download() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"download").value_or(u8"");
  }

  void HTMLAreaElement::Download(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"download", krys::move(value));
  }

  USVString HTMLAreaElement::Ping() const noexcept
  {
    return html::Reflect<USVString>(*this, u8"ping");
  }

  void HTMLAreaElement::Ping(USVString value) noexcept
  {
    return html::Reflect<USVString>(*this, u8"ping", krys::move(value));
  }

  DOMString HTMLAreaElement::Rel() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"rel").value_or(u8"");
  }

  void HTMLAreaElement::Rel(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"rel", krys::move(value));
  }

  DOMTokenList &HTMLAreaElement::RelList() noexcept
  {
    if (!_relList)
    {
      _relList = DOMTokenList::Create(*this, u8"rel",
                                      [](Document &, DOMStringView token)
                                      {
                                        return text::IsASCIICaselessEqual(token, u8"noreferrer")
                                               || text::IsASCIICaselessEqual(token, u8"noopener")
                                               || text::IsASCIICaselessEqual(token, u8"opener");
                                      });
    }

    return *_relList;
  }

  DOMString HTMLAreaElement::ReferrerPolicy() const noexcept
  {
    return html::ReflectEnumerated<"referrerpolicy">(*this);
  }

  void HTMLAreaElement::ReferrerPolicy(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"referrerpolicy", krys::move(value));
  }

#pragma endregion

#pragma region HTMLAreaElement (Obsolete methods)

  bool HTMLAreaElement::NoHref() const noexcept
  {
    return html::Reflect<bool>(*this, u8"nohref");
  }

  void HTMLAreaElement::NoHref(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"nohref", krys::move(value));
  }

#pragma endregion

#pragma region HyperlinkElementUtils Mixin

  USVString HTMLAreaElement::Origin() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Origin(*this);
  }

  USVString HTMLAreaElement::Protocol() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Protocol(*this);
  }

  void HTMLAreaElement::Protocol(DOMStringView value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Protocol(*this, value);
  }

  USVString HTMLAreaElement::Username() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Username(*this);
  }

  void HTMLAreaElement::Username(DOMStringView user) noexcept
  {
    html::mixins::HyperlinkElementUtils::Username(*this, user);
  }

  USVString HTMLAreaElement::Password() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Password(*this);
  }

  void HTMLAreaElement::Password(DOMStringView password) noexcept
  {
    html::mixins::HyperlinkElementUtils::Password(*this, password);
  }

  USVString HTMLAreaElement::Host() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Host(*this);
  }

  void HTMLAreaElement::Host(DOMStringView value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Host(*this, value);
  }

  USVString HTMLAreaElement::Hostname() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Hostname(*this);
  }

  void HTMLAreaElement::Hostname(DOMStringView host) noexcept
  {
    html::mixins::HyperlinkElementUtils::Hostname(*this, host);
  }

  USVString HTMLAreaElement::Port() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Port(*this);
  }

  void HTMLAreaElement::Port(DOMStringView value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Port(*this, value);
  }

  USVString HTMLAreaElement::Pathname() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Pathname(*this);
  }

  void HTMLAreaElement::Pathname(DOMStringView value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Pathname(*this, value);
  }

  USVString HTMLAreaElement::Search() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Search(*this);
  }

  void HTMLAreaElement::Search(DOMStringView value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Search(*this, value);
  }

  USVString HTMLAreaElement::Hash() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Hash(*this);
  }

  void HTMLAreaElement::Hash(DOMStringView value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Hash(*this, value);
  }

  DOMString HTMLAreaElement::HrefLang() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::HrefLang(*this);
  }

  void HTMLAreaElement::HrefLang(DOMString value) noexcept
  {
    html::mixins::HyperlinkElementUtils::HrefLang(*this, krys::move(value));
  }

  DOMString HTMLAreaElement::Type() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Type(*this);
  }

  void HTMLAreaElement::Type(DOMString value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Type(*this, krys::move(value));
  }

#pragma endregion

#pragma region HTMLHyperlinkElementUtils Mixin

  USVString HTMLAreaElement::Href() const noexcept
  {
    return html::ReflectUrl<USVString>(*this, u8"href");
  }

  void HTMLAreaElement::Href(USVString value) noexcept
  {
    html::ReflectUrl<USVString>(*this, u8"href", krys::move(value));
  }

  USVString HTMLAreaElement::ToString() const noexcept
  {
    return Href();
  }

  DOMString HTMLAreaElement::Target() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"target").value_or(u8"");
  }

  void HTMLAreaElement::Target(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"target", krys::move(value));
  }

#pragma endregion

  void HTMLAreaElement::InvalidateCachedRegion() noexcept
  {
    _lastSize = LayoutSize(-1, -1);
  }

  bool HTMLAreaElement::MapMouseEvent(LayoutPoint location, const LayoutSize &size,
                                      HitTestResult &result) noexcept
  {
    if (_lastSize != size)
    {
      _region = GetRegion(size);
      _lastSize = size;
    }

    if (!_region->Contains(location, WindRule::EvenOdd))
    {
      return false;
    }

    result.SetInnerNode(this);
    result.SetUrlElement(this);
    return true;
  }

  Path HTMLAreaElement::ComputePathForFocusRing(const LayoutSize &elementSize) const noexcept
  {
    return GetRegion(IsDefault() ? elementSize : _lastSize);
  }

  LayoutRect HTMLAreaElement::RectInDocument() const noexcept
  {
    auto image = ImageElement();
    if (!image)
    {
      return {};
    }
    const auto *placement = painting::PlacementOf(*image);
    if (!placement)
    {
      return ComputeRect(image->Renderer());
    }
    auto fragments = placement->FragmentsOf(*image);
    if (fragments.empty())
    {
      return {};
    }
    // The default area covers the whole image. Coordinates are in CSS pixels, so they're zoomed.
    const auto &placed = fragments.front();
    auto path = GetRegion(IsDefault() ? LayoutSize(placed.Rect.Size()) : _lastSize);
    if (auto zoom = placed.GeneratingBox().Style().UsedZoom(); zoom != 1.f)
    {
      AffineTransform zoomTransform;
      zoomTransform.Scale(zoom);
      path.Transform(zoomTransform);
    }
    auto rect = path.FastBoundingRect();
    rect.MoveBy(placed.Rect.Location());
    auto bounds = placement->ToView(placed, rect).BoundingBox();
    bounds.MoveBy(PointF(image->NodeDocument().View()->GetScrollPosition()));
    return EnclosingLayoutRect(bounds);
  }

  LayoutRect HTMLAreaElement::ComputeRect(const RenderObject *renderer) const noexcept
  {
    if (!renderer)
    {
      return {};
    }

    if (Is<RenderText>(*renderer))
    {
      krys_debug_assert(false);
      return {};
    }
    auto &element = Downcast<RenderElement>(*renderer);

    // The default area covers the whole image.
    LayoutSize size = _lastSize;
    if (IsDefault())
    {
      size = element.OutlineBoundsForRepaint(nullptr).Size();
    }

    // The shape's bounds in the image's coordinates (its coordinates are in CSS pixels, so they're zoomed),
    // mapped through the image's transforms.
    auto path = GetRegion(size);
    float zoomFactor = element.Style().UsedZoom();
    if (zoomFactor != 1.0f)
    {
      AffineTransform zoomTransform;
      zoomTransform.Scale(zoomFactor);
      path.Transform(zoomTransform);
    }
    return EnclosingLayoutRect(element.LocalToAbsoluteQuad(QuadF(path.FastBoundingRect())).BoundingBox());
  }

  // Obtaining the shape an area layers onto its image:
  // https://html.spec.whatwg.org/multipage/image-maps.html#image-map-processing-model
  Path HTMLAreaElement::GetRegion(const LayoutSize &size) const noexcept
  {
    // 1. Find the state that the element's shape attribute represents.
    // 2. Use the rules for parsing a list of floating-point numbers to parse the element's coords attribute,
    //    if it is present, and let the coords list be the result. If the attribute is absent, let the coords
    //    list be the empty list.
    // (Both are kept as the attributes change.)
    // 3. If the number of items in the coords list is less than the minimum number given for the area
    //    element's current state, as per the following table, then the shape is empty; return.
    // 4. Check for excess items in the coords list as per the entry in the following list corresponding to
    //    the shape attribute's state.
    // (Each shape checks its minimum, and reads only the coordinates it uses.)
    if (_coords.empty() && !IsDefault())
    {
      return Path();
    }

    // 8. Now, the shape represented by the element is the one described for the entry in the list below
    //    corresponding to the state of the shape attribute.
    Path path;
    switch (_shape)
    {
      case AreaShape::Poly:
        // (An odd number of coordinates drops the last.)
        if (_coords.size() >= 6)
        {
          auto numPoints = _coords.size() / 2;
          path.MoveTo(PointF(static_cast<float>(_coords[0]), static_cast<float>(_coords[1])));
          for (size_t i = 1; i < numPoints; ++i)
          {
            path.AddLineTo(
              PointF(static_cast<float>(_coords[i * 2]), static_cast<float>(_coords[i * 2 + 1])));
          }
          path.CloseSubpath();
        }
        break;
      case AreaShape::Circle:
        if (_coords.size() >= 3)
        {
          // 7. If the shape attribute represents the circle state, and the third number in the list is less
          //    than or equal to zero, then the shape is empty; return.
          auto radius = static_cast<float>(_coords[2]);
          if (radius > 0)
          {
            path.AddEllipseInRect(RectF(static_cast<float>(_coords[0]) - radius,
                                        static_cast<float>(_coords[1]) - radius, 2 * radius, 2 * radius));
          }
        }
        break;
      case AreaShape::Rect:
        if (_coords.size() >= 4)
        {
          auto x0 = static_cast<float>(_coords[0]);
          auto y0 = static_cast<float>(_coords[1]);
          auto x1 = static_cast<float>(_coords[2]);
          auto y1 = static_cast<float>(_coords[3]);

          // 5. If the shape attribute represents the rectangle state, and the first number in the list is
          //    numerically greater than the third number in the list, then swap those two numbers around.
          if (x0 > x1)
          {
            std::swap(x0, x1);
          }

          // 6. If the shape attribute represents the rectangle state, and the second number in the list is
          //    numerically greater than the fourth number in the list, then swap those two numbers around.
          if (y0 > y1)
          {
            std::swap(y0, y1);
          }
          path.AddRect(RectF(x0, y0, x1 - x0, y1 - y0));
        }
        break;
      case AreaShape::Default: path.AddRect(RectF(PointF(), SizeF(size))); break;
    }
    return path;
  }

  RefPtr<HTMLImageElement> HTMLAreaElement::ImageElement() const noexcept
  {
    if (auto *mapElement = DynamicDowncast<HTMLMapElement>(ParentNode()))
    {
      return mapElement->ImageElement();
    }
    return nullptr;
  }

  void HTMLAreaElement::SetFocus(bool value, html::FocusVisibility visibility) noexcept
  {
    if (Focused() == value)
    {
      return;
    }

    HTMLElement::SetFocus(value, visibility);

    auto imageElement = ImageElement();
    if (!imageElement)
    {
      return;
    }

    if (auto *renderer = DynamicDowncast<RenderImage>(imageElement->Renderer()))
    {
      renderer->AreaElementFocusChanged(*this);
    }
  }

  RefPtr<Element> HTMLAreaElement::FocusAppearanceUpdateTarget() noexcept
  {
    if (!html::FocusAlgorithms::IsFocusableArea(*this))
    {
      return nullptr;
    }
    return ImageElement();
  }

  void HTMLAreaElement::ActivationBehavior(Event &event) noexcept
  {
    html::HyperlinkAlgorithms::ActivationBehavior(*this, event);
  }

  void HTMLAreaElement::DefaultEventHandler(Event &event) noexcept
  {
    if (css::IsLink(*this))
    {
      if (Focused() && html::HyperlinkAlgorithms::IsEnterKeyKeydownEvent(event))
      {
        event.SetDefaultHandled();
        (void)DispatchSimulatedClick(&event);
        return;
      }

      if (event.Type() == event_names::AuxClick && MouseEvent::CanTriggerActivationBehavior(event))
      {
        html::HyperlinkAlgorithms::FollowTheHyperlink(*this, event);
        return;
      }
    }

    HTMLElement::DefaultEventHandler(event);
  }

  void HTMLAreaElement::OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                                           Maybe<DOMStringView> value,
                                           const DOMStringAtom &namespaceURI) noexcept
  {
    HTMLElement::OnAttributeChanged(localName, oldValue, value, namespaceURI);
    if (namespaceURI != null)
    {
      return;
    }

    // The token lists follow their attributes.
    if (localName == u8"rel" && _relList)
    {
      _relList->AssociatedAttributeValueChanged();
    }

    if (localName == u8"shape")
    {
      // The rectangle state is the missing and invalid value default, so rect and rectangle are left to it.
      auto shape = value.value_or({});
      if (text::IsASCIICaselessEqual(shape, u8"default"))
      {
        _shape = AreaShape::Default;
      }
      else if (text::IsASCIICaselessEqual(shape, u8"circle") || text::IsASCIICaselessEqual(shape, u8"circ"))
      {
        _shape = AreaShape::Circle;
      }
      else if (text::IsASCIICaselessEqual(shape, u8"poly") || text::IsASCIICaselessEqual(shape, u8"polygon"))
      {
        _shape = AreaShape::Poly;
      }
      else
      {
        _shape = AreaShape::Rect;
      }
      InvalidateCachedRegion();
    }
    else if (localName == u8"coords")
    {
      _coords = html::Numbers::ParseListOfFloatingPointNumbers(value.value_or({}));
      InvalidateCachedRegion();
    }
  }
}
