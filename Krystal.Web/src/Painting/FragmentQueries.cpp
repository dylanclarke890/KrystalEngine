#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"

#include <algorithm>

namespace krys::web::painting
{
  bool FragmentPaintScope::PaintsText(const layout::Box &box) const noexcept
  {
    if (!Part || !Part->Within)
    {
      return true;
    }
    const auto *ancestor = &box;
    while (ancestor != Part->Within && !Is<layout::InitialContainingBlock>(*ancestor))
    {
      ancestor = &ancestor->Parent();
    }
    return ancestor == Part->Within;
  }

  bool FragmentPaintScope::Paints(const layout::Box &box) const noexcept
  {
    return !PaintsSelectionOnly() && PaintsText(box);
  }

  size_t ChildFragmentFinder::IndexOf(const layout::Box &box) noexcept
  {
    const auto &children = _fragment.Children;
    const auto count = children.size();
    const auto isFor = [&](size_t index)
    {
      return children[index].GeneratingBox.get() == &box;
    };
    for (auto distance = 0uz; _last + distance < count || distance <= _last; ++distance)
    {
      if (_last + distance < count && isFor(_last + distance))
      {
        return _last += distance;
      }
      if (distance <= _last && _last - distance < count && isFor(_last - distance))
      {
        return _last -= distance;
      }
    }
    return count;
  }

  const layout::BoxFragment *ChildFragmentFinder::Find(const layout::Box &box) noexcept
  {
    const auto index = IndexOf(box);
    return index < _fragment.Children.size() ? &_fragment.Children[index] : nullptr;
  }

  bool IsFragmentVisible(const css::ComputedStyle &style) noexcept
  {
    return css::used::Visibility(style) == css::computed::Visibility::Visible;
  }

  const layout::SVGEffects *FragmentEffects(const layout::Box &box, const FragmentPaintScope &scope) noexcept
  {
    if (!scope.Effects)
    {
      return nullptr;
    }
    auto it = scope.Effects->ByBox.find(&box);
    return it != scope.Effects->ByBox.end() ? &it->second : nullptr;
  }

  bool IsolatesBlending(const layout::Box &box, const FragmentPaintScope &scope) noexcept
  {
    return scope.IsolatedBoxes && scope.IsolatedBoxes->contains(&box);
  }

  FragmentUserSpace UserSpaceOf(const css::ComputedStyle &style, const LayoutRect &borderBox,
                                float deviceScaleFactor) noexcept
  {
    auto zoom = style.UsedZoom();
    auto snapped = SnapRectToDevicePixels(borderBox, deviceScaleFactor);
    return {{zoom, 0, 0, zoom, snapped.X(), snapped.Y()}, {{}, snapped.Size() / zoom}};
  }

  LayoutSize FragmentScrollOffset(const layout::Box &box, const FragmentPaintScope &scope) noexcept
  {
    auto it = scope.ScrollStates->find(&box);
    if (it == scope.ScrollStates->end())
    {
      return {};
    }
    return LayoutSize(LayoutUnit(it->second.Position.X()), LayoutUnit(it->second.Position.Y()));
  }

  RectEdges<LayoutUnit> FragmentBorderWidths(const css::ComputedStyle &style) noexcept
  {
    auto zoom = style.UsedZoomForLength();
    return {css::ToUsed<LayoutUnit>(style.BorderTopWidth(), zoom),
            css::ToUsed<LayoutUnit>(style.BorderRightWidth(), zoom),
            css::ToUsed<LayoutUnit>(style.BorderBottomWidth(), zoom),
            css::ToUsed<LayoutUnit>(style.BorderLeftWidth(), zoom)};
  }

  RectEdges<LayoutUnit> FragmentBorderWidths(const layout::BoxFragment &fragment) noexcept
  {
    return fragment.RareData().CollapsedBorder.value_or(FragmentBorderWidths(fragment.GeneratingBox->Style()))
           + fragment.RareData().LegendSpace;
  }

  RectEdges<LayoutUnit> FragmentSpaceInBorders(const layout::BoxFragment &fragment) noexcept
  {
    return fragment.ScrollbarSpace + fragment.RareData().LegendSpace;
  }

  LayoutRect TransformReferenceBoxOf(const layout::BoxFragment &fragment,
                                     css::computed::TransformBox transformBox) noexcept
  {
    // `fill-box` is the content box, and the others of SVG's the border box.
    return transformBox == css::computed::TransformBox::ContentBox
               || transformBox == css::computed::TransformBox::FillBox
             ? fragment.ContentBoxRect
             : LayoutRect(LayoutPoint {}, fragment.BorderBoxRect.Size());
  }

  layout::UnbrokenBox UnbrokenBoxOf(const layout::BoxFragment &fragment) noexcept
  {
    return fragment.RareData().Unbroken.value_or(layout::UnbrokenBox {
      LayoutRect(LayoutPoint {}, fragment.BorderBoxRect.Size()), fragment.ContentBoxRect});
  }

  LayoutRect UnbrokenBorderBox(const layout::BoxFragment &fragment, LayoutPoint offset) noexcept
  {
    auto borderBox = UnbrokenBoxOf(fragment).BorderBox;
    borderBox.MoveBy(offset);
    return borderBox;
  }

  RectEdges<LayoutUnit> ContentInsetsOf(const layout::UnbrokenBox &boxes) noexcept
  {
    const auto &[borderBox, contentBox] = boxes;
    return {contentBox.Y() - borderBox.Y(), borderBox.MaxX() - contentBox.MaxX(),
            borderBox.MaxY() - contentBox.MaxY(), contentBox.X() - borderBox.X()};
  }

  RectEdges<LayoutUnit> FragmentPadding(const layout::BoxFragment &fragment,
                                        const RectEdges<LayoutUnit> &border) noexcept
  {
    auto insets = ContentInsetsOf(UnbrokenBoxOf(fragment));
    return {std::max(0_lu, insets.Top() - border.Top()), std::max(0_lu, insets.Right() - border.Right()),
            std::max(0_lu, insets.Bottom() - border.Bottom()), std::max(0_lu, insets.Left() - border.Left())};
  }

  void ClipToFragmentPart(GraphicsContext &context, const layout::BoxFragment &fragment,
                          const LayoutRect &borderBox, float deviceScaleFactor) noexcept
  {
    if (!fragment.RareData().Unbroken)
    {
      return;
    }
    auto writingMode = fragment.GeneratingBox->Style().GetWritingMode();
    auto isCut = RectEdges<bool> {false};
    isCut.SetBefore(!fragment.IsFirstForBox, writingMode);
    isCut.SetAfter(!fragment.IsLastForBox, writingMode);
    // Further out than they reach, but not so far that floats lose where the other sides are.
    constexpr auto FarOut = LayoutUnit(1 << 14);
    auto left = borderBox.X() - (isCut.Left() ? 0_lu : FarOut);
    auto top = borderBox.Y() - (isCut.Top() ? 0_lu : FarOut);
    auto right = borderBox.MaxX() + (isCut.Right() ? 0_lu : FarOut);
    auto bottom = borderBox.MaxY() + (isCut.Bottom() ? 0_lu : FarOut);
    context.Clip(
      SnapRectToDevicePixels(LayoutRect(left, top, right - left, bottom - top), deviceScaleFactor));
  }
}
