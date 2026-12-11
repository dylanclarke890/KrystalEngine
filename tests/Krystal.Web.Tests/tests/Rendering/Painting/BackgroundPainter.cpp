#include "Krystal.Web/Rendering/Painting/BackgroundPainter.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Threading/ManualWorkQueue.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Loader/TestLoader.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web/Platform/PlatformStrategies.hpp"

namespace krys::web::tests
{
  TEST_CASE("BackgroundPainter: the canvas takes the root's background, or the body's",
            "[Rendering][BackgroundPainter]")
  {
    CHECK(Painted(u8"<style>body{margin:0;background:red}</style>") == u8R"(
(set-state
  (change-flags [composite-mode])
  (composite-mode 
    (composite-operation copy)
    (blend-mode normal)))
(fill-rect-with-color
  (rect at (0,0) size 200x100)
  (color #FFFFFF))
(set-state
  (change-flags [composite-mode])
  (composite-mode 
    (composite-operation source-over)
    (blend-mode normal)))
(fill-composited-rect
  (rect at (0,0) size 200x100)
  (color #FF0000)
  (composite-operation copy)
  (blend-mode normal)))");

    CHECK(Painted(u8"<style>html{background:#eee}body{margin:10px;height:20px;background:red}</style>")
          == u8R"(
(set-state
  (change-flags [composite-mode])
  (composite-mode 
    (composite-operation copy)
    (blend-mode normal)))
(fill-rect-with-color
  (rect at (0,0) size 200x100)
  (color #FFFFFF))
(set-state
  (change-flags [composite-mode])
  (composite-mode 
    (composite-operation source-over)
    (blend-mode normal)))
(fill-composited-rect
  (rect at (0,0) size 200x100)
  (color #EEEEEE)
  (composite-operation copy)
  (blend-mode normal))
(fill-composited-rect
  (rect at (10,10) size 180x20)
  (color #FF0000)
  (composite-operation source-over)
  (blend-mode normal)))");
  }

  TEST_CASE("BackgroundPainter: clips to the content box", "[Rendering][BackgroundPainter]")
  {
    CHECK(Painted(u8"<style>body{margin:0}div{width:40px;height:20px;padding:5px;border:2px solid "
                  u8"transparent;background:green content-box}</style><div></div>")
          == u8R"(
(set-state
  (change-flags [composite-mode])
  (composite-mode 
    (composite-operation copy)
    (blend-mode normal)))
(fill-rect-with-color
  (rect at (0,0) size 200x100)
  (color #FFFFFF))
(set-state
  (change-flags [composite-mode])
  (composite-mode 
    (composite-operation source-over)
    (blend-mode normal)))
(fill-composited-rect
  (rect at (0,0) size 200x100)
  (color #FFFFFF)
  (composite-operation copy)
  (blend-mode normal))
(save)
(clip
  (rect at (7,7) size 40x20))
(fill-composited-rect
  (rect at (0,0) size 54x34)
  (color #008000)
  (composite-operation source-over)
  (blend-mode normal))
(restore))");
  }

  TEST_CASE("BackgroundPainter: tiles and positions gradient images over the colour",
            "[Rendering][BackgroundPainter]")
  {
    CHECK(Painted(u8"<style>body{margin:0}div{width:40px;height:20px;background:linear-gradient(red,blue) 0 "
                  u8"0/20px 10px}</style><div></div>")
          == Canvas() + u8R"(
(draw-pattern-imagebuffer
  (pattern-transform identity)
  (tile-rect at (0,0) size 1x10)
  (dest-rect at (0,0) size 40x20)
  (phase (0,0))
  (spacing width=0 height=0)))");

    CHECK(Painted(u8"<style>body{margin:0}div{width:40px;height:20px;background:linear-gradient(red,blue) "
                  u8"5px 5px/10px 10px no-repeat,yellow}</style><div></div>")
          == Canvas() + u8R"(
(fill-composited-rect
  (rect at (0,0) size 40x20)
  (color #FFFF00)
  (composite-operation source-over)
  (blend-mode normal))
(save)
(clip
  (rect at (5,5) size 10x10))
(translate
  (x 5.00)
  (y 5.00))
(fill-rect-with-gradient
  (rect at (0,0) size 10x10)
  (gradient 
    (p0 (0,0))
    (p1 (0,10))
    (interpolation sRGB premultiplied)
    (spread pad)
    (stops [color(srgb 1 0 0) at 0.00, color(srgb 0 0 1) at 1.00])))
(restore))");
  }

  TEST_CASE("BackgroundPainter: avoids bleeding under rounded borders", "[Rendering][BackgroundPainter]")
  {
    CHECK(Painted(u8"<style>body{margin:0}div{width:40px;height:20px;border:4px solid "
                  u8"black;border-radius:8px;background:yellow}</style><div></div>")
          == Canvas() + u8R"(
(fill-rounded-rect
  (rect at (1,1) size 46x26
    (top-left width=8 height=8)
    (top-right width=8 height=8)
    (bottom-left width=8 height=8)
    (bottom-right width=8 height=8))
  (color #FFFF00)
  (blend-mode normal))
(set-state
  (change-flags [fill-rule])
  (fill-rule EVEN-ODD))
(fill-path
  (path move to (8,0), add line to (40,0), add curve to (44.42,0) (48,3.58) (48,8), add line to (48,20), add curve to (48,24.42) (44.42,28) (40,28), add line to (8,28), add curve to (3.58,28) (0,24.42) (0,20), add line to (0,8), add curve to (0,3.58) (3.58,0) (8,0), close subpath, move to (8,4), add line to (40,4), add curve to (42.21,4) (44,5.79) (44,8), add line to (44,20), add curve to (44,22.21) (42.21,24) (40,24), add line to (8,24), add curve to (5.79,24) (4,22.21) (4,20), add line to (4,8), add curve to (4,5.79) (5.79,4) (8,4), close subpath)))");

    CHECK(Painted(u8"<style>body{margin:0}div{width:40px;height:20px;border:1px solid "
                  u8"black;border-radius:8px;background:rgba(255,255,0,.5)}</style><div></div>")
          == Canvas() + u8R"(
(save)
(clip-rounded-rect
  (rect at (0,0) size 42x22
    (top-left width=8 height=8)
    (top-right width=8 height=8)
    (bottom-left width=8 height=8)
    (bottom-right width=8 height=8)))
(begin-transparency-layer
  (opacity 1.00))
(fill-composited-rect
  (rect at (0,0) size 42x22)
  (color #FFFF0080)
  (composite-operation source-over)
  (blend-mode normal))
(set-state
  (change-flags [fill-rule])
  (fill-rule EVEN-ODD))
(fill-path
  (path move to (8,0), add line to (34,0), add curve to (38.42,0) (42,3.58) (42,8), add line to (42,14), add curve to (42,18.42) (38.42,22) (34,22), add line to (8,22), add curve to (3.58,22) (0,18.42) (0,14), add line to (0,8), add curve to (0,3.58) (3.58,0) (8,0), close subpath, move to (8,1), add line to (34,1), add curve to (37.87,1) (41,4.13) (41,8), add line to (41,14), add curve to (41,17.87) (37.87,21) (34,21), add line to (8,21), add curve to (4.13,21) (1,17.87) (1,14), add line to (1,8), add curve to (1,4.13) (4.13,1) (8,1), close subpath))
(end-transparency-layer)
(restore))");
  }

  TEST_CASE("BackgroundPainter: casts outer box shadows from outside the clip, spread shadows rounded",
            "[Rendering][BackgroundPainter]")
  {
    CHECK(Painted(u8"<style>body{margin:0}div{margin:10px;width:20px;height:10px;box-shadow:2px 3px 4px "
                  u8"rgba(0,0,0,.5)}</style><div></div>")
          == Canvas() + u8R"(
(save)
(clip
  (rect at (6,7) size 32x22))
(set-state
  (change-flags [drop-shadow])
  (drop-shadow 
    (offset width=-27 height=3)
    (blur-radius width=4 height=4)
    (colour #00000080)))
(clip-out
  (rect at (10,10) size 20x10))
(fill-rect-with-color
  (rect at (39,10) size 20x10)
  (color #000000))
(restore))");

    CHECK(Painted(u8"<style>body{margin:0}div{margin:10px;width:20px;height:10px;background:white;border-"
                  u8"radius:4px;box-shadow:0 0 0 3px blue}</style><div></div>")
          == Canvas() + u8R"(
(save)
(clip
  (rect at (7,7) size 26x16))
(set-state
  (change-flags [drop-shadow])
  (drop-shadow 
    (offset width=-27 height=0)
    (blur-radius width=0 height=0)
    (colour #0000FF)))
(clip-out-rounded-rect
  (rect at (10,10) size 20x10
    (top-left width=4 height=4)
    (top-right width=4 height=4)
    (bottom-left width=4 height=4)
    (bottom-right width=4 height=4)))
(fill-rounded-rect
  (rect at (34,7) size 26x16
    (top-left width=7 height=7)
    (top-right width=7 height=7)
    (bottom-left width=7 height=7)
    (bottom-right width=7 height=7))
  (color #000000)
  (blend-mode normal))
(restore)
(fill-rounded-rect
  (rect at (10,10) size 20x10
    (top-left width=4 height=4)
    (top-right width=4 height=4)
    (bottom-left width=4 height=4)
    (bottom-right width=4 height=4))
  (color #FFFFFF)
  (blend-mode normal)))");
  }

  TEST_CASE("BackgroundPainter: casts inset box shadows from a rect with the box as its hole",
            "[Rendering][BackgroundPainter]")
  {
    CHECK(Painted(u8"<style>body{margin:0}div{margin:10px;width:20px;height:10px;box-shadow:inset 2px 2px "
                  u8"4px black}</style><div></div>")
          == Canvas() + u8R"(
(save)
(clip
  (rect at (10,10) size 20x10))
(translate
  (x 49.00)
  (y 0.00))
(set-state
  (change-flags [drop-shadow])
  (drop-shadow 
    (offset width=-47 height=2)
    (blur-radius width=4 height=4)
    (colour #000000)))
(fill-rect-with-rounded-hole
  (rect at (2,2) size 34x24)
  (rounded-hole-rect at (10,10) size 20x10
    (top-left width=0 height=0)
    (top-right width=0 height=0)
    (bottom-left width=0 height=0)
    (bottom-right width=0 height=0))
  (color #000000))
(restore))");
  }

  TEST_CASE("BackgroundPainter: a large background image decodes on the work queue when first painted",
            "[Rendering][BackgroundPainter][css-backgrounds:background-image]")
  {
    // 400x400 decodes to 640KB, over the 500KB that makes a still image large for decoding.
    constexpr static uint8 LargePNG[] = {
      137, 80,  78,  71,  13,  10,  26,  10,  0,   0,   0,   13,  73,  72,  68,  82,  0,   0,   1,   144, 0,
      0,   1,   144, 8,   6,   0,   0,   0,   128, 191, 54,  204, 0,   0,   4,   130, 73,  68,  65,  84,  120,
      218, 237, 213, 49,  1,   0,   0,   8,   195, 176, 73,  199, 249, 208, 192, 77,  142, 24,  232, 211, 116,
      82,  0,   184, 138, 8,   0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   96,  32,  0,   24,
      8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,
      96,  32,  0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   96,  32,  0,   24,
      8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,
      96,  32,  0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   96,  32,  0,   24,
      8,   0,   6,   2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,
      128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,
      8,   0,   6,   2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,
      128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,
      8,   0,   6,   2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 136,
      0,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   0,   6,   2,   128, 129, 0,   96,  32,  0,
      24,  8,   0,   6,   2,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   0,   6,
      2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   0,   6,   2,   128, 129, 0,   96,  32,  0,
      24,  8,   0,   6,   2,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   0,   6,
      2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   0,   6,   2,   128, 129, 0,   96,  32,  0,
      24,  8,   0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   24,  8,   0,   6,
      2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,
      24,  8,   0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   24,  8,   0,   6,
      2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,
      24,  8,   0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  136, 8,   0,   24,  8,   0,
      6,   2,   128, 129, 0,   96,  32,  0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,
      0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   96,  32,  0,   24,  8,   0,
      6,   2,   128, 129, 0,   96,  32,  0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,
      0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   96,  32,  0,   24,  8,   0,
      6,   2,   128, 129, 0,   96,  32,  0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   128, 129,
      0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,  8,   0,
      6,   2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   128, 129,
      0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,  8,   0,
      6,   2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   128, 129,
      0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 8,   1,   128, 129, 0,   96,  32,  0,   24,  8,
      0,   6,   2,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   0,   6,   2,   128,
      129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,
      0,   6,   2,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   0,   6,   2,   128,
      129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,
      0,   6,   2,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   34,  2,   0,   6,   2,
      128, 129, 0,   96,  32,  0,   24,  8,   0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,
      8,   0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   24,  8,   0,   6,   2,
      128, 129, 0,   96,  32,  0,   24,  8,   0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,
      8,   0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   24,  8,   0,   6,   2,
      128, 129, 0,   96,  32,  0,   24,  8,   0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   96,
      32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   96,  32,  0,   24,  8,   0,   6,   2,
      128, 129, 0,   96,  32,  0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   96,
      32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   96,  32,  0,   24,  8,   0,   6,   2,
      128, 129, 0,   96,  32,  0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  0,   96,
      32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   96,  32,  34,  0,   96,  32,  0,   24,  8,   0,   6,
      2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   128, 129, 0,
      96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,
      2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   128, 129, 0,
      96,  32,  0,   24,  8,   0,   6,   2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,
      2,   128, 129, 0,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   0,   6,   2,   128, 129, 0,
      96,  32,  0,   24,  8,   0,   6,   2,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,
      2,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,   2,   0,   6,   2,   128, 129, 0,
      96,  32,  0,   24,  8,   0,   6,   2,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   6,
      2,   0,   6,   2,   128, 129, 0,   96,  32,  0,   24,  8,   0,   95,  45,  57,  38,  249, 60,  121, 38,
      169, 223, 0,   0,   0,   0,   73,  69,  78,  68,  174, 66,  96,  130};
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///large.png"] = Span<const uint8>(LargePNG);
    ManualWorkQueue queue;
    PlatformStrategies::Singleton().SetWorkQueue(&queue);

    PageInFrameFixture fixture(u8"<style>body{margin:0}</style><div "
                               u8"style='width:400px;height:400px;background:url(file:///large.png)'>",
                               SizeI(500, 500));
    (void)fixture.Painted();
    RunNetworkingTasks();

    auto drawsImage = [&]
    {
      return fixture.Painted().contains(u8"native-image");
    };
    CHECK_FALSE(drawsImage());
    CHECK(queue.PendingCount() == 1);
    CHECK(queue.RunAll() == 1);
    RunNetworkingTasks();
    CHECK(drawsImage());

    PlatformStrategies::Singleton().SetWorkQueue(nullptr);
  }

  TEST_CASE("BackgroundPainter: clips to the text with a mask", "[Rendering][BackgroundPainter]")
  {
    auto painted = Painted(u8"<style>body{margin:0;font:20px/1 sans-serif}div{width:60px;color:transparent;"
                           u8"background:green;background-clip:text}</style><div>Hi</div>");
    // The text is painted into a layer, and the background into another composited onto it with source-in.
    auto mask = painted.find(u8"(begin-transparency-layer");
    REQUIRE(mask != utf8_string::npos);
    auto maskText = painted.find(u8"(draw-glyphs", mask);
    auto sourceIn = painted.find(u8"(composite-operation source-in)", mask);
    auto background = painted.find(u8"(color #008000)", mask);
    CHECK(maskText < sourceIn);
    CHECK(sourceIn < background);
    CHECK(painted.find(u8"(begin-transparency-layer", mask + 1uz) < background);
    // The text itself is painted afterwards, transparent.
    CHECK(painted.find(u8"(draw-glyphs", background) != utf8_string::npos);
  }

  TEST_CASE("BackgroundPainter: paints every mask layer", "[Rendering][BackgroundPainter]")
  {
    // The bottom layer's tiles are 1x20, so the dump shows whether it was painted.
    auto paintedWith = [](utf8_stringview topLayer)
    {
      return Painted(utf8_string(u8"<style>body{margin:0}div{width:40px;height:40px;background:green;"
                                 u8"mask-image:linear-gradient(black,black),linear-gradient(white,white);"
                                 u8"mask-size:auto,40px 20px;")
                     + utf8_string(topLayer) + u8"}</style><div></div>");
    };
    constexpr utf8_stringview bottomLayer = u8"(tile-rect at (0,0) size 1x20)";

    CHECK(paintedWith(u8"").contains(bottomLayer));
    // Opaque black is a transparent luminance mask, which hides nothing.
    CHECK(paintedWith(u8"mask-mode:luminance,alpha").contains(bottomLayer));
    // A layer that intersects with the ones below needs them.
    CHECK(paintedWith(u8"mask-composite:intersect,add").contains(bottomLayer));
  }

  TEST_CASE("BackgroundPainter: clips to the border area", "[Rendering][BackgroundPainter]")
  {
    // A solid border's area is a path to clip to.
    auto solid = Painted(u8"<style>body{margin:0}div{width:40px;height:20px;border:4px solid "
                         u8"transparent;background:green border-area}</style><div></div>");
    CHECK(solid.contains(u8R"((clip-path
  (path move to (0,0), add line to (48,0), add line to (48,28), add line to (0,28), close subpath, move to (4,4), add line to (44,4), add line to (44,24), add line to (4,24), close subpath)
  (wind-rule EVEN-ODD)))"));
    CHECK_FALSE(solid.contains(u8"(begin-transparency-layer"));

    // Other borders are painted into a mask.
    auto dotted = Painted(u8"<style>body{margin:0}div{width:40px;height:20px;border:4px dotted "
                          u8"transparent;background:green border-area}</style><div></div>");
    auto mask = dotted.find(u8"(begin-transparency-layer");
    REQUIRE(mask != utf8_string::npos);
    auto border = dotted.find(u8"(line-style dotted)", mask);
    auto sourceIn = dotted.find(u8"(composite-operation source-in)", mask);
    CHECK(border < sourceIn);
    CHECK(sourceIn < dotted.find(u8"(color #008000)", mask));
  }
}
