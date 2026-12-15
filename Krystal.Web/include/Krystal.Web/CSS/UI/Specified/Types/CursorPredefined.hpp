#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  /// @grammar <cursor-predefined> = auto | default | none | context-menu | help | pointer | progress | wait | ...
  /// @see https://drafts.csswg.org/css-ui-4/#typedef-cursor-predefined
  /// @brief The keyword, one the parser accepts.
  struct CursorPredefined
  {
    KeywordId Value;

    KRYS_NODISCARD bool operator==(const CursorPredefined &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::CursorPredefined>
  {
    void operator()(StringBuilder &builder, const specified::CursorPredefined &value) noexcept
    {
      builder.Append(ToString(value.Value));
    }
  };

  /// @brief Depends on no computed style.
  template <>
  struct CollectDependencies<specified::CursorPredefined>
  {
    void operator()(ComputedStyleDependencies &, const specified::CursorPredefined &) noexcept
    {
    }
  };
}
