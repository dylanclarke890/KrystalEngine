#include "Krystal.Web/Graphics/Filters/FilterGraphBuilder.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Web/Graphics/Filters/FEFlood.hpp"
#include "Krystal.Web/Graphics/Filters/FEOffset.hpp"
#include "Krystal.Web/Graphics/Filters/FilterImage.hpp"
#include "Krystal.Web/Graphics/Filters/FilterResults.hpp"
#include "Krystal.Web/Graphics/Filters/SourceGraphic.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Rendering/Painting/CSSFilterRenderer.hpp"

namespace krys::web::tests
{
  namespace
  {
    constexpr RectF GraphFilterRegion {0, 0, 32, 32};

    KRYS_NODISCARD Ref<Filter> GraphFilterOf(List<Ref<FilterFunction>> &&functions,
                                             SizeF scale = {1, 1}) noexcept
    {
      return CSSFilterRenderer::Create(krys::move(functions), {GraphFilterRegion, GraphFilterRegion, scale},
                                       FilterRenderingMode::Accelerated);
    }

    KRYS_NODISCARD bool Reads(const FilterInput &input, FilterInput::Kind kind, uint32 index) noexcept
    {
      return input.Type == kind && input.Index == index;
    }
  }

  TEST_CASE("FilterGraphBuilder: builds a node per effect", "[Graphics][Filters][FilterGraphBuilder]")
  {
    auto source = ImageBuffer::Create({16, 16}, 1);
    REQUIRE(source);
    FilterGraphBuilder builder;
    FilterResults results([&](const FilterEffect &effect) { return builder.CreateApplier(effect); });

    SECTION("The source is the graph's source, and each effect a node reading the one before")
    {
      auto filter = GraphFilterOf({SourceGraphic::Create(), FEOffset::Create(4, 2)});
      auto result = filter->Apply(source.get(), {0, 0, 16, 16}, results);
      REQUIRE(result);
      REQUIRE(builder.Finish(*result));

      const auto &graph = builder.Graph();
      REQUIRE(graph.Sources.size() == 1u);
      CHECK(builder.SourceImages()[0].get() == source.get());
      // The last node is in sRGB, so it's the graph's result.
      REQUIRE(graph.Nodes.size() == 2u);
      CHECK(graph.Nodes[0].Type == FilterNode::Kind::Offset);
      CHECK(Reads(graph.Nodes[0].Inputs[0], FilterInput::Kind::Source, 0u));
      CHECK(graph.Nodes[1].Type == FilterNode::Kind::Offset);
      CHECK(Reads(graph.Nodes[1].Inputs[0], FilterInput::Kind::Node, 0u));
      CHECK(graph.Nodes[1].Offset == Array<float, 2> {4.f, 2.f});
      CHECK(graph.Nodes[1].Region == RectI {4, 2, 16, 16});
    }

    SECTION("Lengths are in the filter's pixels")
    {
      auto filter = GraphFilterOf({SourceGraphic::Create(), FEOffset::Create(4, 2)}, {2, 2});
      auto result = filter->Apply(source.get(), {0, 0, 16, 16}, results);
      REQUIRE(result);
      REQUIRE(builder.Finish(*result));
      CHECK(builder.Graph().Nodes.back().Offset == Array<float, 2> {8.f, 4.f});
    }

    SECTION("A result in linear sRGB ends with a copy in sRGB")
    {
      auto offset = FEOffset::Create(0, 0);
      offset->SetOperatingColorSpace(DestinationColorSpace::LinearSRGB());
      auto filter = GraphFilterOf({SourceGraphic::Create(), offset});
      auto result = filter->Apply(source.get(), {0, 0, 16, 16}, results);
      REQUIRE(result);
      REQUIRE(builder.Finish(*result));

      const auto &nodes = builder.Graph().Nodes;
      REQUIRE(nodes.size() == 3u);
      CHECK(nodes[1].ColourSpace == FilterColourSpace::LinearSRGB);
      CHECK(nodes[2].ColourSpace == FilterColourSpace::SRGB);
      CHECK(Reads(nodes[2].Inputs[0], FilterInput::Kind::Node, 1u));
    }

    SECTION("A flood is premultiplied, its opacity in its alpha")
    {
      auto filter = GraphFilterOf({});
      auto flood = FEFlood::Create(Colour(SRGBA<uint8> {255, 0, 0}), 0.5f);
      auto result = flood->Apply(*filter, {}, results);
      REQUIRE(result);
      const auto &node = builder.Graph().Nodes.back();
      CHECK(node.Type == FilterNode::Kind::Flood);
      CHECK(node.Colour[0] == Catch::Approx(0.5f));
      CHECK(node.Colour[1] == 0.f);
      CHECK(node.Colour[3] == Catch::Approx(0.5f));
    }
  }
}
