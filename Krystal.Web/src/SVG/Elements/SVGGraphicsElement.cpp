#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/Transforms/TransformResolver.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Painting/Effects/TransformOperationData.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/SVGGeometry.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/RenderTransformData.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGPath.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGMatrix.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include "Krystal.Web/SVG/SVGPathData.hpp"
#include "Krystal.Web/SVG/SVGRect.hpp"

namespace krys::web
{
  namespace
  {
    // Geometry queries lay out content that `content-visibility` skips, as if it were visible.
    constexpr EnumSet<layout::LayoutOptions> GraphicsQueryLayoutOptions {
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
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGGraphicsElement::_transform>(SVGNames::TransformAttr());
    }
  }

  SVGGraphicsElement::~SVGGraphicsElement() noexcept = default;

#pragma region SVGGraphicsElement

  Ref<SVGRect> SVGGraphicsElement::GetBBoxForBindings() noexcept
  {
    return SVGRect::Create(GetBBox());
  }

  RefPtr<SVGMatrix> SVGGraphicsElement::GetCTMForBindings() noexcept
  {
    // 1. If the current element is not in the document, then return null.
    if (!IsConnected())
    {
      return nullptr;
    }
    // 2. (Skipped: the style of a non-rendered element can always be resolved.)
    // 3. Let ctm be a matrix determined based on what the current element is: [...]
    // 4. Return a newly created, detached DOMMatrix object that represents the same matrix as ctm.
    return SVGMatrix::Create(GetCTM());
  }

  RefPtr<SVGMatrix> SVGGraphicsElement::GetScreenCTMForBindings() noexcept
  {
    // 1. If the current element is not in the document, then return null.
    if (!IsConnected())
    {
      return nullptr;
    }
    // 2. (Skipped: the style of a non-rendered element can always be resolved.)
    // 3. Let ctm be a matrix that transforms the coordinate space of the current element (including its
    //    transform property) to the coordinate space of the document's viewport. [...]
    // 4. Return a newly created, detached DOMMatrix object that represents the same matrix as ctm.
    return SVGMatrix::Create(GetScreenCTM());
  }

#pragma endregion

  RectF SVGGraphicsElement::GetBBox(StyleUpdateStrategy styleUpdateStrategy) noexcept
  {
    if (styleUpdateStrategy == AllowStyleUpdate)
    {
      (void)NodeDocument().UpdateLayoutIgnorePendingStylesheets(GraphicsQueryLayoutOptions, this);
    }
    // FIXME: A non-rendered element has a bounding box too, computed from its geometry as if it were
    // rendered.
    if (painting::PlacementOf(*this))
    {
      return GetBoundingBox().value_or(RectF {});
    }
    auto *renderer = Renderer();
    return renderer ? renderer->ObjectBoundingBox() : RectF {};
  }

  AffineTransform SVGGraphicsElement::GetCTM(StyleUpdateStrategy styleUpdateStrategy) noexcept
  {
    return ComputeTransform(svg::TransformScope::NearestViewport, styleUpdateStrategy);
  }

  AffineTransform SVGGraphicsElement::GetScreenCTM(StyleUpdateStrategy styleUpdateStrategy) noexcept
  {
    return ComputeTransform(svg::TransformScope::Screen, styleUpdateStrategy);
  }

  AffineTransform SVGGraphicsElement::ComputeTransform(svg::TransformScope scope,
                                                       StyleUpdateStrategy styleUpdateStrategy) noexcept
  {
    if (styleUpdateStrategy == AllowStyleUpdate)
    {
      (void)NodeDocument().UpdateLayoutIgnorePendingStylesheets(GraphicsQueryLayoutOptions, this);
    }

    // The element's transform, then its ancestors', up to its viewport element (including its transform) for
    // getCTM(), or up to the outermost <svg> for getScreenCTM(), whose transform to the screen places its
    // box.
    auto *viewportElement = scope == svg::TransformScope::NearestViewport ? ViewportElement() : nullptr;
    AffineTransform transform;
    for (auto *current = static_cast<SVGElement *>(this); current;
         current = DynamicDowncast<SVGElement>(dom::TreeTraversal::ParentOrShadowHostElement(*current)))
    {
      transform = current->LocalCoordinateSpaceTransform(scope).Multiply(transform);
      if (current == viewportElement || current->IsOutermostSVGSVGElement())
      {
        break;
      }
    }
    return transform;
  }

  AffineTransform SVGGraphicsElement::AnimatedLocalTransform() const noexcept
  {
    const auto *placement = painting::PlacementOf(*this);
    if (const auto *fragment = placement ? painting::SVGFragmentOf(*placement, *this) : nullptr)
    {
      // An outermost `<svg>`'s is its box's.
      if (fragment->Type == layout::SVGFragmentType::Root)
      {
        const auto &style = fragment->GeneratingBox->Style();
        const auto &box = placement->FragmentsOf(*this).front().Rect;
        auto data = TransformOperationData(RectF({}, box.Size()));
        data.Zoom = style.UsedZoomForLength();
        return AnimatedLocalTransform(style, data);
      }
      return painting::SVGLocalTransformOf(*fragment);
    }
    auto *renderer = Renderer();
    if (!renderer)
    {
      return _supplementalTransform ? *_supplementalTransform : AffineTransform {};
    }
    return AnimatedLocalTransform(renderer->Style(),
                                  TransformDataForRenderer(renderer->TransformReferenceBoxRect(), renderer));
  }

  AffineTransform
    SVGGraphicsElement::AnimatedLocalTransform(const css::ComputedStyle &style,
                                               const TransformOperationData &data) const noexcept
  {
    // The transform properties, if any is set; the transform attribute counts only if `transform` isn't.
    AffineTransform transform;
    bool hasTransformProperty = css::computed::HasTransform(style);
    if (hasTransformProperty || !style.Translate().IsNone() || !style.Scale().IsNone()
        || !style.Rotate().IsNone())
    {
      transform = css::TransformResolver::ComputeTransform(style, data).ToAffineTransform();
    }
    if (!hasTransformProperty && !Transform().IsEmpty())
    {
      auto origin = css::TransformResolver::ComputeTransformOrigin(style, data.BoundingBox).XY();
      transform.Translate(origin);
      transform *= Transform().Concatenate();
      transform.Translate(-origin.X(), -origin.Y());
    }
    return _supplementalTransform ? *_supplementalTransform * transform : transform;
  }

  AffineTransform *SVGGraphicsElement::EnsureSupplementalTransform() noexcept
  {
    if (!_supplementalTransform)
    {
      _supplementalTransform = CreateUnique<AffineTransform>();
    }
    return _supplementalTransform.get();
  }

  Path SVGGraphicsElement::ToClipPath() noexcept
  {
    auto path = PathFromGraphicsElement(*this);
    path.Transform(AnimatedLocalTransform());
    return path;
  }

  RenderPtr<RenderElement> SVGGraphicsElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGPath>(*this, krys::move(style));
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
    if (attributeName == SVGNames::TransformAttr())
    {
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
}
