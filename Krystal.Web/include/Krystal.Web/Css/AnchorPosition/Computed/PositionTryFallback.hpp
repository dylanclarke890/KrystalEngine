/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/AnchorPosition/Computed/PositionTryFallbackTactic.hpp"
#include "Krystal.Web/Css/CSSOM/ImmutableStyleProperties.hpp"
#include "Krystal.Web/Css/Scoping/Computed/ScopedName.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css::specified
{
  struct PositionTryFallback;
}

namespace krys::web::css::computed
{
  /// @brief An entry of `position-try-fallbacks`.
  // [ <dashed-ident> || <try-tactic> ] | <position-area>
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-try-fallbacks
  struct PositionTryFallback
  {
    using Tactic = PositionTryFallbackTactic;

    struct RuleAndTactics
    {
      Markable<computed::ScopedName> Rule;
      Maybe<SpaceSeparated<SmallList<Tactic, 0>>> Tactics;

      KRYS_NODISCARD bool operator==(const RuleAndTactics &) const noexcept = default;
    };

    struct PositionArea
    {
      RefPtr<const ImmutableStyleProperties> Properties;

      KRYS_NODISCARD bool operator==(const PositionArea &) const noexcept;
    };

    // Only one of these is valid at a time.
    // FIXME: Use a Variant<PositionTryFallback::RuleAndTactics, PositionTryFallback::PositionArea> to enforce
    // this invariant, and then make PositionArea use a Ref instead of a RefPtr.
    RuleAndTactics RuleAndTacticsFallback {};
    PositionArea PositionAreaFallback {};

    KRYS_NODISCARD bool IsPositionArea() const noexcept
    {
      return !!PositionAreaFallback.Properties;
    }

    KRYS_NODISCARD bool IsRuleAndTactics() const noexcept
    {
      return !PositionAreaFallback.Properties;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsPositionArea())
      {
        return visitor(PositionAreaFallback);
      }
      return visitor(RuleAndTacticsFallback);
    }

    KRYS_NODISCARD bool operator==(const PositionTryFallback &) const noexcept;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const PositionTryFallback::RuleAndTactics &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Rule;
    }
    else if constexpr (I == 1)
    {
      return value.Tactics;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::PositionTryFallback>
  {
    KRYS_NODISCARD computed::PositionTryFallback operator()(const specified::PositionTryFallback &,
                                                            const StyleBuilderState &) noexcept;
  };

  template <>
  struct Serialise<computed::PositionTryFallback::PositionArea>
  {
    void operator()(StringBuilder &, const computed::PositionTryFallback::PositionArea &) noexcept;
  };
}

namespace krys::web::css
{
  // `PositionTryFallback::PositionArea` is special-cased to handle `ImmutableStyleProperties`.
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::PositionTryFallback::RuleAndTactics> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::PositionTryFallback)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::PositionTryFallback::RuleAndTactics, 2)
