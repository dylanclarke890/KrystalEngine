#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/BoxLayout/FormControls/MenuListLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"

namespace krys::web::painting
{
  FragmentOverflowClip FragmentOverflowClipOf(const layout::BoxFragment &fragment, LayoutPoint offset,
                                              LayoutSize scrollOffset) noexcept
  {
    return {.Box = fragment.GeneratingBox.get(),
            .BorderBox = UnbrokenBorderBox(fragment, offset),
            .Part = fragment.RareData().Unbroken
                      ? Maybe<LayoutRect>(LayoutRect(offset, fragment.BorderBoxRect.Size()))
                      : null,
            .ScrollbarSpace = FragmentSpaceInBorders(fragment),
            .ScrollOffset = scrollOffset};
  }

  FragmentOverflowClip FragmentClipPropertyOf(const layout::BoxFragment &fragment,
                                              LayoutPoint offset) noexcept
  {
    return {.Box = fragment.GeneratingBox.get(),
            .BorderBox = UnbrokenBorderBox(fragment, offset),
            .IsClipProperty = true};
  }

  bool HasClipProperty(const layout::Box &box) noexcept
  {
    return box.IsOutOfFlowPositioned() && !box.Style().Clip().IsAuto();
  }

  namespace
  {
    /// @brief The rect @p style's `clip` leaves of the border box @p borderBox: its offsets from the border
    /// box's top left, an auto one at the border box's edge, as the render tree resolves them.
    KRYS_NODISCARD LayoutRect FragmentClipPropertyRect(const css::ComputedStyle &style,
                                                       const LayoutRect &borderBox) noexcept
    {
      auto clipRect = borderBox;
      return style.Clip().SwitchOn(
        [&](const css::keywords::Auto &) { return clipRect; },
        [&](const css::computed::ClipRect &rect)
        {
          auto zoom = style.UsedZoomForLength();
          if (auto left = (*rect.Value)->Left().TryLength())
          {
            auto offset = LayoutUnit {left->ResolveZoom(zoom)};
            clipRect.Move(offset, 0_lu);
            clipRect.Contract(offset, 0_lu);
          }
          if (auto right = (*rect.Value)->Right().TryLength())
          {
            clipRect.Contract(borderBox.Width() - LayoutUnit {right->ResolveZoom(zoom)}, 0_lu);
          }
          if (auto top = (*rect.Value)->Top().TryLength())
          {
            auto offset = LayoutUnit {top->ResolveZoom(zoom)};
            clipRect.Move(0_lu, offset);
            clipRect.Contract(0_lu, offset);
          }
          if (auto bottom = (*rect.Value)->Bottom().TryLength())
          {
            clipRect.Contract(0_lu, borderBox.Height() - LayoutUnit {bottom->ResolveZoom(zoom)});
          }
          // An edge past the opposite one leaves nothing.
          clipRect.SetSize(clipRect.Size().ExpandedTo(LayoutSize {}));
          return clipRect;
        });
    }
  }

  LayoutRect FragmentOverflowClipRect(const FragmentOverflowClip &clip) noexcept
  {
    const auto &style = clip.Box->Style();
    if (clip.IsClipProperty)
    {
      return FragmentClipPropertyRect(style, clip.BorderBox);
    }
    auto border = FragmentBorderWidths(style);
    // The viewport's scrollbars are beside the initial containing block, not in it.
    auto scrollbars =
      Is<layout::InitialContainingBlock>(*clip.Box) ? RectEdges<LayoutUnit> {} : clip.ScrollbarSpace;
    auto rect = clip.BorderBox;
    rect.Contract({border.Left() + scrollbars.Left() + scrollbars.Right() + border.Right(),
                   border.Top() + scrollbars.Top() + scrollbars.Bottom() + border.Bottom()});
    rect.Move(border.Left() + scrollbars.Left(), border.Top() + scrollbars.Top());
    auto part = clip.Part.value_or(rect);
    auto overflowX = style.OverflowX();
    auto overflowY = style.OverflowY();
    if (overflowX == css::computed::Overflow::Clip && overflowY == css::computed::Overflow::Visible)
    {
      ExpandToInfiniteY(rect);
      ExpandToInfiniteY(part);
    }
    else if (overflowY == css::computed::Overflow::Clip && overflowX == css::computed::Overflow::Visible)
    {
      ExpandToInfiniteX(rect);
      ExpandToInfiniteX(part);
    }
    rect.Intersect(part);
    return rect;
  }

  SmallList<RoundedRect, 2> FragmentOverflowClipShapes(const FragmentOverflowClip &clip,
                                                       float deviceScaleFactor) noexcept
  {
    SmallList<RoundedRect, 2> shapes;
    if (const auto &style = clip.Box->Style(); !clip.IsClipProperty && css::computed::HasBorderRadius(style))
    {
      shapes.push_back(BorderShape::ShapeForBorderRect(style, clip.BorderBox)
                         .DeprecatedPixelSnappedInnerRoundedRect(deviceScaleFactor));
    }
    shapes.push_back(RoundedRect(SnapRectToDevicePixels(FragmentOverflowClipRect(clip), deviceScaleFactor)));
    return shapes;
  }

