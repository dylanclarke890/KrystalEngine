#include "Krystal.Web/Painting/Layers/ScrollbarPainting.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/MixBlendMode.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/CSS/Scrollbars/Used/ScrollbarColor.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Ranges/BoundaryPoint.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/PositionedFragments.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"

#include <algorithm>

namespace krys::web::painting
{
  void PaintFragmentScrollbars(GraphicsContext &context, const layout::BoxFragment &fragment,
                               const LayoutRect &borderBox, const FragmentPaintScope &scope,
                               bool overlayPass) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    const auto *listBox = layout::ListBoxOf(scope.Tree->GeneratingElement(box));
    if (!listBox && !box.IsScrollContainer())
    {
      return;
    }
    const auto &style = box.Style();
    auto &theme = ScrollbarTheme::Theme();
    auto overlay = theme.UsesOverlayScrollbars();
    auto hasResizer =
      !listBox && style.Resize() != css::computed::Resize::None && !style.GetPseudoElementType();
    auto vertical = fragment.HasVerticalScrollbar;
    auto horizontal = fragment.HasHorizontalScrollbar;
    // Overlay scrollbars, and the resizer with them, are painted over everything else, in a pass of their
    // own.
    if ((overlay && (vertical || horizontal)) != overlayPass)
    {
      return;
    }
    if (!vertical && !horizontal && !hasResizer)
    {
      return;
    }
    auto widthStyle = css::ToPlatform<css::computed::ScrollbarWidth> {}(style.ScrollbarWidth());
    auto thickness = theme.ScrollbarThickness(widthStyle);
    auto border = FragmentBorderWidths(fragment);
    auto inside = borderBox;
    inside.Contract({border.Left() + border.Right(), border.Top() + border.Bottom()});
    inside.Move(border.Left(), border.Top());
    auto positioning = SnappedRectI(inside);
    auto horizontalHeight = horizontal ? thickness : 0;
    auto verticalWidth = vertical ? thickness : 0;
    // A box without room for one shows the part that fits.
    GraphicsContextStateSaver clipSaver(context, false);
    if (positioning.Width() < verticalWidth || positioning.Height() < horizontalHeight)
    {
      clipSaver.Save();
      context.Clip(RectF(positioning));
    }
    auto onLeft = css::computed::ShouldPlaceVerticalScrollbarOnLeft(style);
    auto avoidsCorner = !overlay && ((horizontal && vertical) || (hasResizer && (horizontal || vertical)))
                        && style.ScrollbarWidth() != css::computed::ScrollbarWidth::None;
    auto corner = avoidsCorner ? SizeI(verticalWidth ? verticalWidth : horizontalHeight,
                                       horizontalHeight ? horizontalHeight : verticalWidth)
                               : SizeI {};
    auto cornerRect = [&](SizeI size)
    {
      return onLeft ? RectI(PointI(positioning.X(), positioning.MaxY() - size.Height()), size)
                    : RectI(positioning.MaxXMaxYCorner() - size, size);
    };

