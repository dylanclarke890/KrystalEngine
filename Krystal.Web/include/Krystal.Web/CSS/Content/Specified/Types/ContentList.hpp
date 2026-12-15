#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Content/Specified/Types/AltTextItem.hpp"
#include "Krystal.Web/CSS/Content/Specified/Types/ContentItem.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @brief Content's values and their alternative text.
  /// @grammar <content-list> [ / <alt-text> ]?
  /// @see https://drafts.csswg.org/css-content-3/#propdef-content
  struct ContentList
  {
    SpaceSeparated<SmallList<ContentItem, 0>> Items;
    Maybe<SpaceSeparated<SmallList<AltTextItem, 0>>> AltText;

    KRYS_NODISCARD bool operator==(const ContentList &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::ContentList>
      : TupleShape<&specified::ContentList::Items, &specified::ContentList::AltText>
  {
  };

  template <>
  struct Serialise<specified::ContentList> : SerialiseSeparated<ValueSeparator::Slash>
  {
  };
}
