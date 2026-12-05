/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"

namespace krys::web::css
{
  struct PlatformColorResolutionState;
}

namespace krys::web::css::specified
{
  struct LightDarkColor
  {
    Color LightColor;
    Color DarkColor;

    KRYS_NODISCARD bool operator==(const LightDarkColor &) const noexcept;
  };

  KRYS_NODISCARD Colour CreateColor(const LightDarkColor &unresolved,
                                    PlatformColorResolutionState &state) noexcept;

  KRYS_NODISCARD bool ContainsCurrentColor(const LightDarkColor &unresolved) noexcept;

  KRYS_NODISCARD constexpr bool ContainsColorSchemeDependentColor(const LightDarkColor &) noexcept
  {
    return true;
  }
}

namespace krys::web::css
{
  enum class LightDarkColorAppearance : bool
  {
    Light,
    Dark,
  };

  template <>
  struct Serialiser<specified::LightDarkColor>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::LightDarkColor &value) noexcept;
  };

  template <>
  struct ComputedStyleDependenciesCollector<specified::LightDarkColor>
  {
    void operator()(ComputedStyleDependencies &dependencies, const specified::LightDarkColor &value) noexcept;
  };

  template <>
  struct ValueChildrenVisitor<specified::LightDarkColor>
  {
    IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &func,
                               const specified::LightDarkColor &value) noexcept;
  };
}
