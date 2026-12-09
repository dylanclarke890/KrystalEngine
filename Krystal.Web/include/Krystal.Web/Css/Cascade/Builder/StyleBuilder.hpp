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
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Cascade/PropertyCascade.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Selectors/SelectorChecker.hpp"

namespace krys::web::css
{
  enum class GlobalKeyword : uint8;

  namespace specified
  {
    struct CustomProperty;
  }
}

namespace krys::web::css::computed
{
  class CustomProperty;
}

namespace krys::web::css
{
  struct MatchResult;

  /// @brief Builds a style from the declarations matched for an element: cascades them, then applies the
  /// winning value of each property by priority, resolving `var()` references, custom properties (with cycle
  /// detection) and `revert`/`revert-layer` along the way.
  class StyleBuilder
  {
    KRYS_NON_COPY_MOVABLE(StyleBuilder);

    using ResolvedCustomProperty = Variant<Ref<const css::computed::CustomProperty>, css::GlobalKeyword>;

    struct RollbackCascadeKey
    {
      uint32 Origin {0};
      uint32 ScopeOrdinal {0};
      uint32 CascadeLayerPriority {0};

      KRYS_NODISCARD bool operator==(const RollbackCascadeKey &) const noexcept = default;
    };

    struct RollbackCascadeKeyHash
    {
      KRYS_NODISCARD size_t operator()(const RollbackCascadeKey &key) const noexcept;
    };

    enum class CustomPropertyCycleTracking : bool
    {
      Enabled,
      Disabled,
    };

  private:
    const PropertyCascade _cascade;
    // Rollback cascades are built on demand to resolve 'revert' and 'revert-layer' keywords.
    HashMap<RollbackCascadeKey, UniquePtr<const PropertyCascade>, RollbackCascadeKeyHash> _rollbackCascades;

    const UniquePtr<StyleBuilderState> _state;

    // Custom properties applied, being applied, and found to be in a reference cycle.
    HashSet<CSSOMStringAtom> _appliedCustomProperties;
    HashSet<CSSOMStringAtom> _inProgressCustomProperties;
    HashSet<CSSOMStringAtom> _inCycleCustomProperties;

    // The properties being applied, which a registered custom property's value can't depend on.
    std::bitset<css::TotalPropertyIdValues> _inProgressProperties;

    bool _isBuildingKeyframeStyle {false};

  public:
    StyleBuilder(
      RenderStyle &, StyleBuilderContext &&, const MatchResult &,
      PropertyCascade::IncludedProperties &&includedProperties = PropertyCascade::NormalProperties(),
      const HashSet<AnimatableCSSProperty> *animatedProperties = nullptr,
      const HashSet<AnimatableCSSProperty> *transitioningProperties = nullptr) noexcept;

    ~StyleBuilder() noexcept;

    void ApplyAllProperties() noexcept;

    void ApplyTopPriorityProperties() noexcept;

    void ApplyHighPriorityProperties() noexcept;

    void ApplyNonHighPriorityProperties() noexcept;

    void AdjustAfterApplying() noexcept;

    void ApplyProperty(css::PropertyId id) noexcept
    {
      ApplyProperties(id, id);
    }

    void ApplyCustomProperty(const CSSOMStringAtom &name) noexcept;

    KRYS_NODISCARD RefPtr<const css::computed::CustomProperty>
      ResolveCustomPropertyForContainerQueries(const css::specified::CustomProperty &) noexcept;

    KRYS_NODISCARD StyleBuilderState &State() noexcept
    {
      return *_state;
    }

    /// @brief Builds a `@keyframes` keyframe's style, where `revert-layer` keeps the base style's value.
    void SetIsBuildingKeyframeStyle() noexcept
    {
      _isBuildingKeyframeStyle = true;
    }

    KRYS_NODISCARD HashSet<AnimatableCSSProperty> OverriddenAnimatedProperties() const noexcept
    {
      return _cascade.OverriddenAnimatedProperties();
    }

  private:
    void ApplyProperties(css::PropertyId firstProperty, css::PropertyId lastProperty) noexcept;

    void ApplyLogicalGroupProperties() noexcept;

    void ApplyCustomProperties() noexcept;

    void ApplyCustomPropertyImpl(const CSSOMStringAtom &, const PropertyCascade::Property &) noexcept;

    template <CustomPropertyCycleTracking trackCycles>
    void ApplyPropertiesImpl(css::PropertyId firstProperty, css::PropertyId lastProperty) noexcept;

    void ApplyCascadeProperty(const PropertyCascade::Property &) noexcept;

    KRYS_NODISCARD bool ApplyRollbackCascadeProperty(const PropertyCascade &, css::PropertyId) noexcept;

    KRYS_NODISCARD bool ApplyRollbackCascadeCustomProperty(const PropertyCascade &,
                                                           const CSSOMStringAtom &) noexcept;

    /// @brief Applies @p declaration's value to @p id, which may be a property it maps to, such as the
    /// physical one of a logical property.
    void ApplyProperty(css::PropertyId id, const css::Property &declaration,
                       PropertyCascade::Origin) noexcept;

    void ApplyCustomProperty(const CSSOMStringAtom &name, ResolvedCustomProperty &&) noexcept;

    /// @brief How to apply CSS-wide @p keyword (none for a value) to a property that @p isInherited or not.
    /// `revert` and `revert-layer` apply the property's value from their rollback cascade with
    /// @p applyRollback, which returns false if it has none; nothing is left to apply if it had one.
    template <typename TApplyRollback>
    KRYS_NODISCARD Maybe<ApplyValueType> ValueTypeFor(Maybe<css::GlobalKeyword> keyword, bool isInherited,
                                                      TApplyRollback applyRollback) noexcept;

    KRYS_NODISCARD const css::Property &ResolveInternalAutoBase(const css::Property &) noexcept;

    /// @brief The declaration of @p id that substituting the references of @p declaration gives.
    KRYS_NODISCARD css::Property ResolveVariableReferences(css::PropertyId id,
                                                           const css::Property &declaration) noexcept;

    KRYS_NODISCARD Maybe<ResolvedCustomProperty>
      ResolveCustomPropertyValue(const css::specified::CustomProperty &) noexcept;

    KRYS_NODISCARD const PropertyCascade *EnsureRollbackCascadeForRevert() noexcept;

    KRYS_NODISCARD const PropertyCascade *EnsureRollbackCascadeForRevertLayer() noexcept;

    /// @brief The rollback cascade with declarations up to @p maximumOrigin, and up to @p
    /// maximumLayerPriority in @p scope if given, made the first time it's needed.
    KRYS_NODISCARD const PropertyCascade *
      EnsureRollbackCascade(PropertyCascade::Origin maximumOrigin, Maybe<ScopeOrdinal> scope = {},
                            Maybe<CascadeLayerPriority> maximumLayerPriority = {}) noexcept;
  };
}