  void ApplyFragmentOverflowClip(GraphicsContext &context, const FragmentOverflowClip &clip,
                                 float deviceScaleFactor) noexcept
  {
    for (const auto &shape : FragmentOverflowClipShapes(clip, deviceScaleFactor))
    {
      if (shape.IsRounded())
      {
        context.ClipRoundedRect(shape);
      }
      else
      {
        context.Clip(shape.Rect());
      }
    }
  }

  bool OverflowClipApplies(const FragmentOverflowClip &clip, const layout::Box &box) noexcept
  {
    // `clip` clips everything in the box.
    if (clip.IsClipProperty)
    {
      return true;
    }
    const auto &clipping = *clip.Box;
    const auto *innermost = box.IsOutOfFlowPositioned() ? &box.OutOfFlowContainingBlock() : &box;
    for (const auto *ancestor = innermost; !Is<layout::InitialContainingBlock>(*ancestor);
         ancestor = ancestor->IsOutOfFlowPositioned() ? &ancestor->OutOfFlowContainingBlock()
                                                      : &ancestor->Parent())
    {
      if (ancestor == &clipping)
      {
        return true;
      }
      // A fieldset's rendered legend is outside what it clips.
      if (ancestor->IsRenderedLegend() && &ancestor->Parent() == &clipping)
      {
        return false;
      }
    }
    // The viewport clips what's fixed to it too, which it doesn't scroll.
    return Is<layout::InitialContainingBlock>(clipping);
  }

  Maybe<LayoutRect> FragmentControlClip(const layout::BoxFragment &fragment, LayoutPoint offset,
                                        const FragmentPaintScope &scope) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    const auto *element = box.IsReplacedBox() ? nullptr : scope.Tree->GeneratingElement(box);
    const auto *control =
      box.IsImplicitFlexBox() ? DynamicDowncast<HTMLElement>(*element) : layout::TextControlOf(element);
    if (layout::MenuListOf(element))
    {
      // What of its content is in the content box of the block that holds it, clear of the theme's arrow.
      const auto &content = fragment.Children.front();
      auto clipRect = fragment.ContentBoxRect;
      auto contentRect = content.ContentBoxRect;
      contentRect.MoveBy(content.BorderBoxRect.Location());
      clipRect.Intersect(contentRect);
      clipRect.MoveBy(offset);
      return clipRect;
    }
    const auto *input = control ? DynamicDowncast<HTMLInputElement>(*control) : nullptr;
    if (!input || fragment.Children.empty())
    {
      return null;
    }
    auto border = FragmentBorderWidths(box.Style());
    auto clipRect = LayoutRect(offset, fragment.BorderBoxRect.Size());
    clipRect.Contract({border.Left() + border.Right(), border.Top() + border.Bottom()});
    clipRect.Move(border.Left(), border.Top());
    const auto *container = input->ContainerElement();
    for (const auto &child : fragment.Children)
    {
      if (container && scope.Tree->GeneratingElement(*child.GeneratingBox) == container)
      {
        auto containerRect = child.BorderBoxRect;
        containerRect.MoveBy(offset);
        clipRect.Unite(containerRect);
      }
    }
    return clipRect;
  }

  bool ClipsPainting(const FragmentOverflowClip &clip, const FragmentPaintScope &scope) noexcept
  {
    return !scope.Part || !Is<layout::InitialContainingBlock>(*clip.Box);
  }

  void EnterFragmentFlow(GraphicsContext &context, GraphicsContextStateSaver &stateSaver,
                         const layout::BoxFragment &fragment, LayoutPoint &offset,
                         const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
  {
    if (scope.ScrolledByLayer == &fragment)
    {
      // That clips it too.
      return;
    }
    auto controlClip = FragmentControlClip(fragment, offset, scope);
    if (controlClip)
    {
      stateSaver.Save();
      if (const auto &style = fragment.GeneratingBox->Style(); css::computed::HasBorderRadius(style))
      {
        BorderShape::ShapeForBorderRect(style, LayoutRect(offset, fragment.BorderBoxRect.Size()))
          .ClipToInnerShape(context, deviceScaleFactor);
      }
      context.Clip(SnapRectToDevicePixels(*controlClip, deviceScaleFactor));
    }
    if (!ClipsOverflowInFlow(fragment))
    {
      return;
    }
    // A control that clips its overflow too is clipped by both.
    if (!controlClip)
    {
      stateSaver.Save();
    }
    ApplyFragmentOverflowClip(context, FragmentOverflowClipOf(fragment, offset), deviceScaleFactor);
    offset -= FragmentScrollOffset(*fragment.GeneratingBox, scope);
  }
}
