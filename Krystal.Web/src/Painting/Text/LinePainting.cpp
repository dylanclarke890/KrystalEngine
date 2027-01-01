#include "Krystal.Web/Painting/Text/LinePainting.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundLayers.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Images/StyleImage.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskLayer.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/MathML/Elements/MathMLMencloseElement.hpp"
#include "Krystal.Web/Painting/Boxes/BackgroundPainting.hpp"
#include "Krystal.Web/Painting/Boxes/BoxDecorations.hpp"
#include "Krystal.Web/Painting/Boxes/BoxShadowPainting.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/Boxes/ReplacedPainting.hpp"
#include "Krystal.Web/Painting/FormControls/ControlPainting.hpp"
#include "Krystal.Web/Painting/FormControls/ListBoxPainter.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/FlowPainting.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/ScrollbarPainting.hpp"
#include "Krystal.Web/Painting/Layers/ScrollerLayers.hpp"
#include "Krystal.Web/Painting/Math/MathPainter.hpp"
#include "Krystal.Web/Painting/Text/SelectionPainting.hpp"
#include "Krystal.Web/Painting/Text/TextPainting.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

#include <algorithm>
#include <ranges>
#include <utility>

namespace krys::web::painting
{
  RectEdges<bool> InlineFragmentClosedEdges(const layout::InlineFragment &item) noexcept
  {
    const auto &style = item.Style();
    auto closedEdges = RectEdges<bool> {true};
    if (style.BoxDecorationBreak() == css::computed::BoxDecorationBreak::Clone)
    {
      return closedEdges;
    }
    closedEdges.SetStart(item.IsFirstForBox, style.GetWritingMode());
    closedEdges.SetEnd(item.IsLastForBox, style.GetWritingMode());
    return closedEdges;
  }

  LayoutRect FragmentInlineStrip(const layout::BoxFragment &fragment, const layout::InlineFragment &item,
                                 const LayoutRect &itemRect) noexcept
  {
    auto writingMode = item.GeneratingBox->Style().GetWritingMode();
    auto lengthOf = [&](const LayoutRect &rect)
    {
      return writingMode.IsHorizontal() ? rect.Width() : rect.Height();
    };
    auto before = item.LengthInColumnsBefore;
    auto total = item.LengthInColumnsBefore + item.LengthInColumnsAfter;
    auto seenItem = false;
    for (const auto &line : fragment.Lines)
    {
      // It has no piece on the line of a block inside it.
      if (line.HeldBlock)
      {
        continue;
      }
      for (const auto &other : line.Items)
      {
        if (other.GeneratingBox.get() != item.GeneratingBox.get())
        {
          continue;
        }
        seenItem |= &other == &item;
        before += seenItem ? 0_lu : lengthOf(other.Rect);
        total += lengthOf(other.Rect);
      }
    }
    // Its first piece is at its start, which is its right or bottom where the inline direction starts
    // there.
    if (writingMode.IsInlineFlipped())
    {
      before = total - before - lengthOf(itemRect);
    }
    return writingMode.IsHorizontal()
             ? LayoutRect(itemRect.X() - before, itemRect.Y(), total, itemRect.Height())
             : LayoutRect(itemRect.X(), itemRect.Y() - before, itemRect.Width(), total);
  }

  LayoutUnit FragmentInlineSize(const layout::BoxFragment &fragment) noexcept
  {
    const auto &content = fragment.ContentBoxRect;
    return fragment.GeneratingBox->Style().GetWritingMode().IsHorizontal() ? content.Width()
                                                                           : content.Height();
  }

  RectEdges<LayoutUnit> InlineBoxPadding(const css::ComputedStyle &style,
                                         const layout::BoxFragment &fragment) noexcept
  {
    auto zoom = style.UsedZoomForLength();
    auto basis = FragmentInlineSize(fragment);
    return {css::ToUsedKeywordsAsZero<LayoutUnit>(style.PaddingTop(), basis, zoom),
            css::ToUsedKeywordsAsZero<LayoutUnit>(style.PaddingRight(), basis, zoom),
            css::ToUsedKeywordsAsZero<LayoutUnit>(style.PaddingBottom(), basis, zoom),
            css::ToUsedKeywordsAsZero<LayoutUnit>(style.PaddingLeft(), basis, zoom)};
  }

