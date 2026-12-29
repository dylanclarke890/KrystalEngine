#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Resolution/StyleDifference.hpp"
#include "Krystal.Web/CSS/Resolution/StyleUpdate.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Used/TransformStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Animation/SMILElement.hpp"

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

    /// @brief What a box styled @p after in place of @p before asks of layout, if anything.
    KRYS_NODISCARD Maybe<dom::LayoutMark> LayoutMarkFor(const ComputedStyle &before,
                                                        const ComputedStyle &after) noexcept
    {
      if (MayChangeBoxes(before, after))
      {
        return dom::LayoutMark::NeedsBoxes;
      }
      auto difference = GetDifference(before, after);
      const auto changesTransform = before.Transform().IsNone() != after.Transform().IsNone();
      const auto changesOutside =
        before.BoxShadow() != after.BoxShadow() || before.OutlineWidth() != after.OutlineWidth()
        || before.OutlineStyle() != after.OutlineStyle() || before.OutlineOffset() != after.OutlineOffset();
      if (difference >= StyleDifferenceResult::LayoutOutOfFlowMovementOnly
          && (changesTransform || changesOutside || before.Opacity().IsOpaque() != after.Opacity().IsOpaque()
              || before.UsedZIndex().IsAuto() != after.UsedZIndex().IsAuto()))
      {
        // Only the render tree lays out what starts or stops being a stacking context, or having a transform,
        // which the boxes know whether they hold anything that's placed by it; or what's painted further out
        // of its box.
        auto asStacked = ComputedStyle::Clone(after);
        asStacked.SetOpacity(before.Opacity());
        asStacked.SetUsedZIndex(before.UsedZIndex());
        if (changesOutside)
        {
          asStacked.SetBoxShadow(before.BoxShadow());
          asStacked.SetOutlineWidth(before.OutlineWidth());
          asStacked.SetOutlineStyle(before.OutlineStyle());
          asStacked.SetOutlineOffset(before.OutlineOffset());
        }
        if (changesTransform)
        {
          asStacked.SetTransform(before.Transform());
        }
        difference = GetDifference(before, asStacked);
      }
      // FIXME: How far what it's in scrolls should depend on where it's transformed to, which layout doesn't
      // take in yet.
      if (difference >= StyleDifferenceResult::LayoutOutOfFlowMovementOnly
          || used::Preserves3D(before) != used::Preserves3D(after))
      {
        return dom::LayoutMark::NeedsLayout;
      }
      // What doesn't show, such as the cursor, is still asked of the boxes.
      return before == after ? Maybe<dom::LayoutMark> {} : dom::LayoutMark::NeedsRepaint;
    }

    /// @brief Marks @p element with what its new style, and those of its pseudo-elements that generate boxes
    /// or style some, ask of layout.
    void MarkElement(Element &element, const ElementStyleUpdate &update) noexcept
    {
      if (Is<svg::SMILElement>(element))
      {
        // It's never rendered, though it's restyled with what it animates.
        return;
      }
      const auto *renderer = element.Renderer();
      if (!renderer || !update.Style || update.Changes.contains(StyleChange::Renderer))
      {
        element.MarkForLayout(dom::LayoutMark::NeedsBoxes);
        return;
      }
      if (auto mark = LayoutMarkFor(renderer->Style(), *update.Style))
      {
        element.MarkForLayout(*mark);
      }
      using enum PseudoElementType;
      for (auto type : {FirstLine, FirstLetter, Marker, Before, After, Backdrop, Checkmark, PickerIcon})
      {
        const auto *before = renderer->Style().GetCachedPseudoStyle(PseudoElementIdentifier {type});
        const auto *after = update.Style->GetCachedPseudoStyle(PseudoElementIdentifier {type});
        if (!before && !after)
        {
          continue;
        }
        if (auto mark = before && after ? LayoutMarkFor(*before, *after) : dom::LayoutMark::NeedsBoxes)
        {
          element.MarkForLayout(*mark);
        }
      }
    }
  }

  void StyleUpdate::MarkForLayout() const noexcept
  {
    for (const auto &[element, update] : _elements)
    {
      MarkElement(const_cast<Element &>(*element), update);
    }
    for (const auto &[text, update] : _texts)
    {
      const_cast<Text &>(*text).MarkForLayout(dom::LayoutMark::NeedsBoxes);
    }
  }
}
