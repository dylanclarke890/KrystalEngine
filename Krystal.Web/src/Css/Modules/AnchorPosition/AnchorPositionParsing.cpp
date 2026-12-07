/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Igalia S.L.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/AnchorPosition/AnchorPositionParsing.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/AnchorNames.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/NameScope.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionAnchor.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionArea.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionVisibility.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"

namespace krys::web::css::parse_property
{
  // <position-area> syntax, rewritten for expository purpose:
  //
  // <position-area> =
  //   [ <physical-area>
  //   | <logical-area> | <self-logical-area>
  //   | <ambiguous-logical-area> | <self-ambiguous-logical-area> ]
  //
  // // Keywords that doesn't depend on an axis. That is, the result is the same,
  // // no matter which axis is used.
  // <axisless-keyword> = [ center | span-all ]
  //
  // // Keywords that refer to a physical axis.
  // <physical-area> = [ <physical-area-x> || <physical-area-y> ]
  // <physical-area-x> =
  //   [ left | right | span-left | span-right
  //   | x-start | x-end | span-x-start | span-x-end
  //   | x-self-start | x-self-end | span-x-self-start | span-x-self-end ] | <axisless-keyword>
  // <physical-area-y> =
  //   [ top | bottom | span-top | span-bottom
  //   | y-start | y-end | span-y-start | span-y-end
  //   | y-self-start | y-self-end | span-y-self-start | span-y-self-end ] | <axisless-keyword>
  //
  // // Keywords that refer to an explicit logical (block/inline) axis. The axis is
  // // resolved using the containing block's writing mode.
  // <logical-area> = [ <logical-area-block> || <logical-area-inline> ]
  // <logical-area-block> =
  //   [ block-start | block-end | span-block-start | span-block-end ] | <axisless-keyword>
  // <logical-area-inline> =
  //   [ inline-start | inline-end | span-inline-start | span-inline-end ] | <axisless-keyword>
  //
  // // Keywords that refer to an explicit logical (block/inline) axis. The axis is
  // // resolved using the element's own writing mode.
  // <self-logical-area> = [ <self-logical-area-block> || <self-logical-area-inline> ]
  // <self-logical-area-block> =
  //   [ self-block-start | self-block-end | span-self-block-start | span-self-block-end ] |
  //   <axisless-keyword>
  // <self-logical-area-inline> =
  //   [ self-inline-start | self-inline-end | span-self-inline-start | span-self-inline-end ] |
  //   <axisless-keyword>
  //
  // // Similar to <logical-area>, but the axis is ambiguous (can be block or inline)
  // // and must be resolved.
  // <ambiguous-logical-area> = <ambiguous-logical-area-keyword>{1, 2}
  // <ambiguous-logical-area-keyword> = [ start | end | span-start | span-end ] | <axisless-keyword>
  //
  // // Similar to <self-logical-area> but the axis is ambiguous.
  // <self-ambiguous-logical-area> = <self-ambiguous-logical-area-keyword>{1, 2}
  // <self-ambiguous-logical-area-keyword> = [ self-start | self-end | span-self-start | span-self-end ] |
  // <axisless-keyword>

  namespace
  {
    enum class KeywordType : uint8
    {
      // <physical-area-x>
      PhysicalX,
      // <physical-area-y>
      PhysicalY,

      // <logical-area-block>
      LogicalBlock,
      // <self-logical-area-block>
      SelfLogicalBlock,

      // <logical-area-inline>
      LogicalInline,
      // <self-logical-area-inline>
      SelfLogicalInline,

      // <ambiguous-position-area>
      Ambiguous,
      // <self-ambiguous-position-area>
      SelfAmbiguous,

      // <axisless-keyword>
      Axisless,
    };

