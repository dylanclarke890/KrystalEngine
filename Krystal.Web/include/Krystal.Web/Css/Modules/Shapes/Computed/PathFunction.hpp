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
#include "Krystal.Web/Css/Modules/Shapes/Computed/FillRule.hpp"
#include "Krystal.Web/Css/Modules/Shapes/PathComputation.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/PathFunction.hpp"
#include "Krystal.Web/Css/Modules/Shapes/WindRuleComputation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"

namespace krys::web::css::computed
{
  enum class PathConversion : bool
  {
    None,
    ForceAbsolute,
  };

  struct Path
  {
    struct PathData
    {
      SVGPathByteStream ByteStream;

      KRYS_NODISCARD bool operator==(const PathData &) const noexcept = default;
    };

    Maybe<css::computed::FillRule> FillRule;
    PathData Data;

    float Zoom {1};

    KRYS_NODISCARD bool operator==(const css::computed::Path &) const noexcept = default;
  };

  using PathFunction = css::FunctionNotation<css::ValueId::Path, css::computed::Path>;

  template <size_t I>
  const auto &get(const css::computed::Path &value)
  {
    if constexpr (!I)
    {
      return value.FillRule;
    }
    else if constexpr (I == 1)
    {
      return value.Data;
    }
    else if constexpr (I == 2)
    {
      return value.Zoom;
    }
  }

  // MARK: - Path

  // MARK: - Wind Rule
}

namespace krys::web::style
{
  template <>
  struct PathComputation<css::computed::Path>
  {
    KRYS_NODISCARD web::Path operator()(const css::computed::Path &, const RectF &) noexcept;
  };

  template <>
  struct WindRuleComputation<css::computed::Path>
  {
    KRYS_NODISCARD WindRule operator()(const css::computed::Path &) noexcept;
  };

  // MARK: - Conversion

  // Non-standard parameters, `conversion` and `zoom`, are needed in some instances of Style <-> CSS
  // conversions for Path.

  template <>
  struct ToCSS<css::computed::Path>
  {
    KRYS_NODISCARD css::specified::Path
      operator()(const css::computed::Path &, const RenderStyle &,
                 css::computed::PathConversion = css::computed::PathConversion::None) noexcept;
  };

  template <>
  struct ToStyle<css::specified::Path>
  {
    KRYS_NODISCARD css::computed::Path operator()(const css::specified::Path &, const BuilderState &,
                                                  Maybe<float> zoom = 1.0f) noexcept;
  };

  template <>
  struct ToCSS<css::computed::Path::PathData>
  {
    KRYS_NODISCARD css::specified::Path::PathData
      operator()(const css::computed::Path::PathData &, const RenderStyle &,
                 css::computed::PathConversion = css::computed::PathConversion::None) noexcept;
  };

  template <>
  struct ToStyle<css::specified::Path::PathData>
  {
    KRYS_NODISCARD css::computed::Path::PathData operator()(const css::specified::Path::PathData &,
                                                            const BuilderState &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::PathFunction>
  {
    KRYS_NODISCARD Ref<css::Value>
      operator()(css::ValuePool &, const RenderStyle &, const css::computed::PathFunction &,
                 css::computed::PathConversion = css::computed::PathConversion::None) noexcept;
  };

  // MARK: - Serialization

  template <>
  struct Serialiser<css::computed::Path>
  {
    void operator()(StringBuilder &, const css::SerialisationContext &, const RenderStyle &,
                    const css::computed::Path &,
                    css::computed::PathConversion = css::computed::PathConversion::None) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::Path>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::Path &, const css::computed::Path &) noexcept;

    KRYS_NODISCARD static css::computed::Path Blend(const css::computed::Path &, const css::computed::Path &,
                                                    const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::Path, 2)
