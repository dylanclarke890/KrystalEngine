/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include <tuple>

namespace krys::web::css
{
  // Types can specialize this and set the value to true to be treated as "optional-like"
  // for CSS value type algorithms.
  // Requirements: Types be comparable to bool and have a operator* function.
  template <typename>
  constexpr bool TreatAsOptionalLike = false;

  // The `OptionalLike` concept can be used to filter to types that specialize `TreatAsOptionalLike`.
  template <typename T>
  concept OptionalLike = TreatAsOptionalLike<T>;

  // Types can specialize this and set the value to true to be treated as "tuple-like"
  // for CSS value type algorithms.
  // NOTE: This gets automatically specialized when using the *_TUPLE_LIKE_CONFORMANCE macros.
  // Requirements: Types must have conform the to the standard tuple-like pseudo-protocol.
  template <typename>
  constexpr bool TreatAsTupleLike = false;

  // The `TupleLike` concept can be used to filter to types that specialize `TreatAsTupleLike`.
  template <typename T>
  concept TupleLike = TreatAsTupleLike<T>;

  // Types can specialize this and set the value to true to be treated as "range-like"
  // for CSS value type algorithms.
  // Requirements: Types must have valid begin()/end() functions.
  template <typename>
  constexpr bool TreatAsRangeLike = false;

  // The `RangeLike` concept can be used to filter to types that specialize `TreatAsRangeLike`.
  template <typename T>
  concept RangeLike = TreatAsRangeLike<T>;

  // Types can specialize this and set the value to true to be treated as "variant-like"
  // for CSS value type algorithms.
  // Requirements: Types must be able to be passed to krys::SwitchOn().
  template <typename>
  constexpr bool TreatAsVariantLike = false;

  // The `VariantLike` concept can be used to filter to types that specialize `TreatAsVariantLike`.
  template <typename T>
  concept VariantLike = TreatAsVariantLike<T>;

  template <typename T>
  constexpr inline bool TreatAsOptionalLike<Maybe<T>> = true;

  template <typename T, typename TTraits>
  constexpr inline bool TreatAsOptionalLike<Markable<T, TTraits>> = true;

  template <typename... Ts>
  constexpr inline bool TreatAsTupleLike<std::tuple<Ts...>> = true;

  template <typename... Ts>
  constexpr inline bool TreatAsVariantLike<Variant<Ts...>> = true;
}
