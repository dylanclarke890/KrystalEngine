#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"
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

  /// @brief `<number>{2}`: where in a cursor's image it points, in the image's pixels.
  struct CursorHotSpot : Pair<Number<>>
  {
    using Pair::Pair;

    KRYS_NODISCARD constexpr const Number<> &X() const noexcept
    {
      return First();
    }

    KRYS_NODISCARD constexpr const Number<> &Y() const noexcept
    {
      return Second();
    }
  };

  // <cursor-image> = [ <url> | <url-set> ] <number>{2}?
  // https://drafts.csswg.org/css-ui-4/#typedef-cursor-cursor-image
  struct CursorImage : Sequence<Image, Maybe<SpaceSeparated<CursorHotSpot>>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const Image &Source() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<SpaceSeparated<CursorHotSpot>> &HotSpot() const noexcept
    {
      return Get<1>();
    }
  };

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

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::Cursor, 2)
