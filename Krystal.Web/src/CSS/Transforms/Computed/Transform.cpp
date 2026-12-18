/*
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

#include "Krystal.Web/CSS/Transforms/Computed/Transform.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"

namespace krys::web::css
{
  TransformOperations ToPlatform<computed::Transform>::operator()(const computed::Transform &value,
                                                                  const SizeF &size, ZoomFactor zoom) noexcept
  {
    List<TransformOperation> operations;
    for (const auto &transformFunction : value)
    {
      operations.push_back(css::ConvertToPlatform(transformFunction, size, zoom));
    }
    return TransformOperations {krys::move(operations)};
  }
}

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD computed::Transform TransformFromBlendedList(computed::TransformList &&list) noexcept
    {
      if (list.empty())
      {
        return keywords::None {};
      }
      return computed::Transform {krys::move(list)};
    }
  }
}

namespace krys::web::css::traits
{
  computed::Transform ToComputed<computed::Transform>::operator()(const specified::Transform &value,
                                                                  const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [](keywords::None keyword) -> computed::Transform { return keyword; },
      [&](const specified::TransformList &list) -> computed::Transform
      {
        return computed::TransformList {computed::TransformList::Container(
          std::from_range, list
                             | std::views::transform(
                               [&](const specified::TransformFunction &function)
                               { return css::ToComputed<computed::TransformFunction>(function, context); }))};
      });
  }

  bool Blend<computed::Transform>::CanBlend(const computed::Transform &from, const computed::Transform &to,
                                            const BlendingContext &context) noexcept
  {
    return css::CanBlend(from._value, to._value, context);
  }

  computed::Transform Blend<computed::Transform>::operator()(const computed::Transform &from,
                                                             const computed::Transform &to,
                                                             const lerp::Context &context) noexcept
  {
    return TransformFromBlendedList(css::Blend(from._value, to._value, context));
  }
}