    KRYS_NODISCARD Maybe<KeywordType> GetKeywordType(ValueId id) noexcept
    {
      switch (id)
      {
        case ValueId::Left:
        case ValueId::Right:
        case ValueId::SpanLeft:
        case ValueId::SpanRight:
        case ValueId::XStart:
        case ValueId::XEnd:
        case ValueId::SpanXStart:
        case ValueId::SpanXEnd:
        case ValueId::SelfXStart:
        case ValueId::SelfXEnd:
        case ValueId::SpanSelfXStart:
        case ValueId::SpanSelfXEnd:
        {
          return KeywordType::PhysicalX;
        }
        case ValueId::Top:
        case ValueId::Bottom:
        case ValueId::SpanTop:
        case ValueId::SpanBottom:
        case ValueId::YStart:
        case ValueId::YEnd:
        case ValueId::SpanYStart:
        case ValueId::SpanYEnd:
        case ValueId::SelfYStart:
        case ValueId::SelfYEnd:
        case ValueId::SpanSelfYStart:
        case ValueId::SpanSelfYEnd:
        {
          return KeywordType::PhysicalY;
        }
        case ValueId::BlockStart:
        case ValueId::BlockEnd:
        case ValueId::SpanBlockStart:
        case ValueId::SpanBlockEnd:
        {
          return KeywordType::LogicalBlock;
        }
        case ValueId::InlineStart:
        case ValueId::InlineEnd:
        case ValueId::SpanInlineStart:
        case ValueId::SpanInlineEnd:
        {
          return KeywordType::LogicalInline;
        }
        case ValueId::SelfBlockStart:
        case ValueId::SelfBlockEnd:
        case ValueId::SpanSelfBlockStart:
        case ValueId::SpanSelfBlockEnd:
        {
          return KeywordType::SelfLogicalBlock;
        }
        case ValueId::SelfInlineStart:
        case ValueId::SelfInlineEnd:
        case ValueId::SpanSelfInlineStart:
        case ValueId::SpanSelfInlineEnd:
        {
          return KeywordType::SelfLogicalInline;
        }
        case ValueId::Start:
        case ValueId::End:
        case ValueId::SpanStart:
        case ValueId::SpanEnd:
        {
          return KeywordType::Ambiguous;
        }
        case ValueId::SelfStart:
        case ValueId::SelfEnd:
        case ValueId::SpanSelfStart:
        case ValueId::SpanSelfEnd:
        {
          return KeywordType::SelfAmbiguous;
        }
        case ValueId::Center:
        case ValueId::SpanAll:
        {
          return KeywordType::Axisless;
        }
        default:
        {
          return {};
        }
      }
    }

    // Check if the two keyword types are compatible with each other. For example,
    // <physical-area-x> must go with <physical-area-y> or <axisless-keyword>
    KRYS_NODISCARD bool AreTypesCompatible(KeywordType dim1Type, KeywordType dim2Type) noexcept
    {
      switch (dim1Type)
      {
        case KeywordType::PhysicalX:
        {
          return (dim2Type == KeywordType::PhysicalY || dim2Type == KeywordType::Axisless);
        }
        case KeywordType::PhysicalY:
        {
          return (dim2Type == KeywordType::PhysicalX || dim2Type == KeywordType::Axisless);
        }
        case KeywordType::LogicalBlock:
        {
          return (dim2Type == KeywordType::LogicalInline || dim2Type == KeywordType::Axisless);
        }
        case KeywordType::LogicalInline:
        {
          return (dim2Type == KeywordType::LogicalBlock || dim2Type == KeywordType::Axisless);
        }
        case KeywordType::SelfLogicalBlock:
        {
          return (dim2Type == KeywordType::SelfLogicalInline || dim2Type == KeywordType::Axisless);
        }
        case KeywordType::SelfLogicalInline:
        {
          return (dim2Type == KeywordType::SelfLogicalBlock || dim2Type == KeywordType::Axisless);
        }
        case KeywordType::Ambiguous:
        {
          return (dim2Type == KeywordType::Ambiguous || dim2Type == KeywordType::Axisless);
        }
        case KeywordType::SelfAmbiguous:
        {
          return (dim2Type == KeywordType::SelfAmbiguous || dim2Type == KeywordType::Axisless);
        }
        case KeywordType::Axisless:
        {
          return true;
        }
      }

      krys_debug_assert(false);
      return false;
    }

    // Check if a keyword type is explicit about its axis.
    KRYS_NODISCARD bool IsTypeAxisExplicit(KeywordType type) noexcept
    {
      switch (type)
      {
        case KeywordType::PhysicalX:
        case KeywordType::PhysicalY:
        case KeywordType::LogicalBlock:
        case KeywordType::SelfLogicalBlock:
        case KeywordType::LogicalInline:
        case KeywordType::SelfLogicalInline:
        {
          return true;
        }
        default:
        {
          return false;
        }
      }
    }

