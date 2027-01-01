#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Text/CharacterProperties.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeFonts.hpp"
#include "Krystal.Web/Graphics/TextRuns/GlyphRun.hpp"
#include "Krystal.Web/Graphics/TextRuns/ShapedTextCache.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    /// @brief Whether @p font's glyphs are drawn: a font standing in for a loading web font is only drawn
    /// when it's visible, or when the caller asked for the fallback.
    KRYS_NODISCARD bool IsDrawn(const Font &font, FontCascade::CustomFontNotReadyAction action) noexcept
    {
      return !font.IsInterstitial() || font.GetVisibility() == FontVisibility::Visible
             || action == FontCascade::CustomFontNotReadyAction::UseFallbackIfFontNotReady;
    }

    /// @brief How far the middle of @p glyph's ink is along the line from its origin.
    KRYS_NODISCARD float GlyphMiddle(const Font &font, text::Glyph glyph) noexcept
    {
      const RectF bounds = font.BoundsForGlyph(glyph);
      return bounds.X() + bounds.Width() / 2;
    }

    KRYS_NODISCARD float GlyphMiddleAt(const GlyphBuffer &glyphs, uint32 index) noexcept
    {
      return GlyphMiddle(glyphs.FontAt(index), glyphs.GlyphAt(index));
    }

    /// @brief Calls @p visit with the font of each of @p glyphs that's drawn, it, and where that is when
    /// they're drawn at @p pen.
    void ForEachDrawnGlyph(GlyphBuffer glyphs, PointF pen, auto &&visit) noexcept
    {
      glyphs.Flatten();
      pen += glyphs.InitialAdvance();
      for (uint32 i = 0; i < glyphs.Size(); ++i)
      {
        const auto &font = glyphs.FontAt(i);
        if (IsDrawn(font, FontCascade::CustomFontNotReadyAction::DoNotPaintIfFontNotReady))
        {
          visit(font, glyphs.GlyphAt(i), pen);
        }
        pen += glyphs.AdvanceAt(i);
      }
    }

    /// @brief Whether a decoration line is drawn through the glyph at @p index rather than around its ink:
    /// CJK characters, whose ink a skipped line would leave in pieces.
    // FIXME: The spec leaves this to the user agent style sheet, by language.
    KRYS_NODISCARD bool IsDecoratedThrough(const TextRun &run, const GlyphBuffer &glyphs,
                                           uint32 index) noexcept
    {
      const auto offset = glyphs.UncheckedStringOffsetAt(index);
      if (offset < 0 || static_cast<uint32>(offset) >= run.Length())
      {
        return false;
      }
      const char32 character =
        text::DecodeUTF8(Span<const char8> {run.Text}.subspan(static_cast<size_t>(offset))).CodePoint;
      // The Ideographic property leaves out kana and Hangul, so the blocks are used.
      return text::IsInCJKBlock(character);
    }

    /// @brief The leftmost and rightmost points where a glyph's outline crosses or lies between two
    /// horizontal lines, its curves taken as the lines between their end points.
    class InkBetweenLines
    {
    private:
      float _top;
      float _bottom;
      PointF _contourStart;
      PointF _current;

    public:
      float MinX;
      float MaxX;

      /// @brief Ink between @p top and @p bottom, starting with none: `MinX` from @p right, `MaxX` from
      /// @p left.
      InkBetweenLines(float top, float bottom, float left, float right) noexcept
          : _top(top), _bottom(bottom), MinX(right), MaxX(left)
      {
      }

      KRYS_NODISCARD bool Found() const noexcept
      {
        return MinX < MaxX;
      }

      void Add(const PathSegment &segment) noexcept
      {
        if (segment.Verb == PathVerb::Close)
        {
          LineTo(_contourStart);
          return;
        }
        // A curve's ink is taken from the line to its end point.
        const auto end = segment.Points.back();
        if (segment.Verb == PathVerb::MoveTo)
        {
          _contourStart = _current = {end.x, end.y};
          return;
        }
        LineTo({end.x, end.y});
      }

    private:
      void Include(float x) noexcept
      {
        MinX = std::min(MinX, x);
        MaxX = std::max(MaxX, x);
      }

      /// @brief Where the line from @p a to @p b crosses the horizontal line at @p y, if it does.
      KRYS_NODISCARD static Maybe<float> Crossing(float y, PointF a, PointF b) noexcept
      {
        if ((a.Y() < y && b.Y() > y) || (a.Y() > y && b.Y() < y))
        {
          return a.X() + (y - a.Y()) * (b.X() - a.X()) / (b.Y() - a.Y());
        }
        return null;
      }

      void LineTo(PointF point) noexcept
      {
        for (const float y : {_top, _bottom})
        {
          if (const auto x = Crossing(y, _current, point))
          {
            Include(*x);
          }
        }
        const float currentY = _current.Y();
        if ((currentY >= _top && currentY <= _bottom) || (currentY <= _top && currentY >= _bottom))
        {
          Include(_current.X());
        }
        _current = point;
      }
    };
  }

  SizeF FontCascade::DrawText(GraphicsContext &context, const TextRun &run, const PointF &point, uint32 from,
                              Maybe<uint32> to,
                              CustomFontNotReadyAction customFontNotReadyAction) const noexcept
  {
    auto key = ShapedTextCache::Key {run, from, to.value_or(run.Length()), _letterSpacing, _wordSpacing};
    if (!run.AllowTabs())
    {
      // Only tabs depend on it.
      key.Run.XPos = 0;
    }
    auto &cache = EnsureFonts().ShapedText();
    const auto *shaped = cache.Find(key);
    if (!shaped)
    {
      auto glyphs = LayoutText(GetCodePath(run, from, to), run, from, key.To);
      glyphs.Flatten();
      shaped = &cache.Add(key, glyphs);
    }
    if (shaped->Runs.empty())
    {
      return SizeF();
    }
    // Each run of glyphs in one font is drawn from where its first glyph is.
    auto pen = point + shaped->InitialAdvance;
    const auto start = pen;
    for (const auto &glyphs : shaped->Runs)
    {
      if (IsDrawn(*glyphs->GetFont(), customFontNotReadyAction))
      {
        context.DrawGlyphRun(*glyphs, pen);
      }
      for (const auto &advance : glyphs->Advances())
      {
        pen += advance;
      }
    }
    return {pen.X() - point.X(), start.Y() - point.Y()};
  }

  void FontCascade::DrawGlyphBuffer(GraphicsContext &context, const GlyphBuffer &glyphs, PointF &point,
                                    CustomFontNotReadyAction customFontNotReadyAction) const noexcept
  {
    krys_debug_assert(glyphs.IsFlattened());
    if (glyphs.IsEmpty())
    {
      return;
    }

    // Each run of glyphs in one font is drawn from where its first glyph is.
    PointF runStart = point;
    uint32 runFirst = 0;
    const auto drawRun = [&](uint32 end)
    {
      const auto &font = glyphs.FontAt(runFirst);
      if (IsDrawn(font, customFontNotReadyAction))
      {
        const uint32 count = end - runFirst;
        context.DrawGlyphs(font, glyphs.Glyphs(runFirst, count), glyphs.Advances(runFirst, count), runStart);
      }
    };
    float x = point.X() + glyphs.AdvanceAt(0).Width();
    float y = point.Y() + glyphs.AdvanceAt(0).Height();
    for (uint32 i = 1; i < glyphs.Size(); ++i)
    {
      if (&glyphs.FontAt(i) != &glyphs.FontAt(runFirst))
      {
        drawRun(i);
        runFirst = i;
        runStart = PointF(x, y);
      }
      x += glyphs.AdvanceAt(i).Width();
      y += glyphs.AdvanceAt(i).Height();
    }
    drawRun(glyphs.Size());
    point.SetX(x);
  }

  Path FontCascade::OutlineOf(const TextRun &run, const PointF &point, uint32 from,
                              Maybe<uint32> to) const noexcept
  {
    Path outline;
    ForEachDrawnGlyph(LayoutText(GetCodePath(run, from, to), run, from, to.value_or(run.Length())), point,
                      [&](const Font &font, text::Glyph glyph, PointF pen)
                      {
                        auto transform = AffineTransform::CreateTranslation(ToSizeF(pen));
                        if (font.Instance().Orientation == FontOrientation::Vertical)
                        {
                          // It's upright on a line that runs down.
                          transform.Rotate(-90);
                          transform.Translate(ToSizeF(font.UprightGlyphOrigin(glyph)));
                        }
                        outline.AddPath(font.PathForGlyph(glyph), transform);
                      });
    return outline;
  }

  RectF FontCascade::InkBoundsOf(const TextRun &run, const PointF &point, uint32 from,
                                 Maybe<uint32> to) const noexcept
  {
    RectF bounds;
    ForEachDrawnGlyph(LayoutText(GetCodePath(run, from, to), run, from, to.value_or(run.Length())), point,
                      [&](const Font &font, text::Glyph glyph, PointF pen)
                      {
                        auto ink = font.BoundsForGlyph(glyph);
                        ink.MoveBy(pen);
                        bounds.Unite(ink);
                      });
    return bounds;
  }

  void FontCascade::DrawEmphasisMarks(GraphicsContext &context, const TextRun &run, const StringAtom &mark,
                                      const PointF &point, uint32 from, Maybe<uint32> to) const noexcept
  {
    if (IsLoadingCustomFonts())
    {
      return;
    }
    auto glyphs =
      LayoutText(GetCodePath(run, from, to), run, from, to.value_or(run.Length()), ForEmphasis::Yes);
    glyphs.Flatten();
    if (glyphs.IsEmpty())
    {
      return;
    }
    const auto markGlyph = EmphasisMarkGlyph(mark);
    if (!markGlyph || !markGlyph->Font)
    {
      return;
    }

    // A mark is centred over each glyph that's drawn, and a space stands in over the rest. Each mark's
    // advance takes it from the middle of one glyph to the middle of the next.
    // FIXME: The glyphs' initial advance; complex scripts, where a mark per glyph isn't right.
    const Font &markFont = *markGlyph->Font;
    const auto markFor = [&](uint32 index)
    {
      const auto glyph = glyphs.GlyphAt(index);
      return glyph && glyph != DeletedGlyph ? markGlyph->Glyph : markFont.SpaceGlyph();
    };
    GlyphBuffer marks;
    float middle = GlyphMiddleAt(glyphs, 0);
    for (uint32 i = 0; i + 1 < glyphs.Size(); ++i)
    {
      const float nextMiddle = GlyphMiddleAt(glyphs, i + 1);
      marks.Add(markFor(i), markFont, glyphs.AdvanceAt(i).Width() - middle + nextMiddle);
      middle = nextMiddle;
    }
    marks.Add(markFor(glyphs.Size() - 1), markFont, 0);

    const PointF start = point + glyphs.InitialAdvance();
    PointF markStart(start.X() + GlyphMiddleAt(glyphs, 0) - GlyphMiddle(markFont, markGlyph->Glyph),
                     start.Y());
    DrawGlyphBuffer(context, marks, markStart, CustomFontNotReadyAction::DoNotPaintIfFontNotReady);
  }

  void FontCascade::DrawEmphasisMark(GraphicsContext &context, const StringAtom &mark,
                                     const PointF &point) const noexcept
  {
    const auto markGlyph = IsLoadingCustomFonts() ? null : EmphasisMarkGlyph(mark);
    if (!markGlyph || !markGlyph->Font)
    {
      return;
    }
    const Font &markFont = *markGlyph->Font;
    GlyphBuffer marks;
    marks.Add(markGlyph->Glyph, markFont, 0);
    auto start = point - SizeF(GlyphMiddle(markFont, markGlyph->Glyph), 0);
    DrawGlyphBuffer(context, marks, start, CustomFontNotReadyAction::DoNotPaintIfFontNotReady);
  }

  List<SegmentF> FontCascade::LineSegmentsForIntersectionsWithRect(const TextRun &run,
                                                                   const PointF &textOrigin,
                                                                   const RectF &lineExtents) const noexcept
  {
    List<SegmentF> segments;
    if (IsLoadingCustomFonts())
    {
      return segments;
    }
    const auto glyphs = LayoutText(GetCodePath(run), run, 0, run.Length());

    // Each glyph's outline, moved to where it's drawn, against the line's top and bottom edges.
    auto origin = textOrigin + glyphs.InitialAdvance();
    for (uint32 i = 0; i < glyphs.Size(); ++i)
    {
      if (!IsDecoratedThrough(run, glyphs, i))
      {
        Path outline = glyphs.FontAt(i).PathForGlyph(glyphs.GlyphAt(i));
        outline.Transform(AffineTransform::CreateTranslation(ToSizeF(origin)));
        InkBetweenLines ink(lineExtents.Y(), lineExtents.MaxY(), lineExtents.X(), lineExtents.MaxX());
        for (const auto &segment : outline.PaintPath().Segments())
        {
          ink.Add(segment);
        }
        if (ink.Found())
        {
          segments.push_back({ink.MinX - lineExtents.X(), ink.MaxX - lineExtents.X()});
        }
      }
      origin += glyphs.AdvanceAt(i);
    }
    return segments;
  }
}
