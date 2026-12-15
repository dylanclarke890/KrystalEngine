#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifierExcluding.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief The name of a `@keyframes` rule. A string that is also a valid `<custom-ident>` is held as one,
  /// as it serialises as one.
  /// @grammar <keyframes-name> = <custom-ident> | <string>, where the <custom-ident> isn't `none` and the <string>
  // isn't empty
  /// @see https://drafts.csswg.org/css-animations-1/#typedef-keyframes-name
  struct KeyframesName : OneOf<CustomIdentifierExcluding<keywords::None>, CSSOMStringAtom>
  {
    using OneOf::OneOf;

    /// @brief The name, however it's written.
    KRYS_NODISCARD const CSSOMStringAtom &Name() const noexcept
    {
      return krys::SwitchOn(
        *this, [](const CustomIdentifier &name) -> const CSSOMStringAtom & { return name.Value; },
        [](const CSSOMStringAtom &name) -> const CSSOMStringAtom & { return name; });
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::KeyframesName>
  {
    KRYS_NODISCARD Maybe<specified::KeyframesName> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };
}

namespace krys
{
  /// @brief Empty as a null string, which a name can't be.
  template <>
  struct MarkableTraits<web::css::specified::KeyframesName>
  {
    KRYS_NODISCARD static bool IsEmptyValue(const web::css::specified::KeyframesName &name) noexcept
    {
      const auto *string = std::get_if<web::CSSOMStringAtom>(&name);
      return string && *string == null;
    }

    KRYS_NODISCARD static web::css::specified::KeyframesName EmptyValue() noexcept
    {
      return web::css::specified::KeyframesName {web::CSSOMStringAtom {}};
    }
  };
}