    // Check if a keyword type refers to the X or block axis.
    KRYS_NODISCARD bool IsTypeBlockOrXAxis(KeywordType type) noexcept
    {
      switch (type)
      {
        case KeywordType::PhysicalX:
        case KeywordType::LogicalBlock:
        case KeywordType::SelfLogicalBlock:
        {
          return true;
        }
        default:
        {
          return false;
        }
      }
    }

    // Check if a keyword type refers to the Y or inline axis.
    KRYS_NODISCARD bool IsTypeInlineOrYAxis(KeywordType type) noexcept
    {
      switch (type)
      {
        case KeywordType::PhysicalY:
        case KeywordType::LogicalInline:
        case KeywordType::SelfLogicalInline:
        {
          return true;
        }
        default:
        {
          return false;
        }
      }
    }

    KRYS_NODISCARD ValueId MakeAmbiguous(ValueId dim) noexcept
    {
      switch (dim)
      {
        case ValueId::BlockStart:          return ValueId::Start;
        case ValueId::SpanBlockStart:      return ValueId::SpanStart;
        case ValueId::SelfBlockStart:      return ValueId::SelfStart;
        case ValueId::SpanSelfBlockStart:  return ValueId::SpanSelfStart;

        case ValueId::BlockEnd:            return ValueId::End;
        case ValueId::SpanBlockEnd:        return ValueId::SpanEnd;
        case ValueId::SelfBlockEnd:        return ValueId::SelfEnd;
        case ValueId::SpanSelfBlockEnd:    return ValueId::SpanSelfEnd;

        case ValueId::InlineStart:         return ValueId::Start;
        case ValueId::SpanInlineStart:     return ValueId::SpanStart;
        case ValueId::SelfInlineStart:     return ValueId::SelfStart;
        case ValueId::SpanSelfInlineStart: return ValueId::SpanSelfStart;

        case ValueId::InlineEnd:           return ValueId::End;
        case ValueId::SpanInlineEnd:       return ValueId::SpanEnd;
        case ValueId::SelfInlineEnd:       return ValueId::SelfEnd;
        case ValueId::SpanSelfInlineEnd:   return ValueId::SpanSelfEnd;

        case ValueId::Center:              return ValueId::Center;

        default:
        {
          krys_debug_assert(false);
          return dim;
        }
      }
    }
  }

  Maybe<css::specified::PositionAreaKeywords>
    MinimalPositionAreaKeywords(ValueId dimension1, ValueId dimension2, ValueType context) noexcept
  {
    auto maybeDim1Type = GetKeywordType(dimension1);
    if (!maybeDim1Type)
    {
      return null;
    }

    auto maybeDim2Type = GetKeywordType(dimension2);
    if (!maybeDim2Type)
    {
      return null;
    }

    auto dim1Type = *maybeDim1Type;
    auto dim2Type = *maybeDim2Type;
    if (!AreTypesCompatible(dim1Type, dim2Type))
    {
      return null;
    }

    if (dimension1 == ValueId::SpanAll && IsTypeAxisExplicit(dim2Type))
    {
      return css::specified::PositionAreaKeywords {.First = {dimension2}};
    }

    if (IsTypeAxisExplicit(dim1Type) && dimension2 == ValueId::SpanAll)
    {
      return css::specified::PositionAreaKeywords {.First = {dimension1}};
    }

    // Ensure the X/block axis keyword goes first in the pair.
    if (IsTypeInlineOrYAxis(dim1Type) || IsTypeBlockOrXAxis(dim2Type))
    {
      std::swap(dimension1, dimension2);
      std::swap(dim1Type, dim2Type);
    }

    if (context == ValueType::Computed)
    {
      // If one keyword is on the block axis and the other keyword is on the inline axis,
      // strip the block-/inline- prefix on the keywords.
      // e.g "block-start inline-end" is equivalent to "start end".
      // See https://drafts.csswg.org/css-anchor-position-1/#position-area-computed
      if ((dim1Type == KeywordType::LogicalBlock
           && (dim2Type == KeywordType::LogicalInline || dim2Type == KeywordType::Axisless))
          || (dim1Type == KeywordType::SelfLogicalBlock
              && (dim2Type == KeywordType::SelfLogicalInline || dim2Type == KeywordType::Axisless))
          || (dim1Type == KeywordType::Axisless
              && (dim2Type == KeywordType::LogicalInline || dim2Type == KeywordType::SelfLogicalInline)))
      {
        dimension1 = MakeAmbiguous(dimension1);
        dimension2 = MakeAmbiguous(dimension2);
      }
    }

    // The same keyword twice is one.
    if (dimension1 == dimension2)
    {
      return css::specified::PositionAreaKeywords {.First = {dimension1}};
    }
    return css::specified::PositionAreaKeywords {.First = {dimension1},
                                                 .Second = css::specified::PositionAreaKeyword {dimension2}};
  }

