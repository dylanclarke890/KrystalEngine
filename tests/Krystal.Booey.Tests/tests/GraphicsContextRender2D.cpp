#include "Krystal.Booey/GraphicsContextRender2D.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Gfx.Tests/TestDevice.hpp"
#include "Krystal.Image/Bitmap.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextSwitcher.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Graphics/Filters/FilterPrimitive.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDatabase.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include <filesystem>

namespace krys::boo::tests
{
  namespace
  {
    using Pixel = Array<uint8, 4>;

    /// @brief Draws into a target twice, recorded through Krystal.Web and replayed, and directly with
    /// Render2D, so the two can be compared pixel for pixel.
    class ReplayFixture
    {
    protected:
      UniquePtr<gfx::Device> _device;
      UniquePtr<gfx::Renderer2D> _renderer;
      text::FontFaceCache _fonts;
      UniquePtr<ImageBufferTextures> _imageBuffers;
      gfx::TextureHandle _target {};
      constexpr static uint32 Width = 96u;
      constexpr static uint32 Height = 64u;

    public:
      ReplayFixture() : _device(gfx::tests::CreateTestDevice())
      {
        auto renderer = gfx::Renderer2D::Create(*_device);
        REQUIRE(renderer.has_value());
        _renderer = krys::move(*renderer);
        _imageBuffers = CreateUnique<ImageBufferTextures>(*_device, _fonts);
        auto target = _device->CreateTexture(
          {.Format = gfx::TextureFormat::RGBA8Unorm,
           .Width = Width,
           .Height = Height,
           .Usage = EnumSet<gfx::TextureUsage> {gfx::TextureUsage::RenderTarget, gfx::TextureUsage::Sampled},
           .DebugName = u8"Target"});
        REQUIRE(target.has_value());
        _target = *target;
      }

      ~ReplayFixture()
      {
        _imageBuffers = nullptr;
        _fonts.Clear();
        _renderer = nullptr;
        _device->Destroy(_target);
      }

      template <typename TFunc>
      KRYS_NODISCARD List<Pixel> Draw(TFunc draw)
      {
        _device->BeginFrame();
        auto &commands = _device->GetCommandBuffer();
        _renderer->Begin(commands, {.Texture = _target,
                                    .Width = Width,
                                    .Height = Height,
                                    .Format = gfx::TextureFormat::RGBA8Unorm,
                                    .ClearColour = Array<float, 4> {0.f, 0.f, 0.f, 0.f}});
        draw(*_renderer);
        _renderer->End();
        _device->Submit(commands);
        _device->EndFrame();

        List<Pixel> pixels(Width * Height);
        _device->ReadTexture(
          _target, gfx::TextureRegion::Whole2D(Width, Height),
          Span<byte>(reinterpret_cast<byte *>(pixels.data()), pixels.size() * sizeof(Pixel)));
        return pixels;
      }

      /// @brief What @p record draws, recorded into a display list and replayed.
      template <typename TFunc>
      KRYS_NODISCARD List<Pixel> Replayed(TFunc record)
      {
        web::DisplayListRecorder recorder(SizeF {Width, Height});
        record(static_cast<web::GraphicsContext &>(recorder));
        auto displayList = recorder.TakeDisplayList();
        auto pixels = Draw(
          [&](gfx::Renderer2D &renderer)
          {
            GraphicsContextRender2D context(renderer, _fonts, {0, 0, Width, Height}, _imageBuffers.get());
            context.DrawDisplayList(*displayList);
          });
        _imageBuffers->Release();
        return pixels;
      }

      KRYS_NODISCARD static bool Painted(const List<Pixel> &pixels)
      {
        for (const auto &pixel : pixels)
        {
          if (pixel[3])
          {
            return true;
          }
        }
        return false;
      }
    };

    KRYS_NODISCARD web::Path Star()
    {
      web::Path path;
      path.MoveTo({20, 2});
      path.AddLineTo({30, 38});
      path.AddLineTo({2, 14});
      path.AddLineTo({38, 14});
      path.AddLineTo({10, 38});
      path.CloseSubpath();
      return path;
    }
  }

