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

#include "Krystal.Web/Css/Modules/Values/Parsing/Position.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"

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

  // MARK: Unresolved Position

  using PositionUnresolvedComponent = Variant<
    // Horizontal
    keywords::Left, keywords::Right, keywords::XStart, keywords::XEnd,

    // Vertical
    keywords::Top, keywords::Bottom, keywords::YStart, keywords::YEnd,

    // Any Axis
    keywords::Center, css::specified::LengthPercentage<>>;

  // MARK: Predicate matching concepts

  template <typename T>
  concept IsHorizontalOnlyComponent = SameType<T, keywords::Left> || SameType<T, keywords::Right>
                                      || SameType<T, keywords::XStart> || SameType<T, keywords::XEnd>;

  template <typename T>
  concept IsHorizontalSecondComponent = IsHorizontalOnlyComponent<T> || SameType<T, keywords::Center>;

  template <typename T>
  concept IsVerticalOnlyComponent = SameType<T, keywords::Top> || SameType<T, keywords::Bottom>
                                    || SameType<T, keywords::YStart> || SameType<T, keywords::YEnd>;

  template <typename T>
  concept IsVerticalSecondComponent = IsVerticalOnlyComponent<T> || SameType<T, keywords::Center>
                                      || SameType<T, css::specified::LengthPercentage<>>;

  KRYS_NODISCARD static Maybe<PositionUnresolvedComponent>
    ConsumePositionUnresolvedComponent(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (tokens.Peek().Type() == TokenType::Ident)
    {
      switch (tokens.Peek().ValueId())
      {
        case ValueId::Left:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return PositionUnresolvedComponent {keywords::Left {}};
        }
        case ValueId::Right:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return PositionUnresolvedComponent {keywords::Right {}};
        }
        case ValueId::XStart:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return PositionUnresolvedComponent {keywords::XStart {}};
        }
        case ValueId::XEnd:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return PositionUnresolvedComponent {keywords::XEnd {}};
        }
        case ValueId::Bottom:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return PositionUnresolvedComponent {keywords::Bottom {}};
        }
        case ValueId::Top:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return PositionUnresolvedComponent {keywords::Top {}};
        }
        case ValueId::YStart:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return PositionUnresolvedComponent {keywords::YStart {}};
        }
        case ValueId::YEnd:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return PositionUnresolvedComponent {keywords::YEnd {}};
        }
        case ValueId::Center:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return PositionUnresolvedComponent {keywords::Center {}};
        }
        default:
        {
          return {};
        }
      }
    }

    if (auto lengthPercentage = MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
    {
      return PositionUnresolvedComponent {krys::move(*lengthPercentage)};
    }
    return {};
  }

  // The visitors' components are rvalues; by value would be ambiguous with each catch-all `auto &&`.
  // NOLINTBEGIN(cppcoreguidelines-missing-std-forward,cppcoreguidelines-rvalue-reference-param-not-moved)
  KRYS_NODISCARD static Maybe<css::specified::Position>
    PositionUnresolvedFromOneComponent(PositionUnresolvedComponent &&component) noexcept
  {
    // <position-one> = [ left | center | right | top | bottom | x-start | x-end | y-start | y-end |
    // <length-percentage> ]

    return krys::SwitchOn(
      krys::move(component),
      []<IsHorizontalOnlyComponent C>(C &&component) -> Maybe<css::specified::Position>
      {
        return css::specified::TwoComponentPositionHorizontalVertical {{krys::move(component)},
                                                                       {keywords::Center {}}};
      },
      []<IsVerticalOnlyComponent C>(C &&component) -> Maybe<css::specified::Position>
      {
        return css::specified::TwoComponentPositionHorizontalVertical {{keywords::Center {}},
                                                                       {krys::move(component)}};
      },
      [](keywords::Center &&) -> Maybe<css::specified::Position>
      {
        return css::specified::TwoComponentPositionHorizontalVertical {{keywords::Center {}},
                                                                       {keywords::Center {}}};
      },
      [](css::specified::LengthPercentage<> &&component) -> Maybe<css::specified::Position>
      {
        return css::specified::TwoComponentPositionHorizontalVertical {{krys::move(component)},
                                                                       {keywords::Center {}}};
      });
  }

  KRYS_NODISCARD static Maybe<css::specified::Position>
    PositionUnresolvedFromTwoComponents(PositionUnresolvedComponent component1,
                                        PositionUnresolvedComponent component2) noexcept
  {
    // <position-two> = [
    //   [ left | center | right | x-start | x-end ] &&
    //   [ top | center | bottom | y-start | y-end ]
    // |
    //   [ left | center | right | x-start | x-end | <length-percentage> ]
    //   [ top | center | bottom | y-start | y-end | <length-percentage> ]
    // ]

    return krys::SwitchOn(
      krys::move(component1),
      [&]<IsHorizontalOnlyComponent C1>(C1 &&component1) -> Maybe<css::specified::Position>
      {
        // `component2` must be in the set [ top | center | bottom | y-start | y-end | <length-percentage> ]
        return krys::SwitchOn(
          krys::move(component2),
          [&]<IsVerticalSecondComponent C2>(C2 &&component2) -> Maybe<css::specified::Position>
          {
            return css::specified::TwoComponentPositionHorizontalVertical {{krys::move(component1)},
                                                                           {krys::move(component2)}};
          },
          [](auto &&) -> Maybe<css::specified::Position> { return {}; });
      },
      [&]<IsVerticalOnlyComponent C1>(C1 &&component1) -> Maybe<css::specified::Position>
      {
        // `component2` must be in the set [ left | center | right | x-start | x-end ] (NOTE:
        // <length-percentage> is NOT allowed).
        return krys::SwitchOn(
          krys::move(component2),
          [&]<IsHorizontalSecondComponent C2>(C2 &&component2) -> Maybe<css::specified::Position>
          {
            return css::specified::TwoComponentPositionHorizontalVertical {{krys::move(component2)},
                                                                           {krys::move(component1)}};
          },
          [](auto &&) -> Maybe<css::specified::Position> { return {}; });
      },
      [&](keywords::Center &&component1) -> Maybe<css::specified::Position>
      {
        // `component2` can be anything.
        return krys::SwitchOn(
          krys::move(component2),
          [&]<IsHorizontalOnlyComponent C2>(C2 &&component2) -> Maybe<css::specified::Position>
          {
            return css::specified::TwoComponentPositionHorizontalVertical {{krys::move(component2)},
                                                                           {krys::move(component1)}};
          },
          [&]<IsVerticalOnlyComponent C2>(C2 &&component2) -> Maybe<css::specified::Position>
          {
            return css::specified::TwoComponentPositionHorizontalVertical {{krys::move(component1)},
                                                                           {krys::move(component2)}};
          },
          [&](keywords::Center &&component2) -> Maybe<css::specified::Position>
          {
            return css::specified::TwoComponentPositionHorizontalVertical {{krys::move(component1)},
                                                                           {krys::move(component2)}};
          },
          [&](css::specified::LengthPercentage<> &&component2) -> Maybe<css::specified::Position>
          {
            return css::specified::TwoComponentPositionHorizontalVertical {{krys::move(component1)},
                                                                           {krys::move(component2)}};
          });
      },
      [&](css::specified::LengthPercentage<> &&component1) -> Maybe<css::specified::Position>
      {
        // `component2` must be in the set [ top | center | bottom | y-start | y-end | <length-percentage> ]
        return krys::SwitchOn(
          krys::move(component2),
          [&]<IsVerticalSecondComponent C2>(C2 &&component2) -> Maybe<css::specified::Position>
          {
            return css::specified::TwoComponentPositionHorizontalVertical {{krys::move(component1)},
                                                                           {krys::move(component2)}};
          },
          [](auto &&) -> Maybe<css::specified::Position> { return {}; });
      });
  }

  KRYS_NODISCARD static Maybe<css::specified::Position>
    PositionUnresolvedFromThreeComponents(PositionUnresolvedComponent component1,
                                          PositionUnresolvedComponent component2,
                                          PositionUnresolvedComponent component3) noexcept
  {
    // Special case only for <bg-position> productions.

    // <bg-position-three> = [
    //   [ [        left |  right | x-start | x-end ] <length-percentage> ] &&
    //   [ center |  top | bottom | y-start | y-end ]
    // |
    //   [ center | left |  right | x-start | x-end ] &&
    //   [ [         top | bottom | y-start | y-end ] <length-percentage> ]
    // ]

    return krys::SwitchOn(
      krys::move(component1),
      [&]<IsHorizontalOnlyComponent C1>(C1 &&component1) -> Maybe<css::specified::Position>
      {
        // `component2` must be in the set [ top | bottom | y-start | y-end | <length-percentage> ]
        return krys::SwitchOn(
          krys::move(component2),
          [&]<IsVerticalOnlyComponent C2>(C2 &&component2) -> Maybe<css::specified::Position>
          {
            // `component3` must be <length-percentage>
            if (!std::holds_alternative<css::specified::LengthPercentage<>>(component3))
            {
              return {};
            }
            return css::specified::ThreeComponentPositionHorizontalVerticalLengthSecond {
              {{krys::move(component1)}},
              {{krys::move(component2), std::get<css::specified::LengthPercentage<>>(component3)}},
            };
          },
          [&](css::specified::LengthPercentage<> &&component2) -> Maybe<css::specified::Position>
          {
            // `component3` must be in the set [ center | top | bottom | y-start | y-end ]
            return krys::SwitchOn(
              krys::move(component3),
              [&]<IsVerticalOnlyComponent C3>(C3 &&component3) -> Maybe<css::specified::Position>
              {
                return css::specified::ThreeComponentPositionHorizontalVerticalLengthFirst {
                  {{krys::move(component1), krys::move(component2)}},
                  {{krys::move(component3)}},
                };
              },
              [&](keywords::Center &&component3) -> Maybe<css::specified::Position>
              {
                return css::specified::ThreeComponentPositionHorizontalVerticalLengthFirst {
                  {{krys::move(component1), krys::move(component2)}},
                  {{krys::move(component3)}},
                };
              },
              [](auto &&) -> Maybe<css::specified::Position> { return {}; });
          },
          [](auto &&) -> Maybe<css::specified::Position> { return {}; });
      },
      [&]<IsVerticalOnlyComponent C1>(C1 &&component1) -> Maybe<css::specified::Position>
      {
        // `component2` must be in the set [ left | right | x-start | x-end | <length-percentage> ]
        return krys::SwitchOn(
          krys::move(component2),
          [&]<IsHorizontalOnlyComponent C2>(C2 &&component2) -> Maybe<css::specified::Position>
          {
            // `component3` must be <length-percentage>
            if (!std::holds_alternative<css::specified::LengthPercentage<>>(component3))
            {
              return {};
            }
            return css::specified::ThreeComponentPositionHorizontalVerticalLengthFirst {
              {{krys::move(component2), std::get<css::specified::LengthPercentage<>>(component3)}},
              {{krys::move(component1)}},
            };
          },
          [&](css::specified::LengthPercentage<> &&component2) -> Maybe<css::specified::Position>
          {
            // `component3` must be in the set [ center | left | right | x-start | x-end ]
            return krys::SwitchOn(
              krys::move(component3),
              [&]<IsHorizontalOnlyComponent C3>(C3 &&component3) -> Maybe<css::specified::Position>
              {
                return css::specified::ThreeComponentPositionHorizontalVerticalLengthSecond {
                  {{krys::move(component3)}},
                  {{krys::move(component1), krys::move(component2)}},
                };
              },
              [&](keywords::Center &&component3) -> Maybe<css::specified::Position>
              {
                return css::specified::ThreeComponentPositionHorizontalVerticalLengthSecond {
                  {{krys::move(component3)}},
                  {{krys::move(component1), krys::move(component2)}},
                };
              },
              [](auto &&) -> Maybe<css::specified::Position> { return {}; });
          },
          [](auto &&) -> Maybe<css::specified::Position> { return {}; });
      },
      [&](keywords::Center &&component1) -> Maybe<css::specified::Position>
      {
        // `component3` must be <length-percentage>
        if (!std::holds_alternative<css::specified::LengthPercentage<>>(component3))
        {
          return {};
        }

        // `component2` must be in the set [ left | right | x-start | x-end | top | bottom | y-start | y-end ]
        return krys::SwitchOn(
          krys::move(component2),
          [&]<IsHorizontalOnlyComponent C2>(C2 &&component2) -> Maybe<css::specified::Position>
          {
            return css::specified::ThreeComponentPositionHorizontalVerticalLengthFirst {
              {{krys::move(component2), std::get<css::specified::LengthPercentage<>>(component3)}},
              {{krys::move(component1)}},
            };
          },
          [&]<IsVerticalOnlyComponent C2>(C2 &&component2) -> Maybe<css::specified::Position>
          {
            return css::specified::ThreeComponentPositionHorizontalVerticalLengthSecond {
              {{krys::move(component1)}},
              {{krys::move(component2), std::get<css::specified::LengthPercentage<>>(component3)}},
            };
          },
          [](auto &&) -> Maybe<css::specified::Position> { return {}; });
      },
      [&](css::specified::LengthPercentage<> &&) -> Maybe<css::specified::Position>
      {
        // `<length-percentage>` is invalid for the first component of three component position values.
        return {};
      });
  }

  KRYS_NODISCARD static Maybe<css::specified::Position> PositionUnresolvedFromFourComponents(
    PositionUnresolvedComponent component1, PositionUnresolvedComponent component2,
    PositionUnresolvedComponent component3, PositionUnresolvedComponent component4) noexcept
  {
    // <position-four> = [
    //   [ [ left | right | x-start | x-end ] <length-percentage> ] &&
    //   [ [ top | bottom | y-start | y-end ] <length-percentage> ]
    // ]

    // `component2` and `component4` must be <length-percentage>
    if (!std::holds_alternative<css::specified::LengthPercentage<>>(component2)
        || !std::holds_alternative<css::specified::LengthPercentage<>>(component4))
    {
      return {};
    }

    return krys::SwitchOn(
      krys::move(component1),
      [&]<IsHorizontalOnlyComponent C1>(C1 &&component1) -> Maybe<css::specified::Position>
      {
        // `component3` must be in the set [ top | bottom | y-start | y-end ]
        return krys::SwitchOn(
          krys::move(component3),
          [&]<IsVerticalOnlyComponent C3>(C3 &&component3) -> Maybe<css::specified::Position>
          {
            return css::specified::FourComponentPositionHorizontalVertical {
              {{krys::move(component1), std::get<css::specified::LengthPercentage<>>(component2)}},
              {{krys::move(component3), std::get<css::specified::LengthPercentage<>>(component4)}},
            };
          },
          [](auto &&) -> Maybe<css::specified::Position> { return {}; });
      },
      [&]<IsVerticalOnlyComponent C1>(C1 &&component1) -> Maybe<css::specified::Position>
      {
        // `component3` must be in the set [ left | right | x-start | x-end ]
        return krys::SwitchOn(
          krys::move(component3),
          [&]<IsHorizontalOnlyComponent C3>(C3 &&component3) -> Maybe<css::specified::Position>
          {
            return css::specified::FourComponentPositionHorizontalVertical {
              {{krys::move(component3), std::get<css::specified::LengthPercentage<>>(component4)}},
              {{krys::move(component1), std::get<css::specified::LengthPercentage<>>(component2)}},
            };
          },
          [](auto &&) -> Maybe<css::specified::Position> { return {}; });
      },
      [&](keywords::Center &&) -> Maybe<css::specified::Position>
      {
        // `center` is invalid for the first component of four component position values.
        return {};
      },
      [&](css::specified::LengthPercentage<> &&) -> Maybe<css::specified::Position>
      {
        // `<length-percentage>` is invalid for the first component of four component position values.
        return {};
      });
  }

  // NOLINTEND(cppcoreguidelines-missing-std-forward,cppcoreguidelines-rvalue-reference-param-not-moved)

  Maybe<css::specified::Position> ConsumePositionUnresolved(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    auto rangeCopy = tokens;

    auto component1 = ConsumePositionUnresolvedComponent(rangeCopy, state);
    if (!component1)
    {
      return {};
    }

    auto component2 = ConsumePositionUnresolvedComponent(rangeCopy, state);
    if (!component2)
    {
      auto position = PositionUnresolvedFromOneComponent(krys::move(*component1));
      if (!position)
      {
        return {};
      }

      tokens = rangeCopy;
      return position;
    }

    auto component3 = ConsumePositionUnresolvedComponent(rangeCopy, state);
    if (!component3)
    {
      auto position = PositionUnresolvedFromTwoComponents(krys::move(*component1), krys::move(*component2));
      if (!position)
      {
        return {};
      }

      tokens = rangeCopy;
      return position;
    }

    auto component4 = ConsumePositionUnresolvedComponent(rangeCopy, state);
    if (!component4)
    {
      return {};
    }

    auto position = PositionUnresolvedFromFourComponents(krys::move(*component1), krys::move(*component2),
                                                         krys::move(*component3), krys::move(*component4));
    if (!position)
    {
      return {};
    }

    tokens = rangeCopy;
    return position;
  }

  Maybe<css::specified::Position> ConsumeBackgroundPositionUnresolved(TokenRange &tokens,
                                                                      PropertyParserState &state) noexcept
  {
    auto rangeCopy = tokens;

    auto component1 = ConsumePositionUnresolvedComponent(rangeCopy, state);
    if (!component1)
    {
      return {};
    }

    auto component2 = ConsumePositionUnresolvedComponent(rangeCopy, state);
    if (!component2)
    {
      auto position = PositionUnresolvedFromOneComponent(krys::move(*component1));
      if (!position)
      {
        return {};
      }

      tokens = rangeCopy;
      return position;
    }

    auto component3 = ConsumePositionUnresolvedComponent(rangeCopy, state);
    if (!component3)
    {
      auto position = PositionUnresolvedFromTwoComponents(krys::move(*component1), krys::move(*component2));
      if (!position)
      {
        return {};
      }

      tokens = rangeCopy;
      return position;
    }

    auto component4 = ConsumePositionUnresolvedComponent(rangeCopy, state);
    if (!component4)
    {
      auto position = PositionUnresolvedFromThreeComponents(krys::move(*component1), krys::move(*component2),
                                                            krys::move(*component3));
      if (!position)
      {
        return {};
      }

      tokens = rangeCopy;
      return position;
    }

    auto position = PositionUnresolvedFromFourComponents(krys::move(*component1), krys::move(*component2),
                                                         krys::move(*component3), krys::move(*component4));
    if (!position)
    {
      return {};
    }

    tokens = rangeCopy;
    return position;
  }

  Maybe<css::specified::PositionX> ConsumePositionXUnresolved(TokenRange &tokens,
                                                              PropertyParserState &state) noexcept
  {
    if (tokens.Peek().Type() == TokenType::Ident)
    {
      switch (tokens.Peek().ValueId())
      {
        case ValueId::Left:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          if (auto lengthPercentage =
                MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
          {
            return css::specified::PositionX {css::specified::FourComponentPositionHorizontal {
              {keywords::Left {}, krys::move(*lengthPercentage)}}};
          }

          return css::specified::PositionX {
            css::specified::TwoComponentPositionHorizontal {keywords::Left {}}};
        }
        case ValueId::Right:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          if (auto lengthPercentage =
                MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
          {
            return css::specified::PositionX {css::specified::FourComponentPositionHorizontal {
              {keywords::Right {}, krys::move(*lengthPercentage)}}};
          }

          return css::specified::PositionX {
            css::specified::TwoComponentPositionHorizontal {keywords::Right {}}};
        }
        case ValueId::XStart:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          if (auto lengthPercentage =
                MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
          {
            return css::specified::PositionX {css::specified::FourComponentPositionHorizontal {
              {keywords::XStart {}, krys::move(*lengthPercentage)}}};
          }

          return css::specified::PositionX {
            css::specified::TwoComponentPositionHorizontal {keywords::XStart {}}};
        }
        case ValueId::XEnd:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          if (auto lengthPercentage =
                MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
          {
            return css::specified::PositionX {css::specified::FourComponentPositionHorizontal {
              {keywords::XEnd {}, krys::move(*lengthPercentage)}}};
          }

          return css::specified::PositionX {
            css::specified::TwoComponentPositionHorizontal {keywords::XEnd {}}};
        }
        case ValueId::Center:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return css::specified::PositionX {
            css::specified::TwoComponentPositionHorizontal {keywords::Center {}}};
        }
        default:
        {
          return {};
        }
      }
    }

    if (auto lengthPercentage = MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
    {
      return css::specified::PositionX {
        css::specified::TwoComponentPositionHorizontal {krys::move(*lengthPercentage)}};
    }

    return {};
  }

  Maybe<css::specified::PositionY> ConsumePositionYUnresolved(TokenRange &tokens,
                                                              PropertyParserState &state) noexcept
  {
    if (tokens.Peek().Type() == TokenType::Ident)
    {
      switch (tokens.Peek().ValueId())
      {
        case ValueId::Top:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          if (auto lengthPercentage =
                MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
          {
            return css::specified::PositionY {css::specified::FourComponentPositionVertical {
              {keywords::Top {}, krys::move(*lengthPercentage)}}};
          }

          return css::specified::PositionY {css::specified::TwoComponentPositionVertical {keywords::Top {}}};
        }
        case ValueId::Bottom:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          if (auto lengthPercentage =
                MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
          {
            return css::specified::PositionY {css::specified::FourComponentPositionVertical {
              {keywords::Bottom {}, krys::move(*lengthPercentage)}}};
          }

          return css::specified::PositionY {
            css::specified::TwoComponentPositionVertical {keywords::Bottom {}}};
        }
        case ValueId::YStart:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          if (auto lengthPercentage =
                MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
          {
            return css::specified::PositionY {css::specified::FourComponentPositionVertical {
              {keywords::YStart {}, krys::move(*lengthPercentage)}}};
          }

          return css::specified::PositionY {
            css::specified::TwoComponentPositionVertical {keywords::YStart {}}};
        }
        case ValueId::YEnd:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          if (auto lengthPercentage =
                MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
          {
            return css::specified::PositionY {css::specified::FourComponentPositionVertical {
              {keywords::YEnd {}, krys::move(*lengthPercentage)}}};
          }

          return css::specified::PositionY {css::specified::TwoComponentPositionVertical {keywords::YEnd {}}};
        }
        case ValueId::Center:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return css::specified::PositionY {
            css::specified::TwoComponentPositionVertical {keywords::Center {}}};
        }
        default:
        {
          return {};
        }
      }
    }

    if (auto lengthPercentage = MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
    {
      return css::specified::PositionY {
        css::specified::TwoComponentPositionVertical {krys::move(*lengthPercentage)}};
    }

    return {};
  }

  Maybe<css::specified::Position>
    ConsumeOneOrTwoComponentPositionUnresolved(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto rangeCopy = tokens;

    auto component1 = ConsumePositionUnresolvedComponent(rangeCopy, state);
    if (!component1)
    {
      return {};
    }

    auto component2 = ConsumePositionUnresolvedComponent(rangeCopy, state);
    if (!component2)
    {
      auto position = PositionUnresolvedFromOneComponent(krys::move(*component1));
      if (!position)
      {
        return {};
      }

      tokens = rangeCopy;
      return position;
    }

    auto position = PositionUnresolvedFromTwoComponents(krys::move(*component1), krys::move(*component2));
    if (!position)
    {
      return {};
    }

    tokens = rangeCopy;
    return position;
  }

  Maybe<css::specified::TwoComponentPositionHorizontal>
    ConsumeTwoComponentPositionHorizontalUnresolved(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (tokens.Peek().Type() == TokenType::Ident)
    {
      switch (tokens.Peek().ValueId())
      {
        case ValueId::Left:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return css::specified::TwoComponentPositionHorizontal {keywords::Left {}};
        }
        case ValueId::Right:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return css::specified::TwoComponentPositionHorizontal {keywords::Right {}};
        }
        case ValueId::XStart:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return css::specified::TwoComponentPositionHorizontal {keywords::XStart {}};
        }
        case ValueId::XEnd:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return css::specified::TwoComponentPositionHorizontal {keywords::XEnd {}};
        }
        case ValueId::Center:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return css::specified::TwoComponentPositionHorizontal {keywords::Center {}};
        }
        default: return {};
      }
    }

    if (auto lengthPercentage = MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
    {
      return css::specified::TwoComponentPositionHorizontal {krys::move(*lengthPercentage)};
    }

    return {};
  }

  Maybe<css::specified::TwoComponentPositionVertical>
    ConsumeTwoComponentPositionVerticalUnresolved(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (tokens.Peek().Type() == TokenType::Ident)
    {
      switch (tokens.Peek().ValueId())
      {
        case ValueId::Bottom:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return css::specified::TwoComponentPositionVertical {keywords::Bottom {}};
        }
        case ValueId::Top:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return css::specified::TwoComponentPositionVertical {keywords::Top {}};
        }
        case ValueId::YStart:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return css::specified::TwoComponentPositionVertical {keywords::YStart {}};
        }
        case ValueId::YEnd:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return css::specified::TwoComponentPositionVertical {keywords::YEnd {}};
        }
        case ValueId::Center:
        {
          tokens.Discard();
          tokens.DiscardWhitespace();
          return css::specified::TwoComponentPositionVertical {keywords::Center {}};
        }
        default:
        {
          return {};
        }
      }
    }

    if (auto lengthPercentage = MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state))
    {
      return css::specified::TwoComponentPositionVertical {krys::move(*lengthPercentage)};
    }

    return {};
  }

  // MARK: Value

  RefPtr<Value> ConsumePosition(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (auto position = ConsumePositionUnresolved(tokens, state))
    {
      return TypedValue<css::specified::Position>::Create(krys::move(*position));
    }

    return nullptr;
  }

  RefPtr<Value> ConsumePositionX(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (auto positionX = ConsumePositionXUnresolved(tokens, state))
    {
      return TypedValue<css::specified::PositionX>::Create(krys::move(*positionX));
    }

    return nullptr;
  }

  RefPtr<Value> ConsumePositionY(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (auto positionY = ConsumePositionYUnresolved(tokens, state))
    {
      return TypedValue<css::specified::PositionY>::Create(krys::move(*positionY));
    }

    return nullptr;
  }
}
