/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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
#include "Krystal.Web/Css/Modules/Shapes/Specified/FillRule.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Svg/Internals/SVGPathByteStream.hpp"

namespace krys::web::css::specified
{
  // <path()> = path( <'fill-rule'>? , <string> )
  // https://drafts.csswg.org/css-shapes-1/#funcdef-basic-shape-path
  struct Path
  {
    struct PathData
    {
      SVGPathByteStream ByteStream;

      KRYS_NODISCARD bool operator==(const PathData &) const noexcept = default;
    };

    Maybe<web::css::specified::FillRule> FillRule;
    PathData Data;

    KRYS_NODISCARD bool operator==(const Path &) const noexcept = default;
  };

  using PathFunction = FunctionNotation<ValueId::Path, Path>;

  template <size_t I>
  KRYS_NODISCARD const auto &get(const Path &value) noexcept
  {
    if constexpr (!I)
    {
      return value.FillRule;
    }
    else if constexpr (I == 1)
    {
      return value.Data;
    }
  }
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::Path>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::Path &value) noexcept;
  };

  template <>
  struct ComputedStyleDependenciesCollector<specified::Path::PathData>
  {
    void operator()(ComputedStyleDependencies &dependencies, const specified::Path::PathData &data) noexcept;
  };

  template <>
  struct ValueChildrenVisitor<specified::Path::PathData>
  {
    KRYS_NODISCARD IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &func,
                                              const specified::Path::PathData &data) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::Path, 2)