  TEST_CASE_METHOD(ReplayFixture, "GraphicsContextRender2D: fills as Render2D does", "[UI][GPU]")
  {
    SECTION("Rects in a colour and with the brush, faded by the context's alpha")
    {
      auto replayed = Replayed(
        [](web::GraphicsContext &context)
        {
          context.FillRect({4, 4, 20, 10}, Colour::red);
          context.SetFillColor(Colour::blue);
          context.SetAlpha(0.5f);
          context.FillRect({10, 20, 30, 10});
        });
      auto direct = Draw(
        [](gfx::Renderer2D &renderer)
        {
          renderer.FillRect({4, 4, 20, 10}, SRGBA<uint8> {255, 0, 0, 255});
          renderer.FillRect({10, 20, 30, 10}, SRGBA<uint8> {0, 0, 255, 128});
        });
      CHECK(Painted(direct));
      CHECK(replayed == direct);
    }

    SECTION("Rounded rects: circular corners analytically, elliptical ones as paths")
    {
      const RoundedRect circular({4, 4, 30, 20}, {6, 6}, {6, 6}, {6, 6}, {6, 6});
      const RoundedRect elliptical({40, 4, 40, 30}, {12, 6}, {12, 6}, {12, 6}, {12, 6});
      auto replayed = Replayed(
        [&](web::GraphicsContext &context)
        {
          context.FillRoundedRect(circular, Colour::green);
          context.FillRoundedRect(elliptical, Colour::green);
        });
      auto direct = Draw(
        [&](gfx::Renderer2D &renderer)
        {
          renderer.FillRoundedRect(circular, SRGBA<uint8> {0, 255, 0, 255});
          Path path;
          path.AddRoundedRect(elliptical);
          renderer.FillPath(path, WindRule::NonZero, SRGBA<uint8> {0, 255, 0, 255});
        });
      CHECK(replayed == direct);
    }

    SECTION("Paths with the fill rule, and gradients")
    {
      auto gradient = web::Gradient::Create({.Shape = LinearGradient {{0, 0}, {40, 0}}});
      gradient->AddColorStop(web::ToGradientStop(0, Colour::red));
      gradient->AddColorStop(web::ToGradientStop(1, Colour::blue));
      auto replayed = Replayed(
        [&](web::GraphicsContext &context)
        {
          context.SetFillRule(WindRule::EvenOdd);
          context.SetFillGradient(Ref<web::Gradient>(gradient));
          context.FillPath(Star());
        });
      auto direct = Draw([&](gfx::Renderer2D &renderer)
                         { renderer.FillPath(Star().PaintPath(), WindRule::EvenOdd, gradient->Get()); });
      CHECK(Painted(direct));
      CHECK(replayed == direct);
    }

    SECTION("A gradient at the context's alpha")
    {
      auto gradient = web::Gradient::Create({.Shape = LinearGradient {{0, 0}, {40, 0}}});
      gradient->AddColorStop(web::ToGradientStop(0, Colour::red));
      gradient->AddColorStop(web::ToGradientStop(1, Colour::blue));
      auto replayed = Replayed(
        [&](web::GraphicsContext &context)
        {
          context.SetAlpha(0.5f);
          context.SetFillGradient(Ref<web::Gradient>(gradient));
          context.FillRect({4, 4, 40, 20});
        });
      auto direct = Draw([&](gfx::Renderer2D &renderer)
                         { renderer.FillRect({4, 4, 40, 20}, gfx::Paint2D(gradient->Get(), {}, 0.5f)); });
      CHECK(Painted(direct));
      CHECK(replayed == direct);
    }

    SECTION("A rect with a rounded hole")
    {
      const RoundedRect hole({10, 10, 30, 20}, {5, 5}, {5, 5}, {5, 5}, {5, 5});
      auto replayed = Replayed([&](web::GraphicsContext &context)
                               { context.FillRectWithRoundedHole({4, 4, 42, 32}, hole, Colour::black); });
      auto direct =
        Draw([&](gfx::Renderer2D &renderer)
             { renderer.FillRectWithRoundedHole({4, 4, 42, 32}, hole, SRGBA<uint8> {0, 0, 0, 255}); });
      CHECK(replayed == direct);
    }

    SECTION("Fills with their own compositing put the whole mode back")
    {
      (void)Draw(
        [&](gfx::Renderer2D &renderer)
        {
          GraphicsContextRender2D context(renderer, _fonts, {0, 0, Width, Height});
          const CompositeMode mode {CompositeOperator::SourceAtop, BlendMode::Multiply};
          context.SetCompositeMode(mode);

          context.FillRect({4, 4, 20, 10}, Colour::red, CompositeOperator::Copy, BlendMode::Screen);
          CHECK(context.GetCompositeMode() == mode);

          // Rounded, so filled through the rounded rect path rather than as a rect.
          context.FillRoundedRect({{4, 20, 20, 10}, {3, 3}, {3, 3}, {3, 3}, {3, 3}}, Colour::blue,
                                  BlendMode::Screen);
          CHECK(context.GetCompositeMode() == mode);
        });
    }
  }

