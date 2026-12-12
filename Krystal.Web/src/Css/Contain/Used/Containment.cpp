#include "Krystal.Web/Css/Contain/Used/Containment.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Contain/Used/Contain.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"

namespace krys::web::css::used
{
  namespace
  {
    // `content-visibility: hidden` and `auto` turn on layout, style and paint containment.
    KRYS_NODISCARD bool ContentVisibilityContains(const ComputedStyle &style) noexcept
    {
      return style.ContentVisibility() != computed::ContentVisibility::Visible;
    }

    // Containment has no effect on a box that isn't principal (`display: none` or `contents`), on an internal
    // ruby box, or on a non-atomic inline box.
    KRYS_NODISCARD bool CanBeContained(const ComputedStyle &style, const Element &element) noexcept
    {
      auto display = style.Display();
      if (display == computed::Display::None || display == computed::Display::Contents
          || computed::IsRubyContainerOrInternalRubyBox(display))
      {
        return false;
      }
      return display != computed::Display::Inline || element.IsReplaced(&style);
    }

    // Size containment has no effect on tables or internal table boxes either.
    KRYS_NODISCARD bool CanBeSizeContained(const ComputedStyle &style, const Element &element) noexcept
    {
      auto display = style.Display();
      return CanBeContained(style, element) && display != computed::Display::Table
             && display != computed::Display::InlineTable && !computed::IsInternalTableBox(display);
    }

    // Layout and paint containment have no effect on internal table boxes other than cells.
    KRYS_NODISCARD bool CanBeLayoutOrPaintContained(const ComputedStyle &style,
                                                    const Element &element) noexcept
    {
      auto display = style.Display();
      return CanBeContained(style, element)
             && (!computed::IsInternalTableBox(display) || display == computed::Display::TableCell);
    }
  }

  bool ShouldApplyLayoutContainment(const ComputedStyle &style, const Element &element) noexcept
  {
    return (Contain(style).contains(computed::ContainValue::Layout) || ContentVisibilityContains(style))
           && CanBeLayoutOrPaintContained(style, element);
  }

  bool ShouldApplySizeContainment(const ComputedStyle &style, const Element &element) noexcept
  {
    // `content-visibility: auto` turns on size containment only while the element isn't relevant to the user.
    auto contentVisibility = style.ContentVisibility();
    auto contains =
      Contain(style).contains(computed::ContainValue::Size)
      || contentVisibility == computed::ContentVisibility::Hidden
      || (contentVisibility == computed::ContentVisibility::Auto && !element.IsRelevantToUser());
    return contains && CanBeSizeContained(style, element);
  }

  bool ShouldApplyInlineSizeContainment(const ComputedStyle &style, const Element &element) noexcept
  {
    return Contain(style).contains(computed::ContainValue::InlineSize) && CanBeSizeContained(style, element);
  }

  bool ShouldApplyStyleContainment(const ComputedStyle &style, const Element &) noexcept
  {
    return Contain(style).contains(computed::ContainValue::Style) || ContentVisibilityContains(style);
  }

  bool ShouldApplyPaintContainment(const ComputedStyle &style, const Element &element) noexcept
  {
    return (Contain(style).contains(computed::ContainValue::Paint) || ContentVisibilityContains(style))
           && CanBeLayoutOrPaintContained(style, element);
  }

  bool IsSkippedContentRoot(const ComputedStyle &style, const Element &element) noexcept
  {
    if (!ShouldApplySizeContainment(style, element))
    {
      return false;
    }
    switch (style.ContentVisibility())
    {
      case computed::ContentVisibility::Visible: return false;
      case computed::ContentVisibility::Hidden:  return true;
      case computed::ContentVisibility::Auto:    return !element.IsRelevantToUser();
    }
    krys_unreachable();
  }
}
