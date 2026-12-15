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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/BlurFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/BrightnessFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/ContrastFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/DropShadowFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/FilterReference.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/GrayscaleFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/HueRotateFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/InvertFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/OpacityFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/SaturateFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/SepiaFunction.hpp"
#include "Krystal.Web/CSS/Values/Generic/Indirect.hpp"
#include "Krystal.Web/CSS/Values/Generic/ListOrNone.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief A filter function, or a reference to a filter element, which is held on the heap: its URL
  /// would make every item several times bigger, and is rare.
  // <filter-function> | <url>
  /// @grammar <filter-function> = <blur()> | <brightness()> | <contrast()> | <drop-shadow()> | <grayscale()> | <hue-rotate()> | <invert()> | <opacity()> | <saturate()> | <sepia()>
  /// @see https://drafts.csswg.org/filter-effects-1/#typedef-filter-function
  struct FilterData : OneOf<BlurFunction, BrightnessFunction, ContrastFunction, DropShadowFunction,
                            GrayscaleFunction, HueRotateFunction, InvertFunction, OpacityFunction,
                            SaturateFunction, SepiaFunction, Indirect<FilterReference>>
  {
    using OneOf::OneOf;
  };

  /// @grammar <filter-value-list> = [ <filter-function> | <url> ]+
  /// @see https://drafts.csswg.org/filter-effects-1/#typedef-filter-value-list
  using FilterValueList = SpaceSeparated<SmallList<FilterData, 0>>;

  /// @grammar <'filter'> = none | <filter-value-list>
  /// @see https://drafts.csswg.org/filter-effects-1/#propdef-filter
  struct Filter : ListOrNone<FilterValueList>
  {
    using ListOrNone<FilterValueList>::ListOrNone;
  };
}

namespace krys::web::css::traits
{
  /// @brief With hue-rotate()'s unitless zero.
  template <>
  struct Parse<specified::Filter>
  {
    KRYS_NODISCARD Maybe<specified::Filter> operator()(TokenRange &, PropertyParserState &,
                                                       const NumberParsingOptions &) noexcept;
  };
}
