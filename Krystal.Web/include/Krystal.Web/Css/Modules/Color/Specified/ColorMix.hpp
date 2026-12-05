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

#include "Krystal.Colour/ColourInterpolationMethod.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"

namespace krys::web::css
{
  struct PlatformColorResolutionState;
}

namespace krys::web::css::specified
{
  struct ColorMix
  {
    struct Component
    {
      using PercentageType = css::specified::Percentage<Range {0, 100}>;

      css::specified::Color Color;
      Maybe<PercentageType> Percentage;

      KRYS_NODISCARD bool operator==(const Component &) const noexcept = default;
    };

    krys::ColourInterpolationMethod ColourInterpolationMethod;
    Component MixComponents1;
    Component MixComponents2;

    KRYS_NODISCARD bool operator==(const ColorMix &) const noexcept = default;
  };

  constexpr auto DefaultInterpolationMethodForColorMix =
    ColourInterpolationMethod {ColourInterpolationMethod::OKLab {}, AlphaPremultiplication::Premultiplied};

  KRYS_NODISCARD Colour CreateColor(const ColorMix &unresolved, PlatformColorResolutionState &state) noexcept;

  KRYS_NODISCARD bool ContainsCurrentColor(const ColorMix &unresolved) noexcept;

  KRYS_NODISCARD bool ContainsColorSchemeDependentColor(const ColorMix &unresolved) noexcept;
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::ColorMix>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::ColorMix &value) noexcept;
  };

  template <>
  struct ComputedStyleDependenciesCollector<specified::ColorMix>
  {
    void operator()(ComputedStyleDependencies &dependencies, const specified::ColorMix &value) noexcept;
  };

  template <>
  struct ValueChildrenVisitor<specified::ColorMix>
  {
    IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &func,
                               const specified::ColorMix &value) noexcept;
  };
}
