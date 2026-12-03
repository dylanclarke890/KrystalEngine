#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceFilter.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web.Tests/StringTestUtils.hpp"
#include "Krystal.Web.Tests/Style/ResolverTestUtils.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListItems.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBufferDisplayListBackend.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/RenderLayerModelObject.hpp"
#include "Krystal.Web/Rendering/RenderTreeAsText.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResources.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResourcesCache.hpp"
#include "Krystal.Web/Svg/Elements/SVGElement.hpp"

namespace krys::web::tests
{
  using style::tests::ResolverFixture;

  namespace
  {
    constexpr const char8_t *FilteredShape =
      u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=200 height=100>)html"
      u8R"html(<filter id=f x=0 y=0 width=1 height=1><feOffset dx=2 dy=3 /></filter>)html"
      u8R"html(<rect id=r x=10 y=10 width=40 height=20 fill=green filter="url(#f)" /></svg></body>)html";

    /// @brief The filtered image buffers drawn in @p list and the lists it draws, in order.
    void CollectSVGFilterDraws(const display_list::DisplayList &list,
                               List<const display_list::DrawFilteredImageBuffer *> &draws) noexcept
    {
      for (const auto &item : list.Items())
      {
        if (const auto *draw = std::get_if<display_list::DrawFilteredImageBuffer>(&item))
        {
          draws.push_back(draw);
        }
        else if (const auto *nested = std::get_if<display_list::DrawDisplayList>(&item))
        {
          CollectSVGFilterDraws(*nested->GetDisplayList(), draws);
        }
      }
    }

    KRYS_NODISCARD List<const display_list::DrawFilteredImageBuffer *>
      SVGFilterDraws(const display_list::DisplayList &list) noexcept
    {
      List<const display_list::DrawFilteredImageBuffer *> draws;
      CollectSVGFilterDraws(list, draws);
      return draws;
    }

    /// @brief What @p buffer records, followed by what the image buffers it draws record.
    KRYS_NODISCARD utf8_string SVGFilterRecording(const ImageBuffer &buffer) noexcept
    {
      auto list = static_cast<ImageBufferDisplayListBackend *>(buffer.Backend())->CopyDisplayList();
      auto text = list->AsText({});
      for (const auto &item : list->Items())
      {
        if (const auto *draw = std::get_if<display_list::DrawImageBuffer>(&item))
        {
          text += SVGFilterRecording(draw->GetImageBuffer());
        }
      }
      return text;
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "LegacyRenderSVGResourceFilter: the render tree",
                   "[Rendering][SVG][LegacyRenderSVGResourceFilter]")
  {
    ResolverFixture fixture {FilteredShape};

    // A filter dumps its units and its graph; its primitives dump nothing; a filtered shape dumps the filter
    // it uses, with the filter region.
    auto text = ExternalRepresentation(fixture.Frame.get());
    CAPTURE(css::tests::ToNarrow(text));
    CHECK(Contains(
      text,
      u8R"(RenderSVGResourceFilter {filter} [id="f"] [filterUnits=objectBoundingBox] [primitiveUnits=userSpaceOnUse]
          [feOffset dx="2.00" dy="3.00"]
            [SourceGraphic]
)"));
    CHECK_FALSE(Contains(text, u8"RenderSVGResourceFilterPrimitive"));
    CHECK(Contains(text, u8R"([filter="f"] RenderSVGResourceFilter {filter} at (10,10) size 40x20)"));

    auto *renderer = fixture.ById(u8"r").Renderer();
    REQUIRE(renderer);
    auto *resources = SVGResourcesCache::CachedResourcesForRenderer(*renderer);
    REQUIRE(resources);
    CHECK(resources->Filter() == fixture.ById(u8"f").Renderer());
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "LegacyRenderSVGResourceFilter: painting",
                   "[Rendering][SVG][LegacyRenderSVGResourceFilter]")
  {
    // A filtered shape is drawn into an image buffer, which is drawn through the filter.
    PaintFixture fixture(FilteredShape);
    auto painted = fixture.Painted();
    CAPTURE(css::tests::ToNarrow(painted));
    CHECK(Contains(painted, u8R"((draw-filtered-image-buffer
  (source-image-rect at (10,10) size 40x20)))"));

    // A filter that does nothing isn't applied.
    auto identity =
      PaintFixture(u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=200 height=100>)html"
                   u8R"html(<filter id=f><feOffset /></filter>)html"
                   u8R"html(<rect x=10 y=10 width=40 height=20 filter="url(#f)" /></svg></body>)html")
        .Painted();
    CAPTURE(css::tests::ToNarrow(identity));
    CHECK_FALSE(Contains(identity, u8"draw-filtered-image-buffer"));
    CHECK(Contains(identity, u8"(fill-rect"));
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "LegacyRenderSVGResourceFilter: filtering boxes",
                   "[Rendering][SVG][LegacyRenderSVGResourceFilter]")
  {
    // A box whose filter is a url() is painted through the SVG filter it refers to, and the filter's layer
    // watches the filter element.
    PaintFixture fixture(
      u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=0 height=0>)html"
      u8R"html(<filter id=f><feGaussianBlur stdDeviation=2 /></filter></svg>)html"
      u8R"html(<div id=box style="width: 40px; height: 30px; background: green; filter: url(#f)"></div></body>)html");
    auto painted = fixture.Painted();
    CAPTURE(css::tests::ToNarrow(painted));
    CHECK(Contains(painted, u8"(draw-filtered-image-buffer"));

    auto *layer = Downcast<RenderLayerModelObject>(*fixture.ById(u8"box").Renderer()).Layer();
    REQUIRE(layer);
    CHECK(layer->FilterMovesPixels());
    CHECK(layer->HasFilterOutsets());
  }

  TEST_CASE_METHOD(css::tests::ValueFixture,
                   "LegacyRenderSVGResourceFilter: a client's source is kept between paints",
                   "[Rendering][SVG][LegacyRenderSVGResourceFilter]")
  {
    PaintFixture fixture(FilteredShape);
    auto first = fixture.PaintedDisplayList();
    auto firstDraws = SVGFilterDraws(*first);
    REQUIRE(firstDraws.size() == 1);
    REQUIRE(firstDraws[0]->SourceImage());
    const auto *source = firstDraws[0]->SourceImage();
    CHECK(Contains(SVGFilterRecording(*source), u8"(color #008000)"));

    // Painting again draws the same source through the filter, without drawing the client into it again.
    auto again = fixture.PaintedDisplayList();
    auto againDraws = SVGFilterDraws(*again);
    REQUIRE(againDraws.size() == 1);
    CHECK(againDraws[0]->SourceImage() == source);
    CHECK(SVGFilterRecording(*againDraws[0]->SourceImage()) == SVGFilterRecording(*source));

    // A changed client is drawn afresh.
    (void)fixture.ById(u8"r").SetAttribute(DOMStringAtom(u8"fill"), DOMString(u8"red"));
    auto changed = fixture.PaintedDisplayList();
    auto changedDraws = SVGFilterDraws(*changed);
    REQUIRE(changedDraws.size() == 1);
    REQUIRE(changedDraws[0]->SourceImage());
    CHECK(Contains(SVGFilterRecording(*changedDraws[0]->SourceImage()), u8"(color #FF0000)"));
  }

  TEST_CASE_METHOD(css::tests::ValueFixture,
                   "LegacyRenderSVGResourceFilter: an feImage follows what it shows",
                   "[Rendering][SVG][LegacyRenderSVGResourceFilter]")
  {
    // The referenced element comes first (see KNOWN-ISSUES.md).
    PaintFixture fixture(
      u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=200 height=100>)html"
      u8R"html(<rect id=shown x=100 y=10 width=20 height=20 fill=blue />)html"
      u8R"html(<rect x=10 y=10 width=40 height=20 fill=green filter="url(#f)" />)html"
      u8R"html(<filter id=f filterUnits=userSpaceOnUse x=0 y=0 width=200 height=100><feImage href="#shown" />)html"
      u8R"html(<feMerge><feMergeNode in=SourceGraphic /><feMergeNode /></feMerge></filter></svg></body>)html");
    auto shownImage = [&]() -> utf8_string
    {
      auto list = fixture.PaintedDisplayList();
      auto draws = SVGFilterDraws(*list);
      REQUIRE(draws.size() == 1);
      utf8_string recorded;
      for (const auto &image : draws[0]->GetFilter().SourceImages)
      {
        if (image)
        {
          recorded += SVGFilterRecording(*image);
        }
      }
      return recorded;
    };
    CHECK(Contains(shownImage(), u8"(color #0000FF)"));
    (void)fixture.ById(u8"shown").SetAttribute(DOMStringAtom(u8"fill"), DOMString(u8"yellow"));
    CHECK(Contains(shownImage(), u8"(color #FFFF00)"));
  }

  TEST_CASE_METHOD(css::tests::ValueFixture,
                   "LegacyRenderSVGResourceFilter: an feImage showing its own client",
                   "[Rendering][SVG][LegacyRenderSVGResourceFilter]")
  {
    // Drawing the client for its feImage applies the filter to it again, which draws nothing rather than
    // recursing; the client is still drawn through the filter, every paint.
    PaintFixture fixture(
      u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=200 height=100>)html"
      u8R"html(<rect id=self x=10 y=50 width=40 height=20 fill=green filter="url(#f)" />)html"
      u8R"html(<filter id=f filterUnits=userSpaceOnUse x=0 y=0 width=200 height=100><feImage href="#self" />)html"
      u8R"html(</filter></svg></body>)html");
    for (int paint = 0; paint < 2; ++paint)
    {
      auto list = fixture.PaintedDisplayList();
      auto draws = SVGFilterDraws(*list);
      REQUIRE(draws.size() == 1);
      size_t shownImages = 0;
      for (const auto &image : draws[0]->GetFilter().SourceImages)
      {
        if (image)
        {
          ++shownImages;
          CHECK_FALSE(Contains(SVGFilterRecording(*image), u8"fill-rect"));
        }
      }
      CHECK(shownImages == 1);
    }
  }
}
