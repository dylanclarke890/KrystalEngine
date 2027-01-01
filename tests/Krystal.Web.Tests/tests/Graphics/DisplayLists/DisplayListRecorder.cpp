#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDatabase.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include <numbers>

namespace krys::web::tests
{
  namespace
  {
    using namespace display_list;

    KRYS_NODISCARD utf8_string AsText(DisplayListRecorder &recorder)
    {
      return recorder.TakeDisplayList()->AsText({});
    }

    KRYS_NODISCARD List<std::string_view> ItemNames(const DisplayList &displayList)
    {
      List<std::string_view> names;
      for (const auto &item : displayList.Items())
      {
        names.push_back(std::visit([]<typename TItem>(const TItem &) { return TItem::Name; }, item));
      }
      return names;
    }

    KRYS_NODISCARD List<std::string_view> ItemNames(DisplayListRecorder &recorder)
    {
      return ItemNames(*recorder.TakeDisplayList());
    }

    KRYS_NODISCARD Ref<Gradient> RedToBlue()
    {
      auto gradient = Gradient::Create(
        {.Shape = LinearGradient {{0, 0}, {10, 0}},
         .Interpolation = {.ColourSpace = ColourInterpolationMethod::SRGB {},
                           .AlphaPremultiplication = AlphaPremultiplication::Unpremultiplied}});
      gradient->AddColorStop(ToGradientStop(0, Colour::red));
      gradient->AddColorStop(ToGradientStop(1, Colour::blue));
      return gradient;
    }

    KRYS_NODISCARD Path Triangle()
    {
      Path path;
      path.MoveTo({0, 0});
      path.AddLineTo({10, 0});
      path.AddQuadCurveTo({10, 10}, {0, 10});
      path.CloseSubpath();
      return path;
    }
  }

