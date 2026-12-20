#pragma once

#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Web/SVG/Length.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"

namespace krys::web
{
  class DOMPoint;
  struct DOMPointInit;
  class DOMRect;
  class RenderObject;
}

namespace krys::web::svg
{
  /// @brief A `lengthAdjust` value: what is adjusted to make text fit its `textLength`.
  /// @see https://svgwg.org/svg2-draft/text.html#TextElementLengthAdjustAttribute
  enum class LengthAdjust : uint8
  {
    /// @brief An invalid value, which the attribute's initial value stands in for.
    Unknown,
    /// @brief The space between typographic characters only.
    Spacing,
    /// @brief The space between them and the glyphs themselves.
    SpacingAndGlyphs,
  };

  consteval LengthAdjust MaxEnumValue(LengthAdjust) noexcept
  {
    return LengthAdjust::SpacingAndGlyphs;
  }

  template <>
  struct PropertyTraits<LengthAdjust>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(LengthAdjust::SpacingAndGlyphs);
    }

    KRYS_NODISCARD static DOMString ToString(LengthAdjust value) noexcept
    {
      switch (value)
      {
        case LengthAdjust::Unknown:          return {};
        case LengthAdjust::Spacing:          return u8"spacing";
        case LengthAdjust::SpacingAndGlyphs: return u8"spacingAndGlyphs";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static LengthAdjust FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"spacing")
      {
        return LengthAdjust::Spacing;
      }
      if (value == u8"spacingAndGlyphs")
      {
        return LengthAdjust::SpacingAndGlyphs;
      }
      return LengthAdjust::Unknown;
    }
  };
}

namespace krys::web
{
  /// @brief The base of the elements that render text (`<text>`, `<tspan>`, `<textPath>`): their text length
  /// and its adjustment, and the queries on their laid out characters.
  /// @note Character numbers count UTF-8 code units, as the DOM's offsets do (see DIFFERENCES.md).
  /// @see https://svgwg.org/svg2-draft/text.html#InterfaceSVGTextContentElement
  class SVGTextContentElement : public SVGGraphicsElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGTextContentElement);

  private:
    Ref<SVGAnimatedLength> _textLength;
    Ref<SVGAnimatedEnumeration> _lengthAdjust;

  public:
    enum : uint16
    {
      LENGTHADJUST_UNKNOWN = ToUnderlying(svg::LengthAdjust::Unknown),
      LENGTHADJUST_SPACING = ToUnderlying(svg::LengthAdjust::Spacing),
      LENGTHADJUST_SPACINGANDGLYPHS = ToUnderlying(svg::LengthAdjust::SpacingAndGlyphs),
    };

#pragma region SVGTextContentElement

    /// @brief The `textLength` attribute; while it's absent, its base value is the computed text length.
    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextContentElement__textLength
    KRYS_NODISCARD SVGAnimatedLength &TextLengthAnimated() noexcept;

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextContentElement__lengthAdjust
    KRYS_NODISCARD SVGAnimatedEnumeration &LengthAdjustAnimated() noexcept
    {
      return *_lengthAdjust;
    }

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextContentElement__getNumberOfChars
    KRYS_NODISCARD int32 GetNumberOfChars() noexcept;

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextContentElement__getComputedTextLength
    KRYS_NODISCARD float GetComputedTextLength() noexcept;

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextContentElement__getSubStringLength
    KRYS_NODISCARD ExceptionOr<float> GetSubStringLength(uint32 charnum, uint32 nchars) noexcept;

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextContentElement__getStartPositionOfChar
    KRYS_NODISCARD ExceptionOr<Ref<DOMPoint>> GetStartPositionOfChar(uint32 charnum) noexcept;

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextContentElement__getEndPositionOfChar
    KRYS_NODISCARD ExceptionOr<Ref<DOMPoint>> GetEndPositionOfChar(uint32 charnum) noexcept;

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextContentElement__getExtentOfChar
    KRYS_NODISCARD ExceptionOr<Ref<DOMRect>> GetExtentOfChar(uint32 charnum) noexcept;

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextContentElement__getRotationOfChar
    KRYS_NODISCARD ExceptionOr<float> GetRotationOfChar(uint32 charnum) noexcept;

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextContentElement__getCharNumAtPosition
    KRYS_NODISCARD int32 GetCharNumAtPosition(const DOMPointInit &point) noexcept;

    /// @note Deprecated: it duplicates the Selection API.
    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextContentElement__selectSubString
    ExceptionOr<void> SelectSubString(uint32 charnum, uint32 nchars) noexcept;

#pragma endregion

    /// @brief The length the text is adjusted to, in user units: the `textLength` attribute's current value
    /// when it's specified or animated, else 0.
    KRYS_NODISCARD float DesiredTextLength() const noexcept;

    KRYS_NODISCARD svg::LengthAdjust LengthAdjust() const noexcept
    {
      return _lengthAdjust->CurrentValue<svg::LengthAdjust>();
    }

    /// @brief The text content element @p renderer renders, if it's a text or inline text renderer.
    KRYS_NODISCARD static const SVGTextContentElement *
      ElementFromRenderer(const RenderObject *renderer) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGTextContentElement, SVGGraphicsElement>;

  protected:
    SVGTextContentElement(Document &document, UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                          svg::ElementInterface interface, svg::ElementFlags flags = {}) noexcept;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;

    KRYS_NODISCARD bool
      HasPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                         const DOMStringAtom &namespaceURI) const noexcept override;

    void CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                const DOMStringAtom &namespaceURI, DOMStringView value,
                                                css::MutableStyleProperties &style) noexcept override;

    KRYS_NODISCARD bool IsValid() const noexcept override
    {
      return SVGTests::IsValid();
    }

    // Text lays out by its font size, which can be relative to the viewport.
    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept override
    {
      return true;
    }

  private:
    void UpdateLayoutForTextQueries() noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGTextContentElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGTextContentElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
