#include "Krystal.Web/Painting/Boxes/BoxDecorations.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Painting/Boxes/BackgroundPainting.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/Boxes/BorderPainter.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/Boxes/BoxShadowPainting.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/FormControls/ControlPainting.hpp"
#include "Krystal.Web/Painting/FormControls/ListBoxPainter.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/FlowPainting.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/ScrollbarPainting.hpp"
#include "Krystal.Web/Painting/Layers/ScrollerLayers.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

#include <algorithm>
#include <ranges>

namespace krys::web::painting
{
  void PaintFragmentBorders(GraphicsContext &context, const css::ComputedStyle &style, const LayoutRect &rect,
                            float deviceScaleFactor, RectEdges<bool> closedEdges,
                            BleedAvoidance bleed) noexcept
  {
    BorderPainter(context, deviceScaleFactor).PaintBorder(rect, style, bleed, closedEdges);
  }

  namespace
  {
    /// @brief Paints the background and borders of @p fragment, whose border box is @p borderBox: a table
    /// cell its column group's, column's, row group's and row's backgrounds under its own, with their images
    /// positioned in the column or cell, or the row or row group; the background propagated to the canvas is
    /// the canvas's to paint.
    void PaintColumnRules(GraphicsContext &context, const layout::BoxFragment &fragment,
                          const LayoutRect &borderBox, const FragmentPaintScope &scope,
                          float deviceScaleFactor) noexcept;

    /// @brief Paints the rendered legend of @p fragment, which is at @p offset, if it's a fieldset with one
    /// that isn't a layer: whole, just over its border, and outside what it clips and scrolls.
    void PaintRenderedLegend(GraphicsContext &context, const layout::BoxFragment &fragment,
                             LayoutPoint offset, const FragmentPaintScope &scope,
                             float deviceScaleFactor) noexcept;

