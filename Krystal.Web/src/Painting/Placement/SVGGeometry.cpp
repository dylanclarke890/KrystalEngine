#include "Krystal.Web/Painting/Placement/SVGGeometry.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGTextFragment.hpp"
#include "Krystal.Web/BoxLayout/SVG/SVGLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/SVG/SVGInkBounds.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/SVGPathData.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace krys::web::painting
{
  namespace
  {
    /// @brief Whether @p point is so far from @p box that nothing in it can be there, whatever rounding took
    /// off it.
    KRYS_NODISCARD bool IsOutside(RectF box, PointF point) noexcept
    {
      constexpr auto Rounding = .01f;
      box.Inflate(Rounding);
      return point.X() < box.X() || point.X() > box.MaxX() || point.Y() < box.Y() || point.Y() > box.MaxY();
    }
  }

  const layout::SVGFragment *SVGFragmentOf(const FragmentPlacement &placement,
                                           const Element &element) noexcept
  {
    auto fragments = placement.FragmentsOf(element);
    if (fragments.empty())
    {
      return nullptr;
    }
    const auto &first = fragments.front();
    if (first.SVG)
    {
      return first.SVG;
    }
    return first.IsBox() && first.Fragment->SVG ? &first.Fragment->SVG->Content : nullptr;
  }

  AffineTransform SVGLocalTransformOf(const layout::SVGFragment &fragment) noexcept
  {
    if (fragment.Type == layout::SVGFragmentType::Viewport)
    {
      return fragment.ViewportTransform;
    }
    auto transform = fragment.Transform;
    transform.Translate(-fragment.UseOffset.X(), -fragment.UseOffset.Y());
    return transform;
  }

  Path SVGShapePathOf(const layout::SVGFragment &fragment, const SVGElement &element) noexcept
  {
    return PathFromShape(element, &fragment.GeneratingBox->Style(),
                         svg::LengthContext(&element, fragment.NearestViewport));
  }

  bool IsPointInSVGFill(const layout::SVGFragment &fragment, const SVGElement &element, PointF point) noexcept
  {
    const auto rule = css::ConvertToPlatform(fragment.GeneratingBox->Style().FillRule());
    if (!fragment.ObjectBoundingBox)
    {
      return SVGShapePathOf(fragment, element).Contains(point, rule);
    }
    return !IsOutside(*fragment.ObjectBoundingBox, point)
           && layout::SVGShapePath(fragment).Contains(point, rule);
  }

  bool IsPointInSVGStroke(const layout::SVGFragment &fragment, const SVGElement &element, PointF point,
                          bool requiresPaint) noexcept
  {
    const auto &style = fragment.GeneratingBox->Style();
    const auto &stroke = fragment.Shape.Stroke;
    if ((style.Stroke().IsNone() && requiresPaint) || stroke.Width <= 0)
    {
      return false;
    }
    if (stroke.NonScalingTransform)
    {
      point = stroke.NonScalingTransform->MapPoint(point);
    }
    // Dots aren't always in its bounding box.
    if (fragment.ObjectBoundingBox && fragment.Shape.ZeroLengthSubpaths.empty())
    {
      auto bounds = stroke.NonScalingTransform
                      ? stroke.NonScalingTransform->MapRect(*fragment.ObjectBoundingBox)
                      : *fragment.ObjectBoundingBox;
      bounds.Inflate(SVGShapeStrokeReach(fragment));
      if (IsOutside(bounds, point))
      {
        return false;
      }
    }
    // Dashes go by where it starts, which the shape's own path has.
    auto path = fragment.ObjectBoundingBox && stroke.Dashes.empty() ? layout::SVGShapePath(fragment)
                                                                    : SVGShapePathOf(fragment, element);
    if (stroke.NonScalingTransform)
    {
      path.Transform(*stroke.NonScalingTransform);
    }
    return path.StrokeContains(point, [&](GraphicsContext &context)
                               { layout::ApplySVGStroke(context, stroke, style); });
  }

  SVGTextCharacters::SVGTextCharacters(const layout::SVGFragment *fragment) noexcept
      : _text(fragment ? fragment->TextPart.Text : nullptr)
  {
    if (!_text)
    {
      return;
    }
    for (auto index = fragment->TextPart.FirstRun; index < fragment->TextPart.EndRun; ++index)
    {
      const auto &run = _text->Runs[index];
      for (const auto &character : run.Characters)
      {
        // An ellipsis isn't in the content.
        if (!character.IsEllipsis && character.End > character.Start)
        {
          _characters.push_back({&run, &character, _count});
          _count += character.End - character.Start;
        }
      }
    }
  }

  const SVGTextCharacters::Placed &SVGTextCharacters::CharacterAt(uint32 index) const noexcept
  {
    krys_debug_assert(index < _count);
    return *std::prev(std::ranges::upper_bound(_characters, index, {}, &Placed::Index));
  }

  float SVGTextCharacters::LengthOf(uint32 start, uint32 count) const noexcept
  {
    auto length = 0.f;
    for (const auto &[run, character, index] : _characters)
    {
      if (index + (character->End - character->Start) > start && index < start + count)
      {
        length += character->Width / _text->Zoom;
      }
    }
    return length;
  }

  PointF SVGTextCharacters::StartOf(uint32 index) const noexcept
  {
    return CharacterAt(index).Character->Position;
  }

  PointF SVGTextCharacters::EndOf(uint32 index) const noexcept
  {
    const auto &[run, character, first] = CharacterAt(index);
    auto advance = character->Width * character->Stretch / _text->Zoom;
    if (_text->FragmentOf(*run).Direction == text::TextDirection::RTL)
    {
      advance = -advance;
    }
    auto angle =
      (character->Angle + layout::SVGLineAngle(_text->Block.GeneratingBox->Style().GetWritingMode()))
      * std::numbers::pi_v<float> / 180.f;
    return character->Position + SizeF(advance * std::cos(angle), advance * std::sin(angle));
  }

  float SVGTextCharacters::RotationOf(uint32 index) const noexcept
  {
    return CharacterAt(index).Character->Angle
           + layout::SVGLineAngle(_text->Block.GeneratingBox->Style().GetWritingMode());
  }

  RectF SVGTextCharacters::ExtentOf(uint32 index) const noexcept
  {
    const auto &placed = CharacterAt(index);
    return _text->CellOf(*placed.Run, *placed.Character);
  }

  Maybe<uint32> SVGTextCharacters::At(PointF point) const noexcept
  {
    // The last one, which is drawn over the others.
    for (auto it = _characters.rbegin(); it != _characters.rend(); ++it)
    {
      auto toText = _text->TransformOf(*it->Run, *it->Character).Inverse();
      if (it->Character->IsHidden || !toText)
      {
        continue;
      }
      const auto &metrics = _text->FragmentOf(*it->Run).Style().MetricsOfPrimaryFont();
      auto cell =
        RectF(it->Character->Left, -metrics.Ascent, it->Character->Width, metrics.Ascent + metrics.Descent);
      if (cell.Contains(toText->MapPoint(point)))
      {
        return it->Index;
      }
    }
    return null;
  }
}
