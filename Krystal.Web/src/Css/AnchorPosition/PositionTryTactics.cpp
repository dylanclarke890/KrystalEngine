/*
 * Copyright (C) 2024-2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/AnchorPosition/PositionTryTactics.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Align/Specified/AlignSelf.hpp"
#include "Krystal.Web/Css/Align/Specified/JustifySelf.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/AnchorPosition/Used/PositionArea.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Display/Used/Visibility.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Css/Resolution/StyleScope.hpp"
#include "Krystal.Web/Css/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordVariant.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Dom/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"
#include "Krystal.Web/Html/Interaction/PopoverData.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/FrameViewLayoutContext.hpp"
#include "Krystal.Web/Rendering/Fragmentation/RenderFragmentedFlow.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerCompositor.hpp"
#include "Krystal.Web/Rendering/PositionedLayoutConstraints.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include <algorithm>
#include <ranges>

namespace krys::web::css
{
  static PropertyId FlipHorizontal(PropertyId propertyID) noexcept
  {
    switch (propertyID)
    {
      case PropertyId::Left:        return PropertyId::Right;
      case PropertyId::Right:       return PropertyId::Left;
      case PropertyId::MarginLeft:  return PropertyId::MarginRight;
      case PropertyId::MarginRight: return PropertyId::MarginLeft;
      default:                      return propertyID;
    }
  }

  static PropertyId FlipVertical(PropertyId propertyID) noexcept
  {
    switch (propertyID)
    {
      case PropertyId::Top:          return PropertyId::Bottom;
      case PropertyId::Bottom:       return PropertyId::Top;
      case PropertyId::MarginTop:    return PropertyId::MarginBottom;
      case PropertyId::MarginBottom: return PropertyId::MarginTop;
      default:                       return propertyID;
    }
  }

  static PropertyId FlipStart(PropertyId propertyID, WritingMode writingMode) noexcept
  {
    auto logicalProperty = css::UnresolvePhysicalProperty(propertyID, writingMode);

    auto flippedLogical = [&]
    {
      switch (logicalProperty)
      {
        case PropertyId::InsetBlockStart:   return PropertyId::InsetInlineStart;
        case PropertyId::InsetBlockEnd:     return PropertyId::InsetInlineEnd;
        case PropertyId::BlockSize:         return PropertyId::InlineSize;
        case PropertyId::MinBlockSize:      return PropertyId::MinInlineSize;
        case PropertyId::MaxBlockSize:      return PropertyId::MaxInlineSize;
        case PropertyId::InsetInlineStart:  return PropertyId::InsetBlockStart;
        case PropertyId::InsetInlineEnd:    return PropertyId::InsetBlockEnd;
        case PropertyId::InlineSize:        return PropertyId::BlockSize;
        case PropertyId::MinInlineSize:     return PropertyId::MinBlockSize;
        case PropertyId::MaxInlineSize:     return PropertyId::MaxBlockSize;
        case PropertyId::MarginBlockStart:  return PropertyId::MarginInlineStart;
        case PropertyId::MarginBlockEnd:    return PropertyId::MarginInlineEnd;
        case PropertyId::MarginInlineStart: return PropertyId::MarginBlockStart;
        case PropertyId::MarginInlineEnd:   return PropertyId::MarginBlockEnd;
        case PropertyId::AlignSelf:         return PropertyId::JustifySelf;
        case PropertyId::JustifySelf:       return PropertyId::AlignSelf;
        default:                            return propertyID;
      }
    };
    return css::ResolveDirectionAwareProperty(flippedLogical(), writingMode);
  }

  PropertyId ResolvePositionTryFallbackProperty(PropertyId propertyID, WritingMode writingMode,
                                                const StyleBuilderPositionTryFallback &fallback) noexcept
  {
    krys_debug_assert(!css::IsLogicalPropertyGroupLogicalProperty(propertyID));

    for (auto tactic : fallback.Tactics)
    {
      switch (tactic)
      {
        case computed::PositionTryFallbackTactic::FlipInline:
          propertyID = writingMode.IsHorizontal() ? FlipHorizontal(propertyID) : FlipVertical(propertyID);
          break;
        case computed::PositionTryFallbackTactic::FlipBlock:
          propertyID = writingMode.IsHorizontal() ? FlipVertical(propertyID) : FlipHorizontal(propertyID);
          break;
        case computed::PositionTryFallbackTactic::FlipX: propertyID = FlipHorizontal(propertyID); break;
        case computed::PositionTryFallbackTactic::FlipY: propertyID = FlipVertical(propertyID); break;
        case computed::PositionTryFallbackTactic::FlipStart:
          propertyID = FlipStart(propertyID, writingMode);
          break;
      }
    }
    return propertyID;
  }

  KRYS_NODISCARD static KeywordId
    ResolvePositionTryFallbackValueForSelfPosition(PropertyId propertyID, KeywordId position,
                                                   WritingMode writingMode,
                                                   const StyleBuilderPositionTryFallback &fallback) noexcept
  {
    // Implements the bullet starting "For the self-alignment properties" from step 4 of
    // https://drafts.csswg.org/css-anchor-position-1/#swap-due-to-a-try-tactic.

    krys_debug_assert(propertyID == PropertyId::AlignSelf || propertyID == PropertyId::JustifySelf);

    auto flipSidedPosition = [](KeywordId position) -> KeywordId
    {
      // Swap to the "opposite" position if the current position is "sided".
      // If there is no opposite value, nothing is changed.
      switch (position)
      {
        case KeywordId::Start:     return KeywordId::End;
        case KeywordId::End:       return KeywordId::Start;
        case KeywordId::SelfStart: return KeywordId::SelfEnd;
        case KeywordId::SelfEnd:   return KeywordId::SelfStart;
        case KeywordId::FlowStart: return KeywordId::FlowEnd;
        case KeywordId::FlowEnd:   return KeywordId::FlowStart;
        case KeywordId::FlexStart: return KeywordId::FlexEnd;
        case KeywordId::FlexEnd:   return KeywordId::FlexStart;
        case KeywordId::Left:      return KeywordId::Right;
        case KeywordId::Right:     return KeywordId::Left;
        default:                   return position;
      }
    };

    auto flipStart = [](WritingMode writingMode, KeywordId position) -> KeywordId
    {
      // `justify-self` additionally takes `left`/`right`, `align-self` doesn't. When applying `flip-start`,
      // `justify-self` gets swapped with `align-self`. So if we're resolving `justify-self` (which later gets
      // swapped with `align-self`), and the position is `left`/`right`, resolve it to
      // `self-start`/`self-end`.
      switch (position)
      {
        case KeywordId::Left:  return writingMode.IsBidiLTR() ? KeywordId::SelfStart : KeywordId::SelfEnd;
        case KeywordId::Right: return writingMode.IsBidiLTR() ? KeywordId::SelfEnd : KeywordId::SelfStart;
        default:               return position;
      }
    };

    for (auto tactic : fallback.Tactics)
    {
      switch (tactic)
      {
        case computed::PositionTryFallbackTactic::FlipBlock:
          if (propertyID == PropertyId::AlignSelf)
          {
            position = flipSidedPosition(position);
          }
          break;
        case computed::PositionTryFallbackTactic::FlipInline:
          if (propertyID == PropertyId::JustifySelf)
          {
            position = flipSidedPosition(position);
          }
          break;
        case computed::PositionTryFallbackTactic::FlipX:
          if (propertyID == (writingMode.IsHorizontal() ? PropertyId::JustifySelf : PropertyId::AlignSelf))
          {
            position = flipSidedPosition(position);
          }
          break;
        case computed::PositionTryFallbackTactic::FlipY:
          if (propertyID == (writingMode.IsHorizontal() ? PropertyId::AlignSelf : PropertyId::JustifySelf))
          {
            position = flipSidedPosition(position);
          }
          break;
        case computed::PositionTryFallbackTactic::FlipStart:
          if (propertyID == PropertyId::JustifySelf)
          {
            position = flipStart(writingMode, position);
          }
          break;
      }
    }

    return position;
  }

  /// @brief @p value as a @p To (position-try's `flip-start` applies `justify-self` to `align-self` and
  /// back), its position through @p flip as @p To's positional alternative @p TPosition; null when that
  /// position has no counterpart.
  template <typename To, typename TPosition, typename From, typename F>
  KRYS_NODISCARD static Maybe<To> RetypedSelfAlignment(const From &value, F &&flip) noexcept
  {
    using Position = typename TPosition::PositionType;
    return krys::SwitchOn(value,
                          [&](const auto &alternative) -> Maybe<To>
                          {
                            using A = remove_cvref_t<decltype(alternative)>;
                            if constexpr (specified::IsPositionalAlignment<A>)
                            {
                              auto position =
                                css::FromKeywordId<Position>(flip(css::ToKeywordId(alternative.Position())));
                              if (!position)
                              {
                                return null;
                              }
                              return To {TPosition {alternative.Overflow(), *position}};
                            }
                            else
                            {
                              return To {alternative};
                            }
                          });
  }

  Maybe<Property>
    ResolvePositionTryFallbackSelfAlignment(PropertyId declared, PropertyId applied, const Property &property,
                                            WritingMode writingMode,
                                            const StyleBuilderPositionTryFallback &fallback) noexcept
  {
    auto flip = [&](KeywordId position)
    {
      return ResolvePositionTryFallbackValueForSelfPosition(declared, position, writingMode, fallback);
    };
    auto retype = [&](const auto &alignment)
    {
      return applied == PropertyId::AlignSelf
               ? Property::Create(
                   applied,
                   RetypedSelfAlignment<specified::AlignSelf, specified::AlignSelfPosition>(alignment, flip))
               : Property::Create(
                   applied, RetypedSelfAlignment<specified::JustifySelf, specified::JustifySelfPosition>(
                              alignment, flip));
    };
    if (const auto *align = property.TryGet<specified::AlignSelf>())
    {
      return retype(*align);
    }
    return retype(property.Get<specified::JustifySelf>());
  }
}
