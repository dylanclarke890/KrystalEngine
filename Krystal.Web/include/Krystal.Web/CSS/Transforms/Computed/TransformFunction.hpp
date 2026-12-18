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
#include "Krystal.Web/CSS/Transforms/Computed/TransformFunctions.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToSpecified.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css
{
  class ComputedStyle;
  class ComputationContext;
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::TransformFunction>
  {
    KRYS_NODISCARD computed::TransformFunction operator()(const specified::TransformFunction &,
                                                          const ComputationContext &) noexcept;
  };

  template <>
  struct Serialise<computed::TransformFunction>
  {
    void operator()(StringBuilder &, const computed::TransformFunction &, const ComputedStyle &) noexcept;
  };

  template <>
  struct Serialise<TransformationMatrix>
  {
    void operator()(StringBuilder &, const TransformationMatrix &, const ComputedStyle &) noexcept;
  };

  /// @brief A `matrix()`, or a `matrix3d()` if it isn't affine.
  template <>
  struct Blend<computed::TransformFunction>
  {
    KRYS_NODISCARD computed::TransformFunction operator()(const computed::TransformFunction &,
                                                          const computed::TransformFunction &,
                                                          const BlendingContext &) noexcept;
  };
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::TransformFunction>
  {
    KRYS_NODISCARD TransformOperation operator()(const computed::TransformFunction &, const SizeF &,
                                                 ZoomFactor) noexcept;
  };
}
