#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Resolution/StyleDifference.hpp"
#include "Krystal.Web/CSS/Resolution/StyleUpdate.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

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

    KRYS_NODISCARD Maybe<dom::LayoutMark> LayoutMarkFor(const Element &element,
                                                        const ElementStyleUpdate &update) noexcept
    {
      const auto *renderer = element.Renderer();
      if (!renderer || !update.Style || update.Changes.contains(StyleChange::Renderer)
          || MayChangeBoxes(renderer->Style(), *update.Style))
      {
        return dom::LayoutMark::NeedsBoxes;
      }
      auto difference = GetDifference(renderer->Style(), *update.Style);
      if (difference >= StyleDifferenceResult::LayoutOutOfFlowMovementOnly)
      {
        return dom::LayoutMark::NeedsLayout;
      }
      return difference == StyleDifferenceResult::Equal && difference.ContextSensitiveProperties.empty()
               ? Maybe<dom::LayoutMark> {}
               : dom::LayoutMark::NeedsRepaint;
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
