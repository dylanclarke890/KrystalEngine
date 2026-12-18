#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Cascade/PropertyCascade.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"

namespace krys::web::css::specified
{
  struct CustomProperty;
}

namespace krys::web::css::computed
{
  class CustomProperty;
}

namespace krys::web::css
{
  class Property;
  class ComputationContext;
  struct ComputedStyleDependencies;
  struct RegisteredCustomProperty;

  enum class GlobalKeyword : uint8;

  /// @brief Finds the values that declarations leave to be found when a style is built: what `var()` refers
  /// to, the custom properties themselves, and what `revert` and `revert-layer` go back to.
  ///
  /// Custom properties are resolved when they're first referred to, so a property can refer to ones that are
  /// declared later. The ones being resolved are a stack: a reference to one of them is a cycle, which
  /// everything above it on the stack is in.
  class ValueResolver
  {
    KRYS_NON_COPY_MOVABLE(ValueResolver);

  private:
    using CustomPropertyOrKeyword = Variant<Ref<const computed::CustomProperty>, GlobalKeyword>;

    /// @brief A custom property being resolved, or one in a cycle that isn't completely resolved.
    struct Reference
    {
      CSSOMStringAtom Name;
      /// The lowest place on the stack that it refers to, directly or not, which is its own outside a cycle.
      size_t Lowest {0};
      bool IsInCycle {false};
    };

    /// @brief What's left of the cascade for `revert` or `revert-layer`: the declarations up to an origin,
    /// and up to a layer of it in a scope.
    struct Rollback
    {
      PropertyCascade::Origin Origin;
      Maybe<ScopeOrdinal> Scope;
      Maybe<CascadeLayerPriority> Layer;
      UniquePtr<const PropertyCascade> Cascade;
    };

    ComputationContext &_context;
    const PropertyCascade &_cascade;
    // Made when they're needed.
    List<Rollback> _rollbacks;

    HashSet<CSSOMStringAtom> _resolved;
    List<Reference> _resolving;
    // Resolved, but in a cycle with a property that's still on the stack.
    List<Reference> _unfinishedCycles;

    // The property whose references are being substituted, and whether it turned out to depend on itself.
    PropertyId _substituting {PropertyId::Invalid};
    bool _isSubstitutingCycle {false};

    bool _isForKeyframe {false};

  public:
    ValueResolver(ComputationContext &context, const PropertyCascade &cascade) noexcept;

    ~ValueResolver() noexcept;

    /// @brief Resolves values for a `@keyframes` keyframe, where `revert-layer` keeps the base style's value.
    void SetIsForKeyframe() noexcept
    {
      _isForKeyframe = true;
    }

    /// @brief Gives the style its custom properties.
    void ResolveCustomProperties() noexcept;

    /// @brief The value of the custom property @p name, resolving it first if it's declared. Null if it has
    /// none.
    KRYS_NODISCARD const computed::CustomProperty *CustomPropertyValue(const CSSOMStringAtom &name) noexcept;

    /// @brief The registration of the custom property @p name, or null.
    KRYS_NODISCARD const RegisteredCustomProperty *Registration(const CSSOMStringAtom &name) const noexcept;

    /// @brief The declaration of @p id that @p declaration gives once its `var()`s are substituted: `unset`
    /// if that makes it invalid.
    KRYS_NODISCARD Property Substitute(PropertyId id, const Property &declaration) noexcept;

    /// @brief Whether CSS-wide @p keyword keeps the value that the style already has.
    KRYS_NODISCARD bool KeepsValue(GlobalKeyword keyword) const noexcept;

    /// @brief The declaration that `revert` or `revert-layer` on the property being applied goes back to, or
    /// null if there's none, where they're `unset`.
    KRYS_NODISCARD const PropertyCascade::Property *RollBack(GlobalKeyword keyword, PropertyId id) noexcept;

    /// @brief What a container style query compares the custom property of @p value with, or null if it's
    /// invalid there.
    /// @see https://drafts.csswg.org/css-conditional-5/#style-container
    KRYS_NODISCARD RefPtr<const computed::CustomProperty>
      ResolveForContainerQuery(const specified::CustomProperty &value) noexcept;

  private:
    void ResolveCustomProperty(const CSSOMStringAtom &name) noexcept;

    /// @brief Notes the cycle if @p name is being resolved, or is in an unfinished cycle.
    /// @return Whether it's being resolved.
    KRYS_NODISCARD bool NoteCycle(const CSSOMStringAtom &name) noexcept;

    /// @brief The value of the custom property @p name that @p property declares, or null to keep the
    /// style's.
    KRYS_NODISCARD RefPtr<const computed::CustomProperty>
      Compute(const CSSOMStringAtom &name, const PropertyCascade::Property &property) noexcept;

    /// @brief @p value with its references substituted and parsed as it's registered, or null if it's
    /// invalid.
    KRYS_NODISCARD Maybe<CustomPropertyOrKeyword>
      ComputeSpecified(const specified::CustomProperty &value) noexcept;

    KRYS_NODISCARD Ref<const computed::CustomProperty> InitialValue(const CSSOMStringAtom &name) noexcept;

    KRYS_NODISCARD Ref<const computed::CustomProperty> InheritedValue(const CSSOMStringAtom &name) noexcept;

    /// @brief The value of `initial`, `inherit` or `unset`.
    KRYS_NODISCARD Ref<const computed::CustomProperty> ValueOfKeyword(const CSSOMStringAtom &name,
                                                                      GlobalKeyword keyword) noexcept;

    /// @brief The value of a declaration that's invalid at computed-value time.
    KRYS_NODISCARD Ref<const computed::CustomProperty> InvalidValue(const CSSOMStringAtom &name) noexcept;

    /// @brief Whether a custom property with @p dependencies depends on the property that refers to it.
    KRYS_NODISCARD bool DependsOnSubstituting(const ComputedStyleDependencies &dependencies) const noexcept;

    /// @brief The cascade that @p keyword rolls back to from the property being applied, or null.
    KRYS_NODISCARD const PropertyCascade *RollbackCascade(GlobalKeyword keyword) noexcept;
  };
}
