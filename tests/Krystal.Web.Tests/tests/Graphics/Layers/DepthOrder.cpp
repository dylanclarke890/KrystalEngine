#include "Krystal.Web/Graphics/Layers/DepthOrder.hpp"
#include "catch2/catch_test_macros.hpp"
#include <cmath>
#include <string>

namespace krys::web::tests
{
  namespace
  {
    /// @brief A plane 100 pixels across about the middle of the view, after @p transform.
    template <typename TTransform>
    KRYS_NODISCARD PlaneInSpace PlaneFor(TTransform transform)
    {
      auto matrix = TransformationMatrix {};
      transform(matrix);
      return {.ToView = matrix, .Bounds = RectF(-50, -50, 100, 100)};
    }

    /// @brief The parts of @p planes in order, with a `|` for each cut: "1 0| 2 0|".
    KRYS_NODISCARD std::string OrderOf(Span<const PlaneInSpace> planes)
    {
      auto text = std::string();
      for (const auto &part : OrderByDepth(planes))
      {
        text += (text.empty() ? "" : " ") + std::to_string(part.Plane) + std::string(part.Cuts.size(), '|');
      }
      return text;
    }

    KRYS_NODISCARD bool Keeps(const PlanePart &part, float x, float y)
    {
      for (const auto &cut : part.Cuts)
      {
        const auto isRight =
          cut.Along.Width() * (y - cut.Through.Y()) - cut.Along.Height() * (x - cut.Through.X()) > 0;
        if (isRight == cut.IsLeft)
        {
          return false;
        }
      }
      return true;
    }
  }

  TEST_CASE("DepthOrder: what's nearer is drawn later",
            "[Graphics][DepthOrder][css-transforms-2:3d-rendering-contexts]")
  {
    const auto at = [](double z)
    {
      return PlaneFor([z](TransformationMatrix &m) { m.Translate3d(0, 0, z); });
    };
    CHECK(OrderOf(List<PlaneInSpace> {at(20), at(-10), at(5)}) == "1 2 0");
    // As near, they're in order, and so are those that don't overlap.
    CHECK(OrderOf(List<PlaneInSpace> {at(5), at(5), at(5)}) == "0 1 2");
    CHECK(OrderOf(List<PlaneInSpace> {at(20),
                                      PlaneFor([](TransformationMatrix &m) { m.Translate3d(200, 0, -10); })})
          == "0 1");
    CHECK(OrderByDepth({}).empty());
  }

  TEST_CASE("DepthOrder: planes that cross are cut where they do",
            "[Graphics][DepthOrder][css-transforms-2:3d-rendering-contexts]")
  {
    const auto turned = [](double degrees)
    {
      return PlaneFor([degrees](TransformationMatrix &m) { m.Rotate3d(0, degrees, 0); });
    };
    const auto planes = List<PlaneInSpace> {turned(40), turned(-40)};
    const auto parts = OrderByDepth(planes);
    REQUIRE(parts.size() == 3);
    CHECK(parts[0].Plane == 1);
    CHECK(parts[1].Plane == 0);
    CHECK(parts[2].Plane == 1);
    // On the left the first is nearer, as what's turned by more than nothing comes forward there.
    CHECK(Keeps(parts[0], -20, 0));
    CHECK_FALSE(Keeps(parts[0], 20, 0));
    CHECK_FALSE(Keeps(parts[2], -20, 0));
    CHECK(Keeps(parts[2], 20, 0));
    CHECK(std::abs(parts[0].Cuts[0].Through.X()) < .01f);
    CHECK(std::abs(parts[0].Cuts[0].Along.Width()) < .01f);
  }

