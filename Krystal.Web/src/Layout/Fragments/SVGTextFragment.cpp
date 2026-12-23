#include "Krystal.Web/Layout/Fragments/SVGTextFragment.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/Rendering/Painting/TextPainter.hpp"
#include "Krystal.Web/Rendering/RenderCombineText.hpp"
#include <cmath>

namespace krys::web::layout
{
  namespace
  {
    /// @brief Whether @p a and @p b put text in the same place, to within a sixty-fourth of the units it's
    /// laid out in, of which there are @p zoom to a user unit.
    KRYS_NODISCARD bool PlacesSVGTextAlike(const AffineTransform &a, const AffineTransform &b,
                                           float zoom) noexcept
    {
      auto areClose = [](double x, double y, double tolerance)
      {
        return std::abs(x - y) <= tolerance;
      };
      constexpr auto turnTolerance = 1e-6;
      auto shiftTolerance = 1 / (64.0 * zoom);
      return areClose(a.A(), b.A(), turnTolerance) && areClose(a.B(), b.B(), turnTolerance)
             && areClose(a.C(), b.C(), turnTolerance) && areClose(a.D(), b.D(), turnTolerance)
             && areClose(a.E(), b.E(), shiftTolerance) && areClose(a.F(), b.F(), shiftTolerance);
    }
  }

  float SVGLineAngle(WritingMode writingMode) noexcept
  {
    return writingMode.IsHorizontal() ? 0.f : writingMode.IsLineOverLeft() ? -90.f : 90.f;
  }

  AffineTransform SVGText::TransformOf(const SVGTextRun &run,
                                       const SVGTextCharacter &character) const noexcept
  {
    auto isRightToLeft = FragmentOf(run).Direction == krys::text::TextDirection::RTL;
    auto transform = AffineTransform::CreateTranslation(ToSizeF(character.Position));
    transform.Rotate(character.Angle + SVGLineAngle(Block.GeneratingBox->Style().GetWritingMode()));
    transform.Translate(0, Boxes[run.Box].Baseline);
    transform.Scale(character.Stretch / Zoom, 1 / Zoom);
    transform.Translate(-(character.Left + (isRightToLeft ? character.Width : 0.f)), 0);
    return transform;
  }

  RectF SVGText::CellOf(const SVGTextRun &run, const SVGTextCharacter &character) const noexcept
  {
    const auto &metrics = FragmentOf(run).Style().MetricsOfPrimaryFont();
    return TransformOf(run, character)
      .MapRect(RectF(character.Left, -metrics.Ascent, character.Width, metrics.Ascent + metrics.Descent));
  }

  List<SVGTextPiece> SVGText::PiecesOf(const SVGTextRun &run) const noexcept
  {
    List<SVGTextPiece> pieces;
    for (size_t index = 0; index < run.Characters.size(); ++index)
    {
      const auto &character = run.Characters[index];
      auto transform = TransformOf(run, character);
      if (character.IsHidden || character.IsTruncated || !transform.IsInvertible())
      {
        continue;
      }
      if (!pieces.empty() && pieces.back().End == index
          && character.Chunk == run.Characters[pieces.back().First].Chunk
          && PlacesSVGTextAlike(pieces.back().Transform, transform, Zoom))
      {
        ++pieces.back().End;
        continue;
      }
      pieces.push_back({&run, index, index + 1, transform});
    }
    return pieces;
  }

  SVGTextGlyphs SVGText::GlyphsOf(const SVGTextRun &run) const noexcept
  {
    const auto &fragment = FragmentOf(run);
    const auto &textBox = Downcast<InlineTextBox>(*fragment.GeneratingBox);
    if (!textBox.IsCombined())
    {
      return {};
    }
    // It's upright, not turned with the line, in the middle of its cell.
    const auto &style = fragment.Style();
    const auto &font = style.GetFontCascade();
    const auto &metrics = style.MetricsOfPrimaryFont();
    auto combined = CombineText(style, textBox.Content());
    auto cell =
      RectF(0, -metrics.Ascent, fragment.LineRight - fragment.LineLeft, metrics.Ascent + metrics.Descent);
    auto glyphs = SVGTextGlyphs {
      .CombinedFont = CreateUnique<FontCascade>(FontCascadeDescription {combined.Description}, font),
      .Transform = Rotation(cell, RotationDirection::Counterclockwise),
      .Origin = CombinedTextOrigin(combined, cell)};
    glyphs.CombinedFont->Update(ShareRefPtr(font.GetFontSelector()));
    glyphs.Transform.Translate(glyphs.Origin.X(), 0);
    glyphs.Transform.Scale(combined.HorizontalScale, 1);
    glyphs.Transform.Translate(-glyphs.Origin.X(), 0);
    return glyphs;
  }

  Path SVGText::OutlineOf(const SVGTextPiece &piece) const noexcept
  {
    const auto &run = *piece.Run;
    const auto &fragment = FragmentOf(run);
    auto glyphs = GlyphsOf(run);
    const auto &font = glyphs.CombinedFont ? *glyphs.CombinedFont : fragment.Style().GetFontCascade();
    auto outline = font.OutlineOf(fragment.Run(), glyphs.Origin, run.Characters[piece.First].Start,
                                  run.Characters[piece.End - 1].End);
    outline.Transform(piece.Transform * glyphs.Transform);
    return outline;
  }

  RectF SVGText::InkBoundsOf(const SVGTextPiece &piece) const noexcept
  {
    const auto &run = *piece.Run;
    const auto &fragment = FragmentOf(run);
    auto glyphs = GlyphsOf(run);
    const auto &font = glyphs.CombinedFont ? *glyphs.CombinedFont : fragment.Style().GetFontCascade();
    return (piece.Transform * glyphs.Transform)
      .MapRect(font.InkBoundsOf(fragment.Run(), glyphs.Origin, run.Characters[piece.First].Start,
                                run.Characters[piece.End - 1].End));
  }
}
