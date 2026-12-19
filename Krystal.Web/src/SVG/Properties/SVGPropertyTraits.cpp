#include "Krystal.Web/SVG/Properties/SVGPropertyTraits.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Strings/StringToIntegerConversion.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Color/ColorParsing.hpp"
#include "Krystal.Web/CSS/Color/ColorParsingInlines.hpp"
#include "Krystal.Web/CSS/Color/PlatformColorResolutionState.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"

namespace krys::web
{
  namespace
  {
    /// @brief Resolves `currentcolor` to the element's `color`.
    class SVGAttributeColorResolutionDelegate final : public css::PlatformColorResolutionDelegate
    {
    private:
      Ref<SVGElement> _element;

    public:
      explicit SVGAttributeColorResolutionDelegate(Ref<SVGElement> element) noexcept
          : _element(krys::move(element))
      {
      }

      KRYS_NODISCARD Colour CurrentColor() const noexcept override
      {
        auto *renderer = _element->Renderer();
        return renderer ? renderer->Style().ColorResolvingCurrentColor(css::PropertyId::Color) : Colour {};
      }
    };
  }

  Colour SVGPropertyTraits<Colour>::FromString(SVGElement &element, DOMStringView string) noexcept
  {
    using namespace css::parse_property;
    auto document = ShareRef(element.NodeDocument());
    auto &context = document->CssParserContext();
    string = infra::StringAlgorithms::StripLeadingAndTrailingWhitespace(string);
    // A colour that needs nothing from the element parses on its own; one with currentcolor (in a relative
    // colour, say) resolves it from the element's style.
    if (auto colour = ParseColorRawSimple(string, context); colour.IsValid())
    {
      return colour;
    }
    SVGAttributeColorResolutionDelegate delegate {ShareRef(element)};
    css::PlatformColorResolutionState state {.Delegate = &delegate};
    return ParseColorRawGeneral(string, context, ColorParsingOptions {}, state);
  }

  DOMString SVGPropertyTraits<Colour>::ToString(const Colour &value) noexcept
  {
    return SerialisationForHtml(value);
  }

  int32 SVGPropertyTraits<int32>::FromString(SVGElement &, DOMStringView string) noexcept
  {
    return text::ParseInteger<int32>(string).value_or(0);
  }
}
