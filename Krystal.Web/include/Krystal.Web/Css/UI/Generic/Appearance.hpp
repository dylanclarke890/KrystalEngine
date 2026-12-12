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
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys
{
  class TextStream;
}

namespace krys::web::css
{
  /// @brief A box's `appearance`: a native widget look, the base appearance, or none; plus the internal
  /// values the user agent style sheet uses for the parts of form controls.
  // <'appearance'> = none | auto | base | base-select | <compat-auto> | <compat-special>
  // https://drafts.csswg.org/css-ui-4/#propdef-appearance
  enum class Appearance : uint8
  {
    None,
    Auto,
    Base,
    BaseSelect,
    Checkbox,
    Radio,
    Button,
    Listbox,
    Menulist,
    MenulistButton,
    Meter,
    ProgressBar,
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
    SliderHorizontal,
    SliderVertical,
    SliderThumbHorizontal,
    SliderThumbVertical,
    Switch,
    SwitchThumb,
    SwitchTrack,
  };

  consteval auto EnumKeywords(Appearance) noexcept
  {
    return KeywordTable<Appearance>({
      {Appearance::None, KeywordId::None},
      {Appearance::Auto, KeywordId::Auto},
      {Appearance::Base, KeywordId::Base},
      {Appearance::BaseSelect, KeywordId::BaseSelect},
      {Appearance::Checkbox, KeywordId::Checkbox},
      {Appearance::Radio, KeywordId::Radio},
      {Appearance::Button, KeywordId::Button},
      {Appearance::Listbox, KeywordId::Listbox},
      {Appearance::Menulist, KeywordId::Menulist},
      {Appearance::MenulistButton, KeywordId::MenulistButton},
      {Appearance::Meter, KeywordId::Meter},
      {Appearance::ProgressBar, KeywordId::ProgressBar},
      {Appearance::SearchField, KeywordId::Searchfield},
      {Appearance::TextArea, KeywordId::Textarea},
      {Appearance::TextField, KeywordId::Textfield},
    });
  }

  /// @brief The bits a bitfield needs to hold an `Appearance`.
  constexpr int AppearanceBitWidth = 7;

  TextStream &operator<<(TextStream &ts, Appearance appearance) noexcept;

  /// @brief Whether @p appearance draws a native widget: it isn't `none` or a `base` appearance.
  KRYS_NODISCARD constexpr bool IsNativeAppearance(Appearance appearance) noexcept
  {
    return appearance != Appearance::None && appearance != Appearance::Base
           && appearance != Appearance::BaseSelect;
  }
}
