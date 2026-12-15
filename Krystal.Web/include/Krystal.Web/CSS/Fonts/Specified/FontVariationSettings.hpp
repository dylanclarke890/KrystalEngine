#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/FontVariationTagValue.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeyword.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys
{
  /// @brief Empty with no settings, which a parsed list never has.
  template <>
  struct MarkableTraits<web::css::CommaSeparated<SmallList<web::css::specified::FontVariationTagValue, 0>>>
  {
    KRYS_NODISCARD static bool IsEmptyValue(
      const web::css::CommaSeparated<SmallList<web::css::specified::FontVariationTagValue, 0>> &list) noexcept
    {
      return list.empty();
    }

    KRYS_NODISCARD static web::css::CommaSeparated<SmallList<web::css::specified::FontVariationTagValue, 0>>
      EmptyValue() noexcept
    {
      return {};
    }
  };
}

namespace krys::web::css::specified
{
  /// @brief `normal` is held as no settings, so it takes no more room than the settings.
  /// @grammar <'font-variation-settings'> = normal | [ <opentype-tag> <number> ]#
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-variation-settings
  struct FontVariationSettings
      : ValueOrKeyword<CommaSeparated<SmallList<FontVariationTagValue, 0>>, keywords::Normal>
  {
    using ValueOrKeyword::ValueOrKeyword;
  };
}
