#include "Krystal.Web/Svg/Graphics/Filters/SVGFilterPrimitives.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include "Krystal.Web/Svg/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/Svg/SVGFilterPrimitiveStandardAttributes.hpp"
#include "Krystal.Web/Svg/SVGLengthContext.hpp"

namespace krys::web
{
  Maybe<FilterPrimitiveGraph> BuildFilterPrimitiveGraph(const SVGElement *contextElement,
                                                        const SVGFilterElement &filterElement,
                                                        const RectF &referenceBox,
                                                        const GraphicsContext &destinationContext) noexcept
  {
    FilterPrimitiveGraph graph;
    graph.PrimitiveUnits = filterElement.PrimitiveUnits();
    graph.FilterRegion = SVGLengthContext::ResolveRectangle(contextElement, filterElement,
                                                            filterElement.FilterUnits(), referenceBox);
    if (graph.FilterRegion.IsEmpty())
    {
      return null;
    }

    // https://drafts.fxtf.org/filter-effects/#element-attrdef-filter-primitive-in
    HashMap<DOMStringAtom, uint32> namedResults;
    Maybe<uint32> lastResult;
    auto inputNamed = [&](const DOMStringAtom &name) -> FilterPrimitiveInput
    {
      if (name.View() == u8"SourceGraphic")
      {
        return {FilterPrimitiveInput::Kind::SourceGraphic};
      }
      if (name.View() == u8"SourceAlpha")
      {
        return {FilterPrimitiveInput::Kind::SourceAlpha};
      }
      if (!name.View().empty())
      {
        if (auto it = namedResults.find(name); it != namedResults.end())
        {
          return {FilterPrimitiveInput::Kind::Primitive, it->second};
        }
      }
      // No input, or one naming no earlier result (BackgroundImage, say): the previous result, or the source
      // graphic for the first.
      if (lastResult)
      {
        return {FilterPrimitiveInput::Kind::Primitive, *lastResult};
      }
      return {FilterPrimitiveInput::Kind::SourceGraphic};
    };

    for (auto *child = filterElement.FirstChild(); child; child = child->NextSibling())
    {
      const auto *element = DynamicDowncast<SVGFilterPrimitiveStandardAttributes>(*child);
      if (!element)
      {
        continue;
      }
      auto effect = element->CreateFilterPrimitive(destinationContext);
      if (!effect)
      {
        return null;
      }
      FilterPrimitive primitive {.Value = krys::move(*effect)};
      for (const auto &name : element->FilterEffectInputsNames())
      {
        primitive.Inputs.push_back(inputNamed(name));
      }
      if (auto flags = element->EffectGeometryFlags(); !flags.empty())
      {
        primitive.Subregion = FilterEffectGeometry(
          SVGLengthContext::ResolveRectangle(contextElement, *element, graph.PrimitiveUnits, referenceBox),
          flags);
      }
      if (element->GetColorInterpolation() == ColorInterpolation::LinearRGB)
      {
        primitive.ColourSpace = DestinationColourSpace::LinearSRGB;
      }
      const auto index = static_cast<uint32>(graph.Primitives.size());
      graph.Primitives.push_back(krys::move(primitive));

      // A result named after a source can't be read, nor is it the filter's.
      const DOMStringAtom name(element->Result());
      if (name.View() == u8"SourceGraphic" || name.View() == u8"SourceAlpha")
      {
        continue;
      }
      lastResult = index;
      if (!name.View().empty())
      {
        namedResults.insert_or_assign(name, index);
      }
    }

    if (!lastResult)
    {
      return null;
    }
    graph.Result = *lastResult;
    return graph;
  }
}
