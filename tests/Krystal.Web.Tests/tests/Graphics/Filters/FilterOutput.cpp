#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListItems.hpp"
#include "Krystal.Web/Graphics/Filters/Filter.hpp"
#include "Krystal.Web/Graphics/Filters/FilterEffect.hpp"
#include "Krystal.Web/Graphics/Filters/FilterGraphBuilder.hpp"
#include "Krystal.Web/Graphics/Filters/FilterImage.hpp"
#include "Krystal.Web/Graphics/Filters/FilterResults.hpp"
#include <format>
#include <string>

// What filters draw, from CSS and SVG, as exact values: the layer filters of filters drawn through the
// graphics context, and the filter graph of each filtered image as the renderer evaluates it. These pin the
// filters' output while their implementation changes.

namespace krys::web::tests
{
  namespace
  {
    struct FilterOutputWriter
    {
      std::string Out;

      void Write(float value)
      {
        Out += std::format("{}", value);
      }

      template <typename T, size_t N>
      void Write(const Array<T, N> &values)
      {
        Out += '[';
        for (size_t i = 0; i < N; ++i)
        {
          if (i)
          {
            Out += ' ';
          }
          if constexpr (SameType<T, float>)
          {
            Write(values[i]);
          }
          else
          {
            Out += std::format("{}", static_cast<int64>(values[i]));
          }
        }
        Out += ']';
      }

      void Write(const RectF &rect)
      {
        Out += std::format("({} {} {}x{})", rect.X(), rect.Y(), rect.Width(), rect.Height());
      }

      void Write(const RectI &rect)
      {
        Out += std::format("({} {} {}x{})", rect.X(), rect.Y(), rect.Width(), rect.Height());
      }

      void Write(const SizeF &size)
      {
        Out += std::format("{}x{}", size.Width(), size.Height());
      }

      void Write(const FilterInput &input)
      {
        switch (input.Type)
        {
          case FilterInput::Kind::None:   Out += "-"; break;
          case FilterInput::Kind::Source: Out += std::format("s{}", input.Index); break;
          case FilterInput::Kind::Node:   Out += std::format("n{}", input.Index); break;
        }
      }

      void Field(std::string_view name)
      {
        Out += ' ';
        Out += name;
        Out += '=';
      }

      void Write(const LayerFilter &filter)
      {
        switch (filter.Type)
        {
          case LayerFilter::Kind::ColourMatrix:
            Out += "colour-matrix";
            Field("matrix");
            Write(filter.Matrix);
            Field("premultiplied");
            Out += std::format("{}", filter.MatrixOnPremultiplied);
            Field("space");
            Out += std::format("{}", static_cast<int>(filter.MatrixColourSpace));
            break;
          case LayerFilter::Kind::Blur:
            Out += "blur";
            Field("radius");
            Write(filter.BlurRadius);
            Field("edge");
            Out += std::format("{}", static_cast<int>(filter.BlurEdgeMode));
            break;
          case LayerFilter::Kind::DropShadow:
            Out += "drop-shadow";
            Field("offset");
            Write(filter.Shadow.Offset);
            Field("radius");
            Write(filter.Shadow.BlurRadius);
            Field("colour");
            {
              auto [r, g, b, a] = filter.Shadow.Colour.Resolved();
              Out += std::format("{},{},{},{}", r, g, b, a);
            }
            break;
        }
      }

