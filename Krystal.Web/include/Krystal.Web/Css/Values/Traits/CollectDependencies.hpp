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

#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/PropertyIdentifier.hpp"
#include "Krystal.Web/Css/Values/Internals/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Internals/Concepts.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css
{
  namespace traits
  {
    /// @brief Adds what a value of @p CSSType depends on to a `ComputedStyleDependencies`.
    template <typename CSSType>
    struct CollectDependencies;
  }

  struct CollectDependenciesInvoker
  {
    template <typename CSSType>
    void operator()(ComputedStyleDependencies &dependencies, const CSSType &value) const noexcept
    {
      traits::CollectDependencies<CSSType> {}(dependencies, value);
    }

    template <typename CSSType>
    KRYS_NODISCARD ComputedStyleDependencies operator()(const CSSType &value) const noexcept
    {
      ComputedStyleDependencies dependencies;
      this->operator()(dependencies, value);
      return dependencies;
    }
  };

  constexpr CollectDependenciesInvoker CollectDependencies {};

  template <typename CSSType>
  void CollectDependenciesOnOptionalLike(ComputedStyleDependencies &dependencies,
                                         const CSSType &value) noexcept
  {
    if (!value)
    {
      return;
    }

    CollectDependencies(dependencies, *value);
  }

  template <typename CSSType>
  void CollectDependenciesOnTupleLike(ComputedStyleDependencies &dependencies, const CSSType &value) noexcept
  {
    krys::apply([&](const auto &...x) { (..., CollectDependencies(dependencies, x)); }, value);
  }

  template <typename CSSType>
  void CollectDependenciesOnRangeLike(ComputedStyleDependencies &dependencies, const CSSType &value) noexcept
  {
    for (const auto &element : value)
    {
      CollectDependencies(dependencies, element);
    }
  }

  template <typename CSSType>
  void CollectDependenciesOnVariantLike(ComputedStyleDependencies &dependencies,
                                        const CSSType &value) noexcept
  {
    krys::SwitchOn(value, [&](const auto &alternative) { CollectDependencies(dependencies, alternative); });
  }

  // Constrained for `TreatAsOptionalLike`.
  template <OptionalLike CSSType>
  struct traits::CollectDependencies<CSSType>
  {
    void operator()(ComputedStyleDependencies &dependencies, const CSSType &value) noexcept
    {
      CollectDependenciesOnOptionalLike(dependencies, value);
    }
  };

  // Constrained for `TreatAsTupleLike`.
  template <TupleLike CSSType>
  struct traits::CollectDependencies<CSSType>
  {
    void operator()(ComputedStyleDependencies &dependencies, const CSSType &value) noexcept
    {
      CollectDependenciesOnTupleLike(dependencies, value);
    }
  };

  // Constrained for `TreatAsRangeLike`.
  template <RangeLike CSSType>
  struct traits::CollectDependencies<CSSType>
  {
    void operator()(ComputedStyleDependencies &dependencies, const CSSType &value) noexcept
    {
      CollectDependenciesOnRangeLike(dependencies, value);
    }
  };

  // Constrained for `TreatAsVariantLike`.
  template <VariantLike CSSType>
  struct traits::CollectDependencies<CSSType>
  {
    void operator()(ComputedStyleDependencies &dependencies, const CSSType &value) noexcept
    {
      CollectDependenciesOnVariantLike(dependencies, value);
    }
  };

  // Specialization for `KeywordValueConstant`.
  template <ValueId C>
  struct traits::CollectDependencies<KeywordValueConstant<C>>
  {
    constexpr void operator()(ComputedStyleDependencies &, const KeywordValueConstant<C> &) noexcept
    {
      // Nothing to do.
    }
  };

  // Specialization for `CustomIdentifier`.
  template <>
  struct traits::CollectDependencies<CustomIdentifier>
  {
    constexpr void operator()(ComputedStyleDependencies &, const CustomIdentifier &) noexcept
    {
      // Nothing to do.
    }
  };

  // Specialization for `PropertyIdentifier`.
  template <>
  struct traits::CollectDependencies<PropertyIdentifier>
  {
    constexpr void operator()(ComputedStyleDependencies &, const PropertyIdentifier &) noexcept
    {
      // Nothing to do.
    }
  };

  // Specialization for `CSSOMStringAtom`.
  template <>
  struct traits::CollectDependencies<CSSOMStringAtom>
  {
    constexpr void operator()(ComputedStyleDependencies &, const CSSOMStringAtom &) noexcept
    {
      // Nothing to do.
    }
  };

  // Specialization for `CSSOMString`.
  template <>
  struct traits::CollectDependencies<CSSOMString>
  {
    constexpr void operator()(ComputedStyleDependencies &, const CSSOMString &) noexcept
    {
      // Nothing to do.
    }
  };

  // Specialization for `net::Url`.
  template <>
  struct traits::CollectDependencies<net::Url>
  {
    constexpr void operator()(ComputedStyleDependencies &, const net::Url &)
    {
      // Nothing to do.
    }
  };
}
