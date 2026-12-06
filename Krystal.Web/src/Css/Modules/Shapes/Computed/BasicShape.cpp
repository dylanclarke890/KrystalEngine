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

#include "Krystal.Web/Css/Modules/Shapes/Computed/BasicShape.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/BasicShapeValue.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::specified::BasicShape
    ToCSS<css::computed::BasicShape>::operator()(const css::computed::BasicShape &value,
                                                 const RenderStyle &style,
                                                 css::computed::PathConversion conversion) noexcept
  {
    return krys::SwitchOn(
      value, [&](const auto &shape) { return css::specified::BasicShape {ConvertToCSS(shape, style)}; },
      [&](const css::computed::PathFunction &path)
      { return css::specified::BasicShape {ConvertToCSS(path, style, conversion)}; });
  }

  css::computed::BasicShape ToStyle<css::specified::BasicShape>::operator()(
    const css::specified::BasicShape &value, const BuilderState &builderState, Maybe<float> zoom) noexcept
  {
    return krys::SwitchOn(
      value,
      [&](const auto &shape) { return css::computed::BasicShape {ConvertToStyle(shape, builderState)}; },
      [&](const css::specified::PathFunction &path)
      { return css::computed::BasicShape {ConvertToStyle(path, builderState, zoom)}; });
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::BasicShape>::operator()(css::ValuePool &, const RenderStyle &style,
                                                            const css::computed::BasicShape &value,
                                                            css::computed::PathConversion conversion) noexcept
  {
    return css::BasicShapeValue::Create(ConvertToCSS(value, style, conversion));
  }

  css::computed::BasicShape CSSValueConversion<css::computed::BasicShape>::operator()(
    BuilderState &builderState, const css::Value &value, Maybe<float> zoom) noexcept
  {
    return ConvertToStyle(Downcast<css::BasicShapeValue>(value).GetShape(), builderState, zoom);
  }

  // MARK: - Serialization
  void Serialiser<css::computed::BasicShape>::operator()(StringBuilder &builder,
                                                         const css::SerialisationContext &context,
                                                         const RenderStyle &style,
                                                         const css::computed::BasicShape &value,
                                                         css::computed::PathConversion conversion) noexcept
  {
    css::Serialise(builder, context, ConvertToCSS(value, style, conversion));
  }

  // MARK: - Blending
  bool Blending<css::computed::BasicShape>::CanBlend(const css::computed::BasicShape &a,
                                                     const css::computed::BasicShape &b) noexcept
  {
    return std::visit(
      krys::CreateVisitor([]<typename T>(const T &a, const T &b) { return style::CanBlend(a, b); },
                          [](const css::computed::ShapeFunction &a, const css::computed::PathFunction &b)
                          { return CanBlendShapeWithPath(*a, *b); },
                          [](const css::computed::PathFunction &a, const css::computed::ShapeFunction &b)
                          { return CanBlendShapeWithPath(*b, *a); },
                          [](const auto &, const auto &) { return false; }),
      a, b);
  }

  css::computed::BasicShape
    Blending<css::computed::BasicShape>::Blend(const css::computed::BasicShape &a,
                                               const css::computed::BasicShape &b,
                                               const BlendingContext &context) noexcept
  {
    return std::visit(
      krys::CreateVisitor(
        [&]<typename T>(const T &a, const T &b) -> css::computed::BasicShape
        { return {krys::web::style::Blend(a, b, context)}; },
        [&](const css::computed::ShapeFunction &a,
            const css::computed::PathFunction &b) -> css::computed::BasicShape
        {
          return {krys::web::style::Blend(a, css::computed::ShapeFunction {*MakeShapeFromPath(*b)}, context)};
        },
        [&](const css::computed::PathFunction &a,
            const css::computed::ShapeFunction &b) -> css::computed::BasicShape
        {
          return {krys::web::style::Blend(css::computed::ShapeFunction {*MakeShapeFromPath(*a)}, b, context)};
        },
        [&](const auto &, const auto &) -> css::computed::BasicShape { krys_unreachable(); }),
      a, b);
  }

  // MARK: - Path
  web::Path PathComputation<css::computed::BasicShape>::operator()(const css::computed::BasicShape &shape,
                                                                   const RectF &rect) noexcept
  {
    return krys::SwitchOn(shape,
                          [&](const auto &shape) { return krys::web::style::ComputePath(shape, rect); });
  }

  // MARK: - Winding
  WindRule WindRuleComputation<css::computed::BasicShape>::operator()(
    const css::computed::BasicShape &shape) noexcept
  {
    return krys::SwitchOn(
      shape, [&](const css::computed::PathFunction &path) { return krys::web::style::ComputeWindRule(path); },
      [&](const css::computed::PolygonFunction &polygon)
      { return krys::web::style::ComputeWindRule(polygon); }, [&](const css::computed::ShapeFunction &shape)
      { return krys::web::style::ComputeWindRule(shape); }, [&](const auto &) { return WindRule::NonZero; });
  }
}