  void PaintInlineBoxBackground(GraphicsContext &context, const layout::BoxFragment &fragment,
                                LayoutPoint offset, const layout::InlineFragment &item,
                                const LayoutRect &itemRect, const FragmentPaintScope &scope,
                                float deviceScaleFactor, bool carriesShadow, bool isMask) noexcept
  {
    const auto &style = item.Style();
    auto area = FragmentBackgroundArea {};
    area.LayersStyle = &style;
    area.BoxStyle = &style;
    area.Rect = itemRect;
    area.ImageRect = itemRect;
    area.Border = FragmentBorderWidths(style);
    area.Padding = InlineBoxPadding(style, fragment);
    area.ClosedEdges = InlineFragmentClosedEdges(item);
    area.TextFragment = &fragment;
    area.TextOffset = offset;
    area.TextInlineBox = item.GeneratingBox.get();
    area.CarriesShadow = carriesShadow;
    area.IsMask = isMask;
    area.Effects = isMask ? FragmentEffects(*item.GeneratingBox, scope) : nullptr;
    // Only images and rounded corners care where the other fragments are.
    auto hasImage = isMask ? css::HasImageInAnyLayer(style.MaskLayers())
                           : css::HasImageInAnyLayer(style.BackgroundLayers());
    auto inOnePiece =
      (item.IsFirstForBox && item.IsLastForBox) || (!hasImage && !css::computed::HasBorderRadius(style));
    GraphicsContextStateSaver stateSaver(context, !inOnePiece);
    if (!inOnePiece)
    {
      context.Clip(RectF(itemRect));
      if (style.BoxDecorationBreak() != css::computed::BoxDecorationBreak::Clone)
      {
        area.ImageRect = FragmentInlineStrip(fragment, item, itemRect);
      }
    }
    PaintFragmentBackground(context, area, scope, deviceScaleFactor);
  }

