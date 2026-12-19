#include "Krystal.Web/CSS/Resolution/Rules/RuleEntry.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Selectors/Selector.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorList.hpp"
#include "Krystal.Web/CSS/Selectors/UserAgentParts.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"

namespace krys::web::css
{
  static_assert(sizeof(RuleEntry) == 32);

  namespace
  {
    /// @brief Whether @p selector is a pseudo-class whose bucket an element is looked up in only when it
    /// matches. `:visited` shares the link bucket but needs the selector checker.
    KRYS_NODISCARD bool IsPseudoClassItsBucketProves(const Selector &selector) noexcept
    {
      if (selector.Match() != SelectorMatch::PseudoClass)
      {
        return false;
      }
      switch (selector.PseudoClass())
      {
        case SelectorPseudoClass::Link:
        case SelectorPseudoClass::AnyLink:
        case SelectorPseudoClass::Focus:   return true;
        default:                           return false;
      }
    }

    KRYS_NODISCARD BucketMatch BucketMatchFor(const Selector &rightmost) noexcept
    {
      if (rightmost.PrecedingComplexSelectorComponent())
      {
        return BucketMatch::None;
      }
      switch (rightmost.Match())
      {
        case SelectorMatch::Id:    return BucketMatch::Id;
        case SelectorMatch::Class: return BucketMatch::Class;
        case SelectorMatch::Type:
        {
          // Type buckets are keyed by local name, so the namespace must be one any HTML element is in.
          const auto &name = rightmost.TagQualifiedName();
          if (name.NamespaceURI() != dom::StarAtom() && name.NamespaceURI().View() != infra::namespaces::HTML)
          {
            return BucketMatch::None;
          }
          return name == dom::AnyQualifiedName() ? BucketMatch::Universal : BucketMatch::Type;
        }
        default: return IsPseudoClassItsBucketProves(rightmost) ? BucketMatch::Class : BucketMatch::None;
      }
    }

    /// @brief The allow-list of the first pseudo-element along @p rightmost's complex selector that has one.
    /// Selector arguments are left out, as a pseudo-element inside `:is()` matches nothing.
    KRYS_NODISCARD PropertyAllowlist PropertyAllowlistFor(const Selector &rightmost) noexcept
    {
      for (const auto *component = &rightmost; component;
           component = component->PrecedingComplexSelectorComponent())
      {
        if (component->Match() != SelectorMatch::PseudoElement)
        {
          continue;
        }
        switch (component->PseudoElement())
        {
          case SelectorPseudoElement::Marker:
            return PropertyAllowlistForPseudoElement(PseudoElementType::Marker);
          case SelectorPseudoElement::Cue: return PropertyAllowlist::CueSelector;
          case SelectorPseudoElement::UserAgentPart:
            if (component->Value() == user_agent_parts::Cue())
            {
              return PropertyAllowlist::Cue;
            }
            break;
          default: break;
        }
        // FIXME: The allow-list for '::-internal-cue-background', once there are WebVTT cues.
      }
      return PropertyAllowlist::None;
    }
  }

  uint32 SpecificityOf(BucketMatch match) noexcept
  {
    switch (match)
    {
      case BucketMatch::None:
      case BucketMatch::Universal: return 0;
      case BucketMatch::Id:        return ToUnderlying(SelectorSpecificityIncrement::ClassA);
      case BucketMatch::Class:     return ToUnderlying(SelectorSpecificityIncrement::ClassB);
      case BucketMatch::Type:      return ToUnderlying(SelectorSpecificityIncrement::ClassC);
    }
    return 0;
  }

  RuleEntry::RuleEntry(const css::StyleRule &styleRule, uint32 selectorIndex, uint32 selectorListIndex,
                       uint32 position, RuleContextId contextId, EnumSet<UsedRuleType> usedRuleTypes) noexcept
      : _styleRule(ShareRefPtr(&styleRule)), _position(position),
        _selectorIndex(static_cast<uint16>(selectorIndex)),
        _selectorListIndex(static_cast<uint16>(selectorListIndex)), _contextId(contextId),
        _isStartingStyle(usedRuleTypes.contains(UsedRuleType::StartingStyle)), _isEnabled(true)
  {
    krys_debug_assert(selectorIndex < MaximumSelectorComponentCount);
    krys_debug_assert(selectorListIndex <= 0xFFFF);
    krys_assert(contextId <= MaximumContextId);

    const auto &rightmost = *Selector();
    _ancestorHashes = SelectorFilter::CollectHashes(rightmost);
    _bucketMatch = ToUnderlying(BucketMatchFor(rightmost));
    _propertyAllowlist = ToUnderlying(PropertyAllowlistFor(rightmost));
    _canMatchPseudoElement = ComplexSelectorCanMatchPseudoElement(rightmost);
  }

  const Selector *RuleEntry::Selector() const noexcept
  {
    return _styleRule->GetSelectorList().SelectorComponentAt(_selectorIndex);
  }
}
