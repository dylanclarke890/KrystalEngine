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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Internals/Concepts.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"
#include <tuple>
#include <type_traits>
#include <utility>

namespace krys::web::css
{
  /// @brief What goes between the members of a tuple-like or range-like @p T when it's serialised; null for
  /// nothing.
  template <typename T>
  constexpr Maybe<ValueSeparator> SerialisationSeparator = null;

  /// @brief Whether a tuple-like @p T of two or four members leaves out those that repeat the others when
  /// it's serialised, as `margin` does.
  template <typename T>
  constexpr bool SerialisationCoalescing = false;

  /// @brief `SerialisationSeparator<T>` as text.
  template <typename T>
  constexpr CSSOMStringView SerialisationSeparatorString =
    SerialisationSeparator<T> ? CSSOMStringView {ToCssText(*SerialisationSeparator<T>)} : CSSOMStringView {};
}

/// @brief Defines what goes between the members of a type when it's serialised.
#define KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, separator)                                           \
  template <>                                                                                                \
  constexpr inline ::krys::Maybe<::krys::web::css::ValueSeparator>                                           \
    krys::web::css::SerialisationSeparator<T> = separator;

/// @brief Defines a simple `get()` implementation for a single value `name`.
#define KRYS_DEFINE_TYPE_WRAPPER_GET(T, name)                                                                \
  template <size_t>                                                                                          \
  KRYS_NODISCARD const auto &get(const T &wrapper) noexcept                                                  \
  {                                                                                                          \
    return wrapper.name;                                                                                     \
  }

/// @brief Defines tuple-like conformance for a type with `numberOfArguments` arguments.
#define KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                             \
  namespace std                                                                                              \
  {                                                                                                          \
    template <>                                                                                              \
    class tuple_size<T> : public std::integral_constant<size_t, numberOfArguments>                           \
    {                                                                                                        \
    };                                                                                                       \
                                                                                                             \
    template <size_t I>                                                                                      \
    class tuple_element<I, T>                                                                                \
    {                                                                                                        \
    public:                                                                                                  \
      using type = decltype(get<I>(std::declval<T>()));                                                      \
    };                                                                                                       \
  }                                                                                                          \
                                                                                                             \
  template <>                                                                                                \
  constexpr inline bool ::krys::web::css::TreatAsTupleLike<T> = true;

/// @brief Defines tuple-like conformance and that the type should be serialized as space separated.
#define KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                             \
  KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                                   \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Space)

/// @brief Defines tuple-like conformance and that the type should be serialized as coalescing and space
/// separated.
#define KRYS_DEFINE_COALESCING_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                  \
  static_assert(numberOfArguments == 2 || numberOfArguments == 4);                                           \
  KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                   \
  template <>                                                                                                \
  constexpr inline bool krys::web::css::SerialisationCoalescing<T> = true;

/// @brief Defines tuple-like conformance and that the type should be serialized as comma separated.
#define KRYS_DEFINE_COMMA_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                             \
  KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                                   \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Comma)

/// @brief Defines tuple-like conformance and that the type should be serialized as slash separated.
#define KRYS_DEFINE_SLASH_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                             \
  KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                                   \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Slash)

/// @brief Defines tuple-like conformance for a wrapper type.
#define KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(T) KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, 1)

/// @brief Defines variant-like conformance for a type.
#define KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(T)                                                              \
  template <>                                                                                                \
  constexpr inline bool ::krys::web::css::TreatAsVariantLike<T> = true;

/// @brief Defines range-like conformance for a type.
#define KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(T)                                                                \
  template <>                                                                                                \
  constexpr inline bool ::krys::web::css::TreatAsRangeLike<T> = true;

/// @brief Defines range-like conformance and that the type should be serialized as space separated.
#define KRYS_DEFINE_SPACE_SEPARATED_RANGE_LIKE_CONFORMANCE(T)                                                \
  KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(T)                                                                      \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Space)

/// @brief Defines a range-like conformance and that the type should be serialized as comma separated.
#define KRYS_DEFINE_COMMA_SEPARATED_RANGE_LIKE_CONFORMANCE(T)                                                \
  KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(T)                                                                      \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Comma)
