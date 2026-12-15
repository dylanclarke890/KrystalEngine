/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Backgrounds/Specified/Types/BackgroundPosition.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Internals/PositionComponents.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  namespace
  {
    KRYS_NODISCARD TwoComponentPositionHorizontal
      ToTwoComponent(const ThreeComponentPositionHorizontal &component) noexcept
    {
      return krys::SwitchOn(component, [](auto keyword) { return TwoComponentPositionHorizontal {keyword}; });
    }

    KRYS_NODISCARD TwoComponentPositionVertical
      ToTwoComponent(const ThreeComponentPositionVertical &component) noexcept
    {
      return krys::SwitchOn(component, [](auto keyword) { return TwoComponentPositionVertical {keyword}; });
    }

    // <position-three>
    KRYS_NODISCARD Maybe<PositionThree>
      PositionThreeFrom(const detail::PositionComponents &components) noexcept
    {
      using detail::ComponentAs;
      using detail::OffsetFromEdge;
      using detail::PositionComponent;

      // The edge with an offset is either the first two components or the last two.
      auto fromParts = [](const PositionComponent &edge, const PositionComponent &offset,
                          const PositionComponent &other) -> Maybe<PositionThree>
      {
        if (auto horizontal = OffsetFromEdge<FourComponentPositionHorizontal>(edge, offset))
        {
          if (auto vertical = ComponentAs<ThreeComponentPositionVertical>(other))
          {
            return PositionThree::HorizontalOffset {*horizontal, *vertical};
          }
        }
        if (auto vertical = OffsetFromEdge<FourComponentPositionVertical>(edge, offset))
        {
          if (auto horizontal = ComponentAs<ThreeComponentPositionHorizontal>(other))
          {
            return PositionThree::VerticalOffset {*horizontal, *vertical};
          }
        }
        return null;
      };
      auto position = fromParts(components[0], components[1], components[2]);
      return position ? position : fromParts(components[1], components[2], components[0]);
    }
  }

  krys::Pair<PositionX, PositionY> Split(const BackgroundPosition &position) noexcept
  {
    // The halves don't take the three-component forms, so the half without an offset becomes its
    // two-component form.
    using Halves = krys::Pair<PositionX, PositionY>;
    return krys::SwitchOn(
      position, [](const Position &position) { return Split(position); },
      [](const PositionThree &position)
      {
        return krys::SwitchOn(
          position,
          [](const PositionThree::HorizontalOffset &components) -> Halves
          {
            return {PositionX {GetPart<0>(components)}, PositionY {ToTwoComponent(GetPart<1>(components))}};
          },
          [](const PositionThree::VerticalOffset &components) -> Halves
          {
            return {PositionX {ToTwoComponent(GetPart<0>(components))}, PositionY {GetPart<1>(components)}};
          });
      });
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::BackgroundPosition>
    Parse<specified::BackgroundPosition>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                     const NumberParsingOptions &) noexcept
  {
    using specified::BackgroundPosition;

    auto rangeCopy = tokens;
    auto components = specified::detail::ConsumePositionComponents(rangeCopy, state, 4uz);
    Maybe<BackgroundPosition> position;
    if (components.size() == 3uz)
    {
      if (auto three = specified::PositionThreeFrom(components))
      {
        position = BackgroundPosition {krys::move(*three)};
      }
    }
    else if (auto other = specified::detail::PositionFrom(components))
    {
      position = BackgroundPosition {krys::move(*other)};
    }

    if (position)
    {
      tokens = rangeCopy;
    }
    return position;
  }
}