  TEST_CASE_METHOD(ReplayFixture, "GraphicsContextRender2D: strokes as Render2D does", "[UI][GPU]")
  {
    auto replayed = Replayed(
      [](web::GraphicsContext &context)
      {
        context.SetStrokeColor(Colour::red);
        context.SetStrokeThickness(3);
        context.SetLineCap(LineCap::Round);
        context.SetLineJoin(LineJoin::Bevel);
        // An odd dash array repeats.
        context.SetLineDash({6, 3, 2}, 1);
        context.StrokePath(Star());
        context.StrokeRect({50, 10, 30, 30}, 2);
      });
    auto direct = Draw(
      [](gfx::Renderer2D &renderer)
      {
        renderer.StrokePath(Star().PaintPath(),
                            {.Width = 3,
                             .Cap = LineCap::Round,
                             .Join = LineJoin::Bevel,
                             .MiterLimit = 4,
                             .Dashes = {6, 3, 2, 6, 3, 2},
                             .DashOffset = 1},
                            SRGBA<uint8> {255, 0, 0, 255});
        Path rect;
        rect.AddRect({50, 10, 30, 30});
        renderer.StrokePath(rect,
                            {.Width = 2,
                             .Cap = LineCap::Round,
                             .Join = LineJoin::Bevel,
                             .MiterLimit = 4,
                             .Dashes = {6, 3, 2, 6, 3, 2},
                             .DashOffset = 1},
                            SRGBA<uint8> {255, 0, 0, 255});
      });
    CHECK(Painted(direct));
    CHECK(replayed == direct);
  }

