#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::tests
{
  using Catch::Approx;

  TEST_CASE("RoundedRect", "[Geometry][RoundedRect]")
  {
    RoundedRect::Radii radii {SizeF {10, 10}, SizeF {20, 20}, SizeF {0, 0}, SizeF {5, 5}};
    CHECK_FALSE(radii.IsZero());
    CHECK_FALSE(radii.HasEvenCorners());
    CHECK(RoundedRect::Radii {4}.IsUniformCornerRadius());
    CHECK(RoundedRect::Radii {}.IsZero());

    SECTION("radii")
    {
      auto scaled = radii;
      scaled.Scale(2);
      CHECK(scaled.TopLeft() == SizeF {20, 20});
      CHECK(scaled.TopRight() == SizeF {40, 40});

      // Expanding leaves zero corners alone.
      auto expanded = radii;
      expanded.Expand(1, 2, 3, 4);
      CHECK(expanded.TopLeft() == SizeF {13, 11});
      CHECK(expanded.TopRight() == SizeF {24, 21});
      CHECK(expanded.BottomLeft() == SizeF {0, 0});
      CHECK(expanded.BottomRight() == SizeF {9, 7});

      auto shrunk = radii;
      shrunk.Shrink(15);
      CHECK(shrunk.TopLeft() == SizeF {0, 0});
      CHECK(shrunk.TopRight() == SizeF {5, 5});

      auto expandedEvenIfZero = radii;
      expandedEvenIfZero.ExpandEvenIfZero(2);
      CHECK(expandedEvenIfZero.BottomLeft() == SizeF {2, 2});
    }

    SECTION("constraints")
    {
      // The top radii sum to 30 in a rect 15 wide, so they're scaled by a half.
      RectF rect {0, 0, 15, 100};
      CHECK(CalcBorderRadiiConstraintScaleFor(rect, radii) == Approx(0.5));

      RoundedRect roundedRect {rect, radii};
      CHECK(roundedRect.IsRounded());
      CHECK_FALSE(roundedRect.IsRenderable());
      roundedRect.AdjustRadii();
      CHECK(roundedRect.IsRenderable());
      CHECK(roundedRect.GetRadii().TopLeft() == SizeF {5, 5});
      CHECK(roundedRect.GetRadii().TopRight() == SizeF {10, 10});
    }

    SECTION("geometry")
    {
      RoundedRect roundedRect {RectF {0, 0, 100, 100}, RoundedRect::Radii {10}};
      CHECK(roundedRect.TopLeftCorner() == RectF {0, 0, 10, 10});
      CHECK(roundedRect.BottomRightCorner() == RectF {90, 90, 10, 10});

      // Away from the corners, the rect spans its full width; at the top, the corners pull it in.
      float minX = 0;
      float maxX = 0;
      CHECK(roundedRect.XInterceptsAtY(50, minX, maxX));
      CHECK(minX == 0);
      CHECK(maxX == 100);
      CHECK(roundedRect.XInterceptsAtY(0, minX, maxX));
      CHECK(minX == Approx(10));
      CHECK(maxX == Approx(90));
      CHECK_FALSE(roundedRect.XInterceptsAtY(150, minX, maxX));

      CHECK(roundedRect.IntersectionIsRectangular(RectF {20, 20, 10, 10}));
      CHECK_FALSE(roundedRect.IntersectionIsRectangular(RectF {0, 0, 5, 5}));

      roundedRect.InflateWithRadii(10);
      CHECK(roundedRect.Rect() == RectF {-10, -10, 120, 120});
      // The radii scale with the rect (here by 120 / 100).
      CHECK(roundedRect.GetRadii().TopLeft() == SizeF {12, 12});
    }
  }
}
