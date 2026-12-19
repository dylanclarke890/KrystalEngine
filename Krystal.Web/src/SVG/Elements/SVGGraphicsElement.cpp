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

#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/Transforms/TransformResolver.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGPath.hpp"
#include "Krystal.Web/Rendering/SVG/SVGPathData.hpp"
#include "Krystal.Web/Rendering/TransformOperationData.hpp"
#include "Krystal.Web/SVG/Elements/SVGForeignObjectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGImageElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSymbolElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGMatrix.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include "Krystal.Web/SVG/SVGRect.hpp"

namespace krys::web
{
  namespace
  {
    constexpr EnumSet<layout::LayoutOptions> GraphicsElementQueryLayoutOptions {
      layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible,
      layout::LayoutOptions::TreatContentVisibilityAutoAsVisible};
  }

  SVGGraphicsElement::SVGGraphicsElement(Document &document,
                                         UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                                         svg::ElementInterface interface, svg::ElementFlags flags,
                                         dom::NodeFlags nodeFlags) noexcept
      : SVGElement(document, krys::move(propertyRegistry), interface,
                   flags | svg::ElementFlag::IsSvgGraphicsElement, nodeFlags),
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
    return ComputeTransform(svg::TransformScope::NearestViewport, styleUpdateStrategy);
  }

  Ref<SVGMatrix> SVGGraphicsElement::GetScreenCTMForBindings() noexcept
  {
    return SVGMatrix::Create(GetScreenCTM());
  }

  AffineTransform SVGGraphicsElement::GetScreenCTM(StyleUpdateStrategy styleUpdateStrategy) noexcept
  {
    return ComputeTransform(svg::TransformScope::Screen, styleUpdateStrategy);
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

  Ref<SVGRect> SVGGraphicsElement::GetBBoxForBindings() noexcept
  {
    return SVGRect::Create(GetBBox());
  }

  RectF SVGGraphicsElement::GetBBox(StyleUpdateStrategy styleUpdateStrategy) noexcept
  {
    if (styleUpdateStrategy == AllowStyleUpdate)
    {
      (void)NodeDocument().UpdateLayoutIgnorePendingStylesheets(GraphicsElementQueryLayoutOptions, this);
    }

    // FIXME: getBBox should work for elements without renderers, or throw an InvalidStateError.
    auto *renderer = Renderer();
    return renderer ? renderer->ObjectBoundingBox() : RectF();
  }

  AffineTransform SVGGraphicsElement::ComputeTransform(svg::TransformScope scope,
                                                       StyleUpdateStrategy styleUpdateStrategy) noexcept
  {
    if (styleUpdateStrategy == AllowStyleUpdate)
    {
      (void)NodeDocument().UpdateLayoutIgnorePendingStylesheets(GraphicsElementQueryLayoutOptions, this);
    }

    // getCTM() stops at the nearest viewport; getScreenCTM() goes up to the outermost <svg>, whose transform
    // to the screen includes its box's place.
    auto *stopAt =
      scope == svg::TransformScope::NearestViewport ? svg::NearestViewportElement(*this) : nullptr;
    AffineTransform transform;
    for (Element *current = this; current; current = dom::TreeTraversal::ParentOrShadowHostElement(*current))
    {
      auto *svgElement = DynamicDowncast<SVGElement>(*current);
      if (!svgElement)
      {
        break;
      }
      transform = svgElement->LocalCoordinateSpaceTransform(scope).Multiply(transform);
      if (svgElement == stopAt)
      {
        break;
      }
    }
    return transform;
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

namespace krys::web::svg
{
  SVGElement *NearestViewportElement(const SVGElement &element) noexcept
  {
    // FIXME: This differs from SVGElement::ViewportElement(), which leaves out <foreignObject>.
    for (auto *current = dom::TreeTraversal::ParentOrShadowHostElement(element); current;
         current = dom::TreeTraversal::ParentOrShadowHostElement(*current))
    {
      auto *svgElement = DynamicDowncast<SVGElement>(*current);
      if (svgElement
          && (Is<SVGSvgElement>(*svgElement) || Is<SVGSymbolElement>(*svgElement)
              || Is<SVGForeignObjectElement>(*svgElement) || Is<SVGImageElement>(*svgElement)))
      {
        return svgElement;
      }
    }
    return nullptr;
  }
}
