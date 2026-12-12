/*
 * Copyright (C) 2012 Google Inc. All rights reserved.
 * Copyright (C) 2020 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Html/Forms/ShadowControlParts/DateTimeNumericFieldElement.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Core/Time/MonotonicTime.hpp"
#include "Krystal.I18n/Locale.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/Input/UIEvents/KeyboardEvent.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include <algorithm>
#include <charconv>
#include <format>

namespace krys::web::html
{
  namespace
  {
    constexpr MonotonicTime::duration DigitTypeAheadTimeout = std::chrono::seconds(1);

    /// @brief @p value in decimal, zero padded to @p width digits.
    KRYS_NODISCARD DOMString PadNumber(int value, size_t width) noexcept
    {
      auto digits = std::format("{:0{}}", value, width);
      return DOMString(reinterpret_cast<const char8 *>(digits.data()), digits.size());
    }
  }

  int DateTimeNumericFieldElement::Range::ClampValue(int value) const noexcept
  {
    return std::clamp(value, Minimum, Maximum);
  }

  bool DateTimeNumericFieldElement::Range::IsInRange(int value) const noexcept
  {
    return value >= Minimum && value <= Maximum;
  }

  DateTimeNumericFieldElement::DateTimeNumericFieldElement(Document &document,
                                                           DateTimeFieldElementFieldOwner &fieldOwner,
                                                           const Range &range, int placeholder) noexcept
      : DateTimeFieldElement(document, fieldOwner), _range(range), _placeholder(FormatValue(placeholder)),
        _placeholderValue(placeholder)
  {
  }

  void DateTimeNumericFieldElement::AdjustMinInlineSize(css::ComputedStyle &style) const noexcept
  {
    auto &font = style.GetFontCascade();

    size_t length = 2;
    if (_range.Maximum > 999)
    {
      length = 4;
    }
    else if (_range.Maximum > 99)
    {
      length = 3;
    }

    auto &locale = LocaleForOwner();

    float inlineSize = 0;
    for (char8 c = '0'; c <= '9'; ++c)
    {
      auto numberString = locale.ConvertToLocalizedNumber(DOMString(length, c));
      inlineSize = std::max(inlineSize, font.Width(RenderBlock::ConstructTextRun(numberString, style)));
    }

    style.SetLogicalMinWidth(
      css::computed::MinimumSize::Fixed {inlineSize / style.UsedZoomForLength().Value});
  }

  int DateTimeNumericFieldElement::Maximum() const noexcept
  {
    return _range.Maximum;
  }

  DOMString DateTimeNumericFieldElement::FormatValue(int value) const noexcept
  {
    auto &locale = LocaleForOwner();

    if (_range.Maximum > 999)
    {
      return locale.ConvertToLocalizedNumber(PadNumber(value, 4));
    }
    if (_range.Maximum > 99)
    {
      return locale.ConvertToLocalizedNumber(PadNumber(value, 3));
    }
    return locale.ConvertToLocalizedNumber(PadNumber(value, 2));
  }

  bool DateTimeNumericFieldElement::HasValue() const noexcept
  {
    return _hasValue;
  }

  void DateTimeNumericFieldElement::SetEmptyValue(EventBehavior eventBehavior) noexcept
  {
    _value = 0;
    _hasValue = false;
    _typeAheadBuffer.clear();
    UpdateVisibleValue(eventBehavior);
  }

  void DateTimeNumericFieldElement::SetValueAsInteger(int value, EventBehavior eventBehavior) noexcept
  {
    _value = _range.ClampValue(value);
    _hasValue = true;
    UpdateVisibleValue(eventBehavior);
  }

  void DateTimeNumericFieldElement::SetValueAsIntegerByStepping(int value) noexcept
  {
    _typeAheadBuffer.clear();
    SetValueAsInteger(value, EventBehavior::DispatchInputAndChangeEvents);
  }

  void DateTimeNumericFieldElement::StepDown() noexcept
  {
    int newValue = _hasValue ? _value - 1 : _range.Maximum;
    if (!_range.IsInRange(newValue))
    {
      newValue = _range.Maximum;
    }
    SetValueAsIntegerByStepping(newValue);
  }

  void DateTimeNumericFieldElement::StepUp() noexcept
  {
    int newValue = _hasValue ? _value + 1 : _range.Minimum;
    if (!_range.IsInRange(newValue))
    {
      newValue = _range.Minimum;
    }
    SetValueAsIntegerByStepping(newValue);
  }

  DOMString DateTimeNumericFieldElement::Value() const noexcept
  {
    if (_hasValue)
    {
      return FormatValue(_value);
    }
    return {};
  }

  DOMString DateTimeNumericFieldElement::PlaceholderValue() const noexcept
  {
    return _placeholder;
  }

  void DateTimeNumericFieldElement::HandleKeyboardEvent(KeyboardEvent &keyboardEvent) noexcept
  {
    if (keyboardEvent.Type() != event_names::KeyPress)
    {
      return;
    }

    auto charCode = keyboardEvent.CharCode();
    char8 encoded[text::MaxUTF8SequenceLength];
    auto encodedLength = charCode < 0 ? 0 : text::EncodeUTF8(static_cast<char32>(charCode), encoded);
    if (!encodedLength)
    {
      return;
    }
    auto number = LocaleForOwner().ConvertFromLocalizedNumber(DOMStringView(encoded, encodedLength));
    int digit = number.empty() ? -1 : number[0] - '0';
    if (digit < 0 || digit > 9)
    {
      return;
    }

    auto timeSinceLastDigitChar = keyboardEvent.TimeStamp() - _lastDigitCharTime;
    _lastDigitCharTime = keyboardEvent.TimeStamp();

    if (timeSinceLastDigitChar > DigitTypeAheadTimeout)
    {
      _typeAheadBuffer.clear();
    }
    else if (auto length = _typeAheadBuffer.size())
    {
      auto maxLength = FormatValue(_range.Maximum).size();
      if (length == maxLength)
      {
        _typeAheadBuffer.clear();
      }
    }

    _typeAheadBuffer.append(number);
    int value = 0;
    auto *begin = reinterpret_cast<const char *>(_typeAheadBuffer.data());
    (void)std::from_chars(begin, begin + _typeAheadBuffer.size(), value);
    SetValueAsInteger(value, EventBehavior::DispatchInputAndChangeEvents);

    keyboardEvent.SetDefaultHandled();
  }

  void DateTimeNumericFieldElement::HandleBlurEvent(Event &event) noexcept
  {
    _typeAheadBuffer.clear();
    DateTimeFieldElement::HandleBlurEvent(event);
  }
}
