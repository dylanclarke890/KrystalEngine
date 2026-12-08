#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include <utility>

namespace krys::web::css
{
  /// @brief Whether @p T is a keyword.
  template <typename T>
  constexpr inline bool IsKeywordConstant = false;

  template <ValueId C>
  constexpr inline bool IsKeywordConstant<KeywordValueConstant<C>> = true;

  /// @brief Whether @p T is a variant of keywords.
  template <typename T>
  constexpr inline bool IsKeywordVariant = false;

  template <typename... Ts>
  constexpr inline bool IsKeywordVariant<Variant<Ts...>> = (IsKeywordConstant<Ts> && ...);

  /// @brief Whether the variant @p V has the alternative @p T.
  template <typename V, typename T>
  constexpr inline bool HasAlternative = false;

  template <typename... Ts, typename T>
  constexpr inline bool HasAlternative<Variant<Ts...>, T> = (SameType<Ts, T> || ...);

  /// @brief The alternative of the keyword variant @p V that is @p keyword, if it has one.
  template <typename V>
  requires IsKeywordVariant<V>
  KRYS_NODISCARD constexpr Maybe<V> KeywordAlternative(ValueId keyword) noexcept
  {
    Maybe<V> result;
    [&]<size_t... I>(std::index_sequence<I...>)
    {
      (void)((std::variant_alternative_t<I, V>::Value == keyword
                ? (result = V {std::variant_alternative_t<I, V> {}}, true)
                : false)
             || ...);
    }(std::make_index_sequence<std::variant_size_v<V>> {});
    return result;
  }

  /// @brief The keyword @p value holds.
  template <typename V>
  requires IsKeywordVariant<V>
  KRYS_NODISCARD constexpr ValueId KeywordOf(const V &value) noexcept
  {
    return krys::SwitchOn(value, [](auto keyword) { return keyword.Value; });
  }
}

namespace krys::web::css::specified
{
  // <overflow-position> = unsafe | safe
  // https://drafts.csswg.org/css-align/#typedef-overflow-position
  using OverflowPosition = Variant<keywords::Unsafe, keywords::Safe>;

  // <baseline-position> = [ first | last ]? && baseline
  // https://drafts.csswg.org/css-align/#typedef-baseline-position
  /// @brief `first baseline` is `baseline`.
  struct BaselinePosition
  {
    Maybe<keywords::Last> Last;
    keywords::Baseline Baseline;

    KRYS_NODISCARD bool operator==(const BaselinePosition &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const BaselinePosition &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Last;
    }
    else if constexpr (I == 1)
    {
      return value.Baseline;
    }
  }

  // <content-distribution> = space-between | space-around | space-evenly | stretch
  // https://drafts.csswg.org/css-align/#typedef-content-distribution
  using ContentDistribution =
    Variant<keywords::SpaceBetween, keywords::SpaceAround, keywords::SpaceEvenly, keywords::Stretch>;

  // <content-position> = center | start | end | flex-start | flex-end
  // https://drafts.csswg.org/css-align/#typedef-content-position
  using ContentPosition =
    Variant<keywords::Center, keywords::Start, keywords::End, keywords::FlexStart, keywords::FlexEnd>;

  // [ <content-position> | left | right ]
  using ContentPositionOrLeftRight =
    Variant<keywords::Center, keywords::Start, keywords::End, keywords::FlexStart, keywords::FlexEnd,
            keywords::Left, keywords::Right>;

  // <self-position> = center | start | end | self-start | self-end | flex-start | flex-end, and anchor-center
  // https://drafts.csswg.org/css-align/#typedef-self-position
  // https://drafts.csswg.org/css-anchor-position-1/#valdef-justify-self-anchor-center
  using SelfPosition =
    Variant<keywords::Center, keywords::Start, keywords::End, keywords::SelfStart, keywords::SelfEnd,
            keywords::FlexStart, keywords::FlexEnd, keywords::AnchorCenter>;

  // [ <self-position> | left | right ]
  using SelfPositionOrLeftRight =
    Variant<keywords::Center, keywords::Start, keywords::End, keywords::SelfStart, keywords::SelfEnd,
            keywords::FlexStart, keywords::FlexEnd, keywords::AnchorCenter, keywords::Left, keywords::Right>;

  /// @brief `<overflow-position>? P`.
  template <typename P>
  struct PositionWithOverflow
  {
    using PositionType = P;

    Maybe<OverflowPosition> Overflow;
    P Position;

    KRYS_NODISCARD bool operator==(const PositionWithOverflow &) const noexcept = default;
  };

