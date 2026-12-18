#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::css
{
  class ComputedStyle;

  /// @brief What surrounds a style that some of its values depend on, besides its declarations.
  struct AdjustComputedStyleContext
  {
    const ComputedStyle &ParentStyle;
    /// @brief The style of the parent box, if it isn't the parent's: a parent with `display: contents` has
    /// none.
    const ComputedStyle *ParentBoxStyle {nullptr};
    /// @brief The element, or null for a pseudo-element.
    const web::Element *Element {nullptr};
  };

  /// @brief Gives @p style, as its declarations left it, the computed values that depend on its other values
  /// or on @p context, and its used values.
  void AdjustComputedStyle(ComputedStyle &style, const AdjustComputedStyleContext &context) noexcept;

  /// @brief `AdjustComputedStyle` for a style that animations have changed. It keeps its `overlay`, which a
  /// transition holds at `auto` while the element leaves the top layer.
  /// @param isStackingContext Whether an animation makes the element a stacking context.
  void AdjustAnimatedComputedStyle(ComputedStyle &style, const AdjustComputedStyleContext &context,
                                   bool isStackingContext) noexcept;
}
