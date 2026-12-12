/*
 * Copyright (C) 2020 Igalia S.L.
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Web/Rendering/RenderTheme.hpp"

namespace krys::web
{
  /// @brief GNOME's Adwaita theme: controls drawn with the graphics context in Adwaita's style.
  class RenderThemeAdwaita : public RenderTheme
  {
  public:
    ~RenderThemeAdwaita() noexcept override;

    KRYS_NODISCARD bool CanCreateControlPartForRenderer(const RenderElement &) const noexcept final;

    KRYS_NODISCARD bool CanCreateControlPartForBorderOnly(const RenderElement &) const noexcept final;

    KRYS_NODISCARD bool CanCreateControlPartForDecorations(const RenderElement &) const noexcept final;

    KRYS_NODISCARD bool IsControlStyled(const css::ComputedStyle &) const noexcept final;

    void SetAccentColor(const Colour &) noexcept;

  private:
    KRYS_NODISCARD utf8_stringview ExtraDefaultStyleSheet() noexcept final;

    KRYS_NODISCARD bool SupportsHover() const noexcept final
    {
      return true;
    }

    KRYS_NODISCARD bool SupportsFocusRing(const RenderElement &,
                                          const css::ComputedStyle &) const noexcept final;

    KRYS_NODISCARD bool SupportsSelectionForegroundColors(css::ColorOptions) const noexcept final
    {
      return false;
    }

    KRYS_NODISCARD bool SupportsListBoxSelectionForegroundColors(css::ColorOptions) const noexcept final
    {
      return true;
    }

    KRYS_NODISCARD bool ShouldHaveCapsLockIndicator(const web::HTMLInputElement &) const noexcept final;

    KRYS_NODISCARD Colour PlatformActiveSelectionBackgroundColor(css::ColorOptions) const noexcept final;

    KRYS_NODISCARD Colour PlatformInactiveSelectionBackgroundColor(css::ColorOptions) const noexcept final;

    KRYS_NODISCARD Colour PlatformActiveSelectionForegroundColor(css::ColorOptions) const noexcept final;

    KRYS_NODISCARD Colour PlatformInactiveSelectionForegroundColor(css::ColorOptions) const noexcept final;

    KRYS_NODISCARD
    Colour PlatformActiveListBoxSelectionBackgroundColor(css::ColorOptions) const noexcept final;

    KRYS_NODISCARD
    Colour PlatformActiveListBoxSelectionForegroundColor(css::ColorOptions) const noexcept final;

    KRYS_NODISCARD
    Colour PlatformInactiveListBoxSelectionBackgroundColor(css::ColorOptions) const noexcept final;

    KRYS_NODISCARD
    Colour PlatformInactiveListBoxSelectionForegroundColor(css::ColorOptions) const noexcept final;

    KRYS_NODISCARD Colour PlatformFocusRingColor(css::ColorOptions) const noexcept final;

    KRYS_NODISCARD Colour SystemColor(css::KeywordId, css::ColorOptions) const noexcept final;

    void AdjustTextFieldStyle(css::ComputedStyle &, const web::Element *) const noexcept final;

    void AdjustTextAreaStyle(css::ComputedStyle &, const web::Element *) const noexcept final;

    void AdjustSearchFieldStyle(css::ComputedStyle &, const web::Element *) const noexcept final;

    KRYS_NODISCARD bool PopsMenuBySpaceOrReturn() const noexcept final
    {
      return true;
    }

    void AdjustMenuListStyle(css::ComputedStyle &, const web::Element *) const noexcept override;

    void AdjustMenuListButtonStyle(css::ComputedStyle &, const web::Element *) const noexcept override;

    KRYS_NODISCARD css::computed::PaddingBox
      PopupInternalPaddingBox(const css::ComputedStyle &) const noexcept final;

    KRYS_NODISCARD MonotonicTime::duration
      AnimationRepeatIntervalForProgressBar(const RenderProgress &) const noexcept final;

    KRYS_NODISCARD RectI ProgressBarRectForBounds(const RenderProgress &, const RectI &) const noexcept final;

    void AdjustSliderThumbSize(css::ComputedStyle &, const web::Element *) const noexcept final;

    KRYS_NODISCARD SizeI SliderTickSize() const noexcept final;

    KRYS_NODISCARD LayoutUnit SliderTickSnappingThreshold() const noexcept final;

    KRYS_NODISCARD int32 SliderTickOffsetFromTrackCenter() const noexcept final;

    void AdjustListButtonStyle(css::ComputedStyle &, const web::Element *) const noexcept final;

    KRYS_NODISCARD css::computed::PreferredSizePair ControlSize(css::computed::Appearance,
                                                                const FontCascade &,
                                                                const css::computed::PreferredSizePair &,
                                                                float) const noexcept final;

    KRYS_NODISCARD css::computed::MinimumSizePair MinimumControlSize(css::computed::Appearance,
                                                                     const FontCascade &,
                                                                     const css::computed::MinimumSizePair &,
                                                                     float) const noexcept final;

    KRYS_NODISCARD css::computed::LineWidthBox ControlBorder(css::computed::Appearance, const FontCascade &,
                                                             const css::computed::LineWidthBox &, float,
                                                             const web::Element *) const noexcept final;
  };
}
