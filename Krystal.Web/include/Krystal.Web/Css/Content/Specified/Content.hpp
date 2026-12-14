#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleName.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Lists/Specified/CounterName.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Attr.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <counter()> = counter( <counter-name>, <counter-style>? )
  // https://drafts.csswg.org/css-lists-3/#funcdef-counter
  /// @brief The default style (`decimal`) is left out.
  // FIXME: Hold symbols() once <counter-style> supports it.
  struct CounterFunction
      : Function<keywords::Counter, CommaSeparated<Tuple<CounterName, Maybe<CounterStyleName>>>>
  {
  };

  // <counters()> = counters( <counter-name>, <string>, <counter-style>? )
  // https://drafts.csswg.org/css-lists-3/#funcdef-counters
  /// @brief The default style (`decimal`) is left out.
  struct CountersFunction
      : Function<keywords::Counters,
                 CommaSeparated<Tuple<CounterName, CSSOMStringAtom, Maybe<CounterStyleName>>>>
  {
  };

  // FIXME: Support `contents`, <leader()> and <target>.
  using ContentItem =
    Variant<CSSOMString, Image, CounterFunction, CountersFunction, keywords::OpenQuote, keywords::CloseQuote,
            keywords::NoOpenQuote, keywords::NoCloseQuote, AttrFunction>;

  // FIXME: Support counters.
  using ContentAltTextItem = Variant<CSSOMString, AttrFunction>;

  /// @brief `<content-list> [ / <alt-content> ]?`.
  struct ContentList
  {
    SpaceSeparated<SmallList<ContentItem, 0>> Items;
    Maybe<SpaceSeparated<SmallList<ContentAltTextItem, 0>>> AltText;

    KRYS_NODISCARD bool operator==(const ContentList &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ContentList &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Items;
    }
    else if constexpr (I == 1)
    {
      return value.AltText;
    }
  }

  // <'content'> = normal | none | [ <content-replacement> | <content-list> ] [ / <alt-content> ]?
  // https://drafts.csswg.org/css-content-3/#propdef-content
  struct Content : OneOf<keywords::Normal, keywords::None, ContentList>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  /// @brief As its function, without the default style.
  template <>
  struct Parse<specified::CounterFunction>
  {
    KRYS_NODISCARD Maybe<specified::CounterFunction> operator()(TokenRange &, PropertyParserState &,
                                                                const NumberParsingOptions &) noexcept;
  };

  /// @brief As its function, without the default style.
  template <>
  struct Parse<specified::CountersFunction>
  {
    KRYS_NODISCARD Maybe<specified::CountersFunction> operator()(TokenRange &, PropertyParserState &,
                                                                 const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::Content>
  {
    KRYS_NODISCARD Maybe<specified::Content> operator()(TokenRange &, PropertyParserState &,
                                                        const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::ContentList> : SerialiseSeparated<ValueSeparator::Slash>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ContentList, 2)
