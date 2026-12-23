#include "Krystal.Web/Painting/SVGInkBounds.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/Layout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/Layout/Fragments/SVGResource.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Painting/SVGPainter.hpp"
#include <algorithm>
#include <numbers>

namespace krys::web::painting
{
  using layout::SVGFragment;
  using layout::SVGFragmentType;
  using layout::SVGShapeType;

  namespace
  {
    /// @brief How far a stroke of @p width around @p shape might reach from it, going by the longest its
    /// miters and square caps could be.
    /// @see https://drafts.csswg.org/css-masking-1/#compute-stroke-bounding-box
    KRYS_NODISCARD float SVGStrokeReach(const layout::SVGShape &shape,
                                        const css::ComputedStyle &style) noexcept
    {
      auto reach = shape.Stroke.Width / 2;
      if (shape.Type != SVGShapeType::Path && shape.Type != SVGShapeType::Line)
      {
        return reach;
      }
      auto capReach =
        style.StrokeLinecap() == css::computed::StrokeLinecap::Square ? std::numbers::sqrt2_v<float> : 1.f;
      auto miterReach =
        shape.Type == SVGShapeType::Path && style.StrokeLinejoin() == css::computed::StrokeLinejoin::Miter
          ? style.StrokeMiterLimit().Value.Value
          : 1.f;
      return reach * std::max(capReach, miterReach);
    }

    /// @brief How far @p fragment's outline reaches past what it paints.
    KRYS_NODISCARD float SVGOutlineReach(const SVGFragment &fragment) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      if (!css::computed::HasOutline(style))
      {
        return 0.f;
      }
      auto zoom = style.UsedZoomForLength();
      return std::max(0.f, css::ToUsed<float>(style.OutlineWidth(), zoom)
                             + css::ToUsed<float>(style.OutlineOffset(), zoom));
    }

