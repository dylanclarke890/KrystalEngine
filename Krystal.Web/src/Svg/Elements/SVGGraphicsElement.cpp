/*
 * Copyright (C) 2004, 2005, 2008 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006 Rob Buis <buis@kde.org>
 * Copyright (C) 2018 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Svg/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/Css/Transforms/TransformResolver.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGPath.hpp"
#include "Krystal.Web/Rendering/SVG/SVGPathData.hpp"
#include "Krystal.Web/Rendering/TransformOperationData.hpp"
#include "Krystal.Web/Svg/Properties/SVGPropertyOwnerRegistry.hpp"
#include "Krystal.Web/Svg/SVGMatrix.hpp"
#include "Krystal.Web/Svg/SVGNames.hpp"
#include "Krystal.Web/Svg/SVGRect.hpp"

namespace krys::web
{
  SVGGraphicsElement::SVGGraphicsElement(Document &document,
                                         UniquePtr<SVGPropertyRegistry> &&propertyRegistry,
                                         SVGElementInterface interface, SVGElementFlags flags,
                                         dom::NodeFlags nodeFlags) noexcept
      : SVGElement(document, krys::move(propertyRegistry), interface,
                   flags | SVGElementFlag::IsSvgGraphicsElement, nodeFlags),
        SVGTests(this), _transform(SVGAnimatedTransformList::Create(this))
  {
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<&SVGGraphicsElement::_transform>(SVGNames::TransformAttr());
    }
  }

  SVGGraphicsElement::~SVGGraphicsElement() noexcept = default;

  Ref<SVGMatrix> SVGGraphicsElement::GetCTMForBindings() noexcept
  {
    return SVGMatrix::Create(GetCTM());
  }

  AffineTransform SVGGraphicsElement::GetCTM(StyleUpdateStrategy styleUpdateStrategy) noexcept
  {
    return SVGLocatable::ComputeCTM(this, svg::CTMScope::NearestViewportScope, styleUpdateStrategy);
  }

  Ref<SVGMatrix> SVGGraphicsElement::GetScreenCTMForBindings() noexcept
  {
    return SVGMatrix::Create(GetScreenCTM());
  }

  AffineTransform SVGGraphicsElement::GetScreenCTM(StyleUpdateStrategy styleUpdateStrategy) noexcept
  {
    return SVGLocatable::ComputeCTM(this, svg::CTMScope::ScreenScope, styleUpdateStrategy);
  }

  AffineTransform SVGGraphicsElement::AnimatedLocalTransform() const noexcept
  {
    AffineTransform matrix;

    auto *renderer = Renderer();
    const auto *style = renderer ? &renderer->Style() : nullptr;
    bool hasSpecifiedTransform = style && css::computed::HasTransform(*style);

    // Honor any of the transform-related CSS properties if set.
    if (hasSpecifiedTransform
        || (style && (!style->Translate().IsNone() || !style->Scale().IsNone() || !style->Rotate().IsNone())))
    {
      // Note: objectBoundingBox is an emptyRect for elements like pattern or clipPath.
      // See the "Object bounding box units" section of http://dev.w3.org/csswg/css3-transforms/
      auto transform = css::TransformResolver::ComputeTransform(
        *style, TransformOperationData(renderer->TransformReferenceBoxRect(), renderer));

      // Flatten any 3D transform.
      matrix = transform.ToAffineTransform();
    }

    // If we didn't have the CSS "transform" property set, we must account for the "transform" attribute.
    if (!hasSpecifiedTransform && style && !Transform().IsEmpty())
    {
      auto t =
        css::TransformResolver::ComputeTransformOrigin(*style, renderer->TransformReferenceBoxRect()).XY();
      matrix.Translate(t);
      matrix *= Transform().Concatenate();
      matrix.Translate(-t.X(), -t.Y());
    }

    if (_supplementalTransform)
    {
      return *_supplementalTransform * matrix;
    }
    return matrix;
  }

  AffineTransform *SVGGraphicsElement::EnsureSupplementalTransform() noexcept
  {
    if (!_supplementalTransform)
    {
      _supplementalTransform = CreateUnique<AffineTransform>();
    }
    return _supplementalTransform.get();
  }

  void SVGGraphicsElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                            Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::TransformAttr())
    {
      _transform->BaseVal()->Parse(value.value_or(DOMStringView {}));
    }

    SVGTests::ParseAttribute(name, value);
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGGraphicsElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      krys_debug_assert(attributeName == SVGNames::TransformAttr());
      InstanceInvalidationGuard guard(*this);

      if (auto *renderer = Renderer())
      {
        renderer->SetNeedsTransformUpdate();
        UpdateSVGRendererForElementChange();
      }
      return;
    }

    SVGElement::SVGAttributeChanged(attributeName);
    SVGTests::SVGAttributeChanged(attributeName);
  }

  SVGElement *SVGGraphicsElement::NearestViewportElement() const noexcept
  {
    return SVGTransformable::NearestViewportElement(this);
  }

  SVGElement *SVGGraphicsElement::FarthestViewportElement() const noexcept
  {
    return SVGTransformable::FarthestViewportElement(this);
  }

  Ref<SVGRect> SVGGraphicsElement::GetBBoxForBindings() noexcept
  {
    return SVGRect::Create(GetBBox());
  }

  RectF SVGGraphicsElement::GetBBox(StyleUpdateStrategy styleUpdateStrategy) noexcept
  {
    return SVGTransformable::GetBBox(this, styleUpdateStrategy);
  }

  Path SVGGraphicsElement::ToClipPath() noexcept
  {
    Path path = PathFromGraphicsElement(*this);
    // FIXME: How do we know the element has done a layout?
    path.Transform(AnimatedLocalTransform());
    return path;
  }

  RenderPtr<RenderElement> SVGGraphicsElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGPath>(*this, krys::move(style));
  }
}
