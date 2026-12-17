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

#include "Krystal.Web/CSS/WillChange/Computed/WillChange.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/WillChange/Specified/WillChange.hpp"
#include <algorithm>

namespace krys::web::css::computed
{
  // MARK: AnimatableFeature
  AnimatableFeature::AnimatableFeature(Feature willChange, PropertyId willChangeProperty) noexcept
  {
    switch (willChange)
    {
      case Feature::Property:
      {
        krys_debug_assert(willChangeProperty != PropertyId::Invalid);
        _cssPropertyId = static_cast<uint16>(willChangeProperty);
        KRYS_FALLTHROUGH;
      }
      case Feature::ScrollPosition:
      case Feature::Contents:
      {
        _feature = willChange;
        break;
      }
    }
  }

  // "If any non-initial value of a property would create a stacking context on the element,
  // specifying that property in will-change must create a stacking context on the element."
  bool AnimatableFeature::PropertyCreatesStackingContext(PropertyId property) noexcept
  {
    switch (property)
    {
      case PropertyId::Perspective:
      case PropertyId::Scale:
      case PropertyId::Rotate:
      case PropertyId::Translate:
      case PropertyId::Transform:
      case PropertyId::TransformStyle:
      case PropertyId::OffsetPath:
      case PropertyId::ClipPath:
      case PropertyId::Mask:
      case PropertyId::Opacity:
      case PropertyId::Position:
      case PropertyId::ZIndex:
      case PropertyId::MixBlendMode:
      case PropertyId::Isolation:
      case PropertyId::Filter:
      case PropertyId::BackdropFilter:
      case PropertyId::MaskImage:
      case PropertyId::MaskBorder:
      case PropertyId::Contain:        return true;
      default:                         return false;
    }
  }

  bool AnimatableFeature::PropertyTriggersCompositing(PropertyId property) noexcept
  {
    switch (property)
    {
      case PropertyId::Opacity:
      case PropertyId::Filter:
      case PropertyId::BackdropFilter: return true;
      default:                         return false;
    }
  }

  bool AnimatableFeature::PropertyTriggersCompositingOnBoxesOnly(PropertyId property) noexcept
  {
    // Don't trigger for perspective and transform-style, because those
    // only do compositing if they have a 3d-transformed descendant and
    // we don't want to do compositing all the time.
    switch (property)
    {
      case PropertyId::Scale:
      case PropertyId::Rotate:
      case PropertyId::Translate:
      case PropertyId::Transform:
      case PropertyId::OffsetPath: return true;
      default:                     return false;
    }
  }

  bool AnimatableFeatures::Data::ContainsScrollPosition() const noexcept
  {
    return std::ranges::any_of(_animatableFeatures, [](const auto &feature)
                               { return feature.GetFeature() == Feature::ScrollPosition; });
  }

  bool AnimatableFeatures::Data::ContainsContents() const noexcept
  {
    return std::ranges::any_of(_animatableFeatures,
                               [](const auto &feature) { return feature.GetFeature() == Feature::Contents; });
  }

  bool AnimatableFeatures::Data::ContainsProperty(PropertyId property) const noexcept
  {
    return std::ranges::any_of(_animatableFeatures,
                               [&](const auto &feature) { return feature.Property() == property; });
  }

  bool
    AnimatableFeatures::Data::CreatesContainingBlockForAbsolutelyPositioned(bool isRootElement) const noexcept
  {
    return CreatesContainingBlockForOutOfFlowPositioned(isRootElement)
           || ContainsProperty(PropertyId::Position);
  }

  bool
    AnimatableFeatures::Data::CreatesContainingBlockForOutOfFlowPositioned(bool isRootElement) const noexcept
  {
    return ContainsProperty(PropertyId::Perspective)
           // CSS transforms
           || ContainsProperty(PropertyId::Transform) || ContainsProperty(PropertyId::TransformStyle)
           || ContainsProperty(PropertyId::Translate) || ContainsProperty(PropertyId::Rotate)
           || ContainsProperty(PropertyId::Scale)
           || ContainsProperty(PropertyId::OffsetPath)
           // CSS containment
           || ContainsProperty(PropertyId::Contain)
           // CSS filter & backdrop-filter
           || (ContainsProperty(PropertyId::BackdropFilter) && !isRootElement)
           || (ContainsProperty(PropertyId::Filter) && !isRootElement);
  }

  bool AnimatableFeatures::Data::CanBeBackdropRoot() const noexcept
  {
    return ContainsProperty(PropertyId::Opacity) || ContainsProperty(PropertyId::BackdropFilter)
           || ContainsProperty(PropertyId::ClipPath) || ContainsProperty(PropertyId::Filter)
           || ContainsProperty(PropertyId::MixBlendMode) || ContainsProperty(PropertyId::Mask);
  }

  void AnimatableFeatures::Data::AddFeature(Feature feature, PropertyId propertyId) noexcept
  {
    krys_debug_assert(feature == Feature::Property || propertyId == PropertyId::Invalid);
    _animatableFeatures.emplace_back(feature, propertyId);

    _canCreateStackingContext |= AnimatableFeature::PropertyCreatesStackingContext(propertyId);
    _canTriggerCompositingOnInline |= AnimatableFeature::PropertyTriggersCompositing(propertyId);
    _canTriggerCompositing |=
      _canTriggerCompositingOnInline | AnimatableFeature::PropertyTriggersCompositingOnBoxesOnly(propertyId);
  }

  // MARK: AnimatableFeatures::Data
  bool AnimatableFeatures::Data::operator==(const AnimatableFeatures::Data &other) const noexcept
  {
    return _animatableFeatures == other._animatableFeatures;
  }
}

namespace krys::web::css::traits
{
  computed::WillChange ToComputed<computed::WillChange>::operator()(const specified::WillChange &value,
                                                                    const ComputationContext &) noexcept
  {
    // FIXME: This should also be storing <custom-ident> values that aren't valid PropertyIds for
    // computed value serialization.
    using Feature = computed::AnimatableFeature::Feature;
    const auto *features = std::get_if<CommaSeparated<SmallList<specified::AnimateableFeature, 0>>>(&value);
    if (!features)
    {
      return keywords::Auto {};
    }

    auto result = computed::AnimatableFeatures {};
    for (const auto &feature : *features)
    {
      krys::SwitchOn(
        feature, [&](keywords::ScrollPosition) { result.AddFeature(Feature::ScrollPosition); },
        [&](keywords::Contents) { result.AddFeature(Feature::Contents); },
        [&](const PropertyIdentifier &property)
        {
          if (IsExposed(property.Value))
          {
            result.AddFeature(Feature::Property, property.Value);
          }
        },
        [](const CustomIdentifier &) {});
    }
    return result;
  }
}