  TEST_CASE_METHOD(ReplayFixture, "GraphicsContextRender2D: transforms, clips and layers", "[UI][GPU]")
  {
    SECTION("Transforms and clips")
    {
      const RoundedRect clip({0, 0, 30, 30}, {8, 8}, {8, 8}, {8, 8}, {8, 8});
      auto replayed = Replayed(
        [&](web::GraphicsContext &context)
        {
          context.Save();
          context.Translate(10, 5);
          context.Rotate(0.2f);
          context.ClipRoundedRect(clip);
          context.ClipOut(RectF {10, 10, 5, 5});
          context.FillRect({0, 0, 40, 40}, Colour::blue);
          context.Restore();
          context.Clip({50, 0, 20, 20});
          context.FillRect({40, 0, 60, 60}, Colour::red);
        });
      auto direct = Draw(
        [&](gfx::Renderer2D &renderer)
        {
          renderer.Save();
          renderer.Translate(10, 5);
          renderer.Rotate(0.2f);
          renderer.ClipRoundedRect(clip);
          renderer.ClipOutRect({10, 10, 5, 5});
          renderer.FillRect({0, 0, 40, 40}, SRGBA<uint8> {0, 0, 255, 255});
          renderer.Restore();
          renderer.ClipRect({50, 0, 20, 20});
          renderer.FillRect({40, 0, 60, 60}, SRGBA<uint8> {255, 0, 0, 255});
        });
      CHECK(replayed == direct);
    }

    SECTION("Clearing a rect and resetting the clip")
    {
      auto replayed = Replayed(
        [](web::GraphicsContext &context)
        {
          context.FillRect({0, 0, 60, 40}, Colour::blue);
          // Clearing ignores the alpha and shadow, and keeps to the transform and clip.
          context.Save();
          context.SetAlpha(0.5f);
          context.SetDropShadow({.Offset = {4, 4}, .BlurRadius = {2, 2}, .Colour = SRGBA<uint8> {255, 0, 0}});
          context.Translate(5, 5);
          context.Clip({0, 0, 20, 30});
          context.ClearRect({10, 10, 40, 10});
          context.Restore();
          // Resetting the clip brings back the context's own, for the rest of the state.
          context.Save();
          context.Clip({0, 0, 10, 10});
          context.ResetClip();
          context.FillRect({60, 0, 20, 20}, Colour::red);
          context.Restore();
        });
      auto direct = Draw(
        [](gfx::Renderer2D &renderer)
        {
          renderer.FillRect({0, 0, 60, 40}, SRGBA<uint8> {0, 0, 255, 255});
          renderer.Save();
          renderer.Translate(5, 5);
          renderer.ClipRect({0, 0, 20, 30});
          renderer.SetCompositeOperator(CompositeOperator::Clear);
          renderer.FillRect({10, 10, 40, 10}, SRGBA<uint8> {0, 0, 0, 255});
          renderer.Restore();
          renderer.FillRect({60, 0, 20, 20}, SRGBA<uint8> {255, 0, 0, 255});
        });
      CHECK(replayed == direct);
      // The cleared rect is transparent.
      CHECK(replayed[static_cast<size_t>(20) * Width + 20][3] == 0u);
      CHECK(replayed[static_cast<size_t>(20) * Width + 40][3] == 255u);
    }

    SECTION("Transparency layers with opacity and blend modes")
    {
      auto replayed = Replayed(
        [](web::GraphicsContext &context)
        {
          context.FillRect({0, 0, 60, 40}, Colour::yellow);
          context.BeginTransparencyLayer(0.5f);
          context.FillRect({10, 10, 30, 30}, Colour::blue);
          context.FillRect({20, 20, 30, 30}, Colour::blue);
          context.EndTransparencyLayer();
          context.BeginTransparencyLayer(CompositeOperator::SourceOver, BlendMode::Multiply);
          context.FillRect({40, 5, 30, 30}, Colour::magenta);
          context.EndTransparencyLayer();
        });
      auto direct = Draw(
        [](gfx::Renderer2D &renderer)
        {
          renderer.FillRect({0, 0, 60, 40}, SRGBA<uint8> {255, 255, 0, 255});
          renderer.BeginLayer(0.5f);
          renderer.FillRect({10, 10, 30, 30}, SRGBA<uint8> {0, 0, 255, 255});
          renderer.FillRect({20, 20, 30, 30}, SRGBA<uint8> {0, 0, 255, 255});
          renderer.EndLayer();
          renderer.BeginLayer(1.f, BlendMode::Multiply);
          renderer.FillRect({40, 5, 30, 30}, SRGBA<uint8> {255, 0, 255, 255});
          renderer.EndLayer();
        });
      CHECK(replayed == direct);
    }

    SECTION("Compositing operators on draws and transparency layers")
    {
      // A rect punched out of the yellow, then a mask: what's beneath kept only where the layer draws.
      auto replayed = Replayed(
        [](web::GraphicsContext &context)
        {
          context.FillRect({0, 0, 60, 40}, Colour::yellow);
          context.SetCompositeOperation(CompositeOperator::DestinationOut);
          context.FillRect({10, 10, 10, 10}, Colour::blue);
          context.SetCompositeOperation(CompositeOperator::DestinationIn);
          context.BeginTransparencyLayer(1.f);
          context.SetCompositeOperation(CompositeOperator::SourceOver);
          context.FillRect({5, 5, 40, 20}, Colour::black);
          context.EndTransparencyLayer();
        });
      auto direct = Draw(
        [](gfx::Renderer2D &renderer)
        {
          renderer.FillRect({0, 0, 60, 40}, SRGBA<uint8> {255, 255, 0, 255});
          renderer.SetCompositeOperator(CompositeOperator::DestinationOut);
          renderer.FillRect({10, 10, 10, 10}, SRGBA<uint8> {0, 0, 255, 255});
          renderer.SetCompositeOperator(CompositeOperator::DestinationIn);
          renderer.BeginLayer(1.f);
          renderer.FillRect({5, 5, 40, 20}, SRGBA<uint8> {0, 0, 0, 255});
          renderer.EndLayer();
        });
      CHECK(replayed == direct);
      // The punched rect is clear, the yellow kept inside the mask, and cleared outside it.
      CHECK(replayed[15 * Width + 15][3] == 0u);
      CHECK(replayed[6 * Width + 6] == Pixel {255, 255, 0, 255});
      CHECK(replayed[30 * Width + 30][3] == 0u);
    }

    SECTION("Clip bounds are in the current coordinates")
    {
      (void)Draw(
        [&](gfx::Renderer2D &renderer)
        {
          GraphicsContextRender2D context(renderer, _fonts, {0, 0, Width, Height});
          context.Clip({10, 10, 40, 30});
          context.Translate(10, 10);
          CHECK(context.ClipBounds() == RectI(0, 0, 40, 30));
        });
    }
  }