  TEST_CASE("DepthOrder: the faces of a cube aren't cut", "[Graphics][DepthOrder]")
  {
    const auto face = [](double x, double y)
    {
      return PlaneFor(
        [x, y](TransformationMatrix &m)
        {
          m.ApplyPerspective(400);
          m.Rotate3d(-25, 35, 0);
          m.Rotate3d(x, y, 0);
          m.Translate3d(0, 0, 50);
        });
    };
    const auto cube =
      List<PlaneInSpace> {face(0, 0), face(0, 90), face(0, 180), face(0, 270), face(90, 0), face(-90, 0)};
    const auto parts = OrderByDepth(cube);
    CHECK(parts.size() == 6);
    // Whatever's on top faces the viewer.
    auto covered = 0;
    for (auto x = -80; x <= 80; x += 7)
    {
      for (auto y = -80; y <= 80; y += 7)
      {
        const PlaneInSpace *top = nullptr;
        for (const auto &part : parts)
        {
          const auto &plane = cube[part.Plane];
          const auto inverse = plane.ToView.Inverse();
          REQUIRE(inverse);
          const auto local =
            inverse->ProjectPoint(PointF(static_cast<float>(x) + .3f, static_cast<float>(y) + .3f));
          top = plane.Bounds.Contains(local) ? &plane : top;
        }
        if (top)
        {
          ++covered;
          CHECK_FALSE(top->ToView.IsBackFaceVisible());
        }
      }
    }
    CHECK(covered > 100);
  }

  TEST_CASE("DepthOrder: what isn't seen is left out", "[Graphics][DepthOrder]")
  {
    const auto edgeOn = PlaneFor([](TransformationMatrix &m) { m.Rotate3d(0, 90, 0); });
    const auto behindViewer = PlaneFor(
      [](TransformationMatrix &m)
      {
        m.ApplyPerspective(100);
        m.Translate3d(0, 0, 150);
      });
    const auto seen = PlaneFor([](TransformationMatrix &) {});
    CHECK(OrderOf(List<PlaneInSpace> {edgeOn, behindViewer, seen}) == "2");
  }

  TEST_CASE("DepthOrder: planes that are in front of each other all the way round are cut",
            "[Graphics][DepthOrder]")
  {
    // Three bars, each over the next at one end.
    const auto bar = [](double degrees)
    {
      auto matrix = TransformationMatrix {};
      matrix.Rotate3d(0, 0, degrees);
      matrix.Translate3d(0, 40, 0);
      matrix.Rotate3d(0, 15, 0);
      return PlaneInSpace {.ToView = matrix, .Bounds = RectF(-120, -10, 240, 20)};
    };
    const auto planes = List<PlaneInSpace> {bar(0), bar(120), bar(240)};
    const auto parts = OrderByDepth(planes);
    CHECK(parts.size() == 4);
  }

  TEST_CASE("DepthOrder: many planes that cross end up with every pixel once", "[Graphics][DepthOrder]")
  {
    List<PlaneInSpace> planes;
    for (auto index = 0; index < 6; ++index)
    {
      planes.push_back(PlaneFor(
        [index](TransformationMatrix &m)
        {
          m.ApplyPerspective(500);
          m.Rotate3d(index * 17 - 40, index * 23 - 50, index * 11);
        }));
    }
    const auto parts = OrderByDepth(planes);
    CHECK(parts.size() > 6);
    CHECK(parts.size() < 64);
    // At any point, each plane has only one part, and they're from the furthest to the nearest.
    for (const auto x : {-21.3f, -3.7f, 8.1f, 19.9f})
    {
      for (const auto y : {-17.2f, 2.3f, 15.4f})
      {
        auto last = -1e9;
        auto seen = 0;
        for (const auto &part : parts)
        {
          if (!Keeps(part, x, y))
          {
            continue;
          }
          ++seen;
          const auto &matrix = planes[part.Plane].ToView;
          const auto inverse = matrix.Inverse();
          REQUIRE(inverse);
          const auto local = inverse->ProjectPoint(PointF(x, y));
          const auto depth = static_cast<double>(matrix.MapPoint(Point3F(local.X(), local.Y(), 0)).Z());
          CHECK(depth >= last - .2);
          last = depth;
        }
        CHECK(seen == 6);
      }
    }
  }
}
