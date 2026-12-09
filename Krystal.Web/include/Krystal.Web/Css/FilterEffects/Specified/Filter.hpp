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
#include "Krystal.Web/Css/FilterEffects/Specified/BlurFunction.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/BrightnessFunction.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/ContrastFunction.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/DropShadowFunction.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/FilterReference.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/GrayscaleFunction.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/HueRotateFunction.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/InvertFunction.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/OpacityFunction.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/SaturateFunction.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/SepiaFunction.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrNone.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // Any <filter-function> or a reference to filter via <url>.
  // https://drafts.csswg.org/filter-effects-1/#typedef-filter-function
  using FilterValueKind = Variant<BlurFunction, BrightnessFunction, ContrastFunction, DropShadowFunction,
                                  GrayscaleFunction, HueRotateFunction, InvertFunction, OpacityFunction,
                                  SaturateFunction, SepiaFunction, FilterReference>;

  struct FilterData
  {
    FilterValueKind Value;

    template <typename T>
    requires std::constructible_from<FilterValueKind, T>
    FilterData(T &&value) noexcept : Value(std::forward<T>(value))
    {
    }

    KRYS_FORWARD_VARIANT_FUNCTIONS(FilterData, Value)

    KRYS_NODISCARD bool operator==(const FilterData &) const noexcept = default;
  };

  // <filter-value-list> = [ <filter-function> | <url> ]+
  // https://drafts.csswg.org/filter-effects-1/#typedef-filter-value-list
  using FilterValueList = SpaceSeparated<SmallList<FilterData, 0>>;

  // <'filter'> = none | <filter-value-list>
  // https://drafts.csswg.org/filter-effects-1/#propdef-filter
  struct Filter : ListOrNone<FilterValueList>
  {
    using ListOrNone<FilterValueList>::ListOrNone;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FilterData>
  {
    KRYS_NODISCARD Maybe<specified::FilterData> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::Filter>
  {
    KRYS_NODISCARD Maybe<specified::Filter> operator()(TokenRange &, PropertyParserState &,
                                                       const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::FilterData)

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::Filter)
