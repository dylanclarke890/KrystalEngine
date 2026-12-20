#pragma once

#include "Krystal.Web/Geometry/DOMPointReadOnly.hpp"
#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"

namespace krys::web
{
  class SVGPoint;

  /// @brief An element drawn from an equivalent path, which can be filled, stroked, measured and hit tested:
  /// `<path>` and the basic shapes.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGGeometryElement
  class SVGGeometryElement : public SVGGraphicsElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGGeometryElement);

  private:
    Ref<SVGAnimatedNumber> _pathLength;
    // Whether the pathLength attribute holds a valid value; it's 0 otherwise, as if absent.
    bool _hasPathLength {false};

  public:
#pragma region SVGGeometryElement

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGeometryElement__pathLength
    KRYS_NODISCARD SVGAnimatedNumber &PathLengthAnimated() noexcept
    {
      return *_pathLength;
    }

    /// @brief Whether @p point, in the element's user space, is inside its path by its `fill-rule`, open
    /// subpaths closed; points on the path are inside.
    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGeometryElement__isPointInFill
    KRYS_NODISCARD ExceptionOr<bool> IsPointInFill(DOMPointInit point = {}) noexcept;

    /// @brief Whether @p point, in the element's user space, is in or on the outline of its stroke.
    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGeometryElement__isPointInStroke
    KRYS_NODISCARD ExceptionOr<bool> IsPointInStroke(DOMPointInit point = {}) noexcept;

    /// @brief The length of the element's path in user units, without `pathLength`.
    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGeometryElement__getTotalLength
    KRYS_NODISCARD virtual ExceptionOr<float> GetTotalLength() const noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGeometryElement__getPointAtLength
    KRYS_NODISCARD virtual ExceptionOr<Ref<SVGPoint>> GetPointAtLength(float distance) const noexcept;

#pragma endregion

    /// @brief The author's length of the path, or null if `pathLength` is absent or invalid.
    /// @see https://svgwg.org/svg2-draft/paths.html#PathLengthAttribute
    KRYS_NODISCARD Maybe<float> PathLength() const noexcept;

    /// @brief @p distance along the path in the author's units (`pathLength`) in user units, given the
    /// path's computed length: scaled by their ratio, and a `pathLength` of 0 scaling by infinity (a distance
    /// of 0 stays 0, a positive one becomes the largest float).
    /// @see https://svgwg.org/svg2-draft/paths.html#PathLengthAttribute
    KRYS_NODISCARD float ScaleDistanceAlongPath(float distance, float computedLength) const noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGGeometryElement, SVGGraphicsElement>;

  protected:
    SVGGeometryElement(Document &document, UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                       svg::ElementInterface interface) noexcept;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;

    KRYS_NODISCARD bool IsValid() const noexcept override
    {
      return SVGTests::IsValid();
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGGeometryElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGGeometryElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
