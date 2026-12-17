/*
 * Copyright (C) 2019 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ValueResolver.hpp"
#include "Krystal.Web/CSS/Cascade/PropertyCascade.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorChecker.hpp"

namespace krys::web::css
{
  struct MatchResult;

  /// @brief Builds a style from the declarations matched for an element: cascades them, then applies the
  /// winning value of each property, in the order
  /// that `property_order` lists. `ValueResolver` finds the values
  /// of custom properties and `revert`.
  class ComputedStyleBuilder
  {
    KRYS_NON_COPY_MOVABLE(ComputedStyleBuilder);

  private:
    const PropertyCascade _cascade;
    const UniquePtr<ComputationContext> _context;

    ValueResolver _values;

  public:
    ComputedStyleBuilder(
      ComputedStyle &, ComputationInputs &&, const MatchResult &,
      PropertyCascade::IncludedProperties &&includedProperties = PropertyCascade::NormalProperties(),
      const HashSet<AnimatableCSSProperty> *animatedProperties = nullptr,
      const HashSet<AnimatableCSSProperty> *transitioningProperties = nullptr) noexcept;

    ~ComputedStyleBuilder() noexcept;

    void ApplyAllProperties() noexcept;

    /// @brief Applies the properties that others depend on, up to the font and `line-height`.
    void ApplyFirstProperties() noexcept;

    /// @brief Applies the other properties, which completes the style.
    void ApplyRemainingProperties() noexcept;

    /// @brief The values of custom properties in the style.
    KRYS_NODISCARD ValueResolver &Values() noexcept
    {
      return _values;
    }

    KRYS_NODISCARD ComputationContext &Context() noexcept
    {
      return *_context;
    }

    KRYS_NODISCARD HashSet<AnimatableCSSProperty> OverriddenAnimatedProperties() const noexcept
    {
      return _cascade.OverriddenAnimatedProperties();
    }

  private:
    /// @brief Applies those of @p ids that are declared, in order.
    void Apply(Span<const PropertyId> ids) noexcept;

    void ApplyInterCharacterRuby() noexcept;

    void CompleteStyle() noexcept;

    /// @brief Applies the value @p property declares to @p declaredId, or to the property that it stands for,
    /// such as the physical one of a logical property.
    void ApplyProperty(PropertyId declaredId, const PropertyCascade::Property &property) noexcept;

    void DisableNativeAppearanceFor(PropertyId id, PropertyCascade::Origin origin) noexcept;
  };
}
