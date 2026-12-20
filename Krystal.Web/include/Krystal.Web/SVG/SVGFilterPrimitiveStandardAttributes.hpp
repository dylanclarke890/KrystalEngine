#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Graphics/Filters/FilterEffectGeometry.hpp"
#include "Krystal.Web/Graphics/Filters/FilterPrimitive.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/Properties/SVGAnimatedString.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"

namespace krys::web
{
  class GraphicsContext;

  /// @brief The base of the filter primitive elements, for the SVGFilterPrimitiveStandardAttributes mixin:
  /// their subregion and result name, and the primitive each is.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFilterPrimitiveStandardAttributes
  class SVGFilterPrimitiveStandardAttributes : public SVGElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFilterPrimitiveStandardAttributes);

  private:
    Ref<SVGAnimatedLength> _x;
    Ref<SVGAnimatedLength> _y;
    Ref<SVGAnimatedLength> _width;
    Ref<SVGAnimatedLength> _height;
    Ref<SVGAnimatedString> _result;

  public:
#pragma region SVGFilterPrimitiveStandardAttributes

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfilterprimitivestandardattributes-x
    KRYS_NODISCARD SVGAnimatedLength &XAnimated() noexcept
    {
      return *_x;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfilterprimitivestandardattributes-y
    KRYS_NODISCARD SVGAnimatedLength &YAnimated() noexcept
    {
      return *_y;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfilterprimitivestandardattributes-width
    KRYS_NODISCARD SVGAnimatedLength &WidthAnimated() noexcept
    {
      return *_width;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfilterprimitivestandardattributes-height
    KRYS_NODISCARD SVGAnimatedLength &HeightAnimated() noexcept
    {
      return *_height;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfilterprimitivestandardattributes-result
    KRYS_NODISCARD SVGAnimatedString &ResultAnimated() noexcept
    {
      return *_result;
    }

#pragma endregion

    KRYS_NODISCARD const svg::Length &X() const noexcept
    {
      return _x->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Y() const noexcept
    {
      return _y->CurrentValue();
    }

    /// @brief The subregion's width; zero or negative, the primitive's result is transparent black.
    KRYS_NODISCARD const svg::Length &Width() const noexcept
    {
      return _width->CurrentValue();
    }

    /// @brief The subregion's height; zero or negative, the primitive's result is transparent black.
    KRYS_NODISCARD const svg::Length &Height() const noexcept
    {
      return _height->CurrentValue();
    }

    KRYS_NODISCARD DOMString Result() const noexcept
    {
      return _result->CurrentValue();
    }

    /// @brief Which of the subregion's attributes are specified: those that aren't default to the union of
    /// the inputs' subregions.
    /// @see https://drafts.csswg.org/filter-effects-1/#FilterPrimitiveSubRegion
    KRYS_NODISCARD EnumSet<FilterEffectGeometry::Flags> EffectGeometryFlags() const noexcept;

    /// @brief The names of the primitive's inputs, in order (`in`, then `in2`); empty for none.
    KRYS_NODISCARD virtual List<DOMStringAtom> FilterEffectInputsNames() const noexcept
    {
      return {};
    }

    /// @brief Whether the primitive leaves its input as it is.
    KRYS_NODISCARD virtual bool IsIdentity() const noexcept
    {
      return false;
    }

    /// @brief How far the primitive's result can reach beyond its input, in the units given.
    KRYS_NODISCARD virtual IntOutsets Outsets(const RectF &, SVGUnitTypes::SVGUnitType) const noexcept
    {
      return {};
    }

    /// @brief What the primitive does, as its attributes and style give it; none when they make it invalid.
    KRYS_NODISCARD virtual Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept = 0;

    /// @brief Rebuilds the filters using the primitive, after an attribute or style it's built from changes.
    void PrimitiveAttributeChanged(const QualifiedName &attribute) noexcept;

    void MarkFilterEffectForRebuild() noexcept;

    /// @brief Lays out again the filter primitive that is @p element's parent, if it's one: for a change to a
    /// transfer function, merge node or light source.
    static void InvalidateFilterPrimitiveParent(SVGElement *element) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGFilterPrimitiveStandardAttributes, SVGElement>;

  protected:
    SVGFilterPrimitiveStandardAttributes(Document &document,
                                         UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                                         svg::ElementInterface interface) noexcept;

    ~SVGFilterPrimitiveStandardAttributes() noexcept override;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;

    void OnChildrenChanged() noexcept override;

    /// @brief Rebuilds the filters using the primitive after an attribute of @p child, a transfer function or
    /// light source, changes.
    void PrimitiveAttributeOnChildChanged(const Element &child, const QualifiedName &attribute) noexcept;

  private:
    KRYS_NODISCARD bool IsFilterEffect() const noexcept override
    {
      return true;
    }

    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &style) noexcept override;

    KRYS_NODISCARD RenderPtr<RenderElement>
      CreateElementRenderer(css::ComputedStyle &&style) noexcept override;

    // A primitive's children (transfer functions, merge nodes, light sources) are read, not rendered.
    KRYS_NODISCARD bool ChildShouldCreateRenderer(const Node &) const noexcept override
    {
      return false;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFilterPrimitiveStandardAttributes)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &element) noexcept
  {
    return element.IsFilterEffect();
  }

  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
