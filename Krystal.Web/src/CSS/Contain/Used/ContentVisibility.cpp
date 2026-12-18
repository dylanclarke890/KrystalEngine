#include "Krystal.Web/CSS/Contain/Used/ContentVisibility.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"

namespace krys::web::css::used
{
  computed::ContentVisibility ContentVisibility(const ComputedStyle &style, const ComputedStyle &parentStyle,
                                                const Element *element) noexcept
  {
    bool isSkippedByParent = parentStyle.ContentVisibility() == computed::ContentVisibility::Hidden;
    return !isSkippedByParent && element && IsSkippedContentRoot(style, *element)
             ? style.ContentVisibility()
             : style.UsedContentVisibility();
  }
}
