#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  /// @brief One of `<position-area>`'s keywords.
  struct PositionAreaKeyword
  {
    ValueId Value;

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

  // <'position-area'> = none | <position-area>
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-area
  struct PositionArea
  {
    Variant<keywords::None, PositionAreaKeywords> Value;

    KRYS_NODISCARD bool operator==(const PositionArea &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(PositionArea, Value);
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::PositionAreaKeyword>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &,
                    const specified::PositionAreaKeyword &value) noexcept
    {
      builder.Append(ToString(value.Value));
    }
  };

  /// @brief Depends on no computed style.
  template <>
  struct ComputedStyleDependenciesCollector<specified::PositionAreaKeyword>
  {
    void operator()(ComputedStyleDependencies &, const specified::PositionAreaKeyword &) noexcept
    {
    }
  };

  template <>
  struct ValueChildrenVisitor<specified::PositionAreaKeyword>
  {
    IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &,
                               const specified::PositionAreaKeyword &) noexcept
    {
      return IterationStatus::Continue;
    }
  };

  // Instantiated in PositionArea.cpp, with the serialisation and visitation of the types it holds.
  extern template class TypedValue<specified::PositionArea>;
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::PositionAreaKeywords, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::PositionArea);