    // Its client box, which the scrollbars show a share of its scrollable overflow through.
    const auto &space = fragment.ScrollbarSpace;
    auto verticalSpace = std::max(space.Left(), space.Right());
    auto clientLeft =
      border.Left() + (onLeft && !style.ScrollbarGutter().IsStableBothEdges() ? verticalSpace : 0_lu);
    auto clientWidth = std::max(0_lu, borderBox.Width() - border.Left() - border.Right() - verticalSpace);
    auto clientHeight = std::max(0_lu, borderBox.Height() - border.Top() - border.Bottom() - space.Bottom());
    const auto &overflow = fragment.ScrollableOverflow;
    auto scrolled = FragmentScrollOffset(box, scope);
    auto state = scope.ScrollStates->find(&box);
    auto overlayOpacity = state == scope.ScrollStates->end() ? 1.f : state->second.OverlayScrollbarOpacity;
    auto colours = css::used::ScrollbarColor(style);
    auto dark = scope.Tree->GetDocument().UseDarkAppearance(&style);
    auto paintScrollbar = [&](const RectI &rect, ScrollbarOrientation orientation, int32 visibleSize,
                              int32 totalSize, float position)
    {
      auto enabled = totalSize > visibleSize;
      auto trackLength = orientation == ScrollbarOrientation::Horizontal ? rect.Width() : rect.Height();
      auto [thumbPosition, thumbLength] =
        theme.ThumbPositionAndLength(trackLength, visibleSize, totalSize, position, widthStyle, enabled);
      theme.PaintScrollbar(context,
                           {.Rect = rect,
                            .Orientation = orientation,
                            .WidthStyle = widthStyle,
                            .Enabled = enabled,
                            .Opacity = overlayOpacity,
                            .ThumbPosition = thumbPosition,
                            .ThumbLength = thumbLength,
                            .OnLeft = onLeft,
                            .DarkAppearance = dark,
                            .Colours = colours},
                           rect);
    };
    if (horizontal)
    {
      auto rect = positioning;
      rect.ShiftYEdgeTo(rect.MaxY() - horizontalHeight);
      if (avoidsCorner)
      {
        if (onLeft)
        {
          rect.ShiftXEdgeTo(rect.X() + corner.Width());
        }
        else
        {
          rect.Contract(corner.Width(), 0);
        }
      }
      // Scrolled to its start, which is on the right for right-to-left content.
      paintScrollbar(rect, ScrollbarOrientation::Horizontal, RoundToInt(clientWidth),
                     RoundToInt(overflow.Width()), (clientLeft - overflow.X() + scrolled.Width()).ToFloat());
    }
    if (vertical)
    {
      auto rect = positioning;
      if (onLeft)
      {
        rect.SetWidth(verticalWidth);
      }
      else
      {
        rect.ShiftXEdgeTo(rect.MaxX() - verticalWidth);
      }
      if (avoidsCorner)
      {
        rect.Contract(0, corner.Height());
      }
      if (listBox)
      {
        // It scrolls its rows through its content box.
        auto rowsHeight = layout::ListBoxContentHeight(*listBox, style);
        auto maximum = std::max(0, (rowsHeight - fragment.ContentBoxRect.Height()).Ceil());
        paintScrollbar(rect, ScrollbarOrientation::Vertical, rowsHeight.ToInt() - maximum, rowsHeight.ToInt(),
                       scrolled.Height().ToFloat());
        return;
      }
      paintScrollbar(rect, ScrollbarOrientation::Vertical, RoundToInt(clientHeight),
                     RoundToInt(overflow.Height()),
                     (border.Top() - overflow.Y() + scrolled.Height()).ToFloat());
    }
    if (avoidsCorner)
    {
      theme.PaintScrollCornerRect(context, cornerRect(corner), colours);
    }
    if (hasResizer)
    {
      auto resizerSize = theme.ScrollbarThickness();
      auto resizer = LayoutRect(avoidsCorner ? cornerRect(corner) : cornerRect({resizerSize, resizerSize}));
      RenderTheme::Singleton().PaintPlatformResizer(style, context, resizer);
      if (!overlay && (horizontal || vertical)
          && style.ScrollbarWidth() != css::computed::ScrollbarWidth::None)
      {
        RenderTheme::Singleton().PaintPlatformResizerFrame(style, context, resizer);
      }
    }
  }

  void PaintOverlayScrollbars(GraphicsContext &context, const layout::BoxFragment &fragment,
                              LayoutPoint offset, const FragmentPaintScope &scope,
                              const List<FragmentOverflowClip> &clips, float deviceScaleFactor) noexcept
  {
    for (const auto &child : fragment.Children)
    {
      const auto &box = *child.GeneratingBox;
      auto borderBox = child.BorderBoxRect;
      borderBox.MoveBy(offset);
      borderBox.Move(UnscrolledOffsetFor(clips, box) + ViewportUnscrolledOffsetFor(box, scope));
      if (box.IsScrollContainer() && IsFragmentVisible(box.Style()))
      {
        GraphicsContextStateSaver stateSaver(context);
        for (const auto &clip : OverflowClipsFor(clips, box))
        {
          ApplyFragmentOverflowClip(context, clip, deviceScaleFactor);
        }
        PaintFragmentScrollbars(context, child, borderBox, scope, true);
      }
      auto childClips = clips;
      auto contentOffset = borderBox.Location();
      if (HasClipProperty(box))
      {
        childClips.push_back(FragmentClipPropertyOf(child, borderBox.Location()));
      }
      if (box.ClipsOverflow())
      {
        auto scrolled = FragmentScrollOffset(box, scope);
        childClips.push_back(FragmentOverflowClipOf(child, borderBox.Location(), scrolled));
        contentOffset -= scrolled;
      }
      PaintOverlayScrollbars(context, child, contentOffset, scope, childClips, deviceScaleFactor);
    }
  }

  LayoutRect ViewRect(const layout::BoxFragment &root) noexcept
  {
    const auto &space = root.ScrollbarSpace;
    auto rect = root.BorderBoxRect;
    return LayoutRect(rect.X() - space.Left(), rect.Y() - space.Top(),
                      rect.Width() + space.Left() + space.Right(),
                      rect.Height() + space.Top() + space.Bottom());
  }

  void PaintViewportScrollbars(GraphicsContext &context, const layout::BoxFragment &root,
                               const FragmentPaintScope &scope, const AffineTransform &toView) noexcept
  {
    auto vertical = root.HasVerticalScrollbar;
    auto horizontal = root.HasHorizontalScrollbar;
    if (!vertical && !horizontal)
    {
      return;
    }
    auto &theme = ScrollbarTheme::Theme();
    auto overlay = theme.UsesOverlayScrollbars();
    const auto *rootElement = root.Children.empty() ? nullptr : root.Children.front().GeneratingBox.get();
    const auto *rootStyle = rootElement && rootElement->IsDocumentBox() ? &rootElement->Style() : nullptr;
    auto widthStyle = rootStyle
                        ? css::ToPlatform<css::computed::ScrollbarWidth> {}(rootStyle->ScrollbarWidth())
                        : ScrollbarWidth::Auto;
    auto thickness = theme.ScrollbarThickness(widthStyle);
    auto occupied = overlay ? 0 : thickness;
    auto view = SnappedRectI(ViewRect(root));
    auto onLeft = rootStyle && css::computed::ShouldPlaceVerticalScrollbarOnLeft(*rootStyle);
    auto colours = rootStyle ? css::used::ScrollbarColor(*rootStyle) : Maybe<ScrollbarColor> {};
    auto &document = scope.Tree->GetDocument();
    auto dark = rootStyle && rootStyle->HasExplicitlySetColorScheme() ? document.UseDarkAppearance(rootStyle)
                                                                      : document.UseDarkAppearance(nullptr);
    auto state = scope.ScrollStates->find(root.GeneratingBox.get());
    auto opacity = state == scope.ScrollStates->end() ? 1.f : state->second.OverlayScrollbarOpacity;
    auto scrolled = FragmentScrollOffset(*root.GeneratingBox, scope);
    // As large as the document is in the view, and scrolled as far, if the page is scaled.
    auto overflow = root.ScrollableOverflow;
    if (!toView.IsIdentity())
    {
      auto scale = static_cast<float>(toView.A());
      overflow.Scale(scale);
      scrolled.Scale(scale);
      scrolled -= LayoutSize(LayoutUnit(toView.E()), LayoutUnit(toView.F()));
    }
    auto documentRect = SnappedRectI(overflow);
    auto visible = SnappedRectI(root.BorderBoxRect).Size();
    auto paintScrollbar = [&](const RectI &rect, ScrollbarOrientation orientation, int32 visibleSize,
                              int32 totalSize, float position)
    {
      auto enabled = totalSize > visibleSize;
      auto trackLength = orientation == ScrollbarOrientation::Horizontal ? rect.Width() : rect.Height();
      auto [thumbPosition, thumbLength] =
        theme.ThumbPositionAndLength(trackLength, visibleSize, totalSize, position, widthStyle, enabled);
      theme.PaintScrollbar(context,
                           {.Rect = rect,
                            .Orientation = orientation,
                            .WidthStyle = widthStyle,
                            .Enabled = enabled,
                            .Opacity = opacity,
                            .ThumbPosition = thumbPosition,
                            .ThumbLength = thumbLength,
                            .OnLeft = onLeft,
                            .DarkAppearance = dark,
                            .Colours = colours},
                           rect);
    };
    if (horizontal)
    {
      auto x = onLeft && vertical ? occupied : 0;
      paintScrollbar(
        RectI(view.X() + x, view.MaxY() - thickness, view.Width() - (vertical ? occupied : 0), thickness),
        ScrollbarOrientation::Horizontal, visible.Width(), documentRect.Width(),
        (scrolled.Width() - overflow.X() + root.BorderBoxRect.X()).ToFloat());
    }
    if (vertical)
    {
      paintScrollbar(RectI(onLeft ? view.X() : view.MaxX() - thickness, view.Y(), thickness,
                           view.Height() - (horizontal ? occupied : 0)),
                     ScrollbarOrientation::Vertical, visible.Height(), documentRect.Height(),
                     (scrolled.Height() - overflow.Y() + root.BorderBoxRect.Y()).ToFloat());
    }
    if (!overlay && vertical && horizontal)
    {
      theme.PaintScrollCornerRect(
        context,
        RectI(onLeft ? view.X() : view.MaxX() - thickness, view.MaxY() - thickness, thickness, thickness),
        colours);
    }
  }
}
