#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"

namespace krys::web::css
{
  /// @grammar <dashed-ident>
  /// @see https://drafts.csswg.org/css-values-4/#dashed-idents
  /// @brief A custom identifier that starts with two dashes.
  struct DashedIdentifier : CustomIdentifier
  {
    KRYS_NODISCARD bool operator==(const DashedIdentifier &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<DashedIdentifier>
  {
    KRYS_NODISCARD Maybe<DashedIdentifier> operator()(TokenRange &, PropertyParserState &,
                                                      const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<DashedIdentifier> : Serialise<CustomIdentifier>
  {
  };

  template <>
  struct CollectDependencies<DashedIdentifier> : CollectDependencies<CustomIdentifier>
  {
  };
}

namespace krys
{
  /// @brief As a `CustomIdentifier`: empty without an identifier.
  template <>
  struct MarkableTraits<web::css::DashedIdentifier>
  {
    KRYS_NODISCARD static bool IsEmptyValue(const web::css::DashedIdentifier &identifier) noexcept
    {
      return identifier.Value == null;
    }

    KRYS_NODISCARD static web::css::DashedIdentifier EmptyValue() noexcept
    {
      return {};
    }
  };
}
