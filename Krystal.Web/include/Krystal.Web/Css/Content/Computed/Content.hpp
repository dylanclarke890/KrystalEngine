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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/Css/CounterStyles/Computed/CounterStyle.hpp"
#include "Krystal.Web/Css/Images/Computed/ImageWrapper.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css::specified
{
  struct Content;
}

namespace krys::web::css::computed
{
  /// @brief A `<quote>` in `content`.
  // https://drafts.csswg.org/css-content-3/#typedef-quote
  enum class QuoteType : uint8
  {
    OpenQuote,
    CloseQuote,
    NoOpenQuote,
    NoCloseQuote,
  };

  consteval auto EnumKeywords(QuoteType) noexcept
  {
    return KeywordTable<QuoteType>({
      {QuoteType::OpenQuote, KeywordId::OpenQuote},
      {QuoteType::CloseQuote, KeywordId::CloseQuote},
      {QuoteType::NoOpenQuote, KeywordId::NoOpenQuote},
      {QuoteType::NoCloseQuote, KeywordId::NoCloseQuote},
    });
  }

  // <leader()>            = leader( <leader-type> )
  // <target>              = <target-counter()> | <target-counters()> | <target-text()>
  // <counter>             = <counter()> | <counters()>
  // <quote>               = open-quote | close-quote | no-open-quote | no-close-quote
  // <content-replacement> = <image>
  // <content-list>        = [ <string> | contents | <image> | <counter> | <quote> | <target> | <leader()> ]+
  // <alt-content>         = [ <string> | <counter> ]+

  // <'content'>           = normal | none | [ <content-replacement> | <content-list> ] [/ <alt-content> ]?
  // https://www.w3.org/TR/css-content-3/#propdef-content

  // MISSING from <content-list>:
  //    contents
  //    <leader()>
  //    <target>

  // MISSING from <alt-content>:
  //   <counter>

  struct Content
  {
    struct Text
    {
      CSSOMString Value;

      KRYS_NODISCARD bool operator==(const Text &) const noexcept = default;
    };

    struct Image
    {
      computed::ImageWrapper Value;

      KRYS_NODISCARD bool operator==(const Image &) const noexcept = default;
    };

    struct Counter
    {
      CSSOMStringAtom Identifier;
      CSSOMStringAtom Separator;
      computed::CounterStyle Style;

      template <typename... F>
      decltype(auto) SwitchOn(F &&...) const noexcept;

      KRYS_NODISCARD bool operator==(const Counter &) const noexcept = default;
    };

    struct Quote
    {
      QuoteType Value;

      KRYS_NODISCARD bool operator==(const Quote &) const noexcept = default;
    };

    using ListItem = Variant<Text, Image, Counter, Quote>;
    using ListType = SpaceSeparated<FixedList<ListItem>>;

    // FIXME: This struct could be optimized down to a pointer when unused by using TrailingArray.
    struct Data
    {
      ListType List;
      Maybe<CSSOMString> AltText;

      KRYS_NODISCARD bool operator==(const Data &) const noexcept = default;
    };

    Content(keywords::None keyword) noexcept : _value {keyword}
    {
    }

    Content(keywords::Normal keyword) noexcept : _value {keyword}
    {
    }

    Content(Data &&data) noexcept : _value {krys::move(data)}
    {
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return krys::HoldsAlternative<keywords::None>(_value);
    }

    KRYS_NODISCARD bool IsNormal() const noexcept
    {
      return krys::HoldsAlternative<keywords::Normal>(_value);
    }

    KRYS_NODISCARD bool IsData() const noexcept
    {
      return krys::HoldsAlternative<Data>(_value);
    }

    KRYS_NODISCARD const Data *TryData() const noexcept KRYS_LIFETIME_BOUND
    {
      return std::get_if<Data>(&_value);
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const Content &) const noexcept = default;

  private:
    // FIXME: If Data is converted to be pointer sized when unused using TrailingArray (see above), this can
    // be converted to use a CompactVariant.
    Variant<keywords::None, keywords::Normal, Data> _value;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const Content::Data &value) noexcept
  {
    if constexpr (!I)
    {
      return value.List;
    }
    else if constexpr (I == 1)
    {
      return value.AltText;
    }
  }

  KRYS_DEFINE_TYPE_WRAPPER_GET(Content::Text, Value);
  KRYS_DEFINE_TYPE_WRAPPER_GET(Content::Image, Value);
  KRYS_DEFINE_TYPE_WRAPPER_GET(Content::Quote, Value);

  template <typename... F>
  decltype(auto) Content::Counter::SwitchOn(F &&...f) const noexcept
  {
    auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

    using CounterFunction =
      FunctionNotation<KeywordId::Counter,
                       CommaSeparated<Tuple<CustomIdentifier, Maybe<computed::CounterStyle>>>>;
    using CountersFunction = FunctionNotation<
      KeywordId::Counters,
      CommaSeparated<Tuple<CustomIdentifier, CSSOMStringAtom, Maybe<computed::CounterStyle>>>>;

    if (Separator.View().empty())
    {
      return visitor(CounterFunction {
        .Parameters = {CustomIdentifier {Identifier},
                       Style != CustomIdentifier {CSSOMStringAtom {css::ToString(KeywordId::Decimal)}}
                         ? Maybe<computed::CounterStyle> {Style}
                         : null}});
    }

    return visitor(CountersFunction {
      .Parameters = {CustomIdentifier {Identifier}, Separator,
                     Style != CustomIdentifier {CSSOMStringAtom {css::ToString(KeywordId::Decimal)}}
                       ? Maybe<computed::CounterStyle> {Style}
                       : null}});
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::Content::Data> : SerialiseSeparated<ValueSeparator::Slash>
  {
  };

  template <>
  struct ToComputed<computed::Content>
  {
    KRYS_NODISCARD computed::Content operator()(const specified::Content &, StyleBuilderState &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::Content::Data, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::Content::Text)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::Content::Image)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::Content::Quote)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::Content::Counter)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::Content)
