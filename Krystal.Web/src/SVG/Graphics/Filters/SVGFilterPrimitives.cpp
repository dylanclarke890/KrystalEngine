#include "Krystal.Web/SVG/Graphics/Filters/SVGFilterPrimitives.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEImageElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"
#include <algorithm>

namespace krys::web
{
  Maybe<FilterPrimitiveGraph> BuildFilterPrimitiveGraph(
    const SVGFilterElement &filterElement,
    const Func<void(const SVGFilterPrimitiveStandardAttributes &, FilterPrimitive &)> &complete) noexcept
  {
    FilterPrimitiveGraph graph;
    graph.PrimitiveUnits = filterElement.PrimitiveUnits();

    // https://drafts.csswg.org/filter-effects-1/#element-attrdef-filter-primitive-in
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
      FilterPrimitive primitive {.Value = element->CreateFilterPrimitive()};
      for (const auto &name : element->FilterEffectInputsNames())
      {
        primitive.Inputs.push_back(inputNamed(name));
      }
      complete(*element, primitive);
      if (element->GetColorInterpolation() == css::computed::ColorInterpolation::LinearRGB)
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

  Maybe<FilterPrimitiveGraph> BuildFilterPrimitiveGraph(const SVGElement *contextElement,
                                                        const SVGFilterElement &filterElement,
                                                        const RectF &referenceBox,
                                                        const GraphicsContext &destinationContext) noexcept
  {
    auto primitiveUnits = filterElement.PrimitiveUnits();
    auto graph = BuildFilterPrimitiveGraph(
      filterElement,
      [&](const SVGFilterPrimitiveStandardAttributes &element, FilterPrimitive &primitive)
      {
        if (auto flags = element.EffectGeometryFlags(); !flags.empty())
        {
          primitive.Subregion = FilterEffectGeometry(
            svg::LengthContext::ResolveRectangle(contextElement, element, primitiveUnits, referenceBox),
            flags);
        }
        if (auto *image = std::get_if<FilterPrimitive::Image>(&primitive.Value))
        {
          Downcast<SVGFEImageElement>(element).AddSource(*image, destinationContext);
        }
      });
    if (graph)
    {
      graph->FilterRegion = svg::LengthContext::ResolveRectangle(contextElement, filterElement,
                                                                 filterElement.FilterUnits(), referenceBox);
    }
    return graph;
  }

  namespace
  {
    /// @brief A filter's primitive elements and the earlier ones each reads, as far as they can be told
    /// without building the primitives.
    struct FilterPrimitiveElements
    {
      List<const SVGFilterPrimitiveStandardAttributes *> Elements;
      List<List<uint32>> Inputs;
      /// @brief The primitive whose result is the filter's.
      Maybe<uint32> Result;
    };

    /// @brief @p filterElement's primitive elements. An input that names no earlier result (and no source)
    /// leaves the primitive reading nothing, as does an empty one on the first.
    KRYS_NODISCARD FilterPrimitiveElements PrimitiveElementsOf(const SVGFilterElement &filterElement) noexcept
    {
      FilterPrimitiveElements result;
      HashMap<DOMStringAtom, uint32> namedResults;
      for (auto *child = filterElement.FirstChild(); child; child = child->NextSibling())
      {
        const auto *element = DynamicDowncast<SVGFilterPrimitiveStandardAttributes>(*child);
        if (!element)
        {
          continue;
        }
        List<uint32> inputs;
        for (const auto &name : element->FilterEffectInputsNames())
        {
          if (name.View().empty())
          {
            if (!result.Result)
            {
              inputs.clear();
              break;
            }
            inputs.push_back(*result.Result);
          }
          else if (auto it = namedResults.find(name); it != namedResults.end())
          {
            inputs.push_back(it->second);
          }
          else if (name.View() != u8"SourceGraphic" && name.View() != u8"SourceAlpha")
          {
            inputs.clear();
            break;
          }
        }
        const auto index = static_cast<uint32>(result.Elements.size());
        result.Elements.push_back(element);
        result.Inputs.push_back(krys::move(inputs));
        result.Result = index;
        if (const DOMStringAtom name(element->Result()); !name.View().empty())
        {
          namedResults.insert_or_assign(name, index);
        }
      }
      return result;
    }
  }

  IntOutsets FilterOutsets(const SVGFilterElement &filterElement, const RectF &targetBoundingBox) noexcept
  {
    const auto primitives = PrimitiveElementsOf(filterElement);
    if (!primitives.Result)
    {
      return {};
    }
    const auto primitiveUnits = filterElement.PrimitiveUnits();
    auto outsets = [&](this const auto &self, uint32 index) -> IntOutsets
    {
      IntOutsets inputsOutsets;
      for (auto input : primitives.Inputs[index])
      {
        inputsOutsets = max(inputsOutsets, self(input));
      }
      return primitives.Elements[index]->Outsets(targetBoundingBox, primitiveUnits) + inputsOutsets;
    };
    return outsets(*primitives.Result);
  }

  bool IsIdentityFilter(const SVGFilterElement &filterElement) noexcept
  {
    const auto primitives = PrimitiveElementsOf(filterElement);
    if (!primitives.Result)
    {
      return false;
    }
    auto isIdentity = [&](this const auto &self, uint32 index) -> bool
    {
      return primitives.Elements[index]->IsIdentity()
             && std::ranges::all_of(primitives.Inputs[index], [&](uint32 input) { return self(input); });
    };
    return isIdentity(*primitives.Result);
  }

  namespace
  {
    KRYS_NODISCARD utf8_stringview ColourMatrixTypeName(ColorMatrixType type) noexcept
    {
      switch (type)
      {
        case ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX:           return u8"MATRIX";
        case ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE:         return u8"SATURATE";
        case ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE:        return u8"HUEROTATE";
        case ColorMatrixType::FECOLORMATRIX_TYPE_LUMINANCETOALPHA: return u8"LUMINANCETOALPHA";
        default:                                                   return u8"UNKNOWN";
      }
    }

    KRYS_NODISCARD utf8_stringview TransferTypeName(ComponentTransferType type) noexcept
    {
      switch (type)
      {
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_IDENTITY: return u8"IDENTITY";
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_TABLE:    return u8"TABLE";
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_DISCRETE: return u8"DISCRETE";
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_LINEAR:   return u8"LINEAR";
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_GAMMA:    return u8"GAMMA";
        default:                                                       return u8"UNKNOWN";
      }
    }

    KRYS_NODISCARD utf8_stringview CompositeOperatorTypeName(CompositeOperationType type) noexcept
    {
      switch (type)
      {
        case CompositeOperationType::FECOMPOSITE_OPERATOR_OVER:       return u8"OVER";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_IN:         return u8"IN";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_OUT:        return u8"OUT";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_ATOP:       return u8"ATOP";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_XOR:        return u8"XOR";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_ARITHMETIC: return u8"ARITHMETIC";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_LIGHTER:    return u8"LIGHTER";
        default:                                                      return u8"UNKNOWN";
      }
    }

    KRYS_NODISCARD utf8_stringview EdgeModeTypeName(EdgeModeType type) noexcept
    {
      switch (type)
      {
        case EdgeModeType::Duplicate: return u8"DUPLICATE";
        case EdgeModeType::Wrap:      return u8"WRAP";
        case EdgeModeType::None:      return u8"NONE";
        default:                      return u8"UNKNOWN";
      }
    }

    KRYS_NODISCARD utf8_stringview ChannelSelectorTypeName(ChannelSelectorType type) noexcept
    {
      switch (type)
      {
        case ChannelSelectorType::CHANNEL_R: return u8"RED";
        case ChannelSelectorType::CHANNEL_G: return u8"GREEN";
        case ChannelSelectorType::CHANNEL_B: return u8"BLUE";
        case ChannelSelectorType::CHANNEL_A: return u8"ALPHA";
        default:                             return u8"UNKNOWN";
      }
    }

    KRYS_NODISCARD utf8_stringview MorphologyOperatorTypeName(MorphologyOperatorType type) noexcept
    {
      switch (type)
      {
        case MorphologyOperatorType::Erode:  return u8"ERODE";
        case MorphologyOperatorType::Dilate: return u8"DILATE";
        default:                             return u8"UNKNOWN";
      }
    }

    KRYS_NODISCARD utf8_stringview TurbulenceTypeName(TurbulenceType type) noexcept
    {
      switch (type)
      {
        case TurbulenceType::Turbulence:   return u8"TURBULENCE";
        case TurbulenceType::FractalNoise: return u8"NOISE";
        default:                           return u8"UNKNOWN";
      }
    }

    void WriteTransferFunction(TextStream &ts, const ComponentTransferFunction &function) noexcept
    {
      ts << u8"type=\"" << TransferTypeName(function.Type);
      switch (function.Type)
      {
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_TABLE:
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_DISCRETE:
          ts << u8' ' << function.TableValues;
          break;
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_LINEAR:
          ts << u8"\" slope=\"" << function.Slope << u8"\" intercept=\"" << function.Intercept << u8'"';
          break;
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_GAMMA:
          ts << u8"\" amplitude=\"" << function.Amplitude << u8"\" exponent=\"" << function.Exponent
             << u8"\" offset=\"" << function.Offset << u8'"';
          break;
        default: break;
      }
    }

    /// @brief One primitive's line: its element's name and attributes.
    void WriteFilterPrimitive(TextStream &ts, const FilterPrimitive &primitive) noexcept
    {
      krys::SwitchOn(
        primitive.Value,
        [&](const FilterPrimitive::Blend &blend)
        {
          ts << Indent << u8"[feBlend mode=\"";
          if (blend.Mode == BlendMode::Normal)
          {
            ts << u8"normal";
          }
          else
          {
            ts << CompositeOperatorName(CompositeOperator::SourceOver, blend.Mode);
          }
          ts << u8"\"]\n";
        },
        [&](const FilterPrimitive::ColourMatrix &matrix)
        {
          ts << Indent << u8"[feColorMatrix type=\"" << ColourMatrixTypeName(matrix.Type) << u8'"';
          if (!matrix.Values.empty())
          {
            ts << u8" values=\"";
            for (size_t i = 0; i < matrix.Values.size(); ++i)
            {
              if (i)
              {
                ts << u8' ';
              }
              ts << matrix.Values[i];
            }
            ts << u8'"';
          }
          ts << u8"]\n";
        },
        [&](const FilterPrimitive::ComponentTransfer &transfer)
        {
          ts << Indent << u8"[feComponentTransfer\n";
          {
            TextStream::IndentScope indentScope(ts, 2);
            constexpr Array<utf8_stringview, 4> channels {u8"red", u8"green", u8"blue", u8"alpha"};
            for (size_t i = 0; i < channels.size(); ++i)
            {
              ts << Indent << u8'{' << channels[i] << u8": ";
              WriteTransferFunction(ts, transfer.Functions[i]);
              ts << (i + 1 < channels.size() ? u8"}\n" : u8"}");
            }
          }
          ts << u8"]\n";
        },
        [&](const FilterPrimitive::Composite &composite)
        {
          ts << Indent << u8"[feComposite operation=\"" << CompositeOperatorTypeName(composite.Operator)
             << u8'"';
          if (composite.Operator == CompositeOperationType::FECOMPOSITE_OPERATOR_ARITHMETIC)
          {
            ts << u8" k1=\"" << composite.K1 << u8"\" k2=\"" << composite.K2 << u8"\" k3=\"" << composite.K3
               << u8"\" k4=\"" << composite.K4 << u8'"';
          }
          ts << u8"]\n";
        },
        [&](const FilterPrimitive::ConvolveMatrix &convolve)
        {
          ts << Indent << u8"[feConvolveMatrix order=\"" << convolve.Order << u8"\" kernelMatrix=\""
             << convolve.Kernel << u8"\" divisor=\"" << convolve.Divisor << u8"\" bias=\"" << convolve.Bias
             << u8"\" target=\"" << convolve.Target << u8"\" edgeMode=\""
             << EdgeModeTypeName(convolve.EdgeMode) << u8"\" kernelUnitLength=\""
             << PointF(convolve.KernelUnitLength) << u8"\" preserveAlpha=\"" << convolve.PreserveAlpha
             << u8"\"]\n";
        },
        [&](const FilterPrimitive::DisplacementMap &displacement)
        {
          ts << Indent << u8"[feDisplacementMap scale=\"" << displacement.Scale << u8"\" xChannelSelector=\""
             << ChannelSelectorTypeName(displacement.XChannel) << u8"\" yChannelSelector=\""
             << ChannelSelectorTypeName(displacement.YChannel) << u8"\"]\n";
        },
        [&](const FilterPrimitive::DropShadow &shadow)
        {
          ts << Indent << u8"[feDropShadow stdDeviation=\"" << shadow.StandardDeviation.Width() << u8", "
             << shadow.StandardDeviation.Height() << u8"\" dx=\"" << shadow.Offset.Width() << u8"\" dy=\""
             << shadow.Offset.Height() << u8"\" flood-color=\""
             << SerialisationForRenderTreeAsText(shadow.ShadowColour) << u8"\" flood-opacity=\""
             << shadow.ShadowOpacity << u8"\"]\n";
        },
        [&](const FilterPrimitive::Flood &flood)
        {
          ts << Indent << u8"[feFlood flood-color=\"" << SerialisationForRenderTreeAsText(flood.FloodColour)
             << u8"\" flood-opacity=\"" << flood.FloodOpacity << u8"\"]\n";
        },
        [&](const FilterPrimitive::GaussianBlur &blur)
        {
          ts << Indent << u8"[feGaussianBlur stdDeviation=\"" << blur.StandardDeviation.Width() << u8", "
             << blur.StandardDeviation.Height() << u8"\"]\n";
        },
        [&](const FilterPrimitive::Image &image)
        {
          ts << Indent << u8"[feImage image-size=\"" << image.SourceRect.Width() << u8'x'
             << image.SourceRect.Height() << u8"\"]\n";
        },
        [&](const FilterPrimitive::Lighting &lighting)
        {
          if (lighting.Specular)
          {
            ts << Indent << u8"[feSpecularLighting surfaceScale=\"" << lighting.SurfaceScale
               << u8"\" specualConstant=\"" << std::max(lighting.SpecularConstant, 0.f)
               << u8"\" specularExponent=\"" << std::clamp(lighting.SpecularExponent, 1.f, 128.f)
               << u8"\"]\n";
            return;
          }
          ts << Indent << u8"[feDiffuseLighting surfaceScale=\"" << lighting.SurfaceScale
             << u8"\" diffuseConstant=\"" << std::max(lighting.DiffuseConstant, 0.f)
             << u8"\" kernelUnitLength=\"" << lighting.KernelUnitLength.Width() << u8", "
             << lighting.KernelUnitLength.Height() << u8"\"]\n";
        },
        [&](const FilterPrimitive::Merge &)
        { ts << Indent << u8"[feMerge mergeNodes=\"" << primitive.Inputs.size() << u8"\"]\n"; },
        [&](const FilterPrimitive::Morphology &morphology)
        {
          ts << Indent << u8"[feMorphology operator=\"" << MorphologyOperatorTypeName(morphology.Operator)
             << u8"\" radius=\"" << morphology.Radius.Width() << u8", " << morphology.Radius.Height()
             << u8"\"]\n";
        },
        [&](const FilterPrimitive::Offset &offset)
        {
          ts << Indent << u8"[feOffset dx=\"" << offset.Delta.Width() << u8"\" dy=\"" << offset.Delta.Height()
             << u8"\"]\n";
        },
        [&](const FilterPrimitive::Tile &) { ts << Indent << u8"[feTile]\n"; },
        [&](const FilterPrimitive::Turbulence &turbulence)
        {
          ts << Indent << u8"[feTurbulence type=\"" << TurbulenceTypeName(turbulence.Type)
             << u8"\" baseFrequency=\"" << turbulence.BaseFrequency.Width() << u8", "
             << turbulence.BaseFrequency.Height() << u8"\" seed=\"" << turbulence.Seed << u8"\" numOctaves=\""
             << turbulence.Octaves << u8"\" stitchTiles=\"" << turbulence.StitchTiles << u8"\"]\n";
        });
    }
  }

  void WriteFilterPrimitiveGraph(TextStream &ts, const FilterPrimitiveGraph &graph) noexcept
  {
    auto write = [&](this const auto &self, FilterPrimitiveInput input, int32 level) -> void
    {
      {
        TextStream::IndentScope indentScope(ts, level);
        switch (input.Type)
        {
          case FilterPrimitiveInput::Kind::SourceGraphic: ts << Indent << u8"[SourceGraphic]\n"; return;
          // The source graphic it reads isn't written.
          case FilterPrimitiveInput::Kind::SourceAlpha:   ts << Indent << u8"[SourceAlpha]\n"; return;
          case FilterPrimitiveInput::Kind::Primitive:
            WriteFilterPrimitive(ts, graph.Primitives[input.Index]);
            break;
        }
      }
      for (const auto &primitiveInput : graph.Primitives[input.Index].Inputs)
      {
        self(primitiveInput, level + 1);
      }
    };
    if (graph.Result < graph.Primitives.size())
    {
      write({FilterPrimitiveInput::Kind::Primitive, graph.Result}, 0);
    }
  }
}
