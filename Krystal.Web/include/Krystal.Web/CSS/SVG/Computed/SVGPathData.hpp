/*
 * Copyright (C) 2012 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials
 *    provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/Types/PathFunction.hpp"

namespace krys::web::css::specified
{
  struct SVGPathData;
}

namespace krys::web::css::computed
{
  /// @see https://svgwg.org/svg2-draft/paths.html#DProperty
  // NOTE: The type is `SVGPathData` as `D` is just a bit too opaque.
  struct SVGPathData
  {
    SVGPathData(keywords::None) noexcept
    {
    }

    SVGPathData(computed::PathFunction &&path) noexcept : _path {krys::move(path)}
    {
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return !_path;
    }

    KRYS_NODISCARD bool IsPath() const noexcept
    {
      return !!_path;
    }

    KRYS_NODISCARD const Maybe<computed::PathFunction> &TryPath() const noexcept KRYS_LIFETIME_BOUND
    {
      return _path;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNone())
      {
        return visitor(keywords::None {});
      }
      return visitor(*_path);
    }

    KRYS_NODISCARD bool operator==(const SVGPathData &) const noexcept = default;

  private:
    Maybe<computed::PathFunction> _path;
  };

  KRYS_NODISCARD inline SVGPathData InitialD() noexcept
  {
    return keywords::None {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::SVGPathData>
  {
    KRYS_NODISCARD computed::SVGPathData operator()(const specified::SVGPathData &,
                                                    const ComputationContext &) noexcept;
  };

  template <>
  struct Serialise<computed::SVGPathData>
  {
    void operator()(StringBuilder &, const computed::SVGPathData &) noexcept;
  };

  template <>
  struct Blend<computed::SVGPathData>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::SVGPathData &,
                                        const computed::SVGPathData &) noexcept;

    KRYS_NODISCARD computed::SVGPathData operator()(const computed::SVGPathData &,
                                                    const computed::SVGPathData &,
                                                    const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::SVGPathData> : VariantShape
  {
  };
}
