#include "Krystal.Web/Graphics/DisplayLists/DisplayListReach.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Graphics/Path.hpp"

#include <algorithm>

namespace krys::web::tests
{
  namespace
  {
    /// @brief How many items of @p list are drawn where only @p shown shows.
    KRYS_NODISCARD size_t CountDrawnIn(const DisplayList &list, const RectF &shown)
    {
      list.FindReaches();
      DisplayListRecorder recorder(GraphicsContextState {}, shown, {});
      recorder.AppendDisplayList(list);
      return recorder.TakeDisplayList()->Items().size();
    }

    /// @brief Whether what @p record draws is left out where only @p shown shows.
    KRYS_NODISCARD bool IsLeftOutIn(const RectF &shown, auto &&record)
    {
      DisplayListRecorder recorder({1'000, 1'000});
      record(recorder);
      const auto list = recorder.TakeDisplayList();
      list->FindReaches();
      DisplayListRecorder into(GraphicsContextState {}, shown, {});
      into.AppendDisplayList(*list);
      const auto drawn = into.TakeDisplayList();
      return std::ranges::none_of(drawn->Items(), [](const display_list::Item &item)
                                  { return std::holds_alternative<display_list::FillRect>(item); });
    }
  }

  TEST_CASE("DisplayListReach: what's outside of what shows isn't drawn", "[Graphics][DisplayList]")
  {
    DisplayListRecorder recorder({1'000, 1'000});
    recorder.FillRect({0, 0, 10, 10});
    recorder.FillRect({500, 500, 10, 10});
    recorder.Save();
    recorder.Translate(500, 0);
    recorder.FillRect({0, 0, 10, 10});
    recorder.FillRect({0, 500, 10, 10});
    recorder.Restore();
    const auto list = recorder.TakeDisplayList();
    REQUIRE(list->Items().size() == 7u);

    CHECK(list->Reaches().empty());
    CHECK(CountDrawnIn(*list, {0, 0, 1'000, 1'000}) == 7u);
    CHECK_FALSE(list->Reaches().empty());
    // The group goes with what's in it.
    CHECK(CountDrawnIn(*list, {0, 0, 100, 100}) == 1u);
    CHECK(CountDrawnIn(*list, {450, 0, 100, 100}) == 4u);
    CHECK(CountDrawnIn(*list, {450, 450, 100, 100}) == 5u);
    CHECK(CountDrawnIn(*list, {200, 200, 100, 100}) == 0u);
  }

  TEST_CASE("DisplayListReach: reaches take in the state that things are drawn in", "[Graphics][DisplayList]")
  {
    SECTION("Clips narrow them")
    {
      const auto record = [](DisplayListRecorder &recorder)
      {
        recorder.Clip({0, 0, 20, 20});
        recorder.FillRect({0, 0, 500, 500});
      };
      CHECK(IsLeftOutIn({100, 100, 50, 50}, record));
      CHECK_FALSE(IsLeftOutIn({10, 10, 50, 50}, record));
    }

    SECTION("Shadows widen them")
    {
      const auto record = [](DisplayListRecorder &recorder)
      {
        recorder.SetDropShadow(
          DropShadow {.Offset = {100, 0}, .BlurRadius = {5, 5}, .Colour = {0, 0, 0, 255}});
        recorder.FillRect({0, 0, 20, 20});
      };
      CHECK_FALSE(IsLeftOutIn({105, 5, 10, 10}, record));
      CHECK_FALSE(IsLeftOutIn({122, 5, 10, 10}, record));
      CHECK(IsLeftOutIn({200, 5, 10, 10}, record));
    }

    SECTION("What clears what's around it is always drawn")
    {
      const auto record = [](DisplayListRecorder &recorder)
      {
        recorder.SetCompositeOperation(CompositeOperator::DestinationIn);
        recorder.FillRect({0, 0, 20, 20});
      };
      CHECK_FALSE(IsLeftOutIn({200, 200, 10, 10}, record));
    }

    SECTION("What's filtered may be drawn from outside of what shows")
    {
      const auto record = [](DisplayListRecorder &recorder)
      {
        recorder.SetLayerFilter(LayerFilter {.Type = LayerFilter::Kind::Blur, .BlurRadius = {40, 40}});
        recorder.BeginTransparencyLayer(1);
        recorder.FillRect({0, 0, 20, 20});
        recorder.EndTransparencyLayer();
      };
      CHECK_FALSE(IsLeftOutIn({30, 5, 10, 10}, record));
    }
  }

  TEST_CASE("DisplayListReach: masks are kept for what they cut", "[Graphics][DisplayList]")
  {
    DisplayListRecorder recorder({1'000, 1'000});
    recorder.BeginTransparencyLayer(1);
    recorder.FillRect({0, 0, 500, 500});
    recorder.BeginTransparencyLayer(CompositeOperator::DestinationIn, BlendMode::Normal);
    recorder.FillRect({0, 0, 20, 20});
    recorder.EndTransparencyLayer();
    recorder.EndTransparencyLayer();
    const auto list = recorder.TakeDisplayList();
    list->FindReaches();

    DisplayListRecorder into(GraphicsContextState {}, {100, 100, 50, 50}, {});
    into.AppendDisplayList(*list);
    const auto drawn = into.TakeDisplayList();
    // All but what fills the mask, as none of that shows.
    CHECK(drawn->Items().size() == list->Items().size() - 1);
  }

  TEST_CASE("DisplayListReach: lists that set the whole transform are drawn whole", "[Graphics][DisplayList]")
  {
    DisplayListRecorder recorder({1'000, 1'000});
    recorder.FillRect({500, 500, 10, 10});
    recorder.SetTransform(AffineTransform(1, 0, 0, 1, 5, 5));
    recorder.FillRect({0, 0, 10, 10});
    const auto list = recorder.TakeDisplayList();
    CHECK(CountDrawnIn(*list, {0, 0, 100, 100}) == 3u);
    CHECK(list->Reaches().empty());
  }
}