  RefPtr<Value> ConsumePositionArea(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // <'position-area'> = none | <position-area>
    // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-area

    auto maybeDim1 = ConsumeIdentRaw(tokens);
    if (!maybeDim1)
    {
      return nullptr;
    }

    using css::specified::PositionArea;
    auto dim1 = *maybeDim1;
    if (dim1 == ValueId::None)
    {
      return TypedValue<PositionArea>::Create(PositionArea {keywords::None {}});
    }

    auto maybeDim2 = ConsumeIdentRaw(tokens);
    if (!maybeDim2)
    {
      if (!GetKeywordType(dim1))
      {
        return nullptr;
      }

      return TypedValue<PositionArea>::Create(
        PositionArea {css::specified::PositionAreaKeywords {.First = {dim1}}});
    }

    auto area = MinimalPositionAreaKeywords(dim1, *maybeDim2, ValueType::Specified);
    if (!area)
    {
      return nullptr;
    }
    return TypedValue<PositionArea>::Create(PositionArea {krys::move(*area)});
  }

  bool ConsumePositionTryShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                   PropertyParserResult &result) noexcept
  {
    auto order = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::PositionTryOrder, state);
    auto fallbacks =
      PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::PositionTryFallbacks, state);
    if (!fallbacks)
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::PositionTryOrder, krys::move(order));
    result.AddPropertyForCurrentShorthand(state, PropertyId::PositionTryFallbacks, krys::move(fallbacks));
    return tokens.IsAtEnd();
  }

  RefPtr<Value> ConsumeNameScope(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::NameScope;
    if (auto keyword = MetaConsumer<keywords::None, keywords::All>::Consume(tokens, state))
    {
      return krys::SwitchOn(*keyword, [](auto keyword) -> RefPtr<Value>
                            { return TypedValue<NameScope>::Create(NameScope {keyword}); });
    }

    CommaSeparatedList<CustomIdentifier> names;
    do
    {
      auto name = ConsumeDashedIdentRaw(tokens);
      if (!name)
      {
        return nullptr;
      }
      names.Value.push_back(CustomIdentifier {CSSOMStringAtom {*name}});
    } while (ConsumeComma(tokens));
    return TypedValue<NameScope>::Create(NameScope {krys::move(names)});
  }

  RefPtr<Value> ConsumeAnchorName(TokenRange &tokens, PropertyParserState &) noexcept
  {
    using css::specified::AnchorNames;
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<AnchorNames>::Create(AnchorNames {keywords::None {}});
    }

    CommaSeparatedList<CustomIdentifier> names;
    do
    {
      auto name = ConsumeDashedIdentRaw(tokens);
      if (!name)
      {
        return nullptr;
      }
      names.Value.push_back(CustomIdentifier {CSSOMStringAtom {*name}});
    } while (ConsumeComma(tokens));
    return TypedValue<AnchorNames>::Create(AnchorNames {krys::move(names)});
  }

  RefPtr<Value> ConsumePositionAnchor(TokenRange &tokens, PropertyParserState &) noexcept
  {
    using css::specified::PositionAnchor;
    if (ConsumeIdentRaw<ValueId::Auto>(tokens))
    {
      return TypedValue<PositionAnchor>::Create(PositionAnchor {keywords::Auto {}});
    }
    if (auto name = ConsumeDashedIdentRaw(tokens))
    {
      return TypedValue<PositionAnchor>::Create(PositionAnchor {CustomIdentifier {CSSOMStringAtom {*name}}});
    }
    return nullptr;
  }
}

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumePositionVisibility(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::PositionVisibility;
    if (ConsumeIdentRaw<ValueId::Always>(tokens))
    {
      return TypedValue<PositionVisibility>::Create(PositionVisibility {keywords::Always {}});
    }

    css::specified::PositionVisibilityKeywords combination;
    if (!ConsumeAnyOrder(tokens, state, combination.AnchorsValid, combination.AnchorsVisible,
                         combination.NoOverflow))
    {
      return nullptr;
    }
    return TypedValue<PositionVisibility>::Create(PositionVisibility {krys::move(combination)});
  }
}