    /// @brief Calls @p paint with each cell in @p fragment, a table's row group or row at @p offset, and the
    /// cell's border box.
    template <typename TPaint>
    void ForEachTableCell(const layout::BoxFragment &fragment, LayoutPoint offset,
                          const TPaint &paint) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        if (child.RareData().CellsBackgroundRect)
        {
          ForEachTableCell(child, borderBox.Location(), paint);
        }
        else if (child.PaintsOwnBackground && IsFragmentVisible(child.GeneratingBox->Style()))
        {
          paint(child, borderBox);
        }
      }
    }

    /// @brief Paints the backgrounds that @p fragment, whose border box is @p borderBox, has in table cells:
    /// a table's columns' and column groups', or its own if it's a row group or a row.
    /// @see https://drafts.csswg.org/css-tables-3/#drawing-backgrounds-and-borders
    void PaintBackgroundsInCells(GraphicsContext &context, const layout::BoxFragment &fragment,
                                 const LayoutRect &borderBox, const FragmentPaintScope &scope,
                                 float deviceScaleFactor) noexcept
    {
      const auto hasOwn =
        fragment.RareData().CellsBackgroundRect && HasFragmentBackground(fragment.GeneratingBox->Style());
      const auto hasColumns =
        std::ranges::any_of(fragment.RareData().TableColumns, [](const layout::TableColumnFragment &column)
                            { return HasFragmentBackground(column.GeneratingBox->Style()); });
      if (!hasOwn && !hasColumns)
      {
        return;
      }
      // They snap to pixels.
      auto visible = LayoutRect(context.ClipBounds());
      visible.Inflate(1_lu);
      auto paint = [&](const layout::Box &box, LayoutRect imagesBox, const layout::BoxFragment &cell,
                       const LayoutRect &cellRect)
      {
        if (!cellRect.Intersects(visible) || !HasFragmentBackground(box.Style()))
        {
          return;
        }
        imagesBox.MoveBy(borderBox.Location());
        auto area = FragmentBackgroundArea {};
        area.LayersStyle = &box.Style();
        area.BoxStyle = &cell.GeneratingBox->Style();
        area.Rect = cellRect;
        area.ImageRect = cellRect;
        area.PositioningBox = imagesBox;
        area.AtBorderBox = true;
        area.TextFragment = &cell;
        area.TextOffset = cellRect.Location();
        PaintFragmentBackground(context, area, scope, deviceScaleFactor);
      };
      if (hasOwn)
      {
        ForEachTableCell(
          fragment, borderBox.Location(), [&](const layout::BoxFragment &cell, const LayoutRect &cellRect)
          { paint(*fragment.GeneratingBox, *fragment.RareData().CellsBackgroundRect, cell, cellRect); });
      }
      if (!hasColumns)
      {
        return;
      }
      for (const auto &rowGroup : fragment.Children)
      {
        if (!rowGroup.RareData().CellsBackgroundRect)
        {
          continue;
        }
        ForEachTableCell(rowGroup, borderBox.Location() + ToLayoutSize(rowGroup.BorderBoxRect.Location()),
                         [&](const layout::BoxFragment &cell, const LayoutRect &cellRect)
                         {
                           if (!cell.RareData().TableColumn)
                           {
                             return;
                           }
                           const auto &column =
                             fragment.RareData().TableColumns[*cell.RareData().TableColumn];
                           if (column.Group)
                           {
                             const auto &group = fragment.RareData().TableColumns[*column.Group];
                             paint(*group.GeneratingBox, group.Rect, cell, cellRect);
                           }
                           paint(*column.GeneratingBox, column.Rect, cell, cellRect);
                         });
      }
    }
  }

  void PaintBoxDecorations(GraphicsContext &context, const layout::BoxFragment &fragment,
                           const LayoutRect &borderBox, const FragmentPaintScope &scope,
                           float deviceScaleFactor) noexcept
  {
    // Those of a box that columns break are drawn as if they didn't, and cut there.
    auto decorationRect = UnbrokenBorderBox(fragment, borderBox.Location());
    if (fragment.RareData().DecorationRect)
    {
      decorationRect = *fragment.RareData().DecorationRect;
      decorationRect.MoveBy(borderBox.Location());
    }
    const auto &style = fragment.GeneratingBox->Style();
    if (!IsFragmentVisible(style) || !scope.Paints(*fragment.GeneratingBox))
    {
      PaintRenderedLegend(context, fragment, borderBox.Location(), scope, deviceScaleFactor);
      return;
    }
    auto paintBorders = [&](BleedAvoidance bleed)
    {
      GraphicsContextStateSaver stateSaver(context, fragment.RareData().LegendGap.has_value());
      if (fragment.RareData().LegendGap)
      {
        auto gap = *fragment.RareData().LegendGap;
        gap.MoveBy(borderBox.Location());
        context.ClipOut(SnapRectToDevicePixels(gap, deviceScaleFactor));
      }
      PaintFragmentBorders(context, style, decorationRect, deviceScaleFactor, RectEdges<bool> {true}, bleed);
    };
    auto area = FragmentBackgroundArea {};
    area.BoxStyle = &style;
    area.Rect = decorationRect;
    area.ImageRect = decorationRect;
    area.Border = FragmentBorderWidths(fragment);
    area.Padding = FragmentPadding(fragment, area.Border);
    area.TextFragment = &fragment;
    area.TextOffset = borderBox.Location();
    // Table cells don't keep their backgrounds from bleeding past rounded borders, as other boxes do.
    const auto &box = *fragment.GeneratingBox;
    if (box.IsScrollContainer())
    {
      // @see https://drafts.csswg.org/css-backgrounds-3/#valdef-background-attachment-local
      auto insets = area.Border + fragment.ScrollbarSpace;
      area.ScrollClip = decorationRect;
      Contract(area.ScrollClip, insets);
      auto scrolled = fragment.ScrollableOverflow;
      scrolled.MoveBy(borderBox.Location() - FragmentScrollOffset(box, scope));
      area.ScrolledRect = LayoutRect(scrolled.X() - insets.Left(), scrolled.Y() - insets.Top(),
                                     scrolled.Width() + insets.Left() + insets.Right(),
                                     scrolled.Height() + insets.Top() + insets.Bottom());
    }
    auto bleed = box.IsTableCell() || box.IsInternalTableBox()
                   ? BleedAvoidance::None
                   : FragmentBleedAvoidance(style, deviceScaleFactor);
    // The outer box shadow goes under it all.
    // The theme paints a control with a native appearance, before what of its style it leaves to it.
    const auto *control = css::computed::IsNativeAppearance(style.UsedAppearance())
                            ? scope.Tree->GeneratingElement(box)
                            : nullptr;
    const auto &theme = RenderTheme::Singleton();
    using ControlPaintPhase = RenderTheme::ControlPaintPhase;
    area.CarriesShadow = fragment.PaintsOwnBackground && !control
                         && FragmentShadowGoesWithBackground(style, bleed, box.IsTableCell(), false);
    GraphicsContextStateSaver partStateSaver(context, fragment.RareData().Unbroken.has_value());
    ClipToFragmentPart(context, fragment, borderBox, deviceScaleFactor);
    if (!area.CarriesShadow)
    {
      PaintBoxShadow(context, deviceScaleFactor, decorationRect, style, css::computed::ShadowStyle::Normal);
    }
    GraphicsContextStateSaver bleedStateSaver(context, false);
    if (bleed == BleedAvoidance::UseTransparencyLayer)
    {
      bleedStateSaver.Save();
      BorderShape::ShapeForBorderRect(style, decorationRect).ClipToOuterShape(context, deviceScaleFactor);
      context.BeginTransparencyLayer(1);
    }
    // A background painted over its borders comes after them.
    auto bordersFirst = bleed == BleedAvoidance::BackgroundOverBorder;
    auto paintsStyle =
      !control
      || theme.PaintControl(context, *control, style, decorationRect, ControlPaintPhase::Background,
                            SliderTrackRect(fragment, decorationRect, scope));
    if (paintsStyle && fragment.PaintsOwnBorders && bordersFirst)
    {
      paintBorders(bleed);
    }
    if (paintsStyle && fragment.PaintsOwnBackground
        && fragment.GeneratingBox.get() != scope.CanvasBackgroundBox && HasFragmentBackground(style))
    {
      area.LayersStyle = &style;
      area.Bleed = bleed;
      PaintFragmentBackground(context, area, scope, deviceScaleFactor);
    }
    if (control && paintsStyle)
    {
      theme.PaintControl(context, *control, style, decorationRect, ControlPaintPhase::Decorations);
    }
    PaintBoxShadow(context, deviceScaleFactor, decorationRect, style, css::computed::ShadowStyle::Inset);
    if (paintsStyle && fragment.PaintsOwnBorders && !bordersFirst
        && (!control
            || theme.PaintControl(context, *control, style, decorationRect, ControlPaintPhase::Border)))
    {
      paintBorders(bleed);
    }
    if (bleed == BleedAvoidance::UseTransparencyLayer)
    {
      context.EndTransparencyLayer();
      bleedStateSaver.Restore();
    }
    if (fragment.RareData().Unbroken)
    {
      partStateSaver.Restore();
    }
    PaintBackgroundsInCells(context, fragment, borderBox, scope, deviceScaleFactor);
    PaintColumnRules(context, fragment, borderBox, scope, deviceScaleFactor);
    if (!ScrollsOnLayer(context, fragment, scope))
    {
      PaintFragmentScrollbars(context, fragment, borderBox, scope);
    }
    WithListBoxPainter(context, fragment, borderBox.Location(), scope,
                       [&](const ListBoxPainter &painter, const LayoutRect &paddingBox)
                       {
                         GraphicsContextStateSaver stateSaver(context);
                         ClipToControlPaddingBox(context, style, borderBox, paddingBox, deviceScaleFactor);
                         painter.PaintBackgrounds();
                       });
    PaintRenderedLegend(context, fragment, borderBox.Location(), scope, deviceScaleFactor);
  }

  namespace
  {
    /// @brief Paints the collapsed borders of the table whose fragment is @p fragment, at @p offset.
    void PaintCollapsedBorderLines(GraphicsContext &context, const layout::BoxFragment &fragment,
                                   LayoutPoint offset, float deviceScaleFactor) noexcept
    {
      auto antialias = BorderPainter::ShouldAntialiasLines(context);
      for (const auto &line : fragment.RareData().CollapsedBorders)
      {
        if (!line.Colour.IsVisible())
        {
          continue;
        }
        auto rect = line.Rect;
        rect.MoveBy(offset);
        BorderPainter::DrawLineForBoxSide(context, deviceScaleFactor, RectF(rect), line.Side, line.Colour,
                                          line.Style, 0.f, 0.f, antialias);
      }
    }
  }

  bool PaintsDecorationsWithContent(const layout::BoxFragment &fragment,
                                    const FragmentPaintScope &scope) noexcept
  {
    return fragment.SVG && !IsPaintedSeparately(fragment) && IsolatesBlending(*fragment.GeneratingBox, scope);
  }

  void PaintBlockDecorations(GraphicsContext &context, const layout::BoxFragment &fragment,
                             LayoutPoint offset, const FragmentPaintScope &scope, float deviceScaleFactor,
                             const layout::Box *layer) noexcept
  {
    GraphicsContextStateSaver clipSaver(context, false);
    // What clips an inline box painted as a layer has been applied, and has scrolled it.
    if (!layer)
    {
      EnterFragmentFlow(context, clipSaver, fragment, offset, scope, deviceScaleFactor);
    }
    auto visible = LayoutRect(context.ClipBounds());
    visible.Inflate(scope.HighlightReach);
    for (const auto &child : layer ? Span<const layout::BoxFragment>(fragment.Children)
                                   : ChildrenPaintedIn(fragment, offset, visible, scope))
    {
      if (IsPaintedSeparately(child) || SkipsFlowChild(fragment, child, layer))
      {
        continue;
      }
      auto borderBox = child.BorderBoxRect;
      borderBox.MoveBy(offset);
      if (IsPaintedOutside(child, borderBox.Location(), visible) && !HoldsLayeredScroller(child, scope))
      {
        continue;
      }
      if (!PaintsDecorationsWithContent(child, scope))
      {
        PaintBoxDecorations(context, child, borderBox, scope, deviceScaleFactor);
      }
      if (ScrollsOnLayer(context, child, scope))
      {
        // All of it, as nothing else goes over it.
        PaintLayeredScroller(child, borderBox.Location(), scope, deviceScaleFactor);
        continue;
      }
      PaintBlockDecorations(context, child, borderBox.Location(), scope, deviceScaleFactor);
    }
    // A table's go over its cells' backgrounds.
    PaintCollapsedBorderLines(context, fragment, offset, deviceScaleFactor);
  }

  namespace
  {
    void PaintRenderedLegend(GraphicsContext &context, const layout::BoxFragment &fragment,
                             LayoutPoint offset, const FragmentPaintScope &scope,
                             float deviceScaleFactor) noexcept
    {
      if (!fragment.RareData().LegendGap)
      {
        return;
      }
      for (const auto &child : fragment.Children)
      {
        if (child.GeneratingBox->IsRenderedLegend() && !IsLayerFragment(child))
        {
          auto borderBox = child.BorderBoxRect;
          borderBox.MoveBy(offset);
          PaintWholeFragment(context, child, borderBox, scope, deviceScaleFactor);
        }
      }
    }
  }

  List<LayoutRect> FragmentColumnRules(const layout::BoxFragment &fragment, LayoutPoint offset) noexcept
  {
    List<LayoutRect> rules;
    const auto &style = fragment.GeneratingBox->Style();
    if (fragment.RareData().ColumnSets.empty()
        || CollapsedBorderStyle(style.ColumnRuleStyle()) <= css::computed::BorderStyle::Hidden
        || css::computed::ColumnRuleIsTransparent(style))
    {
      return rules;
    }
    auto thickness = css::ToUsed<LayoutUnit>(style.ColumnRuleWidth(), style.UsedZoomForLength());
    auto writingMode = style.GetWritingMode();
    auto ltr = writingMode.IsLogicalLeftInlineStart();
    auto vertical = writingMode.IsVertical();
    auto contentWidth = vertical ? fragment.ContentBoxRect.Height() : fragment.ContentBoxRect.Width();
    for (const auto &set : fragment.RareData().ColumnSets)
    {
      auto ruleLogicalLeft = ltr ? 0_lu : contentWidth;
      auto columnLogicalLeft = ruleLogicalLeft;
      auto height = set.ColumnHeight + set.RuleOverflow;
      if (set.IsLast)
      {
        const auto &content = fragment.ContentBoxRect;
        auto contentBottom = !vertical                      ? content.MaxY()
                             : writingMode.IsBlockFlipped() ? fragment.BorderBoxRect.Width() - content.X()
                                                            : content.MaxX();
        height = std::max(height, contentBottom - set.Top);
      }
      for (uint32 index = 0; index + 1 < set.RuledColumnCount; ++index)
      {
        if (ltr)
        {
          ruleLogicalLeft += fragment.RareData().ColumnWidth + fragment.RareData().ColumnGap / 2;
          columnLogicalLeft += fragment.RareData().ColumnWidth + fragment.RareData().ColumnGap;
        }
        else
        {
          ruleLogicalLeft -= fragment.RareData().ColumnWidth + fragment.RareData().ColumnGap / 2;
          columnLogicalLeft -= fragment.RareData().ColumnWidth + fragment.RareData().ColumnGap;
        }
        // Across the set's block extent, which starts at its block-start edge.
        if (!vertical)
        {
          rules.emplace_back(offset.X() + fragment.ContentBoxRect.X() + ruleLogicalLeft - thickness / 2,
                             offset.Y() + set.Top, thickness, height);
        }
        else
        {
          auto blockStart =
            writingMode.IsBlockFlipped() ? fragment.BorderBoxRect.Width() - set.Top - height : set.Top;
          rules.emplace_back(offset.X() + blockStart,
                             offset.Y() + fragment.ContentBoxRect.Y() + ruleLogicalLeft - thickness / 2,
                             height, thickness);
        }
        ruleLogicalLeft = columnLogicalLeft;
      }
    }
    return rules;
  }

  namespace
  {
    /// @brief Paints the rules between the columns of the multi-column container @p fragment, at @p
    /// borderBox, with its background, as the render tree's column sets paint them: clipped with its content
    /// if it clips its overflow, and scrolled with it.
    void PaintColumnRules(GraphicsContext &context, const layout::BoxFragment &fragment,
                          const LayoutRect &borderBox, const FragmentPaintScope &scope,
                          float deviceScaleFactor) noexcept
    {
      if (fragment.RareData().ColumnSets.empty())
      {
        return;
      }
      const auto &box = *fragment.GeneratingBox;
      const auto &style = box.Style();
      auto clips = box.ClipsOverflow();
      GraphicsContextStateSaver stateSaver(context, clips);
      auto offset = borderBox.Location();
      if (clips)
      {
        ApplyFragmentOverflowClip(context, FragmentOverflowClipOf(fragment, offset), deviceScaleFactor);
        offset -= FragmentScrollOffset(box, scope);
      }
      auto writingMode = style.GetWritingMode();
      auto ltr = writingMode.IsLogicalLeftInlineStart();
      auto side = writingMode.IsVertical() ? (ltr ? BoxSide::Top : BoxSide::Bottom)
                                           : (ltr ? BoxSide::Left : BoxSide::Right);
      for (const auto &rule : FragmentColumnRules(fragment, offset))
      {
        BorderPainter::DrawLineForBoxSide(context, deviceScaleFactor, RectF(SnappedRectI(rule)), side,
                                          style.ColorResolvingCurrentColor(css::PropertyId::ColumnRuleColor),
                                          CollapsedBorderStyle(style.ColumnRuleStyle()), 0.f, 0.f,
                                          BorderPainter::ShouldAntialiasLines(context));
      }
    }
  }
}
