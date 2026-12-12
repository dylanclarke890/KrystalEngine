#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <cursor-predefined> = auto | default | none | context-menu | help | pointer | progress | wait | ...
  // https://drafts.csswg.org/css-ui-4/#typedef-cursor-predefined
  /// @brief The keyword, one the parser accepts.
  struct CursorPredefined
  {
    KeywordId Value;

    KRYS_NODISCARD bool operator==(const CursorPredefined &) const noexcept = default;
  };

  // <cursor-image> = [ <url> | <url-set> ] <number>{2}?
  // https://drafts.csswg.org/css-ui-4/#typedef-cursor-cursor-image
  struct CursorImage
  {
    Image Source;
    Maybe<SpaceSeparated<Array<Number<>, 2>>> HotSpot;

    KRYS_NODISCARD bool operator==(const CursorImage &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const CursorImage &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Source;
    }
    else if constexpr (I == 1)
    {
      return value.HotSpot;
    }
  }

  // <'cursor'> = <cursor-image>#? <cursor-predefined>
  // https://drafts.csswg.org/css-ui-4/#propdef-cursor
  struct Cursor
  {
    CommaSeparated<SmallList<CursorImage, 0>> Images;
    CursorPredefined Predefined;

    /// @brief The keyword, when there are no images.
    KRYS_NODISCARD Maybe<CursorPredefined> Keyword() const noexcept
    {
      return Images.empty() ? Maybe<CursorPredefined> {Predefined} : null;
    }

    KRYS_NODISCARD bool operator==(const Cursor &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const Cursor &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Images;
    }
    else if constexpr (I == 1)
    {
      return value.Predefined;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Cursor>
  {
    KRYS_NODISCARD Maybe<specified::Cursor> operator()(TokenRange &, PropertyParserState &,
                                                       const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::CursorImage> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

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

  /// @brief Each image followed by a comma, then the keyword.
  template <>
  struct Serialise<specified::Cursor>
  {
    void operator()(StringBuilder &builder, const specified::Cursor &value) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CursorImage, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::Cursor, 2)