      void Write(const FilterNode &node)
      {
        using Kind = FilterNode::Kind;
        Out += std::format("{}", static_cast<int>(node.Type));
        Field("in");
        Write(node.Inputs[0]);
        Out += ',';
        Write(node.Inputs[1]);
        Field("region");
        Write(node.Region);
        Field("space");
        Out += std::format("{}", static_cast<int>(node.ColourSpace));
        switch (node.Type)
        {
          case Kind::ColourMatrix:
            Field("matrix");
            Write(node.Matrix);
            break;
          case Kind::ComponentTransfer:
          {
            // A hash of the table and a few of its entries.
            uint64 hash = 1'469'598'103'934'665'603ull;
            for (const auto &entry : node.Table)
            {
              for (auto value : entry)
              {
                hash = (hash ^ value) * 1'099'511'628'211ull;
              }
            }
            Field("table");
            Out += std::format("{}#{:x}", node.Table.size(), hash);
            for (size_t i : {0u, 64u, 128u, 192u, 255u})
            {
              if (i < node.Table.size())
              {
                Out += ' ';
                Write(node.Table[i]);
              }
            }
            break;
          }
          case Kind::Offset:
            Field("offset");
            Write(node.Offset);
            break;
          case Kind::Flood:
            Field("colour");
            Write(node.Colour);
            break;
          case Kind::Blend:
            Field("blend");
            Out += std::format("{}", static_cast<int>(node.Blend));
            break;
          case Kind::Composite:
            Field("operator");
            Out += std::format("{}", static_cast<int>(node.Operator));
            Field("k");
            Write(node.K);
            break;
          case Kind::ConvolveMatrix:
            Field("order");
            Write(node.Order);
            Field("kernel");
            Out += '[';
            for (size_t i = 0; i < node.Kernel.size(); ++i)
            {
              if (i)
              {
                Out += ' ';
              }
              Write(node.Kernel[i]);
            }
            Out += ']';
            Field("target");
            Write(node.Target);
            Field("divisor");
            Write(node.Divisor);
            Field("bias");
            Write(node.Bias);
            Field("preserve-alpha");
            Out += std::format("{}", node.PreserveAlpha);
            Field("edge");
            Out += std::format("{}", static_cast<int>(node.EdgeMode));
            break;
          case Kind::Morphology:
            Field("radius");
            Write(node.Radius);
            Field("dilate");
            Out += std::format("{}", node.Dilate);
            break;
          case Kind::Blur:
            Field("deviation");
            Write(node.StandardDeviation);
            Field("edge");
            Out += std::format("{}", static_cast<int>(node.EdgeMode));
            break;
          case Kind::DisplacementMap:
            Field("scale");
            Write(node.Offset);
            Field("channels");
            Out += std::format("{},{}", static_cast<int>(node.XChannel), static_cast<int>(node.YChannel));
            break;
          case Kind::DiffuseLighting:
          case Kind::SpecularLighting:
            Field("surface");
            Write(node.SurfaceScale);
            Field("constants");
            Write(node.DiffuseConstant);
            Out += ',';
            Write(node.SpecularConstant);
            Field("exponent");
            Write(node.SpecularExponent);
            Field("colour");
            Write(node.LightingColour);
            Field("light");
            Out += std::format("{}", static_cast<int>(node.Light.Type));
            Write(node.Light.Vector);
            Write(node.Light.Direction);
            Out += ',';
            Write(node.Light.SpecularExponent);
            Out += ',';
            Write(node.Light.ConeCutOff);
            Out += ',';
            Write(node.Light.ConeFullLight);
            break;
          case Kind::Turbulence:
            Field("fractal");
            Out += std::format("{}", node.FractalNoise);
            Field("frequency");
            Write(node.BaseFrequency);
            Field("octaves");
            Out += std::format("{}", node.Octaves);
            Field("seed");
            Out += std::format("{}", node.Seed);
            Field("stitch");
            Out += std::format("{}", node.StitchTiles);
            Write(node.StitchTileSize);
            Field("scale");
            Write(node.Scale);
            break;
          case Kind::Tile:
            Field("tile");
            Write(node.TileRect);
            break;
        }
      }

      void Write(const display_list::DrawFilteredImageBuffer &draw)
      {
        Out += "filtered-image source=";
        Write(draw.SourceImageRect());
        Field("scale");
        Write(draw.GetFilter().FilterScale());
        Out += '\n';

        // As the renderer evaluates it.
        FilterGraphBuilder builder;
        FilterResults results([&](const FilterEffect &effect) { return builder.CreateApplier(effect); });
        auto result = draw.GetFilter().Apply(draw.SourceImage(), draw.SourceImageRect(), results);
        if (!result || !builder.Finish(*result))
        {
          Out += "  nothing\n";
          return;
        }
        Out += "  result=";
        Write(result->AbsoluteImageRect());
        Out += '\n';
        const auto &graph = builder.Graph();
        for (size_t i = 0; i < graph.Sources.size(); ++i)
        {
          const auto &source = graph.Sources[i];
          Out += std::format("  s{} ", i);
          Write(source.Region);
          Out += std::format(" space={} premultiplied={} {}\n", static_cast<int>(source.ColourSpace),
                             source.Premultiplied,
                             builder.SourceImages()[i].get() == draw.SourceImage() ? "source" : "image");
        }
        for (size_t i = 0; i < graph.Nodes.size(); ++i)
        {
          Out += std::format("  n{} ", i);
          Write(graph.Nodes[i]);
          Out += '\n';
        }
      }

