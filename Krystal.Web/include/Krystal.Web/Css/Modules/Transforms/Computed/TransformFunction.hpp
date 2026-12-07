/*
 * Copyright (C) 2012 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER “AS IS” AND ANY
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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Computed/TransformFunctions.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct ToStyle<css::specified::TransformFunction>
  {
    KRYS_NODISCARD css::computed::TransformFunction operator()(const css::specified::TransformFunction &,
                                                               const BuilderState &) noexcept;
  };

  template <>
  struct ToCSS<css::computed::TransformFunction>
  {
    KRYS_NODISCARD css::specified::TransformFunction operator()(const css::computed::TransformFunction &,
                                                                const RenderStyle &) noexcept;
  };

  /// @brief A `matrix()`, or a `matrix3d()` if it isn't affine.
  template <>
  struct ToCSS<TransformationMatrix>
  {
    KRYS_NODISCARD css::specified::TransformFunction operator()(const TransformationMatrix &,
                                                                const RenderStyle &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::TransformFunction>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::TransformFunction &) noexcept;
  };

  // MARK: - Serialization

  template <>
  struct Serialiser<css::computed::TransformFunction>
  {
    void operator()(StringBuilder &, const css::SerialisationContext &, const RenderStyle &,
                    const css::computed::TransformFunction &) noexcept;
  };

  template <>
  struct Serialiser<TransformationMatrix>
  {
    void operator()(StringBuilder &, const css::SerialisationContext &, const RenderStyle &,
                    const TransformationMatrix &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::TransformFunction>
  {
    KRYS_NODISCARD static css::computed::TransformFunction Blend(const css::computed::TransformFunction &,
                                                                 const css::computed::TransformFunction &,
                                                                 const BlendingContext &) noexcept;
  };

  // MARK: - Platform

  template <>
  struct ToPlatform<css::computed::TransformFunction>
  {
    KRYS_NODISCARD TransformOperation operator()(const css::computed::TransformFunction &,
                                                 const SizeF &) noexcept;
  };
}
