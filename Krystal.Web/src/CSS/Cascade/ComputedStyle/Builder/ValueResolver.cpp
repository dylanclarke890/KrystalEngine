#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ValueResolver.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/Properties/PropertyParser.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyParsing.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/RegisteredCustomProperty.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Values/Keywords/GlobalKeyword.hpp"
#include "Krystal.Web/CSS/Values/Traits/ComputedStyleDependencies.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomPropertyMap.hpp"
#include "Krystal.Web/CSS/Variables/PendingSubstitution.hpp"
#include "Krystal.Web/CSS/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/CSS/Variables/VariableReference.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include <algorithm>

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD bool IsInherited(const RegisteredCustomProperty *registration) noexcept
    {
      return !registration || registration->Inherits;
    }

    KRYS_NODISCARD bool TakesAnyValue(const RegisteredCustomProperty *registration) noexcept
    {
      return !registration || registration->Syntax.IsUniversal();
    }
  }

  ValueResolver::ValueResolver(ComputationContext &context, const PropertyCascade &cascade) noexcept
      : _context(context), _cascade(cascade)
  {
  }

  ValueResolver::~ValueResolver() noexcept = default;

#pragma region Custom properties

  void ValueResolver::ResolveCustomProperties() noexcept
  {
    for (const auto &[name, property] : _cascade.CustomProperties())
    {
      ResolveCustomProperty(name);
    }
  }

  const computed::CustomProperty *ValueResolver::CustomPropertyValue(const CSSOMStringAtom &name) noexcept
  {
    ResolveCustomProperty(name);
    return _context.Style().CustomPropertyValue(name);
  }

  const RegisteredCustomProperty *ValueResolver::Registration(const CSSOMStringAtom &name) const noexcept
  {
    return _context.GetDocument().TreeScopeStyle().GetCustomPropertyRegistry().Get(name);
  }

  void ValueResolver::ResolveCustomProperty(const CSSOMStringAtom &name) noexcept
  {
    if (NoteCycle(name) || _resolved.contains(name) || !_cascade.HasCustomProperty(name))
    {
      return;
    }

    auto place = _resolving.size();
    auto cyclesBefore = _unfinishedCycles.size();
    _resolving.push_back({.Name = name, .Lowest = place});

    auto value = Compute(name, _cascade.GetCustomProperty(name));

    auto reference = krys::move(_resolving.back());
    _resolving.pop_back();
    if (reference.IsInCycle)
    {
      value = InvalidValue(name);
    }
    if (value)
    {
      _context.Style().SetCustomPropertyValue(ShareRef(*value), IsInherited(Registration(name)));
    }
    _resolved.insert(name);

    if (reference.Lowest < place)
    {
      // Whatever referred to this one refers to everything it does.
      auto &referrer = _resolving.back();
      referrer.Lowest = std::min(referrer.Lowest, reference.Lowest);
      _unfinishedCycles.push_back(krys::move(reference));
    }
    else
    {
      // The cycles found since can't reach anything that's still being resolved.
      _unfinishedCycles.erase(_unfinishedCycles.begin() + static_cast<std::ptrdiff_t>(cyclesBefore),
                              _unfinishedCycles.end());
    }
  }

  bool ValueResolver::NoteCycle(const CSSOMStringAtom &name) noexcept
  {
    auto reference = std::ranges::find(_resolving, name, &Reference::Name);
    bool isResolving = reference != _resolving.end();
    if (!isResolving)
    {
      reference = std::ranges::find(_unfinishedCycles, name, &Reference::Name);
      if (reference == _unfinishedCycles.end())
      {
        return false;
      }
    }

    auto lowest = isResolving ? static_cast<size_t>(reference - _resolving.begin()) : reference->Lowest;
    for (auto i = lowest; i < _resolving.size(); ++i)
    {
      _resolving[i].IsInCycle = true;
      _resolving[i].Lowest = std::min(_resolving[i].Lowest, lowest);
    }
    return isResolving;
  }

  RefPtr<const computed::CustomProperty>
    ValueResolver::Compute(const CSSOMStringAtom &name, const PropertyCascade::Property &property) noexcept
  {
    SetForScope current(_context._currentProperty, &property);

    auto value = ComputeSpecified(property.Declaration->Get<specified::CustomProperty>());
    if (!value)
    {
      return InvalidValue(name);
    }
    if (const auto *computed = std::get_if<Ref<const computed::CustomProperty>>(&*value))
    {
      return *computed;
    }

    auto keyword = std::get<GlobalKeyword>(*value);
    if (keyword == GlobalKeyword::Revert || keyword == GlobalKeyword::RevertLayer)
    {
      if (KeepsValue(keyword))
      {
        return nullptr;
      }
      const auto *cascade = RollbackCascade(keyword);
      if (cascade && cascade->HasCustomProperty(name))
      {
        return Compute(name, cascade->GetCustomProperty(name));
      }
      keyword = GlobalKeyword::Unset;
    }
    if (keyword == GlobalKeyword::Inherit && !IsInherited(Registration(name)))
    {
      _context.Style().SetHasExplicitlyInheritedProperties();
    }
    return ValueOfKeyword(name, keyword);
  }

  auto ValueResolver::ComputeSpecified(const specified::CustomProperty &value) noexcept
    -> Maybe<CustomPropertyOrKeyword>
  {
    if (auto keyword = value.TryGlobalKeyword())
    {
      return CustomPropertyOrKeyword {*keyword};
    }

    bool hasReferences = value.IsVariableReference();
    RefPtr<VariableData> data;
    if (hasReferences)
    {
      data = std::get<Ref<VariableReference>>(value.Value)->ResolveVariableReferences(*this);
      if (!data)
      {
        return null;
      }
      if (auto keyword = PropertyParser::ParseGlobalKeyword(data->TokenRange()))
      {
        return CustomPropertyOrKeyword {*keyword};
      }
    }
    else
    {
      data = std::get<Ref<VariableData>>(value.Value);
    }

    const auto *registration = Registration(value.Name);
    if (!registration)
    {
      return CustomPropertyOrKeyword {
        computed::CustomProperty::CreateForVariableData(value.Name, ShareRef(*data))};
    }

    auto dependencies =
      CollectCustomPropertyValueDependencies(registration->Syntax, data->TokenRange(), data->Context());
    if (DependsOnSubstituting(dependencies))
    {
      _isSubstitutingCycle = true;
      return null;
    }
    if (std::ranges::contains(dependencies.Properties, PropertyId::FontSize))
    {
      _context.Font().Update();
    }

    // Computing it can make it invalid after all, such as an `anchor()` without an anchor.
    _context._invalidAtComputedValueTimeProperties.reset(ToUnderlying(_context.CssPropertyId()));
    auto computed = ParseCustomPropertyValue(value.Name, registration->Syntax, data->TokenRange(), _context,
                                             data->Context());
    return _context.IsCurrentPropertyInvalidAtComputedValueTime() ? null : computed;
  }

  Ref<const computed::CustomProperty> ValueResolver::InitialValue(const CSSOMStringAtom &name) noexcept
  {
    const auto *registration = Registration(name);
    return registration && registration->InitialValue
             ? ShareRef(*registration->InitialValue)
             : computed::CustomProperty::CreateForGuaranteedInvalid(name);
  }

  Ref<const computed::CustomProperty> ValueResolver::InheritedValue(const CSSOMStringAtom &name) noexcept
  {
    const auto &parent = _context.ParentStyle();
    const auto *value = IsInherited(Registration(name)) ? parent.InheritedCustomProperties().Get(name)
                                                        : parent.NonInheritedCustomProperties().Get(name);
    return value ? ShareRef(*value) : InitialValue(name);
  }

  Ref<const computed::CustomProperty> ValueResolver::ValueOfKeyword(const CSSOMStringAtom &name,
                                                                    GlobalKeyword keyword) noexcept
  {
    bool inherits = keyword == GlobalKeyword::Inherit
                    || (keyword == GlobalKeyword::Unset && IsInherited(Registration(name)));
    return inherits ? InheritedValue(name) : InitialValue(name);
  }

  /// @see https://drafts.csswg.org/css-variables-2/#invalid-variables
  Ref<const computed::CustomProperty> ValueResolver::InvalidValue(const CSSOMStringAtom &name) noexcept
  {
    return TakesAnyValue(Registration(name)) ? computed::CustomProperty::CreateForGuaranteedInvalid(name)
                                             : ValueOfKeyword(name, GlobalKeyword::Unset);
  }

  RefPtr<const computed::CustomProperty>
    ValueResolver::ResolveForContainerQuery(const specified::CustomProperty &value) noexcept
  {
    auto computed = ComputeSpecified(value);
    if (!computed)
    {
      return computed::CustomProperty::CreateForGuaranteedInvalid(value.Name);
    }

    return krys::SwitchOn(
      *computed,
      [](const Ref<const computed::CustomProperty> &property) -> RefPtr<const computed::CustomProperty>
      { return property; },
      [&](GlobalKeyword keyword) -> RefPtr<const computed::CustomProperty>
      {
        // A query isn't in the cascade, so there's nothing to go back to.
        if (keyword == GlobalKeyword::Revert || keyword == GlobalKeyword::RevertLayer)
        {
          return nullptr;
        }
        return ValueOfKeyword(value.Name, keyword);
      });
  }

