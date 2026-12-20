#include "Krystal.Web/SVG/Elements/SVGStopElement.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGGradientStop.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  namespace
  {
    // A <number> | <percentage>, as a number; null if the string isn't one.
    KRYS_NODISCARD Maybe<float> ParseStopOffset(DOMStringView string) noexcept
    {
      string = infra::StringAlgorithms::StripLeadingAndTrailingWhitespace(string);
      auto number = svg::ParseNumber(string, svg::SuffixSkippingPolicy::DontSkip);
      if (!number)
      {
        return null;
      }
      if (string.empty())
      {
        return number;
      }
      if (string == u8"%")
      {
        return *number / 100;
      }
      return null;
    }
  }

  SVGStopElement::SVGStopElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Stop),
        _offset(SVGAnimatedNumber::Create(this, 0))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGStopElement::_offset>(SVGNames::OffsetAttr());
    }
  }

  Colour SVGStopElement::StopColorIncludingOpacity() const noexcept
  {
    // The colour's own opacity times stop-opacity.
    auto *renderer = Renderer();
    if (!renderer)
    {
      return Colour::black;
    }
    auto &style = renderer->Style();
    return style.ColorResolvingCurrentColor(style.StopColor())
      .ColourWithAlphaMultipliedBy(style.StopOpacity().Value.Value);
  }

  void SVGStopElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                        Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::OffsetAttr())
    {
      // An absent or invalid offset is the initial value, 0.
      _offset->SetBaseValInternal(value ? ParseStopOffset(*value).value_or(0.0f) : 0.0f);
    }
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGStopElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGElement::SVGAttributeChanged(attributeName);
  }

  RenderPtr<RenderElement> SVGStopElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<RenderSVGGradientStop>(*this, krys::move(style));
  }
}
