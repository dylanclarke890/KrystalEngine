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

#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::computed
{
  // <'text-transform'> = none | [ capitalize | uppercase | lowercase ] || full-width || full-size-kana |
  // math-auto https://drafts.csswg.org/css-text/#propdef-text-transform Additional value `math-auto` added by
  // MathML https://w3c.github.io/mathml-core/#math-auto-transform

  enum class TextTransformValue : uint8
  {
    Capitalize,
    Uppercase,
    Lowercase,
    FullWidth,
    FullSizeKana,
    MathAuto,
  };

  constexpr auto maxTextTransformValue = TextTransformValue::MathAuto;

  using TextTransformValueEnumSet = css::SpaceSeparatedEnumSet<TextTransformValue>;

  // FIXME: This could be packed in to 5 bits if we didn't use an EnumSet.
  struct TextTransform
  {
    using EnumSet = TextTransformValueEnumSet;
    using value_type = TextTransformValueEnumSet::value_type;

    constexpr TextTransform(css::keywords::None) noexcept
    {
    }

    constexpr TextTransform(EnumSet &&set) noexcept : _value {krys::move(set)}
    {
    }

    constexpr TextTransform(value_type value) noexcept : TextTransform {EnumSet {value}}
    {
    }

    constexpr TextTransform(std::initializer_list<value_type> initializerList) noexcept
        : TextTransform {EnumSet {initializerList}}
    {
    }

    KRYS_NODISCARD constexpr static TextTransform FromRaw(EnumSet::StorageType rawValue) noexcept
    {
      return EnumSet::FromRaw(rawValue);
    }

    KRYS_NODISCARD constexpr EnumSet::StorageType ToRaw() const noexcept
    {
      return _value.ToRaw();
    }

    KRYS_NODISCARD constexpr bool Contains(TextTransformValue e) const noexcept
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

    KRYS_NODISCARD constexpr bool IsNone() const noexcept
    {
      return _value.empty();
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNone())
      {
        return visitor(css::keywords::None {});
      }

      return visitor(_value);
    }

    KRYS_NODISCARD constexpr bool operator==(const TextTransform &) const noexcept = default;

  private:
    EnumSet _value;
  };
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::TextTransform>
  {
    KRYS_NODISCARD css::computed::TextTransform operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::TextTransform>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::TextTransform &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::TextTransform)