      void Write(const display_list::DisplayList &displayList)
      {
        for (const auto &item : displayList.Items())
        {
          if (const auto *state = std::get_if<display_list::SetState>(&item))
          {
            if (state->State().Changes().contains(GraphicsContextState::Change::LayerFilter))
            {
              Out += "layer-filter ";
              if (const auto &filter = state->State().GetLayerFilter())
              {
                Write(*filter);
              }
              else
              {
                Out += "none";
              }
              Out += '\n';
            }
          }
          else if (const auto *clip = std::get_if<display_list::Clip>(&item))
          {
            Out += "clip ";
            Write(clip->Rect());
            Out += '\n';
          }
          else if (std::holds_alternative<display_list::BeginTransparencyLayer>(item))
          {
            Out += "begin-layer\n";
          }
          else if (std::holds_alternative<display_list::EndTransparencyLayer>(item))
          {
            Out += "end-layer\n";
          }
          else if (const auto *draw = std::get_if<display_list::DrawFilteredImageBuffer>(&item))
          {
            Write(*draw);
          }
          else if (const auto *nested = std::get_if<display_list::DrawDisplayList>(&item))
          {
            Write(*nested->GetDisplayList());
          }
        }
      }
    };

    /// @brief What the filters in @p markup draw, painted in a 200x100 view with no body margin.
    KRYS_NODISCARD std::string FilterOutputOf(utf8_stringview markup)
    {
      PaintFixture fixture(u8"<!DOCTYPE html><body style=\"margin: 0\">" + utf8_string(markup) + u8"</body>");
      FilterOutputWriter writer;
      writer.Write(*fixture.PaintedDisplayList());
      return writer.Out;
    }

    /// @brief @p markup with an SVG holding @p filter and a 40x20 rect at (10, 10) filtered by `url(#f)`.
    KRYS_NODISCARD std::string SVGFilterOutputOf(utf8_stringview filter, utf8_stringview rectAttributes = {})
    {
      // FIXME: #ref comes before the filter: a document's teardown asserts when an element is destroyed
      // before a non-descendant that references it (feImage's href to a later element).
      return FilterOutputOf(
        u8"<svg width=200 height=100><rect id=ref x=60 y=10 width=10 height=10 fill=blue />"
        u8"<filter id=f "
        + utf8_string(filter)
        + u8"</filter>"
          u8"<rect x=10 y=10 width=40 height=20 fill=green filter=\"url(#f)\" "
        + utf8_string(rectAttributes) + u8"/></svg>");
    }

    /// @brief A 40x30 green box at (20, 20) whose filter is @p filter.
    KRYS_NODISCARD std::string CSSFilterOutputOf(utf8_stringview filter, utf8_stringview extra = {})
    {
      return FilterOutputOf(
        utf8_string(extra)
        + u8"<div style=\"margin: 20px; width: 40px; height: 30px; background: green; color: "
          u8"red; filter: "
        + utf8_string(filter) + u8"\"></div>");
    }
  }

#define KRYS_FILTER_OUTPUT_CASE(name, expression, expected)                                                  \
  {                                                                                                          \
    INFO(name);                                                                                              \
    CHECK((expression) == (expected));                                                                       \
  }

