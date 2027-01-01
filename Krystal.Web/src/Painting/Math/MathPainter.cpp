#include "Krystal.Web/Painting/Math/MathPainter.hpp"
#include "Krystal.Web/BoxLayout/Fragments/MathFragment.hpp"
#include "Krystal.Web/BoxLayout/Math/MathLayout.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRoundedRect.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/MathML/Elements/MathMLMencloseElement.hpp"
#include <numbers>

namespace krys::web::painting
{
  namespace
  {
    void SetUpMathStroke(GraphicsContext &context, const css::ComputedStyle &style,
                         LayoutUnit thickness) noexcept
    {
      context.SetStrokeThickness(thickness);
      context.SetLineStyle(LineStyle::Solid);
      context.SetStrokeColor(style.ColorResolvingCurrentColor(css::PropertyId::Color));
    }
  }

  void PaintMathDrawing(GraphicsContext &context, const css::ComputedStyle &style,
                        const layout::MathDrawing &drawing, LayoutPoint offset,
                        float deviceScaleFactor) noexcept
  {
    if (drawing.Operator)
    {
      auto glyphs = *drawing.Operator;
      auto position = offset + drawing.OperatorOffset;
      // An assembly's parts are clipped where they join, and nowhere else.
      auto painted = LayoutRect(position, LayoutSize(glyphs.Width(), glyphs.Ascent() + glyphs.Descent()));
      painted.Inflate(glyphs.Width() + LayoutUnit(style.GetFontCascade().Size()));
      glyphs.Paint(style, context, painted, position, deviceScaleFactor);
    }
    if (drawing.Rule)
    {
      GraphicsContextStateSaver stateSaver(context);
      SetUpMathStroke(context, style, drawing.Rule->Thickness);
      auto start = offset + drawing.Rule->Start;
      if (drawing.Rule->SnapsToPixels)
      {
        auto snappedStart = RoundPointToDevicePixels(start, deviceScaleFactor);
        auto end = RoundPointToDevicePixels(
          LayoutPoint(LayoutUnit(snappedStart.X()) + drawing.Rule->Length, LayoutUnit(snappedStart.Y())),
          deviceScaleFactor);
        context.DrawLine(snappedStart, end);
      }
      else
      {
        context.DrawLine(start, start + LayoutSize(drawing.Rule->Length, 0_lu));
      }
    }
  }

  LayoutRect MathDrawingBounds(const css::ComputedStyle &style, const layout::MathDrawing &drawing) noexcept
  {
    auto bounds = LayoutRect {};
    if (drawing.Operator)
    {
      const auto &glyphs = *drawing.Operator;
      auto painted =
        LayoutRect(drawing.OperatorOffset, LayoutSize(glyphs.Width(), glyphs.Ascent() + glyphs.Descent()));
      // As far as an assembly's clip, which is further than a glyph reaches past its advance.
      painted.Inflate(glyphs.Width() + LayoutUnit(style.GetFontCascade().Size()));
      bounds.Unite(painted);
    }
    if (drawing.Rule)
    {
      auto painted = LayoutRect(drawing.Rule->Start, LayoutSize(drawing.Rule->Length, 0_lu));
      // Its ends and its thickness may be snapped to pixels.
      painted.Inflate(drawing.Rule->Thickness + 1_lu);
      bounds.Unite(painted);
    }
    if (drawing.EnclosedRect)
    {
      auto painted = *drawing.EnclosedRect;
      const auto thickness = layout::MencloseRuleThickness(style);
      // A long division's curve reaches furthest of the lines, and a circle goes around the corners.
      const auto lines = (layout::MathLongDivisionSpace + 1) * thickness;
      painted.InflateX(std::max(lines, painted.Width() / 4 + thickness));
      painted.InflateY(std::max(lines, painted.Height() / 4 + thickness));
      bounds.Unite(painted);
    }
    return bounds;
  }

  void PaintMencloseNotations(GraphicsContext &context, MathMLMencloseElement &element,
                              const css::ComputedStyle &style, const LayoutRect &content) noexcept
  {
    using Notation = MathMLMencloseElement::MencloseNotationFlag;
    auto thickness = layout::MencloseRuleThickness(style);
    GraphicsContextStateSaver stateSaver(context);
    SetUpMathStroke(context, style, thickness);
    context.SetFillColor(Colour::transparentBlack);

    auto drawLine = [&](bool applies, LayoutUnit startX, LayoutUnit startY, LayoutUnit endX, LayoutUnit endY)
    {
      if (applies)
      {
        // As a path, like the other notations, rather than a line, which is snapped its own way.
        Path line;
        line.MoveTo(LayoutPoint(startX, startY));
        line.AddLineTo(LayoutPoint(endX, endY));
        context.StrokePath(line);
      }
    };
    auto has = [&](Notation notation)
    {
      return element.HasNotation(notation);
    };
    // A side's line is three thicknesses away from the content, and reaches four past it along its own axis.
    auto away = 7 * thickness / 2;
    auto reach = 4 * thickness;
    drawLine(has(Notation::Left), content.X() - away, content.Y() - reach, content.X() - away,
             content.MaxY() + reach);
    drawLine(has(Notation::Right), content.MaxX() + away, content.Y() - reach, content.MaxX() + away,
             content.MaxY() + reach);
    auto middleX = content.X() + (content.Width() - thickness) / 2;
    drawLine(has(Notation::VerticalStrike), middleX, content.Y(), middleX, content.MaxY());
    drawLine(has(Notation::Top), content.X() - reach, content.Y() - away, content.MaxX() + reach,
             content.Y() - away);
    drawLine(has(Notation::Bottom), content.X() - reach, content.MaxY() + away, content.MaxX() + reach,
             content.MaxY() + away);
    auto middleY = content.Y() + (content.Height() - thickness) / 2;
    drawLine(has(Notation::HorizontalStrike), content.X(), middleY, content.MaxX(), middleY);
    drawLine(has(Notation::UpDiagonalStrike), content.X(), content.MaxY(), content.MaxX(), content.Y());
    drawLine(has(Notation::DownDiagonalStrike), content.X(), content.Y(), content.MaxX(), content.MaxY());

    if (has(Notation::RoundedBox))
    {
      auto radius = LayoutSize(3 * thickness, 3 * thickness);
      LayoutRoundedRect box(content, LayoutRoundedRect::Radii(radius, radius, radius, radius));
      box.Inflate(away);
      Path path;
      path.AddRoundedRect(box);
      context.StrokePath(path);
    }

    if (has(Notation::LongDiv))
    {
      // The bar over the content, and a curve down its left side in place of a parenthesis.
      auto curve = layout::MathLongDivisionSpace * thickness;
      auto top = content.Y() - away;
      auto bottom = content.MaxY() + away;
      auto left = content.X() - curve + thickness / 2;
      Path path;
      path.MoveTo(LayoutPoint(content.MaxX() + reach, top));
      path.AddLineTo(LayoutPoint(left, top));
      path.AddQuadCurveTo(LayoutPoint(left + curve, (top + bottom) / 2), LayoutPoint(left, bottom));
      context.StrokePath(path);
    }

    if (has(Notation::Circle))
    {
      auto width = LayoutUnit(content.Width() * std::numbers::sqrt2_v<float> + thickness);
      auto height = LayoutUnit(content.Height() * std::numbers::sqrt2_v<float> + thickness);
      Path path;
      path.AddEllipseInRect(LayoutRect(content.X() - (width - content.Width()) / 2,
                                       content.Y() - (height - content.Height()) / 2, width, height));
      context.StrokePath(path);
    }
  }
}
