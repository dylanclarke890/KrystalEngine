#include "Krystal.Web/Rendering/SVG/SVGMarkerData.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Paint/Path.hpp"

namespace krys::web::tests
{
  namespace
  {
    KRYS_NODISCARD List<MarkerPosition> MarkerPositionsOf(const krys::Path &path,
                                                          bool reverseStart = false) noexcept
    {
      List<MarkerPosition> positions;
      SVGMarkerData data(positions, reverseStart);
      for (const auto &segment : path.Segments())
      {
        SVGMarkerData::UpdateFromPathSegment(data, segment);
      }
      data.PathIsDone();
      return positions;
    }

    /// @brief A triangle placed so that the origin and its start lie in different directions from its last
    /// corner: right along its bottom, up its right side, then (if closed) down and left back to the start.
    KRYS_NODISCARD krys::Path MarkerTriangle() noexcept
    {
      krys::Path triangle;
      triangle.MoveTo({10, 50});
      triangle.LineTo({50, 50});
      triangle.LineTo({50, 10});
      return triangle;
    }

    void CheckMarker(const MarkerPosition &position, SVGMarkerType type, PointF origin, float angle)
    {
      CHECK(position.Type == type);
      CHECK(position.Origin == origin);
      CHECK(position.Angle == Catch::Approx(angle));
    }
  }

  // https://svgwg.org/svg2-draft/painting.html#RenderingMarkers: only the ends of an open subpath point along
  // the path; every other vertex points half way between the segments either side, and a closepath joins a
  // subpath's last segment (the closing line) to its first.
  TEST_CASE("SVGMarkerData: an open subpath's ends point along it", "[Rendering][SVG][SVGMarkerData]")
  {
    auto positions = MarkerPositionsOf(MarkerTriangle());
    REQUIRE(positions.size() == 3u);
    CheckMarker(positions[0], StartMarker, {10, 50}, 0);
    CheckMarker(positions[1], MidMarker, {50, 50}, -45);
    CheckMarker(positions[2], EndMarker, {50, 10}, -90);
  }

  TEST_CASE("SVGMarkerData: a closed subpath's start bisects its closing line and first segment",
            "[Rendering][SVG][SVGMarkerData]")
  {
    SECTION("the close is a line back to the start")
    {
      auto triangle = MarkerTriangle();
      triangle.Close();
      auto positions = MarkerPositionsOf(triangle);
      REQUIRE(positions.size() == 4u);
      // The closing line heads down and left (135 degrees); the first segment right (0 degrees).
      CheckMarker(positions[0], StartMarker, {10, 50}, 67.5f);
      CheckMarker(positions[1], MidMarker, {50, 50}, -45);
      // Up (-90 degrees) in, along the closing line out.
      CheckMarker(positions[2], MidMarker, {50, 10}, 202.5f);
      CheckMarker(positions[3], EndMarker, {10, 50}, 67.5f);
    }

    SECTION("a zero-length close is passed over")
    {
      // Its direction is the next segment's: the subpath's first, as at any join. The vertex before it, at
      // the same point, joins the last line to the first segment.
      auto triangle = MarkerTriangle();
      triangle.LineTo({10, 50});
      triangle.Close();
      auto positions = MarkerPositionsOf(triangle);
      REQUIRE(positions.size() == 5u);
      CheckMarker(positions[0], StartMarker, {10, 50}, 0);
      CheckMarker(positions[2], MidMarker, {50, 10}, 202.5f);
      CheckMarker(positions[3], MidMarker, {10, 50}, 67.5f);
      CheckMarker(positions[4], EndMarker, {10, 50}, 0);
    }

    SECTION("a closed subpath before another")
    {
      auto path = MarkerTriangle();
      path.Close();
      path.MoveTo({100, 100});
      path.LineTo({110, 100});
      auto positions = MarkerPositionsOf(path);
      REQUIRE(positions.size() == 6u);
      CheckMarker(positions[0], StartMarker, {10, 50}, 67.5f);
      CheckMarker(positions[3], MidMarker, {10, 50}, 67.5f);
      // The next subpath is open.
      CheckMarker(positions[4], MidMarker, {100, 100}, 0);
      CheckMarker(positions[5], EndMarker, {110, 100}, 0);
    }

    SECTION("auto-start-reverse turns the start marker round")
    {
      auto triangle = MarkerTriangle();
      triangle.Close();
      auto positions = MarkerPositionsOf(triangle, true);
      REQUIRE(positions.size() == 4u);
      CheckMarker(positions[0], StartMarker, {10, 50}, 67.5f - 180);
      CheckMarker(positions[3], EndMarker, {10, 50}, 67.5f);
    }
  }
}
