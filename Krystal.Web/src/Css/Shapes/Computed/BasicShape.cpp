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

#include "Krystal.Web/Css/Shapes/Computed/BasicShape.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesSerialisation.hpp"

namespace krys::web::style
{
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

  web::Path PathComputation<css::computed::BasicShape>::operator()(const css::computed::BasicShape &shape,
                                                                   const RectF &rect) noexcept
  {
    return krys::SwitchOn(shape,
                          [&](const auto &shape) { return krys::web::style::ComputePath(shape, rect); });
  }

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

namespace krys::web::css
{
  computed::BasicShape ToComputed<computed::BasicShape>::operator()(const specified::BasicShape &value,
                                                                    const style::BuilderState &state,
                                                                    Maybe<float> zoom) noexcept
  {
    using computed::BasicShape;
    return krys::SwitchOn(
      value, [&](const specified::PathFunction &path) -> BasicShape
      { return ConvertToComputed<computed::PathFunction>(path, state, zoom); },
      [&](const specified::RectFunction &rect) -> BasicShape
      { return computed::InsetFunction {ToComputedInset(rect.Parameters, state)}; },
      [&](const specified::XywhFunction &xywh) -> BasicShape
      { return computed::InsetFunction {ToComputedInset(xywh.Parameters, state)}; },
      [&](const specified::CircleFunction &circle) -> BasicShape
      { return ConvertToComputed<computed::CircleFunction>(circle, state); },
      [&](const specified::EllipseFunction &ellipse) -> BasicShape
      { return ConvertToComputed<computed::EllipseFunction>(ellipse, state); },
      [&](const specified::InsetFunction &inset) -> BasicShape
      { return ConvertToComputed<computed::InsetFunction>(inset, state); },
      [&](const specified::PolygonFunction &polygon) -> BasicShape
      { return ConvertToComputed<computed::PolygonFunction>(polygon, state); },
      [&](const specified::ShapeFunction &shape) -> BasicShape
      { return ConvertToComputed<computed::ShapeFunction>(shape, state); });
  }

  void Serialiser<computed::BasicShape>::operator()(StringBuilder &builder, const computed::BasicShape &value,
                                                    const RenderStyle &style,
                                                    computed::PathConversion conversion) noexcept
  {
    krys::SwitchOn(
      value, [&](const computed::PathFunction &path) { Serialise(builder, path, style, conversion); },
      [&](const auto &shape) { Serialise(builder, shape, style); });
  }
}
