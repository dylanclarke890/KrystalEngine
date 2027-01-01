#include "Krystal.Web/Painting/SVG/SVGTextPainter.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Maths/Geometry/Segment.hpp"
#include "Krystal.Paint/LayerFilter.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGTextFragment.hpp"
#include "Krystal.Web/BoxLayout/SVG/SVGLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/SVG/SVGBrush.hpp"
#include "Krystal.Web/Painting/SVG/SVGInkBounds.hpp"
#include "Krystal.Web/Painting/SVG/SVGPainter.hpp"
#include "Krystal.Web/Painting/Text/FragmentHighlights.hpp"
#include "Krystal.Web/Painting/Text/InlineTextBoxStyle.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace krys::web::painting
{
  namespace
  {
    using layout::SVGFragment;
    using layout::SVGText;
    using layout::SVGTextBox;
    using layout::SVGTextPiece;
    using layout::SVGTextRun;
    using SVGLineFlag = css::computed::TextDecorationLine::Flag;

    /// @brief How many user units a length in SVG text's styles is.
    constexpr auto SVGTextZoom = css::ZoomFactor(1, 1);

    /// @brief Calls @p onText with the pieces of each chunk of the visible text in @p fragment, or of each
    /// part of it between the elements in it that @p isGroup holds for, and @p onGroup with each of those, in
    /// the order they're painted.
    void ForEachSVGTextPart(const SVGFragment &fragment, auto &&isGroup, auto &&onText,
                            auto &&onGroup) noexcept
    {
      const auto &text = *fragment.TextPart.Text;
      auto next = fragment.TextPart.FirstRun;
      auto giveUpTo = [&](size_t end)
      {
        List<SVGTextPiece> pieces;
        auto chunkOf = [](const SVGTextPiece &piece)
        {
          return piece.Run->Characters[piece.First].Chunk;
        };
        for (; next < end; ++next)
        {
          const auto &run = text.Runs[next];
          if (css::used::Visibility(*text.Boxes[run.Box].Style) != css::computed::Visibility::Visible)
          {
            continue;
          }
          for (const auto &piece : text.PiecesOf(run))
          {
            if (!pieces.empty() && chunkOf(pieces.back()) != chunkOf(piece))
            {
              onText(Span<const SVGTextPiece>(pieces));
              pieces.clear();
            }
            pieces.push_back(piece);
          }
        }
        if (!pieces.empty())
        {
          onText(Span<const SVGTextPiece>(pieces));
        }
      };
      auto visit = [&](auto &self, const SVGFragment &element) -> void
      {
        for (const auto &child : element.Children)
        {
          if (!isGroup(child))
          {
            self(self, child);
            continue;
          }
          giveUpTo(child.TextPart.FirstRun);
          onGroup(child);
          next = child.TextPart.EndRun;
        }
      };
      visit(visit, fragment);
      giveUpTo(fragment.TextPart.EndRun);
    }

    /// @brief The box that @p piece of @p text is painted as what's in.
    KRYS_NODISCARD const SVGTextBox &BoxOfSVGText(const SVGText &text, const SVGTextPiece &piece) noexcept
    {
      return piece.Highlight ? *piece.Highlight : text.Boxes[piece.Run->Box];
    }

    /// @brief The selection and custom highlights over SVG text.
    /// @see https://drafts.csswg.org/css-pseudo-4/#highlight-pseudos
    class SVGTextHighlights
    {
      KRYS_NON_COPY_MOVABLE(SVGTextHighlights);

    private:
      const SVGText &_text;
      const FragmentPaintScope &_scope;
      SizeF _viewport;

      /// @brief What highlighted text is painted as, and the styles of that.
      List<UniquePtr<SVGTextBox>> _boxes;
      List<UniquePtr<css::ComputedStyle>> _styles;

    public:
      /// @brief Part of a piece, and the colours behind it, from the bottom up.
      struct Part
      {
        SVGTextPiece Piece;
        List<Colour> Backgrounds;
      };

      /// @param viewport The size of the viewport that lengths in their strokes are of.
      SVGTextHighlights(const SVGText &text, const FragmentPaintScope &scope, SizeF viewport) noexcept
          : _text(text), _scope(scope), _viewport(viewport)
      {
      }

      /// @brief @p pieces split where highlights over them start and end.
      KRYS_NODISCARD List<Part> Split(Span<const SVGTextPiece> pieces) noexcept
      {
        List<Part> parts;
        for (const auto &piece : pieces)
        {
          AddParts(parts, piece);
        }
        return parts;
      }

    private:
      void AddParts(List<Part> &parts, const SVGTextPiece &piece) noexcept
      {
        const auto &run = *piece.Run;
        const auto &fragment = _text.FragmentOf(run);
        auto length = static_cast<uint32>(fragment.Run().Length());
        auto highlights = CollectFragmentHighlights(*_scope.Tree, fragment, length, 0, length);
        auto selection = _scope.Selection ? CollectFragmentSelection(fragment, length, 0, length, _scope)
                                          : Maybe<FragmentSelection> {};
        auto texts = highlights.Texts;
        if (selection)
        {
          texts.push_back(selection->Text);
        }
        if (_scope.PaintsSelectionOnly())
        {
          AddSelectedParts(parts, piece, selection);
          return;
        }
        if (texts.empty())
        {
          parts.push_back({piece, {}});
          return;
        }
        // Cut into ranges, with one for each that's over the same text, the bottom one first.
        auto ranges = MarkedText::Subdivide(texts);
        auto coversCharacter = [&](const MarkedText &range, size_t index)
        {
          auto start = run.Characters[index].Start;
          return range.StartOffset <= start && start < range.EndOffset;
        };
        for (auto first = piece.First; first < piece.End;)
        {
          auto last = first + 1;
          while (last < piece.End
                 && std::ranges::all_of(
                   ranges, [&](const MarkedText &range)
                   { return coversCharacter(range, first) == coversCharacter(range, last); }))
          {
            ++last;
          }
          auto part = Part {piece, {}};
          part.Piece.First = first;
          part.Piece.End = last;
          for (const auto &range : ranges)
          {
            if (!coversCharacter(range, first))
            {
              continue;
            }
            auto isSelection = range.MarkedType == MarkedText::Type::Selection;
            const auto *style =
              isSelection ? selection->PseudoStyle.get() : highlights.StyleOf(range.HighlightName);
            part.Backgrounds.push_back(
              isSelection ? selection->BackgroundColor
                          : style->ColorResolvingCurrentColor(css::PropertyId::BackgroundColor));
            // Text keeps its paint where a highlight doesn't change it.
            if (style && ChangesPaint(*style, *_text.Boxes[run.Box].Style))
            {
              part.Piece.Highlight = AddBox(_text.Boxes[run.Box], *style, !isSelection);
              part.Piece.Highlights.push_back(part.Piece.Highlight);
            }
          }
          parts.push_back(krys::move(part));
          first = last;
        }
      }

      /// @brief Adds what of @p piece is in @p selection, painted as it is unselected.
      static void AddSelectedParts(List<Part> &parts, const SVGTextPiece &piece,
                                   const Maybe<FragmentSelection> &selection) noexcept
      {
        const auto isSelected = [&](size_t index)
        {
          const auto start = piece.Run->Characters[index].Start;
          return selection && selection->Text.StartOffset <= start && start < selection->Text.EndOffset;
        };
        for (auto first = piece.First; first < piece.End; ++first)
        {
          if (!isSelected(first))
          {
            continue;
          }
          auto part = Part {piece, {}};
          part.Piece.First = first;
          while (first < piece.End && isSelected(first))
          {
            ++first;
          }
          part.Piece.End = first;
          parts.push_back(krys::move(part));
        }
      }

      KRYS_NODISCARD static bool ChangesPaint(const css::ComputedStyle &style,
                                              const css::ComputedStyle &base) noexcept
      {
        return style.Fill() != base.Fill() || style.FillOpacity() != base.FillOpacity()
               || style.Stroke() != base.Stroke() || style.StrokeOpacity() != base.StrokeOpacity()
               || style.StrokeWidth() != base.StrokeWidth() || style.Color() != base.Color()
               || style.TextShadow() != base.TextShadow() || !style.TextDecorationLine().IsNone();
      }

      /// @brief The box that text in @p box is painted as in a highlight styled @p style.
      KRYS_NODISCARD const SVGTextBox *AddBox(const SVGTextBox &box, const css::ComputedStyle &style,
                                              bool isDecorated) noexcept
      {
        const auto &ownStyle = *_styles.emplace_back(css::ComputedStyle::ClonePtr(style));
        if (!isDecorated)
        {
          // As in Chrome, the selection doesn't decorate what's in it.
          _styles.back()->SetTextDecorationLine(css::keywords::None {});
        }
        auto &added = *_boxes.emplace_back(CreateUnique<SVGTextBox>(box));
        added.Style = &ownStyle;
        added.Stroke = layout::SVGStrokeOf(ownStyle, svg::LengthContext(nullptr, _viewport));
        added.Stroke.NonScalingTransform = box.Stroke.NonScalingTransform;
        // FIXME: The gradients and patterns that highlights refer to; only the text's own are looked up.
        added.FillServer = ownStyle.Fill() == box.Style->Fill() ? box.FillServer : nullptr;
        added.StrokeServer = ownStyle.Stroke() == box.Style->Stroke() ? box.StrokeServer : nullptr;
        return &added;
      }
    };

    /// @brief Calls @p visit with each run of @p pieces next to each other that @p isAlike holds for the
    /// first two of, and so on.
    void ForEachAlike(Span<const SVGTextPiece> pieces, auto &&isAlike, auto &&visit) noexcept
    {
      for (auto begin = pieces.begin(); begin != pieces.end();)
      {
        auto end = std::find_if_not(std::next(begin), pieces.end(),
                                    [&](const SVGTextPiece &piece) { return isAlike(*begin, piece); });
        visit(Span<const SVGTextPiece>(begin, end));
        begin = end;
      }
    }

    /// @brief A box's line decoration, in the units the text is laid out in.
    struct SVGLine
    {
      css::computed::TextDecorationStyle Style;

      /// @brief How far below the box's baseline its top is.
      float Top;
      float Thickness;
      bool SkipsInk;
      WavyStrokeParameters Wave;
    };

    /// @brief A stretch of a line decoration, under or over text that's moved together.
    struct SVGLineStretch
    {
      /// @brief What takes a space whose x axis is the top of the line to the `<text>`'s user space.
      AffineTransform Transform;

      /// @brief Where in that it starts and ends.
      float Start;
      float End;

      /// @brief How far along the line's dashes, dots or waves its start is.
      float Phase;
    };

    /// @brief Adds a line of @p thickness that waves from @p start to @p end about the x axis to @p path.
    void AddSVGWave(Path &path, float start, float end, float phase, float thickness,
                    const WavyStrokeParameters &wave) noexcept
    {
      // Each wave is a cubic Bézier curve whose control points are half way along it, either side of it.
      constexpr auto stepsPerWave = 32;
      auto length = 2 * wave.Step;
      List<PointF> over;
      List<PointF> under;
      auto add = [&](float base, float t)
      {
        auto x = base + wave.Step * (3 * t - 3 * t * t + 2 * t * t * t);
        auto y = 3 * wave.ControlPointDistance * t * (1 - t) * (1 - 2 * t);
        auto along =
          SizeF(wave.Step * (3 - 6 * t + 6 * t * t), 3 * wave.ControlPointDistance * (1 - 6 * t + 6 * t * t));
        auto scale = thickness / 2 / std::hypot(along.Width(), along.Height());
        over.emplace_back(x + along.Height() * scale, y - along.Width() * scale);
        under.emplace_back(x - along.Height() * scale, y + along.Width() * scale);
      };
      // Where along its curve the wave that starts at `base` reaches x.
      auto curveAt = [&](float base, float x)
      {
        auto low = 0.f;
        auto high = 1.f;
        for (auto step = 0; step < 20; ++step)
        {
          auto t = (low + high) / 2;
          (base + wave.Step * (3 * t - 3 * t * t + 2 * t * t * t) < x ? low : high) = t;
        }
        return low;
      };
      for (auto base = start - std::fmod(phase, length); base < end; base += length)
      {
        auto from = base < start ? curveAt(base, start) : 0.f;
        auto to = base + length > end ? curveAt(base, end) : 1.f;
        add(base, from);
        for (auto step = 1; step < stepsPerWave; ++step)
        {
          auto t = static_cast<float>(step) / stepsPerWave;
          if (t > from && t < to)
          {
            add(base, t);
          }
        }
        add(base, to);
      }
      over.insert(over.end(), under.rbegin(), under.rend());
      path = Path(over);
    }

    /// @brief The shape of @p stretch of @p line, in the `<text>`'s user space.
    KRYS_NODISCARD Path SVGLineShape(const SVGLine &line, const SVGLineStretch &stretch) noexcept
    {
      using css::computed::TextDecorationStyle;
      // More than this many dashes, dots or waves are too fine to tell apart.
      constexpr auto mostMarks = 1'024;
      auto shape = Path {};
      auto addRect = [&](float start, float end, float top)
      {
        shape.AddRect({start, top, end - start, line.Thickness});
      };
      auto style = line.Style;
      auto dash = style == TextDecorationStyle::Dashed ? 2 * line.Thickness : line.Thickness;
      auto period = style == TextDecorationStyle::Wavy ? 2 * line.Wave.Step : 2 * dash;
      auto isPatterned = style != TextDecorationStyle::Solid && style != TextDecorationStyle::Double;
      if (isPatterned && !((stretch.End - stretch.Start) / period < mostMarks))
      {
        style = TextDecorationStyle::Solid;
      }
      switch (style)
      {
        case TextDecorationStyle::Double:
          addRect(stretch.Start, stretch.End, 2 * line.Thickness);
          [[fallthrough]];
        case TextDecorationStyle::Solid: addRect(stretch.Start, stretch.End, 0); break;
        case TextDecorationStyle::Dashed:
        case TextDecorationStyle::Dotted:
        {
          for (auto start = stretch.Start - std::fmod(stretch.Phase, period); start < stretch.End;
               start += period)
          {
            if (style == TextDecorationStyle::Dashed)
            {
              auto from = std::max(start, stretch.Start);
              auto to = std::min(start + dash, stretch.End);
              if (from < to)
              {
                addRect(from, to, 0);
              }
            }
            else if (start + dash / 2 >= stretch.Start && start + dash / 2 < stretch.End)
            {
              shape.AddEllipseInRect({start, 0, dash, dash});
            }
          }
          break;
        }
        case TextDecorationStyle::Wavy:
          AddSVGWave(shape, stretch.Start, stretch.End, stretch.Phase, line.Thickness, line.Wave);
          break;
      }
      shape.Transform(stretch.Transform);
      return shape;
    }

    /// @brief The line decorations of SVG text.
    class SVGTextLines
    {
    private:
      const SVGText &_text;

    public:
      explicit SVGTextLines(const SVGText &text) noexcept : _text(text)
      {
      }

      /// @brief Calls @p visit with each box that decorates @p pieces with a @p flag line, the outermost
      /// first, and the shape of that in the `<text>`'s user space.
      /// @see https://drafts.csswg.org/css-text-decor-4/#painting-order
      void ForEach(Span<const SVGTextPiece> pieces, SVGLineFlag flag, auto &&visit) const noexcept
      {
        List<const SVGTextBox *> decorating;
        List<const SVGTextBox *> highlights;
        auto add = [&](List<const SVGTextBox *> &to, const SVGTextBox &box)
        {
          if (box.Style->TextDecorationLine().Contains(flag) && !std::ranges::contains(to, &box))
          {
            to.push_back(&box);
          }
        };
        for (const auto &piece : pieces)
        {
          for (auto box = Maybe<size_t>(piece.Run->Box); box; box = _text.Boxes[*box].Parent)
          {
            add(decorating, _text.Boxes[*box]);
          }
          for (const auto *highlight : piece.Highlights)
          {
            add(highlights, *highlight);
          }
        }
        std::ranges::sort(decorating);
        decorating.insert(decorating.end(), highlights.begin(), highlights.end());
        for (const auto *box : decorating)
        {
          visit(*box, ShapeOf(pieces, *box, flag));
        }
      }

    private:
      KRYS_NODISCARD bool Decorates(const SVGTextBox &box, const SVGTextPiece &piece) const noexcept
      {
        if (std::ranges::contains(piece.Highlights, &box))
        {
          return true;
        }
        for (auto decorated = Maybe<size_t>(piece.Run->Box); decorated;
             decorated = _text.Boxes[*decorated].Parent)
        {
          if (&_text.Boxes[*decorated] == &box)
          {
            return true;
          }
        }
        return false;
      }

      /// @brief The @p flag line that @p decorating gives @p pieces.
      KRYS_NODISCARD SVGLine LineOf(Span<const SVGTextPiece> pieces, const SVGTextBox &decorating,
                                    SVGLineFlag flag) const noexcept
      {
        const auto &style = *decorating.Style;
        const auto &fontStyle = *decorating.FontStyle;
        const auto &metrics = fontStyle.MetricsOfPrimaryFont();
        auto ascent = static_cast<float>(metrics.RoundedAscent());
        auto height = ascent + static_cast<float>(metrics.RoundedDescent());
        auto thickness = style.TextDecorationThickness().Resolve(fontStyle);
        auto autoThickness =
          css::computed::TextDecorationThickness {css::keywords::Auto {}}.Resolve(fontStyle);
        auto isWavy = style.TextDecorationStyle() == css::computed::TextDecorationStyle::Wavy;
        auto line = SVGLine {.Style = style.TextDecorationStyle(),
                             .Top = 0.f,
                             .Thickness = thickness,
                             .SkipsInk = flag != SVGLineFlag::LineThrough && !isWavy
                                         && fontStyle.TextDecorationSkipInk()
                                              != css::computed::TextDecorationSkipInk::None
                                         && !fontStyle.GetWritingMode().IsVerticalTypographic(),
                             .Wave = GetWavyStrokeParameters(fontStyle.ComputedFontSize())};
        switch (flag)
        {
          case SVGLineFlag::Underline:
          {
            // One under the text goes below all it's under.
            auto lowest = 0.f;
            for (const auto &piece : pieces)
            {
              if (Decorates(decorating, piece))
              {
                const auto &under = _text.Boxes[piece.Run->Box];
                auto descent = static_cast<float>(under.Style->MetricsOfPrimaryFont().RoundedDescent());
                lowest = std::max(lowest, (under.Baseline - decorating.Baseline) * _text.Zoom + descent
                                            - (height - ascent));
              }
            }
            line.Top = UnderlineOffsetForDecoratingBox(fontStyle, height, lowest, true)
                       + (isWavy ? WavyOffsetFromDecoration() : 0.f);
            break;
          }
          case SVGLineFlag::Overline:
            line.Top = OverlineOffsetForDecoratingBox(fontStyle, height) + autoThickness - thickness
                       - (isWavy ? WavyOffsetFromDecoration() : 0.f);
            break;
          case SVGLineFlag::LineThrough:
            line.Top = 2 * metrics.Ascent / 3 + (autoThickness - thickness) / 2;
            break;
          case SVGLineFlag::Blink: krys_unreachable();
        }
        line.Top -= ascent;
        return line;
      }

      /// @brief The parts of a line along @p run, whose top is @p top below the run's baseline, that are
      /// drawn: not those near its glyphs' ink, if @p line skips that.
      KRYS_NODISCARD List<SegmentF> DrawnParts(const SVGTextRun &run, const SVGLine &line,
                                               float top) const noexcept
      {
        auto left = std::numeric_limits<float>::infinity();
        auto right = -left;
        for (const auto &character : run.Characters)
        {
          left = std::min(left, character.Left);
          right = std::max(right, character.Left + character.Width);
        }
        const auto &fragment = _text.FragmentOf(run);
        const auto &style = fragment.Style();
        auto ink = line.SkipsInk ? style.GetFontCascade().LineSegmentsForIntersectionsWithRect(
                                     fragment.Run(), {}, {left, top, right - left, line.Thickness})
                                 : List<SegmentF> {};
        auto gap = std::min(line.Thickness, style.MetricsOfPrimaryFont().Height() / 5);
        auto parts = DifferenceWithDilation({0, right - left}, krys::move(ink), gap);
        for (auto &part : parts)
        {
          part = {part.Begin + left, part.End + left};
        }
        return parts;
      }

      KRYS_NODISCARD Path ShapeOf(Span<const SVGTextPiece> pieces, const SVGTextBox &box,
                                  SVGLineFlag flag) const noexcept
      {
        auto line = LineOf(pieces, box, flag);
        auto shape = Path {};
        if (!(line.Thickness > 0))
        {
          return shape;
        }
        for (const auto &stretch : StretchesOf(pieces, box, line))
        {
          shape.AddPath(SVGLineShape(line, stretch), {});
        }
        return shape;
      }

      /// @brief The stretches of the @p line that @p box gives @p pieces, each as long as it can be.
      KRYS_NODISCARD List<SVGLineStretch> StretchesOf(Span<const SVGTextPiece> pieces, const SVGTextBox &box,
                                                      const SVGLine &line) const noexcept
      {
        List<SVGLineStretch> stretches;
        List<SegmentF> parts;
        const SVGTextRun *partsRun = nullptr;
        // Where the last piece's line ends, and how far along the line's pattern that is.
        auto lastEnd = Maybe<PointF> {};
        auto phase = 0.f;
        for (const auto &piece : pieces)
        {
          const auto &run = *piece.Run;
          if (!Decorates(box, piece))
          {
            continue;
          }
          auto top = (box.Baseline - _text.Boxes[run.Box].Baseline) * _text.Zoom + line.Top;
          if (partsRun != &run)
          {
            parts = DrawnParts(run, line, top);
            partsRun = &run;
          }
          const auto &first = run.Characters[piece.First];
          const auto &last = run.Characters[piece.End - 1];
          auto left = std::min(first.Left, last.Left);
          auto right = std::max(first.Left + first.Width, last.Left + last.Width);
          auto transform = piece.Transform;
          transform.Translate(0, top);
          auto start = transform.MapPoint(PointF(left, 0));
          auto unit = transform.MapSize(SizeF(0, line.Thickness));
          if (!lastEnd || (start - *lastEnd).DiagonalLength() > unit.DiagonalLength())
          {
            // It's away from the last.
            phase = 0;
          }
          for (const auto &part : parts)
          {
            auto from = std::max(part.Begin, left);
            auto to = std::min(part.End, right);
            if (from < to)
            {
              AddStretch(stretches, {transform, from, to, phase + from - left});
            }
          }
          phase += right - left;
          lastEnd = transform.MapPoint(PointF(right, 0));
        }
        return stretches;
      }

      /// @brief Adds @p stretch to @p stretches, or to the last of them if it goes on from that, or that from
      /// it.
      void AddStretch(List<SVGLineStretch> &stretches, SVGLineStretch stretch) const noexcept
      {
        if (!stretches.empty())
        {
          auto &last = stretches.back();
          const auto &a = last.Transform;
          const auto &b = stretch.Transform;
          auto isClose = [](double x, double y)
          {
            return std::abs(x - y) < 1e-6;
          };
          auto meet = [&](float inLast, float inThis)
          {
            return (a.MapPoint(PointF(inLast, 0)) - b.MapPoint(PointF(inThis, 0))).DiagonalLength()
                     * _text.Zoom
                   < 1 / 64.f;
          };
          if (isClose(a.A(), b.A()) && isClose(a.B(), b.B()) && isClose(a.C(), b.C())
              && isClose(a.D(), b.D()))
          {
            auto length = stretch.End - stretch.Start;
            if (meet(last.End, stretch.Start))
            {
              last.End += length;
              return;
            }
            if (meet(last.Start, stretch.End))
            {
              last.Start -= length;
              last.Phase = stretch.Phase;
              return;
            }
          }
        }
        stretches.push_back(stretch);
      }
    };

    /// @brief The kinds of thing text's glyphs and lines are painted as.
    enum class SVGTextInk : uint8
    {
      /// @brief Themselves.
      Paint,

      /// @brief Their shadow, or part of it: all that's painted, in one opaque colour.
      Shadow,

      /// @brief What a `<clipPath>` clips to: all that could be filled.
      Clip,
    };

    /// @brief Paints text that's all in one of a `<text>`'s chunks.
    class SVGTextPainter
    {
      KRYS_NON_COPY_MOVABLE(SVGTextPainter);

    private:
      GraphicsContext &_context;
      const SVGText &_text;
      const FragmentPaintScope *_scope;
      float _deviceScaleFactor;
      SVGTextLines _lines;
      SVGTextInk _ink;

      /// @brief What it's painted in, if it isn't itself.
      Colour _inkColour {Colour::black};

      /// @brief What the boxes fill and stroke with, once they have.
      HashMap<const SVGTextBox *, Maybe<SVGBrush>> _fills;
      HashMap<const SVGTextBox *, Maybe<SVGBrush>> _strokes;

    public:
      /// @param scope Null only for @p ink that isn't its own paint.
      SVGTextPainter(GraphicsContext &context, const SVGText &text, const FragmentPaintScope *scope,
                     float deviceScaleFactor, SVGTextInk ink) noexcept
          : _context(context), _text(text), _scope(scope), _deviceScaleFactor(deviceScaleFactor),
            _lines(text), _ink(ink)
      {
      }

      /// @brief Paints @p pieces of text, a chunk's, with the highlights over them.
      void PaintHighlighted(Span<const SVGTextPiece> pieces, SVGTextHighlights &highlights) noexcept
      {
        auto parts = highlights.Split(pieces);
        if (parts.empty())
        {
          return;
        }
        List<SVGTextPiece> painted;
        for (const auto &part : parts)
        {
          painted.push_back(part.Piece);
        }
        // Those next to each other are filled as one, so no seams show between them.
        for (auto begin = parts.begin(); begin != parts.end();)
        {
          auto end = std::find_if(std::next(begin), parts.end(), [&](const SVGTextHighlights::Part &part)
                                  { return part.Backgrounds != begin->Backgrounds; });
          PaintBackgrounds(Span(painted).subspan(static_cast<size_t>(begin - parts.begin()),
                                                 static_cast<size_t>(end - begin)),
                           begin->Backgrounds);
          begin = end;
        }
        Paint(painted);
      }

      /// @brief Paints @p pieces of text over their shadows, with their lines.
      /// @see https://drafts.csswg.org/css-text-decor-4/#painting-order
      void Paint(Span<const SVGTextPiece> pieces) noexcept
      {
        const auto &clip = pieces.front().Run->Clip;
        GraphicsContextStateSaver stateSaver(_context, clip.has_value());
        if (clip)
        {
          _context.Clip(*clip);
        }
        if (_ink == SVGTextInk::Paint)
        {
          ForEachAlike(
            pieces, [&](const SVGTextPiece &a, const SVGTextPiece &b)
            { return &StyleOf(a) == &StyleOf(b) || StyleOf(a).TextShadow() == StyleOf(b).TextShadow(); },
            [&](Span<const SVGTextPiece> alike) { PaintShadows(alike); });
        }
        PaintLines(pieces, SVGLineFlag::Underline);
        PaintLines(pieces, SVGLineFlag::Overline);
        PaintGlyphs(pieces);
        PaintLines(pieces, SVGLineFlag::LineThrough);
      }

    private:
      /// @brief Fills the cells of @p pieces with each of @p colours, over the one before it.
      void PaintBackgrounds(Span<const SVGTextPiece> pieces, const List<Colour> &colours) noexcept
      {
        if (colours.empty())
        {
          return;
        }
        auto cells = Path {};
        for (const auto &piece : pieces)
        {
          const auto &run = *piece.Run;
          const auto &first = run.Characters[piece.First];
          const auto &last = run.Characters[piece.End - 1];
          const auto &metrics = _text.FragmentOf(run).Style().MetricsOfPrimaryFont();
          auto left = std::min(first.Left, last.Left);
          auto right = std::max(first.Left + first.Width, last.Left + last.Width);
          auto cell = Path {};
          cell.AddRect(RectF(left, -metrics.Ascent, right - left, metrics.Ascent + metrics.Descent));
          cells.AddPath(cell, piece.Transform);
        }
        GraphicsContextStateSaver stateSaver(_context);
        if (const auto &clip = pieces.front().Run->Clip)
        {
          _context.Clip(*clip);
        }
        _context.SetFillRule(WindRule::NonZero);
        for (const auto &colour : colours)
        {
          _context.SetFillColor(colour);
          _context.FillPath(cells);
        }
      }

      KRYS_NODISCARD const SVGTextBox &BoxOf(const SVGTextPiece &piece) const noexcept
      {
        return BoxOfSVGText(_text, piece);
      }

      KRYS_NODISCARD const css::ComputedStyle &StyleOf(const SVGTextPiece &piece) const noexcept
      {
        return *BoxOf(piece).Style;
      }

      /// @brief Paints the shadows of @p pieces, which all have the same ones: that of all of them together,
      /// as opaque as its colour is, however opaque they are.
      /// @see https://drafts.csswg.org/css-text-decor-4/#text-shadow-property
      void PaintShadows(Span<const SVGTextPiece> pieces) noexcept
      {
        const auto &style = StyleOf(pieces.front());
        // They're kept from the bottom up.
        for (const auto &shadow : style.TextShadow())
        {
          auto colour = style.ColorResolvingCurrentColor(shadow.Color);
          if (!colour.IsVisible())
          {
            continue;
          }
          GraphicsContextStateSaver stateSaver(_context);
          if (auto blur = shadow.Blur.ResolveZoom(SVGTextZoom); blur > 0)
          {
            _context.SetLayerFilter(LayerFilter::Blur(blur));
          }
          _context.BeginTransparencyLayer(colour.AlphaAsFloat());
          _context.Translate(shadow.Location->x().ResolveZoom(SVGTextZoom),
                             shadow.Location->y().ResolveZoom(SVGTextZoom));
          auto painter = SVGTextPainter(_context, _text, _scope, _deviceScaleFactor, SVGTextInk::Shadow);
          painter._inkColour = colour.OpaqueColour();
          painter.Paint(pieces);
          _context.EndTransparencyLayer();
        }
      }

      /// @brief What the @p box fills with, or null if with nothing.
      KRYS_NODISCARD const Maybe<SVGBrush> &FillOf(const SVGTextBox &box) noexcept
      {
        auto [fill, isNew] = _fills.try_emplace(&box);
        if (isNew)
        {
          fill->second = BrushOf(box, box.Style->Fill(), box.FillServer, {});
        }
        return fill->second;
      }

      KRYS_NODISCARD const Maybe<SVGBrush> &StrokeOf(const SVGTextBox &box) noexcept
      {
        auto [stroke, isNew] = _strokes.try_emplace(&box);
        const auto &transform = box.Stroke.NonScalingTransform;
        if (isNew && _ink != SVGTextInk::Clip && box.Stroke.Width > 0
            && (!transform || transform->IsInvertible()))
        {
          stroke->second =
            BrushOf(box, box.Style->Stroke(), box.StrokeServer, transform.value_or(AffineTransform {}));
        }
        return stroke->second;
      }

      KRYS_NODISCARD Maybe<SVGBrush> BrushOf(const SVGTextBox &box, const css::computed::SVGPaint &paint,
                                             const SVGFragment *server,
                                             const AffineTransform &space) const noexcept
      {
        if (_ink == SVGTextInk::Clip)
        {
          return SVGBrush(_inkColour);
        }
        auto brush = SVGBrushOf(_context,
                                {.Style = *box.Style,
                                 .Paint = paint,
                                 .Server = server,
                                 .Box = _text.ObjectBoundingBox.value_or(RectF {})},
                                space, *_scope, _deviceScaleFactor);
        return brush && _ink == SVGTextInk::Shadow ? SVGBrush(_inkColour) : krys::move(brush);
      }

      KRYS_NODISCARD bool FillsAlike(const SVGTextPiece &a, const SVGTextPiece &b) const noexcept
      {
        const auto &boxA = BoxOf(a);
        const auto &boxB = BoxOf(b);
        const auto &styleA = *boxA.Style;
        const auto &styleB = *boxB.Style;
        return &boxA == &boxB
               || (styleA.Fill() == styleB.Fill() && styleA.FillOpacity() == styleB.FillOpacity()
                   && styleA.Color() == styleB.Color() && boxA.FillServer == boxB.FillServer);
      }

      KRYS_NODISCARD bool StrokesAlike(const SVGTextPiece &a, const SVGTextPiece &b) const noexcept
      {
        const auto &boxA = BoxOf(a);
        const auto &boxB = BoxOf(b);
        const auto &styleA = *boxA.Style;
        const auto &styleB = *boxB.Style;
        return &boxA == &boxB
               || (styleA.Stroke() == styleB.Stroke() && styleA.StrokeOpacity() == styleB.StrokeOpacity()
                   && styleA.Color() == styleB.Color() && boxA.StrokeServer == boxB.StrokeServer
                   && styleA.StrokeLinecap() == styleB.StrokeLinecap()
                   && styleA.StrokeLinejoin() == styleB.StrokeLinejoin()
                   && styleA.StrokeMiterLimit() == styleB.StrokeMiterLimit() && boxA.Stroke == boxB.Stroke);
      }

      /// @brief Which of its fill and stroke text styled @p style paints first, or second.
      KRYS_NODISCARD static css::computed::PaintType PaintTypeAt(const css::ComputedStyle &style,
                                                                 bool isSecond) noexcept
      {
        for (auto type : style.PaintOrder())
        {
          if (type != css::computed::PaintType::Markers)
          {
            return (type == css::computed::PaintType::Fill) != isSecond ? css::computed::PaintType::Fill
                                                                        : css::computed::PaintType::Stroke;
          }
        }
        krys_unreachable();
      }

      /// @brief Fills all the glyphs in @p pieces and then strokes them all, or the other way around where
      /// `paint-order` has it, as if they were one shape.
      /// @see https://svgwg.org/svg2-draft/text.html#TextRenderingOrder
      void PaintGlyphs(Span<const SVGTextPiece> pieces) noexcept
      {
        for (auto isSecond : {false, true})
        {
          ForEachAlike(
            pieces,
            [&](const SVGTextPiece &a, const SVGTextPiece &b)
            {
              auto type = PaintTypeAt(StyleOf(a), isSecond);
              return type == PaintTypeAt(StyleOf(b), isSecond)
                     && (type == css::computed::PaintType::Fill ? FillsAlike(a, b) : StrokesAlike(a, b));
            },
            [&](Span<const SVGTextPiece> alike)
            {
              const auto &box = BoxOf(alike.front());
              if (PaintTypeAt(*box.Style, isSecond) == css::computed::PaintType::Fill)
              {
                FillGlyphs(alike, box);
                return;
              }
              if (StrokeOf(box))
              {
                auto outline = Path {};
                for (const auto &piece : alike)
                {
                  outline.AddPath(_text.OutlineOf(piece), {});
                }
                Stroke(krys::move(outline), box);
              }
            });
        }
      }

      /// @brief Fills the glyphs of @p pieces as @p box has them filled.
      void FillGlyphs(Span<const SVGTextPiece> pieces, const SVGTextBox &box) noexcept
      {
        const auto &brush = FillOf(box);
        if (!brush)
        {
          return;
        }
        // Glyphs over others don't show through them.
        const auto *colour = std::get_if<Colour>(&*brush);
        auto alpha = FillOpacityOf(box) * (colour ? colour->AlphaAsFloat() : 1.f);
        if (!(alpha > 0))
        {
          return;
        }
        GraphicsContextStateSaver stateSaver(_context);
        if (alpha < 1)
        {
          _context.BeginTransparencyLayer(alpha);
        }
        _context.SetTextDrawingMode(TextDrawingMode::Fill);
        for (const auto &piece : pieces)
        {
          const auto &run = *piece.Run;
          const auto &fragment = _text.FragmentOf(run);
          auto glyphs = _text.GlyphsOf(run);
          auto transform = piece.Transform * glyphs.Transform;
          auto inverse = transform.Inverse();
          if (!inverse)
          {
            continue;
          }
          GraphicsContextStateSaver pieceStateSaver(_context);
          _context.ConcatTransform(transform);
          SetSVGFill(_context, colour ? SVGBrush(colour->OpaqueColour()) : *brush, *inverse);
          const auto &font = glyphs.CombinedFont ? *glyphs.CombinedFont : fragment.Style().GetFontCascade();
          _context.DrawText(font, fragment.Run(), glyphs.Origin, run.Characters[piece.First].Start,
                            run.Characters[piece.End - 1].End);
        }
        if (alpha < 1)
        {
          _context.EndTransparencyLayer();
        }
      }

      KRYS_NODISCARD float FillOpacityOf(const SVGTextBox &box) const noexcept
      {
        return _ink == SVGTextInk::Paint ? box.Style->FillOpacity().Value.Value : 1.f;
      }

      /// @brief Strokes @p path as @p box has it stroked, if it does.
      void Stroke(Path path, const SVGTextBox &box) noexcept
      {
        const auto &brush = StrokeOf(box);
        if (!brush || path.IsEmpty())
        {
          return;
        }
        GraphicsContextStateSaver stateSaver(_context);
        if (const auto &transform = box.Stroke.NonScalingTransform)
        {
          _context.ConcatTransform(*transform->Inverse());
          path.Transform(*transform);
        }
        _context.SetAlpha(_ink == SVGTextInk::Paint ? box.Style->StrokeOpacity().Value.Value : 1.f);
        SetSVGStroke(_context, *brush);
        layout::ApplySVGStroke(_context, box.Stroke, *box.Style);
        _context.StrokePath(path);
      }

      /// @brief Paints the @p flag lines of @p pieces, each with the fill and stroke of the box that gives it
      /// them.
      /// @see https://svgwg.org/svg2-draft/text.html#TextDecorationProperties
      void PaintLines(Span<const SVGTextPiece> pieces, SVGLineFlag flag) noexcept
      {
        _lines.ForEach(pieces, flag,
                       [&](const SVGTextBox &box, const Path &line)
                       {
                         for (auto isSecond : {false, true})
                         {
                           if (PaintTypeAt(*box.Style, isSecond) == css::computed::PaintType::Stroke)
                           {
                             Stroke(line, box);
                           }
                           else if (const auto &brush = FillOf(box); brush && !line.IsEmpty())
                           {
                             GraphicsContextStateSaver stateSaver(_context);
                             _context.SetAlpha(FillOpacityOf(box));
                             _context.SetFillRule(WindRule::NonZero);
                             SetSVGFill(_context, *brush);
                             _context.FillPath(line);
                           }
                         }
                       });
      }
    };

    /// @brief A rectangle around @p pieces of @p text and their lines and shadows, or if @p isClip, only what
    /// could be filled.
    KRYS_NODISCARD RectF SVGTextPiecesBounds(const SVGText &text, Span<const SVGTextPiece> pieces,
                                             bool isClip) noexcept
    {
      auto bounds = RectF {};
      auto stroked = [&](RectF rect, const SVGTextBox &box)
      {
        if (isClip || rect.IsEmpty() || box.Style->Stroke().IsNone())
        {
          return rect;
        }
        const auto &transform = box.Stroke.NonScalingTransform;
        auto outline = transform ? transform->MapRect(rect) : rect;
        outline.Inflate(SVGStrokeReach(box.Stroke, *box.Style));
        if (auto inverse = transform ? transform->Inverse() : AffineTransform {})
        {
          rect.Unite(inverse->MapRect(outline));
        }
        return rect;
      };
      auto add = [&](const RectF &rect, const css::ComputedStyle &style)
      {
        bounds.Unite(rect);
        for (const auto &shadow :
             isClip ? css::computed::TextShadow {css::keywords::None {}} : style.TextShadow())
        {
          auto cast = rect;
          cast.Inflate(static_cast<float>(css::computed::PaintingExtent(shadow, SVGTextZoom)));
          cast.Move(shadow.Location->x().ResolveZoom(SVGTextZoom),
                    shadow.Location->y().ResolveZoom(SVGTextZoom));
          bounds.Unite(cast);
        }
      };
      for (const auto &piece : pieces)
      {
        const auto &box = BoxOfSVGText(text, piece);
        add(stroked(text.InkBoundsOf(piece), box), *box.Style);
        // Its lines have its shadows.
        for (auto flag : {SVGLineFlag::Underline, SVGLineFlag::Overline, SVGLineFlag::LineThrough})
        {
          SVGTextLines(text).ForEach(Span(&piece, 1), flag,
                                     [&](const SVGTextBox &decorating, const Path &line)
                                     { add(stroked(line.FastBoundingRect(), decorating), *box.Style); });
        }
      }
      if (const auto &clip = pieces.front().Run->Clip)
      {
        bounds.Intersect(*clip);
      }
      return bounds;
    }

    /// @brief Calls @p visit with each element in @p fragment that has an outline of its own to paint with
    /// it.
    void ForEachOutlined(const SVGFragment &fragment, auto &&visit) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        if (IsSVGStackingContext(child))
        {
          continue;
        }
        if (child.ObjectBoundingBox && css::computed::HasOutline(child.GeneratingBox->Style()))
        {
          visit(child);
        }
        ForEachOutlined(child, visit);
      }
    }

    /// @brief Whether @p fragment's `clip-path` clips it.
    KRYS_NODISCARD bool IsSVGTextClipped(const SVGFragment &fragment) noexcept
    {
      return fragment.ClipShape || (fragment.References && fragment.References->Effects.ClipPath);
    }
  }

  void PaintSVGText(GraphicsContext &context, const SVGFragment &fragment, const FragmentPaintScope &scope,
                    float deviceScaleFactor) noexcept
  {
    // Its lines are of boxes of their own.
    if (!scope.PaintsText(*fragment.GeneratingBox))
    {
      return;
    }
    auto painter =
      SVGTextPainter(context, *fragment.TextPart.Text, &scope, deviceScaleFactor, SVGTextInk::Paint);
    auto highlights = SVGTextHighlights(*fragment.TextPart.Text, scope, fragment.NearestViewport);
    ForEachSVGTextPart(
      fragment, IsSVGStackingContext,
      [&](Span<const SVGTextPiece> pieces) { painter.PaintHighlighted(pieces, highlights); },
      [&](const SVGFragment &group) { PaintSVGFragment(context, group, scope, deviceScaleFactor); });
    ForEachOutlined(fragment,
                    [&](const SVGFragment &element)
                    {
                      if (scope.Paints(*element.GeneratingBox))
                      {
                        PaintSVGOutline(context, element, *element.ObjectBoundingBox, deviceScaleFactor);
                      }
                    });
    if (scope.Carets && !scope.Part && fragment.Type == layout::SVGFragmentType::Text)
    {
      for (const auto &caret : *scope.Carets)
      {
        if (caret.SVGText == fragment.TextPart.Text)
        {
          context.FillRect(caret.Rect, caret.Colour);
        }
      }
    }
  }

  RectF SVGTextInkBounds(const SVGFragment &fragment, const FragmentPaintScope &scope,
                         float deviceScaleFactor, SVGInnerOutlines outlines) noexcept
  {
    auto bounds = RectF {};
    auto unite = [&](const RectF &rect)
    {
      if (!rect.IsNaN())
      {
        bounds.Unite(rect);
      }
    };
    auto highlights = SVGTextHighlights(*fragment.TextPart.Text, scope, fragment.NearestViewport);
    ForEachSVGTextPart(
      fragment, IsSVGStackingContext,
      [&](Span<const SVGTextPiece> pieces)
      {
        for (const auto &part : highlights.Split(pieces))
        {
          unite(SVGTextPiecesBounds(*fragment.TextPart.Text, Span(&part.Piece, 1), false));
          if (!part.Backgrounds.empty())
          {
            for (const auto &character : Span(part.Piece.Run->Characters)
                                           .subspan(part.Piece.First, part.Piece.End - part.Piece.First))
            {
              unite(fragment.TextPart.Text->CellOf(*part.Piece.Run, character));
            }
          }
        }
      },
      [&](const SVGFragment &group)
      { unite(SVGInkBoundsInParent(group, scope, deviceScaleFactor, outlines)); });
    if (outlines == SVGInnerOutlines::Include)
    {
      ForEachOutlined(fragment,
                      [&](const SVGFragment &element)
                      {
                        auto outlined = *element.ObjectBoundingBox;
                        outlined.Inflate(SVGOutlineReach(element));
                        unite(outlined);
                      });
    }
    return bounds;
  }

  void FillSVGTextClip(GraphicsContext &context, const SVGFragment &fragment) noexcept
  {
    auto painter = SVGTextPainter(context, *fragment.TextPart.Text, nullptr, 1.f, SVGTextInk::Clip);
    ForEachSVGTextPart(
      fragment, IsSVGTextClipped, [&](Span<const SVGTextPiece> pieces) { painter.Paint(pieces); },
      [&](const SVGFragment &clipped) { FillSVGClippingShape(context, clipped); });
  }

  RectF SVGTextClipBounds(const SVGFragment &fragment) noexcept
  {
    auto bounds = RectF {};
    ForEachSVGTextPart(
      fragment, [](const SVGFragment &) { return false; }, [&](Span<const SVGTextPiece> pieces)
      { bounds.Unite(SVGTextPiecesBounds(*fragment.TextPart.Text, pieces, true)); },
      [](const SVGFragment &) {});
    return bounds;
  }
}
