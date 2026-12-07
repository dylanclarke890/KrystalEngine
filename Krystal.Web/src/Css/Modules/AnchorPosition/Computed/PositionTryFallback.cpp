/*
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/PositionTryFallback.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionArea.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionTryFallback.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::css::computed
{
  bool PositionTryFallback::PositionArea::operator==(
    const PositionTryFallback::PositionArea &other) const noexcept
  {
    if (Properties && other.Properties)
    {
      if (Properties == other.Properties)
      {
        return true;
      }

      auto lhsPositionArea = Properties->GetPropertyCSSValue(css::PropertyId::PositionArea);
      krys_debug_assert(lhsPositionArea);
      auto rhsPositionArea = other.Properties->GetPropertyCSSValue(css::PropertyId::PositionArea);
      krys_debug_assert(rhsPositionArea);

      return *lhsPositionArea == *rhsPositionArea;
    }

    return !Properties && !other.Properties;
  }

  bool PositionTryFallback::operator==(const PositionTryFallback &other) const noexcept
  {
    if (PositionAreaFallback.Properties && other.PositionAreaFallback.Properties)
    {
      return PositionAreaFallback == other.PositionAreaFallback;
    }

    if (!PositionAreaFallback.Properties && !other.PositionAreaFallback.Properties)
    {
      return RuleAndTacticsFallback == other.RuleAndTacticsFallback;
    }

    // If we got here, this and other don't have the same type (e.g comparing position-area with rule +
    // tactics)
    return false;
  }
}

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::PositionTryFallback
    CSSValueConversion<css::computed::PositionTryFallback>::operator()(BuilderState &state,
                                                                       const css::Value &value) noexcept
  {
    using Tactic = css::computed::PositionTryFallbackTactic;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::PositionTryFallback>>(state, value);
    if (!typed)
    {
      return {};
    }
    return krys::SwitchOn(
      typed->Get().Value, [](css::keywords::None) { return css::computed::PositionTryFallback {}; },
      [&](const css::specified::TryRuleAndTactics &fallback)
      {
        css::computed::PositionTryFallback result;
        if (fallback.Rule)
        {
          result.RuleAndTacticsFallback.Rule = ScopedName {fallback.Rule->Value, state.StyleScopeOrdinal()};
        }
        if (fallback.Tactics.IsList())
        {
          auto tactics = css::SpaceSeparatedList<Tactic> {};
          for (const auto &tactic : *fallback.Tactics)
          {
            tactics.Value.push_back(krys::SwitchOn(
              tactic, [](css::keywords::FlipBlock) { return Tactic::FlipBlock; },
              [](css::keywords::FlipInline) { return Tactic::FlipInline; }, [](css::keywords::FlipStart)
              { return Tactic::FlipStart; }, [](css::keywords::FlipX) { return Tactic::FlipX; },
              [](css::keywords::FlipY) { return Tactic::FlipY; }));
          }
          result.RuleAndTacticsFallback.Tactics = krys::move(tactics);
        }
        return result;
      },
      [](const css::specified::PositionAreaKeywords &keywords)
      {
        // Turn the inlined position-area fallback into properties object that can be applied similarly to
        // @position-try declarations.
        css::Property property {
          css::PropertyId::PositionArea,
          css::TypedValue<css::specified::PositionArea>::Create(css::specified::PositionArea {keywords})};
        css::computed::PositionTryFallback result;
        result.PositionAreaFallback.Properties = css::ImmutableStyleProperties::CreateDeduplicating(
          Span<const css::Property> {&property, 1}, css::ParserMode::HTMLStandard);
        return result;
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::PositionTryFallback::PositionArea>::operator()(
    css::ValuePool &, const RenderStyle &,
    const css::computed::PositionTryFallback::PositionArea &value) noexcept
  {
    return Ref<css::Value> {value.Properties->GetPropertyCSSValue(css::PropertyId::PositionArea)};
  }

  // MARK: - Serialization
  void Serialiser<css::computed::PositionTryFallback::PositionArea>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &,
    const css::computed::PositionTryFallback::PositionArea &value) noexcept
  {
    builder.Append(value.Properties->GetPropertyCSSValue(css::PropertyId::PositionArea)->CssText(context));
  }
}
