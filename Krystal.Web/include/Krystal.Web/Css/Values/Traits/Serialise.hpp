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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/PropertyIdentifier.hpp"
#include "Krystal.Web/Css/Values/Internals/Concepts.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include <utility>

namespace krys::web::css
{
  namespace traits
  {
    /// @brief Appends a value's CSS text. Types that aren't built from others specialise it:
    ///
    /// template <>
    /// struct traits::Serialise<T>
    /// {
    ///   void operator()(StringBuilder &, const T &) noexcept;
    /// };
    ///
    /// A computed type that needs the style it's from takes a `const RenderStyle &` after the value.
    template <typename T>
    struct Serialise;
  }

  struct SerialiseInvoker
  {
    /// @param context What @p value or the values in it may need, such as the `RenderStyle` of a computed
    /// value. Types whose trait doesn't take it are serialised without it.
    template <typename T, typename... TContext>
    void operator()(StringBuilder &builder, const T &value, TContext &&...context) const noexcept
    {
      if constexpr (requires { traits::Serialise<T> {}(builder, value, std::forward<TContext>(context)...); })
      {
        traits::Serialise<T> {}(builder, value, std::forward<TContext>(context)...);
      }
      else
      {
        traits::Serialise<T> {}(builder, value);
      }
    }

    template <typename CSSType, typename... Rest>
    requires(!SameType<CSSType, StringBuilder>)
    KRYS_NODISCARD CSSOMString operator()(const CSSType &value, Rest &&...rest) const noexcept
    {
      StringBuilder builder;
      this->operator()(builder, value, std::forward<Rest>(rest)...);
      return krys::move(builder).ToString();
    }
  };

  constexpr SerialiseInvoker Serialise {};

  void SerialiseCustomIdentifier(StringBuilder &, const CustomIdentifier &) noexcept;

  void SerialisePropertyIdentifier(StringBuilder &, const PropertyIdentifier &) noexcept;

  void SerialiseString(StringBuilder &, const CSSOMStringAtom &) noexcept;

  void SerialiseString(StringBuilder &, const CSSOMString &) noexcept;

  template <typename CSSType, typename... Rest>
  void SerialiseOnOptionalLike(StringBuilder &builder, const CSSType &value, Rest &&...rest) noexcept
  {
    if (!value)
    {
      return;
    }

    Serialise(builder, *value, std::forward<Rest>(rest)...);
  }

  template <typename CSSType, typename... Rest>
  void SerialiseOnTupleLike(StringBuilder &builder, const CSSType &value,
                            // Passed to each element's conversion, so never forwarded.
                            // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
                            CSSOMStringView separator, Rest &&...rest) noexcept
  {
    CSSOMStringView swappedSeparator = u8"";
    auto caller = krys::CreateVisitor(
      [&]<OptionalLike T>(const T &element)
      {
        if (!element)
        {
          return;
        }

        builder.Append(std::exchange(swappedSeparator, separator));
        Serialise(builder, *element, rest...);
      },
      [&](const auto &element)
      {
        builder.Append(std::exchange(swappedSeparator, separator));
        Serialise(builder, element, rest...);
      });

    krys::apply([&](const auto &...x) { (..., caller(x)); }, value);
  }

  template <typename CSSType, typename... Rest>
  void SerialiseOnTupleLikeCoalescing(StringBuilder &builder, const CSSType &value, CSSOMStringView separator,
                                      Rest &&...rest) noexcept
  {
    if constexpr (std::tuple_size_v<CSSType> == 2)
    {
      if (get<0>(value) != get<1>(value))
      {
        SerialiseOnTupleLike(builder, std::tuple {get<0>(value), get<1>(value)}, separator,
                             std::forward<Rest>(rest)...);
        return;
      }

      Serialise(builder, get<0>(value), std::forward<Rest>(rest)...);
    }
    else if constexpr (std::tuple_size_v<CSSType> == 4)
    {
      if (get<3>(value) != get<1>(value))
      {
        SerialiseOnTupleLike(builder, std::tuple {get<0>(value), get<1>(value), get<2>(value), get<3>(value)},
                             separator, std::forward<Rest>(rest)...);
        return;
      }

      if (get<2>(value) != get<0>(value))
      {
        SerialiseOnTupleLike(builder, std::tuple {get<0>(value), get<1>(value), get<2>(value)}, separator,
                             std::forward<Rest>(rest)...);
        return;
      }

      if (get<1>(value) != get<0>(value))
      {
        SerialiseOnTupleLike(builder, std::tuple {get<0>(value), get<1>(value)}, separator,
                             std::forward<Rest>(rest)...);
        return;
      }
      Serialise(builder, get<0>(value), std::forward<Rest>(rest)...);
    }
  }

