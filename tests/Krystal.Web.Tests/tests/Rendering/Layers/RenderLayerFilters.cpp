#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListItems.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBufferDisplayListBackend.hpp"

namespace krys::web::tests
{
  namespace
  {
    const display_list::DrawFilteredImageBuffer *FirstFilteredDraw(const display_list::DisplayList &list)
    {
      for (const auto &item : list.Items())
      {
        if (const auto *draw = std::get_if<display_list::DrawFilteredImageBuffer>(&item))
        {
          return draw;
        }
        if (const auto *nested = std::get_if<display_list::DrawDisplayList>(&item))
        {
          if (auto *found = FirstFilteredDraw(*nested->GetDisplayList()))
          {
            return found;
          }
        }
      }
      return nullptr;
    }
  }

  TEST_CASE("RenderLayerFilters: the source is drawn afresh each paint",
            "[Rendering][Layers][RenderLayerFilters]")
  {
    // A source buffer kept between paints would record every paint's drawing, so its recording would grow.
    PaintFixture fixture(
      u8"<!DOCTYPE html><body style=\"margin: 0\"><svg width=0 height=0><filter id=f>"
      u8"<feGaussianBlur stdDeviation=2 /></filter></svg>"
      u8"<div style=\"margin: 20px; width: 40px; height: 30px; background: green; filter: url(#f)\">"
      u8"</div></body>");
    Maybe<size_t> firstRecordedItems;
    for (int paint = 0; paint < 3; ++paint)
    {
      auto list = fixture.PaintedDisplayList();
      const auto *draw = FirstFilteredDraw(*list);
      REQUIRE(draw);
      REQUIRE(draw->SourceImage());
      auto *backend = static_cast<ImageBufferDisplayListBackend *>(draw->SourceImage()->Backend());
      const auto recordedItems = backend->CopyDisplayList()->Items().size();
      if (!firstRecordedItems)
      {
        firstRecordedItems = recordedItems;
      }
      CHECK(recordedItems == *firstRecordedItems);
    }
  }
}
