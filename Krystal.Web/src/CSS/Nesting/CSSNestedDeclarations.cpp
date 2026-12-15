#include "Krystal.Web/CSS/Nesting/CSSNestedDeclarations.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleProperties.hpp"
#include "Krystal.Web/CSS/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleProperties.hpp"

namespace krys::web
{
  CSSNestedDeclarations::CSSNestedDeclarations(css::NestedDeclarationsRule &rule,
                                               CSSStyleSheet *parent) noexcept
      : CSSRule(parent), _rule(ShareRef(rule))
  {
  }

  CSSNestedDeclarations::~CSSNestedDeclarations() noexcept = default;

  Ref<CSSNestedDeclarations> CSSNestedDeclarations::Create(css::NestedDeclarationsRule &rule,
                                                           CSSStyleSheet *parent) noexcept
  {
    return AdoptRef(*new CSSNestedDeclarations(rule, parent));
  }

  CSSStyleProperties &CSSNestedDeclarations::Style() noexcept
  {
    if (!_style)
    {
      _style = StyleRuleCSSStyleProperties::Create(_rule->MutableProperties(), *this);
    }
    return *_style;
  }

  CSSOMString CSSNestedDeclarations::CssText() const noexcept
  {
    return _rule->Properties().AsText();
  }

  void CSSNestedDeclarations::Reattach(css::Rule &rule) noexcept
  {
    _rule = ShareRef(Downcast<css::NestedDeclarationsRule>(rule));
    if (_style)
    {
      _style->Reattach(_rule->MutableProperties());
    }
  }
}
