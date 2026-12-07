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

#include "Krystal.Web/Css/Modules/Transforms/Computed/Transform.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::Transform
    CSSValueConversion<css::computed::Transform>::operator()(BuilderState &state,
                                                             const css::Value &value) noexcept
  {
    auto transform = css::SpecifiedFrom<css::specified::Transform>(value);
    if (!transform)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::None {};
    }

    return krys::SwitchOn(
      *transform, [](css::keywords::None keyword) -> css::computed::Transform { return keyword; },
      [&](const css::specified::TransformList &list) -> css::computed::Transform
      {
        return css::computed::TransformList {css::computed::TransformList::Container(
          std::from_range, list
                             | std::views::transform([&](const css::specified::TransformFunction &function)
                                                     { return ConvertToStyle(function, state); }))};
      });
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::Transform>::operator()(css::ValuePool &, const RenderStyle &style,
                                                           const css::computed::Transform &value) noexcept
  {
    if (value.IsNone())
    {
      return css::TypedValue<css::specified::Transform>::Create(css::keywords::None {});
    }
    css::specified::TransformList list;
    for (const auto &function : value)
    {
      list.Value.push_back(ConvertToCSS(function, style));
    }
    return css::TypedValue<css::specified::Transform>::Create(krys::move(list));
  }

  // MARK: - Blending
  bool Blending<css::computed::Transform>::CanBlend(const css::computed::Transform &from,
                                                    const css::computed::Transform &to,
                                                    CompositeOperation compositeOperation) noexcept
  {
    return style::CanBlend(from._value, to._value, compositeOperation);
  }

  namespace
  {
    KRYS_NODISCARD css::computed::Transform
      TransformFromBlendedList(css::computed::TransformList &&list) noexcept
    {
      if (list.empty())
      {
        return css::keywords::None {};
      }
      return css::computed::Transform {krys::move(list)};
    }
  }

  css::computed::Transform Blending<css::computed::Transform>::Blend(const css::computed::Transform &from,
                                                                     const css::computed::Transform &to,
                                                                     const BlendingContext &context) noexcept
  {
    return TransformFromBlendedList(
      Blending<css::computed::TransformList> {}.Blend(from._value, to._value, context));
  }

  css::computed::Transform
    Blending<css::computed::Transform>::Blend(const css::computed::Transform &from,
                                              const css::computed::Transform &to,
                                              const interpolation::Context &context) noexcept
  {
    return TransformFromBlendedList(
      Blending<css::computed::TransformList> {}.Blend(from._value, to._value, context));
  }

  // MARK: - Platform
  TransformOperations ToPlatform<css::computed::Transform>::operator()(const css::computed::Transform &value,
                                                                       const SizeF &size) noexcept
  {
    List<TransformOperation> operations;
    for (const auto &transformFunction : value)
    {
      operations.push_back(style::ConvertToPlatform(transformFunction, size));
    }
    return TransformOperations {krys::move(operations)};
  }
}
