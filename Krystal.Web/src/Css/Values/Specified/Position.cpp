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

#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Internals/PositionComponents.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  bool IsCenterPosition(const Position &position) noexcept
  {
    auto isCenter = [](const auto &component)
    {
      return krys::SwitchOn(
        component, [](auto) { return false; }, [](keywords::Center) { return true; },
        [](const LengthPercentage<> &value)
        {
          return krys::SwitchOn(
            value, [](const LengthPercentage<>::Literal &literal) { return literal == 50_css_percentage; },
            [](const LengthPercentage<>::Calc &) { return false; });
        });
    };

    return krys::SwitchOn(
      position, [&](const PositionTwo &components)
      { return isCenter(get<0>(components)) && isCenter(get<1>(components)); },
      [&](const PositionFour &) { return false; });
  }

  krys::Pair<PositionX, PositionY> Split(const Position &position) noexcept
  {
    return krys::SwitchOn(position, [](const auto &components) -> krys::Pair<PositionX, PositionY>
                          { return {PositionX {get<0>(components)}, PositionY {get<1>(components)}}; });
  }
}

namespace krys::web::css::specified::detail
{
  namespace
  {
    // <position-one>
    KRYS_NODISCARD Maybe<Position> FromOne(const PositionComponent &component) noexcept
    {
      if (auto horizontal = ComponentAs<TwoComponentPositionHorizontal>(component))
      {
        return PositionTwo {*horizontal, TwoComponentPositionVertical {keywords::Center {}}};
      }
      return PositionTwo {TwoComponentPositionHorizontal {keywords::Center {}},
                          *ComponentAs<TwoComponentPositionVertical>(component)};
    }

    // <position-two>
    KRYS_NODISCARD Maybe<Position> FromTwo(const PositionComponent &first,
                                           const PositionComponent &second) noexcept
    {
      auto horizontal = ComponentAs<TwoComponentPositionHorizontal>(first);
      auto vertical = ComponentAs<TwoComponentPositionVertical>(second);
      if (!horizontal || !vertical)
      {
        // The vertical component can be first, but only if they're both keywords.
        if (krys::HoldsAlternative<LengthPercentage<>>(first)
            || krys::HoldsAlternative<LengthPercentage<>>(second))
        {
          return null;
        }
        horizontal = ComponentAs<TwoComponentPositionHorizontal>(second);
        vertical = ComponentAs<TwoComponentPositionVertical>(first);
      }
      if (!horizontal || !vertical)
      {
        return null;
      }
      return PositionTwo {*horizontal, *vertical};
    }

    // <position-four>
    KRYS_NODISCARD Maybe<Position> FromFour(const PositionComponent &first, const PositionComponent &second,
                                            const PositionComponent &third,
                                            const PositionComponent &fourth) noexcept
    {
      auto horizontal = OffsetFromEdge<FourComponentPositionHorizontal>(first, second);
      auto vertical = OffsetFromEdge<FourComponentPositionVertical>(third, fourth);
      if (!horizontal || !vertical)
      {
        horizontal = OffsetFromEdge<FourComponentPositionHorizontal>(third, fourth);
        vertical = OffsetFromEdge<FourComponentPositionVertical>(first, second);
      }
      if (!horizontal || !vertical)
      {
        return null;
      }
      return PositionFour {*horizontal, *vertical};
    }
  }

  PositionComponents ConsumePositionComponents(TokenRange &tokens, PropertyParserState &state,
                                               size_t maximum) noexcept
  {
    PositionComponents components;
    while (components.size() < maximum)
    {
      auto component = Parse<PositionComponent>(tokens, state);
      if (!component)
      {
        break;
      }
      components.push_back(krys::move(*component));
    }
    return components;
  }

  Maybe<Position> PositionFrom(const PositionComponents &components) noexcept
  {
    switch (components.size())
    {
      case 1uz: return FromOne(components[0]);
      case 2uz: return FromTwo(components[0], components[1]);
      case 4uz: return FromFour(components[0], components[1], components[2], components[3]);
      default:  return null;
    }
  }
}

namespace krys::web::css::parse_property
{
  namespace
  {
    /// @brief One half of a position: a @p TTwoComponent, or if it's an edge with an offset, a
    /// @p TFourComponent.
    template <typename T, typename TTwoComponent, typename TFourComponent>
    KRYS_NODISCARD Maybe<T> ConsumeAxis(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      auto position = Parse<TTwoComponent>(tokens, state);
      if (!position)
      {
        return null;
      }
      if (auto edge = specified::detail::ComponentAs<typename TFourComponent::Edge>(*position))
      {
        if (auto offset = Parse<specified::LengthPercentage<>>(tokens, state))
        {
          return T {TFourComponent {*edge, krys::move(*offset)}};
        }
      }
      return T {*position};
    }

    /// @brief A `<position>` of up to @p maximum components.
    KRYS_NODISCARD Maybe<specified::Position> ConsumePosition(TokenRange &tokens, PropertyParserState &state,
                                                              size_t maximum) noexcept
    {
      auto rangeCopy = tokens;
      auto position = specified::detail::PositionFrom(
        specified::detail::ConsumePositionComponents(rangeCopy, state, maximum));
      if (position)
      {
        tokens = rangeCopy;
      }
      return position;
    }
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::Position> Parse<specified::Position>::operator()(TokenRange &tokens,
                                                                    PropertyParserState &state,
                                                                    const NumberParsingOptions &) noexcept
  {
    return parse_property::ConsumePosition(tokens, state, 4uz);
  }

  Maybe<specified::PositionTwo>
    Parse<specified::PositionTwo>::operator()(TokenRange &tokens, PropertyParserState &state,
                                              const NumberParsingOptions &) noexcept
  {
    auto position = parse_property::ConsumePosition(tokens, state, 2uz);
    return position ? Maybe<specified::PositionTwo> {std::get<specified::PositionTwo>(krys::move(*position))}
                    : null;
  }

  Maybe<specified::PositionX> Parse<specified::PositionX>::operator()(TokenRange &tokens,
                                                                      PropertyParserState &state,
                                                                      const NumberParsingOptions &) noexcept
  {
    return parse_property::ConsumeAxis<specified::PositionX, specified::TwoComponentPositionHorizontal,
                                       specified::FourComponentPositionHorizontal>(tokens, state);
  }

  Maybe<specified::PositionY> Parse<specified::PositionY>::operator()(TokenRange &tokens,
                                                                      PropertyParserState &state,
                                                                      const NumberParsingOptions &) noexcept
  {
    return parse_property::ConsumeAxis<specified::PositionY, specified::TwoComponentPositionVertical,
                                       specified::FourComponentPositionVertical>(tokens, state);
  }
}
