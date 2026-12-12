/*
 * Copyright (C) 2014, 2020 Igalia S.L.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Rendering/Adwaita/RenderThemeAdwaita.hpp"
#include "Krystal.Web/Css/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/UserAgentStyleSheets.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Controls/Adwaita/Adwaita.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Html/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderProgress.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web
{
  using namespace css::literals;

  using namespace adwaita;
  using css::KeywordId;

  RenderTheme &RenderTheme::Singleton() noexcept
  {
    static RenderThemeAdwaita theme;
    return theme;
  }

  RenderThemeAdwaita::~RenderThemeAdwaita() noexcept = default;

  bool RenderThemeAdwaita::CanCreateControlPartForRenderer(const RenderElement &renderer) const noexcept
  {
    switch (renderer.Style().UsedAppearance())
    {
      case css::computed::Appearance::Button:
      case css::computed::Appearance::Checkbox:
      case css::computed::Appearance::ColorWell:
      case css::computed::Appearance::InnerSpinButton:
      case css::computed::Appearance::Menulist:
      case css::computed::Appearance::ProgressBar:
      case css::computed::Appearance::Radio:
      case css::computed::Appearance::SearchField:
      case css::computed::Appearance::SliderThumbHorizontal:
      case css::computed::Appearance::SliderThumbVertical:
      case css::computed::Appearance::SliderHorizontal:
      case css::computed::Appearance::SliderVertical:        return true;
      default:                                               break;
    }
    return false;
  }

  bool RenderThemeAdwaita::CanCreateControlPartForBorderOnly(const RenderElement &renderer) const noexcept
  {
    switch (renderer.Style().UsedAppearance())
    {
      case css::computed::Appearance::Listbox:
      case css::computed::Appearance::TextArea:
      case css::computed::Appearance::TextField: return true;
      default:                                   break;
    }
    return false;
  }

  bool RenderThemeAdwaita::CanCreateControlPartForDecorations(const RenderElement &renderer) const noexcept
  {
    return renderer.Style().UsedAppearance() == css::computed::Appearance::MenulistButton;
  }

  bool RenderThemeAdwaita::SupportsFocusRing(const RenderElement &,
                                             const css::ComputedStyle &style) const noexcept
  {
    switch (style.UsedAppearance())
    {
      case css::computed::Appearance::Button:
      case css::computed::Appearance::TextField:
      case css::computed::Appearance::TextArea:
      case css::computed::Appearance::SearchField:
      case css::computed::Appearance::Menulist:
      case css::computed::Appearance::Radio:
      case css::computed::Appearance::Checkbox:
      case css::computed::Appearance::SliderHorizontal:
      case css::computed::Appearance::SliderVertical:   return true;
      default:                                          break;
    }
    return false;
  }

  bool RenderThemeAdwaita::ShouldHaveCapsLockIndicator(const web::HTMLInputElement &element) const noexcept
  {
    return element.IsPasswordField();
  }

  Colour RenderThemeAdwaita::PlatformActiveSelectionBackgroundColor(css::ColorOptions) const noexcept
  {
    return SystemAccentColor().ColourWithAlphaMultipliedBy(0.3f);
  }

  Colour
    RenderThemeAdwaita::PlatformInactiveSelectionBackgroundColor(css::ColorOptions options) const noexcept
  {
    if (options.contains(css::ColorOption::UseDarkAppearance))
    {
      return SRGBA<uint8> {255, 255, 255, 25};
    }
    return SRGBA<uint8> {0, 0, 0, 25};
  }

  Colour RenderThemeAdwaita::PlatformActiveSelectionForegroundColor(css::ColorOptions) const noexcept
  {
    return {};
  }

  Colour RenderThemeAdwaita::PlatformInactiveSelectionForegroundColor(css::ColorOptions) const noexcept
  {
    return {};
  }

  Colour RenderThemeAdwaita::PlatformActiveListBoxSelectionBackgroundColor(
    css::ColorOptions options) const noexcept
  {
    return PlatformActiveListBoxSelectionForegroundColor(options).ColourWithAlpha(0.15f);
  }

  Colour RenderThemeAdwaita::PlatformInactiveListBoxSelectionBackgroundColor(
    css::ColorOptions options) const noexcept
  {
    return PlatformInactiveListBoxSelectionForegroundColor(options).ColourWithAlpha(0.15f);
  }

  Colour RenderThemeAdwaita::PlatformActiveListBoxSelectionForegroundColor(
    css::ColorOptions options) const noexcept
  {
    return options.contains(css::ColorOption::UseDarkAppearance) ? Colour::white : Colour::black;
  }

  Colour RenderThemeAdwaita::PlatformInactiveListBoxSelectionForegroundColor(
    css::ColorOptions options) const noexcept
  {
    return PlatformActiveListBoxSelectionForegroundColor(options);
  }

  Colour RenderThemeAdwaita::PlatformFocusRingColor(css::ColorOptions) const noexcept
  {
    return SystemFocusRingColor();
  }

  utf8_stringview RenderThemeAdwaita::ExtraDefaultStyleSheet() noexcept
  {
    return css::ThemeAdwaitaUserAgentStyleSheet;
  }

  Colour RenderThemeAdwaita::SystemColor(KeywordId keywordId, css::ColorOptions options) const noexcept
  {
    const bool useDarkAppearance = options.contains(css::ColorOption::UseDarkAppearance);

    switch (keywordId)
    {
      case KeywordId::Activebuttontext:
      case KeywordId::Buttontext:
        if (useDarkAppearance)
        {
          return {ButtonTextColorDark, ColourFlag::Semantic};
        }
        return {ButtonTextColorLight, ColourFlag::Semantic};

      case KeywordId::Graytext:
        if (useDarkAppearance)
        {
          return {ButtonTextDisabledColorDark, ColourFlag::Semantic};
        }
        return {ButtonTextDisabledColorLight, ColourFlag::Semantic};

      case KeywordId::Canvas:
        if (useDarkAppearance)
        {
          return {SRGBA<uint8> {30, 30, 30}, ColourFlag::Semantic};
        }
        return {Colour::white, ColourFlag::Semantic};

      case KeywordId::Field:
        if (useDarkAppearance)
        {
          return {TextFieldBackgroundColorDark, ColourFlag::Semantic};
        }
        return {TextFieldBackgroundColorLight, ColourFlag::Semantic};

      case KeywordId::Canvastext:
      case KeywordId::Fieldtext:
      case KeywordId::Text:
        if (useDarkAppearance)
        {
          return {Colour::white, ColourFlag::Semantic};
        }
        return {Colour::black, ColourFlag::Semantic};

      case KeywordId::Highlight:
        // Hardcoded to avoid exposing a user appearance preference to the web for fingerprinting.
        return {SRGBA<uint8> {52, 132, 228}, ColourFlag::Semantic};

      case KeywordId::Highlighttext: return {Colour::white, ColourFlag::Semantic};

      default:                       return RenderTheme::SystemColor(keywordId, options);
    }
  }

  bool RenderThemeAdwaita::IsControlStyled(const css::ComputedStyle &style) const noexcept
  {
    auto appearance = style.UsedAppearance();
    if (appearance == css::computed::Appearance::TextField
        || appearance == css::computed::Appearance::TextArea
        || appearance == css::computed::Appearance::SearchField
        || appearance == css::computed::Appearance::Listbox)
    {
      return style.NativeAppearanceDisabled();
    }
    return RenderTheme::IsControlStyled(style);
  }

  void RenderThemeAdwaita::AdjustTextFieldStyle(css::ComputedStyle &style,
                                                const web::Element *) const noexcept
  {
    if (!css::computed::HasExplicitlySetBorderRadius(style))
    {
      style.SetBorderRadius(css::computed::BorderRadiusValue {5_css_px, 5_css_px});
    }
  }

  void RenderThemeAdwaita::AdjustTextAreaStyle(css::ComputedStyle &style,
                                               const web::Element *element) const noexcept
  {
    AdjustTextFieldStyle(style, element);
  }

  void RenderThemeAdwaita::AdjustSearchFieldStyle(css::ComputedStyle &style,
                                                  const web::Element *element) const noexcept
  {
    AdjustTextFieldStyle(style, element);
  }

  void RenderThemeAdwaita::AdjustMenuListStyle(css::ComputedStyle &style,
                                               const web::Element *element) const noexcept
  {
    RenderTheme::AdjustMenuListStyle(style, element);
    style.SetLineHeight(css::computed::InitialLineHeight());
  }

  void RenderThemeAdwaita::AdjustMenuListButtonStyle(css::ComputedStyle &style,
                                                     const web::Element *element) const noexcept
  {
    AdjustMenuListStyle(style, element);
  }

  css::computed::PaddingBox
    RenderThemeAdwaita::PopupInternalPaddingBox(const css::ComputedStyle &style) const noexcept
  {
    if (style.UsedAppearance() == css::computed::Appearance::None)
    {
      return css::computed::PaddingBox {css::computed::PaddingEdge::Fixed {0}};
    }

    // A computed padding, which the zoom applies to when it's used.
    int32 leftPadding = static_cast<int32>(
      MenuListButtonPadding + (style.GetWritingMode().IsBidiRTL() ? MenuListButtonArrowSize : 0));
    int32 rightPadding = static_cast<int32>(
      MenuListButtonPadding + (style.GetWritingMode().IsBidiLTR() ? MenuListButtonArrowSize : 0));

    return {
      css::computed::PaddingEdge::Fixed {static_cast<float>(MenuListButtonPadding)},
      css::computed::PaddingEdge::Fixed {static_cast<float>(rightPadding)},
      css::computed::PaddingEdge::Fixed {static_cast<float>(MenuListButtonPadding)},
      css::computed::PaddingEdge::Fixed {static_cast<float>(leftPadding)},
    };
  }

  MonotonicTime::duration RenderThemeAdwaita::AnimationRepeatIntervalForProgressBar(
    const RenderProgress &renderProgress) const noexcept
  {
    if (auto *frame = renderProgress.GetDocument().Frame())
    {
      return frame->PreferredRenderingUpdateInterval();
    }
    return std::chrono::duration_cast<MonotonicTime::duration>(
      std::chrono::duration<double>(1.0 / Frame::FullSpeedFramesPerSecond));
  }

  RectI RenderThemeAdwaita::ProgressBarRectForBounds(const RenderProgress &,
                                                     const RectI &bounds) const noexcept
  {
    // FIXME: Vertical progress bars (the renderer's isHorizontalWritingMode), with RenderProgress (G14d2).
    bool isHorizontal = true;
    return {bounds.X(), bounds.Y(), isHorizontal ? bounds.Width() : ProgressBarSize,
            isHorizontal ? ProgressBarSize : bounds.Height()};
  }

  void RenderThemeAdwaita::AdjustSliderThumbSize(css::ComputedStyle &style,
                                                 const web::Element *) const noexcept
  {
    auto appearance = style.UsedAppearance();
    if (appearance != css::computed::Appearance::SliderThumbHorizontal
        && appearance != css::computed::Appearance::SliderThumbVertical)
    {
      return;
    }

    style.SetWidth(css::computed::PreferredSize::Fixed {static_cast<float>(SliderThumbSize)});
    style.SetHeight(css::computed::PreferredSize::Fixed {static_cast<float>(SliderThumbSize)});
  }

  LayoutUnit RenderThemeAdwaita::SliderTickSnappingThreshold() const noexcept
  {
    // As in Chrome: a thumb dragged within 5 pixels of a tick snaps to it.
    return LayoutUnit(5);
  }

  SizeI RenderThemeAdwaita::SliderTickSize() const noexcept
  {
    return {1, 7};
  }

  int32 RenderThemeAdwaita::SliderTickOffsetFromTrackCenter() const noexcept
  {
    return -16;
  }

  void RenderThemeAdwaita::AdjustListButtonStyle(css::ComputedStyle &style,
                                                 const web::Element *) const noexcept
  {
    // Add a margin to place the button at end of the input field.
    if (style.IsLeftToRightDirection())
    {
      style.SetMarginRight(css::computed::MarginEdge::Fixed {-2});
    }
    else
    {
      style.SetMarginLeft(css::computed::MarginEdge::Fixed {-2});
    }
  }

  css::computed::PreferredSizePair
    RenderThemeAdwaita::ControlSize(css::computed::Appearance appearance, const FontCascade &fontCascade,
                                    const css::computed::PreferredSizePair &zoomedSize,
                                    float zoomFactor) const noexcept
  {
    if (!zoomedSize->Width().IsIntrinsicOrAuto() && !zoomedSize->Height().IsIntrinsicOrAuto())
    {
      return RenderTheme::ControlSize(appearance, fontCascade, zoomedSize, zoomFactor);
    }

    switch (appearance)
    {
      case css::computed::Appearance::Checkbox:
      case css::computed::Appearance::Radio:
      {
        auto buttonSizeWidth = zoomedSize->Width();
        auto buttonSizeHeight = zoomedSize->Height();
        if (buttonSizeWidth.IsIntrinsicOrAuto())
        {
          buttonSizeWidth = css::computed::PreferredSize::Fixed {12 * zoomFactor};
        }
        if (buttonSizeHeight.IsIntrinsicOrAuto())
        {
          buttonSizeHeight = css::computed::PreferredSize::Fixed {12 * zoomFactor};
        }
        return {krys::move(buttonSizeWidth), krys::move(buttonSizeHeight)};
      }
      case css::computed::Appearance::InnerSpinButton:
      {
        auto spinButtonSizeWidth = zoomedSize->Width();
        auto spinButtonSizeHeight = zoomedSize->Height();
        if (spinButtonSizeWidth.IsIntrinsicOrAuto())
        {
          spinButtonSizeWidth = css::computed::PreferredSize::Fixed {
            static_cast<float>(static_cast<int32>(ArrowSize * zoomFactor))};
        }
        if (spinButtonSizeHeight.IsIntrinsicOrAuto() || fontCascade.Size() > ArrowSize)
        {
          spinButtonSizeHeight = css::computed::PreferredSize::Fixed {fontCascade.Size()};
        }
        return {krys::move(spinButtonSizeWidth), krys::move(spinButtonSizeHeight)};
      }
      default: break;
    }

    return RenderTheme::ControlSize(appearance, fontCascade, zoomedSize, zoomFactor);
  }

  css::computed::MinimumSizePair
    RenderThemeAdwaita::MinimumControlSize(css::computed::Appearance, const FontCascade &,
                                           const css::computed::MinimumSizePair &zoomedSize,
                                           float) const noexcept
  {
    if (!zoomedSize->Width().IsIntrinsicOrAuto() && !zoomedSize->Height().IsIntrinsicOrAuto())
    {
      return zoomedSize;
    }

    auto resultWidth = zoomedSize->Width();
    auto resultHeight = zoomedSize->Height();
    if (resultWidth.IsIntrinsicOrAuto())
    {
      resultWidth = css::computed::MinimumSize::Fixed {0};
    }
    if (resultHeight.IsIntrinsicOrAuto())
    {
      resultHeight = css::computed::MinimumSize::Fixed {0};
    }
    return {krys::move(resultWidth), krys::move(resultHeight)};
  }

  css::computed::LineWidthBox RenderThemeAdwaita::ControlBorder(css::computed::Appearance appearance,
                                                                const FontCascade &font,
                                                                const css::computed::LineWidthBox &zoomedBox,
                                                                float zoomFactor,
                                                                const web::Element *element) const noexcept
  {
    switch (appearance)
    {
      case css::computed::Appearance::Button: return zoomedBox;
      default:                                break;
    }

    return RenderTheme::ControlBorder(appearance, font, zoomedBox, zoomFactor, element);
  }

  void RenderThemeAdwaita::SetAccentColor(const Colour &color) noexcept
  {
    if (SystemAccentColor() == color)
    {
      return;
    }
    SetSystemAccentColor(color);
    PlatformColorsDidChange();
  }
}
