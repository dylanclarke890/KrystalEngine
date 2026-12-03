/*
 * Copyright (C) 2004, 2005, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006 Rob Buis <buis@kde.org>
 * Copyright (C) 2018-2022 Apple Inc. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#pragma once

#include "Krystal.Web/Graphics/Filters/FEComposite.hpp"
#include "Krystal.Web/Svg/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  template <>
  struct SVGPropertyTraits<CompositeOperationType>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return static_cast<uint32>(CompositeOperationType::FECOMPOSITE_OPERATOR_LIGHTER);
    }

    KRYS_NODISCARD static DOMString ToString(CompositeOperationType type) noexcept
    {
      switch (type)
      {
        case CompositeOperationType::FECOMPOSITE_OPERATOR_UNKNOWN:    return {};
        case CompositeOperationType::FECOMPOSITE_OPERATOR_OVER:       return u8"over";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_IN:         return u8"in";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_OUT:        return u8"out";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_ATOP:       return u8"atop";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_XOR:        return u8"xor";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_ARITHMETIC: return u8"arithmetic";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_LIGHTER:    return u8"lighter";
      }

      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static CompositeOperationType FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"arithmetic")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_ARITHMETIC;
      }
      if (value == u8"atop")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_ATOP;
      }
      if (value == u8"in")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_IN;
      }
      if (value == u8"lighter")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_LIGHTER;
      }
      if (value == u8"out")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_OUT;
      }
      if (value == u8"over")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_OVER;
      }
      if (value == u8"xor")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_XOR;
      }
      return CompositeOperationType::FECOMPOSITE_OPERATOR_UNKNOWN;
    }
  };

  /// @brief The `<feComposite>` element: its two inputs, combined by a Porter-Duff or arithmetic operator.
  /// @see https://drafts.fxtf.org/filter-effects/#InterfaceSVGFECompositeElement
  class SVGFECompositeElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFECompositeElement);

  private:
    Ref<SVGAnimatedString> _in1;
    Ref<SVGAnimatedString> _in2;
    Ref<SVGAnimatedEnumeration> _svgOperator;
    Ref<SVGAnimatedNumber> _k1;
    Ref<SVGAnimatedNumber> _k2;
    Ref<SVGAnimatedNumber> _k3;
    Ref<SVGAnimatedNumber> _k4;

  public:
    explicit SVGFECompositeElement(Document &document) noexcept;

    KRYS_NODISCARD DOMString In1() const noexcept
    {
      return _in1->CurrentValue();
    }

    KRYS_NODISCARD DOMString In2() const noexcept
    {
      return _in2->CurrentValue();
    }

    KRYS_NODISCARD CompositeOperationType SVGOperator() const noexcept
    {
      return _svgOperator->CurrentValue<CompositeOperationType>();
    }

    KRYS_NODISCARD float K1() const noexcept
    {
      return _k1->CurrentValue();
    }

    KRYS_NODISCARD float K2() const noexcept
    {
      return _k2->CurrentValue();
    }

    KRYS_NODISCARD float K3() const noexcept
    {
      return _k3->CurrentValue();
    }

    KRYS_NODISCARD float K4() const noexcept
    {
      return _k4->CurrentValue();
    }

    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

    KRYS_NODISCARD SVGAnimatedString &In2Animated() noexcept
    {
      return *_in2;
    }

    KRYS_NODISCARD SVGAnimatedEnumeration &SVGOperatorAnimated() noexcept
    {
      return *_svgOperator;
    }

    KRYS_NODISCARD SVGAnimatedNumber &K1Animated() noexcept
    {
      return *_k1;
    }

    KRYS_NODISCARD SVGAnimatedNumber &K2Animated() noexcept
    {
      return *_k2;
    }

    KRYS_NODISCARD SVGAnimatedNumber &K3Animated() noexcept
    {
      return *_k3;
    }

    KRYS_NODISCARD SVGAnimatedNumber &K4Animated() noexcept
    {
      return *_k4;
    }

    using PropertyRegistry =
      SVGPropertyOwnerRegistry<SVGFECompositeElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    bool SetFilterEffectAttribute(FilterEffect &effect, const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD List<DOMStringAtom> FilterEffectInputsNames() const noexcept final
    {
      return {DOMStringAtom(In1()), DOMStringAtom(In2())};
    }

    KRYS_NODISCARD RefPtr<FilterEffect>
      CreateFilterEffect(const FilterEffectVector &inputs,
                         const GraphicsContext &destinationContext) const noexcept final;

    KRYS_NODISCARD Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFECompositeElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFECompositeElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
