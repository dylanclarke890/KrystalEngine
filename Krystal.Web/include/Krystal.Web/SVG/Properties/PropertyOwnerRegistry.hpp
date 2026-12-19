/*
 * Copyright (C) 2018-2024 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyAccessorImpl.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyPairAccessorImpl.hpp"
#include "Krystal.Web/SVG/Properties/PropertyAccessorImpl.hpp"
#include "Krystal.Web/SVG/Properties/PropertyRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include <algorithm>

namespace krys::web::svg
{
  class ConditionalProcessingAttributes;

  template <typename T>
  concept HasFastPropertyForAttribute = requires(const T &element, const QualifiedName &name) {
    { element.PropertyForAttribute(name) } -> SameType<AnimatedProperty *>;
  };
}

namespace krys::web::svg
{
  class ConditionalProcessingAttributes;

  /// @brief The property registry of @p TOwner: the attributes its own properties reflect, each with the
  /// accessor that reaches the property, then those of @p TBaseTypes, the owner's bases that have properties.
  template <typename TOwner, typename... TBaseTypes>
  class PropertyOwnerRegistry : public PropertyRegistry
  {
    // Every owner type has one list, in the order its properties are registered.
    using AttributeNameToAccessorMap = List<Pair<QualifiedName, const MemberAccessor<TOwner> *>>;

  private:
    TOwner &_owner;

  public:
    explicit PropertyOwnerRegistry(TOwner &owner) noexcept : _owner(owner)
    {
    }

    template <Ref<SVGStringList> ConditionalProcessingAttributes::*property>
    static void RegisterConditionalProcessingAttributeProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName,
                       ConditionalProcessingAttributeAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGTransformList> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName, TransformListAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedBoolean> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName, AnimatedBooleanAccessor<TOwner>::template Singleton<property>());
    }

    template <typename TEnum, Ref<SVGAnimatedEnumeration> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName,
                       AnimatedEnumerationAccessor<TOwner, TEnum>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedInteger> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName, AnimatedIntegerAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedLength> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName, AnimatedLengthAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedLengthList> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName, AnimatedLengthListAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedNumber> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName, AnimatedNumberAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedNumberList> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName, AnimatedNumberListAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedAngle> TOwner::*property1, Ref<AnimatedOrientType> TOwner::*property2>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName,
                       AnimatedAngleOrientAccessor<TOwner>::template Singleton<property1, property2>());
    }

    template <Ref<AnimatedPathData> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName, AnimatedPathDataAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedPointList> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName, AnimatedPointListAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedPreserveAspectRatio> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName,
                       AnimatedPreserveAspectRatioAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedRect> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName, AnimatedRectAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedString> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName, AnimatedStringAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedTransformList> TOwner::*property>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName, AnimatedTransformListAccessor<TOwner>::template Singleton<property>());
    }

    template <Ref<SVGAnimatedInteger> TOwner::*property1, Ref<SVGAnimatedInteger> TOwner::*property2>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName,
                       AnimatedIntegerPairAccessor<TOwner>::template Singleton<property1, property2>());
    }

    template <Ref<SVGAnimatedNumber> TOwner::*property1, Ref<SVGAnimatedNumber> TOwner::*property2>
    static void RegisterProperty(const QualifiedName &attributeName) noexcept
    {
      RegisterProperty(attributeName,
                       AnimatedNumberPairAccessor<TOwner>::template Singleton<property1, property2>());
    }

    // Enumerate all the SVGMemberAccessors recursively. The functor will be called and will
    // be given the pair<QualifiedName, MemberAccessor> till the functor returns false.
    template <typename TFunctor>
    static bool EnumerateRecursively(const TFunctor &functor) noexcept
    {
      for (const auto &entry : AttributeNameToAccessors())
      {
        if (!functor(entry))
        {
          return false;
        }
      }
      return (TBaseTypes::PropertyRegistry::EnumerateRecursively(functor) && ...);
    }

    template <typename TFunctor>
    static bool LookupRecursivelyAndApply(const QualifiedName &attributeName,
                                          const TFunctor &functor) noexcept
    {
      if (auto *accessor = FindAccessor(attributeName))
      {
        functor(*accessor);
        return true;
      }
      return (TBaseTypes::PropertyRegistry::LookupRecursivelyAndApply(attributeName, functor) || ...);
    }

    // Returns true if OwnerType owns a property whose name is attributeName.
    KRYS_NODISCARD static bool IsKnownAttribute(const QualifiedName &attributeName) noexcept
    {
      return FindAccessor(attributeName);
    }

    // Returns true if OwnerType owns a property whose name is attributeName
    // and its type is SVGAnimatedLength.
    KRYS_NODISCARD static bool IsAnimatedLengthAttribute(const QualifiedName &attributeName) noexcept
    {
      if (const auto *accessor = FindAccessor(attributeName))
      {
        return accessor->IsAnimatedLength();
      }
      return false;
    }

    KRYS_NODISCARD QualifiedName PropertyAttributeName(const Property &property) const noexcept override
    {
      auto attributeName = dom::NullQualifiedName();
      EnumerateRecursively(
        [&](const auto &entry) -> bool
        {
          if (!entry.second->Matches(_owner, property))
          {
            return true;
          }
          attributeName = entry.first;
          return false;
        });
      return attributeName;
    }

    KRYS_NODISCARD QualifiedName
      AnimatedPropertyAttributeName(const AnimatedProperty &animatedProperty) const noexcept override
    {
      auto attributeName = dom::NullQualifiedName();
      EnumerateRecursively(
        [&](const auto &entry) -> bool
        {
          if (!entry.second->Matches(_owner, animatedProperty))
          {
            return true;
          }
          attributeName = entry.first;
          return false;
        });
      return attributeName;
    }

    void SetAnimatedPropertyDirty(const QualifiedName &attributeName,
                                  AnimatedProperty &animatedProperty) const noexcept override
    {
      if (auto *property = FastAnimatedPropertyLookup(_owner, attributeName))
      {
        property->SetDirty();
        return;
      }

      LookupRecursivelyAndApply(attributeName,
                                [&](auto &accessor) { accessor.SetDirty(_owner, animatedProperty); });
    }

    // Detach all the properties recursively from their OwnerTypes.
    void DetachAllProperties() const noexcept override
    {
      EnumerateRecursively(
        [&](const auto &entry) -> bool
        {
          entry.second->Detach(_owner);
          return true;
        });
    }

    KRYS_NODISCARD static AnimatedProperty *
      FastAnimatedPropertyLookup(TOwner &owner, const QualifiedName &attributeName) noexcept
    {
      if constexpr (HasFastPropertyForAttribute<TOwner>)
      {
        return owner.PropertyForAttribute(attributeName);
      }
      else
      {
        (void)owner;
        (void)attributeName;
        return nullptr;
      }
    }

    // Finds the property whose name is attributeName and returns the synchronize
    // string through the associated MemberAccessor.
    KRYS_NODISCARD Maybe<DOMString> Synchronize(const QualifiedName &attributeName) const noexcept override
    {
      if (auto *property = FastAnimatedPropertyLookup(_owner, attributeName))
      {
        return property->Synchronize();
      }

      Maybe<DOMString> value;
      LookupRecursivelyAndApply(attributeName, [&](auto &accessor) { value = accessor.Synchronize(_owner); });
      return value;
    }

    // Enumerate recursively the SVGMemberAccessors of the OwnerType and all its BaseTypes.
    // Collect all the pairs <AttributeName, String> only for the dirty properties.
    KRYS_NODISCARD List<Pair<QualifiedName, DOMString>> SynchronizeAllAttributes() const noexcept override
    {
      List<Pair<QualifiedName, DOMString>> map;
      EnumerateRecursively(
        [&](const auto &entry) -> bool
        {
          if (auto string = entry.second->Synchronize(_owner))
          {
            map.emplace_back(entry.first, krys::move(*string));
          }
          return true;
        });
      return map;
    }

    KRYS_NODISCARD bool
      IsAnimatedPropertyAttribute(const QualifiedName &attributeName) const noexcept override
    {
      if (FastAnimatedPropertyLookup(_owner, attributeName))
      {
        return true;
      }

      bool isAnimatedPropertyAttribute = false;
      LookupRecursivelyAndApply(attributeName, [&](auto &accessor)
                                { isAnimatedPropertyAttribute = accessor.IsAnimatedProperty(); });
      return isAnimatedPropertyAttribute;
    }

    KRYS_NODISCARD bool
      IsAnimatedStylePropertyAttribute(const QualifiedName &attributeName) const noexcept override
    {
      static const Array<const QualifiedName *, 9> animatedStyleAttributes {
        &SVGNames::CxAttr(),    &SVGNames::CyAttr(), &SVGNames::RAttr(),
        &SVGNames::RxAttr(),    &SVGNames::RyAttr(), &SVGNames::HeightAttr(),
        &SVGNames::WidthAttr(), &SVGNames::XAttr(),  &SVGNames::YAttr(),
      };
      return IsAnimatedLengthAttribute(attributeName)
             && std::ranges::any_of(animatedStyleAttributes,
                                    [&](const auto *name) { return *name == attributeName; });
    }

    KRYS_NODISCARD RefPtr<AttributeAnimator> CreateAnimator(const QualifiedName &attributeName,
                                                            AnimationMode animationMode, CalcMode calcMode,
                                                            bool isAccumulated,
                                                            bool isAdditive) const noexcept override
    {
      RefPtr<AttributeAnimator> animator;
      LookupRecursivelyAndApply(attributeName,
                                [&](auto &accessor)
                                {
                                  animator = accessor.CreateAnimator(_owner, attributeName, animationMode,
                                                                     calcMode, isAccumulated, isAdditive);
                                });
      return animator;
    }

    void AppendAnimatedInstance(const QualifiedName &attributeName,
                                AttributeAnimator &animator) const noexcept override
    {
      LookupRecursivelyAndApply(attributeName,
                                [&](auto &accessor) { accessor.AppendAnimatedInstance(_owner, animator); });
    }

  private:
    KRYS_NODISCARD static AttributeNameToAccessorMap &AttributeNameToAccessors() noexcept
    {
      static NeverDestroyed<AttributeNameToAccessorMap> attributeNameToAccessorMap;
      return attributeNameToAccessorMap;
    }

    static void RegisterProperty(const QualifiedName &attributeName,
                                 const MemberAccessor<TOwner> &propertyAccessor) noexcept
    {
      AttributeNameToAccessors().emplace_back(attributeName, &propertyAccessor);
    }

    KRYS_NODISCARD static const MemberAccessor<TOwner> *
      FindAccessor(const QualifiedName &attributeName) noexcept
    {
      for (const auto &[name, accessor] : AttributeNameToAccessors())
      {
        if (name.Matches(attributeName))
        {
          return accessor;
        }
      }
      return nullptr;
    }
  };
}