  TEST_CASE("Filter output: CSS filters", "[Graphics][Filters][FilterOutput]")
  {
    KRYS_FILTER_OUTPUT_CASE("css-blur-sepia", CSSFilterOutputOf(u8"blur(2px) sepia(1)"), R"f(begin-layer
clip (14 14 52x42)
layer-filter colour-matrix matrix=[0.393 0.769 0.189 0 0 0.349 0.686 0.168 0 0 0.272 0.534 0.131 0 0 0 0 0 1 0] premultiplied=false space=0
begin-layer
clip (14 14 52x42)
layer-filter blur radius=4x4 edge=0
begin-layer
end-layer
end-layer
end-layer
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "css-colour-functions",
      CSSFilterOutputOf(u8"grayscale(0.5) brightness(1.5) contrast(0.8) hue-rotate(30deg) "
                        u8"invert(0.25) opacity(0.5) saturate(2)"),
      R"f(begin-layer
clip (20 20 40x30)
layer-filter colour-matrix matrix=[1.787 -0.715 -0.072 0 0 -0.213 1.285 -0.072 0 0 -0.213 -0.715 1.928 0 0 0 0 0 1 0] premultiplied=false space=0
begin-layer
clip (20 20 40x30)
layer-filter colour-matrix matrix=[1 0 0 0 0 0 1 0 0 0 0 0 1 0 0 0 0 0 0.5 0] premultiplied=false space=0
begin-layer
clip (20 20 40x30)
layer-filter colour-matrix matrix=[0.5 0 0 0 0.25 0 0.5 0 0 0.25 0 0 0.5 0 0.25 0 0 0 1 0] premultiplied=false space=0
begin-layer
clip (20 20 40x30)
layer-filter colour-matrix matrix=[0.788062 -0.26170817 0.47364616 0 0 0.10003659 1.0318172 -0.13185382 0 0 -0.3649634 0.4532918 0.9116715 0 0 0 0 0 1 0] premultiplied=false space=0
begin-layer
clip (20 20 40x30)
layer-filter colour-matrix matrix=[0.8 0 0 0 0.099999994 0 0.8 0 0 0.099999994 0 0 0.8 0 0.099999994 0 0 0 1 0] premultiplied=false space=0
begin-layer
clip (20 20 40x30)
layer-filter colour-matrix matrix=[1.5 0 0 0 0 0 1.5 0 0 0 0 0 1.5 0 0 0 0 0 1 0] premultiplied=false space=0
begin-layer
clip (20 20 40x30)
layer-filter colour-matrix matrix=[0.6063 0.3576 0.0361 0 0 0.1063 0.8576 0.0361 0 0 0.1063 0.3576 0.53610003 0 0 0 0 0 1 0] premultiplied=false space=0
begin-layer
end-layer
end-layer
end-layer
end-layer
end-layer
end-layer
end-layer
end-layer
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "css-drop-shadow", CSSFilterOutputOf(u8"drop-shadow(3px 4px 2px rgb(0 0 255 / 0.5))"), R"f(begin-layer
clip (17 18 52x42)
layer-filter drop-shadow offset=3x4 radius=4x4 colour=0,0,255,128
begin-layer
end-layer
end-layer
)f");
    KRYS_FILTER_OUTPUT_CASE("css-drop-shadow-currentcolor",
                            CSSFilterOutputOf(u8"drop-shadow(2px 2px 0 currentcolor)"), R"f(begin-layer
clip (20 20 42x32)
layer-filter drop-shadow offset=2x2 radius=0x0 colour=255,0,0,255
begin-layer
end-layer
end-layer
)f");
    KRYS_FILTER_OUTPUT_CASE("css-identity", CSSFilterOutputOf(u8"blur(0) saturate(1)"), "");
    KRYS_FILTER_OUTPUT_CASE(
      "css-url",
      CSSFilterOutputOf(u8"url(#f)", u8"<svg width=0 height=0><filter id=f><feGaussianBlur stdDeviation=2 />"
                                     u8"<feOffset dx=3 dy=1 /></filter></svg>"),
      R"f(filtered-image source=(20 38 40x30) scale=1x1
  result=(19 36 45x35)
  s0 (20 38 40x30) space=0 premultiplied=true source
  n0 2 in=s0,- region=(20 38 40x30) space=0 offset=[0 0]
  n1 2 in=n0,- region=(20 38 40x30) space=0 offset=[0 0]
  n2 8 in=n1,- region=(16 35 48x36) space=1 deviation=[2 2] edge=0
  n3 2 in=n2,- region=(19 36 45x35) space=1 offset=[3 1]
  n4 2 in=n3,- region=(19 36 45x35) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE("css-url-in-chain",
                            CSSFilterOutputOf(u8"blur(1px) url(#f) sepia(1)",
                                              u8"<svg width=0 height=0><filter id=f x=0 y=0 width=1 height=1>"
                                              u8"<feMorphology radius=1 operator=dilate /></filter></svg>"),
                            R"f(filtered-image source=(20 38 40x30) scale=1x1
  result=(20 38 40x30)
  s0 (20 38 40x30) space=0 premultiplied=true source
  n0 2 in=s0,- region=(20 38 40x30) space=0 offset=[0 0]
  n1 8 in=n0,- region=(17 35 46x36) space=0 deviation=[1 1] edge=0
  n2 2 in=n1,- region=(20 38 40x30) space=0 offset=[0 0]
  n3 7 in=n2,- region=(20 38 40x30) space=1 radius=[1 1] dilate=true
  n4 0 in=n3,- region=(20 38 40x30) space=0 matrix=[0.393 0.769 0.189 0 0 0.349 0.686 0.168 0 0 0.272 0.534 0.131 0 0 0 0 0 1 0]
)f");
    KRYS_FILTER_OUTPUT_CASE("css-missing-url", CSSFilterOutputOf(u8"url(#missing) blur(1px)"), R"f(begin-layer
clip (17 17 46x36)
layer-filter blur radius=2x2 edge=0
begin-layer
end-layer
end-layer
)f");
  }

  TEST_CASE("Filter output: SVG filters", "[Graphics][Filters][FilterOutput]")
  {
    KRYS_FILTER_OUTPUT_CASE(
      "svg-shadow-graph",
      SVGFilterOutputOf(
        u8R"(><feGaussianBlur in=SourceAlpha stdDeviation=2 result=blur />)"
        u8R"(<feOffset in=blur dx=3 dy=4 result=shadow /><feBlend in=SourceGraphic in2=shadow />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(9 10 45x22)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 0 in=n0,- region=(10 10 40x20) space=0 matrix=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0]
  n2 8 in=n1,- region=(6 8 48x24) space=1 deviation=[2 2] edge=0
  n3 2 in=n2,- region=(9 12 45x20) space=1 offset=[3 4]
  n4 4 in=n0,n3 region=(9 10 45x22) space=1 blend=1
  n5 2 in=n4,- region=(9 10 45x22) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-colour-matrices",
      SVGFilterOutputOf(
        u8R"(><feColorMatrix type=matrix values="0.5 0 0 0 0.1 0 1 0 0 0 0 0 1 0 0 0 0 0 1 0" />)"
        u8R"(<feColorMatrix type=saturate values=0.3 /><feColorMatrix type=hueRotate values=45 />)"
        u8R"(<feColorMatrix type=luminanceToAlpha />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(10 10 40x20)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 0 in=n0,- region=(10 10 40x20) space=1 matrix=[0.5 0 0 0 0.1 0 1 0 0 0 0 0 1 0 0 0 0 0 1 0]
  n2 0 in=n1,- region=(10 10 40x20) space=1 matrix=[0.44910002 0.50049996 0.050399996 0 0 0.1491 0.8005 0.050399996 0 0 0.1491 0.50049996 0.3504 0 0 0 0 0 1 0]
  n3 0 in=n2,- region=(10 10 40x20) space=1 matrix=[0.6188793 -0.29616266 0.67728335 0 0 0.16350253 1.0155203 -0.1790229 0 0 -0.49410677 0.715 0.77910674 0 0 0 0 0 1 0]
  n4 0 in=n3,- region=(10 10 40x20) space=1 matrix=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0.2125 0.7154 0.0721 0 0]
  n5 2 in=n4,- region=(10 10 40x20) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-component-transfer",
      SVGFilterOutputOf(
        u8R"(><feComponentTransfer><feFuncR type=table tableValues="0 0.5 1" />)"
        u8R"(<feFuncG type=discrete tableValues="0 1" /><feFuncB type=linear slope=0.5 intercept=0.25 />)"
        u8R"(<feFuncA type=gamma amplitude=2 exponent=0.5 offset=0.1 /></feComponentTransfer>)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(10 10 40x20)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 1 in=n0,- region=(10 10 40x20) space=1 table=256#78835916855c0eef [0 0 63 25] [64 0 95 255] [128 255 127 255] [192 255 159 255] [255 255 191 255]
  n2 2 in=n1,- region=(10 10 40x20) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-composite-merge-flood",
      SVGFilterOutputOf(
        u8R"(><feFlood flood-color=red flood-opacity=0.5 result=flood />)"
        u8R"(<feComposite in=flood in2=SourceAlpha operator=in result=masked />)"
        u8R"(<feComposite in=masked in2=SourceGraphic operator=arithmetic k1=0.1 k2=0.5 k3=0.5 k4=0 result=mix />)"
        u8R"(<feMerge><feMergeNode in=SourceGraphic /><feMergeNode in=mix /><feMergeNode in=flood /></feMerge>)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(6 8 48x24)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 3 in=-,- region=(6 8 48x24) space=0 colour=[0.5 0 0 0.5]
  n1 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n2 0 in=n1,- region=(10 10 40x20) space=0 matrix=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0]
  n3 5 in=n0,n2 region=(10 10 40x20) space=1 operator=1 k=[0 0 0 0]
  n4 5 in=n3,n1 region=(6 8 48x24) space=1 operator=6 k=[0.1 0.5 0.5 0]
  n5 5 in=n4,n1 region=(6 8 48x24) space=1 operator=0 k=[0 0 0 0]
  n6 5 in=n0,n5 region=(6 8 48x24) space=1 operator=0 k=[0 0 0 0]
  n7 2 in=n6,- region=(6 8 48x24) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-convolve",
      SVGFilterOutputOf(u8R"(><feConvolveMatrix order=3 kernelMatrix="1 2 1 2 4 2 1 2 1" edgeMode=wrap )"
                        u8R"(preserveAlpha=true bias=0.1 />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(6 8 48x24)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 6 in=n0,- region=(6 8 48x24) space=1 order=[3 3] kernel=[1 2 1 2 4 2 1 2 1] target=[1 1] divisor=16 bias=0.1 preserve-alpha=true edge=2
  n2 2 in=n1,- region=(6 8 48x24) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-morphology-displacement-turbulence",
      SVGFilterOutputOf(
        u8R"(><feMorphology radius="2 1" operator=dilate result=fat />)"
        u8R"(<feTurbulence type=fractalNoise baseFrequency=0.05 numOctaves=3 seed=4 stitchTiles=stitch result=noise />)"
        u8R"(<feDisplacementMap in=fat in2=noise scale=5 xChannelSelector=R yChannelSelector=G />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(6 8 48x24)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 12 in=-,- region=(6 8 48x24) space=1 fractal=true frequency=[0.050000004 0.050000004] octaves=3 seed=4 stitch=true[48 24] scale=[1 1]
  n1 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n2 7 in=n1,- region=(8 9 44x22) space=1 radius=[2 1] dilate=true
  n3 9 in=n2,n0 region=(6 8 48x24) space=1 scale=[5 5] channels=0,1
  n4 2 in=n3,- region=(6 8 48x24) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-turbulence",
      SVGFilterOutputOf(
        u8R"(><feTurbulence type=turbulence baseFrequency="0.1 0.02" numOctaves=2 seed=1.5 />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(6 8 48x24)
  n0 12 in=-,- region=(6 8 48x24) space=1 fractal=false frequency=[0.1 0.020000001] octaves=2 seed=1 stitch=false[48 24] scale=[1 1]
  n1 2 in=n0,- region=(6 8 48x24) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-lighting",
      SVGFilterOutputOf(
        u8R"(><feDiffuseLighting in=SourceAlpha surfaceScale=2 diffuseConstant=1.5 lighting-color=yellow result=d>)"
        u8R"(<feDistantLight azimuth=45 elevation=30 /></feDiffuseLighting>)"
        u8R"(<feSpecularLighting in=SourceAlpha specularConstant=0.8 specularExponent=10 result=p>)"
        u8R"(<fePointLight x=20 y=15 z=30 /></feSpecularLighting>)"
        u8R"(<feSpecularLighting in=SourceAlpha specularExponent=4 result=s>)"
        u8R"(<feSpotLight x=0 y=0 z=50 pointsAtX=30 pointsAtY=20 pointsAtZ=0 specularExponent=2 limitingConeAngle=30 />)"
        u8R"(</feSpecularLighting><feComposite in=d in2=p /><feComposite in2=s />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(6 8 48x24)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 0 in=n0,- region=(10 10 40x20) space=0 matrix=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0]
  n2 11 in=n1,- region=(6 8 48x24) space=1 surface=1 constants=0,1 exponent=4 colour=[1 1 1] light=2[-6 -8 50][0.48666427 0.32444286 -0.8111071],2,-0.8660254,-0.88202536
  n3 11 in=n1,- region=(6 8 48x24) space=1 surface=1 constants=0,0.8 exponent=10 colour=[1 1 1] light=1[14 7 30][0 0 -1],1,0,0
  n4 10 in=n1,- region=(6 8 48x24) space=1 surface=2 constants=1.5,0 exponent=1 colour=[1 1 0] light=0[0.6123724 0.6123724 0.5][0 0 -1],1,0,0
  n5 5 in=n4,n3 region=(6 8 48x24) space=1 operator=0 k=[0 0 0 0]
  n6 5 in=n5,n2 region=(6 8 48x24) space=1 operator=0 k=[0 0 0 0]
  n7 2 in=n6,- region=(6 8 48x24) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-tile-subregion",
      SVGFilterOutputOf(
        u8R"(x=0 y=0 width=2 height=2><feFlood flood-color=blue x=10 y=10 width=8 height=6 result=f />)"
        u8R"(<feOffset in=f dx=2 dy=1 x=10 y=10 width=10 height=8 /><feTile />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(10 10 80x40)
  n0 3 in=-,- region=(10 10 8x6) space=0 colour=[0 0 1 1]
  n1 2 in=n0,- region=(12 11 8x6) space=1 offset=[2 1]
  n2 13 in=n1,- region=(10 10 80x40) space=1 tile=(10 10 10x8)
  n3 2 in=n2,- region=(10 10 80x40) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-object-bounding-box-units",
      SVGFilterOutputOf(u8R"(primitiveUnits=objectBoundingBox><feGaussianBlur stdDeviation="0.05 0.1" />)"
                        u8R"(<feOffset dx=0.1 dy=0.2 x=0 y=0 width=0.5 height=1.5 />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(10 12 20x20)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 8 in=n0,- region=(6 8 48x24) space=1 deviation=[2.0000002 2] edge=0
  n2 2 in=n1,- region=(10 12 20x20) space=1 offset=[4 4]
  n3 2 in=n2,- region=(10 12 20x20) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-colour-interpolation",
      SVGFilterOutputOf(
        u8R"(><feGaussianBlur stdDeviation=1 color-interpolation-filters=sRGB />)"
        u8R"(<feOffset dx=1 /><feColorMatrix type=saturate values=0.5 color-interpolation-filters=sRGB />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(8 8 46x24)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 8 in=n0,- region=(7 8 46x24) space=0 deviation=[1 1] edge=0
  n2 2 in=n1,- region=(8 8 46x24) space=1 offset=[1 0]
  n3 0 in=n2,- region=(8 8 46x24) space=0 matrix=[0.6065 0.3575 0.036 0 0 0.1065 0.85749996 0.036 0 0 0.1065 0.3575 0.536 0 0 0 0 0 1 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-user-space-region",
      SVGFilterOutputOf(
        u8R"(filterUnits=userSpaceOnUse x=5 y=0 width=60 height=40><feGaussianBlur stdDeviation=3 />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(5 1 54x38)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 8 in=n0,- region=(5 1 54x38) space=1 deviation=[3 3] edge=0
  n2 2 in=n1,- region=(5 1 54x38) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-image-element",
      SVGFilterOutputOf(u8R"(><feImage href="#ref" result=img /><feComposite in=img in2=SourceGraphic />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(6 8 48x24)
  s0 (10 10 40x20) space=0 premultiplied=true source
  s1 (6 8 48x24) space=0 premultiplied=true image
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 2 in=s1,- region=(6 8 48x24) space=0 offset=[0 0]
  n2 5 in=n1,n0 region=(6 8 48x24) space=1 operator=0 k=[0 0 0 0]
  n3 2 in=n2,- region=(6 8 48x24) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-shared-input",
      SVGFilterOutputOf(u8R"(><feOffset dx=2 result=a />)"
                        u8R"(<feComposite in=a in2=a operator=arithmetic k2=0.5 k3=0.5 result=b />)"
                        u8R"(<feComposite in=b in2=b operator=arithmetic k2=0.5 k3=0.5 />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(6 8 48x24)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 2 in=n0,- region=(12 10 40x20) space=1 offset=[2 0]
  n2 5 in=n1,n1 region=(6 8 48x24) space=1 operator=6 k=[0 0.5 0.5 0]
  n3 5 in=n2,n2 region=(6 8 48x24) space=1 operator=6 k=[0 0.5 0.5 0]
  n4 2 in=n3,- region=(6 8 48x24) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE("svg-scaled-target",
                            SVGFilterOutputOf(u8R"(><feGaussianBlur stdDeviation=2 /><feOffset dx=2 dy=3 />)",
                                              u8R"x(transform="scale(2 1.5)")x"),
                            R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=2x1.5
  result=(16 16 92x32)
  s0 (20 15 80x30) space=0 premultiplied=true source
  n0 2 in=s0,- region=(20 15 80x30) space=0 offset=[0 0]
  n1 8 in=n0,- region=(12 12 96x36) space=1 deviation=[4 3] edge=0
  n2 2 in=n1,- region=(16 16 92x32) space=1 offset=[4 4.5]
  n3 2 in=n2,- region=(16 16 92x32) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-drop-shadow-element",
      SVGFilterOutputOf(
        u8R"(><feDropShadow dx=2 dy=3 stdDeviation=1.5 flood-color=navy flood-opacity=0.7 />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(6 8 48x24)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 0 in=n0,- region=(6 8 48x24) space=1 matrix=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0.21586053 0 0 0 0.7 0]
  n2 8 in=n1,- region=(6 8 48x24) space=1 deviation=[1.5 1.5] edge=0
  n3 2 in=n2,- region=(6 8 48x24) space=1 offset=[2 3]
  n4 5 in=n0,n3 region=(6 8 48x24) space=1 operator=0 k=[0 0 0 0]
  n5 2 in=n4,- region=(6 8 48x24) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE(
      "svg-layer-chain",
      SVGFilterOutputOf(
        u8R"(color-interpolation-filters=sRGB><feGaussianBlur stdDeviation=2 />)"
        u8R"(<feColorMatrix type=saturate values=0 /><feDropShadow dx=1 dy=1 stdDeviation=1 />)"),
      R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(6 8 48x24)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 8 in=n0,- region=(6 8 48x24) space=0 deviation=[2 2] edge=0
  n2 0 in=n1,- region=(6 8 48x24) space=0 matrix=[0.213 0.715 0.072 0 0 0.213 0.715 0.072 0 0 0.213 0.715 0.072 0 0 0 0 0 1 0]
  n3 0 in=n2,- region=(6 8 48x24) space=0 matrix=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0]
  n4 8 in=n3,- region=(6 8 48x24) space=0 deviation=[1 1] edge=0
  n5 2 in=n4,- region=(6 8 48x24) space=0 offset=[1 1]
  n6 5 in=n2,n5 region=(6 8 48x24) space=0 operator=0 k=[0 0 0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE("svg-blend-modes",
                            SVGFilterOutputOf(u8R"(><feFlood flood-color=red result=r />)"
                                              u8R"(<feBlend in=SourceGraphic in2=r mode=multiply />)"),
                            R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(6 8 48x24)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 3 in=-,- region=(6 8 48x24) space=0 colour=[1 0 0 1]
  n1 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n2 4 in=n1,n0 region=(6 8 48x24) space=1 blend=2
  n3 2 in=n2,- region=(6 8 48x24) space=0 offset=[0 0]
)f");
    KRYS_FILTER_OUTPUT_CASE("svg-identity", SVGFilterOutputOf(u8R"(><feOffset />)"), R"f(clip (0 0 200x100)
)f");
    KRYS_FILTER_OUTPUT_CASE("svg-invalid-input", SVGFilterOutputOf(u8R"(><feOffset in=nowhere dx=4 />)"),
                            R"f(clip (0 0 200x100)
filtered-image source=(10 10 40x20) scale=1x1
  result=(14 10 40x20)
  s0 (10 10 40x20) space=0 premultiplied=true source
  n0 2 in=s0,- region=(10 10 40x20) space=0 offset=[0 0]
  n1 2 in=n0,- region=(14 10 40x20) space=1 offset=[4 0]
  n2 2 in=n1,- region=(14 10 40x20) space=0 offset=[0 0]
)f");
  }

#undef KRYS_FILTER_OUTPUT_CASE
}
