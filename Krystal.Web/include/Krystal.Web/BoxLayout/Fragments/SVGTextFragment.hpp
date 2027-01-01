#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"

namespace krys::web
{
  class FontCascade;
}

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

    /// @brief Whether it isn't painted, as an ellipsis is in its place.
    bool IsTruncated {false};

    /// @brief Whether it's that ellipsis, which isn't in the content.
    bool IsEllipsis {false};
  };

  /// @brief A box with text in it, or that decorates text: a `<text>`'s block box, one in that, or that of an
  /// element the `<text>` is in.
  struct SVGTextBox
  {
    const ElementBox *Box;

    /// @brief The style that what's in it is painted with: its first-line style (`::first-line`) or its own.
    const css::ComputedStyle *Style;

    /// @brief The one whose font its line decorations go by: the same, or the `<text>`'s if that's in it.
    const css::ComputedStyle *FontStyle;

    /// @brief Which of its text's boxes it's in, if it's in one.
    Maybe<size_t> Parent;

    /// @brief How far below the text positions of the characters in it its alphabetic baseline is, in user
    /// units.
    float Baseline {0.f};

    SVGStroke Stroke;

    /// @brief The gradients or patterns it's painted with, or null if it refers to none that it can use.
    const SVGFragment *FillServer {nullptr};
    const SVGFragment *StrokeServer {nullptr};
  };

  /// @brief A run of SVG text: the typographic characters of a text fragment on one of the lines CSS lays
  /// out.
  struct SVGTextRun
  {
    /// @brief Which of its text's lines it's on, and which of that line's items it is.
    size_t Line {0};
    size_t Item {0};

    /// @brief Which of its text's boxes it's in.
    size_t Box {0};

    /// @brief What it's clipped to, in the `<text>`'s user space, if its line overflows its wrapping area.
    /// @see https://svgwg.org/svg2-draft/text.html#TextOverflowProperty
    Maybe<RectF> Clip;

    /// @brief In the order of its text.
    List<SVGTextCharacter> Characters;
  };

  /// @brief Characters of a run next to each other that are where its line has them, moved together.
  struct SVGTextPiece
  {
    const SVGTextRun *Run;

    /// @brief The first of its characters, and the one after the last.
    size_t First;
    size_t End;

    /// @brief What takes the space the run is laid out in to user space.
    AffineTransform Transform;

    /// @brief What it's painted as while it's highlighted, or null for the box its run is in.
    const SVGTextBox *Highlight {nullptr};

    /// @brief What the highlights over it are painted as, from the bottom up, all of which decorate it.
    List<const SVGTextBox *> Highlights;
  };

  /// @brief How the glyphs of a run are drawn.
  struct SVGTextGlyphs
  {
    /// @brief The font for text combined upright, or null if it's drawn in its style's.
    UniquePtr<FontCascade> CombinedFont;

    /// @brief What takes the space they're drawn in to the one the run is laid out in, and where in it the
    /// run starts on its baseline.
    AffineTransform Transform;
    PointF Origin;
  };

  /// @brief How far lines in @p writingMode are turned clockwise from ones that run to the right, in degrees.
  KRYS_NODISCARD float SVGLineAngle(WritingMode writingMode) noexcept;

  /// @brief The text of a `<text>`.
  struct SVGText
  {
    /// @brief What CSS lays it out into: its block box's fragment, whose lines have its runs.
    BoxFragment Block;

    /// @brief How many of the units that's laid out in a user unit is.
    float Zoom {1.f};

    /// @brief The tightest rectangle around all of it, which is what its elements' paint servers are laid out
    /// in too, or null if none of it is rendered.
    /// @see https://svgwg.org/svg2-draft/coords.html#ObjectBoundingBoxUnits
    Maybe<RectF> ObjectBoundingBox;

    /// @brief Each after the one it's in.
    List<SVGTextBox> Boxes;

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

    /// @brief The pieces that the characters of @p run that are rendered are in.
    KRYS_NODISCARD List<SVGTextPiece> PiecesOf(const SVGTextRun &run) const noexcept;

    KRYS_NODISCARD SVGTextGlyphs GlyphsOf(const SVGTextRun &run) const noexcept;

    /// @brief The outlines of the glyphs of @p piece, in the `<text>`'s user space.
    /// @see https://svgwg.org/svg2-draft/text.html#TextRenderingOrder
    KRYS_NODISCARD Path OutlineOf(const SVGTextPiece &piece) const noexcept;

    /// @brief A rectangle around the glyphs of @p piece, in the `<text>`'s user space.
    KRYS_NODISCARD RectF InkBoundsOf(const SVGTextPiece &piece) const noexcept;
  };
}