  template <typename CSSType, typename... Rest>
  void SerialiseOnRangeLike(StringBuilder &builder, const CSSType &value,
                            // Passed to each element's conversion, so never forwarded.
                            // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
                            CSSOMStringView separator, Rest &&...rest) noexcept
  {
    CSSOMStringView swappedSeparator = u8"";
    for (const auto &element : value)
    {
      builder.Append(std::exchange(swappedSeparator, separator));
      Serialise(builder, element, rest...);
    }
  }

  template <typename CSSType, typename... Rest>
  void SerialiseOnVariantLike(StringBuilder &builder, const CSSType &value, Rest &&...rest) noexcept
  {
    krys::SwitchOn(value, [&](const auto &alternative)
                   { Serialise(builder, alternative, std::forward<Rest>(rest)...); });
  }

  // Constrained for `TreatAsOptionalLike`.
  template <OptionalLike CSSType>
  struct traits::Serialise<CSSType>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const CSSType &value, Rest &&...rest) noexcept
    {
      SerialiseOnOptionalLike(builder, value, std::forward<Rest>(rest)...);
    }
  };

  // Constrained for `TreatAsTupleLike`.
  template <TupleLike CSSType>
  struct traits::Serialise<CSSType>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const CSSType &value, Rest &&...rest) noexcept
    {
      if constexpr (SerialisationCoalescing<CSSType>)
      {
        SerialiseOnTupleLikeCoalescing(builder, value, SerialisationSeparatorString<CSSType>,
                                       std::forward<Rest>(rest)...);
      }
      else
      {
        SerialiseOnTupleLike(builder, value, SerialisationSeparatorString<CSSType>,
                             std::forward<Rest>(rest)...);
      }
    }
  };

  // Constrained for `TreatAsRangeLike`.
  template <RangeLike CSSType>
  struct traits::Serialise<CSSType>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const CSSType &value, Rest &&...rest) noexcept
    {
      SerialiseOnRangeLike(builder, value, SerialisationSeparatorString<CSSType>,
                           std::forward<Rest>(rest)...);
    }
  };

  // Constrained for `TreatAsVariantLike`.
  template <VariantLike CSSType>
  struct traits::Serialise<CSSType>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const CSSType &value, Rest &&...rest) noexcept
    {
      SerialiseOnVariantLike(builder, value, std::forward<Rest>(rest)...);
    }
  };

  // Specialization for `KeywordValueConstant`.
  template <ValueId C>
  struct traits::Serialise<KeywordValueConstant<C>>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const KeywordValueConstant<C> &value, Rest &&...) noexcept
    {
      builder.Append(ToLower(value.Value));
    }
  };

  // Specialization for `CustomIdentifier`.
  template <>
  struct traits::Serialise<CustomIdentifier>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const CustomIdentifier &value, Rest &&...) noexcept
    {
      SerialiseCustomIdentifier(builder, value);
    }
  };

  // Specialization for `PropertyIdentifier`.
  template <>
  struct traits::Serialise<PropertyIdentifier>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const PropertyIdentifier &value, Rest &&...) noexcept
    {
      SerialisePropertyIdentifier(builder, value);
    }
  };

  // Specialization for `CSSOMString`.
  template <>
  struct traits::Serialise<CSSOMString>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const CSSOMString &value, Rest &&...) noexcept
    {
      SerialiseString(builder, value);
    }
  };

  // Specialization for `CSSOMStringAtom`.
  template <>
  struct traits::Serialise<CSSOMStringAtom>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const CSSOMStringAtom &value, Rest &&...) noexcept
    {
      SerialiseString(builder, value);
    }
  };

  // Specialization for `FunctionNotation`.
  template <ValueId Name, typename CSSType>
  struct traits::Serialise<FunctionNotation<Name, CSSType>>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const FunctionNotation<Name, CSSType> &value,
                    Rest &&...rest) noexcept
    {
      builder.Append(ToString(value.Name));
      builder.Append(u8'(');
      css::Serialise(builder, value.Parameters, std::forward<Rest>(rest)...);
      builder.Append(u8')');
    }
  };
}
