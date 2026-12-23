#include "Krystal.Web/Graphics/Filters/ResolvedFilter.hpp"
#include "Krystal.Colour/ColourMatrix.hpp"
#include "Krystal.Colour/DestinationColourSpace.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Paint/LayerFilter.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Filters/FilterOutsets.hpp"
#include "Krystal.Web/Graphics/Filters/FilterPrimitive.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace krys::web
{
  FilterEdgeMode ToFilterEdgeMode(EdgeModeType edgeMode) noexcept
  {
    switch (edgeMode)
    {
      case EdgeModeType::Duplicate: return FilterEdgeMode::Duplicate;
      case EdgeModeType::Wrap:      return FilterEdgeMode::Wrap;
      default:                      return FilterEdgeMode::None;
    }
  }

  namespace
  {
    /// @brief The resolver's view of a result: what it covers, its colour space, and the node holding it. One
    /// that covers nothing is transparent black, which needs no node.
    struct FilterResult
    {
      RectF PrimitiveSubregion;
      /// @brief The part of the subregion the result can draw in (its "affected region").
      RectF ImageRect;
      /// @brief The image rect in the graph's pixels.
      RectI AbsoluteRect;
      DestinationColourSpace ColourSpace {DestinationColourSpace::SRGB};
      /// @brief The node holding it; none for the filtered source.
      Maybe<uint32> Node;

      KRYS_NODISCARD bool IsTransparent() const noexcept
      {
        return AbsoluteRect.IsEmpty();
      }
    };

    /// @brief The pixels that @p rect is over, but for those it only reaches by a rounding error.
    KRYS_NODISCARD RectI PixelsUnder(const RectF &rect) noexcept
    {
      constexpr float tolerance = 1.f / 128;
      auto inside = rect;
      inside.Inflate(-tolerance);
      return inside.IsEmpty() ? EnclosingRectI(rect) : EnclosingRectI(inside);
    }

    /// @brief One filter's coordinates: the region its primitives draw in, and how their units resolve.
    struct FilterSpace
    {
      RectF FilterRegion;
      RectF ReferenceBox;
      SizeF Scale;
      bool ObjectBoundingBoxUnits {false};

      /// @brief What's needed of the result being drawn.
      RectF NeededRect {RectF::InfiniteRect()};

      KRYS_NODISCARD SizeF Resolved(const SizeF &size) const noexcept
      {
        return ObjectBoundingBoxUnits ? size * ReferenceBox.Size() : size;
      }

      /// @brief @p point in user space; z relative to the reference box's diagonal, as percentages are.
      /// @see https://www.w3.org/TR/SVG/coords.html#Units_viewport_percentage
      KRYS_NODISCARD Point3F Resolved(const Point3F &point) const noexcept
      {
        if (!ObjectBoundingBoxUnits)
        {
          return point;
        }
        return {ReferenceBox.X() + point.X() * ReferenceBox.Width(),
                ReferenceBox.Y() + point.Y() * ReferenceBox.Height(),
                point.Z() * EuclidianDistance(ReferenceBox.MinXMinYCorner(), ReferenceBox.MaxXMaxYCorner())
                  / std::numbers::sqrt2_v<float>};
      }

      KRYS_NODISCARD SizeF Scaled(const SizeF &size) const noexcept
      {
        return size * Scale;
      }

      KRYS_NODISCARD PointF Scaled(const PointF &point) const noexcept
      {
        return point.Scaled(Scale.Width(), Scale.Height());
      }

      KRYS_NODISCARD RectF Scaled(RectF rect) const noexcept
      {
        rect.Scale(Scale);
        return rect;
      }

      /// @brief The most a primitive with @p subregion can draw in.
      KRYS_NODISCARD RectF MaxImageRect(const RectF &subregion) const noexcept
      {
        return Intersection(Intersection(subregion, FilterRegion), NeededRect);
      }

      KRYS_NODISCARD RectF Clipped(const RectF &rect, const RectF &subregion) const noexcept
      {
        return Intersection(rect, MaxImageRect(subregion));
      }
    };

    /// @brief @p rect grown by how far three box blurs of @p deviation spread.
    KRYS_NODISCARD RectF InflatedByBlur(RectF rect, const SizeF &deviation) noexcept
    {
      rect.InflateX(3 * static_cast<float>(BoxBlurSize(deviation.Width())) * 0.5f);
      rect.InflateY(3 * static_cast<float>(BoxBlurSize(deviation.Height())) * 0.5f);
      return rect;
    }

    /// @brief @p rect with any negative size made empty, as a node's region.
    KRYS_NODISCARD RectI Region(RectI rect) noexcept
    {
      auto size = rect.Size();
      size.ClampNegativeToZero();
      rect.SetSize(size);
      return rect;
    }

    KRYS_NODISCARD SizeF RadiusOf(const FilterPrimitive::Morphology &morphology) noexcept
    {
      return {std::max(0.f, morphology.Radius.Width()), std::max(0.f, morphology.Radius.Height())};
    }

    /// @brief What has to be drawn of the result of @p primitive for the @p needed part of it to be right:
    /// that and what's read around it, as a primitive reads its inputs no further than where it draws.
    KRYS_NODISCARD RectF DrawnRectFor(const FilterPrimitive &primitive, RectF needed,
                                      const FilterSpace &space) noexcept
    {
      const auto pixel = SizeF(1 / space.Scale.Width(), 1 / space.Scale.Height());
      auto blurred = [&](RectF rect, const SizeF &deviation)
      {
        rect.Inflate(space.Resolved(deviation) * 3.f + pixel);
        return rect;
      };
      krys::SwitchOn(
        primitive.Value,
        [&](const FilterPrimitive::ConvolveMatrix &convolve)
        {
          needed.Inflate(SizeF(convolve.Order) * pixel);
          if (convolve.EdgeMode == EdgeModeType::Wrap)
          {
            // It reads from the other side.
            needed = RectF::InfiniteRect();
          }
        },
        [&](const FilterPrimitive::DisplacementMap &displacement)
        {
          auto scale = std::abs(displacement.Scale) / 2;
          needed.Inflate(space.Resolved(SizeF(scale, scale)) + pixel);
        },
        [&](const FilterPrimitive::DropShadow &shadow)
        {
          auto casts = needed;
          casts.Move(-space.Resolved(shadow.Offset));
          needed.Unite(blurred(casts, shadow.StandardDeviation));
        },
        [&](const FilterPrimitive::GaussianBlur &blur)
        {
          needed = blur.EdgeMode == EdgeModeType::Wrap ? RectF::InfiniteRect()
                                                       : blurred(needed, blur.StandardDeviation);
        },
        [&](const FilterPrimitive::Lighting &) { needed.Inflate(pixel * 2.f); },
        [&](const FilterPrimitive::Morphology &morphology)
        { needed.Inflate(space.Resolved(RadiusOf(morphology)) + pixel); },
        [&](const FilterPrimitive::Offset &offset)
        {
          auto from = needed;
          from.Move(-space.Resolved(offset.Delta));
          from.Inflate(pixel);
          needed.Unite(from);
        },
        [](const auto &) {});
      return needed;
    }

    /// @brief What has to be drawn for a step of a chain to show what's needed of its result.
    struct FilterStepRects
    {
      /// @brief Of its results: each primitive's, if it's a graph.
      List<RectF> Results;

      /// @brief Of what it filters.
      RectF Source;
    };

    /// @brief The space @p step of a chain with @p geometry draws in.
    KRYS_NODISCARD FilterSpace SpaceOf(const FilterChain::Step &step, const FilterGeometry &geometry) noexcept
    {
      if (const auto *graph = std::get_if<FilterPrimitiveGraph>(&step))
      {
        return {graph->FilterRegion, geometry.ReferenceBox, geometry.Scale,
                graph->PrimitiveUnits == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX};
      }
      return {geometry.FilterRegion, geometry.ReferenceBox, geometry.Scale};
    }

    /// @brief What has to be drawn for each step of @p chain, from what shows of the last back to the source.
    KRYS_NODISCARD List<FilterStepRects> StepRectsOf(const FilterChain &chain) noexcept
    {
      List<FilterStepRects> steps(chain.Steps.size());
      auto needed = chain.Geometry.VisibleRect;
      for (auto index = chain.Steps.size(); index-- > 0;)
      {
        const auto &step = chain.Steps[index];
        const auto space = SpaceOf(step, chain.Geometry);
        auto &[results, source] = steps[index];
        if (const auto *primitive = std::get_if<FilterPrimitive>(&step))
        {
          needed = DrawnRectFor(*primitive, needed, space);
          results.push_back(needed);
          source = needed;
          continue;
        }
        const auto &graph = std::get<FilterPrimitiveGraph>(step);
        results.resize(graph.Primitives.size());
        results[graph.Result] = needed;
        for (auto primitiveIndex = graph.Primitives.size(); primitiveIndex-- > 0;)
        {
          auto &result = results[primitiveIndex];
          if (result.IsEmpty())
          {
            continue;
          }
          const auto &primitive = graph.Primitives[primitiveIndex];
          result = DrawnRectFor(primitive, result, space);
          // A tile's repeated from wherever it is.
          const auto read =
            std::holds_alternative<FilterPrimitive::Tile>(primitive.Value) ? RectF::InfiniteRect() : result;
          for (const auto &input : primitive.Inputs)
          {
            (input.Type == FilterPrimitiveInput::Kind::Primitive ? results[input.Index] : source).Unite(read);
          }
        }
        needed = source;
      }
      return steps;
    }

    /// @brief @p colour's components in @p colourSpace, each from 0 to 1.
    KRYS_NODISCARD Array<float, 4> ComponentsOf(const Colour &colour,
                                                DestinationColourSpace colourSpace) noexcept
    {
      auto components = colour.ToResolvedColourComponentsInColourSpace(ToColourSpace(colourSpace));
      return {std::clamp(components[0], 0.f, 1.f), std::clamp(components[1], 0.f, 1.f),
              std::clamp(components[2], 0.f, 1.f), std::clamp(components[3], 0.f, 1.f)};
    }

    KRYS_NODISCARD FilterColourSpace ToFilterColourSpace(DestinationColourSpace colourSpace) noexcept
    {
      return colourSpace == DestinationColourSpace::LinearSRGB ? FilterColourSpace::LinearSRGB
                                                               : FilterColourSpace::SRGB;
    }

    /// @brief `feColorMatrix`'s matrix, four rows of five: the identity for values that don't make one.
    KRYS_NODISCARD Array<float, 20> MatrixOf(const FilterPrimitive::ColourMatrix &matrix) noexcept
    {
      switch (matrix.Type)
      {
        case ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX:
        {
          if (matrix.Values.size() != 20u)
          {
            break;
          }
          Array<float, 20> rows {};
          std::ranges::copy(matrix.Values, rows.begin());
          return rows;
        }
        case ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE:
          return ColourMatrix<5, 4>(SaturationColourMatrix(matrix.Values.empty() ? 1.f : matrix.Values[0]))
            .data();
        case ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE:
          return ColourMatrix<5, 4>(HueRotateColourMatrix(matrix.Values.empty() ? 0.f : matrix.Values[0]))
            .data();
        case ColorMatrixType::FECOLORMATRIX_TYPE_LUMINANCETOALPHA:
          return {0.f, 0.f, 0.f, 0.f, 0.f, 0.f,     0.f,     0.f,     0.f, 0.f,
                  0.f, 0.f, 0.f, 0.f, 0.f, 0.2125f, 0.7154f, 0.0721f, 0.f, 0.f};
        default: break;
      }
      return LayerFilter {}.Matrix;
    }

    /// @brief What @p function maps each 8-bit value of a channel to.
    /// @see https://drafts.csswg.org/filter-effects-1/#feComponentTransferElement
    KRYS_NODISCARD Array<uint8, 256> TransferTable(const ComponentTransferFunction &function) noexcept
    {
      auto clamped = [](double value)
      {
        return static_cast<uint8>(std::clamp(value, 0.0, 255.0));
      };
      Array<uint8, 256> table;
      const auto &values = function.TableValues;
      const auto n = static_cast<uint32>(values.size());
      for (uint32 i = 0; i < table.size(); ++i)
      {
        switch (function.Type)
        {
          case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_TABLE:
          {
            if (!n)
            {
              table[i] = static_cast<uint8>(i);
              break;
            }
            // Interpolated between the two values either side.
            const double c = i / 255.0;
            const auto k = static_cast<uint32>(c * (n - 1));
            const double v1 = values[k];
            const double v2 = values[std::min(k + 1, n - 1)];
            table[i] = clamped(255.0 * (v1 + (c * (n - 1) - k) * (v2 - v1)));
            break;
          }
          case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_DISCRETE:
          {
            if (!n)
            {
              table[i] = static_cast<uint8>(i);
              break;
            }
            const auto k = std::min(static_cast<uint32>((i * n) / 255.0), n - 1);
            table[i] = clamped(255 * values[k]);
            break;
          }
          case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_LINEAR:
            table[i] = clamped(function.Slope * i + 255 * function.Intercept);
            break;
          case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_GAMMA:
            table[i] =
              clamped(255.0
                      * (function.Amplitude * std::pow(i / 255.0, static_cast<double>(function.Exponent))
                         + function.Offset));
            break;
          default: table[i] = static_cast<uint8>(i); break;
        }
      }
      return table;
    }

    KRYS_NODISCARD FilterCompositeOperator ToFilterCompositeOperator(CompositeOperationType type) noexcept
    {
      switch (type)
      {
        case CompositeOperationType::FECOMPOSITE_OPERATOR_IN:   return FilterCompositeOperator::In;
        case CompositeOperationType::FECOMPOSITE_OPERATOR_OUT:  return FilterCompositeOperator::Out;
        case CompositeOperationType::FECOMPOSITE_OPERATOR_ATOP: return FilterCompositeOperator::Atop;
        case CompositeOperationType::FECOMPOSITE_OPERATOR_XOR:  return FilterCompositeOperator::Xor;
        case CompositeOperationType::FECOMPOSITE_OPERATOR_ARITHMETIC:
          return FilterCompositeOperator::Arithmetic;
        case CompositeOperationType::FECOMPOSITE_OPERATOR_LIGHTER: return FilterCompositeOperator::Lighter;
        default:                                                   return FilterCompositeOperator::Over;
      }
    }

    KRYS_NODISCARD FilterChannel ToFilterChannel(ChannelSelectorType selector) noexcept
    {
      switch (selector)
      {
        case ChannelSelectorType::CHANNEL_R: return FilterChannel::Red;
        case ChannelSelectorType::CHANNEL_G: return FilterChannel::Green;
        case ChannelSelectorType::CHANNEL_B: return FilterChannel::Blue;
        default:                             return FilterChannel::Alpha;
      }
    }

    /// @brief Where a source graphic or source alpha comes from, as a step of the evaluation.
    enum class FilterSourceStep : uint8
    {
      Copy,
      Alpha,
    };

    /// @brief Builds a filter's graph, evaluating each primitive once, after its inputs.
    class FilterResolver
    {
    private:
      krys::FilterGraph _graph;
      List<RefPtr<ImageBuffer>> _sourceImages;
      Maybe<uint32> _sourceIndex;

    public:
      /// @brief @p chain applied to a source holding @p sourceImageRect.
      KRYS_NODISCARD Maybe<ResolvedFilter> Resolve(const FilterChain &chain,
                                                   const RectF &sourceImageRect) noexcept
      {
        const auto &geometry = chain.Geometry;
        const auto steps = StepRectsOf(chain);
        FilterSpace cssSpace {geometry.FilterRegion, geometry.ReferenceBox, geometry.Scale};
        Maybe<FilterResult> result = FilterResult {
          .PrimitiveSubregion = geometry.FilterRegion,
          .ImageRect = sourceImageRect,
          .AbsoluteRect = EnclosingRectI(cssSpace.Scaled(sourceImageRect)),
        };
        if (chain.CopiesSource && !steps.empty())
        {
          cssSpace.NeededRect = steps.front().Source;
          result = ApplySource(FilterSourceStep::Copy, *result, cssSpace);
        }
        for (size_t index = 0; index < steps.size(); ++index)
        {
          if (!result)
          {
            return null;
          }
          const auto &step = chain.Steps[index];
          auto space = SpaceOf(step, geometry);
          if (const auto *primitive = std::get_if<FilterPrimitive>(&step))
          {
            space.NeededRect = steps[index].Results.front();
            result = Apply(*primitive, {&*result, 1u}, space);
            continue;
          }
          result = ApplyGraph(std::get<FilterPrimitiveGraph>(step), *result, space, steps[index]);
        }
        if (!result || result->IsTransparent())
        {
          return null;
        }

        // The result is drawn in sRGB, from the graph's last node.
        const bool isLastNode = result->Node && *result->Node + 1u == _graph.Nodes.size();
        if (!isLastNode || _graph.Nodes.back().ColourSpace != FilterColourSpace::SRGB)
        {
          AddNode({.Type = FilterNode::Kind::Offset,
                   .Inputs = {Read(*result)},
                   .Region = Region(result->AbsoluteRect),
                   .ColourSpace = FilterColourSpace::SRGB});
        }
        return ResolvedFilter {krys::move(_graph), krys::move(_sourceImages), result->AbsoluteRect,
                               geometry.Scale};
      }

    private:
      /// @brief @p graph applied to @p source, each primitive evaluated once, drawing @p rects.
      KRYS_NODISCARD Maybe<FilterResult> ApplyGraph(const FilterPrimitiveGraph &graph,
                                                    const FilterResult &source, FilterSpace space,
                                                    const FilterStepRects &rects) noexcept
      {
        List<Maybe<FilterResult>> results(graph.Primitives.size());
        Maybe<FilterResult> sourceGraphic;
        Maybe<FilterResult> sourceAlpha;
        bool failed = false;

        // Each input's result, the last input evaluated first.
        auto evaluate = [&](this const auto &self, FilterPrimitiveInput input) -> const FilterResult *
        {
          if (failed)
          {
            return nullptr;
          }
          switch (input.Type)
          {
            case FilterPrimitiveInput::Kind::SourceGraphic:
              if (!sourceGraphic)
              {
                space.NeededRect = rects.Source;
                sourceGraphic = ApplySource(FilterSourceStep::Copy, source, space);
              }
              failed = !sourceGraphic;
              return sourceGraphic ? &*sourceGraphic : nullptr;
            case FilterPrimitiveInput::Kind::SourceAlpha:
              if (!sourceAlpha)
              {
                const auto *graphic = self({FilterPrimitiveInput::Kind::SourceGraphic});
                if (!graphic)
                {
                  return nullptr;
                }
                space.NeededRect = rects.Source;
                sourceAlpha = ApplySource(FilterSourceStep::Alpha, *graphic, space);
              }
              failed = !sourceAlpha;
              return sourceAlpha ? &*sourceAlpha : nullptr;
            case FilterPrimitiveInput::Kind::Primitive: break;
          }

          auto &result = results[input.Index];
          if (result)
          {
            return &*result;
          }
          const auto &primitive = graph.Primitives[input.Index];
          for (auto it = primitive.Inputs.rbegin(); it != primitive.Inputs.rend(); ++it)
          {
            if (!self(*it))
            {
              return nullptr;
            }
          }
          List<FilterResult> inputs;
          inputs.reserve(primitive.Inputs.size());
          for (const auto &primitiveInput : primitive.Inputs)
          {
            inputs.push_back(*self(primitiveInput));
          }
          space.NeededRect = rects.Results[input.Index];
          result = Apply(primitive, inputs, space);
          failed = !result;
          return result ? &*result : nullptr;
        };

        const auto *result = evaluate({FilterPrimitiveInput::Kind::Primitive, graph.Result});
        return result ? Maybe<FilterResult> {*result} : null;
      }

      /// @brief The source graphic (@p input copied into the filter region) or its alpha.
      KRYS_NODISCARD Maybe<FilterResult> ApplySource(FilterSourceStep step, const FilterResult &input,
                                                     const FilterSpace &space) noexcept
      {
        RectF subregion;
        subregion.Unite(input.PrimitiveSubregion);
        RectF imageRect;
        imageRect.Unite(input.ImageRect);
        auto result =
          ResultOf(subregion, space.Clipped(imageRect, subregion), space, DestinationColourSpace::SRGB);
        if (!result || result->IsTransparent())
        {
          return result;
        }
        auto node = NodeFor(FilterNode::Kind::Offset, *result);
        node.Inputs = {Read(input), {}};
        if (step == FilterSourceStep::Alpha)
        {
          node.Type = FilterNode::Kind::ColourMatrix;
          node.Matrix = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
                         0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f};
        }
        result->Node = AddNode(krys::move(node));
        return result;
      }

      /// @brief The result of a primitive covering @p imageRect; none when that's too big.
      KRYS_NODISCARD static Maybe<FilterResult> ResultOf(const RectF &subregion, const RectF &imageRect,
                                                         const FilterSpace &space,
                                                         DestinationColourSpace colourSpace) noexcept
      {
        auto absoluteRect = PixelsUnder(space.Scaled(imageRect));
        if (absoluteRect.IsEmpty())
        {
          return FilterResult {subregion, {}, {}, colourSpace};
        }
        if (ImageBuffer::SizeNeedsClamping(SizeF(absoluteRect.Size())))
        {
          return null;
        }
        return FilterResult {subregion, imageRect, absoluteRect, colourSpace};
      }

      /// @brief @p primitive's subregion: its inputs' (the filter region without any, or for a tile), with
      /// what its attributes give.
      /// @see https://drafts.csswg.org/filter-effects-1/#FilterPrimitiveSubRegion
      KRYS_NODISCARD static RectF SubregionOf(const FilterPrimitive &primitive,
                                              Span<const FilterResult> inputs,
                                              const FilterSpace &space) noexcept
      {
        RectF subregion;
        if (!inputs.empty() && !std::holds_alternative<FilterPrimitive::Tile>(primitive.Value))
        {
          for (const auto &input : inputs)
          {
            subregion.Unite(input.PrimitiveSubregion);
          }
        }
        else
        {
          subregion = space.FilterRegion;
        }
        if (const auto &given = primitive.Subregion)
        {
          if (auto x = given->X())
          {
            subregion.SetX(*x);
          }
          if (auto y = given->Y())
          {
            subregion.SetY(*y);
          }
          if (auto width = given->Width())
          {
            subregion.SetWidth(*width);
          }
          if (auto height = given->Height())
          {
            subregion.SetHeight(*height);
          }
        }
        return subregion;
      }

      /// @brief The part of @p subregion @p primitive's result can draw in, given its inputs'.
      KRYS_NODISCARD static RectF ImageRectOf(const FilterPrimitive &primitive,
                                              Span<const FilterResult> inputs, const RectF &subregion,
                                              const FilterSpace &space) noexcept
      {
        auto inputsUnion = [&]
        {
          if (inputs.empty())
          {
            return space.MaxImageRect(subregion);
          }
          RectF rect;
          for (const auto &input : inputs)
          {
            rect.Unite(input.ImageRect);
          }
          return space.Clipped(rect, subregion);
        };
        auto whole = [&](const auto &)
        {
          return space.MaxImageRect(subregion);
        };
        // What reaches past its input still draws nothing without one.
        auto movesInput = std::holds_alternative<FilterPrimitive::DropShadow>(primitive.Value)
                          || std::holds_alternative<FilterPrimitive::GaussianBlur>(primitive.Value)
                          || std::holds_alternative<FilterPrimitive::Morphology>(primitive.Value);
        if (movesInput && inputs[0].IsTransparent())
        {
          return RectF {};
        }
        return krys::SwitchOn(
          primitive.Value,
          // One that makes transparent black show does so all over.
          [&](const FilterPrimitive::ColourMatrix &matrix)
          { return MatrixOf(matrix).back() > 0 ? space.MaxImageRect(subregion) : inputsUnion(); },
          [&](const FilterPrimitive::ComponentTransfer &transfer)
          {
            return TransferTable(transfer.Functions[3]).front() ? space.MaxImageRect(subregion)
                                                                : inputsUnion();
          },
          [&](const FilterPrimitive::Composite &composite)
          {
            switch (composite.Operator)
            {
              // In and atop only draw where the second input is.
              case CompositeOperationType::FECOMPOSITE_OPERATOR_IN:
              case CompositeOperationType::FECOMPOSITE_OPERATOR_ATOP:
                return space.Clipped(inputs[1].ImageRect, subregion);
              case CompositeOperationType::FECOMPOSITE_OPERATOR_ARITHMETIC:
                return space.MaxImageRect(subregion);
              default: return inputsUnion();
            }
          },
          [&](const FilterPrimitive::DropShadow &shadow)
          {
            auto rect = inputs[0].ImageRect;
            auto moved = rect;
            moved.Move(space.Resolved(shadow.Offset));
            rect.Unite(moved);
            return space.Clipped(InflatedByBlur(rect, space.Resolved(shadow.StandardDeviation)), subregion);
          },
          [&](const FilterPrimitive::GaussianBlur &blur)
          {
            // Reading past the edges doesn't spread the result.
            if (blur.EdgeMode != EdgeModeType::None)
            {
              return RectF(EnclosingRectI(inputs[0].ImageRect));
            }
            return space.Clipped(InflatedByBlur(inputs[0].ImageRect, space.Resolved(blur.StandardDeviation)),
                                 subregion);
          },
          [&](const FilterPrimitive::Image &image)
          {
            if (!image.Source)
            {
              return RectF {};
            }
            if (!image.Source->NativeImageIfExists())
            {
              return space.MaxImageRect(subregion);
            }
            auto rect = subregion;
            auto sourceRect = image.SourceRect;
            image.PreserveAspectRatio.FitImage(rect, sourceRect);
            return space.Clipped(rect, subregion);
          },
          [&](const FilterPrimitive::Morphology &morphology)
          {
            auto rect = inputs[0].ImageRect;
            rect.Inflate(space.Resolved(RadiusOf(morphology)));
            return space.Clipped(rect, subregion);
          },
          [&](const FilterPrimitive::Offset &offset)
          {
            auto rect = inputs[0].ImageRect;
            rect.Move(space.Resolved(offset.Delta));
            return space.Clipped(rect, subregion);
          },
          [&](const FilterPrimitive::ConvolveMatrix &value) { return whole(value); },
          [&](const FilterPrimitive::DisplacementMap &value) { return whole(value); },
          [&](const FilterPrimitive::Flood &value) { return whole(value); },
          [&](const FilterPrimitive::Lighting &lighting)
          { return lighting.Light ? space.MaxImageRect(subregion) : RectF {}; },
          [&](const FilterPrimitive::Tile &value) { return whole(value); },
          [&](const FilterPrimitive::Turbulence &value) { return whole(value); },
          [&](const auto &) { return inputsUnion(); });
      }

      /// @brief @p primitive applied to @p inputs; none when its result would be too big.
      KRYS_NODISCARD Maybe<FilterResult> Apply(const FilterPrimitive &primitive,
                                               Span<const FilterResult> inputs,
                                               const FilterSpace &space) noexcept
      {
        // A displacement map moves its first input's pixels, so keeps its colour space.
        auto colourSpace = primitive.ColourSpace;
        if (std::holds_alternative<FilterPrimitive::DisplacementMap>(primitive.Value))
        {
          colourSpace = inputs[0].ColourSpace;
        }
        // A flood's colour and an image's pixels are given in sRGB, and stay in it.
        if (std::holds_alternative<FilterPrimitive::Flood>(primitive.Value)
            || std::holds_alternative<FilterPrimitive::Image>(primitive.Value))
        {
          colourSpace = DestinationColourSpace::SRGB;
        }
        const auto subregion = SubregionOf(primitive, inputs, space);
        auto result =
          ResultOf(subregion, ImageRectOf(primitive, inputs, subregion, space), space, colourSpace);
        if (!result || result->IsTransparent())
        {
          return result;
        }

        List<FilterInput> reads;
        reads.reserve(inputs.size());
        for (const auto &input : inputs)
        {
          reads.push_back(Read(input));
        }
        // A copy of the first input unless the primitive is more.
        auto node = NodeFor(FilterNode::Kind::Offset, *result);
        node.Inputs = {reads.size() > 0u ? reads[0] : FilterInput {},
                       reads.size() > 1u ? reads[1] : FilterInput {}};
        if (!BuildNode(primitive, inputs, reads, *result, space, node))
        {
          return null;
        }
        result->Node = AddNode(krys::move(node));
        return result;
      }

      /// @brief Makes @p node do what @p primitive does, adding any nodes it reads first.
      KRYS_NODISCARD bool BuildNode(const FilterPrimitive &primitive, Span<const FilterResult> inputs,
                                    Span<const FilterInput> reads, const FilterResult &result,
                                    const FilterSpace &space, FilterNode &node) noexcept
      {
        using Kind = FilterNode::Kind;
        return krys::SwitchOn(
          primitive.Value,
          [&](const FilterPrimitive::Blend &blend)
          {
            node.Type = Kind::Blend;
            node.Blend = blend.Mode;
            return true;
          },
          [&](const FilterPrimitive::ColourMatrix &matrix)
          {
            node.Type = Kind::ColourMatrix;
            node.Matrix = MatrixOf(matrix);
            return true;
          },
          [&](const FilterPrimitive::ComponentTransfer &transfer)
          {
            const Array<Array<uint8, 256>, 4> tables {
              TransferTable(transfer.Functions[0]), TransferTable(transfer.Functions[1]),
              TransferTable(transfer.Functions[2]), TransferTable(transfer.Functions[3])};
            node.Type = Kind::ComponentTransfer;
            node.Table.resize(256u);
            for (size_t i = 0u; i < 256u; ++i)
            {
              node.Table[i] = {tables[0][i], tables[1][i], tables[2][i], tables[3][i]};
            }
            return true;
          },
          [&](const FilterPrimitive::Composite &composite)
          {
            node.Type = Kind::Composite;
            node.Operator = ToFilterCompositeOperator(composite.Operator);
            node.K = {composite.K1, composite.K2, composite.K3, composite.K4};
            return true;
          },
          [&](const FilterPrimitive::ConvolveMatrix &convolve)
          {
            node.Type = Kind::ConvolveMatrix;
            node.Order = {static_cast<uint32>(std::max(convolve.Order.Width(), 0)),
                          static_cast<uint32>(std::max(convolve.Order.Height(), 0))};
            node.Kernel = convolve.Kernel;
            node.Target = {convolve.Target.X(), convolve.Target.Y()};
            node.Divisor = convolve.Divisor;
            node.Bias = convolve.Bias;
            node.PreserveAlpha = convolve.PreserveAlpha;
            node.EdgeMode = ToFilterEdgeMode(convolve.EdgeMode);
            return true;
          },
          [&](const FilterPrimitive::DisplacementMap &displacement)
          {
            const auto scale = space.Scaled(space.Resolved({displacement.Scale, displacement.Scale}));
            node.Type = Kind::DisplacementMap;
            node.Offset = {scale.Width(), scale.Height()};
            node.XChannel = ToFilterChannel(displacement.XChannel);
            node.YChannel = ToFilterChannel(displacement.YChannel);
            return true;
          },
          [&](const FilterPrimitive::DropShadow &shadow)
          {
            // The input's alpha in the shadow's colour, blurred and moved, under the input.
            const auto colour = ComponentsOf(shadow.ShadowColour, result.ColourSpace);
            auto alpha = node;
            alpha.Type = Kind::ColourMatrix;
            alpha.Matrix = {0.f,
                            0.f,
                            0.f,
                            0.f,
                            colour[0],
                            0.f,
                            0.f,
                            0.f,
                            0.f,
                            colour[1],
                            0.f,
                            0.f,
                            0.f,
                            0.f,
                            colour[2],
                            0.f,
                            0.f,
                            0.f,
                            colour[3] * shadow.ShadowOpacity,
                            0.f};
            const auto alphaIndex = AddNode(krys::move(alpha));
            const auto deviation = space.Scaled(space.Resolved(shadow.StandardDeviation));
            auto blur = NodeFor(Kind::Blur, result);
            blur.Inputs = {FilterInput::Node(alphaIndex)};
            blur.StandardDeviation = {deviation.Width(), deviation.Height()};
            const auto blurIndex = AddNode(krys::move(blur));
            const auto offset = space.Scaled(space.Resolved(shadow.Offset));
            auto moved = NodeFor(Kind::Offset, result);
            moved.Inputs = {FilterInput::Node(blurIndex)};
            moved.Offset = {offset.Width(), offset.Height()};
            const auto movedIndex = AddNode(krys::move(moved));
            node.Type = Kind::Composite;
            node.Inputs = {reads.empty() ? FilterInput {} : reads[0], FilterInput::Node(movedIndex)};
            return true;
          },
          [&](const FilterPrimitive::Flood &flood)
          {
            auto colour = ComponentsOf(flood.FloodColour, result.ColourSpace);
            colour[3] *= std::clamp(flood.FloodOpacity, 0.f, 1.f);
            node.Type = Kind::Flood;
            node.Colour = {colour[0] * colour[3], colour[1] * colour[3], colour[2] * colour[3], colour[3]};
            return true;
          },
          [&](const FilterPrimitive::GaussianBlur &blur)
          {
            const auto deviation = space.Scaled(space.Resolved(blur.StandardDeviation));
            node.Type = Kind::Blur;
            node.StandardDeviation = {deviation.Width(), deviation.Height()};
            node.EdgeMode = ToFilterEdgeMode(blur.EdgeMode);
            return true;
          },
          [&](const FilterPrimitive::Image &image) { return BuildImageNode(image, result, space, node); },
          [&](const FilterPrimitive::Lighting &lighting)
          {
            BuildLightingNode(lighting, result, space, node);
            return true;
          },
          [&](const FilterPrimitive::Merge &)
          {
            // The inputs drawn over one another, the first lowest.
            if (reads.empty())
            {
              node.Type = Kind::Flood;
              return true;
            }
            auto below = reads[0];
            for (size_t i = 1u; i + 1u < reads.size(); ++i)
            {
              auto over = NodeFor(Kind::Composite, result);
              over.Inputs = {reads[i], below};
              below = FilterInput::Node(AddNode(krys::move(over)));
            }
            if (reads.size() > 1u)
            {
              node.Type = Kind::Composite;
              node.Inputs = {reads.back(), below};
            }
            return true;
          },
          [&](const FilterPrimitive::Morphology &morphology)
          {
            const auto radius = space.Scaled(space.Resolved(RadiusOf(morphology)));
            node.Type = Kind::Morphology;
            node.Radius = {static_cast<int32>(std::floor(radius.Width())),
                           static_cast<int32>(std::floor(radius.Height()))};
            node.Dilate = morphology.Operator == MorphologyOperatorType::Dilate;
            return true;
          },
          [&](const FilterPrimitive::Offset &offset)
          {
            const auto delta = space.Scaled(space.Resolved(offset.Delta));
            node.Offset = {delta.Width(), delta.Height()};
            return true;
          },
          [&](const FilterPrimitive::Tile &)
          {
            if (inputs.empty())
            {
              return false;
            }
            // The input's subregion, repeated.
            node.Type = Kind::Tile;
            node.TileRect = Region(
              PixelsUnder(space.Scaled(Intersection(inputs[0].PrimitiveSubregion, space.FilterRegion))));
            return true;
          },
          [&](const FilterPrimitive::Turbulence &turbulence)
          {
            const auto tileSize = result.PrimitiveSubregion.Size();
            node.Type = Kind::Turbulence;
            node.FractalNoise = turbulence.Type == TurbulenceType::FractalNoise;
            node.BaseFrequency = {turbulence.BaseFrequency.Width(), turbulence.BaseFrequency.Height()};
            node.Octaves = static_cast<uint32>(std::max(turbulence.Octaves, 0));
            node.Seed = static_cast<int32>(turbulence.Seed);
            node.StitchTiles = turbulence.StitchTiles;
            node.StitchTileSize = {tileSize.Width(), tileSize.Height()};
            node.Scale = {space.Scale.Width(), space.Scale.Height()};
            return true;
          });
      }

      /// @brief Draws @p image into a buffer covering the result, which the node copies.
      KRYS_NODISCARD bool BuildImageNode(const FilterPrimitive::Image &image, const FilterResult &result,
                                         const FilterSpace &space, FilterNode &node) noexcept
      {
        const auto absoluteRect = result.AbsoluteRect;
        auto buffer = ImageBuffer::Create(SizeF(absoluteRect.Size()), 1);
        if (!buffer)
        {
          return false;
        }
        auto &context = buffer->Context();
        if (auto *nativeImage = image.Source->NativeImageIfExists())
        {
          auto rect = result.PrimitiveSubregion;
          auto sourceRect = image.SourceRect;
          image.PreserveAspectRatio.FitImage(rect, sourceRect);
          rect = space.Scaled(rect);
          context.DrawNativeImage(*nativeImage, RectF(RectI(rect) - absoluteRect.Location()), sourceRect);
        }
        else if (auto *imageBuffer = image.Source->ImageBufferIfExists())
        {
          auto rect = result.PrimitiveSubregion;
          rect.MoveBy(image.SourceRect.Location());
          rect = space.Scaled(rect);
          context.DrawImageBuffer(*imageBuffer, RectF(RectI(rect) - absoluteRect.Location()).Location());
        }
        else
        {
          return false;
        }
        node.Inputs = {AddSource(krys::move(buffer), absoluteRect)};
        return true;
      }

      /// @brief The lighting node, its light in the result's pixels.
      static void BuildLightingNode(const FilterPrimitive::Lighting &lighting, const FilterResult &result,
                                    const FilterSpace &space, FilterNode &node) noexcept
      {
        const auto colour = ComponentsOf(lighting.LightingColour, result.ColourSpace);
        node.Type =
          lighting.Specular ? FilterNode::Kind::SpecularLighting : FilterNode::Kind::DiffuseLighting;
        node.SurfaceScale = lighting.SurfaceScale;
        node.DiffuseConstant = lighting.Specular ? 0.f : std::max(lighting.DiffuseConstant, 0.f);
        node.SpecularConstant = lighting.Specular ? std::max(lighting.SpecularConstant, 0.f) : 0.f;
        node.SpecularExponent = lighting.Specular ? std::clamp(lighting.SpecularExponent, 1.f, 128.f) : 1.f;
        node.LightingColour = {colour[0], colour[1], colour[2]};

        // A point in user space as a vector from the result's origin, at height 0.
        auto lightVector = [&](const Point3F &point)
        {
          const auto position = space.Resolved(point);
          auto mapped = [&](const PointF &absolute)
          {
            return PointF(absolute - result.AbsoluteRect.Location());
          };
          const auto xy = mapped(space.Scaled(position.XY()));
          // Z scales as x does.
          const auto z =
            mapped(space.Scaled(PointF {position.X() + position.Z(), position.Y()})).X() - xy.X();
          return Point3F {xy.X() - 0.f, xy.Y() - 0.f, z - 0.f};
        };
        krys::SwitchOn(
          *lighting.Light,
          [&](const DistantLight &light)
          {
            const float azimuth = deg2rad(light.Azimuth);
            const float elevation = deg2rad(light.Elevation);
            node.Light.Type = FilterLight::Kind::Distant;
            node.Light.Vector = {std::cos(azimuth) * std::cos(elevation),
                                 std::sin(azimuth) * std::cos(elevation), std::sin(elevation)};
          },
          [&](const PointLight &light)
          {
            const auto vector = lightVector(light.Position);
            node.Light.Type = FilterLight::Kind::Point;
            node.Light.Vector = {vector.X(), vector.Y(), vector.Z()};
          },
          [&](const SpotLight &light)
          {
            const auto vector = lightVector(light.Position);
            auto direction = space.Resolved(light.PointsAt) - space.Resolved(light.Position);
            direction.Normalise();
            // Spot light edges darken over a fixed band, as SVG 1.1's tests expect.
            constexpr float antialiasThreshold = 0.016f;
            float coneCutOff = 0.f;
            float coneFullLight = -antialiasThreshold;
            if (light.LimitingConeAngle)
            {
              const auto angle = std::min(std::abs(light.LimitingConeAngle), 90.f);
              coneCutOff = std::cos(deg2rad(180.f - angle));
              coneFullLight = coneCutOff - antialiasThreshold;
            }
            node.Light.Type = FilterLight::Kind::Spot;
            node.Light.Vector = {vector.X(), vector.Y(), vector.Z()};
            node.Light.Direction = {direction.X(), direction.Y(), direction.Z()};
            node.Light.SpecularExponent = std::clamp(light.SpecularExponent, 1.f, 128.f);
            node.Light.ConeCutOff = coneCutOff;
            node.Light.ConeFullLight = coneFullLight;
          });
      }

      KRYS_NODISCARD static FilterNode NodeFor(FilterNode::Kind kind, const FilterResult &result) noexcept
      {
        return {.Type = kind,
                .Region = Region(result.AbsoluteRect),
                .ColourSpace = ToFilterColourSpace(result.ColourSpace)};
      }

      uint32 AddNode(FilterNode node) noexcept
      {
        _graph.Nodes.push_back(krys::move(node));
        return static_cast<uint32>(_graph.Nodes.size() - 1u);
      }

      FilterInput AddSource(RefPtr<ImageBuffer> image, const RectI &region) noexcept
      {
        _graph.Sources.push_back({.Region = Region(region)});
        _sourceImages.push_back(krys::move(image));
        return FilterInput::Source(static_cast<uint32>(_graph.Sources.size() - 1u));
      }

      /// @brief How a node reads @p result: its node, or the filtered source; nothing if it's transparent.
      FilterInput Read(const FilterResult &result) noexcept
      {
        if (result.IsTransparent())
        {
          return {};
        }
        if (result.Node)
        {
          return FilterInput::Node(*result.Node);
        }
        if (!_sourceIndex)
        {
          _sourceIndex = AddSource(nullptr, result.AbsoluteRect).Index;
        }
        return FilterInput::Source(*_sourceIndex);
      }
    };

    /// @brief The layer filter applying @p primitive in a graphics context; none if there isn't one.
    KRYS_NODISCARD Maybe<LayerFilter> LayerFilterOf(const FilterPrimitive &primitive) noexcept
    {
      return krys::SwitchOn(
        primitive.Value,
        [](const FilterPrimitive::GaussianBlur &blur) -> Maybe<LayerFilter>
        {
          if (blur.EdgeMode != EdgeModeType::None)
          {
            return null;
          }
          // The blur radius, twice the standard deviation, as shadows have it.
          return LayerFilter::Blur(blur.StandardDeviation * 2.f);
        },
        [](const FilterPrimitive::ColourMatrix &matrix) -> Maybe<LayerFilter>
        {
          if (matrix.Type == ColorMatrixType::FECOLORMATRIX_TYPE_LUMINANCETOALPHA)
          {
            return null;
          }
          return LayerFilter::ColourMatrix(MatrixOf(matrix));
        },
        [](const FilterPrimitive::DropShadow &shadow) -> Maybe<LayerFilter>
        {
          return LayerFilter::DropShadow(
            {.Offset = shadow.Offset,
             .BlurRadius = shadow.StandardDeviation * 2.f,
             .Colour = shadow.ShadowColour.ColourWithAlphaMultipliedBy(shadow.ShadowOpacity)
                         .ToColourTypeLossy<SRGBA<uint8>>()});
        },
        [](const auto &) -> Maybe<LayerFilter> { return null; });
    }
  }

  FilterGeometry ClampedFilterGeometry(FilterGeometry geometry) noexcept
  {
    auto scaledRegion = geometry.FilterRegion;
    scaledRegion.Scale(geometry.Scale);
    SizeF clampingScale(1, 1);
    if (ImageBuffer::SizeNeedsClamping(scaledRegion.Size(), clampingScale))
    {
      geometry.Scale = geometry.Scale * clampingScale;
    }
    return geometry;
  }

  RectF DrawnRect(const FilterChain &filter) noexcept
  {
    RectF drawn;
    for (const auto &[results, source] : StepRectsOf(filter))
    {
      drawn.Unite(source);
      for (const auto &result : results)
      {
        drawn.Unite(result);
      }
    }
    return drawn;
  }

  Maybe<ResolvedFilter> ResolveFilter(const FilterChain &filter, const RectF &sourceImageRect) noexcept
  {
    return FilterResolver().Resolve(filter, sourceImageRect);
  }

  bool CanApplyAsLayerFilters(const FilterChain &filter) noexcept
  {
    return !filter.Steps.empty()
           && std::ranges::all_of(filter.Steps,
                                  [](const FilterChain::Step &step)
                                  {
                                    const auto *primitive = std::get_if<FilterPrimitive>(&step);
                                    return primitive && LayerFilterOf(*primitive);
                                  });
  }

  FilterStyleVector ToLayerFilters(const FilterChain &filter, const RectF &sourceImageRect) noexcept
  {
    krys_debug_assert(CanApplyAsLayerFilters(filter));
    const auto &geometry = filter.Geometry;
    const FilterSpace space {geometry.FilterRegion, geometry.ReferenceBox, geometry.Scale};
    FilterStyleVector styles;
    styles.reserve(filter.Steps.size());
    // Each function's result covers what the one before's did, in the filter region.
    RectF subregion = geometry.FilterRegion;
    RectF imageRect = sourceImageRect;
    for (const auto &step : filter.Steps)
    {
      RectF inputSubregion = subregion;
      subregion = {};
      subregion.Unite(inputSubregion);
      RectF inputImageRect = imageRect;
      imageRect = {};
      imageRect.Unite(inputImageRect);
      const auto &primitive = std::get<FilterPrimitive>(step);
      const auto rect = krys::SwitchOn(
        primitive.Value, [&](const FilterPrimitive::GaussianBlur &blur)
        { return space.Clipped(InflatedByBlur(imageRect, blur.StandardDeviation), subregion); },
        [&](const FilterPrimitive::DropShadow &shadow)
        {
          auto rect = imageRect;
          auto moved = rect;
          moved.Move(shadow.Offset);
          rect.Unite(moved);
          return space.Clipped(InflatedByBlur(rect, shadow.StandardDeviation), subregion);
        },
        [&](const auto &) { return space.Clipped(imageRect, subregion); });
      imageRect = rect;
      styles.push_back({LayerFilterOf(primitive), subregion, imageRect});
    }
    std::ranges::reverse(styles);
    return styles;
  }

  RectF LayerFilterSource(const LayerFilter &filter, const RectF &clip) noexcept
  {
    switch (filter.Type)
    {
      case LayerFilter::Kind::ColourMatrix: return clip;
      case LayerFilter::Kind::Blur:         return InflatedByBlur(clip, filter.BlurRadius / 2.f);
      case LayerFilter::Kind::DropShadow:
      {
        auto source = clip;
        source.Move(-filter.Shadow.Offset);
        return UnionRect(clip, InflatedByBlur(source, filter.Shadow.BlurRadius / 2.f));
      }
    }
    krys_unreachable();
  }
}
