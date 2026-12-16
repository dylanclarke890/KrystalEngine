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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css::specified
{
  struct TextEmphasisPosition;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-text-decor-4/#propdef-text-emphasis-position

  enum class TextEmphasisPositionValue : uint8
  {
    Over,
    Under,
    Left,
    Right,
  };

  consteval auto EnumKeywords(TextEmphasisPositionValue) noexcept
  {
    return KeywordTable<TextEmphasisPositionValue>({
      {TextEmphasisPositionValue::Over, KeywordId::Over},
      {TextEmphasisPositionValue::Under, KeywordId::Under},
      {TextEmphasisPositionValue::Left, KeywordId::Left},
      {TextEmphasisPositionValue::Right, KeywordId::Right},
    });
  }

  using TextEmphasisPositionValueEnumSet = SpaceSeparated<EnumSet<TextEmphasisPositionValue>>;

  // FIXME: This could be packed into 2 bits if we didn't use an EnumSet.
  struct TextEmphasisPosition
  {
    using Set = EnumSet<TextEmphasisPositionValue>;
    /// @brief What `ToRaw` gives and `FromRaw` takes.
    using RawType = Set::StorageType;
    using value_type = TextEmphasisPositionValueEnumSet::value_type;

    constexpr TextEmphasisPosition(TextEmphasisPositionValueEnumSet &&set) noexcept : _value {krys::move(set)}
    {
    }

    constexpr TextEmphasisPosition(value_type value) noexcept
        : TextEmphasisPosition {TextEmphasisPositionValueEnumSet {value}}
    {
    }

    constexpr TextEmphasisPosition(std::initializer_list<value_type> initializerList) noexcept
        : TextEmphasisPosition {TextEmphasisPositionValueEnumSet {initializerList}}
    {
    }

    /// @brief The position @p keywords name, such as `over right`.
    template <KeywordId... C>
    requires(sizeof...(C) > 0)
    constexpr TextEmphasisPosition(Keyword<C>... keywords) noexcept
        : TextEmphasisPosition {{FromKeyword<TextEmphasisPositionValue>(keywords)...}}
    {
    }

    KRYS_NODISCARD constexpr static TextEmphasisPosition FromRaw(Set::StorageType rawValue) noexcept
    {
      return TextEmphasisPositionValueEnumSet {Set::FromRaw(rawValue)};
    }

    KRYS_NODISCARD constexpr Set::StorageType ToRaw() const noexcept
    {
      return _value->ToRaw();
    }

    KRYS_NODISCARD constexpr bool Contains(TextEmphasisPositionValue e) const noexcept
    {
      return _value.contains(e);
    }

    KRYS_NODISCARD constexpr bool ContainsAny(Set other) const noexcept
    {
      return _value->ContainsAny(other);
    }

    KRYS_NODISCARD constexpr bool ContainsAll(Set other) const noexcept
    {
      return _value->ContainsAll(other);
    }

    KRYS_NODISCARD constexpr bool ContainsOnly(Set other) const noexcept
    {
      return _value->ContainsOnly(other);
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (Contains(TextEmphasisPositionValue::Over))
      {
        if (Contains(TextEmphasisPositionValue::Left))
        {
          return visitor(css::CreateSpaceSeparated(keywords::Over {}, keywords::Left {}));
        }
        return visitor(css::CreateSpaceSeparated(keywords::Over {}));
      }

      if (Contains(TextEmphasisPositionValue::Left))
      {
        return visitor(css::CreateSpaceSeparated(keywords::Under {}, keywords::Left {}));
      }
      return visitor(css::CreateSpaceSeparated(keywords::Under {}));
    }

    KRYS_NODISCARD constexpr bool operator==(const TextEmphasisPosition &) const noexcept = default;

  private:
    TextEmphasisPositionValueEnumSet _value;
  };

  KRYS_NODISCARD constexpr TextEmphasisPosition InitialTextEmphasisPosition() noexcept
  {
    return {keywords::Over {}, keywords::Right {}};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::TextEmphasisPosition>
  {
    KRYS_NODISCARD computed::TextEmphasisPosition
      operator()(const specified::TextEmphasisPosition &) noexcept;
  };

  template <>
  struct Shape<computed::TextEmphasisPosition> : VariantShape
  {
  };
}
