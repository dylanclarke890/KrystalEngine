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

#include "Krystal.Web/Css/AnchorPosition/Computed/PositionTryFallback.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionArea.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionTryFallback.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordSerialisation.hpp"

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

      auto lhsPositionArea = Properties->GetProperty(css::PropertyId::PositionArea);
      krys_debug_assert(lhsPositionArea);
      auto rhsPositionArea = other.Properties->GetProperty(css::PropertyId::PositionArea);
      krys_debug_assert(rhsPositionArea);

      return lhsPositionArea->HasSameValueAs(*rhsPositionArea);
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

namespace krys::web::css
{
  computed::PositionTryFallback
    ToComputed<computed::PositionTryFallback>::operator()(const specified::PositionTryFallback &value,
                                                          const style::BuilderState &state) noexcept
  {
    using Tactic = computed::PositionTryFallbackTactic;
    return krys::SwitchOn(
      value.Value, [](keywords::None) { return computed::PositionTryFallback {}; },
      [&](const specified::TryRuleAndTactics &fallback)
      {
        computed::PositionTryFallback result;
        if (fallback.Rule)
        {
          result.RuleAndTacticsFallback.Rule =
            css::computed::ScopedName {fallback.Rule->Value, state.StyleScopeOrdinal()};
        }
        if (fallback.Tactics.IsList())
        {
          auto tactics = SpaceSeparatedList<Tactic> {};
          for (const auto &tactic : *fallback.Tactics)
          {
            tactics.Value.push_back(krys::SwitchOn(
              tactic, [](keywords::FlipBlock) { return Tactic::FlipBlock; }, [](keywords::FlipInline)
              { return Tactic::FlipInline; }, [](keywords::FlipStart) { return Tactic::FlipStart; },
              [](keywords::FlipX) { return Tactic::FlipX; }, [](keywords::FlipY) { return Tactic::FlipY; }));
          }
          result.RuleAndTacticsFallback.Tactics = krys::move(tactics);
        }
        return result;
      },
      [](const specified::PositionAreaKeywords &keywords)
      {
        // Turn the inlined position-area fallback into properties object that can be applied similarly to
        // @position-try declarations.
        Property property {PropertyId::PositionArea, specified::PositionArea {keywords}};
        computed::PositionTryFallback result;
        result.PositionAreaFallback.Properties = ImmutableStyleProperties::CreateDeduplicating(
          Span<const Property> {&property, 1}, ParserMode::HTMLStandard);
        return result;
      });
  }

  void Serialiser<computed::PositionTryFallback::PositionArea>::operator()(
    StringBuilder &builder, const computed::PositionTryFallback::PositionArea &value) noexcept
  {
    builder.Append(value.Properties->GetProperty(PropertyId::PositionArea)->CssText());
  }
}
