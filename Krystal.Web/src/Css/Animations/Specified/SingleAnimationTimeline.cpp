/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Animations/Specified/SingleAnimationTimeline.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleViewTimelineInset.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::ScrollFunctionParameters>
    Parse<specified::ScrollFunctionParameters>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                           const NumberParsingOptions &options) noexcept
  {
    using Parameters = specified::ScrollFunctionParameters;
    auto value =
      specified::detail::ParseAnyOf<Parameters, SpecializationBase<Parameters, specified::AnyOf>> {}(
        tokens, state, options);
    if (!value)
    {
      return null;
    }

    // The default scroller (`nearest`) and axis (`block`) are left out.
    auto scroller = value->Get<specified::Scroller>();
    auto axis = value->Get<specified::ScrollTimelineAxis>();
    if (scroller && HoldsAlternative<keywords::Nearest>(*scroller))
    {
      scroller = null;
    }
    if (axis && HoldsAlternative<keywords::Block>(*axis))
    {
      axis = null;
    }
    return Parameters {krys::move(scroller), krys::move(axis)};
  }

  Maybe<specified::ViewFunctionParameters>
    Parse<specified::ViewFunctionParameters>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                         const NumberParsingOptions &options) noexcept
  {
    using Parameters = specified::ViewFunctionParameters;
    auto value =
      specified::detail::ParseAnyOf<Parameters, SpecializationBase<Parameters, specified::AnyOf>> {}(
        tokens, state, options);
    if (!value)
    {
      return null;
    }

    // The default axis (`block`) and insets (`auto`) are left out.
    auto axis = value->Get<specified::ScrollTimelineAxis>();
    auto insets = value->Get<specified::SingleViewTimelineInset>();
    if (axis && HoldsAlternative<keywords::Block>(*axis))
    {
      axis = null;
    }
    if (insets && !insets->End() && HoldsAlternative<keywords::Auto>(insets->Start()))
    {
      insets = null;
    }
    return Parameters {krys::move(axis), krys::move(insets)};
  }
}
