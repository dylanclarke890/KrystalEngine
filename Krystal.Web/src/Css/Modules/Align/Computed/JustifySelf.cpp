/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Align/Computed/JustifySelf.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/AnchorPositionEvaluator.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Modules/Align/Computed/AlignmentConversion.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  StyleSelfAlignmentData
    JustifySelf::Resolve(Maybe<StyleSelfAlignmentData> valueForNormalOrAuto) const noexcept
  {
    auto resolveOverflowPosition = [&](auto itemPosition) -> StyleSelfAlignmentData
    {
      switch (GetOverflowPosition())
      {
        case OverflowPositionKind::None:   return {itemPosition};
        case OverflowPositionKind::Unsafe: return {itemPosition, OverflowAlignment::Unsafe};
        case OverflowPositionKind::Safe:
          return {
            itemPosition,
            OverflowAlignment::Safe,
          };
      }
      krys_unreachable();
    };

    switch (Primary())
    {
      case PrimaryKind::Auto:    return valueForNormalOrAuto.value_or(ItemPosition::Auto);
      case PrimaryKind::Normal:  return valueForNormalOrAuto.value_or(ItemPosition::Normal);
      case PrimaryKind::Stretch: return {ItemPosition::Stretch};
      case PrimaryKind::Baseline:
        if (GetBaselineAlignmentPreference() == BaselineAlignmentPreferenceKind::Last)
        {
          return {ItemPosition::LastBaseline};
        }
        return {ItemPosition::Baseline};
      case PrimaryKind::Center:       return resolveOverflowPosition(ItemPosition::Center);
      case PrimaryKind::Start:        return resolveOverflowPosition(ItemPosition::Start);
      case PrimaryKind::End:          return resolveOverflowPosition(ItemPosition::End);
      case PrimaryKind::SelfStart:    return resolveOverflowPosition(ItemPosition::SelfStart);
      case PrimaryKind::SelfEnd:      return resolveOverflowPosition(ItemPosition::SelfEnd);
      case PrimaryKind::FlexStart:    return resolveOverflowPosition(ItemPosition::FlexStart);
      case PrimaryKind::FlexEnd:      return resolveOverflowPosition(ItemPosition::FlexEnd);
      case PrimaryKind::Left:         return resolveOverflowPosition(ItemPosition::Left);
      case PrimaryKind::Right:        return resolveOverflowPosition(ItemPosition::Right);
      case PrimaryKind::AnchorCenter: return resolveOverflowPosition(ItemPosition::AnchorCenter);
    }
    krys_unreachable();
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::JustifySelf
    CSSValueConversion<css::computed::JustifySelf>::operator()(BuilderState &state,
                                                               const css::Value &value) noexcept
  {
    // Flip the position according to position-try fallback, if specified.
    auto flip = [&](css::ValueId position)
    {
      const auto &positionTryFallback = state.GetPositionTryFallback();
      if (!positionTryFallback)
      {
        return position;
      }
      return AnchorPositionEvaluator::ResolvePositionTryFallbackValueForSelfPosition(
        state.CssPropertyId(), position, state.Style().GetWritingMode(), *positionTryFallback);
    };

    // `flip-start` applies the other axis's self-alignment.
    if (const auto *other = DynamicDowncast<css::TypedValue<css::specified::AlignSelf>>(value))
    {
      auto retyped = RetypedSelfAlignment<css::specified::JustifySelf>(other->Get(), flip);
      if (!retyped)
      {
        state.SetCurrentPropertyInvalidAtComputedValueTime();
        return css::keywords::Auto {};
      }
      return ComputedAlignment<css::computed::JustifySelf>(*retyped,
                                                           [](const auto &position) { return position; });
    }

    return ConvertAlignment<css::computed::JustifySelf, css::specified::JustifySelf>(
      state, value, css::keywords::Auto {}, [&]<typename P>(const P &position) -> P
      { return css::KeywordAlternative<P>(flip(css::KeywordOf(position))).value_or(position); });
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::JustifySelf>::operator()(css::ValuePool &, const RenderStyle &,
                                                             const css::computed::JustifySelf &value) noexcept
  {
    return CreateAlignment<css::specified::JustifySelf>(value);
  }
}
