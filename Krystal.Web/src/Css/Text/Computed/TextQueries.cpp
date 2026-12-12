#include "Krystal.Web/Css/Text/Computed/TextQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool IsCollapsibleWhiteSpace(const ComputedStyle &style, char16_t character) noexcept
  {
    switch (character)
    {
      case u' ':
      case u'\t': return CollapsesWhiteSpace(style.WhiteSpaceCollapse());
      case u'\n': return !PreservesNewlines(style.WhiteSpaceCollapse());
      default:    return false;
    }
  }

  bool BreakOnlyAfterWhiteSpace(const ComputedStyle &style) noexcept
  {
    auto collapse = style.WhiteSpaceCollapse();
    return collapse == WhiteSpaceCollapse::Preserve || collapse == WhiteSpaceCollapse::PreserveBreaks
           || collapse == WhiteSpaceCollapse::BreakSpaces
           || style.LineBreak() == LineBreak::InternalAfterWhiteSpace;
  }

  bool BreakWords(const ComputedStyle &style) noexcept
  {
    return style.WordBreak() == WordBreak::BreakWord || style.OverflowWrap() == OverflowWrap::BreakWord
           || style.OverflowWrap() == OverflowWrap::Anywhere;
  }
}
