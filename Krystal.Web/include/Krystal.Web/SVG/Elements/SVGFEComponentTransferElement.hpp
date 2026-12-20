#pragma once

#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  class SVGComponentTransferFunctionElement;

  /// @brief The `<feComponentTransfer>` element: each of its input's channels mapped by its transfer function
  /// child for the channel (the last, if several), or left as it is.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEComponentTransferElement
  class SVGFEComponentTransferElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEComponentTransferElement);

  private:
    Ref<SVGAnimatedString> _in1;

  public:
    explicit SVGFEComponentTransferElement(Document &document) noexcept;

#pragma region SVGFEComponentTransferElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfecomponenttransferelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

#pragma endregion

    KRYS_NODISCARD DOMString In1() const noexcept
    {
      return _in1->CurrentValue();
    }

    /// @brief Rebuilds the primitive after an attribute of @p child changes, if it's the function in use for
    /// its channel.
    void TransferFunctionAttributeChanged(SVGComponentTransferFunctionElement &child,
                                          const QualifiedName &attributeName) noexcept;

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFEComponentTransferElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD List<DOMStringAtom> FilterEffectInputsNames() const noexcept final
    {
      return {DOMStringAtom(In1())};
    }

    KRYS_NODISCARD Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEComponentTransferElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEComponentTransferElement();
  }

  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
