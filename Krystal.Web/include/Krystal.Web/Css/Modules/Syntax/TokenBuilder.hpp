#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Token.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"

namespace krys::web::css
{
  enum class UnitType : uint8;

  /// @brief Makes tokens for a parser from values rather than text, which would round numbers.
  class TokenBuilder
  {
  private:
    List<Token> _tokens;

  public:
    /// @brief The token of @p value in @p unit: a number, percentage or dimension.
    KRYS_NODISCARD static Token CreateNumeric(double value, UnitType unit) noexcept;

    /// @param name The identifier's value, without escapes.
    void AppendIdent(CSSOMStringView name) noexcept;

    void AppendNumeric(double value, UnitType unit) noexcept;

    void AppendComma() noexcept;

    void AppendSpace() noexcept;

    /// @brief Appends @p delimiter with a space on each side.
    void AppendOperator(char32 delimiter) noexcept;

    void OpenFunction(CSSOMStringView name) noexcept;

    void CloseFunction() noexcept;

    /// @brief The tokens, until more are appended.
    KRYS_NODISCARD TokenRange Range() const noexcept KRYS_LIFETIME_BOUND
    {
      return TokenRange(_tokens);
    }
  };
}
