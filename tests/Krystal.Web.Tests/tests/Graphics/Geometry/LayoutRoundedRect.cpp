#include "Krystal.Web/Graphics/Geometry/LayoutRoundedRect.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"

namespace krys::web::tests
{
  TEST_CASE("LayoutRoundedRect", "[Graphics][RoundedRect]")
  {
    LayoutRoundedRect roundedRect {LayoutRect {0, 0, 100, 50},
                                   LayoutRoundedRect::Radii {{10, 10}, {10, 10}, {10, 10}, {10, 10}}};
    CHECK(roundedRect.IsRounded());
    CHECK(roundedRect.IsRenderable());
    CHECK(roundedRect.GetRadii().MinimumRadius() == 10);

    CHECK(roundedRect.Contains(LayoutRect {20, 20, 10, 10}));
    CHECK_FALSE(roundedRect.Contains(LayoutRect {0, 0, 2, 2}));

    // A quad over the clipped top-left corner misses; one through the middle hits.
    CHECK_FALSE(roundedRect.IntersectsQuad(QuadF {RectF {0, 0, 1, 1}}));
    CHECK(roundedRect.IntersectsQuad(QuadF {RectF {40, 20, 10, 10}}));

    SECTION("radii")
    {
      auto oversized = LayoutRoundedRect {LayoutRect {0, 0, 20, 20},
                                          LayoutRoundedRect::Radii {{20, 20}, {20, 20}, {0, 0}, {0, 0}}};
      CHECK_FALSE(oversized.IsRenderable());
      oversized.AdjustRadii();
      CHECK(oversized.IsRenderable());
      CHECK(oversized.GetRadii().TopLeft() == LayoutSize {10, 10});

      auto transposed = LayoutRoundedRect {LayoutRect {0, 0, 100, 50},
                                           LayoutRoundedRect::Radii {{1, 2}, {3, 4}, {5, 6}, {7, 8}}}
                          .TransposedRect();
      CHECK(transposed.Rect() == LayoutRect {0, 0, 50, 100});
      CHECK(transposed.GetRadii().TopLeft() == LayoutSize {2, 1});

      auto edges = roundedRect;
      edges.SetRadiiForEdges(LayoutRoundedRect::Radii {}, RectEdges<bool> {true, false, false, true});
      CHECK(edges.GetRadii().TopLeft().IsZero());
      CHECK_FALSE(edges.GetRadii().BottomLeft().IsZero());
    }

    SECTION("pixel snapping")
    {
      auto snapped = roundedRect.PixelSnappedRoundedRectForPainting(2);
      CHECK(snapped.Rect() == RectF {0, 0, 100, 50});
      CHECK(snapped.GetRadii().TopLeft() == SizeF {10, 10});

      RoundedRect fromLayout {roundedRect};
      CHECK(fromLayout.Rect() == RectF {0, 0, 100, 50});
    }
  }
}
