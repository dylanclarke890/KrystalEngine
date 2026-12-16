#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"

namespace krys::web::css
{
  enum class KeywordId : uint16;
  struct PropertyParserState;
  struct ShorthandResult;
  class TokenRange;

  /// @brief The declaration of the longhand @p id that @p tokens start with, parsed as its specified type
  /// (`PropertyTraits<Id>`), or null if they don't start with one.
  KRYS_NODISCARD Maybe<Property> ParseLonghand(TokenRange &tokens, PropertyId id,
                                               PropertyParserState &state) noexcept;

  /// @brief The declaration of the longhand @p id that the lone @p keyword makes, if @p id only takes
  /// keywords and @p keyword is one of them; null otherwise. A `-internal-` keyword is one only in a user
  /// agent style sheet.
  KRYS_NODISCARD Maybe<Property> ParseKeywordLonghand(PropertyId id, KeywordId keyword,
                                                      const PropertyParserState &state) noexcept;

  /// @brief The declaration of the keyword-only longhand @p id with @p keyword, or null if there's no
  /// keyword, or @p id doesn't take it.
  KRYS_NODISCARD Maybe<Property> CreateKeywordProperty(PropertyId id, Maybe<KeywordId> keyword) noexcept;

  /// @brief Parses the shorthand @p id from the start of @p tokens, by its `PropertyTraits<Id>`, adding its
  /// longhands to @p result.
  /// @return Whether it parsed; it may have added some longhands even if not.
  KRYS_NODISCARD bool ParseShorthand(TokenRange &tokens, PropertyId id, PropertyParserState &state,
                                     ShorthandResult &result) noexcept;
}
