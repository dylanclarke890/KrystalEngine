/*
 * Copyright (C) 2008-2022 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/KeywordMappings.hpp"

namespace krys
{
  class TextStream;
}

namespace krys::web::css::computed
{
  /// @brief A box's `appearance`: a native widget look, the base appearance, or none; plus the internal
  /// values the user agent style sheet uses for the parts of form controls.
  // <'appearance'> = none | auto | base | base-select | <compat-auto> | <compat-special>
  // https://drafts.csswg.org/css-ui-4/#propdef-appearance
  // The enumerators follow css-value-keywords.in's order.
  enum class Appearance : uint8
  {
    None,
    Auto,
    Base,
    BaseSelect,
    Checkbox,
    Radio,
    PushButton,
    SquareButton,
    Button,
    DefaultButton,
    Listbox,
    Menulist,
    MenulistButton,
    Meter,
    ProgressBar,
    SliderHorizontal,
    SliderVertical,
    SearchField,
    TextArea,
    TextField,
    // Internal-only Values
    ColorWell,
    ColorWellSwatch,
    ColorWellSwatchOverlay,
    ColorWellSwatchWrapper,
    InnerSpinButton,
    ListButton,
    SearchFieldDecoration,
    SearchFieldResultsDecoration,
    SearchFieldResultsButton,
    SearchFieldCancelButton,
    SliderThumbHorizontal,
    SliderThumbVertical,
    Switch,
    SwitchThumb,
    SwitchTrack,
  };

  /// @brief The bits a bitfield needs to hold an `Appearance`.
  constexpr int AppearanceBitWidth = 7;

  TextStream &operator<<(TextStream &ts, Appearance appearance) noexcept;
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::Appearance e) noexcept
  {
    switch (e)
    {
      case css::computed::Appearance::None:             return css::ValueId::None;
      case css::computed::Appearance::Auto:             return css::ValueId::Auto;
      case css::computed::Appearance::Base:             return css::ValueId::Base;
      case css::computed::Appearance::BaseSelect:       return css::ValueId::BaseSelect;
      case css::computed::Appearance::Checkbox:         return css::ValueId::Checkbox;
      case css::computed::Appearance::Radio:            return css::ValueId::Radio;
      case css::computed::Appearance::PushButton:       return css::ValueId::PushButton;
      case css::computed::Appearance::SquareButton:     return css::ValueId::SquareButton;
      case css::computed::Appearance::Button:           return css::ValueId::Button;
      case css::computed::Appearance::DefaultButton:    return css::ValueId::DefaultButton;
      case css::computed::Appearance::Listbox:          return css::ValueId::Listbox;
      case css::computed::Appearance::Menulist:         return css::ValueId::Menulist;
      case css::computed::Appearance::MenulistButton:   return css::ValueId::MenulistButton;
      case css::computed::Appearance::Meter:            return css::ValueId::Meter;
      case css::computed::Appearance::ProgressBar:      return css::ValueId::ProgressBar;
      case css::computed::Appearance::SliderHorizontal: return css::ValueId::SliderHorizontal;
      case css::computed::Appearance::SliderVertical:   return css::ValueId::SliderVertical;
      case css::computed::Appearance::SearchField:      return css::ValueId::Searchfield;
      case css::computed::Appearance::TextField:        return css::ValueId::Textfield;
      case css::computed::Appearance::TextArea:         return css::ValueId::Textarea;
      case css::computed::Appearance::ColorWell:
      case css::computed::Appearance::ColorWellSwatch:
      case css::computed::Appearance::ColorWellSwatchOverlay:
      case css::computed::Appearance::ColorWellSwatchWrapper:
      case css::computed::Appearance::InnerSpinButton:
      case css::computed::Appearance::ListButton:
      case css::computed::Appearance::SearchFieldDecoration:
      case css::computed::Appearance::SearchFieldResultsDecoration:
      case css::computed::Appearance::SearchFieldResultsButton:
      case css::computed::Appearance::SearchFieldCancelButton:
      case css::computed::Appearance::SliderThumbHorizontal:
      case css::computed::Appearance::SliderThumbVertical:
      case css::computed::Appearance::Switch:
      case css::computed::Appearance::SwitchThumb:
      case css::computed::Appearance::SwitchTrack:
        krys_debug_assert_msg(false, "Unexpected value");
        return css::ValueId::None;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::Appearance FromValueId(css::ValueId valueID) noexcept
  {
    if (valueID == css::ValueId::None)
    {
      return css::computed::Appearance::None;
    }

    if (valueID == css::ValueId::Auto)
    {
      return css::computed::Appearance::Auto;
    }

    return static_cast<css::computed::Appearance>(static_cast<uint16>(valueID)
                                                  - static_cast<uint16>(css::ValueId::Base)
                                                  + static_cast<uint16>(css::computed::Appearance::Base));
  }
}
