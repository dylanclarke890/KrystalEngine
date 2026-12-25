#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/SVGGeometry.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGShape.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include "Krystal.Web/SVG/SVGPoint.hpp"
#include <cmath>
#include <limits>

namespace krys::web
{
  namespace
  {
    constexpr EnumSet<layout::LayoutOptions> GeometryQueryLayoutOptions {
      layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible,
      layout::LayoutOptions::TreatContentVisibilityAutoAsVisible};

    // The shape renderer of @p element after laying it out, or null if it's a non-rendered element.
    KRYS_NODISCARD LegacyRenderSVGShape *LaidOutShapeRenderer(const SVGGeometryElement &element) noexcept
    {
      (void)element.NodeDocument().UpdateLayoutIgnorePendingStylesheets(GeometryQueryLayoutOptions, &element);
      return DynamicDowncast<LegacyRenderSVGShape>(element.Renderer());
    }

    /// @brief What @p element is laid out into, or null if it isn't rendered; or nothing if its box layout
    /// isn't in use.
    KRYS_NODISCARD Maybe<const layout::SVGFragment *>
      LaidOutShapeFragment(const SVGGeometryElement &element) noexcept
    {
      (void)element.NodeDocument().UpdateLayoutIgnorePendingStylesheets(GeometryQueryLayoutOptions, &element);
      const auto *placement = painting::PlacementOf(element);
      return placement ? Maybe<const layout::SVGFragment *>(painting::SVGFragmentOf(*placement, element))
                       : null;
    }

    KRYS_NODISCARD Exception NonRenderedGeometryError() noexcept
    {
      return Exception {ExceptionCode::InvalidStateError, u8"The element isn't rendered."};
    }
  }

  SVGGeometryElement::SVGGeometryElement(Document &document,
                                         UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                                         svg::ElementInterface interface) noexcept
      : SVGGraphicsElement(document, krys::move(propertyRegistry), interface,
                           svg::ElementFlag::IsSvgGeometryElement),
        _pathLength(SVGAnimatedNumber::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGGeometryElement::_pathLength>(SVGNames::PathLengthAttr());
    }
  }

#pragma region SVGGeometryElement

  ExceptionOr<bool> SVGGeometryElement::IsPointInFill(DOMPointInit point) noexcept
  {
    // If either of the x or y properties on point are infinite or NaN, then the method must return false.
    if (!std::isfinite(point.X) || !std::isfinite(point.Y))
    {
      return false;
    }
    if (auto fragment = LaidOutShapeFragment(*this))
    {
      if (!*fragment)
      {
        return NonRenderedGeometryError();
      }
      return painting::IsPointInSVGFill(**fragment, *this,
                                        PointF {static_cast<float>(point.X), static_cast<float>(point.Y)});
    }
    auto *shape = LaidOutShapeRenderer(*this);
    if (!shape)
    {
      return NonRenderedGeometryError();
    }
    return shape->IsPointInFill(PointF {static_cast<float>(point.X), static_cast<float>(point.Y)});
  }

  ExceptionOr<bool> SVGGeometryElement::IsPointInStroke(DOMPointInit point) noexcept
  {
    // If either of the x or y properties on point are infinite or NaN, then the method must return false.
    if (!std::isfinite(point.X) || !std::isfinite(point.Y))
    {
      return false;
    }
    if (auto fragment = LaidOutShapeFragment(*this))
    {
      if (!*fragment)
      {
        return NonRenderedGeometryError();
      }
      return painting::IsPointInSVGStroke(**fragment, *this,
                                          PointF {static_cast<float>(point.X), static_cast<float>(point.Y)});
    }
    auto *shape = LaidOutShapeRenderer(*this);
    if (!shape)
    {
      return NonRenderedGeometryError();
    }
    return shape->IsPointInStroke(PointF {static_cast<float>(point.X), static_cast<float>(point.Y)});
  }

  ExceptionOr<float> SVGGeometryElement::GetTotalLength() const noexcept
  {
    if (auto fragment = LaidOutShapeFragment(*this))
    {
      if (!*fragment)
      {
        return NonRenderedGeometryError();
      }
      return painting::SVGShapePathOf(**fragment, *this).Length();
    }
    auto *shape = LaidOutShapeRenderer(*this);
    if (!shape)
    {
      return NonRenderedGeometryError();
    }
    return shape->GetTotalLength();
  }

  ExceptionOr<Ref<SVGPoint>> SVGGeometryElement::GetPointAtLength(float distance) const noexcept
  {
    // 1. If current element is a non-rendered element, and the UA is not able to compute the total length of
    //    the path, then throw an InvalidStateError.
    if (auto fragment = LaidOutShapeFragment(*this))
    {
      if (!*fragment)
      {
        return NonRenderedGeometryError();
      }
      auto path = painting::SVGShapePathOf(**fragment, *this);
      return SVGPoint::Create(path.PointAtLength(std::clamp(distance, 0.0f, path.Length())));
    }
    auto *shape = LaidOutShapeRenderer(*this);
    if (!shape)
    {
      return NonRenderedGeometryError();
    }
    // 2. Let length be the user agent's computed value for the total length of the path.
    // 3. Clamp distance to [0, length].
    distance = std::clamp(distance, 0.0f, shape->GetTotalLength());
    // 4. Let point be a point on the path at distance distance along the path.
    // 5. Return a newly created, detached DOMPoint object representing point.
    return SVGPoint::Create(shape->GetPointAtLength(distance));
  }

#pragma endregion

  Maybe<float> SVGGeometryElement::PathLength() const noexcept
  {
    if (!_hasPathLength && !_pathLength->IsAnimating())
    {
      return null;
    }
    return _pathLength->CurrentValue();
  }

  float SVGGeometryElement::ScaleDistanceAlongPath(float distance, float computedLength) const noexcept
  {
    auto pathLength = PathLength();
    if (!pathLength)
    {
      return distance;
    }
    // A value of zero is valid and must be treated as a scaling factor of infinity. A value of zero scaled
    // infinitely must remain zero, while any non-percentage value greater than zero must become +Infinity.
    if (*pathLength == 0)
    {
      return distance == 0 ? 0 : std::copysign(std::numeric_limits<float>::max(), distance);
    }
    return distance * computedLength / *pathLength;
  }

  void SVGGeometryElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                            Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::PathLengthAttr())
    {
      // pathLength is a <number>; a negative one is an error, and an error leaves it as if it were absent.
      auto number =
        value ? svg::ParseNumberFromString(infra::StringAlgorithms::StripLeadingAndTrailingWhitespace(*value),
                                           svg::SuffixSkippingPolicy::DontSkip)
              : null;
      _hasPathLength = number && *number >= 0;
      _pathLength->SetBaseValInternal(_hasPathLength ? *number : 0);
    }
    SVGGraphicsElement::AttributeChanged(name, oldValue, value);
  }

  void SVGGeometryElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::PathLengthAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGGraphicsElement::SVGAttributeChanged(attributeName);
  }
}
