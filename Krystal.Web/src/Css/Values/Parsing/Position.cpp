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

#include "Krystal.Web/Css/Values/Parsing/Position.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include <tuple>

namespace krys::web::css::parse_property
{
  // MARK: <position>
  // https://drafts.csswg.org/css-values/#position

  // <position> = <position-one> | <position-two> | <position-four>

  // MARK: <bg-position>
  // https://drafts.csswg.org/css-backgrounds-3/#propdef-background-position

  // background-position has special parsing rules, allowing a 3-value syntax:
  //
  // <bg-position> = <position-one> | <position-two> | <bg-position-three> | <position-four>

  // Sub-productions

  // <position-one> = [ left | center | right | top | bottom | x-start | x-end | y-start | y-end |
  // <length-percentage> ]
  //
  // <position-two> = [
  //   [ left | center | right | x-start | x-end ] &&
  //   [ top | center | bottom | y-start | y-end ]
  // |
  //   [ left | center | right | x-start | x-end | <length-percentage> ]
  //   [ top | center | bottom | y-start | y-end | <length-percentage> ]
  // ]
  //
  // <bg-position-three> = [
  //   [ [        left |  right | x-start | x-end ] <length-percentage> ] &&
  //   [ center |  top | bottom | y-start | y-end ]
  // |
  //   [ center | left |  right | x-start | x-end ] &&
  //   [ [         top | bottom | y-start | y-end ] <length-percentage> ]
  // ]
  //
  // <position-four> = [
  //   [ [ left | right | x-start | x-end ] <length-percentage> ] &&
  //   [ [ top | bottom | y-start | y-end ] <length-percentage> ]
  // ]

  namespace
  {
    using css::specified::FourComponentPositionHorizontal;
    using css::specified::FourComponentPositionVertical;
    using css::specified::LengthPercentage;
    using css::specified::Position;
    using css::specified::ThreeComponentPositionHorizontal;
    using css::specified::ThreeComponentPositionVertical;
    using css::specified::TwoComponentPositionHorizontal;
    using css::specified::TwoComponentPositionVertical;

    using Component =
      Variant<keywords::Left, keywords::Right, keywords::XStart, keywords::XEnd, keywords::Top,
              keywords::Bottom, keywords::YStart, keywords::YEnd, keywords::Center, LengthPercentage<>>;

    /// @brief @p component as a @p T, which holds some of its alternatives, or null if it isn't one of them.
    template <typename T>
    KRYS_NODISCARD Maybe<T> ComponentAs(const auto &component) noexcept
    {
      return krys::SwitchOn(component,
                            [](const auto &value) -> Maybe<T>
                            {
                              if constexpr (requires { T {value}; })
                              {
                                return T {value};
                              }
                              else
                              {
                                return null;
                              }
                            });
    }

    /// @brief @p edge and @p offset as a @p T, such as `left 10px`, or null if they aren't one.
    template <typename T>
    KRYS_NODISCARD Maybe<T> OffsetFromEdge(const Component &edge, const Component &offset) noexcept
    {
      auto keyword = ComponentAs<std::tuple_element_t<0, decltype(T::Offset)>>(edge);
      const auto *length = std::get_if<LengthPercentage<>>(&offset);
      if (!keyword || !length)
      {
        return null;
      }
      return T {{*keyword, *length}};
    }

    // <position-one>
    KRYS_NODISCARD Maybe<Position> PositionFrom(const Component &component) noexcept
    {
      if (auto horizontal = ComponentAs<TwoComponentPositionHorizontal>(component))
      {
        return css::specified::TwoComponentPositionHorizontalVertical {
          *horizontal, TwoComponentPositionVertical {keywords::Center {}}};
      }
      return css::specified::TwoComponentPositionHorizontalVertical {
        TwoComponentPositionHorizontal {keywords::Center {}},
        *ComponentAs<TwoComponentPositionVertical>(component)};
    }

    // <position-two>
    KRYS_NODISCARD Maybe<Position> PositionFrom(const Component &first, const Component &second) noexcept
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
      return css::specified::TwoComponentPositionHorizontalVertical {*horizontal, *vertical};
    }

    // <bg-position-three>
    KRYS_NODISCARD Maybe<Position> PositionFrom(const Component &first, const Component &second,
                                                const Component &third) noexcept
    {
      using LengthFirst = css::specified::ThreeComponentPositionHorizontalVerticalLengthFirst;
      using LengthSecond = css::specified::ThreeComponentPositionHorizontalVerticalLengthSecond;

      // The edge with an offset is either the first two components or the last two.
      auto fromParts = [](const Component &edge, const Component &offset,
                          const Component &other) -> Maybe<Position>
      {
        if (auto horizontal = OffsetFromEdge<FourComponentPositionHorizontal>(edge, offset))
        {
          if (auto vertical = ComponentAs<ThreeComponentPositionVertical>(other))
          {
            return LengthFirst {*horizontal, *vertical};
          }
        }
        if (auto vertical = OffsetFromEdge<FourComponentPositionVertical>(edge, offset))
        {
          if (auto horizontal = ComponentAs<ThreeComponentPositionHorizontal>(other))
          {
            return LengthSecond {*horizontal, *vertical};
          }
        }
        return null;
      };
      auto position = fromParts(first, second, third);
      return position ? position : fromParts(second, third, first);
    }

