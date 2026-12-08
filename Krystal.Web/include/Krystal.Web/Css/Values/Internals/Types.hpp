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

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/IterationStatus.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/PropertyIdentifier.hpp"
#include "Krystal.Web/Css/Values/Internals/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Internals/Concepts.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"

namespace krys::web::css
{
#pragma region Serialisation

  /// @brief Appends a value's CSS text. Types that aren't built from others specialise it:
  ///
  /// template <>
  /// struct Serialiser<T>
  /// {
  ///   void operator()(StringBuilder &, const T &) noexcept;
  /// };
  ///
  /// A computed type that needs the style it's from takes a `const RenderStyle &` after the value.
  template <typename T>
  struct Serialiser;

  struct SerialiseInvoker
  {
    /// @param context What @p value or the values in it may need, such as the `RenderStyle` of a computed
    /// value. Types whose `Serialiser` doesn't take it are serialised without it.
    template <typename T, typename... TContext>
    void operator()(StringBuilder &builder, const T &value, TContext &&...context) const noexcept
    {
      if constexpr (requires { Serialiser<T> {}(builder, value, std::forward<TContext>(context)...); })
      {
        Serialiser<T> {}(builder, value, std::forward<TContext>(context)...);
      }
      else
      {
        Serialiser<T> {}(builder, value);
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
  struct Serialiser<CSSType>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const CSSType &value, Rest &&...rest) noexcept
    {
      SerialiseOnOptionalLike(builder, value, std::forward<Rest>(rest)...);
    }
  };

  // Constrained for `TreatAsTupleLike`.
  template <TupleLike CSSType>
  struct Serialiser<CSSType>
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
  struct Serialiser<CSSType>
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
  struct Serialiser<CSSType>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const CSSType &value, Rest &&...rest) noexcept
    {
      SerialiseOnVariantLike(builder, value, std::forward<Rest>(rest)...);
    }
  };

  // Specialization for `KeywordValueConstant`.
  template <ValueId C>
  struct Serialiser<KeywordValueConstant<C>>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const KeywordValueConstant<C> &value, Rest &&...) noexcept
    {
      builder.Append(ToLower(value.Value));
    }
  };

  // Specialization for `CustomIdentifier`.
  template <>
  struct Serialiser<CustomIdentifier>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const CustomIdentifier &value, Rest &&...) noexcept
    {
      SerialiseCustomIdentifier(builder, value);
    }
  };

  // Specialization for `PropertyIdentifier`.
  template <>
  struct Serialiser<PropertyIdentifier>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const PropertyIdentifier &value, Rest &&...) noexcept
    {
      SerialisePropertyIdentifier(builder, value);
    }
  };

  // Specialization for `CSSOMString`.
  template <>
  struct Serialiser<CSSOMString>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const CSSOMString &value, Rest &&...) noexcept
    {
      SerialiseString(builder, value);
    }
  };

  // Specialization for `CSSOMStringAtom`.
  template <>
  struct Serialiser<CSSOMStringAtom>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const CSSOMStringAtom &value, Rest &&...) noexcept
    {
      SerialiseString(builder, value);
    }
  };

  // Specialization for `FunctionNotation`.
  template <ValueId Name, typename CSSType>
  struct Serialiser<FunctionNotation<Name, CSSType>>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const FunctionNotation<Name, CSSType> &value,
                    Rest &&...rest) noexcept
    {
      builder.Append(ToString(value.Name));
      builder.Append(u8'(');
      Serialise(builder, value.Parameters, std::forward<Rest>(rest)...);
      builder.Append(u8')');
    }
  };

#pragma endregion

