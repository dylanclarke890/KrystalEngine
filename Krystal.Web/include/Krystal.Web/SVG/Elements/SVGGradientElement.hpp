/*
 * Copyright (C) 2004, 2005, 2006, 2008 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006 Rob Buis <buis@kde.org>
 * Copyright (C) 2018-2019 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/SVGTransformList.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"
#include "Krystal.Web/SVG/SVGURIReference.hpp"

namespace krys
{
  struct GradientStop;
}

namespace krys::web
{
  enum SVGSpreadMethodType : uint8
  {
    SVGSpreadMethodUnknown = 0,
    SVGSpreadMethodPad,
    SVGSpreadMethodReflect,
    SVGSpreadMethodRepeat,
  };

  template <>
  struct svg::PropertyTraits<SVGSpreadMethodType>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return SVGSpreadMethodRepeat;
    }

    KRYS_NODISCARD static DOMString ToString(SVGSpreadMethodType type) noexcept
    {
      switch (type)
      {
        case SVGSpreadMethodUnknown:
        {
          return {};
        }
        case SVGSpreadMethodPad:
        {
          return u8"pad";
        }
        case SVGSpreadMethodReflect:
        {
          return u8"reflect";
        }
        case SVGSpreadMethodRepeat:
        {
          return u8"repeat";
        }
      }

      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static SVGSpreadMethodType FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"pad")
      {
        return SVGSpreadMethodPad;
      }
      if (value == u8"reflect")
      {
        return SVGSpreadMethodReflect;
      }
      if (value == u8"repeat")
      {
        return SVGSpreadMethodRepeat;
      }
      return SVGSpreadMethodUnknown;
    }
  };

  /// @brief The base of the gradient elements: their stops, spread method, units and transform.
  /// @see https://svgwg.org/svg2-draft/pservers.html#InterfaceSVGGradientElement
  class SVGGradientElement : public SVGElement, public SVGURIReference
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGGradientElement);

  private:
    Ref<SVGAnimatedEnumeration> _spreadMethod;
    Ref<SVGAnimatedEnumeration> _gradientUnits;
    Ref<SVGAnimatedTransformList> _gradientTransform;

  public:
    enum : uint8
    {
      SVG_SPREADMETHOD_UNKNOWN = SVGSpreadMethodUnknown,
      SVG_SPREADMETHOD_PAD = SVGSpreadMethodPad,
      SVG_SPREADMETHOD_REFLECT = SVGSpreadMethodReflect,
      SVG_SPREADMETHOD_REPEAT = SVGSpreadMethodRepeat,
    };

    KRYS_NODISCARD List<GradientStop> BuildStops() noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGGradientElement, SVGElement, SVGURIReference>;

    KRYS_NODISCARD SVGSpreadMethodType SpreadMethod() const noexcept
    {
      return _spreadMethod->CurrentValue<SVGSpreadMethodType>();
    }

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType GradientUnits() const noexcept
    {
      return _gradientUnits->CurrentValue<SVGUnitTypes::SVGUnitType>();
    }

    KRYS_NODISCARD const SVGTransformList &GradientTransform() const noexcept
    {
      return _gradientTransform->CurrentValue();
    }

    KRYS_NODISCARD SVGAnimatedEnumeration &SpreadMethodAnimated() noexcept
    {
      return *_spreadMethod;
    }

    KRYS_NODISCARD SVGAnimatedEnumeration &GradientUnitsAnimated() noexcept
    {
      return *_gradientUnits;
    }

    KRYS_NODISCARD SVGAnimatedTransformList &GradientTransformAnimated() noexcept
    {
      return *_gradientTransform;
    }

  protected:
    SVGGradientElement(Document &, UniquePtr<svg::PropertyRegistry> &&, svg::ElementInterface) noexcept;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;

    void InvalidateGradientResource() noexcept;

  private:
    KRYS_NODISCARD bool NeedsPendingResourceHandling() const noexcept override
    {
      return false;
    }

    void OnChildrenChanged() noexcept override;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGGradientElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &element) noexcept
  {
    return element.IsSVGRadialGradientElement() || element.IsSVGLinearGradientElement();
  }
  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
