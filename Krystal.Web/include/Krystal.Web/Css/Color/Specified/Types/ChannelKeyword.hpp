/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/TypeList.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  /// @brief A keyword for a channel of a relative color's origin color, such as the `r` in
  /// `rgb(from red r 0 0)`. One in a `calc()` is a `calc::Symbol` instead.
  /// @see https://drafts.csswg.org/css-color-5/#relative-colors
  struct ChannelKeyword
  {
    KeywordId Value;

    constexpr explicit ChannelKeyword(KeywordId value) noexcept : Value {value}
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const ChannelKeyword &) const noexcept = default;
  };

  template <typename T>
  struct IsChannelKeyword : IntegralConstant<bool, SameType<T, ChannelKeyword>>
  {
  };

  /// @brief The types of @p TList and `ChannelKeyword`.
  template <typename TList>
  using PlusChannelKeyword = AppendToTypeList<TList, ChannelKeyword>;

  /// @brief The types of @p TList other than `ChannelKeyword`.
  template <typename TList>
  using MinusChannelKeyword = RemoveTypesIf<TList, IsChannelKeyword>;
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::ChannelKeyword>
  {
    void operator()(StringBuilder &builder, const specified::ChannelKeyword &value) noexcept;
  };

  template <>
  struct CollectDependencies<specified::ChannelKeyword>
  {
    constexpr void operator()(ComputedStyleDependencies &, const specified::ChannelKeyword &) noexcept
    {
    }
  };
}
