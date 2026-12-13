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

#include "Krystal.Web/Css/AnchorPosition/Specified/PositionAreaKeywords.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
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

    KRYS_NODISCARD Maybe<KeywordType> GetKeywordType(KeywordId id) noexcept
    {
      switch (id)
      {
        case KeywordId::Left:
        case KeywordId::Right:
        case KeywordId::SpanLeft:
        case KeywordId::SpanRight:
        case KeywordId::XStart:
        case KeywordId::XEnd:
        case KeywordId::SpanXStart:
        case KeywordId::SpanXEnd:
        case KeywordId::SelfXStart:
        case KeywordId::SelfXEnd:
        case KeywordId::SpanSelfXStart:
        case KeywordId::SpanSelfXEnd:
        {
          return KeywordType::PhysicalX;
        }
        case KeywordId::Top:
        case KeywordId::Bottom:
        case KeywordId::SpanTop:
        case KeywordId::SpanBottom:
        case KeywordId::YStart:
        case KeywordId::YEnd:
        case KeywordId::SpanYStart:
        case KeywordId::SpanYEnd:
        case KeywordId::SelfYStart:
        case KeywordId::SelfYEnd:
        case KeywordId::SpanSelfYStart:
        case KeywordId::SpanSelfYEnd:
        {
          return KeywordType::PhysicalY;
        }
        case KeywordId::BlockStart:
        case KeywordId::BlockEnd:
        case KeywordId::SpanBlockStart:
        case KeywordId::SpanBlockEnd:
        {
          return KeywordType::LogicalBlock;
        }
        case KeywordId::InlineStart:
        case KeywordId::InlineEnd:
        case KeywordId::SpanInlineStart:
        case KeywordId::SpanInlineEnd:
        {
          return KeywordType::LogicalInline;
        }
        case KeywordId::SelfBlockStart:
        case KeywordId::SelfBlockEnd:
        case KeywordId::SpanSelfBlockStart:
        case KeywordId::SpanSelfBlockEnd:
        {
          return KeywordType::SelfLogicalBlock;
        }
        case KeywordId::SelfInlineStart:
        case KeywordId::SelfInlineEnd:
        case KeywordId::SpanSelfInlineStart:
        case KeywordId::SpanSelfInlineEnd:
        {
          return KeywordType::SelfLogicalInline;
        }
        case KeywordId::Start:
        case KeywordId::End:
        case KeywordId::SpanStart:
        case KeywordId::SpanEnd:
        {
          return KeywordType::Ambiguous;
        }
        case KeywordId::SelfStart:
        case KeywordId::SelfEnd:
        case KeywordId::SpanSelfStart:
        case KeywordId::SpanSelfEnd:
        {
          return KeywordType::SelfAmbiguous;
        }
        case KeywordId::Center:
        case KeywordId::SpanAll:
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

    KRYS_NODISCARD KeywordId MakeAmbiguous(KeywordId dim) noexcept
    {
      switch (dim)
      {
        case KeywordId::BlockStart:          return KeywordId::Start;
        case KeywordId::SpanBlockStart:      return KeywordId::SpanStart;
        case KeywordId::SelfBlockStart:      return KeywordId::SelfStart;
        case KeywordId::SpanSelfBlockStart:  return KeywordId::SpanSelfStart;

        case KeywordId::BlockEnd:            return KeywordId::End;
        case KeywordId::SpanBlockEnd:        return KeywordId::SpanEnd;
        case KeywordId::SelfBlockEnd:        return KeywordId::SelfEnd;
        case KeywordId::SpanSelfBlockEnd:    return KeywordId::SpanSelfEnd;

        case KeywordId::InlineStart:         return KeywordId::Start;
        case KeywordId::SpanInlineStart:     return KeywordId::SpanStart;
        case KeywordId::SelfInlineStart:     return KeywordId::SelfStart;
        case KeywordId::SpanSelfInlineStart: return KeywordId::SpanSelfStart;

        case KeywordId::InlineEnd:           return KeywordId::End;
        case KeywordId::SpanInlineEnd:       return KeywordId::SpanEnd;
        case KeywordId::SelfInlineEnd:       return KeywordId::SelfEnd;
        case KeywordId::SpanSelfInlineEnd:   return KeywordId::SpanSelfEnd;

        case KeywordId::Center:              return KeywordId::Center;

        default:
        {
          krys_debug_assert(false);
          return dim;
        }
      }
    }
  }

  Maybe<PositionAreaKeywords> MinimalPositionAreaKeywords(KeywordId dimension1, KeywordId dimension2,
                                                          PositionAreaValueType context) noexcept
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

    if (dimension1 == KeywordId::SpanAll && IsTypeAxisExplicit(dim2Type))
    {
      return PositionAreaKeywords {PositionAreaKeyword {dimension2}, null};
    }

    if (IsTypeAxisExplicit(dim1Type) && dimension2 == KeywordId::SpanAll)
    {
      return PositionAreaKeywords {PositionAreaKeyword {dimension1}, null};
    }

    // Ensure the X/block axis keyword goes first in the pair.
    if (IsTypeInlineOrYAxis(dim1Type) || IsTypeBlockOrXAxis(dim2Type))
    {
      std::swap(dimension1, dimension2);
      std::swap(dim1Type, dim2Type);
    }

    if (context == PositionAreaValueType::Computed)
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
      return PositionAreaKeywords {PositionAreaKeyword {dimension1}, null};
    }
    return PositionAreaKeywords {PositionAreaKeyword {dimension1}, PositionAreaKeyword {dimension2}};
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::PositionAreaKeywords>
    Parse<specified::PositionAreaKeywords>::operator()(TokenRange &tokens, PropertyParserState &,
                                                       const NumberParsingOptions &) noexcept
  {
    auto copy = tokens;
    auto first = parse_property::ConsumeIdent(copy);
    if (!first || !specified::GetKeywordType(*first))
    {
      return null;
    }

    Maybe<specified::PositionAreaKeywords> area {
      specified::PositionAreaKeywords {specified::PositionAreaKeyword {*first}, null}};
    if (auto second = parse_property::ConsumeIdent(copy))
    {
      area =
        specified::MinimalPositionAreaKeywords(*first, *second, specified::PositionAreaValueType::Specified);
      if (!area)
      {
        return null;
      }
    }

    tokens = copy;
    return area;
  }
}
