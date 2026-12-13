#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

// <position-area> = [
//     [ left | center | right | span-left | span-right
//     | x-start | x-end | span-x-start | span-x-end
//     | self-x-start | self-x-end | span-self-x-start | span-self-x-end
//     | span-all ]
//     ||
//     [ top | center | bottom | span-top | span-bottom
//     | y-start | y-end | span-y-start | span-y-end
//     | self-y-start | self-y-end | span-self-y-start | span-self-y-end
//     | span-all ]
//   |
//     [ block-start | center | block-end | span-block-start | span-block-end | span-all ]
//     ||
//     [ inline-start | center | inline-end | span-inline-start | span-inline-end
//     | span-all ]
//   |
//     [ self-block-start | center | self-block-end | span-self-block-start
//     | span-self-block-end | span-all ]
//     ||
//     [ self-inline-start | center | self-inline-end | span-self-inline-start
//     | span-self-inline-end | span-all ]
//   |
//     [ start | center | end | span-start | span-end | span-all ]{1,2}
//   |
//     [ self-start | center | self-end | span-self-start | span-self-end | span-all ]{1,2}
//   ]
// https://drafts.csswg.org/css-anchor-position-1/#typedef-position-area

namespace krys::web::css::specified
{
  /// @brief A keyword for the horizontal axis.
  struct PhysicalAreaX : OneOf<keywords::Left, keywords::Center, keywords::Right, keywords::SpanLeft,
                               keywords::SpanRight, keywords::XStart, keywords::XEnd, keywords::SpanXStart,
                               keywords::SpanXEnd, keywords::SelfXStart, keywords::SelfXEnd,
                               keywords::SpanSelfXStart, keywords::SpanSelfXEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };

  /// @brief A keyword for the vertical axis.
  struct PhysicalAreaY : OneOf<keywords::Top, keywords::Center, keywords::Bottom, keywords::SpanTop,
                               keywords::SpanBottom, keywords::YStart, keywords::YEnd, keywords::SpanYStart,
                               keywords::SpanYEnd, keywords::SelfYStart, keywords::SelfYEnd,
                               keywords::SpanSelfYStart, keywords::SpanSelfYEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };

  /// @brief A keyword for the containing block's block axis.
  struct LogicalAreaBlock : OneOf<keywords::BlockStart, keywords::Center, keywords::BlockEnd,
                                  keywords::SpanBlockStart, keywords::SpanBlockEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };

  /// @brief A keyword for the containing block's inline axis.
  struct LogicalAreaInline : OneOf<keywords::InlineStart, keywords::Center, keywords::InlineEnd,
                                   keywords::SpanInlineStart, keywords::SpanInlineEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };

  /// @brief A keyword for the box's own block axis.
  struct SelfLogicalAreaBlock
      : OneOf<keywords::SelfBlockStart, keywords::Center, keywords::SelfBlockEnd,
              keywords::SpanSelfBlockStart, keywords::SpanSelfBlockEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };

  /// @brief A keyword for the box's own inline axis.
  struct SelfLogicalAreaInline
      : OneOf<keywords::SelfInlineStart, keywords::Center, keywords::SelfInlineEnd,
              keywords::SpanSelfInlineStart, keywords::SpanSelfInlineEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };

  /// @brief A keyword for the block axis if it's first and the inline axis if it's second, of the containing
  /// block.
  struct AmbiguousAreaKeyword : OneOf<keywords::Start, keywords::Center, keywords::End, keywords::SpanStart,
                                      keywords::SpanEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };

  /// @brief A keyword for the block axis if it's first and the inline axis if it's second, of the box itself.
  struct SelfAmbiguousAreaKeyword : OneOf<keywords::SelfStart, keywords::Center, keywords::SelfEnd,
                                          keywords::SpanSelfStart, keywords::SpanSelfEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };

  /// @brief An area given by physical axes.
  struct PhysicalArea : AnyOf<PhysicalAreaX, PhysicalAreaY>
  {
    using AnyOf::AnyOf;

    KRYS_NODISCARD constexpr const Maybe<PhysicalAreaX> &X() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD constexpr const Maybe<PhysicalAreaY> &Y() const noexcept
    {
      return Get<1>();
    }
  };

  /// @brief An area given by the containing block's logical axes.
  struct LogicalArea : AnyOf<LogicalAreaBlock, LogicalAreaInline>
  {
    using AnyOf::AnyOf;

    KRYS_NODISCARD constexpr const Maybe<LogicalAreaBlock> &Block() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD constexpr const Maybe<LogicalAreaInline> &Inline() const noexcept
    {
      return Get<1>();
    }
  };

  /// @brief An area given by the box's own logical axes.
  struct SelfLogicalArea : AnyOf<SelfLogicalAreaBlock, SelfLogicalAreaInline>
  {
    using AnyOf::AnyOf;

    KRYS_NODISCARD constexpr const Maybe<SelfLogicalAreaBlock> &Block() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD constexpr const Maybe<SelfLogicalAreaInline> &Inline() const noexcept
    {
      return Get<1>();
    }
  };

  /// @brief An area given by keywords whose axes are their order: block, then inline.
  struct AmbiguousArea : Sequence<AmbiguousAreaKeyword, Maybe<AmbiguousAreaKeyword>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD constexpr const AmbiguousAreaKeyword &First() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD constexpr const Maybe<AmbiguousAreaKeyword> &Second() const noexcept
    {
      return Get<1>();
    }
  };

  /// @brief An area given by self- keywords whose axes are their order: block, then inline.
  struct SelfAmbiguousArea : Sequence<SelfAmbiguousAreaKeyword, Maybe<SelfAmbiguousAreaKeyword>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD constexpr const SelfAmbiguousAreaKeyword &First() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD constexpr const Maybe<SelfAmbiguousAreaKeyword> &Second() const noexcept
    {
      return Get<1>();
    }
  };

  /// @brief A `<position-area>`: one or two keywords naming the area of the position-area grid that the box
  /// is put in. `center` and `span-all` belong to every alternative; a value of only those is ambiguous.
  struct PositionAreaValue
      : OneOf<AmbiguousArea, PhysicalArea, LogicalArea, SelfLogicalArea, SelfAmbiguousArea>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  /// @brief Parses the alternative that its keywords other than `center` and `span-all` belong to; those
  /// two then fill whichever of its axes are left. A value of only those two is an `AmbiguousArea`.
  template <>
  struct Parse<specified::PositionAreaValue>
  {
    KRYS_NODISCARD Maybe<specified::PositionAreaValue> operator()(TokenRange &, PropertyParserState &,
                                                                  const NumberParsingOptions &) noexcept;
  };

  /// @brief The shortest serialisation: `span-all` beside a keyword explicit about its axis, and a keyword
  /// given twice, are left out.
  template <>
  struct Serialise<specified::PhysicalArea>
  {
    void operator()(StringBuilder &, const specified::PhysicalArea &) noexcept;
  };

  /// @copydoc Serialise<specified::PhysicalArea>
  template <>
  struct Serialise<specified::LogicalArea>
  {
    void operator()(StringBuilder &, const specified::LogicalArea &) noexcept;
  };

  /// @copydoc Serialise<specified::PhysicalArea>
  template <>
  struct Serialise<specified::SelfLogicalArea>
  {
    void operator()(StringBuilder &, const specified::SelfLogicalArea &) noexcept;
  };

  /// @brief The shortest serialisation: a keyword given twice is left out.
  template <>
  struct Serialise<specified::AmbiguousArea>
  {
    void operator()(StringBuilder &, const specified::AmbiguousArea &) noexcept;
  };

  /// @copydoc Serialise<specified::AmbiguousArea>
  template <>
  struct Serialise<specified::SelfAmbiguousArea>
  {
    void operator()(StringBuilder &, const specified::SelfAmbiguousArea &) noexcept;
  };
}