    /// @brief @p bounds, of what @p fragment paints, less what its clip path and masks cut off.
    /// @see https://drafts.csswg.org/css-masking-1/#placement
    KRYS_NODISCARD RectF ClipSVGInkBounds(const SVGFragment &fragment, RectF bounds) noexcept
    {
      if (fragment.ClipShape)
      {
        bounds.Intersect(fragment.ClipShape->Path.BoundingRect());
      }
      if (!fragment.References)
      {
        return bounds;
      }
      const auto &[clipPath, masks, filters] = fragment.References->Effects;
      auto box = fragment.ObjectBoundingBox.value_or(RectF {});
      if (clipPath && HasSVGEffectIn(*clipPath, box))
      {
        auto clip = RectF {};
        for (const auto &[shape, use] : SVGClippingShapesOf(*clipPath))
        {
          auto transform = use ? use->Transform * shape->Transform : shape->Transform;
          clip.Unite(transform.MapRect(*shape->ObjectBoundingBox));
        }
        bounds.Intersect(SVGContentTransformIn(*clipPath, box).MapRect(clip));
      }
      if (std::ranges::all_of(masks,
                              [&](const SVGFragment *mask) { return mask && HasSVGEffectIn(*mask, box); })
          && !masks.empty())
      {
        auto shown = RectF {};
        for (const auto *mask : masks)
        {
          shown.Unite(SVGMaskRegion(*mask, box));
        }
        bounds.Intersect(shown);
      }
      return bounds;
    }
  }

  RectF SVGContentInkBounds(const SVGFragment &fragment, const FragmentPaintScope &scope,
                            float deviceScaleFactor, SVGInnerOutlines outlines) noexcept
  {
    if (fragment.Type == SVGFragmentType::Image)
    {
      if (!IsSVGImagePainted(fragment))
      {
        return {};
      }
      auto rect = fragment.Image->Rect;
      if (css::computed::IsNonVisibleOverflow(fragment.GeneratingBox->Style().OverflowX()))
      {
        rect.Intersect(fragment.Viewport);
      }
      return rect;
    }
    if (fragment.Type == SVGFragmentType::ForeignObject)
    {
      // An outline is around its box, as in Chrome, whatever it paints past that.
      return fragment.ForeignContent && outlines == SVGInnerOutlines::Include
               ? ForeignContentInkBounds(fragment, scope, deviceScaleFactor)
               : fragment.ObjectBoundingBox.value_or(RectF {});
    }
    if (fragment.Type != SVGFragmentType::Shape)
    {
      return UniteSVGChildren(fragment, [&](const SVGFragment &child)
                              { return SVGInkBoundsInParent(child, scope, deviceScaleFactor, outlines); });
    }
    if (!IsSVGShapePainted(fragment))
    {
      return {};
    }
    const auto &shape = fragment.Shape;
    auto bounds = *fragment.ObjectBoundingBox;
    if (!fragment.GeneratingBox->Style().Stroke().IsNone())
    {
      if (shape.Stroke.NonScalingTransform)
      {
        auto path = SVGShapePath(fragment);
        path.Transform(*shape.Stroke.NonScalingTransform);
        bounds = path.FastBoundingRect();
      }
      bounds.Inflate(SVGStrokeReach(shape, fragment.GeneratingBox->Style()));
      bounds = UniteSVGStrokeBounds(fragment, bounds);
    }
    for (const auto &[marker, transform] : SVGMarkersOf(fragment))
    {
      if (auto placed = transform.MapRect(SVGInkBoundsInParent(*marker, scope, deviceScaleFactor, outlines));
          !placed.IsNaN())
      {
        bounds.Unite(placed);
      }
    }
    return bounds;
  }

  RectF SVGInkBounds(const SVGFragment &fragment, const FragmentPaintScope &scope, float deviceScaleFactor,
                     SVGInnerOutlines outlines) noexcept
  {
    if ((fragment.Type == SVGFragmentType::Shape && !IsSVGShapePainted(fragment))
        || (fragment.Type == SVGFragmentType::Image && !IsSVGImagePainted(fragment)))
    {
      return {};
    }
    auto bounds = SVGContentInkBounds(fragment, scope, deviceScaleFactor, outlines);
    auto box = FilteredBoxOf(fragment);
    switch (FilterEffectOn(box))
    {
      case layout::FilterEffect::None:    break;
      case layout::FilterEffect::Filters: bounds = FilteredBounds(box, bounds); break;
      case layout::FilterEffect::Hides:   return {};
    }
    return ClipSVGInkBounds(fragment, bounds);
  }

  RectF SVGInkBoundsInParent(const SVGFragment &fragment, const FragmentPaintScope &scope,
                             float deviceScaleFactor, SVGInnerOutlines outlines) noexcept
  {
    auto bounds = fragment.Transform.MapRect(SVGInkBounds(fragment, scope, deviceScaleFactor, outlines));
    const auto &style = fragment.GeneratingBox->Style();
    if (fragment.Type == SVGFragmentType::Hidden && css::computed::IsNonVisibleOverflow(style.OverflowX()))
    {
      // It's a marker.
      bounds.Intersect(fragment.Viewport);
    }
    // A foreign object's box has its outline.
    auto isOutlined =
      outlines == SVGInnerOutlines::Include && fragment.Type != SVGFragmentType::ForeignObject;
    if (auto reach = isOutlined ? SVGOutlineReach(fragment) : 0.f)
    {
      // It's past its clip, and in a shape's or image's own user space or a group's parent's.
      auto outlined = SVGInkBounds(fragment, scope, deviceScaleFactor, SVGInnerOutlines::Exclude);
      if (fragment.Type == SVGFragmentType::Shape || fragment.Type == SVGFragmentType::Image)
      {
        outlined.Inflate(reach);
        outlined = fragment.Transform.MapRect(outlined);
      }
      else
      {
        outlined = fragment.Transform.MapRect(outlined);
        outlined.Inflate(reach);
      }
      bounds.Unite(outlined);
    }
    return bounds;
  }
}
