#include "Krystal.Web/CSS/Ruby/Computed/RubyQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"

namespace krys::web::css::computed
{
  bool IsInterCharacterRubyText(const ComputedStyle &style, const Element *element) noexcept
  {
    if (style.RubyPosition() != RubyPosition::InterCharacter)
    {
      return false;
    }
    const auto *htmlElement = DynamicDowncast<HTMLElement>(element);
    return htmlElement && htmlElement->TagQualifiedName().TagName() == TagName::rt;
  }
}
