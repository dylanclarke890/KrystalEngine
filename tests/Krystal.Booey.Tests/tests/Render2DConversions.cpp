#include "Krystal.Booey/Render2DConversions.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"
#include "Krystal.Web/Graphics/Paths/Path.hpp"
#include <numbers>

namespace krys::boo::tests
{
  namespace
  {
    KRYS_NODISCARD bool Near(Vec2f a, Vec2f b, float tolerance = 1e-3f)
    {
      return std::abs(a.x - b.x) <= tolerance && std::abs(a.y - b.y) <= tolerance;
    }
  }

  TEST_CASE("Render2D conversions: colours", "[UI]")
  {
    CHECK(ToColour(Colour(Colour::red)) == SRGBA<uint8> {255, 0, 0, 255});
    CHECK(ToColour(Colour(SRGBA<uint8> {0, 0, 255, 200}), 0.5f) == SRGBA<uint8> {0, 0, 255, 100});
    // An invalid colour is transparent.
    CHECK(ToColour(Colour()) == SRGBA<uint8> {});
    // Other spaces are converted to sRGB.
    CHECK(ToColour(Colour(SRGBA<float> {1.f, 0.5f, 0.f, 1.f})) == SRGBA<uint8> {255, 128, 0, 255});
  }

  TEST_CASE("Render2D conversions: paths", "[UI]")
  {
    SECTION("Lines and curves keep their points")
    {
      web::Path path;
      path.MoveTo({1, 2});
      path.AddLineTo({10, 2});
      path.AddQuadCurveTo({10, 10}, {1, 10});
      path.AddBezierCurveTo({0, 8}, {0, 4}, {1, 2});
      path.CloseSubpath();
      const auto converted = ToPath(path);
      CHECK(converted.Verbs().size() == 5u);
      CHECK(converted.Verbs()[2] == PathVerb::QuadTo);
      CHECK(converted.Verbs()[4] == PathVerb::Close);
      CHECK(converted.Points()[0] == Vec2f {1, 2});
      CHECK(converted.Points()[1] == Vec2f {10, 2});
    }

    SECTION("An arc to a corner turns at the corner, tangent to both lines")
    {
      web::Path path;
      path.MoveTo({0, 0});
      path.AddArcTo({10, 0}, {10, 10}, 4);
      const auto converted = ToPath(path);
      // A line to the first tangent point, then the quarter circle to the second.
      REQUIRE(converted.Verbs()[1] == PathVerb::LineTo);
      CHECK(Near(converted.Points()[1], {6, 0}));
      CHECK(Near(converted.Points().back(), {10, 4}));
    }

    SECTION("An arc to a straight line is a line to the corner")
    {
      web::Path path;
      path.MoveTo({0, 0});
      path.AddArcTo({10, 0}, {20, 0}, 4);
      const auto converted = ToPath(path);
      REQUIRE(converted.Verbs().size() == 2u);
      CHECK(converted.Points()[1] == Vec2f {10, 0});
    }

    SECTION("Arcs run clockwise or anticlockwise from their start angle")
    {
      web::Path clockwise;
      clockwise.AddArc({10, 10}, 5, 0, std::numbers::pi_v<float> / 2, web::RotationDirection::Clockwise);
      auto converted = ToPath(clockwise);
      CHECK(Near(converted.Points().front(), {15, 10}));
      CHECK(Near(converted.Points().back(), {10, 15}));

      web::Path anticlockwise;
      anticlockwise.AddArc({10, 10}, 5, 0, std::numbers::pi_v<float> / 2,
                           web::RotationDirection::Counterclockwise);
      converted = ToPath(anticlockwise);
      CHECK(Near(converted.Points().back(), {10, 15}));
      // The long way round passes through the top.
      bool passesTop = false;
      for (const auto point : converted.Points())
      {
        passesTop = passesTop || point.y < 6.f;
      }
      CHECK(passesTop);
    }

    SECTION("A rotated ellipse is rotated about its centre")
    {
      web::Path path;
      path.AddEllipse({10, 10}, 8, 2, std::numbers::pi_v<float> / 2, 0, 2 * std::numbers::pi_v<float>,
                      web::RotationDirection::Clockwise);
      const auto converted = ToPath(path);
      // The long axis is now vertical: it starts 8 below the centre.
      CHECK(Near(converted.Points().front(), {10, 18}));
    }

    SECTION("Rects and rounded rects become closed contours")
    {
      web::Path path;
      path.AddRect({0, 0, 10, 10});
      path.AddRoundedRect(RoundedRect({20, 0, 10, 10}, {2, 4}, {2, 4}, {2, 4}, {2, 4}));
      const auto converted = ToPath(path);
      size_t closes = 0;
      for (const auto verb : converted.Verbs())
      {
        closes += verb == PathVerb::Close ? 1u : 0u;
      }
      CHECK(closes == 2u);
    }
  }
}
