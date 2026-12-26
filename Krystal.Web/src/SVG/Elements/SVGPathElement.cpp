#include "Krystal.Web/SVG/Elements/SVGPathElement.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/CSS/Shapes/PathComputation.hpp"
#include "Krystal.Web/CSS/SVG/Specified/SVGPathData.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGPath.hpp"
#include "Krystal.Web/SVG/Elements/SVGMPathElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include "Krystal.Web/SVG/SVGPoint.hpp"

namespace krys::web
{
  namespace
  {
    constexpr EnumSet<layout::LayoutOptions> PathElementQueryLayoutOptions {
      layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible,
      layout::LayoutOptions::TreatContentVisibilityAutoAsVisible};
  }

  SVGPathElement::SVGPathElement(Document &document) noexcept
      : SVGGeometryElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Path),
        _pathData(svg::AnimatedPathData::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGPathElement::_pathData>(SVGNames::DAttr());
    }
  }

  ExceptionOr<float> SVGPathElement::GetTotalLength() const noexcept
  {
    (void)NodeDocument().UpdateLayoutIgnorePendingStylesheets(PathElementQueryLayoutOptions, this);
    return PathData().TotalLength();
  }

  ExceptionOr<Ref<SVGPoint>> SVGPathElement::GetPointAtLength(float distance) const noexcept
  {
    // 1. (Skipped: the path data's length can be computed whether or not the element is rendered.)
    (void)NodeDocument().UpdateLayoutIgnorePendingStylesheets(PathElementQueryLayoutOptions, this);
    const auto &pathData = PathData();
    // 2. Let length be the user agent's computed value for the total length of the path.
    // 3. Clamp distance to [0, length].
    distance = std::clamp(distance, 0.0f, pathData.TotalLength());
    // 4. Let point be a point on the path at distance distance along the path.
    // 5. Return a newly created, detached DOMPoint object representing point.
    return SVGPoint::Create(pathData.PointAtLength(distance));
  }

  RectF SVGPathElement::GetBBox(StyleUpdateStrategy styleUpdateStrategy) noexcept
  {
    if (styleUpdateStrategy == AllowStyleUpdate)
    {
      (void)NodeDocument().UpdateLayoutIgnorePendingStylesheets(PathElementQueryLayoutOptions, this);
    }
    // FIXME: A non-rendered path has a bounding box too, from its path data.
    if (painting::PlacementOf(*this))
    {
      return GetBoundingBox().value_or(RectF {});
    }
    auto *renderer = DynamicDowncast<LegacyRenderSVGPath>(Renderer());
    return renderer && renderer->HasPath() ? renderer->GetPath().BoundingRect() : RectF {};
  }

  const svg::PathData &SVGPathElement::PathData() const noexcept
  {
    const auto *style = RenderedStyleOf(*this);
    if (!style)
    {
      return _pathData->CurrentValue();
    }
    if (const auto &pathFunction = style->D().TryPath())
    {
      return pathFunction->Parameters.Data.Value;
    }
    static const svg::PathData none;
    return none;
  }

  Path SVGPathElement::GetPath() const noexcept
  {
    const auto *style = RenderedStyleOf(*this);
    return style ? GetPath(*style) : _pathData->CurrentValue().ToPath();
  }

  Path SVGPathElement::GetPath(const css::ComputedStyle &style) noexcept
  {
    if (const auto &pathFunction = style.D().TryPath())
    {
      return css::ComputePath(pathFunction->Parameters, RectF {}, style.UsedZoomForLength());
    }
    return {};
  }

  void SVGPathElement::PathDidChange() noexcept
  {
    // An <mpath> refers only to a <path>, and is told of its changes here rather than through the resource
    // invalidation of the renderers.
    for (auto &element : ReferencingElements())
    {
      if (auto *mpath = DynamicDowncast<SVGMPathElement>(element.get()))
      {
        mpath->TargetPathChanged();
      }
    }
  }

  void SVGPathElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                        Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::DAttr())
    {
      (void)_pathData->BaseVal()->Parse(value.value_or(DOMStringView {}));
    }
    SVGGeometryElement::AttributeChanged(name, oldValue, value);
  }

  void SVGPathElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::DAttr())
    {
      InstanceInvalidationGuard guard(*this);
      PathDidChange();
      if (auto *renderer = DynamicDowncast<LegacyRenderSVGPath>(Renderer()))
      {
        renderer->SetNeedsShapeUpdate();
      }
      UpdateSVGRendererForElementChange();
      SetPresentationalHintStyleIsDirty();
      return;
    }
    SVGGeometryElement::SVGAttributeChanged(attributeName);
  }

  RenderPtr<RenderElement> SVGPathElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGPath>(*this, krys::move(style));
  }

  void SVGPathElement::OnInsert() noexcept
  {
    SVGGeometryElement::OnInsert();
    PathDidChange();
  }

  void SVGPathElement::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    SVGGeometryElement::OnRemove(isSubtreeRoot, oldAncestor);
    PathDidChange();
  }

  void SVGPathElement::CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                              const DOMStringAtom &namespaceURI,
                                                              DOMStringView value,
                                                              css::MutableStyleProperties &style) noexcept
  {
    if (namespaceURI == null && localName == SVGNames::DAttr().LocalName())
    {
      CollectDPresentationalHint(style);
      return;
    }
    SVGGeometryElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
  }

  void SVGPathElement::CollectExtraStyleForPresentationalHints(css::MutableStyleProperties &style) noexcept
  {
    // The path data is a hint even when no `d` attribute made it one, as when it's animated.
    if (!style.FindPropertyIndex(css::PropertyId::D))
    {
      CollectDPresentationalHint(style);
    }
  }

  void SVGPathElement::CollectDPresentationalHint(css::MutableStyleProperties &style) noexcept
  {
    // The parsed path data goes in as it is, rather than as a string to parse again. The fill rule is
    // unused by `d`.
    style.SetSpecifiedProperty(
      css::PropertyId::D, css::specified::SVGPathData {css::specified::PathFunction {{css::specified::Path {
                            .FillRule = css::specified::FillRule {css::keywords::Nonzero {}},
                            .Data = {.Value = _pathData->CurrentValue()}}}}});
  }
}
