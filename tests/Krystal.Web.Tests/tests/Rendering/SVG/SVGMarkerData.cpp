#include "Krystal.Web/Rendering/SVG/SVGMarkerData.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Paint/Path.hpp"

namespace krys::web::tests
{
  namespace
  {
    KRYS_NODISCARD List<MarkerPosition> MarkerPositionsOf(const krys::Path &path) noexcept
    {
      List<MarkerPosition> positions;
      SVGMarkerData data(positions, false);
      for (const auto &segment : path.Segments())
      {
        SVGMarkerData::UpdateFromPathSegment(data, segment);
      }
      data.PathIsDone();
      return positions;
    }
  }

  TEST_CASE("SVGMarkerData: a close is a line back to the subpath's start", "[Rendering][SVG][SVGMarkerData]")
  {
    // A triangle placed so that the origin and its start lie in different directions from its last corner.
    krys::Path triangle;
    triangle.MoveTo({10, 50});
    triangle.LineTo({50, 50});
    triangle.LineTo({50, 10});
    triangle.Close();
    auto positions = MarkerPositionsOf(triangle);
    REQUIRE(positions.size() == 4u);

    CHECK(positions[0].Type == StartMarker);
    CHECK(positions[0].Angle == Catch::Approx(0));
    CHECK(positions[1].Type == MidMarker);
    CHECK(positions[1].Angle == Catch::Approx(-45));

    // The last corner bisects the way in (up, -90 degrees) and the way out along the close, back down to the
    // start (135 degrees).
    CHECK(positions[2].Type == MidMarker);
    CHECK(positions[2].Origin == PointF(50, 10));
    CHECK(positions[2].Angle == Catch::Approx(202.5));

    // The end marker, back at the start, points along the close.
    CHECK(positions[3].Type == EndMarker);
    CHECK(positions[3].Origin == PointF(10, 50));
    CHECK(positions[3].Angle == Catch::Approx(135));
  }
}
