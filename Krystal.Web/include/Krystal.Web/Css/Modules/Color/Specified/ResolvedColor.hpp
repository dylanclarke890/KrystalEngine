/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"

namespace krys::web::css
{
  struct PlatformColorResolutionState;
}

namespace krys::web::css::specified
{
  struct ResolvedColor
  {
    Colour Value;

    KRYS_NODISCARD bool operator==(const ResolvedColor &) const noexcept = default;
  };

  KRYS_NODISCARD inline Colour CreateColor(const ResolvedColor &unresolved,
                                           PlatformColorResolutionState &) noexcept
  {
    return unresolved.Value;
  }

  KRYS_NODISCARD constexpr bool ContainsColorSchemeDependentColor(const ResolvedColor &) noexcept
  {
    return false;
  }

  KRYS_NODISCARD constexpr bool ContainsCurrentColor(const ResolvedColor &) noexcept
  {
    return false;
  }
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::ResolvedColor>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::ResolvedColor &value) noexcept;
  };

  template <>
  struct ComputedStyleDependenciesCollector<specified::ResolvedColor>
  {
    constexpr void operator()(ComputedStyleDependencies &, const specified::ResolvedColor &) noexcept
    {
    }
  };

  template <>
  struct ValueChildrenVisitor<specified::ResolvedColor>
  {
    constexpr IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &,
                                         const specified::ResolvedColor &) noexcept
    {
      return IterationStatus::Continue;
    }
  };
}
