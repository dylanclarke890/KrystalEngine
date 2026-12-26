#include "Krystal.Web/HTML/Elements/Algorithms/HyperlinkAlgorithms.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAnchorElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "Krystal.Web/Input/UIEvents/KeyboardEvent.hpp"
#include "Krystal.Web/Loader/FrameLoader.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderImage.hpp"
#include <cmath>
#include <format>

namespace krys::web::html
{
  namespace
  {
    /// @brief Where @p event clicked in @p image, in CSS pixels from its top left corner.
    KRYS_NODISCARD Maybe<PointF> ServerMapClickPosition(const HTMLImageElement &image,
                                                        const Event &event) noexcept
    {
      auto *mouseEvent = DynamicDowncast<MouseEvent>(event);
      if (!mouseEvent || !IsRenderedAsImage(image))
      {
        return null;
      }

      auto point = PointF(static_cast<float>(mouseEvent->PageX()), static_cast<float>(mouseEvent->PageY()));
      if (painting::PlacementOf(image))
      {
        return PointInRenderedBox(image, point);
      }
      // FIXME: This should probably pass UseTransforms in the EnumSet<MapCoordinatesMode>.
      return image.Renderer()->AbsoluteToLocal(point);
    }

    /// @brief The target @p target, unless it has dangling markup (a newline and a `<`), which makes it
    /// `_blank`.
    /// @see https://html.spec.whatwg.org/#get-an-element's-target
    KRYS_NODISCARD DOMStringAtom MakeTargetBlankIfHasDanglingMarkup(DOMStringAtom target) noexcept
    {
      auto view = target.View();
      if ((view.contains(u8'\n') || view.contains(u8'\r') || view.contains(u8'\t')) && view.contains(u8'<'))
      {
        return u8"_blank";
      }
      return target;
    }
  }

  net::Url HyperlinkAlgorithms::Href(const HTMLElement &element) noexcept
  {
    auto href = element.GetAttribute(u8"href");
    if (!href)
    {
      return {};
    }
    return element.NodeDocument().CompleteUrl(*href);
  }

  void HyperlinkAlgorithms::SetHref(HTMLElement &element, const net::Url &url) noexcept
  {
    (void)element.SetAttribute(u8"href", url.String());
  }

  DOMStringAtom HyperlinkAlgorithms::EffectiveTarget(const HTMLElement &element) noexcept
  {
    // 1. If target is null:
    // 1a. If element has a target attribute, then set target to that attribute's value.
    // 1b. Otherwise, if element's node document contains a base element with a target attribute, set target
    //     to the value of the target attribute of the first such base element.
    auto target = element.GetAttribute(u8"target");
    auto effectiveTarget =
      target ? DOMStringAtom(*target) : DOMStringAtom(element.NodeDocument().BaseTarget());

    // 2. If target is not null, and contains an ASCII tab or newline and a U+003C (<), then set target to
    //    "_blank".
    // 3. Return target.
    return MakeTargetBlankIfHasDanglingMarkup(effectiveTarget);
  }

  bool HyperlinkAlgorithms::IsEnterKeyKeydownEvent(const Event &event) noexcept
  {
    if (event.Type() != event_names::KeyDown)
    {
      return false;
    }
    auto *keyboardEvent = DynamicDowncast<KeyboardEvent>(event);
    return keyboardEvent && keyboardEvent->Key() == u8"Enter";
  }

  bool HyperlinkAlgorithms::HasRel(const Element &element, DOMStringView relation) noexcept
  {
    auto rel = element.GetAttribute(u8"rel");
    if (!rel)
    {
      return false;
    }
    DOMStringView remaining = *rel;
    while (!remaining.empty())
    {
      auto start = std::ranges::find_if_not(remaining, [](char8_t c) { return text::IsASCIIWhitespace(c); });
      remaining = remaining.substr(static_cast<size_t>(start - remaining.begin()));
      auto end = std::ranges::find_if(remaining, [](char8_t c) { return text::IsASCIIWhitespace(c); });
      auto token = remaining.substr(0, static_cast<size_t>(end - remaining.begin()));
      if (!token.empty() && text::IsASCIICaselessEqual(token, relation))
      {
        return true;
      }
      remaining = remaining.substr(token.size());
    }
    return false;
  }

