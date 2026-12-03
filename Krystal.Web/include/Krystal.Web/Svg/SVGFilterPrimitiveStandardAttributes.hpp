/*
 * Copyright (C) 2004, 2005, 2006, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006 Rob Buis <buis@kde.org>
 * Copyright (C) 2018-2024 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Graphics/Filters/Filter.hpp"
#include "Krystal.Web/Graphics/Filters/FilterEffectGeometry.hpp"
#include "Krystal.Web/Graphics/Filters/FilterPrimitive.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/Svg/Elements/SVGElement.hpp"
#include "Krystal.Web/Svg/Properties/SVGAnimatedPropertyImpl.hpp"
#include "Krystal.Web/Svg/Properties/SVGAnimatedString.hpp"
#include "Krystal.Web/Svg/SVGUnitTypes.hpp"

namespace krys::web
{
  class FilterEffect;
  class GraphicsContext;

  /// @brief A filter primitive element: its subregion and result name, and the filter effect it creates.
  /// @see https://drafts.fxtf.org/filter-effects/#InterfaceSVGFilterPrimitiveStandardAttributes
  class SVGFilterPrimitiveStandardAttributes : public SVGElement
  {
  private:
    RefPtr<FilterEffect> _effect;

    // Spec: If the x/y attribute is not specified, the effect is as if a value of "0%" were specified.
    // Spec: If the width/height attribute is not specified, the effect is as if a value of "100%" were
    // specified.
    Ref<SVGAnimatedLength> _x;
    Ref<SVGAnimatedLength> _y;
    Ref<SVGAnimatedLength> _width;
    Ref<SVGAnimatedLength> _height;
    Ref<SVGAnimatedString> _result;

  public:
    using PropertyRegistry = SVGPropertyOwnerRegistry<SVGFilterPrimitiveStandardAttributes, SVGElement>;

    KRYS_NODISCARD const SVGLengthValue &X() const noexcept
    {
      return _x->CurrentValue();
    }

    KRYS_NODISCARD const SVGLengthValue &Y() const noexcept
    {
      return _y->CurrentValue();
    }

    KRYS_NODISCARD const SVGLengthValue &Width() const noexcept
    {
      return _width->CurrentValue();
    }

    KRYS_NODISCARD const SVGLengthValue &Height() const noexcept
    {
      return _height->CurrentValue();
    }

    KRYS_NODISCARD DOMString Result() const noexcept
    {
      return _result->CurrentValue();
    }

    KRYS_NODISCARD SVGAnimatedLength &XAnimated() noexcept
    {
      return *_x;
    }

    KRYS_NODISCARD SVGAnimatedLength &YAnimated() noexcept
    {
      return *_y;
    }

    KRYS_NODISCARD SVGAnimatedLength &WidthAnimated() noexcept
    {
      return *_width;
    }

    KRYS_NODISCARD SVGAnimatedLength &HeightAnimated() noexcept
    {
      return *_height;
    }

    KRYS_NODISCARD SVGAnimatedString &ResultAnimated() noexcept
    {
      return *_result;
    }

    KRYS_NODISCARD EnumSet<FilterEffectGeometry::Flags> EffectGeometryFlags() const noexcept;

    KRYS_NODISCARD virtual List<DOMStringAtom> FilterEffectInputsNames() const noexcept
    {
      return {};
    }

    KRYS_NODISCARD virtual bool IsIdentity() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual IntOutsets Outsets(const RectF &, SVGUnitTypes::SVGUnitType) const noexcept
    {
      return {};
    }

    KRYS_NODISCARD RefPtr<FilterEffect> GetFilterEffect(const FilterEffectVector &inputs,
                                                        const GraphicsContext &destinationContext) noexcept;

    void PrimitiveAttributeChanged(const QualifiedName &attribute) noexcept;

    void MarkFilterEffectForRepaint() noexcept;

    void MarkFilterEffectForRebuild() noexcept;

    static void InvalidateFilterPrimitiveParent(SVGElement *element) noexcept;

    /// @brief What the primitive does, as its attributes and style give it; none when they make it invalid.
    KRYS_NODISCARD virtual Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept = 0;

  protected:
    SVGFilterPrimitiveStandardAttributes(Document &document,
                                         UniquePtr<SVGPropertyRegistry> &&propertyRegistry,
                                         SVGElementInterface interface) noexcept;

    // Out of line: destroying _effect needs FilterEffect, which this header only forward-declares.
    ~SVGFilterPrimitiveStandardAttributes() noexcept override;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;

    void OnChildrenChanged() noexcept override;

    void PrimitiveAttributeOnChildChanged(const Element &child, const QualifiedName &attribute) noexcept;

    virtual bool SetFilterEffectAttribute(FilterEffect &, const QualifiedName &) noexcept
    {
      return false;
    }

    virtual bool SetFilterEffectAttributeFromChild(FilterEffect &, const Element &,
                                                   const QualifiedName &) noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual RefPtr<FilterEffect>
      CreateFilterEffect(const FilterEffectVector &inputs,
                         const GraphicsContext &destinationContext) const noexcept = 0;

  private:
    KRYS_NODISCARD bool IsFilterEffect() const noexcept override
    {
      return true;
    }

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(RenderStyle &&) noexcept override;

    KRYS_NODISCARD bool RendererIsNeeded(const RenderStyle &) noexcept override;

    KRYS_NODISCARD bool ChildShouldCreateRenderer(const Node &) const noexcept override
    {
      return false;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFilterPrimitiveStandardAttributes)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &element) noexcept
  {
    return element.IsFilterEffect();
  }
  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