#pragma endregion

#pragma region Other properties

  Property ValueResolver::Substitute(PropertyId id, const Property &declaration) noexcept
  {
    SetForScope substituting(_substituting, id);
    SetForScope isCycle(_isSubstitutingCycle, false);

    const auto *shorthand = declaration.TryPendingSubstitution();
    const auto *substituted =
      shorthand ? shorthand->ResolveProperty(*this, declaration.Id())
                : declaration.TryVariableReference()->ResolveProperty(*this, declaration.Id());
    if (!substituted || _isSubstitutingCycle)
    {
      return Property(id, GlobalKeyword::Unset);
    }
    return *substituted;
  }

  /// @see https://drafts.css-houdini.org/css-properties-values-api/#dependency-cycles
  bool ValueResolver::DependsOnSubstituting(const ComputedStyleDependencies &dependencies) const noexcept
  {
    if (std::ranges::contains(dependencies.Properties, _substituting))
    {
      return true;
    }
    const auto *element = _context.GetElement();
    bool isRoot = element && element == _context.GetDocument().DocumentElement().get();
    return isRoot && std::ranges::contains(dependencies.RootProperties, _substituting);
  }

  bool ValueResolver::KeepsValue(GlobalKeyword keyword) const noexcept
  {
    // Keyframes are above the author's layers, whose value the base style already has.
    return _isForKeyframe && keyword == GlobalKeyword::RevertLayer;
  }

  const PropertyCascade::Property *ValueResolver::RollBack(GlobalKeyword keyword, PropertyId id) noexcept
  {
    const auto *cascade = RollbackCascade(keyword);
    if (!cascade)
    {
      return nullptr;
    }
    if (id >= FirstLogicalGroupProperty)
    {
      return cascade->LastPropertyResolvingLogicalPropertyPair(id, _context.Style().GetWritingMode());
    }
    return cascade->HasNormalProperty(id) ? &cascade->NormalProperty(id) : nullptr;
  }

  const PropertyCascade *ValueResolver::RollbackCascade(GlobalKeyword keyword) noexcept
  {
    const auto &property = *_context._currentProperty;

    auto origin = property.Origin;
    Maybe<TreeContext> scope;
    Maybe<CascadeLayerPriority> layer;
    if (keyword == GlobalKeyword::RevertLayer && property.CascadeLayerPriority)
    {
      // The style attribute is above every layer, so it goes back to the highest. From the lowest layer it's
      // the origin before, as `revert` is.
      bool isStyleAttribute = property.FromStyleAttribute == FromStyleAttribute::Yes;
      scope = property.TreeContext;
      layer = static_cast<CascadeLayerPriority>(property.CascadeLayerPriority - (isStyleAttribute ? 0 : 1));
    }
    else
    {
      switch (property.Origin)
      {
        case PropertyCascade::Origin::UserAgent:        return nullptr;
        case PropertyCascade::Origin::User:             origin = PropertyCascade::Origin::UserAgent; break;
        case PropertyCascade::Origin::Author:
        // Position fallbacks count as the author's.
        // @see https://drafts.csswg.org/css-anchor-position-1/#fallback-rule
        case PropertyCascade::Origin::PositionFallback: origin = PropertyCascade::Origin::User; break;
      }
    }

    auto existing = std::ranges::find_if(
      _rollbacks, [&](const Rollback &rollback)
      { return rollback.Origin == origin && rollback.Scope == scope && rollback.Layer == layer; });
    if (existing != _rollbacks.end())
    {
      return existing->Cascade.get();
    }

    auto cascade = CreateUnique<const PropertyCascade>(_cascade, origin, scope, layer);
    return _rollbacks
      .emplace_back(
        Rollback {.Origin = origin, .Scope = scope, .Layer = layer, .Cascade = krys::move(cascade)})
      .Cascade.get();
  }

#pragma endregion
}
