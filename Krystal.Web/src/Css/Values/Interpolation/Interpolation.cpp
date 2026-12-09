/*
 * Copyright (C) 2007-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2012, 2013 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2025 Sam Weinig. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Values/Interpolation/Interpolation.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/Css/Resolution/StyleScope.hpp"
#include "Krystal.Web/Css/Transforms/Computed/TransformList.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationClient.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationWrapperBase.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationWrapperMap.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::lerp
{
  namespace
  {
    // MARK: - Standard property interpolation support

    void InterpolateStandardProperty(css::PropertyId property, RenderStyle &destination,
                                     const RenderStyle &from, const RenderStyle &to, double progress,
                                     CompositeOperation compositeOperation,
                                     IterationCompositeOperation iterationCompositeOperation,
                                     double currentIteration, const Client &client) noexcept
    {
      krys_debug_assert(property != css::PropertyId::Invalid && property != css::PropertyId::Custom);

      auto *wrapper = WrapperMap::Singleton().GetWrapper(property);
      if (!wrapper)
      {
        return;
      }

      auto isDiscrete = !wrapper->CanInterpolate(from, to, compositeOperation);
      Context context {from, to,
                       BlendingContext {progress, isDiscrete, compositeOperation, iterationCompositeOperation,
                                        currentIteration},
                       property, &client};
      if (!css::AnimationUsesNonNormalizedDiscreteInterpolation(property))
      {
        context.NormalizeProgress();
      }
      wrapper->Interpolate(destination, from, to, context);
    }

    // MARK: - Custom property interpolation support

    /// @brief The values of @p from and @p to blended, if they're both values or both lists that can be, or
    /// else whichever is nearer.
    // https://drafts.css-houdini.org/css-properties-values-api-1/#animation-behavior-of-custom-properties
    KRYS_NODISCARD Ref<const css::computed::CustomProperty>
      InterpolatedCustomProperty(const css::computed::CustomProperty &from,
                                 const css::computed::CustomProperty &to, const Context &context) noexcept
    {
      using css::computed::CustomProperty;
      const auto *fromValue = std::get_if<css::computed::CustomPropertyValue>(&from.GetValue());
      const auto *toValue = std::get_if<css::computed::CustomPropertyValue>(&to.GetValue());
      if (fromValue && toValue && css::CanBlend(*fromValue, *toValue))
      {
        return CustomProperty::CreateForValue(from.GetName(), css::Blend(*fromValue, *toValue, context));
      }

      const auto *fromList = std::get_if<css::computed::CustomPropertyValueList>(&from.GetValue());
      const auto *toList = std::get_if<css::computed::CustomPropertyValueList>(&to.GetValue());
      if (fromList && toList && css::CanBlend(*fromList, *toList))
      {
        return CustomProperty::CreateForValueList(from.GetName(), css::Blend(*fromList, *toList, context));
      }

      return ShareRef(context.Progress < 0.5 ? from : to);
    }

    KRYS_NODISCARD Pair<const css::computed::CustomProperty *, const css::computed::CustomProperty *>
      CustomPropertyValuesForInterpolation(const CSSOMStringAtom &customProperty,
                                           const RenderStyle &fromStyle, const RenderStyle &toStyle) noexcept
    {
      return {fromStyle.CustomPropertyValue(customProperty), toStyle.CustomPropertyValue(customProperty)};
    }

    void InterpolateCustomProperty(const CSSOMStringAtom &customProperty, RenderStyle &destination,
                                   const RenderStyle &from, const RenderStyle &to, double progress,
                                   CompositeOperation compositeOperation,
                                   IterationCompositeOperation iterationCompositeOperation,
                                   double currentIteration, const Client &client) noexcept
    {
      Context context {
        from, to,
        BlendingContext {progress, false, compositeOperation, iterationCompositeOperation, currentIteration},
        customProperty, &client};

      auto [fromValue, toValue] = CustomPropertyValuesForInterpolation(customProperty, from, to);
      if (!fromValue || !toValue)
      {
        return;
      }

      bool isInherited =
        client.Document()->StyleScope().GetCustomPropertyRegistry().IsInherited(customProperty);
      destination.SetCustomPropertyValue(InterpolatedCustomProperty(*fromValue, *toValue, context),
                                         isInherited);
    }
  }

  // MARK: - Exposed functions

  bool IsAdditiveOrCumulative(const AnimatableCSSProperty &property) noexcept
  {
    return std::visit(
      krys::CreateVisitor([](css::PropertyId propertyId)
                          { return !css::AnimationUsesNonAdditiveOrCumulativeInterpolation(propertyId); },
                          [](const CSSOMStringAtom &) { return true; }),
      property);
  }

  bool IsAccelerated(const AnimatableCSSProperty &property, const Settings &settings) noexcept
  {
    return std::visit(krys::CreateVisitor([&](css::PropertyId propertyId)
                                          { return css::AnimationIsAccelerated(propertyId, settings); },
                                          [](const CSSOMStringAtom &) { return false; }),
                      property);
  }

  bool CanInterpolate(const AnimatableCSSProperty &property) noexcept
  {
    return std::visit(krys::CreateVisitor(
                        [](css::PropertyId propertyId)
                        {
                          return propertyId == css::PropertyId::Custom
                                 || WrapperMap::Singleton().GetWrapper(propertyId) != nullptr;
                        },
                        [](const CSSOMStringAtom &)
                        {
                          // FIXME: This should only be true for properties that are registered custom
                          // properties.
                          return true;
                        }),
                      property);
  }

  bool Equals(const AnimatableCSSProperty &property, const RenderStyle &a, const RenderStyle &b,
              const web::Document &) noexcept
  {
    return std::visit(krys::CreateVisitor(
                        [&](css::PropertyId propertyId)
                        {
                          if (auto *wrapper = WrapperMap::Singleton().GetWrapper(propertyId))
                          {
                            return wrapper->Equals(a, b);
                          }
                          return true;
                        },
                        [&](const CSSOMStringAtom &customProperty)
                        {
                          auto [aCustomPropertyValue, bCustomPropertyValue] =
                            CustomPropertyValuesForInterpolation(customProperty, a, b);
                          if (aCustomPropertyValue && bCustomPropertyValue)
                          {
                            return *aCustomPropertyValue == *bCustomPropertyValue;
                          }
                          return !aCustomPropertyValue && !bCustomPropertyValue;
                        }),
                      property);
  }

  bool CanInterpolate(const AnimatableCSSProperty &property, const RenderStyle &a, const RenderStyle &b,
                      const web::Document &) noexcept
  {
    return std::visit(
      krys::CreateVisitor(
        [&](css::PropertyId propertyId)
        {
          if (auto *wrapper = WrapperMap::Singleton().GetWrapper(propertyId))
          {
            return wrapper->CanInterpolate(a, b, CompositeOperation::Replace);
          }
          return true;
        },
        [&](const CSSOMStringAtom &customProperty)
        {
          auto [aCustomPropertyValue, bCustomPropertyValue] =
            CustomPropertyValuesForInterpolation(customProperty, a, b);
          if (!aCustomPropertyValue || !bCustomPropertyValue || aCustomPropertyValue == bCustomPropertyValue)
          {
            return false;
          }
          return krys::SwitchOn(
            aCustomPropertyValue->GetValue(),
            [&]<OneOf<css::computed::CustomPropertyValue, css::computed::CustomPropertyValueList> T>(
              const T &aValue)
            {
              const auto *bValue = std::get_if<T>(&bCustomPropertyValue->GetValue());
              return bValue && aValue != *bValue && css::CanBlend(aValue, *bValue);
            },
            [](const auto &) { return false; });
        }),
      property);
  }

  void Interpolate(const AnimatableCSSProperty &property, RenderStyle &destination, const RenderStyle &from,
                   const RenderStyle &to, double progress, CompositeOperation compositeOperation,
                   IterationCompositeOperation iterationCompositeOperation, double currentIteration,
                   const Client &client) noexcept
  {
    std::visit(
      krys::CreateVisitor(
        [&](css::PropertyId propertyId)
        {
          InterpolateStandardProperty(propertyId, destination, from, to, progress, compositeOperation,
                                      iterationCompositeOperation, currentIteration, client);
        },
        [&](const CSSOMStringAtom &customProperty)
        {
          InterpolateCustomProperty(customProperty, destination, from, to, progress, compositeOperation,
                                    iterationCompositeOperation, currentIteration, client);
        }),
      property);
  }

  void Interpolate(const AnimatableCSSProperty &property, RenderStyle &destination, const RenderStyle &from,
                   const RenderStyle &to, double progress, CompositeOperation compositeOperation,
                   const Client &client) noexcept
  {
    Interpolate(property, destination, from, to, progress, compositeOperation,
                IterationCompositeOperation::Replace, 0, client);
  }

  bool RequiresInterpolationForAccumulativeIteration(const AnimatableCSSProperty &property,
                                                     const RenderStyle &a, const RenderStyle &b,
                                                     const Client &) noexcept
  {
    return std::visit(
      krys::CreateVisitor(
        [&](css::PropertyId propertyId)
        {
          if (auto *wrapper = WrapperMap::Singleton().GetWrapper(propertyId))
          {
            return wrapper->RequiresInterpolationForAccumulativeIteration(a, b);
          }
          return false;
        },
        [&](const CSSOMStringAtom &customProperty)
        {
          auto [from, to] = CustomPropertyValuesForInterpolation(customProperty, a, b);
          if (!from || !to)
          {
            return false;
          }

          return krys::SwitchOn(
            from->GetValue(),
            [&]<OneOf<css::computed::CustomPropertyValue, css::computed::CustomPropertyValueList> T>(
              const T &fromValue)
            {
              const auto *toValue = std::get_if<T>(&to->GetValue());
              return toValue && css::RequiresInterpolationForAccumulativeIteration(fromValue, *toValue);
            },
            [](const auto &) { return false; });
        }),
      property);
  }
}
