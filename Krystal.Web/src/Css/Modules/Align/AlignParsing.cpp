/*
 * Copyright (C) 2016-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/Align/AlignParsing.hpp"
#include "Krystal.Web/Css/Modules/Align/Specified/Alignment.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"

namespace krys::web::css::parse_property
{
  namespace
  {
    // <baseline-position> = [ first | last ]? && baseline
    KRYS_NODISCARD Maybe<css::specified::BaselinePosition>
      ConsumeBaselinePosition(TokenRange &tokens) noexcept
    {
      auto copy = tokens;
      css::specified::BaselinePosition position;
      if (ConsumeIdentRaw<ValueId::Last>(copy))
      {
        position.Last = keywords::Last {};
      }
      else
      {
        // `first baseline` is `baseline`.
        (void)ConsumeIdentRaw<ValueId::First>(copy);
      }
      if (!ConsumeIdentRaw<ValueId::Baseline>(copy))
      {
        return null;
      }
      tokens = copy;
      return position;
    }

    /// @brief The next token as an alternative of the keyword variant @p V, consumed when it is one.
    template <typename V>
    KRYS_NODISCARD Maybe<V> ConsumeKeywordAlternative(TokenRange &tokens) noexcept
    {
      auto keyword = KeywordAlternative<V>(tokens.Peek().ValueId());
      if (keyword)
      {
        (void)ConsumeIdentRaw(tokens);
      }
      return keyword;
    }

    // legacy | legacy && [ left | right | center ]
    KRYS_NODISCARD Maybe<css::specified::LegacyAlignment> ConsumeLegacyAlignment(TokenRange &tokens) noexcept
    {
      using css::specified::LegacyPosition;
      auto copy = tokens;
      if (ConsumeIdentRaw<ValueId::Legacy>(copy))
      {
        tokens = copy;
        return css::specified::LegacyAlignment {.Position =
                                                  ConsumeKeywordAlternative<LegacyPosition>(tokens)};
      }
      auto position = ConsumeKeywordAlternative<LegacyPosition>(copy);
      if (!position || !ConsumeIdentRaw<ValueId::Legacy>(copy))
      {
        return null;
      }
      tokens = copy;
      return css::specified::LegacyAlignment {.Position = position};
    }

    /// @brief One of @p Specified's own keywords (or its distribution's), as its value.
    template <typename Specified>
    KRYS_NODISCARD Maybe<decltype(Specified::Value)> ConsumeAlignmentKeyword(TokenRange &tokens) noexcept
    {
      using V = decltype(Specified::Value);
      auto keyword = tokens.Peek().ValueId();
      Maybe<V> result;
      [&]<size_t... I>(std::index_sequence<I...>)
      {
        auto tryAlternative = [&]<typename A>() -> bool
        {
          if constexpr (IsKeywordConstant<A>)
          {
            if (A::Value == keyword)
            {
              result = V {A {}};
              return true;
            }
          }
          else if constexpr (IsKeywordVariant<A>)
          {
            if (auto alternative = KeywordAlternative<A>(keyword))
            {
              result = V {*alternative};
              return true;
            }
          }
          return false;
        };
        (void)(tryAlternative.template operator()<std::variant_alternative_t<I, V>>() || ...);
      }(std::make_index_sequence<std::variant_size_v<V>> {});
      if (result)
      {
        (void)ConsumeIdentRaw(tokens);
      }
      return result;
    }

    /// @brief An alignment property's value: its keywords, a baseline position, a position with an optional
    /// overflow position, and justify-items' legacy alignment.
    template <typename Specified>
    KRYS_NODISCARD Maybe<Specified> ConsumeAlignment(TokenRange &tokens) noexcept
    {
      using V = decltype(Specified::Value);
      using Positioned = typename Specified::Positioned;
      using Position = typename Positioned::PositionType;
      auto create = [](V value) -> Maybe<Specified>
      {
        return Specified {krys::move(value)};
      };

      if constexpr (HasAlternative<V, css::specified::LegacyAlignment>)
      {
        if (auto legacy = ConsumeLegacyAlignment(tokens))
        {
          return create(krys::move(*legacy));
        }
      }
      if constexpr (HasAlternative<V, css::specified::BaselinePosition>)
      {
        if (auto baseline = ConsumeBaselinePosition(tokens))
        {
          return create(*baseline);
        }
      }

      // <overflow-position>? <position>
      auto copy = tokens;
      auto overflow = ConsumeKeywordAlternative<css::specified::OverflowPosition>(copy);
      if (auto position = ConsumeKeywordAlternative<Position>(copy))
      {
        tokens = copy;
        return create(Positioned {.Overflow = overflow, .Position = *position});
      }
      if (overflow)
      {
        return null;
      }

      if (auto keyword = ConsumeAlignmentKeyword<Specified>(tokens))
      {
        return create(krys::move(*keyword));
      }
      return null;
    }
  }

  Maybe<css::specified::AlignContent> ConsumeAlignContent(TokenRange &tokens, PropertyParserState &) noexcept
  {
    return ConsumeAlignment<css::specified::AlignContent>(tokens);
  }

  Maybe<css::specified::JustifyContent> ConsumeJustifyContent(TokenRange &tokens,
                                                              PropertyParserState &) noexcept
  {
    return ConsumeAlignment<css::specified::JustifyContent>(tokens);
  }

  Maybe<css::specified::AlignSelf> ConsumeAlignSelf(TokenRange &tokens, PropertyParserState &) noexcept
  {
    return ConsumeAlignment<css::specified::AlignSelf>(tokens);
  }

  Maybe<css::specified::JustifySelf> ConsumeJustifySelf(TokenRange &tokens, PropertyParserState &) noexcept
  {
    return ConsumeAlignment<css::specified::JustifySelf>(tokens);
  }

  Maybe<css::specified::AlignItems> ConsumeAlignItems(TokenRange &tokens, PropertyParserState &) noexcept
  {
    return ConsumeAlignment<css::specified::AlignItems>(tokens);
  }

  Maybe<css::specified::JustifyItems> ConsumeJustifyItems(TokenRange &tokens, PropertyParserState &) noexcept
  {
    return ConsumeAlignment<css::specified::JustifyItems>(tokens);
  }

  bool ConsumeAlignShorthand(TokenRange &tokens, PropertyParserState &state,
                             const PropertyShorthand &shorthand, PropertyParserResult &result) noexcept
  {
    // Used to implement the rules in CSS Align for the following shorthands:
    //   <'place-content'> https://drafts.csswg.org/css-align/#propdef-place-content
    //   <'place-items'>   https://drafts.csswg.org/css-align/#propdef-place-items
    //   <'place-self'>    https://drafts.csswg.org/css-align/#propdef-place-self
    //   <'gap'>           https://drafts.csswg.org/css-align/#propdef-gap

    krys_debug_assert(shorthand.Id() == state.CurrentProperty);
    krys_debug_assert(shorthand.Size() == 2);
    auto longhands = shorthand.Properties();

    auto rangeCopy = tokens;

    RefPtr prop1 = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[0], state);
    if (!prop1)
    {
      return false;
    }

    // If there are no more tokens, that prop2 should use re-use the original tokens. This is the equivalent
    // of copying and validating prop1.
    if (tokens.IsAtEnd())
    {
      tokens = rangeCopy;
    }

    RefPtr prop2 = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[1], state);
    if (!prop2 || !tokens.IsAtEnd())
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(state, longhands[0], krys::move(prop1));
    result.AddPropertyForCurrentShorthand(state, longhands[1], krys::move(prop2));

    return true;
  }
}