  template <size_t I, typename P>
  KRYS_NODISCARD const auto &get(const PositionWithOverflow<P> &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Overflow;
    }
    else if constexpr (I == 1)
    {
      return value.Position;
    }
  }

  using ContentPositionWithOverflow = PositionWithOverflow<ContentPosition>;
  using ContentPositionOrLeftRightWithOverflow = PositionWithOverflow<ContentPositionOrLeftRight>;
  using SelfPositionWithOverflow = PositionWithOverflow<SelfPosition>;
  using SelfPositionOrLeftRightWithOverflow = PositionWithOverflow<SelfPositionOrLeftRight>;

  // left | right | center
  using LegacyPosition = Variant<keywords::Left, keywords::Right, keywords::Center>;

  // legacy | legacy && [ left | right | center ]
  /// @brief Serialises `legacy` first.
  struct LegacyAlignment
  {
    keywords::Legacy Legacy;
    Maybe<LegacyPosition> Position;

    KRYS_NODISCARD bool operator==(const LegacyAlignment &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const LegacyAlignment &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Legacy;
    }
    else if constexpr (I == 1)
    {
      return value.Position;
    }
  }

  // <'align-content'> = normal | <baseline-position> | <content-distribution> | <overflow-position>?
  //                     <content-position>
  // https://drafts.csswg.org/css-align/#propdef-align-content
  struct AlignContent
  {
    using Positioned = ContentPositionWithOverflow;

    Variant<keywords::Normal, BaselinePosition, ContentDistribution, Positioned> Value;

    KRYS_NODISCARD bool operator==(const AlignContent &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(AlignContent, Value);

  // <'justify-content'> = normal | <content-distribution> | <overflow-position>? [ <content-position> | left
  // |
  //                       right ]
  // https://drafts.csswg.org/css-align/#propdef-justify-content
  struct JustifyContent
  {
    using Positioned = ContentPositionOrLeftRightWithOverflow;

    Variant<keywords::Normal, ContentDistribution, Positioned> Value;

    KRYS_NODISCARD bool operator==(const JustifyContent &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(JustifyContent, Value);

  // <'align-self'> = auto | normal | stretch | <baseline-position> | <overflow-position>? <self-position>
  // https://drafts.csswg.org/css-align/#propdef-align-self
  struct AlignSelf
  {
    using Positioned = SelfPositionWithOverflow;

    Variant<keywords::Auto, keywords::Normal, keywords::Stretch, BaselinePosition, Positioned> Value;

    KRYS_NODISCARD bool operator==(const AlignSelf &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(AlignSelf, Value);

  // <'justify-self'> = auto | normal | stretch | <baseline-position> | <overflow-position>? [ <self-position>
  // |
  //                    left | right ]
  // https://drafts.csswg.org/css-align/#propdef-justify-self
  struct JustifySelf
  {
    using Positioned = SelfPositionOrLeftRightWithOverflow;

    Variant<keywords::Auto, keywords::Normal, keywords::Stretch, BaselinePosition, Positioned> Value;

    KRYS_NODISCARD bool operator==(const JustifySelf &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(JustifySelf, Value);

  // <'align-items'> = normal | stretch | <baseline-position> | <overflow-position>? <self-position>
  // https://drafts.csswg.org/css-align/#propdef-align-items
  struct AlignItems
  {
    using Positioned = SelfPositionWithOverflow;

    Variant<keywords::Normal, keywords::Stretch, BaselinePosition, Positioned> Value;

    KRYS_NODISCARD bool operator==(const AlignItems &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(AlignItems, Value);

  // <'justify-items'> = normal | stretch | <baseline-position> | <overflow-position>? [ <self-position> |
  // left |
  //                     right ] | legacy | legacy && [ left | right | center ]
  // https://drafts.csswg.org/css-align/#propdef-justify-items
  struct JustifyItems
  {
    using Positioned = SelfPositionOrLeftRightWithOverflow;

    Variant<keywords::Normal, keywords::Stretch, BaselinePosition, Positioned, LegacyAlignment> Value;

    KRYS_NODISCARD bool operator==(const JustifyItems &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(JustifyItems, Value);
}

namespace krys::web::css
{
  template <>
  struct traits::Serialise<specified::BaselinePosition> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct traits::Serialise<specified::ContentPositionWithOverflow> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct traits::Serialise<specified::ContentPositionOrLeftRightWithOverflow>
      : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct traits::Serialise<specified::SelfPositionWithOverflow> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct traits::Serialise<specified::SelfPositionOrLeftRightWithOverflow>
      : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct traits::Serialise<specified::LegacyAlignment> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  // Instantiated in Alignment.cpp, with the serialisation and visitation of the types they hold.
  extern template struct SpecifiedType<specified::AlignContent>;
  extern template struct SpecifiedType<specified::JustifyContent>;
  extern template struct SpecifiedType<specified::AlignSelf>;
  extern template struct SpecifiedType<specified::JustifySelf>;
  extern template struct SpecifiedType<specified::AlignItems>;
  extern template struct SpecifiedType<specified::JustifyItems>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::BaselinePosition, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ContentPositionWithOverflow, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ContentPositionOrLeftRightWithOverflow, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::SelfPositionWithOverflow, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::SelfPositionOrLeftRightWithOverflow, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::LegacyAlignment, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::AlignContent);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::JustifyContent);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::AlignSelf);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::JustifySelf);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::AlignItems);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::JustifyItems);
