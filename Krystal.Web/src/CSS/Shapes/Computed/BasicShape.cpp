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

#include "Krystal.Web/CSS/Shapes/Computed/BasicShape.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"

namespace krys::web::css
{
  web::Path PathComputation<computed::BasicShape>::operator()(const computed::BasicShape &shape,
                                                              const RectF &rect, ZoomFactor zoom) noexcept
  {
    return krys::SwitchOn(shape,
                          [&](const auto &shape) { return krys::web::css::ComputePath(shape, rect, zoom); });
  }

  WindRule WindRuleComputation<computed::BasicShape>::operator()(const computed::BasicShape &shape) noexcept
  {
    return krys::SwitchOn(
      shape, [&](const computed::PathFunction &path) { return krys::web::css::ComputeWindRule(path); },
      [&](const computed::PolygonFunction &polygon) { return krys::web::css::ComputeWindRule(polygon); },
      [&](const computed::ShapeFunction &shape) { return krys::web::css::ComputeWindRule(shape); },
      [&](const auto &) { return WindRule::NonZero; });
  }
}

namespace krys::web::css::traits
{
  computed::BasicShape
    ToComputed<computed::BasicShape>::operator()(const specified::BasicShape &value,
                                                 const ComputationContext &context) noexcept
  {
    using computed::BasicShape;
    return krys::SwitchOn(
      value, [&](const Indirect<specified::PathFunction> &heldPath) -> BasicShape
      { return css::ToComputed<computed::PathFunction>(*heldPath, context); },
      [&](const Indirect<specified::RectFunction> &heldRect) -> BasicShape
      { return computed::InsetFunction {ToComputedInset(heldRect->Parameters, context)}; },
      [&](const Indirect<specified::XywhFunction> &heldXywh) -> BasicShape
      { return computed::InsetFunction {ToComputedInset(heldXywh->Parameters, context)}; },
      [&](const Indirect<specified::CircleFunction> &heldCircle) -> BasicShape
      { return css::ToComputed<computed::CircleFunction>(*heldCircle, context); },
      [&](const Indirect<specified::EllipseFunction> &heldEllipse) -> BasicShape
      { return css::ToComputed<computed::EllipseFunction>(*heldEllipse, context); },
      [&](const Indirect<specified::InsetFunction> &heldInset) -> BasicShape
      { return css::ToComputed<computed::InsetFunction>(*heldInset, context); },
      [&](const Indirect<specified::PolygonFunction> &heldPolygon) -> BasicShape
      { return css::ToComputed<computed::PolygonFunction>(*heldPolygon, context); },
      [&](const Indirect<specified::ShapeFunction> &heldShape) -> BasicShape
      { return css::ToComputed<computed::ShapeFunction>(*heldShape, context); });
  }

  void Serialise<computed::BasicShape>::operator()(StringBuilder &builder, const computed::BasicShape &value,
                                                   computed::PathConversion conversion) noexcept
  {
    krys::SwitchOn(
      value, [&](const computed::PathFunction &path) { css::Serialise(builder, path, conversion); },
      [&](const auto &shape) { css::Serialise(builder, shape); });
  }

  bool Blend<computed::BasicShape>::CanBlend(const computed::BasicShape &a,
                                             const computed::BasicShape &b) noexcept
  {
    return std::visit(
      krys::CreateVisitor([]<typename T>(const T &a, const T &b) { return css::CanBlend(a, b); },
                          [](const computed::ShapeFunction &a, const computed::PathFunction &b)
                          { return css::CanBlendShapeWithPath(*a, *b); },
                          [](const computed::PathFunction &a, const computed::ShapeFunction &b)
                          { return css::CanBlendShapeWithPath(*b, *a); },
                          [](const auto &, const auto &) { return false; }),
      a, b);
  }

  computed::BasicShape Blend<computed::BasicShape>::operator()(const computed::BasicShape &a,
                                                               const computed::BasicShape &b,
                                                               const BlendingContext &context) noexcept
  {
    return std::visit(
      krys::CreateVisitor(
        [&]<typename T>(const T &a, const T &b) -> computed::BasicShape
        { return {css::Blend(a, b, context)}; },
        [&](const computed::ShapeFunction &a, const computed::PathFunction &b) -> computed::BasicShape
        { return {css::Blend(a, computed::ShapeFunction {*css::MakeShapeFromPath(*b)}, context)}; },
        [&](const computed::PathFunction &a, const computed::ShapeFunction &b) -> computed::BasicShape
        { return {css::Blend(computed::ShapeFunction {*css::MakeShapeFromPath(*a)}, b, context)}; },
        [&](const auto &, const auto &) -> computed::BasicShape { krys_unreachable(); }),
      a, b);
  }
}
