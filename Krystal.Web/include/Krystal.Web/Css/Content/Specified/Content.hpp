#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/CommaSeparatedTuple.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Attr.hpp"

namespace krys::web::css::specified
{
  // <counter()> = counter( <counter-name>, <counter-style>? )
  // https://drafts.csswg.org/css-lists-3/#funcdef-counter
  /// @brief The default style (`decimal`) is left out.
  // FIXME: Hold symbols() once <counter-style> supports it.
  using CounterFunction =
    FunctionNotation<ValueId::Counter, CommaSeparatedTuple<CustomIdentifier, Maybe<CustomIdentifier>>>;

  // <counters()> = counters( <counter-name>, <string>, <counter-style>? )
  // https://drafts.csswg.org/css-lists-3/#funcdef-counters
  using CountersFunction =
    FunctionNotation<ValueId::Counters,
                     CommaSeparatedTuple<CustomIdentifier, CSSOMStringAtom, Maybe<CustomIdentifier>>>;

  // FIXME: Support `contents`, <leader()> and <target>.
  using ContentItem =
    Variant<CSSOMString, Image, CounterFunction, CountersFunction, keywords::OpenQuote, keywords::CloseQuote,
            keywords::NoOpenQuote, keywords::NoCloseQuote, AttrFunction>;

  // FIXME: Support counters.
  using ContentAltTextItem = Variant<CSSOMString, AttrFunction>;

  /// @brief `<content-list> [ / <alt-content> ]?`.
  struct ContentList
  {
    SpaceSeparatedList<ContentItem> Items;
    Maybe<SpaceSeparatedList<ContentAltTextItem>> AltText;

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
  struct Content
  {
    Variant<keywords::Normal, keywords::None, ContentList> Value;

    KRYS_NODISCARD bool operator==(const Content &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(Content, Value);
}

namespace krys::web::css
{
  // Instantiated in Content.cpp.
  extern template struct SpecifiedType<specified::Content>;
}

KRYS_DEFINE_SLASH_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ContentList, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::Content);
