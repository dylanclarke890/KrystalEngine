/*
 * Copyright (C) 2006, 2007, 2012 Apple Inc. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#include "Krystal.Web/Rendering/FormControls/RenderFileUploadControl.hpp"
#include "Krystal.Web/BoxLayout/FormControls/FileInputLayout.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Graphics/TextRuns/StringTruncator.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorTextBox.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderButton.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderTextFragment.hpp"
#include <numbers>

namespace krys::web
{
  namespace
  {
    /// @brief How wide @p button is with its margins, once laid out.
    KRYS_NODISCARD LayoutUnit UploadButtonWidth(const HTMLInputElement *button) noexcept
    {
      const auto *box = button ? button->GetRenderBox() : nullptr;
      return box ? box->LogicalWidth() + box->MarginLogicalWidth() : 0_lu;
    }
  }

  RenderFileUploadControl::RenderFileUploadControl(HTMLInputElement &input,
                                                   css::ComputedStyle &&style) noexcept
      : RenderBlockFlow(Type::FileUploadControl, input, krys::move(style)),
        _canReceiveDroppedFiles(input.CanReceiveDroppedFiles())
  {
    krys_debug_assert(IsRenderFileUploadControl());
  }

  RenderFileUploadControl::~RenderFileUploadControl() noexcept = default;

  HTMLInputElement &RenderFileUploadControl::InputElement() const noexcept
  {
    return Downcast<HTMLInputElement>(NodeForNonAnonymous());
  }

  void RenderFileUploadControl::UpdateFromElement() noexcept
  {
    krys_debug_assert(InputElement().IsFileUpload());

    if (auto *button = UploadButton())
    {
      bool newCanReceiveDroppedFilesState = InputElement().CanReceiveDroppedFiles();
      if (_canReceiveDroppedFiles != newCanReceiveDroppedFilesState)
      {
        _canReceiveDroppedFiles = newCanReceiveDroppedFilesState;
        button->SetActive(newCanReceiveDroppedFilesState);
      }
    }

    // This only supports clearing out the files, but that's OK because for security reasons that's the only
    // change the DOM is allowed to make.
    auto *files = InputElement().Files();
    krys_debug_assert(files);
    if (files && files->IsEmpty())
    {
      Repaint();
    }
  }

  void RenderFileUploadControl::PaintObject(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept
  {
    // Its button can be visible when it isn't.
    if (css::used::Visibility(Style()) == css::computed::Visibility::Visible
        && !paintInfo.Context().PaintingDisabled())
    {
      PaintControl(paintInfo, paintOffset);
    }

    // Paint the children.
    RenderBlockFlow::PaintObject(paintInfo, paintOffset);
  }

  void RenderFileUploadControl::PaintControl(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept
  {
    // Push a clip.
    GraphicsContextStateSaver stateSaver(paintInfo.Context(), false);
    if (paintInfo.Phase == PaintPhase::Foreground || paintInfo.Phase == PaintPhase::ChildBlockBackgrounds)
    {
      auto clipRect = EnclosingRectI(LayoutRect(paintOffset.X() + BorderLeft(), paintOffset.Y() + BorderTop(),
                                                Width() - BorderLeft() - BorderRight(),
                                                Height() - BorderBottom() - BorderTop()));
      if (clipRect.IsEmpty())
      {
        return;
      }
      stateSaver.Save();
      paintInfo.Context().Clip(RectF(clipRect));
    }

    auto writingMode = GetWritingMode();
    auto isHorizontalWritingMode = writingMode.IsHorizontal();
    auto isBlockFlipped = writingMode.IsBlockFlipped();
    auto logicalPaintOffset = isHorizontalWritingMode ? paintOffset : paintOffset.TransposedPoint();

    if (paintInfo.Phase != PaintPhase::Foreground)
    {
      return;
    }

    auto displayedFilename = FileTextValue();
    auto &font = Style().GetFontCascade();
    auto textRun = ConstructTextRun(displayedFilename, Style(), ExpansionBehavior::AllowRightOnly(),
                                    {TextRunFlag::RespectDirection, TextRunFlag::RespectDirectionOverride});
    // Determine where the filename should be placed
    LayoutUnit contentLogicalLeft = logicalPaintOffset.X() + LogicalLeftOffsetForContent();
    if (writingMode.IsLogicalLeftInlineStart())
    {
      contentLogicalLeft += TextIndentOffset();
    }
    else
    {
      contentLogicalLeft -= TextIndentOffset();
    }

    auto *button = UploadButton();
    if (!button)
    {
      return;
    }

    auto buttonAndSpacingLogicalWidth = layout::FileInputTextStart(UploadButtonWidth(button));
    LayoutUnit textLogicalLeft;
    if (writingMode.IsLogicalLeftInlineStart())
    {
      textLogicalLeft = contentLogicalLeft + buttonAndSpacingLogicalWidth;
    }
    else
    {
      textLogicalLeft = contentLogicalLeft + ContentBoxLogicalWidth() - buttonAndSpacingLogicalWidth
                        - LayoutUnit(font.Width(textRun));
    }

    // We want to match the button's baseline
    // FIXME: Make this work with transforms.
    auto textLogicalTop = [&]() -> float
    {
      if (auto *buttonRenderer = DynamicDowncast<RenderButton>(button->Renderer()))
      {
        if (auto *buttonTextRenderer = buttonRenderer->TextRenderer())
        {
          if (auto textBox = inline_iterator::LineLeftmostTextBoxFor(*buttonTextRenderer))
          {
            auto textVisualRect = textBox->VisualRectIgnoringBlockDirection();
            textVisualRect.SetLocation(
              buttonTextRenderer->LocalToContainerPoint(textVisualRect.Location(), this));
            textVisualRect.MoveBy(RoundPointToDevicePixels(paintOffset, GetDocument().DeviceScaleFactor()));

            auto &metrics = textBox->Style().GetFontCascade().MetricsOfPrimaryFont();

            if (!isHorizontalWritingMode)
            {
              if (isBlockFlipped)
              {
                return textVisualRect.X() - metrics.RoundedAscent();
              }

              return textVisualRect.X() + metrics.RoundedDescent();
            }

            if (isBlockFlipped)
            {
              return textVisualRect.Y() - metrics.RoundedDescent();
            }

            return textVisualRect.Y() + metrics.RoundedAscent();
          }
        }
      }
      // File upload button is display: none (see ::file-selector-button).
      return (logicalPaintOffset.Y() + BorderAndPaddingBefore() + layout::FileInputLineBaseline(Style()))
        .ToFloat();
    }();

    paintInfo.Context().SetFillColor(Style().ColorResolvingCurrentColor(css::PropertyId::Color));

    // Draw the filename
    {
      GraphicsContextStateSaver textStateSaver(paintInfo.Context());

      if (writingMode.IsLineOverLeft())
      {
        textLogicalLeft += LayoutUnit(font.Width(textRun));
        textLogicalTop += font.MetricsOfPrimaryFont().RoundedAscent();
      }

      auto textOrigin = PointI(RoundToInt(textLogicalLeft), RoundToInt(textLogicalTop));
      if (!isHorizontalWritingMode)
      {
        textOrigin = textOrigin.TransposedPoint();

        paintInfo.Context().Translate(PointF(textOrigin));
        if (writingMode.IsLineOverLeft())
        {
          paintInfo.Context().Rotate(-std::numbers::pi_v<float> / 2);
        }
        else
        {
          paintInfo.Context().Rotate(std::numbers::pi_v<float> / 2);
        }
        paintInfo.Context().Translate(-PointF(textOrigin));
      }

      paintInfo.Context().DrawBidiText(font, textRun, PointF(textOrigin));
    }
  }

  void RenderFileUploadControl::ComputeIntrinsicLogicalWidths(LayoutUnit &minLogicalWidth,
                                                              LayoutUnit &maxLogicalWidth) const noexcept
  {
    if (ShouldApplySizeOrInlineSizeContainment())
    {
      if (auto logicalWidth = ExplicitIntrinsicInnerLogicalWidth())
      {
        minLogicalWidth = *logicalWidth;
        maxLogicalWidth = *logicalWidth;
      }
      return;
    }
    auto buttonWidth = 0_lu;
    const auto *button = UploadButton();
    if (const auto *box = button ? button->GetRenderBox() : nullptr)
    {
      buttonWidth = box->MaxPreferredLogicalWidth();
      for (const auto &margin :
           {box->Style().MarginStart(GetWritingMode()), box->Style().MarginEnd(GetWritingMode())})
      {
        if (auto fixed = margin.TryFixed())
        {
          buttonWidth += LayoutUnit {fixed->ResolveZoom(box->Style().UsedZoomForLength())};
        }
      }
    }
    maxLogicalWidth = layout::FileInputContentWidth(InputElement(), Style(), buttonWidth);

    auto &logicalWidth = Style().LogicalWidth();
    if (logicalWidth.IsCalculated())
    {
      minLogicalWidth =
        std::max(0_lu, css::ToUsed<LayoutUnit>(logicalWidth, 0_lu, Style().UsedZoomForLength()));
    }
    else if (!logicalWidth.IsPercent())
    {
      minLogicalWidth = maxLogicalWidth;
    }
  }

  void RenderFileUploadControl::ComputePreferredLogicalWidths() noexcept
  {
    krys_debug_assert(NeedsPreferredLogicalWidthsUpdate());

    _minPreferredLogicalWidth = 0_lu;
    _maxPreferredLogicalWidth = 0_lu;

    if (auto fixedLogicalWidth = Style().LogicalWidth().TryFixed();
        fixedLogicalWidth && fixedLogicalWidth->IsPositive())
    {
      _minPreferredLogicalWidth = _maxPreferredLogicalWidth = AdjustContentBoxLogicalWidthForBoxSizing(
        LayoutUnit {fixedLogicalWidth->ResolveZoom(Style().UsedZoomForLength())});
    }
    else
    {
      ComputeIntrinsicLogicalWidths(_minPreferredLogicalWidth, _maxPreferredLogicalWidth);
    }

    RenderBox::ComputePreferredLogicalWidths(Style().LogicalMinWidth(), Style().LogicalMaxWidth(),
                                             GetWritingMode().IsHorizontal()
                                               ? HorizontalBorderAndPaddingExtent()
                                               : VerticalBorderAndPaddingExtent());

    ClearNeedsPreferredWidthsUpdate();
  }

  PositionWithAffinity RenderFileUploadControl::PositionForPoint(const LayoutPoint &, HitTestSource,
                                                                 const RenderFragmentContainer *) noexcept
  {
    return {};
  }

  HTMLInputElement *RenderFileUploadControl::UploadButton() const noexcept
  {
    krys_debug_assert(InputElement().UserAgentShadowRoot());
    auto *root = InputElement().UserAgentShadowRoot();
    return root ? DynamicDowncast<HTMLInputElement>(root->FirstChild()) : nullptr;
  }

  DOMString RenderFileUploadControl::ButtonValue() const noexcept
  {
    if (auto *button = UploadButton())
    {
      return button->Value();
    }

    return {};
  }

  utf8_string RenderFileUploadControl::FileTextValue() const noexcept
  {
    return layout::FileInputText(InputElement(), Style(),
                                 ContentBoxLogicalWidth()
                                   - layout::FileInputTextStart(UploadButtonWidth(UploadButton())));
  }
}