#pragma region ComputedStyleDependencies

  template <typename CSSType>
  struct ComputedStyleDependenciesCollector;

  struct ComputedStyleDependenciesCollectorInvoker
  {
    template <typename CSSType>
    void operator()(ComputedStyleDependencies &dependencies, const CSSType &value) const noexcept
    {
      ComputedStyleDependenciesCollector<CSSType> {}(dependencies, value);
    }

    template <typename CSSType>
    KRYS_NODISCARD ComputedStyleDependencies operator()(const CSSType &value) const noexcept
    {
      ComputedStyleDependencies dependencies;
      this->operator()(dependencies, value);
      return dependencies;
    }
  };

  constexpr ComputedStyleDependenciesCollectorInvoker CollectComputedStyleDependencies {};

  template <typename CSSType>
  void CollectComputedStyleDependenciesOnOptionalLike(ComputedStyleDependencies &dependencies,
                                                      const CSSType &value) noexcept
  {
    if (!value)
    {
      return;
    }

    CollectComputedStyleDependencies(dependencies, *value);
  }

  template <typename CSSType>
  void CollectComputedStyleDependenciesOnTupleLike(ComputedStyleDependencies &dependencies,
                                                   const CSSType &value) noexcept
  {
    krys::apply([&](const auto &...x) { (..., CollectComputedStyleDependencies(dependencies, x)); }, value);
  }

  template <typename CSSType>
  void CollectComputedStyleDependenciesOnRangeLike(ComputedStyleDependencies &dependencies,
                                                   const CSSType &value) noexcept
  {
    for (const auto &element : value)
    {
      CollectComputedStyleDependencies(dependencies, element);
    }
  }

  template <typename CSSType>
  void CollectComputedStyleDependenciesOnVariantLike(ComputedStyleDependencies &dependencies,
                                                     const CSSType &value) noexcept
  {
    krys::SwitchOn(value, [&](const auto &alternative)
                   { CollectComputedStyleDependencies(dependencies, alternative); });
  }

  // Constrained for `TreatAsOptionalLike`.
  template <OptionalLike CSSType>
  struct ComputedStyleDependenciesCollector<CSSType>
  {
    void operator()(ComputedStyleDependencies &dependencies, const CSSType &value) noexcept
    {
      CollectComputedStyleDependenciesOnOptionalLike(dependencies, value);
    }
  };

  // Constrained for `TreatAsTupleLike`.
  template <TupleLike CSSType>
  struct ComputedStyleDependenciesCollector<CSSType>
  {
    void operator()(ComputedStyleDependencies &dependencies, const CSSType &value) noexcept
    {
      CollectComputedStyleDependenciesOnTupleLike(dependencies, value);
    }
  };

  // Constrained for `TreatAsRangeLike`.
  template <RangeLike CSSType>
  struct ComputedStyleDependenciesCollector<CSSType>
  {
    void operator()(ComputedStyleDependencies &dependencies, const CSSType &value) noexcept
    {
      CollectComputedStyleDependenciesOnRangeLike(dependencies, value);
    }
  };

  // Constrained for `TreatAsVariantLike`.
  template <VariantLike CSSType>
  struct ComputedStyleDependenciesCollector<CSSType>
  {
    void operator()(ComputedStyleDependencies &dependencies, const CSSType &value) noexcept
    {
      CollectComputedStyleDependenciesOnVariantLike(dependencies, value);
    }
  };

  // Specialization for `KeywordValueConstant`.
  template <ValueId C>
  struct ComputedStyleDependenciesCollector<KeywordValueConstant<C>>
  {
    constexpr void operator()(ComputedStyleDependencies &, const KeywordValueConstant<C> &) noexcept
    {
      // Nothing to do.
    }
  };

  // Specialization for `CustomIdentifier`.
  template <>
  struct ComputedStyleDependenciesCollector<CustomIdentifier>
  {
    constexpr void operator()(ComputedStyleDependencies &, const CustomIdentifier &) noexcept
    {
      // Nothing to do.
    }
  };

  // Specialization for `PropertyIdentifier`.
  template <>
  struct ComputedStyleDependenciesCollector<PropertyIdentifier>
  {
    constexpr void operator()(ComputedStyleDependencies &, const PropertyIdentifier &) noexcept
    {
      // Nothing to do.
    }
  };

  // Specialization for `CSSOMStringAtom`.
  template <>
  struct ComputedStyleDependenciesCollector<CSSOMStringAtom>
  {
    constexpr void operator()(ComputedStyleDependencies &, const CSSOMStringAtom &) noexcept
    {
      // Nothing to do.
    }
  };

  // Specialization for `CSSOMString`.
  template <>
  struct ComputedStyleDependenciesCollector<CSSOMString>
  {
    constexpr void operator()(ComputedStyleDependencies &, const CSSOMString &) noexcept
    {
      // Nothing to do.
    }
  };

  // Specialization for `net::Url`.
  template <>
  struct ComputedStyleDependenciesCollector<net::Url>
  {
    constexpr void operator()(ComputedStyleDependencies &, const net::Url &)
    {
      // Nothing to do.
    }
  };

