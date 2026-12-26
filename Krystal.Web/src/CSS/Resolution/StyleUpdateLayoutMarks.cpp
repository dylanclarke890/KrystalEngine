#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Resolution/StyleDifference.hpp"
#include "Krystal.Web/CSS/Resolution/StyleUpdate.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

#include <algorithm>
#include <array>

namespace krys::web::css
{
  namespace
  {
    /// @brief Whether a box styled @p after in place of @p before may have other boxes around, beside or in
    /// it, or other text.
    KRYS_NODISCARD bool MayChangeBoxes(const ComputedStyle &before, const ComputedStyle &after) noexcept
    {
      return before.Display() != after.Display() || before.Position() != after.Position()
             || before.Floating() != after.Floating() || before.TextTransform() != after.TextTransform()
             || before.ListStyleType() != after.ListStyleType()
             || before.ListStylePosition() != after.ListStylePosition()
             || before.ListStyleImage() != after.ListStyleImage() || before.Content() != after.Content()
             || before.Quotes() != after.Quotes() || before.CounterReset() != after.CounterReset()
             || before.CounterIncrement() != after.CounterIncrement()
             || before.CounterSet() != after.CounterSet() || before.ColumnSpan() != after.ColumnSpan()
             || before.GetWritingMode() != after.GetWritingMode()
             || before.WhiteSpaceCollapse() != after.WhiteSpaceCollapse();
    }

    /// @brief Whether a pseudo-element that generates boxes, or styles some, is styled differently by @p
    /// after than by @p before, its element's styles.
    KRYS_NODISCARD bool ChangesPseudoElements(const ComputedStyle &before,
                                              const ComputedStyle &after) noexcept
    {
      using enum PseudoElementType;
      return std::ranges::any_of(
        std::array {FirstLine, FirstLetter, Marker, Before, After, Backdrop, Checkmark, PickerIcon},
        [&](PseudoElementType type)
        {
          const auto *old = before.GetCachedPseudoStyle(PseudoElementIdentifier {type});
          const auto *now = after.GetCachedPseudoStyle(PseudoElementIdentifier {type});
          return old != now && (!old || !now || !(*old == *now));
        });
    }

    KRYS_NODISCARD Maybe<dom::LayoutMark> LayoutMarkFor(const Element &element,
                                                        const ElementStyleUpdate &update) noexcept
    {
      const auto *renderer = element.Renderer();
      if (!renderer || !update.Style || update.Changes.contains(StyleChange::Renderer)
          || MayChangeBoxes(renderer->Style(), *update.Style)
          || ChangesPseudoElements(renderer->Style(), *update.Style))
      {
        return dom::LayoutMark::NeedsBoxes;
      }
      auto difference = GetDifference(renderer->Style(), *update.Style);
      if (difference >= StyleDifferenceResult::LayoutOutOfFlowMovementOnly)
      {
        return dom::LayoutMark::NeedsLayout;
      }
      // What doesn't show, such as the cursor, is still asked of the boxes.
      return renderer->Style() == *update.Style ? Maybe<dom::LayoutMark> {} : dom::LayoutMark::NeedsRepaint;
    }
  }

  void StyleUpdate::MarkForLayout() const noexcept
  {
    for (const auto &[element, update] : _elements)
    {
      if (auto mark = LayoutMarkFor(*element, update))
      {
        const_cast<Element &>(*element).MarkForLayout(*mark);
      }
    }
    for (const auto &[text, update] : _texts)
    {
      const_cast<Text &>(*text).MarkForLayout(dom::LayoutMark::NeedsBoxes);
    }
  }
}