  TEST_CASE_METHOD(ReplayFixture, "GraphicsContextRender2D: shadows", "[UI][GPU]")
  {
    SECTION("A drop shadow follows each fill")
    {
      auto replayed = Replayed(
        [](web::GraphicsContext &context)
        {
          context.SetDropShadow(
            {.Offset = {4, 6}, .BlurRadius = {6, 6}, .Colour = SRGBA<uint8> {0, 0, 0, 128}});
          context.FillRect({10, 10, 30, 20}, Colour::white);
        });
      auto direct = Draw(
        [](gfx::Renderer2D &renderer)
        {
          renderer.SetDropShadow(
            {.Offset = {4, 6}, .BlurRadius = {6, 6}, .Colour = SRGBA<uint8> {0, 0, 0, 128}});
          renderer.FillRect({10, 10, 30, 20}, SRGBA<uint8> {255, 255, 255, 255});
        });
      CHECK(replayed == direct);
    }

    SECTION("A rect with a rounded hole and a shadow draws only the shadow")
    {
      const RoundedRect hole({10, 10, 40, 30}, {6, 6}, {6, 6}, {6, 6}, {6, 6});
      auto withShadow = Replayed(
        [&](web::GraphicsContext &context)
        {
          context.ClipRoundedRect(hole);
          context.SetDropShadow({.Offset = {0, 3}, .BlurRadius = {8, 8}, .Colour = SRGBA<uint8> {0, 0, 0}});
          context.FillRectWithRoundedHole({0, 0, 60, 50}, hole, Colour::black);
        });
      // Inside the hole, the shadow is all there is; outside it, the clip leaves nothing.
      CHECK(Painted(withShadow));
      CHECK(withShadow[12 * Width + 30][3] > 0u);
      CHECK(withShadow[5 * Width + 5][3] == 0u);
      // The hole's middle is further from its edges than the blur reaches.
      CHECK(withShadow[25 * Width + 30][3] < withShadow[12 * Width + 30][3]);
    }
  }

  TEST_CASE_METHOD(ReplayFixture, "GraphicsContextRender2D: lines for borders and text", "[UI][GPU]")
  {
    SECTION("A text line is its rects")
    {
      auto replayed = Replayed(
        [](web::GraphicsContext &context)
        {
          context.SetStrokeColor(Colour::red);
          const SegmentF segments[] {{0, 30}};
          context.DrawLinesForText({5, 10}, 2, segments, false, true, web::LineStyle::Solid);
        });
      auto direct = Draw(
        [](gfx::Renderer2D &renderer)
        {
          renderer.FillRect({5, 10, 30, 2}, SRGBA<uint8> {255, 0, 0, 255});
          renderer.FillRect({5, 14, 30, 2}, SRGBA<uint8> {255, 0, 0, 255});
        });
      CHECK(replayed == direct);
    }

    SECTION("A dotted border line has filled corners and dots between them, in the side's rect")
    {
      // The border painter passes the side rect's top-left and bottom-right corners.
      auto replayed = Replayed(
        [](web::GraphicsContext &context)
        {
          context.SetStrokeColor(Colour::black);
          context.SetStrokeThickness(4);
          context.SetLineStyle(web::LineStyle::Dotted);
          context.DrawLine({0, 8}, {80, 12});
        });
      auto painted = [&](uint32 x, uint32 y)
      {
        return replayed[y * Width + x][3] > 127u;
      };
      // The corners and the dots cover the same rows, the side's.
      for (const uint32 x : {1u, 78u})
      {
        CHECK_FALSE(painted(x, 7));
        CHECK(painted(x, 8));
        CHECK(painted(x, 11));
        CHECK_FALSE(painted(x, 12));
      }
      uint32 dotRows = 0;
      for (uint32 y = 6; y < 14; ++y)
      {
        bool any = false;
        for (uint32 x = 8; x < 72; ++x)
        {
          any = any || painted(x, y);
        }
        dotRows += any ? 1u : 0u;
        CHECK(any == (y >= 8 && y < 12));
      }
      CHECK(dotRows == 4u);
      // Gaps and dots alternate along the line.
      uint32 changes = 0;
      for (uint32 x = 1; x < 80; ++x)
      {
        changes += painted(x, 10) != painted(x - 1, 10) ? 1u : 0u;
      }
      CHECK(changes >= 10u);
    }
  }

  TEST_CASE_METHOD(ReplayFixture, "GraphicsContextRender2D: draws glyphs at their advances", "[UI][GPU]")
  {
    auto &database = web::FontDatabase::Singleton();
    (void)database.AddFontFile(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR}
                               / "LiberationSans-Regular.ttf");
    auto faces = database.FacesInFamily(u8"Liberation Sans");
    REQUIRE_FALSE(faces.empty());
    auto font = web::Font::Create(web::FontInstance {.Face = ShareRef(*faces.front()), .Size = 20});

    const text::Glyph glyphs[] {faces.front()->GlyphIndex(U'K'), faces.front()->GlyphIndex(U'r'),
                                faces.front()->GlyphIndex(U'y')};
    const SizeF advances[] {{13.5f, 0}, {7.25f, 0}, {10, 0}};
    auto replayed = Replayed(
      [&](web::GraphicsContext &context)
      {
        context.SetFillColor(Colour::blue);
        context.DrawGlyphs(*font, glyphs, advances, {6, 30});
      });

