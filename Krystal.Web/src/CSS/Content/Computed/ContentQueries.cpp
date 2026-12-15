#include "Krystal.Web/CSS/Content/Computed/ContentQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"

namespace krys::web::css::computed
{
  bool HasUsedContentNone(const ComputedStyle &style) noexcept
  {
    if (style.Content().IsNone())
    {
      return true;
    }
    auto pseudoElement = style.GetPseudoElementType();
    return style.Content().IsNormal()
           && (pseudoElement == PseudoElementType::Before || pseudoElement == PseudoElementType::After);
  }

  CSSOMString AltFromContent(const ComputedStyle &style) noexcept
  {
    if (const auto *data = style.Content().TryData())
    {
      return data->AltText.value_or(CSSOMString {});
    }
    return {};
  }
}
