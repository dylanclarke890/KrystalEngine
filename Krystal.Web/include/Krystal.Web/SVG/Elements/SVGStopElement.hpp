#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"

namespace krys::web
{
  /// @brief The `<stop>` element: a colour at an offset along a gradient.
  /// @see https://svgwg.org/svg2-draft/pservers.html#InterfaceSVGStopElement
  class SVGStopElement final : public SVGElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGStopElement);

  private:
    Ref<SVGAnimatedNumber> _offset;

  public:
    explicit SVGStopElement(Document &document) noexcept;

#pragma region SVGStopElement

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGStopElement__offset
    KRYS_NODISCARD SVGAnimatedNumber &OffsetAnimated() noexcept
    {
      return *_offset;
    }

#pragma endregion

    /// @brief The offset as a number (a percentage divided by 100), not yet clamped.
    KRYS_NODISCARD float Offset() const noexcept
    {
      return _offset->CurrentValue();
    }

    /// @brief `stop-color` with `stop-opacity` applied; black, the initial value, when it isn't rendered.
    /// @see https://svgwg.org/svg2-draft/pservers.html#StopColorProperties
    KRYS_NODISCARD Colour StopColorIncludingOpacity() const noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGStopElement, SVGElement>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    // A stop has a renderer to hold its style, however it's styled.
    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept final
    {
      return true;
    }

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGStopElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGStopElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
