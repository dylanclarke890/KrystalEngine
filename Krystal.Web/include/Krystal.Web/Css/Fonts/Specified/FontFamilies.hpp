#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  // <family-name> = <string> | <custom-ident>+
  /// @brief A family's name, with the identifiers of an unquoted one joined by spaces.
  // https://drafts.csswg.org/css-fonts-4/#family-name-syntax
  struct FontFamilyName
  {
    CSSOMStringAtom Value;

    KRYS_NODISCARD bool operator==(const FontFamilyName &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(FontFamilyName, Value);

  // <single-font-family> = <family-name> | <generic-family>
  // FIXME: Add the other generic families: ui-serif, ui-sans-serif, ui-monospace, ui-rounded and generic().
  using FontFamily = Variant<keywords::Serif, keywords::SansSerif, keywords::Cursive, keywords::Fantasy,
                             keywords::Monospace, keywords::SystemUi, keywords::Math, FontFamilyName>;

  // <'font-family'> = [ <family-name> | <generic-family> ]#
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-family
  using FontFamilies = CommaSeparated<SmallList<FontFamily, 0>>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::FontFamilyName);

namespace krys::web::css
{
  template <>
  struct traits::Serialise<specified::FontFamilyName>
  {
    void operator()(StringBuilder &builder, const specified::FontFamilyName &value) noexcept;
  };
}

namespace krys::web::css
{
  // Instantiated in FontFamilies.cpp.
  extern template struct SpecifiedType<specified::FontFamilies>;
}
