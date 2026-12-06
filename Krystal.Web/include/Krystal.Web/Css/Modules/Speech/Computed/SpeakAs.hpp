/*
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/Css/Values/KeywordMappings.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::computed
{
  // <'speak-as'> = none | normal | spell-out || digits || [ literal-punctuation | no-punctuation ]
  // FIXME: `none` is non-standard and computes to `normal`
  // https://drafts.csswg.org/css-speech-1/#propdef-speak-as

  enum class SpeakAsValue : uint8
  {
    SpellOut,
    Digits,
    LiteralPunctuation,
    NoPunctuation,
  };

  using SpeakAsValueEnumSet = css::SpaceSeparatedEnumSet<SpeakAsValue>;

  struct SpeakAs
  {
    using EnumSet = SpeakAsValueEnumSet;
    using value_type = SpeakAsValueEnumSet::value_type;

    constexpr SpeakAs(css::keywords::Normal) noexcept
    {
    }

    constexpr SpeakAs(EnumSet &&set) noexcept : _value {krys::move(set)}
    {
    }

    constexpr SpeakAs(value_type value) noexcept : SpeakAs {EnumSet {value}}
    {
    }

    constexpr SpeakAs(std::initializer_list<value_type> initializerList) noexcept
        : SpeakAs {EnumSet {initializerList}}
    {
    }

    KRYS_NODISCARD constexpr static SpeakAs FromRaw(EnumSet::StorageType rawValue) noexcept
    {
      return EnumSet::FromRaw(rawValue);
    }

    KRYS_NODISCARD constexpr EnumSet::StorageType ToRaw() const noexcept
    {
      return _value.ToRaw();
    }

    KRYS_NODISCARD constexpr bool Contains(SpeakAsValue e) const noexcept
    {
      return _value.contains(e);
    }

    KRYS_NODISCARD constexpr bool ContainsAny(EnumSet other) const noexcept
    {
      return _value.ContainsAny(other.Value);
    }

    KRYS_NODISCARD constexpr bool ContainsAll(EnumSet other) const noexcept
    {
      return _value.ContainsAll(other.Value);
    }

    KRYS_NODISCARD constexpr bool ContainsOnly(EnumSet other) const noexcept
    {
      return _value.ContainsOnly(other.Value);
    }

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return _value.empty();
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNormal())
      {
        return visitor(css::keywords::Normal {});
      }
      return visitor(_value);
    }

    KRYS_NODISCARD constexpr bool operator==(const SpeakAs &) const noexcept = default;

  private:
    EnumSet _value;
  };
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::SpeakAs>
  {
    KRYS_NODISCARD css::computed::SpeakAs operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::SpeakAs>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::SpeakAs &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::SpeakAs)

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::SpeakAsValue
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(SpellOut) CASE(Digits) CASE(LiteralPunctuation) CASE(NoPunctuation)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
