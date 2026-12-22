#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Layout/Fragments/MathFragment.hpp"

namespace krys::web
{
  class Element;
  class MathMLMencloseElement;
  class MathMLOperatorElement;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  class BoxTree;
  class ElementBox;

  /// @brief How a MathML element's box lays out its content.
  /// @see https://w3c.github.io/mathml-core/#layout-algorithms
  enum class MathLayoutType : uint8
  {
    /// @brief Not as math.
    None,

    /// @brief The children in a row on one baseline (`<mrow>`, and elements that act as it).
    Row,

    /// @brief `<math>`: a row, centred in its width if it's displayed as a block.
    Math,

    /// @brief Text, as a block container.
    Token,
    Operator,
    Space,
    Padded,
    Fraction,
    SquareRoot,
    RootWithIndex,
    Scripts,
    UnderOver,
    Menclose,
  };

  /// @brief How @p element, if there is one, lays out its content with @p display: as math, unless its display
  /// asks for another layout, such as a flex container's.
  KRYS_NODISCARD MathLayoutType MathLayoutTypeOf(const Element *element,
                                                 css::computed::Display display) noexcept;

  /// @brief Whether @p element, with @p display, lays its children out itself, as math: their displays are
  /// blockified, and they don't float.
  /// @see https://w3c.github.io/mathml-core/#layout-algorithms
  KRYS_NODISCARD bool IsMathContainer(const Element *element, css::computed::Display display) noexcept;

  /// @brief The height of the math axis above the baseline, in @p style's font.
  /// @see https://w3c.github.io/mathml-core/#dfn-axisheight
  KRYS_NODISCARD LayoutUnit MathAxisHeight(const css::ComputedStyle &style) noexcept;

  /// @brief How many times a `<menclose>`'s rule thickness its `longdiv` notation takes on the left.
  constexpr auto MathLongDivisionSpace = 10;

  /// @brief The thickness of the lines a `<menclose>` draws.
  KRYS_NODISCARD LayoutUnit MencloseRuleThickness(const css::ComputedStyle &style) noexcept;

  /// @brief What a stretchy operator covers.
  struct MathStretch
  {
    /// @brief How far above and below the baseline a vertical one reaches.
    LayoutUnit Above;

    LayoutUnit Below;

    /// @brief How wide a horizontal one is.
    LayoutUnit Width;

    /// @brief Whether a script element around the one stretching it has decided.
    bool IsLocked {false};
  };

  /// @brief An `<mo>`'s own glyphs and spacing.
  struct MathOperatorLayout
  {
    /// @brief The glyphs that take its text's place, if they do: a stretchy or large operator's, or a minus
    /// sign's (which can be written as a hyphen).
    Maybe<MathOperator> Glyphs;

    /// @brief The baseline of its glyphs, from their top.
    LayoutUnit Baseline;

    LayoutUnit LeadingSpace;

    LayoutUnit TrailingSpace;

    /// @brief How wide its text is if it's invisible (such as U+2062 INVISIBLE TIMES), which it doesn't take.
    LayoutUnit InvisibleWidth;

    bool IsInvisible {false};
  };

  /// @brief The glyphs and spacing of @p element, styled by @p style and stretched to cover @p stretch, if
  /// that's given.
  KRYS_NODISCARD MathOperatorLayout LayOutMathOperator(const MathMLOperatorElement &element,
                                                       const css::ComputedStyle &style,
                                                       const MathStretch *stretch) noexcept;

  /// @brief The box of the `<mo>` at the core of @p box, if @p box is an embellished operator: the operator
  /// itself, or with scripts, limits or a denominator.
  /// @see https://w3c.github.io/mathml-core/#embellished-operators
  KRYS_NODISCARD const ElementBox *CoreMathOperator(const BoxTree &tree, const ElementBox &box) noexcept;

  /// @brief The element of the operator box @p box.
  KRYS_NODISCARD const MathMLOperatorElement &MathOperatorElementOf(const BoxTree &tree,
                                                                    const ElementBox &box) noexcept;

  /// @brief Whether the operator @p element stretches, vertically if @p vertical and otherwise horizontally.
  KRYS_NODISCARD bool IsStretchyMathOperator(const MathMLOperatorElement &element, bool vertical) noexcept;

  /// @brief A child of a math container, measured, and where it goes.
  struct MathItem
  {
    const ElementBox *Box {nullptr};

    /// @brief Its border box's size.
    LayoutUnit Width;

    LayoutUnit Height;

    /// @brief Its baseline, from its border box's top.
    LayoutUnit Baseline;

    LayoutUnit MarginTop;
    LayoutUnit MarginRight;
    LayoutUnit MarginBottom;
    LayoutUnit MarginLeft;

    /// @brief Where its border box goes, from the content's top left.
    LayoutPoint Position;

    KRYS_NODISCARD LayoutUnit OuterWidth() const noexcept
    {
      return MarginLeft + Width + MarginRight;
    }

    KRYS_NODISCARD LayoutUnit Ascent() const noexcept
    {
      return MarginTop + Baseline;
    }

    KRYS_NODISCARD LayoutUnit Descent() const noexcept
    {
      return Height - Baseline + MarginBottom;
    }
  };

  /// @brief A math container's content, laid out.
  struct MathContent
  {
    LayoutUnit Width;

    LayoutUnit Height;

    /// @brief Its baseline, from its top, if it has one.
    Maybe<LayoutUnit> Baseline;

    /// @brief Whether it's centred in a wider content box, rather than at its start.
    bool IsCentred {false};

    /// @brief What it draws besides its children, relative to its top left.
    MathDrawing Drawing;
  };

  /// @brief Whether an under/over or script container's children are its base and scripts as its element
  /// needs them, a fraction's its numerator and denominator, and a root's its base and index: if not, it's
  /// laid out as a row.
  KRYS_NODISCARD bool HasValidMathChildren(const BoxTree &tree, const ElementBox &container,
                                           const List<const ElementBox *> &children) noexcept;

  /// @brief The children of @p container that take part in its layout: those in flow.
  KRYS_NODISCARD List<const ElementBox *> MathChildren(const ElementBox &container) noexcept;

  /// @brief Whether @p container, an `<munder>`, `<mover>` or `<munderover>` with valid children, puts its
  /// limits beside its base, as scripts.
  KRYS_NODISCARD bool MovesMathLimits(const BoxTree &tree, const ElementBox &container) noexcept;

  /// @brief Lays out @p items, the in-flow children of @p container, which are already laid out themselves,
  /// placing them.
  /// @param coreStretch The stretch of the base's core operator, if it has one and it's stretched.
  /// @param measuresWidth Whether only the width counts, the items as wide as their contents ask for: signs
  /// that stretch are as wide as they get.
  KRYS_NODISCARD MathContent LayOutMathContent(const BoxTree &tree, const ElementBox &container,
                                               List<MathItem> &items, const MathStretch *coreStretch,
                                               bool measuresWidth) noexcept;
}
