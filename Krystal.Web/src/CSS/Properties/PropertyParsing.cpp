#include "Krystal.Web/CSS/Properties/PropertyParsing.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web/CSS/Properties/PropertyTraits.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordVariant.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include <utility>

namespace krys::web::css
{
  namespace
  {
    template <PropertyId Id>
    concept ParsedLonghand = requires { typename PropertyTraits<Id>::Specified; };

    /// @brief Whether longhand @p Id only takes keywords, so a lone keyword is its whole value.
    template <PropertyId Id>
    constexpr bool IsKeywordOnlyLonghand = false;

    template <PropertyId Id>
    requires ParsedLonghand<Id>
    constexpr bool IsKeywordOnlyLonghand<Id> =
      KeywordEnum<PropertySpecified<Id>> || IsKeywordVariant<PropertySpecified<Id>>;

    template <PropertyId Id>
    KRYS_NODISCARD Maybe<Property> ParseLonghandOf(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      if constexpr (requires { PropertyTraits<Id>::Parse(tokens, state); })
      {
        return Property::Create(Id, PropertyTraits<Id>::Parse(tokens, state));
      }
      else
      {
        return Property::Create(Id, Parse<PropertySpecified<Id>>(tokens, state));
      }
    }

    template <PropertyId Id>
    KRYS_NODISCARD Maybe<Property> CreateKeywordLonghandOf(KeywordId keyword) noexcept
    {
      return Property::Create(Id, FromKeywordId<PropertySpecified<Id>>(keyword));
    }

    using LonghandParser = Maybe<Property> (*)(TokenRange &, PropertyParserState &) noexcept;
    using KeywordLonghandCreator = Maybe<Property> (*)(KeywordId) noexcept;

    /// @brief Each longhand's parser, indexed from `FirstProperty`; null for one that isn't parsed.
    constexpr auto LonghandParsers = []<uint16... I>(std::integer_sequence<uint16, I...>)
    {
      Array<LonghandParser, TotalLonghandProperties> parsers {};
      (
        [&]
        {
          constexpr auto id = static_cast<PropertyId>(FirstProperty + I);
          if constexpr (ParsedLonghand<id>)
          {
            parsers[I] = &ParseLonghandOf<id>;
          }
        }(),
        ...);
      return parsers;
    }(std::make_integer_sequence<uint16, TotalLonghandProperties> {});

    /// @brief Each keyword-only longhand's declaration from a keyword, indexed from `FirstProperty`; null for
    /// the other longhands.
    constexpr auto KeywordLonghandCreators = []<uint16... I>(std::integer_sequence<uint16, I...>)
    {
      Array<KeywordLonghandCreator, TotalLonghandProperties> creators {};
      (
        [&]
        {
          constexpr auto id = static_cast<PropertyId>(FirstProperty + I);
          if constexpr (IsKeywordOnlyLonghand<id>)
          {
            creators[I] = &CreateKeywordLonghandOf<id>;
          }
        }(),
        ...);
      return creators;
    }(std::make_integer_sequence<uint16, TotalLonghandProperties> {});

    template <PropertyId Id>
    concept ParsedShorthand = requires { &PropertyTraits<Id>::ParseShorthand; };

    using ShorthandParser = bool (*)(TokenRange &, PropertyParserState &, ShorthandResult &) noexcept;

    constexpr auto TotalShorthandProperties =
      static_cast<uint16>(ToUnderlying(LastShorthandProperty) - ToUnderlying(FirstShorthandProperty) + 1);

    /// @brief Each shorthand's parser, indexed from `FirstShorthandProperty`; null for one that isn't parsed.
    constexpr auto ShorthandParsers = []<uint16... I>(std::integer_sequence<uint16, I...>)
    {
      Array<ShorthandParser, TotalShorthandProperties> parsers {};
      (
        [&]
        {
          constexpr auto id = static_cast<PropertyId>(ToUnderlying(FirstShorthandProperty) + I);
          if constexpr (ParsedShorthand<id>)
          {
            parsers[I] = &PropertyTraits<id>::ParseShorthand;
          }
        }(),
        ...);
      return parsers;
    }(std::make_integer_sequence<uint16, TotalShorthandProperties> {});

    /// @brief @p id's entry in a table indexed from `FirstProperty`, or null if @p id isn't a longhand.
    template <typename T>
    KRYS_NODISCARD T LonghandEntry(const Array<T, TotalLonghandProperties> &table, PropertyId id) noexcept
    {
      if (!IsLonghand(id))
      {
        return nullptr;
      }
      return table[ToUnderlying(id) - FirstProperty];
    }
  }

  Maybe<Property> ParseLonghand(TokenRange &tokens, PropertyId id, PropertyParserState &state) noexcept
  {
    if (!IsExposed(id) && !IsInternal(id))
    {
      // Internal properties are parsed too, as several internal-only shorthands (such as mask-position) and
      // some DOM-exposed values use them.
      krys_debug_assert(false);
      return null;
    }

    if (auto parser = LonghandEntry(LonghandParsers, id))
    {
      return parser(tokens, state);
    }
    return null;
  }

  Maybe<Property> ParseKeywordLonghand(PropertyId id, KeywordId keyword,
                                       const PropertyParserState &state) noexcept
  {
    if (IsInternalKeyword(keyword) && !IsUASheetBehavior(state.Context.Mode))
    {
      return null;
    }
    return CreateKeywordProperty(id, keyword);
  }

  Maybe<Property> CreateKeywordProperty(PropertyId id, Maybe<KeywordId> keyword) noexcept
  {
    if (!keyword)
    {
      return null;
    }

    if (auto creator = LonghandEntry(KeywordLonghandCreators, id))
    {
      return creator(*keyword);
    }
    return null;
  }

  bool ParseShorthand(TokenRange &tokens, PropertyId id, PropertyParserState &state,
                      ShorthandResult &result) noexcept
  {
    krys_debug_assert(IsShorthand(id));
    if (!IsShorthand(id))
    {
      return false;
    }

    auto parser = ShorthandParsers[ToUnderlying(id) - ToUnderlying(FirstShorthandProperty)];
    return parser && parser(tokens, state, result);
  }
}
