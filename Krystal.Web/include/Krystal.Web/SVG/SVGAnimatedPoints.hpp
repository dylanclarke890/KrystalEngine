#pragma once

#include "Krystal.Core/Macros.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/SVGPointList.hpp"

namespace krys::web
{
  class SVGElement;

  namespace svg
  {
    template <typename TOwner, typename... TBaseTypes>
    class PropertyOwnerRegistry;
  }

  /// @brief The `SVGAnimatedPoints` mixin: the `points` attribute of `<polygon>` and `<polyline>`.
  /// @see https://svgwg.org/svg2-draft/shapes.html#InterfaceSVGAnimatedPoints
  class SVGAnimatedPoints
  {
    KRYS_NON_COPYABLE(SVGAnimatedPoints);

  private:
    Ref<SVGAnimatedPointList> _points;

  public:
    virtual ~SVGAnimatedPoints() noexcept = default;

    /// @brief The base value of the `points` attribute.
    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGAnimatedPoints__points
    KRYS_NODISCARD SVGPointList &Points() noexcept
    {
      return *_points->BaseVal();
    }

    /// @brief The animated value of the `points` attribute, a different object from `Points`.
    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGAnimatedPoints__animatedPoints
    KRYS_NODISCARD SVGPointList &AnimatedPoints() noexcept
    {
      return *_points->AnimVal();
    }

    /// @brief The points the shape is drawn through: the animated value while animating, else the base value.
    KRYS_NODISCARD const SVGPointList &CurrentPoints() const noexcept
    {
      return _points->CurrentValue();
    }

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGAnimatedPoints>;

  protected:
    explicit SVGAnimatedPoints(SVGElement *contextElement) noexcept;

    void ParseAttribute(const QualifiedName &name, Maybe<DOMStringView> value) noexcept;

    KRYS_NODISCARD static bool IsKnownAttribute(const QualifiedName &attributeName) noexcept;
  };
}
