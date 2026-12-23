#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Layout/Fragments/BoxFragment.hpp"

namespace krys::web::layout
{
  /// @brief A typographic character of SVG text, where SVG's text layout puts it.
  /// @see https://svgwg.org/svg2-draft/text.html#TextLayoutAlgorithm
  struct SVGTextCharacter
  {
    /// @brief The bytes of its run's text it shows.
    uint32 Start {0};
    uint32 End {0};

    /// @brief Where CSS puts its cell, from the left of its run, and how wide that is, in the units the run
    /// is laid out in.
    float Left {0.f};
    float Width {0.f};

    /// @brief Its text position, in its `<text>`'s user space: the start of its cell, which is its right if
    /// it runs from right to left, on the baseline it's aligned by.
    PointF Position;

    /// @brief How far it's turned clockwise about that, in degrees, from how its writing mode has it.
    float Angle {0.f};

    /// @brief How much wider `textLength` makes it.
    float Stretch {1.f};

    /// @brief Which of its `<text>`'s chunks it's in.
    /// @see https://svgwg.org/svg2-draft/text.html#TextRenderingOrder
    uint32 Chunk {0};

    /// @brief Whether it isn't rendered, as it's off the path it follows.
    bool IsHidden {false};
  };

  /// @brief A run of SVG text: the typographic characters of a text fragment on one of the lines CSS lays
  /// out.
  struct SVGTextRun
  {
    /// @brief Which of its text's lines it's on, and which of that line's items it is.
    size_t Line {0};
    size_t Item {0};

    /// @brief How far below its characters' text positions their alphabetic baseline is, in user units.
    float Baseline {0.f};

    /// @brief In the order of its text.
    List<SVGTextCharacter> Characters;
  };

  /// @brief The text of a `<text>`.
  struct SVGText
  {
    /// @brief What CSS lays it out into: its block box's fragment, whose lines have its runs.
    BoxFragment Block;

    /// @brief How many of the units that's laid out in a user unit is.
    float Zoom {1.f};

    /// @brief In document order.
    List<SVGTextRun> Runs;

    /// @brief The text fragment that @p run is.
    KRYS_NODISCARD const InlineFragment &FragmentOf(const SVGTextRun &run) const noexcept
    {
      return Block.Lines[run.Line].Items[run.Item];
    }

    /// @brief What takes the space @p run is laid out in (from its left on its alphabetic baseline, along its
    /// line) to the `<text>`'s user space, where @p character is.
    KRYS_NODISCARD AffineTransform TransformOf(const SVGTextRun &run,
                                               const SVGTextCharacter &character) const noexcept;

    /// @brief The full cell of @p character's glyphs, in the `<text>`'s user space: as wide as it, from its
    /// font's ascent to its descent.
    /// @see https://svgwg.org/svg2-draft/coords.html#TermFullGlyphCell
    KRYS_NODISCARD RectF CellOf(const SVGTextRun &run, const SVGTextCharacter &character) const noexcept;
  };
}
