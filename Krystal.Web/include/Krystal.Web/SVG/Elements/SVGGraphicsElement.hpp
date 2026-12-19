/*
 * Copyright (C) 2004, 2005, 2008 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006, 2007 Rob Buis <buis@kde.org>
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

#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/SVGTests.hpp"
#include "Krystal.Web/SVG/SVGTransformList.hpp"

namespace krys::web
{
  class SVGMatrix;
  class SVGRect;

  /// @brief An element that renders graphics: it has a transform, and takes part in conditional processing.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGGraphicsElement
  class SVGGraphicsElement : public SVGElement, public SVGTests
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGGraphicsElement);

  private:
    // Used by <animateMotion>
    UniquePtr<AffineTransform> _supplementalTransform;

    // Used to isolate blend operations caused by masking.
    bool _shouldIsolateBlending {false};

    Ref<SVGAnimatedTransformList> _transform;

  public:
    enum StyleUpdateStrategy : uint8
    {
      AllowStyleUpdate,
      DisallowStyleUpdate,
    };

    ~SVGGraphicsElement() noexcept override;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGraphicsElement__getCTM
    KRYS_NODISCARD Ref<SVGMatrix> GetCTMForBindings() noexcept;

    /// @brief The transform from the element's coordinate system to its nearest viewport's.
    KRYS_NODISCARD AffineTransform GetCTM(StyleUpdateStrategy = AllowStyleUpdate) noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGraphicsElement__getScreenCTM
    KRYS_NODISCARD Ref<SVGMatrix> GetScreenCTMForBindings() noexcept;

    /// @brief The transform from the element's coordinate system to the document's viewport.
    KRYS_NODISCARD AffineTransform GetScreenCTM(StyleUpdateStrategy = AllowStyleUpdate) noexcept;

    KRYS_NODISCARD AffineTransform LocalCoordinateSpaceTransform(svg::TransformScope) const noexcept override
    {
      return AnimatedLocalTransform();
    }

    /// @brief The element's transform: its `transform` property or attribute, about its transform origin, and
    /// any from `<animateMotion>`.
    KRYS_NODISCARD virtual AffineTransform AnimatedLocalTransform() const noexcept;

    KRYS_NODISCARD AffineTransform *EnsureSupplementalTransform() noexcept override;

    KRYS_NODISCARD AffineTransform *SupplementalTransform() const noexcept override
    {
      return _supplementalTransform.get();
    }

    KRYS_NODISCARD virtual bool HasTransformRelatedAttributes() const noexcept
    {
      return !Transform().Concatenate().IsIdentity() || _supplementalTransform;
    }

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGraphicsElement__getBBox
    KRYS_NODISCARD Ref<SVGRect> GetBBoxForBindings() noexcept;

    /// @brief The element's object bounding box, after updating layout if @p styleUpdateStrategy allows.
    KRYS_NODISCARD virtual RectF GetBBox(StyleUpdateStrategy styleUpdateStrategy = AllowStyleUpdate) noexcept;

    KRYS_NODISCARD bool ShouldIsolateBlending() const noexcept
    {
      return _shouldIsolateBlending;
    }

    void SetShouldIsolateBlending(bool isolate) noexcept
    {
      _shouldIsolateBlending = isolate;
    }

    // "base class" methods for all the elements which render as paths
    KRYS_NODISCARD virtual Path ToClipPath() noexcept;

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&) noexcept override;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGGraphicsElement, SVGElement, SVGTests>;

    KRYS_NODISCARD const SVGTransformList &Transform() const noexcept
    {
      return _transform->CurrentValue();
    }

    KRYS_NODISCARD SVGAnimatedTransformList &TransformAnimated() noexcept
    {
      return *_transform;
    }

  protected:
    SVGGraphicsElement(Document &document, UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                       svg::ElementInterface interface, svg::ElementFlags flags = svg::ElementFlags {},
                       dom::NodeFlags nodeFlags = dom::NodeFlags {}) noexcept;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;

  private:
    KRYS_NODISCARD AffineTransform ComputeTransform(svg::TransformScope, StyleUpdateStrategy) noexcept;
  };
}

namespace krys::web::svg
{
  /// @brief The nearest ancestor (crossing shadow boundaries) of @p element that establishes a viewport: an
  /// `<svg>`, `<symbol>`, `<foreignObject>` or `<image>`.
  KRYS_NODISCARD SVGElement *NearestViewportElement(const SVGElement &element) noexcept;
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGGraphicsElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGGraphicsElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