    const auto *face = _fonts.FaceFor(*font->Instance().Face, font->Instance().FaceOptions());
    REQUIRE(face);
    auto direct = Draw(
      [&](gfx::Renderer2D &renderer)
      {
        const Vec2f positions[] {{0, 0}, {13.5f, 0}, {20.75f, 0}};
        renderer.DrawGlyphs(*face, 20, glyphs, positions, {6, 30}, SRGBA<uint8> {0, 0, 255, 255});
      });
    CHECK(Painted(direct));
    CHECK(replayed == direct);
    CHECK(_fonts.Size() == 1u);
  }

  TEST_CASE_METHOD(ReplayFixture, "GraphicsContextRender2D: focus rings", "[UI][GPU]")
  {
    const Colour colour(SRGBA<uint8> {131, 56, 236, 204});
    auto replayed = Replayed([&](web::GraphicsContext &context)
                             { context.DrawFocusRing(List<RectF> {{10, 10, 30, 20}}, 0, 3, colour); });
    auto direct = Draw(
      [](gfx::Renderer2D &renderer)
      {
        // A ring two units wide outside the rect, its corners rounded by 2, at the colour's alpha.
        web::Path ring;
        ring.AddRoundedRect(RectF {10, 10, 30, 20}, SizeF(2, 2));
        const auto path = ring.PaintPath();
        renderer.BeginLayer(0.8f);
        renderer.ClipOutPath(path, WindRule::NonZero);
        renderer.StrokePath(path, {.Width = 4, .Cap = LineCap::Round, .Join = LineJoin::Round},
                            SRGBA<uint8> {131, 56, 236, 255});
        renderer.EndLayer();
      });
    CHECK(Painted(direct));
    CHECK(replayed == direct);
    // The ring is outside the rect; inside, nothing is drawn.
    CHECK(replayed[9 * Width + 25][3] > 0u);
    CHECK(replayed[20 * Width + 25][3] == 0u);
  }

  TEST_CASE_METHOD(ReplayFixture, "GraphicsContextRender2D: draws image buffers and their patterns",
                   "[UI][GPU]")
  {
    // A 4 by 2 buffer, red on its left half and blue on its right.
    auto record = [](web::GraphicsContext &context, auto &&draw)
    {
      auto buffer = context.CreateImageBuffer({4, 2});
      REQUIRE(buffer);
      buffer->Context().FillRect({0, 0, 2, 2}, Colour(SRGBA<uint8> {255, 0, 0}));
      buffer->Context().FillRect({2, 0, 2, 2}, Colour(SRGBA<uint8> {0, 0, 255}));
      draw(context, *buffer);
    };
    constexpr Pixel red {255, 0, 0, 255};
    constexpr Pixel blue {0, 0, 255, 255};

    SECTION("An image buffer draws as an image of what it recorded")
    {
      auto replayed = Replayed(
        [&](web::GraphicsContext &context)
        {
          record(context,
                 [](web::GraphicsContext &context, web::ImageBuffer &buffer)
                 {
                   context.SetImageInterpolationQuality(InterpolationQuality::DoNotInterpolate);
                   context.DrawImageBuffer(buffer, RectF {0, 0, 8, 4});
                 });
        });
      CHECK(replayed[0] == red);
      CHECK(replayed[3 * Width + 3] == red);
      CHECK(replayed[4] == blue);
      CHECK(replayed[3 * Width + 7] == blue);
      CHECK(replayed[4 * Width][3] == 0u);
    }

    SECTION("A luminance mask buffer draws its luminance as alpha")
    {
      auto replayed = Replayed(
        [&](web::GraphicsContext &context)
        {
          record(context,
                 [](web::GraphicsContext &context, web::ImageBuffer &buffer)
                 {
                   context.SetImageInterpolationQuality(InterpolationQuality::DoNotInterpolate);
                   buffer.ConvertToLuminanceMask();
                   context.DrawImageBuffer(buffer, RectF {0, 0, 4, 2});
                 });
        });
      // Red's and blue's luminance weights, in black.
      CHECK(replayed[0] == Pixel {0, 0, 0, 54});
      CHECK(replayed[3] == Pixel {0, 0, 0, 18});
    }

    SECTION("A pattern repeats a tile of it from the phase, with spacing")
    {
      // The buffer's right half as the tile, two units wide, a unit apart, from x = 1.
      auto replayed = Replayed(
        [&](web::GraphicsContext &context)
        {
          record(context,
                 [](web::GraphicsContext &context, web::ImageBuffer &buffer)
                 {
                   context.SetImageInterpolationQuality(InterpolationQuality::DoNotInterpolate);
                   context.DrawPattern(buffer, {0, 0, 12, 2}, {2, 0, 2, 2}, {}, {-1, 0}, {1, 0});
                 });
        });
      CHECK(replayed[0][3] == 0u);
      CHECK(replayed[1] == blue);
      CHECK(replayed[2] == blue);
      CHECK(replayed[3][3] == 0u);
      CHECK(replayed[4] == blue);
      CHECK(replayed[Width + 5] == blue);
    }
  }

  TEST_CASE_METHOD(ReplayFixture,
                   "GraphicsContextRender2D: draws native images, oriented, and their patterns", "[UI][GPU]")
  {
    constexpr uint32 argbRed = 0xFF'FF'00'00u;
    constexpr uint32 argbBlue = 0xFF'00'00'FFu;
    auto makeImage = [](const SizeI &size, List<uint32> &&pixels, bool premultiplied)
    {
      auto image = web::NativeImage::Create(img::Bitmap::Create(
        size, krys::move(pixels),
        premultiplied ? AlphaPremultiplication::Premultiplied : AlphaPremultiplication::Unpremultiplied));
      REQUIRE(image);
      return image;
    };
    // A 4 by 2 image, red on its left half and blue on its right.
    auto image =
      makeImage({4, 2}, {argbRed, argbRed, argbBlue, argbBlue, argbRed, argbRed, argbBlue, argbBlue}, true);
    constexpr Pixel red {255, 0, 0, 255};
    constexpr Pixel blue {0, 0, 255, 255};

    SECTION("An image draws its pixels")
    {
      auto replayed = Replayed(
        [&](web::GraphicsContext &context)
        {
          context.SetImageInterpolationQuality(InterpolationQuality::DoNotInterpolate);
          context.DrawNativeImage(*image, {0, 0, 8, 4}, {0, 0, 4, 2});
        });
      CHECK(replayed[0] == red);
      CHECK(replayed[3 * Width + 3] == red);
      CHECK(replayed[4] == blue);
      CHECK(replayed[3 * Width + 7] == blue);
      CHECK(replayed[4 * Width][3] == 0u);
    }

    SECTION("An orientation turns the image")
    {
      // Turned clockwise, red is on top and blue below; the destination and source are in the turned image's
      // units.
      auto replayed = Replayed(
        [&](web::GraphicsContext &context)
        {
          context.SetImageInterpolationQuality(InterpolationQuality::DoNotInterpolate);
          context.DrawNativeImage(
            *image, {0, 0, 4, 8}, {0, 0, 2, 4},
            web::ImagePaintingOptions {img::ImageOrientation::Orientation::OriginRightTop});
        });
      CHECK(replayed[0] == red);
      CHECK(replayed[3 * Width + 3] == red);
      CHECK(replayed[4 * Width] == blue);
      CHECK(replayed[7 * Width + 3] == blue);
      CHECK(replayed[4][3] == 0u);
    }

    SECTION("Part of an oriented image is taken from where the orientation shows it")
    {
      // Every pixel has a colour of its own.
      auto colours = makeImage({4, 2},
                               {0xFF'FF'00'00u, 0xFF'00'FF'00u, 0xFF'00'00'FFu, 0xFF'FF'FF'00u,
                                0xFF'FF'00'FFu, 0xFF'00'FF'FFu, 0xFF'FF'FF'FFu, 0xFF'00'00'00u},
                               true);
      auto draw = [&](web::NativeImage &drawn, const RectF &part, img::ImageOrientation orientation)
      {
        return Replayed(
          [&](web::GraphicsContext &context)
          {
            context.SetImageInterpolationQuality(InterpolationQuality::DoNotInterpolate);
            context.DrawNativeImage(drawn, {0, 0, part.Width() * 2, part.Height() * 2}, part,
                                    web::ImagePaintingOptions {orientation});
          });
      };
      for (auto value = 1; value <= 8; ++value)
      {
        CAPTURE(value);
        auto orientation = img::ImageOrientation(img::ImageOrientation::FromEXIFValue(value));
        auto part = orientation.UsesWidthAsHeight() ? RectF {1, 0, 1, 3} : RectF {0, 1, 3, 1};
        auto shown = web::NativeImage::Create(img::OrientedBitmap(*colours->Bitmap(), orientation));
        CHECK((draw(*colours, part, orientation)
               == draw(*shown, part, img::ImageOrientation::Orientation::None)));
      }
    }

    SECTION("Unpremultiplied pixels are premultiplied")
    {
      auto translucent = makeImage({2, 1}, {0x80'FF'FF'FFu, argbRed}, false);
      auto replayed = Replayed(
        [&](web::GraphicsContext &context)
        {
          context.SetImageInterpolationQuality(InterpolationQuality::DoNotInterpolate);
          context.DrawNativeImage(*translucent, {0, 0, 2, 1}, {0, 0, 2, 1});
        });
      CHECK(replayed[0][3] >= 127u);
      CHECK(replayed[0][3] <= 129u);
      CHECK(replayed[1] == red);
    }

    SECTION("A pattern repeats a tile of it from the phase, with spacing")
    {
      // The image's right half as the tile, two units wide, a unit apart, from x = 1.
      auto replayed = Replayed(
        [&](web::GraphicsContext &context)
        {
          context.SetImageInterpolationQuality(InterpolationQuality::DoNotInterpolate);
          context.DrawPattern(*image, {0, 0, 12, 2}, {2, 0, 2, 2}, {}, {-1, 0}, {1, 0});
        });
      CHECK(replayed[0][3] == 0u);
      CHECK(replayed[1] == blue);
      CHECK(replayed[2] == blue);
      CHECK(replayed[3][3] == 0u);
      CHECK(replayed[4] == blue);
      CHECK(replayed[Width + 5] == blue);
    }
  }

  TEST_CASE_METHOD(ReplayFixture, "GraphicsContextRender2D: applies filters to image buffers on the GPU",
                   "[UI][GPU]")
  {
    // An 8 by 8 red square, drawn into the image buffer a filter switcher draws its source into, filtered
    // over a 32 by 32 region.
    // The primitives as an SVG filter, each reading the one before, which is always rendered as a graph.
    auto filtered = [&](List<web::FilterPrimitive> primitives)
    {
      const RectF region {0, 0, 32, 32};
      web::FilterPrimitiveGraph graph {.FilterRegion = region};
      for (auto &primitive : primitives)
      {
        const auto index = static_cast<uint32>(graph.Primitives.size());
        primitive.Inputs = {
          index ? web::FilterPrimitiveInput {web::FilterPrimitiveInput::Kind::Primitive, index - 1}
                : web::FilterPrimitiveInput {}};
        graph.Primitives.push_back(krys::move(primitive));
      }
      graph.Result = static_cast<uint32>(graph.Primitives.size() - 1);
      web::FilterChain filter {.Steps = {krys::move(graph)}, .Geometry = {region, region, {1, 1}}};
      return Replayed(
        [&](web::GraphicsContext &context)
        {
          auto switcher = web::GraphicsContextSwitcher::Create(context, region, filter);
          REQUIRE(switcher);
          switcher->BeginClipAndDrawSourceImage(context, region, region);
          switcher->DrawingContext(context)->FillRect({0, 0, 8, 8}, Colour(SRGBA<uint8> {255, 0, 0}));
          switcher->EndClipAndDrawSourceImage(context);
        });
    };
    constexpr Pixel red {255, 0, 0, 255};
    constexpr Pixel clear {0, 0, 0, 0};

    SECTION("Offset moves the source")
    {
      auto replayed = filtered({{.Value = web::FilterPrimitive::Offset {{4, 2}}}});
      CHECK(replayed[3 * Width + 5] == red);
      CHECK(replayed[9 * Width + 11] == red);
      CHECK(replayed[0] == clear);
    }

    SECTION("Luminance to alpha, which the graphics context can't apply")
    {
      auto replayed = filtered({{.Value = web::FilterPrimitive::ColourMatrix {
                                   web::ColorMatrixType::FECOLORMATRIX_TYPE_LUMINANCETOALPHA}}});
      CHECK(replayed[Width + 1] == Pixel {0, 0, 0, 54});
      CHECK(replayed[9 * Width + 9] == clear);
    }

    SECTION("An uneven blur spreads across only")
    {
      auto replayed =
        filtered({{.Value = web::FilterPrimitive::GaussianBlur {{2, 0}, web::EdgeModeType::None}}});
      CHECK(replayed[4 * Width + 9][3] > 0u);
      CHECK(replayed[4 * Width + 9][3] < 255u);
      CHECK(replayed[9 * Width + 4] == clear);
    }

    SECTION("Diffuse lighting from overhead lights the whole region")
    {
      auto replayed = filtered({{.Value = web::FilterPrimitive::Lighting {
                                   .LightingColour = Colour(SRGBA<uint8> {0, 255, 0}),
                                   .Light = web::DistantLight {0, 90},
                                 }}});
      CHECK(replayed[20 * Width + 20] == Pixel {0, 255, 0, 255});
      CHECK(replayed[40 * Width + 40] == clear);
    }

    SECTION("Effects in linear RGB convert back to sRGB")
    {
      auto replayed = filtered(
        {{.Value = web::FilterPrimitive::Offset {}, .ColourSpace = DestinationColourSpace::LinearSRGB}});
      CHECK(replayed[Width + 1][0] >= 252u);
      CHECK(replayed[Width + 1][3] == 255u);
    }
  }
}