  namespace
  {
    /// @brief Paints @p line of @p fragment, which is at @p offset: its inline boxes' backgrounds and
    /// borders, its text and the atomic inline-level boxes on it, in order; or only what's in @p layer, an
    /// inline box on it painted as a layer.
    void PaintLine(GraphicsContext &context, const layout::BoxFragment &fragment,
                   const layout::LineFragment &line, LayoutPoint offset, const FragmentPaintScope &scope,
                   float deviceScaleFactor, ChildFragmentFinder &children,
                   const layout::Box *layer = nullptr) noexcept
    {
      // The first line's root inline box paints the background its block container's `::first-line`
      // style gives it, as the render tree's does.
      if (const auto &container = *fragment.GeneratingBox;
          !layer && line.IsFirst && &container.FirstLineStyle() != &container.Style()
          && IsFragmentVisible(container.Style()) && HasFragmentBackground(container.FirstLineStyle())
          && scope.Paints(container))
      {
        auto rootRect = line.RootInlineBoxRect;
        rootRect.MoveBy(offset);
        auto area = FragmentBackgroundArea {};
        area.LayersStyle = &container.FirstLineStyle();
        area.BoxStyle = &container.FirstLineStyle();
        area.Rect = rootRect;
        area.ImageRect = rootRect;
        area.TextFragment = &fragment;
        area.TextOffset = offset;
        PaintFragmentBackground(context, area, scope, deviceScaleFactor);
      }
      for (const auto &item : line.Items)
      {
        // What `text-overflow` truncated away isn't painted.
        if (item.IsFullyTruncated)
        {
          continue;
        }
        // An inline box painted as a layer paints what's in it.
        if ((layer && !IsInInlineBox(*item.GeneratingBox, *layer))
            || OutermostLayerInlineBox(*item.GeneratingBox, *fragment.GeneratingBox, layer))
        {
          continue;
        }
        auto itemRect = item.Rect;
        itemRect.MoveBy(offset);
        if (Is<layout::InlineTextBox>(*item.GeneratingBox))
        {
          if (!scope.PaintsText(*item.GeneratingBox))
          {
            continue;
          }
          // From its exact position, as the render tree paints text from its display boxes.
          PaintDecoratedFragmentText(context, fragment, line, item,
                                     RectF(offset.X().ToFloat() + item.TextLeft,
                                           offset.Y().ToFloat() + item.TextTop, itemRect.Width().ToFloat(),
                                           itemRect.Height().ToFloat()),
                                     scope, deviceScaleFactor);
          continue;
        }
        if (item.GeneratingBox->IsAtomicInlineBox())
        {
          // Painted whole, as if it established a stacking context.
          if (const auto *child = children.Find(*item.GeneratingBox); child && IsAtomicFragment(*child))
          {
            auto borderBox = child->BorderBoxRect;
            borderBox.MoveBy(offset);
            PaintWholeFragment(context, *child, borderBox, scope, deviceScaleFactor);
          }
          continue;
        }
        // An inline box isn't painted on the line of a block inside it, as the render tree's isn't.
        if (line.HeldBlock)
        {
          continue;
        }
        const auto &style = item.Style();
        if (!IsFragmentVisible(style) || !scope.Paints(*item.GeneratingBox))
        {
          continue;
        }
        // Its outer shadow, background and inset shadow, with the sides it doesn't have left out.
        auto clonesShadow = style.BoxDecorationBreak() == css::computed::BoxDecorationBreak::Clone;
        auto inOnePiece = (item.IsFirstForBox && item.IsLastForBox) || clonesShadow;
        auto shadowEdges = inOnePiece ? RectEdges<bool> {true} : InlineFragmentClosedEdges(item);
        auto carriesShadow =
          HasFragmentBackground(style)
          && FragmentShadowGoesWithBackground(style, BleedAvoidance::None, false, !inOnePiece);
        if (!carriesShadow)
        {
          PaintBoxShadow(context, deviceScaleFactor, itemRect, style, css::computed::ShadowStyle::Normal,
                         shadowEdges);
        }
        if (HasFragmentBackground(style))
        {
          PaintInlineBoxBackground(context, fragment, offset, item, itemRect, scope, deviceScaleFactor,
                                   carriesShadow);
        }
        PaintBoxShadow(context, deviceScaleFactor, itemRect, style, css::computed::ShadowStyle::Inset,
                       shadowEdges);
        // Cloned, each fragment has all its sides; a border image runs along the strip its pieces make.
        auto clones = style.BoxDecorationBreak() == css::computed::BoxDecorationBreak::Clone;
        auto borderImage = style.BorderImage().Source.TryStyleImage();
        if (borderImage && borderImage->CanRender(nullptr, style.UsedZoom())
            && !(item.IsFirstForBox && item.IsLastForBox) && !clones)
        {
          PaintInlineNinePieceStrip(context, fragment, item, itemRect, style.BorderImage(), deviceScaleFactor,
                                    true);
          continue;
        }
        PaintFragmentBorders(context, style, itemRect, deviceScaleFactor, InlineFragmentClosedEdges(item));
      }
      if (!layer && line.EllipsisRect && IsFragmentVisible(fragment.GeneratingBox->Style())
          && scope.Paints(*fragment.GeneratingBox))
      {
        PaintFragmentEllipsis(context, fragment, line, offset, scope, deviceScaleFactor);
      }
    }
  }

