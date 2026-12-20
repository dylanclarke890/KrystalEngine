/*
 * Copyright (C) 2019-2024 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/SVG/Properties/PrimitivePropertyAnimatorImpl.hpp"
#include "Krystal.Web/SVG/Properties/ValuePropertyAnimatorImpl.hpp"
#include "Krystal.Web/SVG/Properties/ValuePropertyListAnimatorImpl.hpp"
#include "Krystal.Web/SVG/SVGLength.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web::svg
{
  /// @brief Makes the animators of an element's presentation attributes, which animate its animated style
  /// properties; the animators of one attribute share the value they animate.
  class PropertyAnimatorFactory
  {
    using PropertyCreator = Ref<Property> (*)() noexcept;
    using AnimatorCreator = Ref<AttributeAnimator> (*)(const QualifiedName &, Ref<Property> &&, AnimationMode,
                                                       CalcMode, bool, bool) noexcept;

    // This list maps an attribute name to a pair of static methods. The first one creates a shared
    // Ref<Property> for the value type of this attribute. The second creates the animator given the
    // attribute name and the shared Ref<Property>.
    struct AttributeAnimatorCreator
    {
      const QualifiedName *Name;
      PropertyCreator CreateProperty;
      AnimatorCreator CreateAnimator;
    };

  private:
    List<Pair<QualifiedName, Ref<Property>>> _attributeProperty;

  public:
    PropertyAnimatorFactory() noexcept = default;

    KRYS_NODISCARD static bool IsKnownAttribute(const QualifiedName &attributeName) noexcept
    {
      return FindCreator(attributeName);
    }

    KRYS_NODISCARD RefPtr<AttributeAnimator> CreateAnimator(const QualifiedName &attributeName,
                                                            AnimationMode animationMode, CalcMode calcMode,
                                                            bool isAccumulated, bool isAdditive) noexcept
    {
      const auto *creator = FindCreator(attributeName);
      if (!creator)
      {
        return nullptr;
      }

      auto iterator = std::ranges::find_if(_attributeProperty,
                                           [&](const auto &entry) { return entry.first == attributeName; });
      if (iterator == _attributeProperty.end())
      {
        _attributeProperty.emplace_back(attributeName, creator->CreateProperty());
        iterator = _attributeProperty.end() - 1;
      }

      return creator->CreateAnimator(attributeName, Ref {iterator->second}, animationMode, calcMode,
                                     isAccumulated, isAdditive);
    }

    void AnimatorWillBeDeleted(const QualifiedName &attributeName) noexcept
    {
      auto iterator = std::ranges::find_if(_attributeProperty,
                                           [&](const auto &entry) { return entry.first == attributeName; });
      if (iterator == _attributeProperty.end())
      {
        return;
      }

      // If refCount = 1 (in the animator) + 1 (in _attributeProperty) = 2, the entry can be deleted.
      if (iterator->second->GetRefCount() == 2)
      {
        _attributeProperty.erase(iterator);
      }
    }

  private:
    template <typename TProperty>
    KRYS_NODISCARD static Ref<Property> CreateValueProperty() noexcept
    {
      return ValueProperty<TProperty>::Create();
    }

    KRYS_NODISCARD static Ref<Property> CreateLength() noexcept
    {
      return SVGLength::Create();
    }

    KRYS_NODISCARD static Ref<Property> CreateLengthList() noexcept
    {
      return SVGLengthList::Create();
    }

    template <typename TAnimator>
    KRYS_NODISCARD static Ref<AttributeAnimator>
      Create(const QualifiedName &attributeName, Ref<Property> &&property, AnimationMode animationMode,
             CalcMode calcMode, bool isAccumulated, bool isAdditive) noexcept
    {
      return TAnimator::Create(attributeName, krys::move(property), animationMode, calcMode, isAccumulated,
                               isAdditive);
    }

    KRYS_NODISCARD static const AttributeAnimatorCreator *
      FindCreator(const QualifiedName &attributeName) noexcept
    {
      for (const auto &creator : AttributeAnimatorCreators())
      {
        if (*creator.Name == attributeName)
        {
          return &creator;
        }
      }
      return nullptr;
    }

    KRYS_NODISCARD static const List<AttributeAnimatorCreator> &AttributeAnimatorCreators() noexcept
    {
      constexpr auto color = &CreateValueProperty<Colour>;
      constexpr auto number = &CreateValueProperty<float>;
      constexpr auto string = &CreateValueProperty<DOMString>;
      constexpr auto colorAnimator = &Create<SVGColorAnimator>;
      constexpr auto lengthAnimator = &Create<LengthAnimator>;
      constexpr auto lengthListAnimator = &Create<LengthListAnimator>;
      constexpr auto numberAnimator = &Create<SVGNumberAnimator>;
      constexpr auto stringAnimator = &Create<SVGStringAnimator>;

      static const List<AttributeAnimatorCreator> creators {
        {&SVGNames::ColorAttr(), color, colorAnimator},
        {&SVGNames::FillAttr(), color, colorAnimator},
        {&SVGNames::FloodColorAttr(), color, colorAnimator},
        {&SVGNames::LightingColorAttr(), color, colorAnimator},
        {&SVGNames::StopColorAttr(), color, colorAnimator},
        {&SVGNames::StrokeAttr(), color, colorAnimator},

        {&SVGNames::FontSizeAttr(), &CreateLength, lengthAnimator},
        {&SVGNames::LetterSpacingAttr(), &CreateLength, lengthAnimator},
        {&SVGNames::StrokeDashoffsetAttr(), &CreateLength, lengthAnimator},
        {&SVGNames::StrokeWidthAttr(), &CreateLength, lengthAnimator},
        {&SVGNames::WordSpacingAttr(), &CreateLength, lengthAnimator},

        {&SVGNames::StrokeDasharrayAttr(), &CreateLengthList, lengthListAnimator},

        {&SVGNames::FillOpacityAttr(), number, numberAnimator},
        {&SVGNames::FloodOpacityAttr(), number, numberAnimator},
        {&SVGNames::OpacityAttr(), number, numberAnimator},
        {&SVGNames::StopOpacityAttr(), number, numberAnimator},
        {&SVGNames::StrokeMiterlimitAttr(), number, numberAnimator},
        {&SVGNames::StrokeOpacityAttr(), number, numberAnimator},

        {&SVGNames::AlignmentBaselineAttr(), string, stringAnimator},
        {&SVGNames::BaselineShiftAttr(), string, stringAnimator},
        {&SVGNames::ClipPathAttr(), string, stringAnimator},
        {&SVGNames::ClipRuleAttr(), string, stringAnimator},
        {&SVGNames::ColorInterpolationAttr(), string, stringAnimator},
        {&SVGNames::ColorInterpolationFiltersAttr(), string, stringAnimator},
        {&SVGNames::CursorAttr(), string, stringAnimator},
        {&SVGNames::DisplayAttr(), string, stringAnimator},
        {&SVGNames::DominantBaselineAttr(), string, stringAnimator},
        {&SVGNames::FillRuleAttr(), string, stringAnimator},
        {&SVGNames::FilterAttr(), string, stringAnimator},
        {&SVGNames::FontFamilyAttr(), string, stringAnimator},
        {&SVGNames::FontStretchAttr(), string, stringAnimator},
        {&SVGNames::FontStyleAttr(), string, stringAnimator},
        {&SVGNames::FontVariantAttr(), string, stringAnimator},
        {&SVGNames::FontWeightAttr(), string, stringAnimator},
        {&SVGNames::ImageRenderingAttr(), string, stringAnimator},
        {&SVGNames::MarkerEndAttr(), string, stringAnimator},
        {&SVGNames::MarkerMidAttr(), string, stringAnimator},
        {&SVGNames::MarkerStartAttr(), string, stringAnimator},
        {&SVGNames::MaskAttr(), string, stringAnimator},
        {&SVGNames::MaskTypeAttr(), string, stringAnimator},
        {&SVGNames::OverflowAttr(), string, stringAnimator},
        {&SVGNames::PaintOrderAttr(), string, stringAnimator},
        {&SVGNames::PointerEventsAttr(), string, stringAnimator},
        {&SVGNames::ShapeRenderingAttr(), string, stringAnimator},
        {&SVGNames::StrokeLinecapAttr(), string, stringAnimator},
        {&SVGNames::StrokeLinejoinAttr(), string, stringAnimator},
        {&SVGNames::TextAnchorAttr(), string, stringAnimator},
        {&SVGNames::TextDecorationAttr(), string, stringAnimator},
        {&SVGNames::TextRenderingAttr(), string, stringAnimator},
        {&SVGNames::VectorEffectAttr(), string, stringAnimator},
        {&SVGNames::VisibilityAttr(), string, stringAnimator},
      };
      return creators;
    }
  };
}
