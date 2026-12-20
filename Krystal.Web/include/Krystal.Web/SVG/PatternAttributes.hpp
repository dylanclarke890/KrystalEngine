#pragma once

#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/SVG/Elements/SVGPatternElement.hpp"
#include "Krystal.Web/SVG/Length.hpp"
#include "Krystal.Web/SVG/PreserveAspectRatio.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"

namespace krys::web::svg
{
  /// @brief The attributes of a pattern that its templates (the patterns its `href` references) can supply,
  /// collected from it and then them; what none specifies has its initial value.
  /// @see https://svgwg.org/svg2-draft/pservers.html#PatternElementHrefAttribute
  class PatternAttributes
  {
  private:
    Maybe<Length> _x;
    Maybe<Length> _y;
    Maybe<Length> _width;
    Maybe<Length> _height;
    Maybe<RectF> _viewBox;
    Maybe<svg::PreserveAspectRatio> _preserveAspectRatio;
    Maybe<SVGUnitTypes::SVGUnitType> _patternUnits;
    Maybe<SVGUnitTypes::SVGUnitType> _patternContentUnits;
    Maybe<AffineTransform> _patternTransform;
    WeakPtr<const SVGPatternElement> _patternContentElement;

  public:
    KRYS_NODISCARD Length X() const noexcept
    {
      return _x.value_or(Length(LengthDirection::Horizontal));
    }

    KRYS_NODISCARD Length Y() const noexcept
    {
      return _y.value_or(Length(LengthDirection::Vertical));
    }

    KRYS_NODISCARD Length Width() const noexcept
    {
      return _width.value_or(Length(LengthDirection::Horizontal));
    }

    KRYS_NODISCARD Length Height() const noexcept
    {
      return _height.value_or(Length(LengthDirection::Vertical));
    }

    KRYS_NODISCARD RectF ViewBox() const noexcept
    {
      return _viewBox.value_or(RectF {});
    }

    KRYS_NODISCARD svg::PreserveAspectRatio PreserveAspectRatio() const noexcept
    {
      return _preserveAspectRatio.value_or(svg::PreserveAspectRatio {});
    }

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType PatternUnits() const noexcept
    {
      return _patternUnits.value_or(SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
    }

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType PatternContentUnits() const noexcept
    {
      return _patternContentUnits.value_or(SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE);
    }

    KRYS_NODISCARD AffineTransform PatternTransform() const noexcept
    {
      return _patternTransform.value_or(AffineTransform {});
    }

    /// @brief The nearest pattern with content (children other than descriptive elements), whose content is
    /// drawn in the tile.
    KRYS_NODISCARD const SVGPatternElement *PatternContentElement() const noexcept
    {
      return _patternContentElement.get();
    }

    KRYS_NODISCARD bool HasX() const noexcept
    {
      return _x.has_value();
    }

    KRYS_NODISCARD bool HasY() const noexcept
    {
      return _y.has_value();
    }

    KRYS_NODISCARD bool HasWidth() const noexcept
    {
      return _width.has_value();
    }

    KRYS_NODISCARD bool HasHeight() const noexcept
    {
      return _height.has_value();
    }

    KRYS_NODISCARD bool HasViewBox() const noexcept
    {
      return _viewBox.has_value();
    }

    KRYS_NODISCARD bool HasPreserveAspectRatio() const noexcept
    {
      return _preserveAspectRatio.has_value();
    }

    KRYS_NODISCARD bool HasPatternUnits() const noexcept
    {
      return _patternUnits.has_value();
    }

    KRYS_NODISCARD bool HasPatternContentUnits() const noexcept
    {
      return _patternContentUnits.has_value();
    }

    KRYS_NODISCARD bool HasPatternTransform() const noexcept
    {
      return _patternTransform.has_value();
    }

    KRYS_NODISCARD bool HasPatternContentElement() const noexcept
    {
      return _patternContentElement.get() != nullptr;
    }

    void SetX(const Length &value) noexcept
    {
      _x = value;
    }

    void SetY(const Length &value) noexcept
    {
      _y = value;
    }

    void SetWidth(const Length &value) noexcept
    {
      _width = value;
    }

    void SetHeight(const Length &value) noexcept
    {
      _height = value;
    }

    void SetViewBox(const RectF &value) noexcept
    {
      _viewBox = value;
    }

    void SetPreserveAspectRatio(const svg::PreserveAspectRatio &value) noexcept
    {
      _preserveAspectRatio = value;
    }

    void SetPatternUnits(SVGUnitTypes::SVGUnitType value) noexcept
    {
      _patternUnits = value;
    }

    void SetPatternContentUnits(SVGUnitTypes::SVGUnitType value) noexcept
    {
      _patternContentUnits = value;
    }

    void SetPatternTransform(const AffineTransform &value) noexcept
    {
      _patternTransform = value;
    }

    void SetPatternContentElement(const SVGPatternElement &value) noexcept
    {
      _patternContentElement = CreateWeakPtr(&value);
    }
  };
}
