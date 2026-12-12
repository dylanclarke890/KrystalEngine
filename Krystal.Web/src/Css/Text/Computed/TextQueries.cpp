#include "Krystal.Web/Css/Text/Computed/TextQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool IsCollapsibleWhiteSpace(const RenderStyle &style, char16_t character) noexcept
  {
    switch (character)
    {
      case u' ':
      case u'\t': return CollapsesWhiteSpace(style.WhiteSpaceCollapse());
      case u'\n': return !PreservesNewlines(style.WhiteSpaceCollapse());
      default:    return false;
    }
  }

  bool BreakOnlyAfterWhiteSpace(const RenderStyle &style) noexcept
  {
    auto collapse = style.WhiteSpaceCollapse();
    return collapse == WhiteSpaceCollapse::Preserve || collapse == WhiteSpaceCollapse::PreserveBreaks
           || collapse == WhiteSpaceCollapse::BreakSpaces
           || style.LineBreak() == LineBreak::InternalAfterWhiteSpace;
  }

  bool BreakWords(const RenderStyle &style) noexcept
  {
    return style.WordBreak() == WordBreak::BreakWord || style.OverflowWrap() == OverflowWrap::BreakWord
           || style.OverflowWrap() == OverflowWrap::Anywhere;
  }
}
