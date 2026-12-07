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

#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::style
{
  template <css::computed::Numeric StyleType>
  struct Serialiser<StyleType>
  {
    void operator()(StringBuilder &builder, const css::SerialisationContext &context,
                    const RenderStyle &style, const StyleType &value) noexcept
    {
      // FIXME: Do this more efficiently without creating and destroying a css::Numeric object.
      css::Serialise(builder, context, ConvertToCSS(value, style));
    }
  };

  template <css::computed::DimensionPercentageNumeric StyleType>
  struct Serialiser<StyleType>
  {
    void operator()(StringBuilder &builder, const css::SerialisationContext &context,
                    const RenderStyle &style, const StyleType &value) noexcept
    {
      // FIXME: Do this more efficiently without creating and destroying a css::Numeric object.
      css::Serialise(builder, context, ConvertToCSS(value, style));
    }
  };

  template <css::computed::Calc StyleType>
  struct Serialiser<StyleType>
  {
    void operator()(StringBuilder &builder, const css::SerialisationContext &context,
                    const RenderStyle &style, const StyleType &value) noexcept
    {
      // FIXME: Do this more efficiently without creating and destroying a css::UnevaluatedCalc object.
      css::Serialise(builder, context, ConvertToCSS(value, style));
    }
  };

  template <auto nR, auto pR, typename V>
  struct Serialiser<css::computed::NumberOrPercentage<nR, pR, V>>
  {
    using StyleType = css::computed::NumberOrPercentage<nR, pR, V>;

    void operator()(StringBuilder &builder, const css::SerialisationContext &context,
                    const RenderStyle &style, const StyleType &value) noexcept
    {
      // FIXME: Do this more efficiently without creating and destroying a css::UnevaluatedCalc object.
      css::Serialise(builder, context, ConvertToCSS(value, style));
    }
  };

  template <auto nR, auto pR, typename V>
  struct Serialiser<css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V>>
  {
    using StyleType = css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V>;

    void operator()(StringBuilder &builder, const css::SerialisationContext &context,
                    const RenderStyle &style, const StyleType &value) noexcept
    {
      // FIXME: Do this more efficiently without creating and destroying a css::UnevaluatedCalc object.
      css::Serialise(builder, context, ConvertToCSS(value, style));
    }
  };
}
