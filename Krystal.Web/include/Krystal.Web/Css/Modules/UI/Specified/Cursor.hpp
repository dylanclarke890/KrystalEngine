#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <cursor-predefined> = auto | default | none | context-menu | help | pointer | progress | wait | ...
  // https://drafts.csswg.org/css-ui-4/#typedef-cursor-predefined
  /// @brief The keyword, one the parser accepts.
  struct CursorPredefined
  {
    ValueId Value;

    KRYS_NODISCARD bool operator==(const CursorPredefined &) const noexcept = default;
  };

  // <cursor-image> = [ <url> | <url-set> ] <number>{2}?
  // https://drafts.csswg.org/css-ui-4/#typedef-cursor-cursor-image
  struct CursorImage
  {
    Image Source;
    Maybe<SpaceSeparatedPair<Number<>>> HotSpot;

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
    CommaSeparatedList<CursorImage> Images;
    CursorPredefined Predefined;

    /// @brief The keyword, when there are no images.
    KRYS_NODISCARD Maybe<CursorPredefined> Keyword() const noexcept
    {
      return Images.Value.empty() ? Maybe<CursorPredefined> {Predefined} : null;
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

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::CursorPredefined>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &,
                    const specified::CursorPredefined &value) noexcept
    {
      builder.Append(ToString(value.Value));
    }
  };

  /// @brief Depends on no computed style.
  template <>
  struct ComputedStyleDependenciesCollector<specified::CursorPredefined>
  {
    void operator()(ComputedStyleDependencies &, const specified::CursorPredefined &) noexcept
    {
    }
  };

  template <>
  struct ValueChildrenVisitor<specified::CursorPredefined>
  {
    IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &,
                               const specified::CursorPredefined &) noexcept
    {
      return IterationStatus::Continue;
    }
  };

  /// @brief Each image followed by a comma, then the keyword.
  template <>
  struct Serialiser<specified::Cursor>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::Cursor &value) noexcept;
  };

  // Instantiated in Cursor.cpp, with the serialisation and visitation of the types it holds.
  extern template class TypedValue<specified::Cursor>;
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CursorImage, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::Cursor, 2)