  TEST_CASE("DisplayListRecorder: records drawing and the state it uses", "[Graphics][DisplayList]")
  {
    DisplayListRecorder recorder({100, 100});
    recorder.Save();
    recorder.Translate(10, 20);
    recorder.SetFillColor(Colour::red);
    recorder.FillRect({0, 0, 10, 10});
    recorder.FillRect({0, 0, 10, 10}, Colour::blue);
    recorder.SetDropShadow({.Offset = {2, 3}, .BlurRadius = {4, 4}, .Colour = SRGBA<uint8> {0, 0, 0}});
    recorder.FillRoundedRect(RoundedRect({0, 0, 20, 20}, {5, 5}, {5, 5}, {5, 5}, {5, 5}), Colour::green);
    recorder.Restore();

    CHECK(AsText(recorder) == u8R"(
(save)
(translate
  (x 10.00)
  (y 20.00))
(set-inline-fill-color
  (color #FF0000))
(fill-rect
  (rect at (0,0) size 10x10)
  (requiresClipToRect 1))
(fill-rect-with-color
  (rect at (0,0) size 10x10)
  (color #0000FF))
(set-state
  (change-flags [drop-shadow])
  (drop-shadow 
    (offset width=2 height=3)
    (blur-radius width=4 height=4)
    (colour #000000)))
(fill-rounded-rect
  (rect at (0,0) size 20x20
    (top-left width=5 height=5)
    (top-right width=5 height=5)
    (bottom-left width=5 height=5)
    (bottom-right width=5 height=5))
  (color #00FF00)
  (blend-mode normal))
(restore))");
  }

  TEST_CASE("DisplayListRecorder: records paths, gradients, layers and text lines", "[Graphics][DisplayList]")
  {
    DisplayListRecorder recorder({100, 100});
    recorder.ClipPath(Triangle(), WindRule::NonZero);
    recorder.ConcatTransform(AffineTransform(2, 0, 0, 2, 5, 5));
    // The stroke is already black, so only its thickness changes.
    recorder.SetStrokeColor(Colour::black);
    recorder.SetStrokeThickness(2);
    recorder.StrokePath(Triangle());
    auto gradient = RedToBlue();
    recorder.FillRect({0, 0, 10, 10}, *gradient);
    recorder.BeginTransparencyLayer(0.5f);
    recorder.DrawLineForText({0, 10, 50, 1}, false);
    recorder.EndTransparencyLayer();

    CHECK(AsText(recorder) == u8R"(
(clip-path
  (path move to (0,0), add line to (10,0), add quad curve to (10,10) (0,10), close subpath)
  (wind-rule NON-ZERO))
(concatenate-transform
  (transform {m=((2.00,0.00)(0.00,2.00)) t=(5.00,5.00)}))
(set-inline-stroke
  (thickness 2.00))
(stroke-path
  (path move to (0,0), add line to (10,0), add quad curve to (10,10) (0,10), close subpath))
(fill-rect-with-gradient
  (rect at (0,0) size 10x10)
  (gradient 
    (p0 (0,0))
    (p1 (10,0))
    (interpolation sRGB unpremultiplied)
    (spread pad)
    (stops [color(srgb 1 0 0) at 0.00, color(srgb 0 0 1) at 1.00])))
(begin-transparency-layer
  (opacity 0.50))
(draw-lines-for-text
  (point (0,10))
  (thickness 1.00)
  (double 0)
  (lineSegments [
    (
      (begin 0.00)
      (end 50.00))])
  (is-printing 0)
  (double 0))
(end-transparency-layer))");
  }

  TEST_CASE("DisplayListRecorder: tracks the transform", "[Graphics][DisplayList]")
  {
    DisplayListRecorder recorder({100, 100});
    GraphicsContext &context = recorder;

    SECTION("Transforms that change nothing aren't recorded")
    {
      context.Translate(0, 0);
      context.Scale(1);
      context.Rotate(2 * std::numbers::pi_v<float>);
      context.ConcatTransform({});
      CHECK(context.GetTransform().IsIdentity());
      CHECK(ItemNames(recorder).empty());
    }

    SECTION("Transforms compose, and a restore brings the transform back")
    {
      context.Save();
      context.Translate(10, 20);
      context.Scale(2);
      CHECK(context.GetTransform() == AffineTransform(2, 0, 0, 2, 10, 20));
      context.SetTransform(AffineTransform(1, 0, 0, 1, 5, 5));
      CHECK(context.GetTransform() == AffineTransform(1, 0, 0, 1, 5, 5));
      context.Restore();
      CHECK(context.GetTransform().IsIdentity());
      CHECK(ItemNames(recorder)
            == List<std::string_view> {"save", "translate", "scale", "set-transform", "restore"});
    }

    SECTION("Unmatched restores and layer ends are ignored")
    {
      context.Restore();
      context.EndTransparencyLayer();
      CHECK(ItemNames(recorder).empty());
    }
  }

  TEST_CASE("DisplayListRecorder: tracks the clip bounds", "[Graphics][DisplayList]")
  {
    DisplayListRecorder recorder({100, 100});
    GraphicsContext &context = recorder;
    CHECK(context.ClipBounds() == RectI(0, 0, 100, 100));

    context.Clip({10, 10, 50, 50});
    CHECK(context.ClipBounds() == RectI(10, 10, 50, 50));

    // Clip bounds are in the current coordinates.
    context.Translate(10, 10);
    CHECK(context.ClipBounds() == RectI(0, 0, 50, 50));

    // Clipping out leaves the bounds as they were.
    context.ClipOut(RectF {0, 0, 20, 20});
    CHECK(context.ClipBounds() == RectI(0, 0, 50, 50));

    // A path clips to its bounding rect.
    context.ClipPath(Triangle());
    CHECK(context.ClipBounds() == RectI(0, 0, 10, 10));

    // Resetting goes back to the initial clip, recorded as a clip to it.
    context.ResetClip();
    CHECK(context.ClipBounds() == RectI(-10, -10, 100, 100));
    CHECK(ItemNames(recorder)
          == List<std::string_view> {"clip", "translate", "clip-out", "clip-path", "reset-clip", "clip"});
  }

  TEST_CASE("DisplayListRecorder: records clips to image buffers", "[Graphics][DisplayList]")
  {
    DisplayListRecorder recorder({100, 100});
    GraphicsContext &context = recorder;
    auto buffer = ImageBuffer::Create({10, 10}, 1);
    REQUIRE(buffer);

    // The clip bounds are the destination rect.
    context.ClipToImageBuffer(*buffer, {5, 5, 10, 10});
    CHECK(context.ClipBounds() == RectI(5, 5, 10, 10));
    CHECK(AsText(recorder) == u8R"(
(clip-to-image-buffer
  (dest-rect at (5,5) size 10x10)))");
  }

  TEST_CASE("DisplayListRecorder: records state changes when something is drawn", "[Graphics][DisplayList]")
  {
    DisplayListRecorder recorder({100, 100});
    GraphicsContext &context = recorder;

    SECTION("Changes made before drawing are recorded once, as they end up")
    {
      context.SetFillColor(Colour::red);
      context.SetFillColor(Colour::blue);
      context.SetStrokeThickness(3);
      context.FillRect({0, 0, 10, 10});
      CHECK(ItemNames(recorder)
            == List<std::string_view> {"set-inline-fill-color", "set-inline-stroke", "fill-rect"});
    }

    SECTION("Changes back to what was last drawn with aren't recorded")
    {
      context.SetFillColor(Colour::red);
      context.FillRect({0, 0, 10, 10});
      context.SetFillColor(Colour::blue);
      context.SetFillColor(Colour::red);
      context.FillRect({0, 0, 10, 10});
      CHECK(ItemNames(recorder)
            == List<std::string_view> {"set-inline-fill-color", "fill-rect", "fill-rect"});
    }

    SECTION("Changes that can't be inlined record the whole state")
    {
      context.SetFillGradient(RedToBlue());
      context.FillRect({0, 0, 10, 10});
      context.SetAlpha(0.5f);
      context.FillRect({0, 0, 10, 10});
      CHECK(ItemNames(recorder)
            == List<std::string_view> {"set-state", "fill-rect", "set-state", "fill-rect"});
    }

    SECTION("A transparency layer starts from what was last drawn with")
    {
      context.SetFillColor(Colour::red);
      context.FillRect({0, 0, 10, 10});
      context.BeginTransparencyLayer(0.5f);
      context.SetFillColor(Colour::blue);
      context.SetFillColor(Colour::red);
      context.FillRect({0, 0, 10, 10});
      context.EndTransparencyLayer();
      CHECK(ItemNames(recorder)
            == List<std::string_view> {"set-inline-fill-color", "fill-rect", "begin-transparency-layer",
                                       "fill-rect", "end-transparency-layer"});
    }

    SECTION("A restore brings the state back")
    {
      context.Save();
      context.SetFillColor(Colour::red);
      context.FillRect({0, 0, 10, 10});
      context.Restore();
      CHECK(context.FillColor() == Colour::black);
    }
  }

  TEST_CASE("DisplayListRecorder: records glyphs", "[Graphics][DisplayList]")
  {
    auto &database = FontDatabase::Singleton();
    (void)database.AddFontFile(std::filesystem::path {KRYS_WEB_TESTS_DATA_DIR} / "fonts" / "Ahem.ttf");
    auto faces = database.FacesInFamily(u8"Ahem");
    REQUIRE(faces.size() == 1u);
    auto font = Font::Create(FontInstance {.Face = ShareRef(*faces.front()), .Size = 16});

    DisplayListRecorder recorder({100, 100});
    const text::Glyph glyphs[] {1, 2, 3};
    const SizeF advances[] {{16, 0}, {16, 0}, {16, 0}};
    recorder.DrawGlyphs(*font, glyphs, advances, {5, 20});

    auto displayList = recorder.TakeDisplayList();
    REQUIRE(displayList->Items().size() == 1u);
    const auto &item = std::get<display_list::DrawGlyphs>(displayList->Items()[0]);
    CHECK(item.GetFont().get() == font.get());
    CHECK(item.Glyphs() == List<text::Glyph> {1, 2, 3});
    CHECK(item.Advances().size() == 3u);
    CHECK(item.LocalAnchor() == PointF(5, 20));
    CHECK(displayList->AsText({}) == u8R"(
(draw-glyphs
  (local-anchor (5,20))
  (length 3)))");
  }

  TEST_CASE("DisplayListRecorder: replays display lists", "[Graphics][DisplayList]")
  {
    DisplayListRecorder source({100, 100});
    source.SetFillColor(Colour::red);
    source.FillRect({0, 0, 10, 10});
    source.Translate(5, 5);
    source.FillRoundedRect(RoundedRect({0, 0, 20, 20}, {5, 5}, {5, 5}, {5, 5}, {5, 5}), Colour::green);
    source.FillRectWithRoundedHole({0, 0, 30, 30}, RoundedRect(RectF {5, 5, 20, 20}), Colour::blue);
    auto displayList = source.TakeDisplayList();

    SECTION("Drawing a display list into a recorder records it as one item")
    {
      DisplayListRecorder recorder({100, 100});
      GraphicsContext &context = recorder;
      context.DrawDisplayList(*displayList);
      CHECK(ItemNames(recorder) == List<std::string_view> {"draw-display-list"});
    }

    SECTION("Appending a display list replays its items")
    {
      DisplayListRecorder recorder({100, 100});
      recorder.AppendDisplayList(*displayList);
      CHECK(static_cast<GraphicsContext &>(recorder).GetTransform() == AffineTransform(1, 0, 0, 1, 5, 5));
      CHECK(recorder.TakeDisplayList()->AsText({}) == displayList->AsText({}));
    }
  }

  namespace
  {
    /// @brief What a rectangle is filled with, and where that ends up.
    struct PlacedFill
    {
      RectF Rect;
      RectI ClipBounds;
      Colour Fill;

      KRYS_NODISCARD bool operator==(const PlacedFill &) const noexcept = default;
    };

    /// @brief Where the rectangles that @p displayList fills end up, drawn into @p context.
    void PlaceFills(const DisplayList &displayList, DisplayListRecorder &context, List<PlacedFill> &fills)
    {
      GraphicsContext &placed = context;
      for (const auto &item : displayList.Items())
      {
        ApplyItem(context, item);
        if (const auto *fill = std::get_if<FillRect>(&item))
        {
          const auto transform = placed.GetTransform();
          fills.push_back({transform.MapRect(fill->Rect()),
                           EnclosingRectI(transform.MapRect(RectF(placed.ClipBounds()))),
                           placed.FillColor()});
        }
      }
    }

    /// @brief Draws a scene with nested state into @p context, calling @p between between what it fills.
    void DrawNestedScene(GraphicsContext &context, const auto &between)
    {
      const auto rect = RectF(0, 0, 10, 10);
      context.Translate(3, 4);
      context.SetFillColor(Colour::red);
      context.FillRect(rect);
      between();
      context.Save();
      context.Clip({0, 0, 50, 60});
      context.Scale({2, 2});
      context.FillRect(rect);
      between();
      context.SetFillColor(Colour::blue);
      between();
      context.FillRect(rect);
      context.Save();
      context.Translate(5, 5);
      context.ClipRoundedRect(RoundedRect({0, 0, 20, 20}, {5, 5}, {5, 5}, {5, 5}, {5, 5}));
      between();
      context.BeginTransparencyLayer(.5f);
      context.Save();
      context.Translate(1, 1);
      context.FillRect(rect);
      context.Restore();
      context.EndTransparencyLayer();
      between();
      context.FillRect(rect);
      context.Restore();
      between();
      context.FillRect(rect);
      context.Restore();
      between();
      context.FillRect(rect);
    }
  }

  TEST_CASE("DisplayListRecorder: what's split draws the same in pieces", "[Graphics][DisplayList]")
  {
    DisplayListRecorder whole({100, 100});
    DrawNestedScene(whole, [] {});
    List<PlacedFill> expected;
    {
      DisplayListRecorder context({100, 100});
      PlaceFills(*whole.TakeDisplayList(), context, expected);
    }
    REQUIRE(expected.size() == 7);

    DisplayListRecorder split({100, 100});
    List<Ref<const DisplayList>> pieces;
    size_t empty = 0;
    DrawNestedScene(split,
                    [&]
                    {
                      if (auto piece = split.SplitDisplayList())
                      {
                        pieces.push_back(ShareRef(*piece));
                      }
                      else
                      {
                        ++empty;
                      }
                    });
    pieces.push_back(split.TakeDisplayList());
    CHECK(pieces.size() == 7);
    CHECK(empty == 1);
    List<PlacedFill> fills;
    for (const auto &piece : pieces)
    {
      // Each by itself, leaving nothing open.
      DisplayListRecorder context({100, 100});
      PlaceFills(*piece, context, fills);
    }
    CHECK(fills == expected);
  }

  TEST_CASE("DisplayListRecorder: the last of what's recorded is as if split off", "[Graphics][DisplayList]")
  {
    const auto isOpen = GENERATE(false, true);
    const auto record = [&](DisplayListRecorder &recorder)
    {
      recorder.FillRect({0, 0, 1, 1}, Colour::red);
      CHECK(recorder.SplitDisplayList());
      recorder.Save();
      recorder.Translate(1, 2);
      recorder.FillRect({0, 0, 2, 2}, Colour::red);
      if (!isOpen)
      {
        recorder.Restore();
      }
    };
    DisplayListRecorder split({100, 100});
    record(split);
    DisplayListRecorder last({100, 100});
    record(last);
    const auto taken = last.TakeLastOfDisplayList();
    REQUIRE(taken);
    CHECK(ItemNames(*taken) == ItemNames(*split.SplitDisplayList()));
    if (isOpen)
    {
      split.Restore();
      last.Restore();
    }

    DisplayListRecorder nothing({100, 100});
    nothing.Translate(1, 2);
    CHECK(!nothing.TakeLastOfDisplayList());
  }

  TEST_CASE("DisplayListRecorder: one that's started again records as a new one", "[Graphics][DisplayList]")
  {
    const auto record = [](DisplayListRecorder &recorder)
    {
      recorder.Save();
      recorder.SetAlpha(.5f);
      recorder.FillRect({0, 0, 1, 1}, Colour::red);
      recorder.Restore();
      recorder.FillRect({0, 0, 2, 2}, Colour::blue);
    };
    DisplayListRecorder again({100, 100});
    again.Translate(3, 4);
    again.Clip({0, 0, 5, 5});
    again.SetAlpha(.25f);
    again.SetFillColor(Colour::red);
    record(again);
    CHECK(again.TakeLastOfDisplayList());
    again.Restart(RectF(0, 0, 50, 60));
    CHECK(static_cast<const GraphicsContext &>(again).GetTransform().IsIdentity());
    CHECK(static_cast<const GraphicsContext &>(again).ClipBounds() == RectI(0, 0, 50, 60));
    CHECK(again.Alpha() == 1);

    DisplayListRecorder fresh({50, 60});
    record(again);
    record(fresh);
    CHECK(again.TakeDisplayList()->AsText({}) == fresh.TakeDisplayList()->AsText({}));
  }

  TEST_CASE("DisplayListRecorder: what's split off undoes its saves", "[Graphics][DisplayList]")
  {
    DisplayListRecorder recorder({100, 100});
    recorder.Save();
    recorder.Translate(1, 2);
    recorder.Save();
    recorder.Clip({0, 0, 5, 5});
    recorder.Restore();
    recorder.FillRect({0, 0, 1, 1}, Colour::red);
    CHECK(ItemNames(*recorder.SplitDisplayList())
          == List<std::string_view> {"save", "translate", "save", "clip", "restore", "fill-rect-with-color",
                                     "restore"});
    recorder.FillRect({0, 0, 2, 2}, Colour::red);
    recorder.Restore();
    // Only what's still open is set again.
    CHECK(ItemNames(recorder)
          == List<std::string_view> {"save", "translate", "fill-rect-with-color", "restore"});
  }
}
