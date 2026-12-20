#include "Krystal.Web/SVG/ElementRareData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/CSS/Resolution/ResolvedStyle.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/ResourceElementClient.hpp"
#include "Krystal.Web/SVG/SVGTests.hpp"

namespace krys::web::svg
{
  ElementRareData::ElementRareData() noexcept = default;

  ElementRareData::~ElementRareData() noexcept = default;

  css::MutableStyleProperties &ElementRareData::EnsureAnimatedSMILStyleProperties() noexcept
  {
    if (!_animatedSMILStyleProperties)
    {
      _animatedSMILStyleProperties = css::MutableStyleProperties::Create(css::ParserMode::SVGAttribute);
    }
    return *_animatedSMILStyleProperties;
  }

  const css::ComputedStyle *
    ElementRareData::OverrideComputedStyle(SVGElement &element,
                                           const css::ComputedStyle *parentStyle) noexcept
  {
    if (!_useOverrideComputedStyle)
    {
      return nullptr;
    }
    if (!_overrideComputedStyle || _overrideComputedStyleIsStale)
    {
      _overrideComputedStyle =
        element.StyleResolver()
          .StyleForElement(element, {parentStyle}, RuleMatchingBehavior::MatchAllRulesExcludingSMIL)
          .Style;
      _overrideComputedStyleIsStale = false;
    }
    return _overrideComputedStyle.get();
  }

  ConditionalProcessingAttributes &
    ElementRareData::EnsureConditionalProcessingAttributes(SVGElement &element) noexcept
  {
    if (!_conditionalProcessingAttributes)
    {
      _conditionalProcessingAttributes = CreateUnique<ConditionalProcessingAttributes>(element);
    }
    return *_conditionalProcessingAttributes;
  }
}
