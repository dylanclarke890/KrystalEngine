#include "Krystal.Web/Css/Content/Computed/ContentQueries.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool HasUsedContentNone(const RenderStyle &style) noexcept
  {
    if (style.Content().IsNone())
    {
      return true;
    }
    auto pseudoElement = style.GetPseudoElementType();
    return style.Content().IsNormal()
           && (pseudoElement == PseudoElementType::Before || pseudoElement == PseudoElementType::After);
  }

  CSSOMString AltFromContent(const RenderStyle &style) noexcept
  {
    if (const auto *data = style.Content().TryData())
    {
      return data->AltText.value_or(CSSOMString {});
    }
    return {};
  }
}
