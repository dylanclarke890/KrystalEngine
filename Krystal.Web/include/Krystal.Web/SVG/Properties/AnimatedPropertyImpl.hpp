/*
 * Copyright (C) 2018-2019 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/SVG/Properties/AnimatedDecoratedProperty.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPrimitiveProperty.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyList.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedValueProperty.hpp"
#include "Krystal.Web/SVG/Properties/DecoratedEnumeration.hpp"
#include "Krystal.Web/SVG/Properties/PathDataProperty.hpp"
#include "Krystal.Web/SVG/Properties/SVGAnimatedString.hpp"
#include "Krystal.Web/SVG/SVGAngle.hpp"
#include "Krystal.Web/SVG/SVGLength.hpp"
#include "Krystal.Web/SVG/SVGLengthList.hpp"
#include "Krystal.Web/SVG/SVGMarkerTypes.hpp"
#include "Krystal.Web/SVG/SVGNumberList.hpp"
#include "Krystal.Web/SVG/SVGPointList.hpp"
#include "Krystal.Web/SVG/SVGPreserveAspectRatio.hpp"
#include "Krystal.Web/SVG/SVGRect.hpp"
#include "Krystal.Web/SVG/SVGTransformList.hpp"

namespace krys::web
{
  using SVGAnimatedBoolean = svg::AnimatedPrimitiveProperty<bool>;
  using SVGAnimatedInteger = svg::AnimatedPrimitiveProperty<int32>;
  using SVGAnimatedNumber = svg::AnimatedPrimitiveProperty<float>;
  using SVGAnimatedEnumeration = svg::AnimatedDecoratedProperty<svg::DecoratedEnumeration, uint32>;

  using SVGAnimatedAngle = svg::AnimatedValueProperty<SVGAngle>;
  using SVGAnimatedLength = svg::AnimatedValueProperty<SVGLength>;
  using SVGAnimatedRect = svg::AnimatedValueProperty<SVGRect>;
  using SVGAnimatedPreserveAspectRatio = svg::AnimatedValueProperty<SVGPreserveAspectRatio>;

  using SVGAnimatedLengthList = svg::AnimatedPropertyList<SVGLengthList>;
  using SVGAnimatedNumberList = svg::AnimatedPropertyList<SVGNumberList>;
  using SVGAnimatedPointList = svg::AnimatedPropertyList<SVGPointList>;
  using SVGAnimatedTransformList = svg::AnimatedPropertyList<SVGTransformList>;
}

namespace krys::web::svg
{
  // Instantiated once in SVGAnimatedPropertyImpl.cpp: their virtual members are then compiled the same way by
  // every compiler (whether an implicit instantiation includes unused virtuals is unspecified), and once
  // rather than in every file that uses them.
  extern template class svg::SharedPrimitiveProperty<bool>;
  extern template class svg::SharedPrimitiveProperty<int32>;
  extern template class svg::SharedPrimitiveProperty<float>;
  extern template class svg::AnimatedPrimitiveProperty<bool>;
  extern template class svg::AnimatedPrimitiveProperty<int32>;
  extern template class svg::AnimatedPrimitiveProperty<float>;
  extern template class svg::AnimatedValueProperty<SVGAngle>;
  extern template class svg::AnimatedValueProperty<SVGLength>;
  extern template class svg::AnimatedValueProperty<SVGRect>;
  extern template class svg::AnimatedValueProperty<SVGPreserveAspectRatio>;
  extern template class svg::AnimatedPropertyList<SVGLengthList>;
  extern template class svg::AnimatedPropertyList<SVGNumberList>;
  extern template class svg::AnimatedPropertyList<SVGPointList>;
  extern template class svg::AnimatedPropertyList<SVGTransformList>;
  extern template class svg::AnimatedPropertyList<svg::PathDataProperty>;
}

namespace krys::web::svg
{
  /// @brief A `<path>` element's `d` attribute, which SMIL animation can change.
  class AnimatedPathData : public svg::AnimatedPropertyList<PathDataProperty>
  {
    using Base = svg::AnimatedPropertyList<PathDataProperty>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedPathData> Create(SVGElement *contextElement) noexcept
    {
      return AdoptRef(*new AnimatedPathData(contextElement));
    }

    /// @brief The animated path data while it's animated, otherwise the attribute's.
    KRYS_NODISCARD const PathData &CurrentValue() const noexcept
    {
      return IsAnimating() ? AnimVal()->Value() : BaseVal()->Value();
    }
  };
}

namespace krys::web::svg
{
  class AnimatedOrientType : public SVGAnimatedEnumeration
  {
  public:
    // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved): the base moves it.
    using SVGAnimatedEnumeration::SVGAnimatedEnumeration;

    KRYS_NODISCARD static Ref<AnimatedOrientType> Create(SVGElement *contextElement,
                                                         SVGMarkerOrientType baseValue) noexcept
    {
      return SVGAnimatedEnumeration::Create<SVGMarkerOrientType, AnimatedOrientType>(contextElement,
                                                                                     baseValue);
    }
  };
}