    // <position-four>
    KRYS_NODISCARD Maybe<Position> PositionFrom(const Component &first, const Component &second,
                                                const Component &third, const Component &fourth) noexcept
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
      return css::specified::FourComponentPositionHorizontalVertical {*horizontal, *vertical};
    }

    enum class AllowThreeComponents : bool
    {
      No,
      Yes,
    };

    KRYS_NODISCARD Maybe<Position> ConsumeComponents(TokenRange &tokens, PropertyParserState &state,
                                                     size_t maximum, AllowThreeComponents allowThree) noexcept
    {
      auto rangeCopy = tokens;
      SmallList<Component, 4uz> components;
      while (components.size() < maximum)
      {
        auto component = Parse<Component>(rangeCopy, state);
        if (!component)
        {
          break;
        }
        components.push_back(krys::move(*component));
      }

      Maybe<Position> position;
      switch (components.size())
      {
        case 1uz: position = PositionFrom(components[0]); break;
        case 2uz: position = PositionFrom(components[0], components[1]); break;
        case 3uz:
          if (allowThree == AllowThreeComponents::Yes)
          {
            position = PositionFrom(components[0], components[1], components[2]);
          }
          break;
        case 4uz: position = PositionFrom(components[0], components[1], components[2], components[3]); break;
        default:  break;
      }
      if (position)
      {
        tokens = rangeCopy;
      }
      return position;
    }

    /// @brief One half of a position: a @p TTwoComponent, or if it's an edge with an offset, a
    /// @p TFourComponent.
    template <typename T, typename TTwoComponent, typename TFourComponent>
    KRYS_NODISCARD Maybe<T> ConsumeAxis(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      auto position = Parse<decltype(TTwoComponent::Offset)>(tokens, state);
      if (!position)
      {
        return null;
      }
      if (auto edge = ComponentAs<std::tuple_element_t<0, decltype(TFourComponent::Offset)>>(*position))
      {
        if (auto offset = Parse<LengthPercentage<>>(tokens, state))
        {
          return T {TFourComponent {{*edge, krys::move(*offset)}}};
        }
      }
      return T {TTwoComponent {krys::move(*position)}};
    }
  }

  Maybe<css::specified::Position> ConsumePosition(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeComponents(tokens, state, 4uz, AllowThreeComponents::No);
  }

  Maybe<css::specified::Position> ConsumeBackgroundPosition(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    return ConsumeComponents(tokens, state, 4uz, AllowThreeComponents::Yes);
  }

  Maybe<css::specified::Position> ConsumeOneOrTwoComponentPosition(TokenRange &tokens,
                                                                   PropertyParserState &state) noexcept
  {
    return ConsumeComponents(tokens, state, 2uz, AllowThreeComponents::No);
  }

  Maybe<css::specified::PositionX> ConsumePositionX(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeAxis<css::specified::PositionX, TwoComponentPositionHorizontal,
                       FourComponentPositionHorizontal>(tokens, state);
  }

  Maybe<css::specified::PositionY> ConsumePositionY(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeAxis<css::specified::PositionY, TwoComponentPositionVertical,
                       FourComponentPositionVertical>(tokens, state);
  }

  Maybe<css::specified::TwoComponentPositionHorizontal>
    ConsumeTwoComponentPositionHorizontal(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto offset = Parse<decltype(TwoComponentPositionHorizontal::Offset)>(tokens, state);
    return offset ? Maybe<TwoComponentPositionHorizontal> {{krys::move(*offset)}} : null;
  }

  Maybe<css::specified::TwoComponentPositionVertical>
    ConsumeTwoComponentPositionVertical(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto offset = Parse<decltype(TwoComponentPositionVertical::Offset)>(tokens, state);
    return offset ? Maybe<TwoComponentPositionVertical> {{krys::move(*offset)}} : null;
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::Position> Parse<specified::Position>::operator()(TokenRange &tokens,
                                                                    PropertyParserState &state,
                                                                    const NumberParsingOptions &) noexcept
  {
    return parse_property::ConsumePosition(tokens, state);
  }

  Maybe<specified::PositionX> Parse<specified::PositionX>::operator()(TokenRange &tokens,
                                                                      PropertyParserState &state,
                                                                      const NumberParsingOptions &) noexcept
  {
    return parse_property::ConsumePositionX(tokens, state);
  }

  Maybe<specified::PositionY> Parse<specified::PositionY>::operator()(TokenRange &tokens,
                                                                      PropertyParserState &state,
                                                                      const NumberParsingOptions &) noexcept
  {
    return parse_property::ConsumePositionY(tokens, state);
  }
}
