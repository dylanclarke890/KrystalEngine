#include "Krystal.Web/Painting/Layers/ScrollbarGeometry.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"

namespace krys::web::painting
{
  FragmentScrollbarRects FragmentScrollbarRectsOf(const layout::BoxFragment &fragment,
                                                  const LayoutRect &borderBox, bool isListBox) noexcept
  {
    const auto &style = fragment.GeneratingBox->Style();
    auto &theme = ScrollbarTheme::Theme();
    auto overlay = theme.UsesOverlayScrollbars();
    auto horizontal = fragment.HasHorizontalScrollbar;
    auto vertical = fragment.HasVerticalScrollbar;
    auto hasResizer =
      !isListBox && style.Resize() != css::computed::Resize::None && !style.GetPseudoElementType();
    auto thickness =
      theme.ScrollbarThickness(css::ToPlatform<css::computed::ScrollbarWidth> {}(style.ScrollbarWidth()));
    auto horizontalHeight = horizontal ? thickness : 0;
    auto verticalWidth = vertical ? thickness : 0;

    auto border = FragmentBorderWidths(fragment);
    auto inside = borderBox;
    inside.Contract({border.Left() + border.Right(), border.Top() + border.Bottom()});
    inside.Move(border.Left(), border.Top());
    auto rects = FragmentScrollbarRects {.Inside = SnappedRectI(inside)};
    const auto &around = rects.Inside;

    auto onLeft = css::computed::ShouldPlaceVerticalScrollbarOnLeft(style);
    auto cornerRect = [&](SizeI size)
    {
      return onLeft ? RectI(PointI(around.X(), around.MaxY() - size.Height()), size)
                    : RectI(around.MaxXMaxYCorner() - size, size);
    };
    auto corner = SizeI {};
    if (!overlay && ((horizontal && vertical) || (hasResizer && (horizontal || vertical)))
        && style.ScrollbarWidth() != css::computed::ScrollbarWidth::None)
    {
      // It's square with only one scrollbar.
      corner = SizeI(verticalWidth ? verticalWidth : horizontalHeight,
                     horizontalHeight ? horizontalHeight : verticalWidth);
      rects.Corner = cornerRect(corner);
    }
    if (hasResizer)
    {
      auto size = theme.ScrollbarThickness();
      rects.Resizer = corner.IsEmpty() ? cornerRect({size, size}) : rects.Corner;
    }
    if (horizontal)
    {
      rects.Horizontal = RectI(around.X() + (onLeft ? corner.Width() : 0), around.MaxY() - horizontalHeight,
                               around.Width() - corner.Width(), horizontalHeight);
    }
    if (vertical)
    {
      rects.Vertical = RectI(onLeft ? around.X() : around.MaxX() - verticalWidth, around.Y(), verticalWidth,
                             around.Height() - corner.Height());
    }
    return rects;
  }
}
