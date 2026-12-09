#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/CSSOM/IsImportant.hpp"
#include "Krystal.Web/Css/CSSOM/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::css
{
  class TokenRange;

  struct ParserContext;

  enum class GlobalKeyword : uint8;
  enum class RuleType : uint8;

  /// @brief Parses the values of declarations.
  struct PropertyParser
  {
    /// @brief Parses @p tokens as the value of property @p id in a @p ruleType rule, appending
    /// the declarations it sets (a shorthand's longhands, for one) to @p result.
    /// @return Whether it parsed; if not, @p result is as it was.
    KRYS_NODISCARD static bool ParseValue(PropertyId id, IsImportant isImportant, TokenRange tokens,
                                          const ParserContext &context, ParsedPropertyList &result,
                                          RuleType ruleType) noexcept;

    /// @brief Parses @p str as the value of longhand style property @p id, or a CSS-wide keyword.
    /// @return The declaration of it, or null if @p str isn't one.
    KRYS_NODISCARD static Maybe<Property> ParseStylePropertyLonghand(PropertyId id, const CSSOMString &str,
                                                                     const ParserContext &context) noexcept;

    /// @brief Parses @p tokens as the value of longhand style property @p id, or a CSS-wide keyword.
    /// @return The declaration of it, or null if @p tokens aren't one.
    KRYS_NODISCARD static Maybe<Property> ParseStylePropertyLonghand(PropertyId id, TokenRange tokens,
                                                                     const ParserContext &context) noexcept;

    /// @brief The CSS-wide keyword @p tokens consist of, if they do.
    /// @see https://drafts.csswg.org/css-values-4/#common-keywords
    KRYS_NODISCARD static Maybe<GlobalKeyword> ParseGlobalKeyword(TokenRange tokens) noexcept;
  };
}
