/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Layout/Integration/Inline/LayoutIntegrationInlineContentPainter.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/LayoutIntegrationInlineContent.hpp"
#include "Krystal.Web/Painting/Boxes/OutlinePainter.hpp"
#include "Krystal.Web/Rendering/Painting/EllipsisBoxPainter.hpp"
#include "Krystal.Web/Rendering/Painting/InlineBoxPainter.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/Painting/RenderOutlinePainter.hpp"
#include "Krystal.Web/Rendering/Painting/TextBoxPainter.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"

namespace krys::web::layout_integration
{
  InlineContentPainter::InlineContentPainter(PaintInfo &paintInfo, const LayoutPoint &paintOffset,
                                             const RenderInline *inlineBoxWithLayer,
                                             const InlineContent &inlineContent,
                                             const RenderBlockFlow &root) noexcept
      : _paintInfo(paintInfo), _paintOffset(paintOffset), _inlineBoxWithLayer(inlineBoxWithLayer),
        _inlineContent(inlineContent), _root(root)
  {
    _damageRect = _paintInfo.Rect;
    _damageRect.MoveBy(-_paintOffset);
  }

  void InlineContentPainter::PaintEllipsis(size_t lineIndex) noexcept
  {
    if ((_paintInfo.Phase != PaintPhase::Foreground && _paintInfo.Phase != PaintPhase::TextClip)
        || css::used::Visibility(Root().Style()) != css::computed::Visibility::Visible)
    {
      return;
    }

    auto lineBox =
      inline_iterator::LineBox {inline_iterator::InlineContentLineBoxPath {_inlineContent, lineIndex}};
    if (!lineBox.HasEllipsis())
    {
      return;
    }
    EllipsisBoxPainter {lineBox, _paintInfo, _paintOffset, Root().SelectionForegroundColor(),
                        Root().SelectionBackgroundColor()}
      .Paint();
  }

  void InlineContentPainter::PaintDisplayBox(const inline_display::Box &box) noexcept
  {
    auto hasDamage = [&](auto &box)
    {
      auto rect = EnclosingLayoutRect(box.InkOverflow());
      Root().FlipForWritingMode(rect);
      // FIXME: This should test for intersection but horizontal ink overflow is miscomputed in a few cases
      // (like with negative letter-spacing).
      return _damageRect.MaxY() > rect.Y() && _damageRect.Y() < rect.MaxY();
    };

    if (box.IsFullyTruncated())
    {
      // Fully truncated boxes are visually empty and they don't show their descendants either (unlike
      // visibility property).
      return;
    }

    if (box.IsLineBreak())
    {
      return;
    }

    if (box.IsInlineBox())
    {
      if (!box.IsVisible() || !hasDamage(box))
      {
        return;
      }
      // Don't paint inline boxes wrapping block-in-inline.
      if (_inlineContent.IsInlineBoxWrapperForBlockLevelBox(box))
      {
        return;
      }

      auto canSkipInlineBoxPainting = [&]()
      {
        if (_paintInfo.Phase != PaintPhase::Foreground)
        {
          return false;
        }

        // The root inline box only has to paint a background for ::first-line style.
        bool isFirstLineBox = !box.LineIndex();
        if (box.IsRootInlineBox() && (!isFirstLineBox || &box.Style() == &box.LayoutBox().Style()))
        {
          return true;
        }

        return false;
      }();

      if (canSkipInlineBoxPainting)
      {
        return;
      }

      auto inlineBoxPaintInfo = PaintInfo {_paintInfo};
      inlineBoxPaintInfo.Phase =
        _paintInfo.Phase == PaintPhase::ChildOutlines ? PaintPhase::Outline : _paintInfo.Phase;
      inlineBoxPaintInfo.OutlineObjects = &_outlineObjects;

      InlineBoxPainter {_inlineContent, box, inlineBoxPaintInfo, _paintOffset}.Paint();
      return;
    }

    if (box.IsText())
    {
      auto hasVisibleDamage = box.GetText().Length() && box.IsVisible() && hasDamage(box);
      if (!hasVisibleDamage)
      {
        return;
      }

      TextBoxPainter {_inlineContent, box, box.Style(), _paintInfo, _paintOffset}.Paint();
      return;
    }

    if (auto *renderer = DynamicDowncast<RenderBox>(box.LayoutBox().RendererForIntegration()); renderer)
    {
      if (_paintInfo.ShouldPaintWithinRoot(*renderer))
      {
        // FIXME: Painting should not require a non-const renderer.
        auto &paintRenderer = const_cast<RenderBox &>(*renderer);
        auto flippedOffset = FlippedContentOffsetIfNeeded(*renderer);
        if (box.IsBlockLevelBox())
        {
          // Blocks-in-inline.
          auto paintInfoForChild = _root.PaintInfoForBlockChildren(_paintInfo);
          paintRenderer.Paint(paintInfoForChild, flippedOffset);
        }
        else
        {
          paintRenderer.PaintAsInlineBlock(_paintInfo, flippedOffset);
        }
      }
    }
  }