#pragma endregion

#pragma region BaseUrlDependency

  /// @brief Whether a value of @p CSSType may resolve differently against another base URL: whether it holds
  /// a relative URL. The URL types specialise it; aggregates ask their parts, and other types have none.
  template <typename CSSType>
  struct BaseUrlDependency;

  struct BaseUrlDependencyInvoker
  {
    template <typename CSSType>
    KRYS_NODISCARD bool operator()(const CSSType &value) const noexcept
    {
      return BaseUrlDependency<CSSType> {}(value);
    }
  };

  constexpr BaseUrlDependencyInvoker MayDependOnBaseUrlIn {};

  template <typename CSSType>
  struct BaseUrlDependency
  {
    KRYS_NODISCARD bool operator()(const CSSType &value) const noexcept
    {
      if constexpr (OptionalLike<CSSType>)
      {
        return value && MayDependOnBaseUrlIn(*value);
      }
      else if constexpr (VariantLike<CSSType>)
      {
        return krys::SwitchOn(value,
                              [](const auto &alternative) { return MayDependOnBaseUrlIn(alternative); });
      }
      else if constexpr (RangeLike<CSSType>)
      {
        for (const auto &element : value)
        {
          if (MayDependOnBaseUrlIn(element))
          {
            return true;
          }
        }
        return false;
      }
      else if constexpr (TupleLike<CSSType>)
      {
        return krys::apply([](const auto &...part) { return (MayDependOnBaseUrlIn(part) || ...); }, value);
      }
      else
      {
        return false;
      }
    }
  };

#pragma endregion

#pragma region SubresourceTraversal

  /// @brief Calls a handler with the resources loaded for a value of @p CSSType, until it returns true. The
  /// types that keep theirs specialise it; aggregates ask their parts, and other types have none.
  /// @return True if the handler did.
  template <typename CSSType>
  struct SubresourceTraversal;

  struct SubresourceTraversalInvoker
  {
    template <typename CSSType>
    KRYS_NODISCARD bool operator()(const Func<bool(const CachedResource &)> &handler,
                                   const CSSType &value) const noexcept
    {
      return SubresourceTraversal<CSSType> {}(handler, value);
    }
  };

  constexpr SubresourceTraversalInvoker TraverseSubresourcesIn {};

  template <typename CSSType>
  struct SubresourceTraversal
  {
    KRYS_NODISCARD bool operator()(KRYS_MAYBE_UNUSED const Func<bool(const CachedResource &)> &handler,
                                   KRYS_MAYBE_UNUSED const CSSType &value) const noexcept
    {
      if constexpr (OptionalLike<CSSType>)
      {
        return value && TraverseSubresourcesIn(handler, *value);
      }
      else if constexpr (VariantLike<CSSType>)
      {
        return krys::SwitchOn(value, [&](const auto &alternative)
                              { return TraverseSubresourcesIn(handler, alternative); });
      }
      else if constexpr (RangeLike<CSSType>)
      {
        for (const auto &element : value)
        {
          if (TraverseSubresourcesIn(handler, element))
          {
            return true;
          }
        }
        return false;
      }
      else if constexpr (TupleLike<CSSType>)
      {
        return krys::apply([&](const auto &...part)
                           { return (TraverseSubresourcesIn(handler, part) || ...); }, value);
      }
      else
      {
        return false;
      }
    }
  };

#pragma endregion
}
