#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Values/Value.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css
{
  /// @brief A keyword that stands in for a property's own value: a CSS-wide keyword, or the system font that
  /// a `font` shorthand such as `font: caption` leaves in each of its longhands.
  /// @details There is one value for each, which is never destroyed and which threads can share.
  /// @see https://drafts.csswg.org/css-cascade-5/#defaulting-keywords
  class KeywordValue final : public Value
  {
  private:
    KeywordValue(css::ValueId keyword, bool isImplicitInitialValue) noexcept;

  public:
    /// @pre @p keyword is a CSS-wide keyword or names a system font.
    KRYS_NODISCARD static Ref<KeywordValue> Create(css::ValueId keyword) noexcept;

    /// @brief The `initial` a declaration block fills in for a longhand that a shorthand left out.
    KRYS_NODISCARD static Ref<KeywordValue> ImplicitInitialValue() noexcept;

    KRYS_NODISCARD CSSOMString CustomCSSText(const SerialisationContext &context) const noexcept;

    KRYS_NODISCARD bool Equals(const KeywordValue &other) const noexcept
    {
      return _header.Keyword == other._header.Keyword;
    }

    KRYS_NODISCARD bool AddDerivedHash(size_t &seed) const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::css::KeywordValue)
  KRYS_NODISCARD static bool IsType(const krys::web::css::Value &value) noexcept
  {
    return value.Type() == krys::web::css::ValueType::Keyword;
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