  void InlineContentPainter::Paint() noexcept
  {
    auto layerPaintScope = LayerPaintScope {_inlineBoxWithLayer};

    auto lastBoxLineIndex = Maybe<size_t> {};

    auto paintLineEndingEllipsisIfApplicable = [&](Maybe<size_t> currentLineIndex)
    {
      // Since line ending ellipsis belongs to the line structure but we don't have the concept of painting
      // the line itself let's paint it when we are either at the end of the content or finished painting a
      // line with ellipsis. While normally ellipsis is on the last line, -webkit-line-clamp can make us put
      // ellipsis on any line.
      if (_inlineBoxWithLayer)
      {
        // Line ending ellipsis is never on the inline box (with layer).
        return;
      }
      if (lastBoxLineIndex && (!currentLineIndex || *lastBoxLineIndex != currentLineIndex))
      {
        PaintEllipsis(*lastBoxLineIndex);
      }
    };

    for (auto &box : _inlineContent.BoxesForRect(_damageRect))
    {
      if (!box.LayoutBox().RendererForIntegration())
      {
        // No renderer means damaged content, and we should have bailed out earlier at LineLayout::paint.
        krys_debug_assert(false);
        return;
      }

      auto shouldPaintBoxForPhase = [&]
      {
        switch (_paintInfo.Phase)
        {
          case PaintPhase::ChildOutlines:         return box.IsNonRootInlineBox() || box.IsBlockLevelBox();
          case PaintPhase::SelfOutline:           return box.IsRootInlineBox();
          case PaintPhase::Outline:               return box.IsInlineBox() || box.IsBlockLevelBox();
          case PaintPhase::Mask:                  return box.IsInlineBox();
          case PaintPhase::Float:
          case PaintPhase::ChildBlockBackground:
          case PaintPhase::ChildBlockBackgrounds: return box.IsBlockLevelBox();
          default:                                return true;
        }
      };

      bool includedInPaintScope = layerPaintScope.TestIsIncludesAndUpdate(box);

      if (includedInPaintScope && shouldPaintBoxForPhase())
      {
        paintLineEndingEllipsisIfApplicable(box.LineIndex());
        PaintDisplayBox(box);
      }
      lastBoxLineIndex = box.LineIndex();
    }
    paintLineEndingEllipsisIfApplicable({});

    RenderOutlinePainter outlinePainter {_paintInfo};
    for (auto *renderInline : _outlineObjects)
    {
      outlinePainter.PaintOutline(*renderInline, _paintOffset);
    }
  }

  LayoutPoint
    InlineContentPainter::FlippedContentOffsetIfNeeded(const RenderBox &childRenderer) const noexcept
  {
    if (Root().GetWritingMode().IsBlockFlipped())
    {
      return Root().FlipForWritingModeForChild(childRenderer, _paintOffset);
    }
    return _paintOffset;
  }

  const RenderBlock &InlineContentPainter::Root() const noexcept
  {
    return _root;
  }

  LayerPaintScope::LayerPaintScope(const RenderInline *inlineBoxWithLayer) noexcept
      : _inlineBoxWithLayer(inlineBoxWithLayer ? inlineBoxWithLayer->LayoutBox() : nullptr)
  {
  }

  bool LayerPaintScope::TestIsIncludesAndUpdate(const inline_display::Box &box) noexcept
  {
    auto isInside = [](auto &displayBox, auto &inlineBox)
    {
      krys_debug_assert(inlineBox.IsInlineBox());

      if (displayBox.IsRootInlineBox())
      {
        return false;
      }

      for (auto *box = &displayBox.LayoutBox().Parent(); box->IsInlineBox(); box = &box->Parent())
      {
        if (box == &inlineBox)
        {
          return true;
        }
      }
      return false;
    };

    if (_inlineBoxWithLayer == &box.LayoutBox())
    {
      return true;
    }
    if (_inlineBoxWithLayer && !isInside(box, *_inlineBoxWithLayer))
    {
      return false;
    }
    if (_currentExcludedInlineBox && isInside(box, *_currentExcludedInlineBox))
    {
      return false;
    }

    if (box.IsRootInlineBox())
    {
      return true;
    }

    _currentExcludedInlineBox = nullptr;

    if (box.IsText() || box.IsLineBreak())
    {
      return true;
    }

    auto *renderer = DynamicDowncast<RenderLayerModelObject>(box.LayoutBox().RendererForIntegration());
    bool hasSelfPaintingLayer = renderer && renderer->HasSelfPaintingLayer();

    if (hasSelfPaintingLayer && box.IsNonRootInlineBox())
    {
      _currentExcludedInlineBox = &Downcast<layout::ElementBox>(box.LayoutBox());
    }

    return !hasSelfPaintingLayer;
  }
}
