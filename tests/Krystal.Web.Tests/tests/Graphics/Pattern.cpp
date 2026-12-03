#include "Krystal.Web/Graphics/Pattern.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/Graphics/SourceBrush.hpp"

namespace krys::web::tests
{
  TEST_CASE("Pattern: tiles and brushes", "[Graphics][Pattern]")
  {
    auto buffer = ImageBuffer::Create({10, 20}, 2);
    REQUIRE(buffer);
    Ref<ImageBuffer> tile = buffer;

    // A pattern's tile image is the buffer it was made with, its size in the buffer's pixels.
    auto pattern = Pattern::Create(SourceImage {Ref<ImageBuffer>(tile)},
                                   {true, false, AffineTransform::CreateTranslation({1, 2})});
    CHECK(pattern->TileImageBuffer() == tile.get());
    CHECK(pattern->TileNativeImage() == nullptr);
    CHECK(pattern->TileImage().Size() == SizeI(20, 40));
    CHECK(pattern->RepeatX());
    CHECK_FALSE(pattern->RepeatY());
    pattern->SetPatternSpaceTransform(AffineTransform::CreateScale({3, 3}));
    CHECK(pattern->PatternSpaceTransform() == AffineTransform::CreateScale({3, 3}));

    // Its tiling is the whole tile image, placed by its transform and repeating as it says.
    CHECK(pattern->Tiling()
          == PatternTiling {
            .PatternSpace = AffineTransform::CreateScale({3, 3}), .TileSize = {20, 40}, .RepeatY = false});

    // A brush paints with a pattern in place of a gradient; brushes with patterns are equal only with the
    // same pattern.
    SourceBrush brush;
    brush.SetPattern(Ref<Pattern>(pattern));
    CHECK(brush.GetPattern() == pattern.get());
    CHECK(brush.GetGradient() == nullptr);
    CHECK(brush.HasPatternOrGradient());
    CHECK_FALSE(brush.PackedColor());

    SourceBrush same;
    same.SetPattern(Ref<Pattern>(pattern));
    CHECK(brush == same);
    SourceBrush other;
    other.SetPattern(Pattern::Create(SourceImage {Ref<ImageBuffer>(tile)}));
    CHECK_FALSE(brush == other);

    TextStream ts;
    ts << brush;
    auto dump = ts.Release();
    CAPTURE(css::tests::ToNarrow(dump));
    CHECK(dump.contains(u8"(tile-size width=20 height=40)"));
    CHECK(dump.contains(u8"(pattern-space-transform {m=((3.00,0.00)(0.00,3.00)) t=(0.00,0.00)})"));

    // The graphics context's fill and stroke patterns are its brushes'.
    auto &context = tile->Context();
    context.SetStrokePattern(Ref<Pattern>(pattern));
    CHECK(context.StrokePattern() == pattern.get());
    CHECK(context.FillPattern() == nullptr);
  }

  TEST_CASE("Pattern: drawing an image as a pattern", "[Graphics][Pattern]")
  {
    const SizeF image {10, 10};

    SECTION("The tile is placed at the phase, moved by its place in the image")
    {
      const auto drawn = TilingForDrawnPattern(image, {0, 0, 100, 100}, {0, 0, 10, 10},
                                               AffineTransform::CreateScale({2, 2}), {5, 6}, {});
      CHECK(drawn.Tiling.PatternSpace
            == AffineTransform::CreateTranslation({5, 6}) * AffineTransform::CreateScale({2, 2}));
      CHECK(drawn.Tiling.TileSize == SizeF(10, 10));
      CHECK_FALSE(drawn.TileSource);
    }

    SECTION("The whole image repeats only along an axis the destination reaches past it on")
    {
      // Scaled to fit the destination's width exactly, and repeated down it.
      const auto drawn = TilingForDrawnPattern(image, {0, 0, 20, 60}, {0, 0, 10, 10},
                                               AffineTransform::CreateScale({2, 2}), {}, {});
      CHECK_FALSE(drawn.Tiling.RepeatX);
      CHECK(drawn.Tiling.RepeatY);
    }

    SECTION("Part of the image, or spacing, makes the tile a copy of its own")
    {
      const auto part = TilingForDrawnPattern(image, {0, 0, 100, 100}, {2, 3, 4, 5}, {}, {}, {});
      CHECK(part.TileSource == RectF(2, 3, 4, 5));
      CHECK(part.Tiling.TileSize == SizeF(4, 5));
      CHECK(part.Tiling.PatternSpace == AffineTransform::CreateTranslation({2, 3}));

      // Spacing is in the destination's units, so a scaled pattern's is smaller in the tile's.
      const auto spaced = TilingForDrawnPattern(image, {0, 0, 100, 100}, {0, 0, 10, 10},
                                                AffineTransform::CreateScale({2, 2}), {}, {4, 6});
      CHECK(spaced.TileSource == RectF(0, 0, 10, 10));
      CHECK(spaced.Tiling.Spacing == SizeF(2, 3));
      CHECK(spaced.Tiling.RepeatX);
    }
  }
}
