#include "Krystal.Web/SVG/MarkerPositions.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/SVG/PathData.hpp"
#include <format>
#include <string>

namespace krys::web::tests
{
  namespace
  {
    /// @brief The markers of the path @p data: each one's place (`s`, `m` or `e`), vertex and angle.
    KRYS_NODISCARD std::string MarkersOn(DOMStringView data)
    {
      std::string result;
      for (const auto &position : svg::MarkerPositions(svg::PathData(data).Segments()))
      {
        result += std::format("{}{}{:g},{:g}@{:g}", result.empty() ? "" : " ",
                              "sme"[static_cast<size_t>(position.Place)], position.Vertex.X(),
                              position.Vertex.Y(), position.Angle);
      }
      return result;
    }
  }

  TEST_CASE("MarkerPositions: only an open subpath's ends point along it",
            "[SVG][MarkerPositions][svg:RenderingMarkers]")
  {
    CHECK(MarkersOn(u8"M10 50H50V10") == "s10,50@0 m50,50@-45 e50,10@-90");
    // Along a curve's control points, or past those where it starts or ends.
    CHECK(MarkersOn(u8"M0 0C0 10 20 10 20 0") == "s0,0@90 e20,0@-90");
    CHECK(MarkersOn(u8"M0 0C0 0 20 20 20 20") == "s0,0@45 e20,20@45");
    // An arc's vertices are its ends, however many curves draw it.
    CHECK(MarkersOn(u8"M0 0A10 10 0 0 1 20 0") == "s0,0@-90 e20,0@90");
  }

  TEST_CASE("MarkerPositions: a closed subpath's ends join its closing line to its start",
            "[SVG][MarkerPositions][svg:RenderingMarkers]")
  {
    CHECK(MarkersOn(u8"M10 50H50V10Z") == "s10,50@67.5 m50,50@-45 m50,10@-157.5 e10,50@67.5");
    CHECK(MarkersOn(u8"M10 50H50V10ZM100 100h10")
          == "s10,50@67.5 m50,50@-45 m50,10@-157.5 m10,50@67.5 m100,100@0 e110,100@0");
    // What follows without a moveto starts at the vertex the close ended on.
    CHECK(MarkersOn(u8"M10 50H50V10Zh10") == "s10,50@67.5 m50,50@-45 m50,10@-157.5 m10,50@67.5 e20,50@0");
  }

  TEST_CASE("MarkerPositions: segments without a length take the directions of those around them",
            "[SVG][MarkerPositions][svg:PathDirectionality]")
  {
    CHECK(MarkersOn(u8"M0 0h10h0v10") == "s0,0@0 m10,0@0 m10,0@90 e10,10@90");
    CHECK(MarkersOn(u8"M0 0h0v10") == "s0,0@90 m0,0@90 e0,10@90");
    CHECK(MarkersOn(u8"M0 0v10h0") == "s0,0@90 m0,10@90 e0,10@90");
    CHECK(MarkersOn(u8"M10 50H50V10L10 50Z")
          == "s10,50@67.5 m50,50@-45 m50,10@-157.5 m10,50@135 e10,50@67.5");
    CHECK(MarkersOn(u8"M5 5h0") == "s5,5@0 e5,5@0");
    // The directions they take are those of the ends next to them.
    CHECK(MarkersOn(u8"M0 0C0 10 20 10 20 0h0") == "s0,0@90 m20,0@-90 e20,0@-90");
    CHECK(MarkersOn(u8"M0 0h0C0 10 20 10 20 0") == "s0,0@90 m0,0@90 e20,0@-90");
    CHECK(MarkersOn(u8"M5 5ZZ") == "s5,5@0 m5,5@0 e5,5@0");
  }

  TEST_CASE("MarkerPositions: a half turn goes anticlockwise", "[SVG][MarkerPositions][svg:RenderingMarkers]")
  {
    CHECK(MarkersOn(u8"M0 0h10h-10") == "s0,0@0 m10,0@-90 e0,0@180");
    CHECK(MarkersOn(u8"M50 0v50z") == "s50,0@-180 m50,50@0 e50,0@-180");
  }

  TEST_CASE("MarkerPositions: a path of one vertex has a marker at each end",
            "[SVG][MarkerPositions][svg:RenderingMarkers]")
  {
    CHECK(MarkersOn(u8"") == "");
    CHECK(MarkersOn(u8"M5 5") == "s5,5@0 e5,5@0");
    CHECK(MarkersOn(u8"M5 5M9 9") == "s5,5@0 e9,9@0");
  }
}