  void PaintInlineContent(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                          const FragmentPaintScope &scope, float deviceScaleFactor,
                          const layout::Box *layer) noexcept
  {
    GraphicsContextStateSaver clipSaver(context, false);
    // What clips an inline box painted as a layer has been applied, and has scrolled it.
    if (!layer)
    {
      EnterFragmentFlow(context, clipSaver, fragment, offset, scope, deviceScaleFactor);
    }
    auto paintMath = [&]
    {
      const auto &mathStyle = fragment.GeneratingBox->Style();
      if (layer || !fragment.RareData().Math || !IsFragmentVisible(mathStyle)
          || !scope.Paints(*fragment.GeneratingBox))
      {
        return;
      }
      PaintMathDrawing(context, mathStyle, fragment.RareData().Math->Drawing, offset, deviceScaleFactor);
      if (fragment.RareData().Math->Drawing.EnclosedRect)
      {
        auto enclosed = *fragment.RareData().Math->Drawing.EnclosedRect;
        enclosed.MoveBy(offset);
        PaintMencloseNotations(context,
                               const_cast<MathMLMencloseElement &>(Downcast<MathMLMencloseElement>(
                                 *scope.Tree->GeneratingElement(*fragment.GeneratingBox))),
                               mathStyle, enclosed);
      }
    };
    // An operator's own glyphs take its text's place.
    if (fragment.RareData().Math && fragment.RareData().Math->Drawing.HidesContent)
    {
      paintMath();
      return;
    }
    if (!layer && IsFragmentVisible(fragment.GeneratingBox->Style()) && scope.Paints(*fragment.GeneratingBox))
    {
      WithListBoxPainter(context, fragment, offset, scope,
                         [&](const ListBoxPainter &painter, const LayoutRect &paddingBox)
                         {
                           auto borderBox = LayoutRect(offset, fragment.BorderBoxRect.Size());
                           GraphicsContextStateSaver stateSaver(context);
                           ClipToControlPaddingBox(context, fragment.GeneratingBox->Style(), borderBox,
                                                   paddingBox, deviceScaleFactor);
                           painter.PaintText();
                           PaintFragmentScrollbars(context, fragment, borderBox, scope, true);
                         });
      PaintFileInputText(context, fragment, offset, scope);
    }
    // A replaced box's content, and a list marker, paint with the inline content.
    // Selected, they're tinted in the selection's colour, as the render tree's are.
    const auto &box = *fragment.GeneratingBox;
    auto selectionState = scope.SelectionStates && !scope.ForceBlackText ? scope.SelectionStates->Of(box)
                                                                         : FragmentSelectionState::None;
    const auto paintsBox = scope.Paints(box);
    if (!layer && box.IsListMarkerBox() && paintsBox)
    {
      PaintListMarker(context, fragment, LayoutRect(offset, fragment.BorderBoxRect.Size()), deviceScaleFactor,
                      selectionState != FragmentSelectionState::None
                        ? Maybe<Colour>(FragmentSelectionBackgroundColour(box.Parent(), scope))
                        : Maybe<Colour> {});
    }
    else if (!layer && box.IsReplacedBox() && !paintsBox)
    {
      // Selected, it's painted whole; otherwise, parts of SVG may still be.
      auto ownScope = scope;
      const auto isSelected =
        scope.PaintsSelectionOnly() && IsFragmentReplacedSelected(selectionState, scope);
      if (isSelected)
      {
        ownScope.Part = nullptr;
      }
      if (isSelected || fragment.SVG)
      {
        PaintReplacedContent(context, fragment, LayoutRect(offset, fragment.BorderBoxRect.Size()), ownScope,
                             deviceScaleFactor);
      }
    }
    else if (!layer && box.IsReplacedBox())
    {
      auto borderBox = LayoutRect(offset, fragment.BorderBoxRect.Size());
      auto paintsDecorations = PaintsDecorationsWithContent(fragment, scope);
      if (paintsDecorations)
      {
        context.BeginTransparencyLayer(1);
        PaintBoxDecorations(context, fragment, borderBox, scope, deviceScaleFactor);
      }
      PaintReplacedContent(context, fragment, borderBox, scope, deviceScaleFactor);
      if (paintsDecorations)
      {
        context.EndTransparencyLayer();
      }
      if (IsFragmentReplacedSelected(selectionState, scope) && IsFragmentVisible(box.Style()))
      {
        context.FillRect(RectF(SnappedRectI(borderBox)), FragmentSelectionBackgroundColour(box, scope));
      }
    }
    auto visible = LayoutRect(context.ClipBounds());
    visible.Inflate(scope.HighlightReach);
    // A flex or grid container's items, in their order.
    if (!layer && (fragment.GeneratingBox->IsFlexBox() || fragment.GeneratingBox->IsGridFormattingContext()))
    {
      for (const auto &child : ChildrenPaintedIn(fragment, offset, visible, scope))
      {
        if (IsAtomicFragment(child))
        {
          auto borderBox = child.BorderBoxRect;
          borderBox.MoveBy(offset);
          if (!IsPaintedOutside(child, borderBox.Location(), visible) || HoldsLayeredScroller(child, scope))
          {
            PaintWholeFragment(context, child, borderBox, scope, deviceScaleFactor);
          }
        }
      }
    }
    auto paintChild = [&](const layout::BoxFragment &child)
    {
      if (IsPaintedSeparately(child) || SkipsFlowChild(fragment, child, layer))
      {
        return;
      }
      auto childOffset = offset;
      childOffset.MoveBy(child.BorderBoxRect.Location());
      if ((!IsPaintedOutside(child, childOffset, visible) || HoldsLayeredScroller(child, scope))
          && !ScrollsOnLayer(context, child, scope))
      {
        PaintInlineContent(context, child, childOffset, scope, deviceScaleFactor);
      }
    };
    const layout::Box *heldBlock = nullptr;
    auto heldFragment = fragment.Children.begin();
    auto children = ChildFragmentFinder(fragment);
    for (const auto &line : fragment.Lines)
    {
      // A block's on a line of its own is between those around it: one of its fragments, if columns break
      // it, on each of the lines for it.
      if (line.HeldBlock)
      {
        auto isSameBlock = std::exchange(heldBlock, line.HeldBlock.get()) == line.HeldBlock.get();
        heldFragment =
          isSameBlock
            ? std::ranges::find(std::next(heldFragment), fragment.Children.end(), heldBlock,
                                [](const layout::BoxFragment &child) { return child.GeneratingBox.get(); })
            : fragment.Children.begin() + static_cast<std::ptrdiff_t>(children.IndexOf(*heldBlock));
        if (heldFragment != fragment.Children.end())
        {
          paintChild(*heldFragment);
        }
        else
        {
          heldBlock = nullptr;
        }
      }
      // What's in a layer isn't in its line's bounds.
      if (layer || !IsPaintedOutside(line, offset, visible))
      {
        PaintLine(context, fragment, line, offset, scope, deviceScaleFactor, children, layer);
      }
    }
    for (const auto &child : layer ? Span<const layout::BoxFragment>(fragment.Children)
                                   : ChildrenPaintedIn(fragment, offset, visible, scope))
    {
      const auto &childBox = *child.GeneratingBox;
      if (!childBox.IsBlockLevelBox() || !childBox.IsInFlow() || !childBox.Parent().IsInlineBox())
      {
        paintChild(child);
      }
    }
    paintMath();
    // A selection root fills the gaps in the selection over its content.
    if (!layer && paintsBox)
    {
      PaintFragmentSelectionGaps(context, fragment, offset, scope, deviceScaleFactor);
      if (scope.Carets && !scope.ForceBlackText)
      {
        for (const auto &caret : *scope.Carets)
        {
          if (caret.Container == &fragment)
          {
            auto rect = caret.Rect;
            rect.MoveBy(PointF(offset));
            context.FillRect(SnapRectToDevicePixels(LayoutRect(rect), deviceScaleFactor), caret.Colour);
          }
        }
      }
    }
  }

  LayoutRect FragmentLineContentPart(const layout::BoxFragment &fragment, const layout::LineFragment &line,
                                     const LayoutRect &rect) noexcept
  {
    if (fragment.GeneratingBox->Style().GetWritingMode().IsVertical())
    {
      auto left = std::max(line.ContentTop, rect.X());
      auto right = std::min(line.ContentBottom, rect.MaxX());
      return LayoutRect(left, rect.Y(), right - left, rect.Height());
    }
    auto top = std::max(line.ContentTop, rect.Y());
    auto bottom = std::min(line.ContentBottom, rect.MaxY());
    return LayoutRect(rect.X(), top, rect.Width(), bottom - top);
  }
}
