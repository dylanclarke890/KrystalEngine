#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief One of `<position-area>`'s keywords.
  struct PositionAreaKeyword
  {
    KeywordId Value;

    KRYS_NODISCARD bool operator==(const PositionAreaKeyword &) const noexcept = default;
  };

  /// @brief One keyword, or two with the block or X axis's first, as few as serialise the area.
  struct PositionAreaKeywords
  {
    PositionAreaKeyword First;
    Maybe<PositionAreaKeyword> Second;

    KRYS_NODISCARD bool operator==(const PositionAreaKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const PositionAreaKeywords &value) noexcept
  {
    if constexpr (!I)
    {
      return value.First;
    }
    else if constexpr (I == 1)
    {
      return value.Second;
    }
  }

  enum class PositionAreaValueType
  {
    Specified,
    Computed,
  };

  // Take two keywords that make up a <position-area> and return the fewest keywords that
  // serialize the position-area. The minimization done depends on
  // the context where the value is used.
  //
  // For all contexts:
  // * If one keyword is explicit about its axis, and the other keyword is span-all, only keep the first
  // keyword.
  // * If returning a pair of keywords, order the block/X axis keyword before the inline/Y axis keyword.
  //
  // For context where the computed value is used:
  // * If one keyword is explicitly on the block/inline axis, and the other keyword is explicitly on the
  // opposite axis or axisless, remove the explicit-ness. (e.g "block-start inline-end" becomes "start end")
  //
  // Returns null if the keywords aren't valid/compatible. Otherwise, one keyword or two depending on if
  // the keywords can be collapsed.
  KRYS_NODISCARD Maybe<PositionAreaKeywords>
    MinimalPositionAreaKeywords(KeywordId dimension1, KeywordId dimension2,
                                PositionAreaValueType context) noexcept;
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::PositionAreaKeywords>
  {
    KRYS_NODISCARD Maybe<specified::PositionAreaKeywords> operator()(TokenRange &, PropertyParserState &,
                                                                     const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::PositionAreaKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Serialise<specified::PositionAreaKeyword>
  {
    void operator()(StringBuilder &builder, const specified::PositionAreaKeyword &value) noexcept
    {
      builder.Append(ToString(value.Value));
    }
  };

  /// @brief Depends on no computed style.
  template <>
  struct CollectDependencies<specified::PositionAreaKeyword>
  {
    void operator()(ComputedStyleDependencies &, const specified::PositionAreaKeyword &) noexcept
    {
    }
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::PositionAreaKeywords, 2)
