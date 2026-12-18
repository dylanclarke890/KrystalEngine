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
#include "Krystal.Web/CSS/FillStroke/Computed/FillRule.hpp"
#include "Krystal.Web/CSS/Shapes/PathComputation.hpp"
#include "Krystal.Web/CSS/Shapes/Specified/Types/PathFunction.hpp"
#include "Krystal.Web/CSS/Shapes/WindRuleComputation.hpp"
#include "Krystal.Web/CSS/Values/Computed/FunctionNotation.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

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

    Maybe<computed::FillRule> FillRule;
    PathData Data;

    KRYS_NODISCARD bool operator==(const computed::Path &) const noexcept = default;
  };

  using PathFunction = FunctionNotation<KeywordId::Path, computed::Path>;
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::Path>
  {
    KRYS_NODISCARD computed::Path operator()(const specified::Path &, const ComputationContext &) noexcept;
  };

  template <>
  struct ToComputed<computed::Path::PathData>
  {
    KRYS_NODISCARD computed::Path::PathData operator()(const specified::Path::PathData &) noexcept;
  };

  template <>
  struct Serialise<computed::Path>
  {
    void operator()(StringBuilder &, const computed::Path &,
                    computed::PathConversion = computed::PathConversion::None) noexcept;
  };

  template <>
  struct Blend<computed::Path>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::Path &, const computed::Path &) noexcept;

    KRYS_NODISCARD computed::Path operator()(const computed::Path &, const computed::Path &,
                                             const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::Path> : TupleShape<&computed::Path::FillRule, &computed::Path::Data>
  {
  };
}

namespace krys::web::css
{
  template <>
  struct PathComputation<computed::Path>
  {
    KRYS_NODISCARD web::Path operator()(const computed::Path &, const RectF &, ZoomFactor) noexcept;
  };

  template <>
  struct WindRuleComputation<computed::Path>
  {
    KRYS_NODISCARD WindRule operator()(const computed::Path &) noexcept;
  };
}
