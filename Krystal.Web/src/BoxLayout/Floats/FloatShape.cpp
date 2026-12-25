#include "Krystal.Web/BoxLayout/Floats/FloatShape.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/BasicShape.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/ShapeOutside.hpp"
#include "Krystal.Web/CSS/Values/Used/WidthAndHeight.hpp"
#include "Krystal.Web/CSS/Values/Used/XAndY.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRoundedRect.hpp"
#include "Krystal.Web/Rendering/Shapes/BoxLayoutShape.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::layout
{
  namespace
  {
    /// @brief Turns a float's shape from physical coordinates into those of the flow it's in.
    class FloatShapeMapper final
    {
    private:
      WritingMode _writingMode;
      SizeF _borderBox;
      float _margin;

    public:
      FloatShapeMapper(WritingMode writingMode, const SizeF &borderBox, float margin) noexcept
          : _writingMode(writingMode), _borderBox(borderBox), _margin(margin)
      {
      }

      KRYS_NODISCARD PointF Map(const PointF &point) const noexcept
      {
        if (_writingMode.IsHorizontal())
        {
          return {point.X(), _writingMode.IsBlockFlipped() ? _borderBox.Height() - point.Y() : point.Y()};
        }
        return {_writingMode.IsLogicalLeftLineLeft() ? point.Y() : _borderBox.Height() - point.Y(),
                _writingMode.IsBlockFlipped() ? _borderBox.Width() - point.X() : point.X()};
      }

      KRYS_NODISCARD SizeF Map(const SizeF &size) const noexcept
      {
        return _writingMode.IsHorizontal() ? size : size.TransposedSize();
      }

      KRYS_NODISCARD Ref<const LayoutShape> Ellipse(const PointF &center, const SizeF &radii) const noexcept
      {
        return LayoutShape::CreateEllipse(Map(center), Map(radii), _margin);
      }

      KRYS_NODISCARD Ref<const LayoutShape> Rounded(const RoundedRect &rounded) const noexcept
      {
        const auto &rect = rounded.Rect();
        auto start = Map(PointF(rect.X(), rect.Y()));
        auto end = Map(PointF(rect.MaxX(), rect.MaxY()));
        auto mapped = RectF(std::min(start.X(), end.X()), std::min(start.Y(), end.Y()),
                            std::abs(end.X() - start.X()), std::abs(end.Y() - start.Y()));
        if (!rounded.IsRounded() || mapped.IsEmpty())
        {
          return LayoutShape::CreateRoundedRect(RoundedRect {mapped, {}}, _margin);
        }
        // Each corner's radii go with it.
        SizeF topLeft, topRight, bottomLeft, bottomRight;
        auto mapCorner = [&](float x, float y, const SizeF &radii)
        {
          auto corner = Map(PointF(x, y));
          auto isLeft = corner.X() < mapped.X() + mapped.Width() / 2;
          auto isTop = corner.Y() < mapped.Y() + mapped.Height() / 2;
          (isTop ? isLeft ? topLeft : topRight : isLeft ? bottomLeft : bottomRight) = Map(radii);
        };
        const auto &radii = rounded.GetRadii();
        mapCorner(rect.X(), rect.Y(), radii.TopLeft());
        mapCorner(rect.MaxX(), rect.Y(), radii.TopRight());
        mapCorner(rect.X(), rect.MaxY(), radii.BottomLeft());
        mapCorner(rect.MaxX(), rect.MaxY(), radii.BottomRight());
        return LayoutShape::CreateRoundedRect(
          RoundedRect {mapped, RoundedRect::Radii(topLeft, topRight, bottomLeft, bottomRight)}, _margin);
      }

      KRYS_NODISCARD Ref<const LayoutShape> Polygon(List<PointF> vertices) const noexcept
      {
        for (auto &vertex : vertices)
        {
          vertex = Map(vertex);
        }
        return LayoutShape::CreatePolygon(krys::move(vertices), _margin);
      }
    };

    /// @brief @p basicShape in @p referenceBox, both in physical coordinates, mapped by @p mapper.
    KRYS_NODISCARD Ref<const LayoutShape> MakeBasicFloatShape(const css::computed::BasicShape &basicShape,
                                                              const RectF &referenceBox, css::ZoomFactor zoom,
                                                              const FloatShapeMapper &mapper) noexcept
    {
      auto size = referenceBox.Size();
      auto origin = SizeF(referenceBox.X(), referenceBox.Y());
      return krys::SwitchOn(
        basicShape,
        [&](const css::computed::CircleFunction &circle) -> Ref<const LayoutShape>
        {
          auto center = css::ResolvePosition(*circle, size, zoom);
          auto radius = css::ResolveRadius(*circle, size, center, zoom);
          return mapper.Ellipse(center + origin, SizeF(radius, radius));
        },
        [&](const css::computed::EllipseFunction &ellipse) -> Ref<const LayoutShape>
        {
          auto center = css::ResolvePosition(*ellipse, size, zoom);
          return mapper.Ellipse(center + origin, css::ResolveRadii(*ellipse, size, center, zoom));
        },
        [&](const css::computed::InsetFunction &inset) -> Ref<const LayoutShape>
        {
          auto left = css::ToUsed<float>(inset->Insets->Left(), size.Width(), zoom);
          auto top = css::ToUsed<float>(inset->Insets->Top(), size.Height(), zoom);
          auto right = css::ToUsed<float>(inset->Insets->Right(), size.Width(), zoom);
          auto bottom = css::ToUsed<float>(inset->Insets->Bottom(), size.Height(), zoom);
          auto rect =
            RectF(referenceBox.X() + left, referenceBox.Y() + top, std::max(size.Width() - left - right, 0.f),
                  std::max(size.Height() - top - bottom, 0.f));
          const auto &corners = inset->Radii;
          auto radii = RoundedRect::Radii(css::ToUsed<SizeF>(corners.TopLeft(), size, zoom),
                                          css::ToUsed<SizeF>(corners.TopRight(), size, zoom),
                                          css::ToUsed<SizeF>(corners.BottomLeft(), size, zoom),
                                          css::ToUsed<SizeF>(corners.BottomRight(), size, zoom));
          radii.Scale(CalcBorderRadiiConstraintScaleFor(rect, radii));
          return mapper.Rounded(RoundedRect {rect, radii});
        },
        [&](const css::computed::PolygonFunction &polygon) -> Ref<const LayoutShape>
        {
          List<PointF> vertices;
          vertices.reserve(polygon->Vertices.size());
          for (const auto &vertex : polygon->Vertices)
          {
            vertices.push_back(css::ToUsed<PointF>(vertex, size, zoom) + origin);
          }
          return mapper.Polygon(krys::move(vertices));
        },
        // `shape-outside` doesn't take these.
        [&](const css::computed::PathFunction &) -> Ref<const LayoutShape> { krys_unreachable(); },
        [&](const css::computed::ShapeFunction &) -> Ref<const LayoutShape> { krys_unreachable(); });
    }
  }

  RefPtr<const LayoutShape> MakeFloatShape(const css::ComputedStyle &style, const FloatShapeBox &box,
                                           WritingMode flowWritingMode,
                                           LayoutUnit containingBlockWidth) noexcept
  {
    const auto &shapeOutside = style.ShapeOutside();
    auto zoom = style.UsedZoomForLength();
    auto margin = css::ToUsed<LayoutUnit>(style.ShapeMargin(), containingBlockWidth, zoom).ToFloat();
    auto mapper = FloatShapeMapper(flowWritingMode, SizeF(box.BorderBox), std::isnan(margin) ? 0.f : margin);

    auto borderBoxRect = LayoutRect(LayoutPoint(), box.BorderBox);
    auto referenceBox = [&]
    {
      auto rect = borderBoxRect;
      switch (shapeOutside.EffectiveCSSBox())
      {
        case css::computed::GeometryBox::MarginBox:  Expand(rect, box.Margin); break;
        case css::computed::GeometryBox::PaddingBox: Contract(rect, box.Border); break;
        case css::computed::GeometryBox::ContentBox:
          Contract(rect, box.Border);
          Contract(rect, box.Padding);
          break;
        default: break;
      }
      return RectF(rect);
    };
    return shapeOutside.SwitchOn(
      [&](const css::keywords::None &) -> RefPtr<const LayoutShape> { return nullptr; },
      [&](const css::computed::ShapeOutside::Shape &shape) -> RefPtr<const LayoutShape>
      { return MakeBasicFloatShape(shape, referenceBox(), zoom, mapper); },
      [&](const css::computed::ShapeOutside::ShapeAndShapeBox &shapeAndBox) -> RefPtr<const LayoutShape>
      { return MakeBasicFloatShape(shapeAndBox.Shape, referenceBox(), zoom, mapper); },
      [&](const css::computed::ShapeOutside::ShapeBox &) -> RefPtr<const LayoutShape>
      {
        auto insets = RectEdges<LayoutUnit>(
          box.Border.Top() + box.Padding.Top(), box.Border.Right() + box.Padding.Right(),
          box.Border.Bottom() + box.Padding.Bottom(), box.Border.Left() + box.Padding.Left());
        return mapper.Rounded(RoundedRect {ComputeRoundedRectForBoxShape(
          shapeOutside.EffectiveCSSBox(), style, borderBoxRect, box.Margin, insets)});
      },
      // FIXME: Images' shapes, where their alpha is over `shape-image-threshold`, once their pixels can be
      // read here. Until then content flows around the float's margin box.
      [&](const css::computed::ShapeOutside::Image &) -> RefPtr<const LayoutShape> { return nullptr; });
  }
}
