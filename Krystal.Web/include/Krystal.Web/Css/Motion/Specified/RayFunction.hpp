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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Motion/Generic/RaySize.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AllOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  using RaySize = css::RaySize;

  /// @brief `at <position>`: where a ray starts.
  struct RayPosition : Sequence<keywords::At, specified::Position>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const specified::Position &Position() const noexcept
    {
      return Get<1>();
    }
  };

  /// @brief `<angle> && <ray-size>? && contain? && [at <position>]?`, without the default size
  /// (`closest-side`).
  struct RayParameters : AllOf<Angle<>, Maybe<RaySize>, Maybe<keywords::Contain>, Maybe<RayPosition>>
  {
    using AllOf::AllOf;

    KRYS_NODISCARD const specified::Angle<> &Angle() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<RaySize> &Size() const noexcept
    {
      return Get<1>();
    }

    KRYS_NODISCARD const Maybe<keywords::Contain> &Contain() const noexcept
    {
      return Get<2>();
    }

    KRYS_NODISCARD const Maybe<RayPosition> &Position() const noexcept
    {
      return Get<3>();
    }
  };

  // ray() = ray( <angle> && <ray-size>? && contain? && [at <position>]? )
  // https://drafts.csswg.org/motion-1/#ray-function
  struct RayFunction : Function<keywords::Ray, RayParameters>
  {
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::RayParameters>
  {
    KRYS_NODISCARD Maybe<specified::RayParameters> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };
}
