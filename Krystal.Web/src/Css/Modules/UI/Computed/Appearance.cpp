/*
 * Copyright (C) 2019-2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/UI/Computed/Appearance.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"

namespace krys::web::css::computed
{
  TextStream &operator<<(TextStream &ts, Appearance appearance) noexcept
  {
    switch (appearance)
    {
      case Appearance::None:                         ts << "none"; break;
      case Appearance::Auto:                         ts << "auto"; break;
      case Appearance::Base:                         ts << "base"; break;
      case Appearance::BaseSelect:                   ts << "base-select"; break;
      case Appearance::Checkbox:                     ts << "checkbox"; break;
      case Appearance::Radio:                        ts << "radio"; break;
      case Appearance::PushButton:                   ts << "push-button"; break;
      case Appearance::SquareButton:                 ts << "square-button"; break;
      case Appearance::Button:                       ts << "button"; break;
      case Appearance::DefaultButton:                ts << "default-button"; break;
      case Appearance::Listbox:                      ts << "listbox"; break;
      case Appearance::Menulist:                     ts << "menulist"; break;
      case Appearance::MenulistButton:               ts << "menulist-button"; break;
      case Appearance::Meter:                        ts << "meter"; break;
      case Appearance::ProgressBar:                  ts << "progress-bar"; break;
      case Appearance::SliderHorizontal:             ts << "slider-horizontal"; break;
      case Appearance::SliderVertical:               ts << "slider-vertical"; break;
      case Appearance::SearchField:                  ts << "searchfield"; break;
      case Appearance::TextArea:                     ts << "textarea"; break;
      case Appearance::TextField:                    ts << "textfield"; break;
      case Appearance::ColorWell:                    ts << "color-well"; break;
      case Appearance::ColorWellSwatch:              ts << "color-well-swatch"; break;
      case Appearance::ColorWellSwatchOverlay:       ts << "color-well-swatch-overlay"; break;
      case Appearance::ColorWellSwatchWrapper:       ts << "color-well-swatch-wrapper"; break;
      case Appearance::InnerSpinButton:              ts << "inner-spin-button"; break;
      case Appearance::ListButton:                   ts << "list-button"; break;
      case Appearance::SearchFieldDecoration:        ts << "searchfield-decoration"; break;
      case Appearance::SearchFieldResultsDecoration: ts << "searchfield-results-decoration"; break;
      case Appearance::SearchFieldResultsButton:     ts << "searchfield-results-button"; break;
      case Appearance::SearchFieldCancelButton:      ts << "searchfield-cancel-button"; break;
      case Appearance::SliderThumbHorizontal:        ts << "sliderthumb-horizontal"; break;
      case Appearance::SliderThumbVertical:          ts << "sliderthumb-vertical"; break;
      case Appearance::Switch:                       ts << "switch"; break;
      case Appearance::SwitchThumb:                  ts << "switch-thumb"; break;
      case Appearance::SwitchTrack:                  ts << "switch-track"; break;
    }
    return ts;
  }
}
