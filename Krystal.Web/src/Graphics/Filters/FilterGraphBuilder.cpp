#include "Krystal.Web/Graphics/Filters/FilterGraphBuilder.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Web/Graphics/Color/DestinationColorSpace.hpp"
#include "Krystal.Web/Graphics/Filters/FilterEffect.hpp"
#include "Krystal.Web/Graphics/Filters/FilterEffectApplier.hpp"
#include "Krystal.Web/Graphics/Filters/FilterImage.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    class FilterGraphApplier final : public FilterEffectApplier
    {
    private:
      FilterGraphBuilder &_builder;
      const FilterEffect &_effect;

    public:
      FilterGraphApplier(FilterGraphBuilder &builder, const FilterEffect &effect) noexcept
          : _builder(builder), _effect(effect)
      {
      }

      KRYS_NODISCARD bool Apply(const Filter &filter, Span<const Ref<FilterImage>> inputs,
                                FilterImage &result) const noexcept override
      {
        return _builder.Apply(_effect, filter, inputs, result);
      }
    };
  }

  FilterGraphBuilder::FilterGraphBuilder() noexcept = default;

  FilterGraphBuilder::~FilterGraphBuilder() noexcept = default;

  UniquePtr<FilterEffectApplier> FilterGraphBuilder::CreateApplier(const FilterEffect &effect) noexcept
  {
    return CreateUnique<FilterGraphApplier>(*this, effect);
  }

  bool FilterGraphBuilder::Apply(const FilterEffect &effect, const Filter &filter,
                                 Span<const Ref<FilterImage>> inputs, FilterImage &result) noexcept
  {
    List<FilterInput> reads;
    reads.reserve(inputs.size());
    for (const auto &input : inputs)
    {
      auto read = InputFor(*input);
      if (!read)
      {
        return false;
      }
      reads.push_back(*read);
    }

    // A copy of the first input unless the effect says otherwise.
    auto node = NodeFor(FilterNode::Kind::Offset, result);
    node.Inputs = {reads.size() > 0u ? reads[0] : FilterInput {},
                   reads.size() > 1u ? reads[1] : FilterInput {}};
    if (!effect.BuildFilterNode(*this, filter, inputs, reads, result, node))
    {
      return false;
    }
    result.SetAcceleratedImage(AddNode(krys::move(node)));
    return true;
  }

  bool FilterGraphBuilder::Finish(FilterImage &result) noexcept
  {
    auto input = InputFor(result);
    if (!input)
    {
      return false;
    }

    // The result is drawn in sRGB; the last node is the graph's result.
    const bool isLastNode =
      input->Type == FilterInput::Kind::Node && input->Index + 1u == _graph.Nodes.size();
    if (isLastNode && _graph.Nodes.back().ColourSpace == FilterColourSpace::SRGB)
    {
      return true;
    }
    AddNode({.Type = FilterNode::Kind::Offset,
             .Inputs = {*input},
             .Region = Region(result.AbsoluteImageRect()),
             .ColourSpace = FilterColourSpace::SRGB});
    return true;
  }

  FilterInput FilterGraphBuilder::SourceFor(ImageBuffer &buffer, const RectI &region) noexcept
  {
    const auto identifier = buffer.GetRenderingResourceIdentifier().ToUInt64();
    if (auto it = _sources.find(identifier); it != _sources.end())
    {
      return FilterInput::Source(it->second);
    }

    const auto index = static_cast<uint32>(_graph.Sources.size());
    _graph.Sources.push_back({.Region = region});
    _sourceImages.push_back(ShareRef(buffer));
    _sources.emplace(identifier, index);
    return FilterInput::Source(index);
  }

  uint32 FilterGraphBuilder::AddNode(FilterNode node) noexcept
  {
    _graph.Nodes.push_back(krys::move(node));
    return static_cast<uint32>(_graph.Nodes.size() - 1u);
  }

  FilterNode FilterGraphBuilder::NodeFor(FilterNode::Kind kind, const FilterImage &result) noexcept
  {
    return {.Type = kind,
            .Region = Region(result.AbsoluteImageRect()),
            .ColourSpace = result.ColorSpace() == DestinationColorSpace::LinearSRGB()
                             ? FilterColourSpace::LinearSRGB
                             : FilterColourSpace::SRGB};
  }

  Array<float, 4> FilterGraphBuilder::ComponentsOf(const Colour &colour,
                                                   const DestinationColorSpace &colorSpace) noexcept
  {
    const auto space =
      colorSpace == DestinationColorSpace::LinearSRGB() ? ColourSpace::LinearSRGB : ColourSpace::SRGB;
    auto components = colour.ToResolvedColourComponentsInColourSpace(space);
    return {std::clamp(components[0], 0.f, 1.f), std::clamp(components[1], 0.f, 1.f),
            std::clamp(components[2], 0.f, 1.f), std::clamp(components[3], 0.f, 1.f)};
  }

  RectI FilterGraphBuilder::Region(RectI rect) noexcept
  {
    auto size = rect.Size();
    size.ClampNegativeToZero();
    rect.SetSize(size);
    return rect;
  }

  Maybe<FilterInput> FilterGraphBuilder::InputFor(FilterImage &image) noexcept
  {
    if (auto node = image.AcceleratedImage())
    {
      return FilterInput::Node(*node);
    }
    if (auto *buffer = image.GetImageBuffer())
    {
      return SourceFor(*buffer, Region(image.AbsoluteImageRect()));
    }
    return null;
  }
}
