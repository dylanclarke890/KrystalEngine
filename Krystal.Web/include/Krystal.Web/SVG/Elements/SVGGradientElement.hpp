#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/GradientAttributes.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/SVGTransformList.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"
#include "Krystal.Web/SVG/SVGURIReference.hpp"

namespace krys
{
  struct GradientStop;
}

namespace krys::web
{
  /// @brief The base of the gradient elements: their stops, spread method, units and transform.
  /// @see https://svgwg.org/svg2-draft/pservers.html#InterfaceSVGGradientElement
  class SVGGradientElement : public SVGElement, public SVGURIReference
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGGradientElement);

  private:
    Ref<SVGAnimatedEnumeration> _gradientUnits;
    Ref<SVGAnimatedTransformList> _gradientTransform;
    Ref<SVGAnimatedEnumeration> _spreadMethod;

  public:
    enum : uint16
    {
      SVG_SPREADMETHOD_UNKNOWN = ToUnderlying(svg::SpreadMethod::Unknown),
      SVG_SPREADMETHOD_PAD = ToUnderlying(svg::SpreadMethod::Pad),
      SVG_SPREADMETHOD_REFLECT = ToUnderlying(svg::SpreadMethod::Reflect),
      SVG_SPREADMETHOD_REPEAT = ToUnderlying(svg::SpreadMethod::Repeat),
    };

#pragma region SVGGradientElement

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGGradientElement__gradientUnits
    KRYS_NODISCARD SVGAnimatedEnumeration &GradientUnitsAnimated() noexcept
    {
      return *_gradientUnits;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGGradientElement__gradientTransform
    KRYS_NODISCARD SVGAnimatedTransformList &GradientTransformAnimated() noexcept
    {
      return *_gradientTransform;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGGradientElement__spreadMethod
    KRYS_NODISCARD SVGAnimatedEnumeration &SpreadMethodAnimated() noexcept
    {
      return *_spreadMethod;
    }

#pragma endregion

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType GradientUnits() const noexcept
    {
      return _gradientUnits->CurrentValue<SVGUnitTypes::SVGUnitType>();
    }

    KRYS_NODISCARD const SVGTransformList &GradientTransform() const noexcept
    {
      return _gradientTransform->CurrentValue();
    }

    KRYS_NODISCARD svg::SpreadMethod SpreadMethod() const noexcept
    {
      return _spreadMethod->CurrentValue<svg::SpreadMethod>();
    }

    /// @brief The gradient's stops, from its `<stop>` children: offsets clamped to [0, 1] and to at least the
    /// previous stop's, colours with their opacity.
    /// @see https://svgwg.org/svg2-draft/pservers.html#StopNotes
    KRYS_NODISCARD List<GradientStop> BuildStops() noexcept;

    /// @brief Sets the attributes common to the gradients that @p attributes doesn't have yet from this one.
    void CollectCommonAttributes(svg::GradientAttributes &attributes) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGGradientElement, SVGElement, SVGURIReference>;

  protected:
    SVGGradientElement(Document &document, UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                       svg::ElementInterface interface) noexcept;

    /// @brief This gradient, then the gradients its `href` references as templates in turn, up to one that
    /// references no gradient, one already listed or, as in Chrome, one that isn't rendered: there's no style
    /// to give its stops their colours.
    /// @see https://svgwg.org/svg2-draft/pservers.html#PaintServerTemplates
    KRYS_NODISCARD List<Ref<SVGGradientElement>> TemplateChain() noexcept;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;

  private:
    // It can be referred to whatever its `display`, which doesn't apply to it.
    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept final
    {
      return HasSVGParent();
    }

    // A gradient whose template doesn't exist yet is drawn without it.
    KRYS_NODISCARD bool NeedsPendingResourceHandling() const noexcept override
    {
      return false;
    }

    void OnChildrenChanged() noexcept override;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGGradientElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &element) noexcept
  {
    return element.IsSVGRadialGradientElement() || element.IsSVGLinearGradientElement();
  }

  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