  void HyperlinkAlgorithms::ActivationBehavior(HTMLElement &element, Event &event) noexcept
  {
    // 1. If element has no href attribute, then return.
    if (!element.HasAttribute(u8"href"))
    {
      return;
    }

    // 2. Let hyperlinkSuffix be null.
    Maybe<utf8_string> hyperlinkSuffix;

    // 3. If element is an a element, and event's target is an img with an ismap attribute specified:
    auto *targetNode = DynamicDowncast<Node>(event.Target().get());
    auto *image = targetNode ? DynamicDowncast<HTMLImageElement>(*targetNode) : nullptr;
    if (Is<HTMLAnchorElement>(element) && image && image->HasAttribute(u8"ismap"))
    {
      // 3a. Let x and y be 0.
      long x = 0;
      long y = 0;

      // 3b. If event's isTrusted attribute is initialized to true, then set x to the distance in CSS pixels
      //     from the left edge of the image to the location of the click, and set y to the distance in CSS
      //     pixels from the top edge of the image to the location of the click.
      if (event.IsTrusted())
      {
        if (auto position = ServerMapClickPosition(*image, event))
        {
          x = std::lround(position->X());
          y = std::lround(position->Y());
        }
      }

      // 3c. If x is negative, set x to 0.
      // 3d. If y is negative, set y to 0.
      x = std::max(x, 0l);
      y = std::max(y, 0l);

      // 3e. Set hyperlinkSuffix to the concatenation of U+003F (?), the value of x expressed as a base-ten
      //     integer using ASCII digits, U+002C (,), and the value of y expressed as a base-ten integer using
      //     ASCII digits.
      auto suffix = std::format("?{},{}", x, y);
      hyperlinkSuffix = utf8_string(suffix.begin(), suffix.end());
    }

    // 4. Let userInvolvement be event's user navigation involvement.
    // (The event goes to the loader, which tells the host about it.)
    // 5. If the user has expressed a preference to download the hyperlink, then set userInvolvement to
    //    "browser UI".
    // (There's no browser user interface to express one.)
    // 6. If element has a download attribute, or if the user has expressed a preference to download the
    //    hyperlink, then download the hyperlink created by element with hyperlinkSuffix set to
    //    hyperlinkSuffix and userInvolvement set to userInvolvement.
    // 7. Otherwise, follow the hyperlink created by element with hyperlinkSuffix set to hyperlinkSuffix and
    //    userInvolvement set to userInvolvement.
    // (Both follow it: the loader gives a download to the host.)
    FollowTheHyperlink(element, event, hyperlinkSuffix);
  }

  void HyperlinkAlgorithms::FollowTheHyperlink(HTMLElement &subject, Event &event,
                                               const Maybe<utf8_string> &hyperlinkSuffix) noexcept
  {
    event.SetDefaultHandled();

    // 1. If subject cannot navigate, then return.
    Ref<Document> document = ShareRef(subject.NodeDocument());
    RefPtr<Frame> frame = ShareRefPtr(document->Frame());
    if (!frame || (!Is<HTMLAnchorElement>(subject) && !subject.IsConnected()))
    {
      return;
    }

    // 2. Let targetAttributeValue be the empty string.
    // 3. If subject is an a or area element, then set targetAttributeValue to the result of getting an
    //    element's target given subject.
    auto targetAttributeValue = EffectiveTarget(subject);

    // 4. Let urlRecord be the result of encoding-parsing a URL given subject's href attribute value, relative
    //    to subject's node document.
    auto href = subject.GetAttribute(u8"href").value_or(DOMString());
    auto urlRecord = document->CompleteUrl(infra::StringAlgorithms::StripLeadingAndTrailingWhitespace(href));

    // 5. If urlRecord is failure, then return.
    if (!urlRecord.IsValid())
    {
      return;
    }

    // 6. (Skipped: there are no openers, as the host opens new windows.)

    // 7. Let targetNavigable be the first return value of applying the rules for choosing a navigable given
    //    targetAttributeValue, subject's node navigable, and noopener.
    // 8. If targetNavigable is null, then return.
    // (The loader chooses it, or has the host open a window.)

    // 9. Let urlString be the result of applying the URL serializer to urlRecord.
    // 10. If hyperlinkSuffix is non-null, then append it to urlString.
    if (hyperlinkSuffix)
    {
      utf8_string urlString(urlRecord.String());
      urlString += *hyperlinkSuffix;
      urlRecord = document->CompleteUrl(urlString);
    }

    // 11. Navigate targetNavigable to urlString using subject's node document, with referrerPolicy set to
    //     subject's hyperlink referrer policy, userInvolvement set to userInvolvement, and sourceElement set
    //     to subject.
    auto downloadAttribute = subject.GetAttribute(u8"download");
    auto download = downloadAttribute ? DOMStringAtom(*downloadAttribute) : null;
    frame->Loader().ChangeLocation(urlRecord, targetAttributeValue, &event, HyperlinkReferrerPolicy(subject),
                                   download, &subject);
  }

  ReferrerPolicy HyperlinkAlgorithms::HyperlinkReferrerPolicy(const Element &subject) noexcept
  {
    // 1. If subject's link types includes the noreferrer keyword, then return "no-referrer".
    if (HasRel(subject, u8"noreferrer"))
    {
      return ReferrerPolicy::NoReferrer;
    }

    // 2. Return the current state of subject's referrerpolicy content attribute.
    return ReferrerPolicy::EmptyString;
  }
}
