/*
 * Copyright (C) 2004-2017 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/RenderTreeAsText.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Core/Strings/HexNumber.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Dom/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorTextBox.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderFileUploadControl.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderCounter.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListItem.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListMarker.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderLineBreak.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGContainer.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGImage.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceContainer.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGRoot.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGShape.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGGradientStop.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGInlineText.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGText.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderTreeAsText.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCell.hpp"

namespace krys::web
{
  namespace
  {
    void WriteLayers(TextStream &ts, const RenderLayer &rootLayer, RenderLayer &layer,
                     const LayoutRect &paintRect, EnumSet<RenderAsTextFlag> behavior) noexcept;

    void PrintBorderStyle(TextStream &ts, const css::computed::BorderStyle borderStyle) noexcept
    {
      switch (borderStyle)
      {
        case css::computed::BorderStyle::None:   ts << "none"; break;
        case css::computed::BorderStyle::Hidden: ts << "hidden"; break;
        case css::computed::BorderStyle::Inset:  ts << "inset"; break;
        case css::computed::BorderStyle::Groove: ts << "groove"; break;
        case css::computed::BorderStyle::Ridge:  ts << "ridge"; break;
        case css::computed::BorderStyle::Outset: ts << "outset"; break;
        case css::computed::BorderStyle::Dotted: ts << "dotted"; break;
        case css::computed::BorderStyle::Dashed: ts << "dashed"; break;
        case css::computed::BorderStyle::Solid:  ts << "solid"; break;
        case css::computed::BorderStyle::Double: ts << "double"; break;
      }

      ts << ' ';
    }

    KRYS_NODISCARD utf8_string GetTagName(Node *n) noexcept
    {
      if (n->NodeType() == dom::NodeType::DOCUMENT_NODE)
      {
        return {};
      }
      if (n->NodeType() == dom::NodeType::COMMENT_NODE)
      {
        return u8"COMMENT";
      }
      return n->NodeName();
    }
  }

  utf8_string QuoteAndEscapeNonPrintables(utf8_stringview s) noexcept
  {
    StringBuilder result;
    result.Append('"');
    auto appendCodeUnit = [&](uint32 c)
    {
      if (c == '\\')
      {
        result.Append("\\\\");
      }
      else if (c == '"')
      {
        result.Append("\\\"");
      }
      else if (c == '\n' || c == text::NoBreakSpace)
      {
        result.Append(' ');
      }
      else
      {
        if (c >= 0x20 && c < 0x7F)
        {
          result.Append(static_cast<char>(c));
        }
        else
        {
          result.Append("\\x{", Hex(c, HexConversionMode::Uppercase), '}');
        }
      }
    };
    // Characters are escaped as UTF-16 code units, as the dumps expect.
    for (auto it = text::CodePointIterator(s); !it.AtEnd(); ++it)
    {
      char32 c = *it;
      if (c >= 0x10000)
      {
        appendCodeUnit(0xD800 + ((c - 0x10000) >> 10));
        appendCodeUnit(0xDC00 + ((c - 0x10000) & 0x3FF));
      }
      else
      {
        appendCodeUnit(c);
      }
    }
    result.Append('"');
    return krys::move(result).ToString();
  }

  void RenderTreeAsText::WriteRenderObject(TextStream &ts, const RenderObject &o,
                                           EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    ts << o.RenderName();

    if (behavior.contains(RenderAsTextFlag::ShowAddresses))
    {
      ts << ' ' << static_cast<const void *>(&o);
    }

    // FIXME: This should log even when value->value is zero.
    if (auto value = o.Style().UsedZIndex().TryValue(); value && value->Value)
    {
      ts << " zI: " << static_cast<int32>(value->Value);
    }

    if (o.GetNode())
    {
      utf8_string tagName = GetTagName(o.GetNode());
      // FIXME: Temporary hack to make tests pass by simulating the old generated content output.
      if (o.IsPseudoElement() || (o.Parent() && o.Parent()->IsPseudoElement()))
      {
        tagName.clear();
      }
      if (!tagName.empty())
      {
        ts << " {" << tagName << '}';
      }
    }

    LayoutRect r;
    if (auto *text = DynamicDowncast<RenderText>(o))
    {
      r = LayoutRect(text->LinesBoundingBox());
    }
    else if (auto *br = DynamicDowncast<RenderLineBreak>(o); br && br->IsBR())
    {
      r = LayoutRect(br->LinesBoundingBox());
    }
    else if (auto *inlineFlow = DynamicDowncast<RenderInline>(o))
    {
      r = LayoutRect(inlineFlow->LinesBoundingBox());
    }
    else if (auto *cell = DynamicDowncast<RenderTableCell>(o))
    {
      // FIXME: Deliberately dump the "inner" box of table cells, since that is what current results reflect.
      // We'd like to clean up the results to dump both the outer box and the intrinsic padding so that both
      // bits of information are captured by the results.
      r = LayoutRect(cell->X(), cell->Y() + cell->IntrinsicPaddingBefore(), cell->Width(),
                     cell->Height() - cell->IntrinsicPaddingBefore() - cell->IntrinsicPaddingAfter());
    }
    else if (auto *box = DynamicDowncast<RenderBox>(o))
    {
      r = box->FrameRect();
    }
    // FIXME: Convert layout test results to report sub-pixel values, in the meantime using enclosingRectI
    // for consistency with old results.
    ts << ' ' << EnclosingRectI(r);

    // The SVG painting features and visual overflow of the layer-based SVG renderers (RenderSVGModelObject)
    // aren't written: there are none, and the legacy ones write theirs (SVGRenderTreeAsText.cpp).

    if (auto *renderElement = DynamicDowncast<RenderElement>(o))
    {
      if (auto *control = DynamicDowncast<RenderFileUploadControl>(*renderElement))
      {
        ts << ' ' << QuoteAndEscapeNonPrintables(control->FileTextValue());
      }

      if (renderElement->Parent())
      {
        Colour color = renderElement->Style().ColorResolvingCurrentColor(css::PropertyId::Color);
        if (!EqualIgnoringSemanticColour(
              renderElement->Parent()->Style().ColorResolvingCurrentColor(css::PropertyId::Color), color))
        {
          ts << " [color=" << SerialisationForRenderTreeAsText(color) << ']';
        }

        // Do not dump invalid or transparent backgrounds, since that is the default.
        Colour backgroundColor =
          renderElement->Style().ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
        if (!EqualIgnoringSemanticColour(
              renderElement->Parent()->Style().ColorResolvingCurrentColor(css::PropertyId::BackgroundColor),
              backgroundColor)
            && backgroundColor != Colour(Colour::transparentBlack))
        {
          ts << " [bgcolor=" << SerialisationForRenderTreeAsText(backgroundColor) << ']';
        }

        // The text stroke properties (-webkit-text-stroke-*) were dropped.
      }

      auto *box = DynamicDowncast<RenderBoxModelObject>(o);
      if (!box || Is<RenderLineBreak>(*box))
      {
        return;
      }

      LayoutUnit borderTop = box->BorderTop();
      LayoutUnit borderRight = box->BorderRight();
      LayoutUnit borderBottom = box->BorderBottom();
      LayoutUnit borderLeft = box->BorderLeft();
      bool overridden = renderElement->Style().BorderImageWidth().OverridesBorderWidths();
      if (box->IsFieldset())
      {
        auto &block = Downcast<RenderBlock>(*box);
        switch (o.GetWritingMode().BlockDirection())
        {
          case FlowDirection::TopToBottom: borderTop -= block.IntrinsicBorderForFieldset(); break;
          case FlowDirection::BottomToTop: borderBottom -= block.IntrinsicBorderForFieldset(); break;
          case FlowDirection::LeftToRight: borderLeft -= block.IntrinsicBorderForFieldset(); break;
          case FlowDirection::RightToLeft: borderRight -= block.IntrinsicBorderForFieldset(); break;
        }
      }
      if (borderTop || borderRight || borderBottom || borderLeft)
      {
        ts << " [border:";

        auto printBorder = [&](const LayoutUnit &width, const css::computed::BorderStyle &style,
                               const css::computed::Color &color)
        {
          if (!width)
          {
            ts << " none";
          }
          else
          {
            ts << " (" << width << "px ";
            PrintBorderStyle(ts, style);
            auto resolvedColor = renderElement->Style().ColorResolvingCurrentColor(color);
            ts << SerialisationForRenderTreeAsText(resolvedColor) << ')';
          }
        };

        const BorderValue *prevBorder = &renderElement->Style().BorderTop();
        printBorder(borderTop, renderElement->Style().BorderTopStyle(),
                    renderElement->Style().BorderTopColor());

        if (renderElement->Style().BorderRight() != *prevBorder || (overridden && borderRight != borderTop))
        {
          prevBorder = &renderElement->Style().BorderRight();
          printBorder(borderRight, renderElement->Style().BorderRightStyle(),
                      renderElement->Style().BorderRightColor());
        }

        if (renderElement->Style().BorderBottom() != *prevBorder
            || (overridden && borderBottom != borderRight))
        {
          prevBorder = &renderElement->Style().BorderBottom();
          printBorder(borderBottom, renderElement->Style().BorderBottomStyle(),
                      renderElement->Style().BorderBottomColor());
        }

        if (renderElement->Style().BorderLeft() != *prevBorder || (overridden && borderLeft != borderBottom))
        {
          prevBorder = &renderElement->Style().BorderLeft();
          printBorder(borderLeft, renderElement->Style().BorderLeftStyle(),
                      renderElement->Style().BorderLeftColor());
        }
        ts << ']';
      }

      // We want to show any layout padding, both CSS padding and intrinsic padding, so we can't just check
      // o.style().hasPadding().
      if (o.IsRenderMathMLBlock()
          && (box->PaddingTop() || box->PaddingRight() || box->PaddingBottom() || box->PaddingLeft()))
      {
        ts << " [";
        LayoutUnit cssTop = box->ComputedCSSPaddingTop();
        LayoutUnit cssRight = box->ComputedCSSPaddingRight();
        LayoutUnit cssBottom = box->ComputedCSSPaddingBottom();
        LayoutUnit cssLeft = box->ComputedCSSPaddingLeft();
        if (box->PaddingTop() != cssTop || box->PaddingRight() != cssRight
            || box->PaddingBottom() != cssBottom || box->PaddingLeft() != cssLeft)
        {
          ts << "intrinsic ";
          if (cssTop || cssRight || cssBottom || cssLeft)
          {
            ts << "+ CSS ";
          }
        }
        ts << "padding: " << RoundToInt(box->PaddingTop()) << ' ' << RoundToInt(box->PaddingRight()) << ' '
           << RoundToInt(box->PaddingBottom()) << ' ' << RoundToInt(box->PaddingLeft()) << ']';
      }
    }

    if (auto *cell = DynamicDowncast<RenderTableCell>(o))
    {
      ts << " [r=" << cell->RowIndex() << " c=" << cell->Col() << " rs=" << cell->RowSpan()
         << " cs=" << cell->ColSpan() << ']';
    }

    if (auto *listMarker = DynamicDowncast<RenderListMarker>(o))
    {
      auto markerText = listMarker->TextWithoutSuffix();
      if (!markerText.empty())
      {
        auto it = text::CodePointIterator(utf8_stringview {markerText});
        char32 first = *it;
        ++it;
        if (!it.AtEnd())
        {
          markerText = QuoteAndEscapeNonPrintables(markerText);
        }
        else
        {
          switch (first)
          {
            case text::Bullet:      markerText = u8"bullet"; break;
            case text::BlackSquare: markerText = u8"black square"; break;
            case text::WhiteBullet: markerText = u8"white bullet"; break;
            default:                markerText = QuoteAndEscapeNonPrintables(markerText);
          }
        }
        ts << ": " << markerText;
      }
    }

    WriteDebugInfo(ts, o, behavior);
  }

  void WriteDebugInfo(TextStream &ts, const RenderObject &object, EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    if (behavior.contains(RenderAsTextFlag::ShowIDAndClass))
    {
      if (auto *element = DynamicDowncast<web::Element>(object.GetNode()))
      {
        if (element->HasAttribute(u8"id"))
        {
          ts << " id=\"" << element->Id() << '"';
        }

        if (element->HasAttribute(u8"class"))
        {
          ts << " class=\"";
          auto classNames = element->ClassNames();
          for (size_t i = 0; i < classNames.size(); ++i)
          {
            if (i > 0)
            {
              ts << ' ';
            }
            ts << classNames[i].View();
          }
          ts << '"';
        }
      }
    }

    if (behavior.contains(RenderAsTextFlag::ShowLayoutState))
    {
      bool needsLayout = object.SelfNeedsLayout() || object.NeedsOutOfFlowMovementLayout()
                         || object.OutOfFlowChildNeedsLayout() || object.NormalChildNeedsLayout();
      if (needsLayout)
      {
        ts << " (needs layout:";
      }

      bool havePrevious = false;
      if (object.SelfNeedsLayout())
      {
        ts << " self";
        havePrevious = true;
      }

      if (object.NeedsOutOfFlowMovementLayout())
      {
        if (havePrevious)
        {
          ts << ',';
        }
        havePrevious = true;
        ts << " positioned movement";
      }

      if (object.NormalChildNeedsLayout())
      {
        if (havePrevious)
        {
          ts << ',';
        }
        havePrevious = true;
        ts << " child";
      }

      if (object.OutOfFlowChildNeedsLayout())
      {
        if (havePrevious)
        {
          ts << ',';
        }
        ts << " positioned child";
      }

      if (needsLayout)
      {
        ts << ')';
      }
    }

    if (behavior.contains(RenderAsTextFlag::ShowOverflow))
    {
      if (auto *box = DynamicDowncast<RenderBox>(object))
      {
        if (box->HasRenderOverflow())
        {
          LayoutRect layoutOverflow = box->LayoutOverflowRect();
          ts << " (layout overflow " << layoutOverflow.X().ToInt() << ',' << layoutOverflow.Y().ToInt() << ' '
             << layoutOverflow.Width().ToInt() << 'x' << layoutOverflow.Height().ToInt() << ')';

          if (box->HasVisualOverflow())
          {
            LayoutRect visualOverflow = box->VisualOverflowRect();
            ts << " (visual overflow " << visualOverflow.X().ToInt() << ',' << visualOverflow.Y().ToInt()
               << ' ' << visualOverflow.Width().ToInt() << 'x' << visualOverflow.Height().ToInt() << ')';
          }
        }
      }
    }
  }

  namespace
  {
    void WriteTextRuns(TextStream &ts, const RenderText &textRenderer) noexcept
    {
      auto writeTextRun = [&](const inline_iterator::TextBox &textRun)
      {
        ts << Indent;

        auto rect = textRun.VisualRectIgnoringBlockDirection();
        auto x = static_cast<int32>(rect.X());
        auto y = static_cast<int32>(rect.Y());
        // FIXME: Use non-logical width.
        auto logicalWidth =
          static_cast<int32>(std::ceil(rect.X() + (textRun.IsHorizontal() ? rect.Width() : rect.Height())))
          - x;
        // FIXME: Table cell adjustment is temporary until results can be updated.
        if (auto *tableCell = DynamicDowncast<RenderTableCell>(*textRenderer.ContainingBlock()))
        {
          y -= tableCell->IntrinsicPaddingBefore().Floor();
        }

        ts << "text run at (" << x << ',' << y << ") width " << logicalWidth;
        if (!textRun.IsLeftToRightDirection())
        {
          ts << " RTL";
        }
        ts << ": " << QuoteAndEscapeNonPrintables(textRun.OriginalText());
        if (textRun.HasHyphen())
        {
          ts << " + hyphen string "
             << QuoteAndEscapeNonPrintables(textRenderer.Style().HyphenString().View());
        }
        ts << '\n';
      };

      for (auto &run : inline_iterator::TextBoxesFor(textRenderer))
      {
        writeTextRun(run);
      }
    }
  }

  void Write(TextStream &ts, const RenderObject &renderer, EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    if (auto *svgShape = DynamicDowncast<LegacyRenderSVGShape>(renderer))
    {
      Write(ts, *svgShape, behavior);
      return;
    }
    if (auto *svgGradientStop = DynamicDowncast<RenderSVGGradientStop>(renderer))
    {
      WriteSVGGradientStop(ts, *svgGradientStop, behavior);
      return;
    }
    if (auto *svgResourceContainer = DynamicDowncast<LegacyRenderSVGResourceContainer>(renderer))
    {
      WriteSVGResourceContainer(ts, *svgResourceContainer, behavior);
      return;
    }
    if (auto *svgContainer = DynamicDowncast<LegacyRenderSVGContainer>(renderer))
    {
      WriteSVGContainer(ts, *svgContainer, behavior);
      return;
    }
    if (auto *svgRoot = DynamicDowncast<LegacyRenderSVGRoot>(renderer))
    {
      Write(ts, *svgRoot, behavior);
      return;
    }
    if (auto *text = DynamicDowncast<RenderSVGText>(renderer))
    {
      WriteSVGText(ts, *text, behavior);
      return;
    }
    if (auto *inlineText = DynamicDowncast<RenderSVGInlineText>(renderer))
    {
      WriteSVGInlineText(ts, *inlineText, behavior);
      return;
    }
    if (auto *svgImage = DynamicDowncast<LegacyRenderSVGImage>(renderer))
    {
      WriteSVGImage(ts, *svgImage, behavior);
      return;
    }

    ts << Indent;
    RenderTreeAsText::WriteRenderObject(ts, renderer, behavior);
    ts << '\n';

    TextStream::IndentScope indentScope(ts);
    if (auto *textRenderer = DynamicDowncast<RenderText>(renderer))
    {
      WriteTextRuns(ts, *textRenderer);
      return;
    }

    for (auto &child : ChildrenOfType<RenderObject>(Downcast<RenderElement>(renderer)))
    {
      if (child.HasLayer())
      {
        continue;
      }
      Write(ts, child, behavior);
    }

    // FIXME: The render trees of frames (RenderWidget), once there are any.
  }

  namespace
  {
    enum LayerPaintPhase
    {
      LayerPaintPhaseAll = 0,
      LayerPaintPhaseBackground = -1,
      LayerPaintPhaseForeground = 1,
    };

    template <typename TDumpRect>
    void WriteLayerUsingGeometryType(TextStream &ts, const RenderLayer &layer, const TDumpRect &layerBounds,
                                     const TDumpRect &backgroundClipRect, const TDumpRect &clipRect,
                                     LayerPaintPhase paintPhase, EnumSet<RenderAsTextFlag> behavior) noexcept
    {
      ts << Indent << "layer ";

      if (behavior.contains(RenderAsTextFlag::ShowAddresses))
      {
        ts << static_cast<const void *>(&layer) << ' ';
        if (auto *scrollableArea = layer.GetScrollableArea())
        {
          ts << "scrollableArea " << static_cast<const void *>(scrollableArea) << ' ';
        }
      }

      ts << layerBounds;

      if (!layerBounds.IsEmpty())
      {
        if (!backgroundClipRect.Contains(layerBounds))
        {
          ts << " backgroundClip " << backgroundClipRect;
        }
        if (!clipRect.Contains(layerBounds))
        {
          ts << " clip " << clipRect;
        }
      }

      if (layer.Renderer().HasNonVisibleOverflow())
      {
        if (auto *scrollableArea = layer.GetScrollableArea())
        {
          if (scrollableArea->GetScrollOffset().X())
          {
            ts << " scrollX " << scrollableArea->GetScrollOffset().X();
          }
          if (scrollableArea->GetScrollOffset().Y())
          {
            ts << " scrollY " << scrollableArea->GetScrollOffset().Y();
          }
          if (layer.GetRenderBox()
              && RoundToInt(layer.GetRenderBox()->ClientWidth()) != scrollableArea->ScrollWidth())
          {
            ts << " scrollWidth " << scrollableArea->ScrollWidth();
          }
          if (layer.GetRenderBox()
              && RoundToInt(layer.GetRenderBox()->ClientHeight()) != scrollableArea->ScrollHeight())
          {
            ts << " scrollHeight " << scrollableArea->ScrollHeight();
          }
        }
      }

      if (paintPhase == LayerPaintPhaseBackground)
      {
        ts << " layerType: background only";
      }
      else if (paintPhase == LayerPaintPhaseForeground)
      {
        ts << " layerType: foreground only";
      }

      // FIXME: Composited layers (ShowCompositedLayers).

      if (layer.IsolatesBlending())
      {
        ts << " isolatesBlending";
      }
      if (layer.HasBlendMode())
      {
        ts << " blendMode: " << BlendModeName(layer.GetBlendMode());
      }

      ts << '\n';
    }

    void WriteLayer(TextStream &ts, const RenderLayer &layer, const LayoutRect &layerBounds,
                    const LayoutRect &backgroundClipRect, const LayoutRect &clipRect,
                    LayerPaintPhase paintPhase = LayerPaintPhaseAll,
                    EnumSet<RenderAsTextFlag> behavior = {}) noexcept
    {
      WriteLayerUsingGeometryType<RectI>(ts, layer, SnappedRectI(layerBounds),
                                         SnappedRectI(backgroundClipRect), SnappedRectI(clipRect), paintPhase,
                                         behavior);
    }

    void WriteLayerRenderers(TextStream &ts, const RenderLayer &layer, LayerPaintPhase paintPhase,
                             EnumSet<RenderAsTextFlag> behavior) noexcept
    {
      if (paintPhase != LayerPaintPhaseBackground)
      {
        TextStream::IndentScope indentScope(ts);
        Write(ts, layer.Renderer(), behavior);
      }
    }

    KRYS_NODISCARD LayoutSize MaxLayoutOverflow(const RenderBox *box) noexcept
    {
      LayoutRect overflowRect = box->LayoutOverflowRect();
      return LayoutSize(overflowRect.MaxX(), overflowRect.MaxY());
    }

    void WriteLayers(TextStream &ts, const RenderLayer &rootLayer, RenderLayer &layer,
                     const LayoutRect &paintRect, EnumSet<RenderAsTextFlag> behavior) noexcept
    {
      // FIXME: Apply overflow to the root layer to not break every test. Complete hack. Sigh.
      LayoutRect paintDirtyRect(paintRect);
      if (&rootLayer == &layer)
      {
        paintDirtyRect.SetWidth(std::max<LayoutUnit>(paintDirtyRect.Width(),
                                                     rootLayer.GetRenderBox()->LayoutOverflowRect().MaxX()));
        paintDirtyRect.SetHeight(std::max<LayoutUnit>(paintDirtyRect.Height(),
                                                      rootLayer.GetRenderBox()->LayoutOverflowRect().MaxY()));
        layer.SetSize(
          layer.Size().ExpandedTo(SnappedSizeI(MaxLayoutOverflow(layer.GetRenderBox()), LayoutPoint(0, 0))));
        layer.SetNeedsPositionUpdate();
      }

      // Calculate the clip rects we should use.
      LayoutSize offsetFromRoot = layer.OffsetFromAncestor(&rootLayer);
      RenderLayer::ClipRectsContext clipRectsContext(&rootLayer, PaintingClipRects,
                                                     RenderLayer::ClipRectTemporaryOptions);
      auto rects = layer.CalculateRects(clipRectsContext, offsetFromRoot, paintDirtyRect);

      // Ensure our lists are up-to-date.
      layer.UpdateLayerListsIfNeeded();
      layer.UpdateDescendantDependentFlags();

      bool shouldPaint =
        (behavior.contains(RenderAsTextFlag::ShowAllLayers))
          ? true
          : layer.IntersectsDamageRect(rects.LayerBounds(), rects.DirtyBackgroundRect().Rect(), &rootLayer,
                                       layer.OffsetFromAncestor(&rootLayer));
      auto negativeZOrderLayers = layer.NegativeZOrderLayers();
      bool paintsBackgroundSeparately = negativeZOrderLayers.size() > 0;
      if (shouldPaint && paintsBackgroundSeparately)
      {
        WriteLayer(ts, layer, rects.LayerBounds(), rects.DirtyBackgroundRect().Rect(),
                   rects.DirtyForegroundRect().Rect(), LayerPaintPhaseBackground, behavior);
        WriteLayerRenderers(ts, layer, LayerPaintPhaseBackground, behavior);
      }

      if (negativeZOrderLayers.size())
      {
        if (behavior.contains(RenderAsTextFlag::ShowLayerNesting))
        {
          ts << Indent << " negative z-order list (" << static_cast<uint64>(negativeZOrderLayers.size())
             << ")\n";
          ts.IncreaseIndent();
        }

        for (auto *currLayer : negativeZOrderLayers)
        {
          WriteLayers(ts, rootLayer, *currLayer, paintDirtyRect, behavior);
        }

        if (behavior.contains(RenderAsTextFlag::ShowLayerNesting))
        {
          ts.DecreaseIndent();
        }
      }

      if (shouldPaint)
      {
        WriteLayer(ts, layer, rects.LayerBounds(), rects.DirtyBackgroundRect().Rect(),
                   rects.DirtyForegroundRect().Rect(),
                   paintsBackgroundSeparately ? LayerPaintPhaseForeground : LayerPaintPhaseAll, behavior);

        if (behavior.contains(RenderAsTextFlag::ShowLayerFragments))
        {
          LayerFragments layerFragments;
          layer.CollectFragments(layerFragments, &rootLayer, paintDirtyRect,
                                 RenderLayer::ExcludeCompositedPaginatedLayers, PaintingClipRects,
                                 RenderLayer::ClipRectTemporaryOptions, offsetFromRoot);

          if (layerFragments.size() > 1)
          {
            ts.IncreaseIndent(2);
            for (uint64 i = 0; i < layerFragments.size(); ++i)
            {
              const auto &fragment = layerFragments[i];
              ts << Indent << " fragment " << i << ": bounds in layer " << fragment.LayerBounds()
                 << " fragment bounds ";
              if (auto boundingBox = fragment.BoundingBox())
              {
                ts << *boundingBox;
              }
              else
              {
                ts << "nullopt";
              }
              ts << "\n";
            }
            ts.DecreaseIndent(2);
          }
        }

        WriteLayerRenderers(
          ts, layer, paintsBackgroundSeparately ? LayerPaintPhaseForeground : LayerPaintPhaseAll, behavior);
      }

      auto normalFlowLayers = layer.NormalFlowLayers();
      if (normalFlowLayers.size())
      {
        if (behavior.contains(RenderAsTextFlag::ShowLayerNesting))
        {
          ts << Indent << " normal flow list (" << static_cast<uint64>(normalFlowLayers.size()) << ")\n";
          ts.IncreaseIndent();
        }

        for (auto *currLayer : normalFlowLayers)
        {
          WriteLayers(ts, rootLayer, *currLayer, paintDirtyRect, behavior);
        }

        if (behavior.contains(RenderAsTextFlag::ShowLayerNesting))
        {
          ts.DecreaseIndent();
        }
      }

      auto positiveZOrderLayers = layer.PositiveZOrderLayers();
      if (positiveZOrderLayers.size())
      {
        size_t layerCount = positiveZOrderLayers.size();

        if (layerCount)
        {
          if (behavior.contains(RenderAsTextFlag::ShowLayerNesting))
          {
            ts << Indent << " positive z-order list (" << static_cast<uint64>(layerCount) << ")\n";
            ts.IncreaseIndent();
          }

          for (auto *currLayer : positiveZOrderLayers)
          {
            WriteLayers(ts, rootLayer, *currLayer, paintDirtyRect, behavior);
          }

          if (behavior.contains(RenderAsTextFlag::ShowLayerNesting))
          {
            ts.DecreaseIndent();
          }
        }
      }
    }

    KRYS_NODISCARD TextStream CreateTextStream(const Document &) noexcept
    {
      return TextStream {
        TextStream::LineMode::MultipleLine,
        {TextStream::Formatting::SVGStyleRect, TextStream::Formatting::LayoutUnitsAsIntegers}};
    }

    KRYS_NODISCARD utf8_string ExternalRepresentation(RenderBox &renderer,
                                                      EnumSet<RenderAsTextFlag> behavior) noexcept
    {
      auto ts = CreateTextStream(renderer.GetDocument());
      if (!renderer.HasLayer())
      {
        return ts.Release();
      }

      RenderLayer &layer = *renderer.Layer();
      WriteLayers(ts, layer, layer, layer.Rect(), behavior);
      // FIXME: The caret or selection (writeSelection).
      return ts.Release();
    }
  }

  TextStream CreateTextStream(const RenderView &view) noexcept
  {
    return CreateTextStream(view.GetDocument());
  }

  utf8_string ExternalRepresentation(Frame *frame, EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    krys_debug_assert(frame);
    krys_debug_assert(frame->Document());

    auto *document = frame->Document();
    if (!behavior.contains(RenderAsTextFlag::DontUpdateLayout))
    {
      (void)document->UpdateLayout();
    }

    auto *renderer = document->GetRenderView();
    if (!renderer)
    {
      return {};
    }

    return ExternalRepresentation(*renderer, behavior);
  }

  void ExternalRepresentationForFrame(TextStream &ts, Frame &frame,
                                      EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    krys_debug_assert(frame.Document());

    if (auto *root = frame.Document()->GetRenderView())
    {
      if (auto *layer = root->Layer())
      {
        WriteLayers(ts, *layer, *layer, layer->Rect(), behavior);
      }
    }
  }

  utf8_string ExternalRepresentation(web::Element *element, EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    krys_debug_assert(element);

    // This function doesn't support printing mode.
    krys_debug_assert(!behavior.contains(RenderAsTextFlag::PrintingMode));

    if (!behavior.contains(RenderAsTextFlag::DontUpdateLayout))
    {
      (void)element->NodeDocument().UpdateLayout();
    }

    auto *renderer = DynamicDowncast<RenderBox>(element->Renderer());
    if (!renderer)
    {
      return {};
    }

    behavior.Add(RenderAsTextFlag::ShowAllLayers);
    return ExternalRepresentation(*renderer, behavior);
  }

  namespace
  {
    void WriteCounterValuesFromChildren(TextStream &stream, const RenderElement *parent,
                                        bool &isFirstCounter) noexcept
    {
      if (!parent)
      {
        return;
      }
      for (auto &counter : ChildrenOfType<RenderCounter>(*parent))
      {
        if (!isFirstCounter)
        {
          stream << " ";
        }
        isFirstCounter = false;
        stream << counter.Text();
      }
    }
  }

  utf8_string CounterValueForElement(web::Element *element) noexcept
  {
    // Make sure the element is not freed during the layout.
    auto elementRef = ShareRef(*element);
    (void)element->NodeDocument().UpdateLayout();
    auto stream = CreateTextStream(element->NodeDocument());
    bool isFirstCounter = true;
    // The counter renderers should be children of :before or :after pseudo-elements.
    if (auto *before = element->BeforePseudoElement())
    {
      WriteCounterValuesFromChildren(stream, before->Renderer(), isFirstCounter);
    }
    if (auto *after = element->AfterPseudoElement())
    {
      WriteCounterValuesFromChildren(stream, after->Renderer(), isFirstCounter);
    }
    return stream.Release();
  }

  utf8_string MarkerTextForListItem(web::Element *element) noexcept
  {
    // Make sure the element is not freed during the layout.
    auto protectedElement = ShareRef(*element);
    (void)element->NodeDocument().UpdateLayout();

    auto *renderer = DynamicDowncast<RenderListItem>(element->Renderer());
    if (!renderer)
    {
      return {};
    }
    return utf8_string(renderer->MarkerTextWithoutSuffix());
  }
}
