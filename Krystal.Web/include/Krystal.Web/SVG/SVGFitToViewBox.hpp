#pragma once

#include "Krystal.Core/Macros.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/DOM/Types/QualifiedName.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/SVGPreserveAspectRatio.hpp"

namespace krys::web
{
  namespace svg
  {
    template <typename TOwner, typename... TBaseTypes>
    class PropertyOwnerRegistry;
  }

  /// @brief The `SVGFitToViewBox` mixin: the `viewBox` and `preserveAspectRatio` attributes of the elements
  /// that establish a viewport.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGFitToViewBox
  class SVGFitToViewBox
  {
    KRYS_NON_COPYABLE(SVGFitToViewBox);

  private:
    Ref<SVGAnimatedRect> _viewBox;
    Ref<SVGAnimatedPreserveAspectRatio> _preserveAspectRatio;
    bool _isViewBoxValid {false};

  public:
    virtual ~SVGFitToViewBox() noexcept = default;

    /// @brief Parses a `viewBox` attribute's value: four numbers separated by whitespace or a comma or both,
    /// with optional whitespace around them. A negative width or height is an error.
    /// @see https://svgwg.org/svg2-draft/coords.html#ViewBoxAttribute
    KRYS_NODISCARD static Maybe<RectF> ParseViewBox(DOMStringView value) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGFitToViewBox>;

    KRYS_NODISCARD const RectF &ViewBox() const noexcept
    {
      return _viewBox->CurrentValue();
    }

    KRYS_NODISCARD const svg::PreserveAspectRatio &PreserveAspectRatio() const noexcept
    {
      return _preserveAspectRatio->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGFitToViewBox__viewBox
    KRYS_NODISCARD SVGAnimatedRect &ViewBoxAnimated() noexcept
    {
      return *_viewBox;
    }

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGFitToViewBox__preserveAspectRatio
    KRYS_NODISCARD SVGAnimatedPreserveAspectRatio &PreserveAspectRatioAnimated() noexcept
    {
      return *_preserveAspectRatio;
    }

    KRYS_NODISCARD DOMString ViewBoxString() const noexcept;

    KRYS_NODISCARD DOMString PreserveAspectRatioString() const noexcept
    {
      return PreserveAspectRatio().ToString();
    }

    /// @brief Whether the `viewBox` attribute is present and valid.
    KRYS_NODISCARD bool HasValidViewBox() const noexcept
    {
      return _isViewBoxValid;
    }

    /// @brief Whether the `viewBox` attribute is valid and has a zero width or height, which disables
    /// rendering of the element.
    KRYS_NODISCARD bool HasEmptyViewBox() const noexcept
    {
      return _isViewBoxValid && ViewBox().IsEmpty();
    }

  protected:
    explicit SVGFitToViewBox(SVGElement *contextElement) noexcept;

    KRYS_NODISCARD static bool IsKnownAttribute(const QualifiedName &attributeName) noexcept;

    /// @return Whether @p name was `viewBox` or `preserveAspectRatio`.
    bool ParseAttribute(const QualifiedName &name, Maybe<DOMStringView> value) noexcept;
  };
}
