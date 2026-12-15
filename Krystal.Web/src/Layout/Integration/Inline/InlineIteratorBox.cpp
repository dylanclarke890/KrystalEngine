/*
 * Copyright (C) 2019 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/CSS/Text/Used/HyphenateCharacter.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorInlineBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/LayoutIntegrationLineLayout.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderLineBreak.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"

namespace krys::web::inline_iterator
{
  const RenderText &InlineContentBoxPath::GetRenderText() const noexcept
  {
    return Downcast<RenderText>(Renderer());
  }

  TextRun InlineContentBoxPath::GetTextRun(TextRunMode mode) const noexcept
  {
    auto &style = GetBox().Style();
    auto expansion = GetBox().GetExpansion();
    auto logicalLeft = [&]
    {
      if (style.GetWritingMode().IsBidiLTR())
      {
        return VisualRectIgnoringBlockDirection().X()
               - (GetLine().LineBoxLeft() + GetLine().ContentLogicalLeft());
      }
      return GetLine().LineBoxRight()
             - (VisualRectIgnoringBlockDirection().MaxX() + GetLine().ContentLogicalLeft());
    };
    auto characterScanForCodePath = IsText() && !GetRenderText().CanUseSimpleFontCodePath();
    auto textRun =
      TextRun {.Text = mode == TextRunMode::Editing ? OriginalText() : GetBox().GetText().RenderedContent(),
               .Direction = Direction(),
               .XPos = logicalLeft(),
               .Expansion = expansion.HorizontalExpansion,
               .ExpansionBehavior = expansion.Behavior,
               .TabSize = css::UsedTabSize(style.TabSize(),
                                           css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()),
                                           style.UsedZoomForLength()),
               .CharacterScanForCodePath = characterScanForCodePath};
    return textRun;
  }

  TextBoxSelectableRange InlineContentBoxPath::SelectableRange() const noexcept
  {
    auto &box = GetBox();
    auto &textContent = box.GetText();
    auto extraTrailingLength = [&]() -> uint32
    {
      if (textContent.HasHyphen())
      {
        return static_cast<uint32>(css::used::HyphenateCharacter(box.Style()).View().size());
      }
      if (Downcast<layout::InlineTextBox>(box.LayoutBox()).IsCombined())
      {
        krys_debug_assert(textContent.RenderedContent().size() >= Length());
        return static_cast<uint32>(textContent.RenderedContent().size() - Length());
      }
      return 0;
    };
    auto partiallyVisibleContentLength = textContent.PartiallyVisibleContentLength();
    return {Start(),
            Length(),
            extraTrailingLength(),
            box.IsLineBreak(),
            partiallyVisibleContentLength ? Maybe<uint32>(static_cast<uint32>(*partiallyVisibleContentLength))
                                          : null,
            FormattingContextRoot().GetWritingMode().BidiDirection() != Direction()};
  }

  bool BoxIterator::operator==(const BoxIterator &other) const noexcept
  {
    if (AtEnd() && other.AtEnd())
    {
      return true;
    }

    return _box._path == other._box._path;
  }

  BoxIterator &BoxIterator::TraverseLineRightwardOnLine() noexcept
  {
    _box._path.TraverseNextBoxOnLine();
    return *this;
  }

  BoxIterator &BoxIterator::TraverseLineRightwardOnLineSkippingChildren() noexcept
  {
    _box._path.TraverseNextBoxOnLineSkippingChildren();
    return *this;
  }

  bool Box::IsSVGText() const noexcept
  {
    return IsText() && Renderer().IsRenderSVGInlineText();
  }

  WritingMode Box::GetWritingMode() const noexcept
  {
    return Style().GetWritingMode();
  }

  LeafBoxIterator Box::NextLineRightwardOnLine() const noexcept
  {
    return LeafBoxIterator(*this).TraverseLineRightwardOnLine();
  }

  LeafBoxIterator Box::NextLineLeftwardOnLine() const noexcept
  {
    return LeafBoxIterator(*this).TraverseLineLeftwardOnLine();
  }

  LeafBoxIterator Box::NextLineRightwardOnLineIgnoringLineBreak() const noexcept
  {
    return LeafBoxIterator(*this).TraverseLineRightwardOnLineIgnoringLineBreak();
  }

  LeafBoxIterator Box::NextLineLeftwardOnLineIgnoringLineBreak() const noexcept
  {
    return LeafBoxIterator(*this).TraverseLineLeftwardOnLineIgnoringLineBreak();
  }

  LeafBoxIterator Box::NextLogicalRightwardOnLine() const noexcept
  {
    return GetWritingMode().IsLogicalLeftLineLeft() ? NextLineRightwardOnLine() : NextLineLeftwardOnLine();
  }

  LeafBoxIterator Box::NextLogicalLeftwardOnLine() const noexcept
  {
    return GetWritingMode().IsLogicalLeftLineLeft() ? NextLineLeftwardOnLine() : NextLineRightwardOnLine();
  }

  LeafBoxIterator Box::NextLogicalRightwardOnLineIgnoringLineBreak() const noexcept
  {
    return GetWritingMode().IsLogicalLeftLineLeft() ? NextLineRightwardOnLineIgnoringLineBreak()
                                                    : NextLineLeftwardOnLineIgnoringLineBreak();
  }

  LeafBoxIterator Box::NextLogicalLeftwardOnLineIgnoringLineBreak() const noexcept
  {
    return GetWritingMode().IsLogicalLeftLineLeft() ? NextLineLeftwardOnLineIgnoringLineBreak()
                                                    : NextLineRightwardOnLineIgnoringLineBreak();
  }

  InlineBoxIterator Box::ParentInlineBox() const noexcept
  {
    return InlineBoxIterator {_path.ParentInlineBox()};
  }

  RenderObjectHighlightState Box::SelectionState() const noexcept
  {
    if (!HasRenderer())
    {
      return {};
    }

    if (auto *text = DynamicDowncast<TextBox>(*this))
    {
      const auto &renderer = text->Renderer();
      return renderer.View().Selection().HighlightStateForTextBox(renderer, text->SelectableRange());
    }
    return Renderer().SelectionState();
  }

  LineBoxIterator Box::GetLineBox() const noexcept
  {
    const auto &path = ContentPath();
    return LineBoxIterator {InlineContentLineBoxPath {path.GetInlineContent(), path.GetBox().LineIndex()}};
  }

  RectF Box::VisualRect() const noexcept
  {
    auto rect = VisualRectIgnoringBlockDirection();
    FormattingContextRoot().FlipForWritingMode(rect);
    return rect;
  }

  LeafBoxIterator &LeafBoxIterator::TraverseLineRightwardOnLine() noexcept
  {
    _box._path.TraverseNextLeafOnLine();
    return *this;
  }

  LeafBoxIterator &LeafBoxIterator::TraverseLineLeftwardOnLine() noexcept
  {
    _box._path.TraversePreviousLeafOnLine();
    return *this;
  }

  LeafBoxIterator &LeafBoxIterator::TraverseLineRightwardOnLineIgnoringLineBreak() noexcept
  {
    do
    {
      TraverseLineRightwardOnLine();
    } while (!AtEnd() && _box.IsLineBreak());
    return *this;
  }

  LeafBoxIterator &LeafBoxIterator::TraverseLineLeftwardOnLineIgnoringLineBreak() noexcept
  {
    do
    {
      TraverseLineLeftwardOnLine();
    } while (!AtEnd() && _box.IsLineBreak());
    return *this;
  }

  LeafBoxIterator &LeafBoxIterator::TraverseLogicalRightwardOnLine() noexcept
  {
    return _box.GetWritingMode().IsLogicalLeftLineLeft() ? TraverseLineRightwardOnLine()
                                                         : TraverseLineLeftwardOnLine();
  }

  LeafBoxIterator &LeafBoxIterator::TraverseLogicalLeftwardOnLine() noexcept
  {
    return _box.GetWritingMode().IsLogicalLeftLineLeft() ? TraverseLineLeftwardOnLine()
                                                         : TraverseLineRightwardOnLine();
  }

  LeafBoxIterator &LeafBoxIterator::TraverseLogicalRightwardOnLineIgnoringLineBreak() noexcept
  {
    return _box.GetWritingMode().IsLogicalLeftLineLeft() ? TraverseLineRightwardOnLineIgnoringLineBreak()
                                                         : TraverseLineLeftwardOnLineIgnoringLineBreak();
  }

  LeafBoxIterator &LeafBoxIterator::TraverseLogicalLeftwardOnLineIgnoringLineBreak() noexcept
  {
    return _box.GetWritingMode().IsLogicalLeftLineLeft() ? TraverseLineLeftwardOnLineIgnoringLineBreak()
                                                         : TraverseLineRightwardOnLineIgnoringLineBreak();
  }

  LeafBoxIterator BoxFor(const RenderLineBreak &renderer) noexcept
  {
    if (auto *lineLayout = layout_integration::LineLayout::Containing(renderer))
    {
      return lineLayout->BoxFor(renderer);
    }
    return {};
  }

  LeafBoxIterator BoxFor(const RenderBox &renderer) noexcept
  {
    if (auto *lineLayout = layout_integration::LineLayout::Containing(renderer))
    {
      return lineLayout->BoxFor(renderer);
    }
    return {};
  }

  LeafBoxIterator BoxFor(const layout_integration::InlineContent &content, size_t boxIndex) noexcept
  {
    return LeafBoxIterator {InlineContentBoxPath {content, boxIndex}};
  }
}
