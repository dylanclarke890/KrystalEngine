#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Booey/Compositing/GraphicsLayerTextureMapper.hpp"
#include "Krystal.Booey/Compositing/TextureMapper.hpp"
#include "Krystal.Booey/EngineTexture.hpp"
#include "Krystal.Core/Types/SharedBuffer.hpp"
#include "Krystal.Gfx.Tests/Golden.hpp"
#include "Krystal.Gfx.Tests/TestDevice.hpp"
#include "Krystal.Gfx/Render2D/Renderer2D.hpp"
#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Text/FontFaceCache.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Images/BitmapImage.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerAnimation.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerContentsDisplayDelegate.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerKeyframeValueList.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"
#include <string>

namespace krys::boo::tests
{
  using namespace gfx::tests;

  namespace
  {
    /// @brief Paints each layer's contents by its name: a fill of its colour, and a rect inside it.
    class TestClient final : public web::GraphicsLayerClient
    {
    public:
      struct Contents
      {
        Colour Fill;
        RectF Inner;
        Colour InnerFill;
      };

      HashMap<utf8_string, Contents> ContentsByName;
      /// @brief The static `translate` of every layer, which animations of the other transform properties
      /// keep.
      TransformationMatrix Translate;
      /// @brief Fills alternate bands of this height in two colours, for tall layers.
      float StripeHeight {0};
      uint32 PaintCount {0};
      float DeviceScale {1};

      KRYS_NODISCARD float DeviceScaleFactor() const noexcept override
      {
        return DeviceScale;
      }

      void PaintContents(const web::GraphicsLayer &layer, web::GraphicsContext &context, const RectF &clip,
                         EnumSet<web::GraphicsLayerPaintBehavior>) noexcept override
      {
        ++PaintCount;
        if (StripeHeight > 0)
        {
          auto first = static_cast<int32>(clip.Y() / StripeHeight);
          auto last = static_cast<int32>(clip.MaxY() / StripeHeight);
          for (int32 band = first; band <= last; ++band)
          {
            context.FillRect({0, static_cast<float>(band) * StripeHeight, layer.Size().Width(), StripeHeight},
                             band % 2 ? Colour {SRGBA<uint8> {239, 71, 111}}
                                      : Colour {SRGBA<uint8> {17, 138, 178}});
          }
          return;
        }

        auto it = ContentsByName.find(layer.Name());
        if (it == ContentsByName.end())
        {
          return;
        }
        context.FillRect({PointF(), layer.Size()}, it->second.Fill);
        if (!it->second.Inner.IsEmpty())
        {
          context.FillRect(it->second.Inner, it->second.InnerFill);
        }
      }

      KRYS_NODISCARD TransformationMatrix
        TransformMatrixForProperty(web::AnimatedProperty property) const noexcept override
      {
        return property == web::AnimatedProperty::Translate ? Translate : TransformationMatrix {};
      }
    };

    KRYS_NODISCARD Colour Rgb(uint32 rgb) noexcept
    {
      return SRGBA<uint8> {static_cast<uint8>(rgb >> 16), static_cast<uint8>(rgb >> 8),
                           static_cast<uint8>(rgb)};
    }

    /// @brief A device, renderers and compositor, compositing a layer tree into a target.
    class CompositingFixture
    {
    public:
      UniquePtr<gfx::Device> Device;
      UniquePtr<gfx::Renderer2D> Renderer;
      text::FontFaceCache Fonts;
      UniquePtr<TextureMapper> Compositor;
      GraphicsLayerFactoryTextureMapper Factory;
      TestClient Client;
      uint32 Width;
      uint32 Height;

      CompositingFixture(uint32 width, uint32 height)
          : Device(CreateTestDevice(gfx::DeviceDesc {}.TransientMemoryPerFrame)), Width(width), Height(height)
      {
        auto renderer = gfx::Renderer2D::Create(*Device);
        REQUIRE(renderer.has_value());
        Renderer = krys::move(*renderer);
        auto compositor = TextureMapper::Create(*Device, Fonts);
        REQUIRE(compositor.has_value());
        Compositor = krys::move(*compositor);
      }

      KRYS_NODISCARD Ref<GraphicsLayerTextureMapper> CreateLayer(utf8_stringview name, const PointF &position,
                                                                 const SizeF &size) noexcept
      {
        Ref<web::GraphicsLayer> layer = web::GraphicsLayer::Create(&Factory, Client);
        layer->SetName(utf8_string(name));
        layer->SetAnchorPoint({0.5f, 0.5f, 0});
        layer->SetPosition(position);
        layer->SetSize(size);
        return Downcast<GraphicsLayerTextureMapper>(krys::move(layer));
      }

      /// @brief Flushes the tree, paints what's dirty of its layers and composites it.
      KRYS_NODISCARD GoldenImage Composite(GraphicsLayerTextureMapper &root)
      {
        auto target = Device->CreateTexture(
          {.Format = gfx::TextureFormat::RGBA8Unorm,
           .Width = Width,
           .Height = Height,
           .Usage = EnumSet<gfx::TextureUsage> {gfx::TextureUsage::RenderTarget, gfx::TextureUsage::Sampled},
           .DebugName = u8"Compositing"});
        REQUIRE(target.has_value());

        const RectI viewRect(0, 0, static_cast<int32>(Width), static_cast<int32>(Height));
        root.FlushCompositingState(RectF(viewRect));

        Device->BeginFrame();
        auto &commands = Device->GetCommandBuffer();
        Renderer->Begin(commands, {.Texture = *target,
                                   .Width = Width,
                                   .Height = Height,
                                   .Format = gfx::TextureFormat::RGBA8Unorm,
                                   .ClearColour = Array<float, 4> {0.f, 0.f, 0.f, 0.f}});
        Compositor->BeginPainting(*Renderer, viewRect);
        root.UpdateBackingStoreIncludingSubLayers(*Compositor);
        root.Layer().Paint(*Compositor);
        Compositor->EndPainting();
        Renderer->End();
        Device->Submit(commands);
        Device->EndFrame();

        GoldenImage image {.Width = Width, .Height = Height, .Pixels = {}};
        image.Pixels.resize(static_cast<size_t>(Width) * Height);
        Device->ReadTexture(
          *target, gfx::TextureRegion::Whole2D(Width, Height),
          Span<byte>(reinterpret_cast<byte *>(image.Pixels.data()), image.Pixels.size() * 4u));
        Device->Destroy(*target);
        return image;
      }
    };

    KRYS_NODISCARD Array<uint8, 4> PixelAt(const GoldenImage &image, uint32 x, uint32 y) noexcept
    {
      return image.Pixels[static_cast<size_t>(y) * image.Width + x];
    }

    /// @brief A long linear animation, so it's still running when the tree is composited.
    KRYS_NODISCARD web::GraphicsLayerAnimation LongAnimation() noexcept
    {
      return {.IterationDuration = 100};
    }

    /// @brief Filter keyframes that hold @p filter throughout.
    KRYS_NODISCARD web::GraphicsLayerKeyframeValueList HeldFilter(web::AnimatedProperty property,
                                                                  FilterFunction filter) noexcept
    {
      List<FilterFunction> filters {krys::move(filter)};
      web::GraphicsLayerKeyframeValueList keyframes(property);
      keyframes.Insert({0, filters});
      keyframes.Insert({1, filters});
      return keyframes;
    }
  }

  TEST_CASE("Compositing: a layer tree matches the page it stands for", "[UI][GPU][Golden][Compositing]")
  {
    CompositingFixture fixture(360u, 240u);
    auto &client = fixture.Client;

    auto root = fixture.CreateLayer(u8"root", {}, {360, 240});
    root->SetBackgroundColor(Rgb(0xFFFFFF));
    root->SetMasksToBounds(true);

    auto drawn = fixture.CreateLayer(u8"drawn", {16, 16}, {100, 80});
    drawn->SetDrawsContent(true);
    client.ContentsByName[u8"drawn"] = {Rgb(0x118AB2), {10, 10, 40, 30}, Rgb(0xFFD166)};

    auto group = fixture.CreateLayer(u8"group", {140, 20}, {80, 80});
    group->SetOpacity(0.5f);
    auto under = fixture.CreateLayer(u8"under", {0, 0}, {50, 50});
    under->SetBackgroundColor(Rgb(0x073B4C));
    auto over = fixture.CreateLayer(u8"over", {20, 20}, {60, 60});
    over->SetBackgroundColor(Rgb(0xEF476F));
    group->AddChild(under);
    group->AddChild(over);

    auto turned = fixture.CreateLayer(u8"turned", {250, 30}, {80, 60});
    turned->SetDrawsContent(true);
    TransformationMatrix rotation;
    rotation.Rotate(15);
    turned->SetTransform(rotation);
    client.ContentsByName[u8"turned"] = {Rgb(0x06D6A0), {10, 10, 20, 20}, Rgb(0x073B4C)};

    auto blurred = fixture.CreateLayer(u8"blurred", {30, 140}, {100, 70});
    blurred->SetDrawsContent(true);
    CHECK(blurred->SetFilters({FilterFunction::Blur(3)}));
    client.ContentsByName[u8"blurred"] = {Rgb(0xEF476F), {30, 20, 40, 30}, Rgb(0xFFD166)};

    auto clipping = fixture.CreateLayer(u8"clipping", {170, 140}, {80, 70});
    clipping->SetMasksToBounds(true);
    clipping->SetBackgroundColor(Rgb(0xE9ECF2));
    auto clipped = fixture.CreateLayer(u8"clipped", {40, 30}, {80, 60});
    clipped->SetDrawsContent(true);
    client.ContentsByName[u8"clipped"] = {Rgb(0x118AB2), {}, {}};
    clipping->AddChild(clipped);

    auto solid = fixture.CreateLayer(u8"solid", {280, 150}, {60, 50});
    solid->SetContentsToSolidColor(Rgb(0x8338EC));
    solid->SetContentsRect({0, 0, 60, 50});
    solid->SetContentsClippingRect(RoundedRect(RectF {0, 0, 60, 50}));

    for (auto *layer : {drawn.get(), group.get(), turned.get(), blurred.get(), clipping.get(), solid.get()})
    {
      root->AddChild(ShareRef(*layer));
    }

    const auto actual = fixture.Composite(*root);
    const auto output = GoldenOutputDirectory();
    CHECK(SavePng(output / "compositing.actual.png", actual));

    const auto ownPath = GoldenDirectory() / "compositing.png";
    const auto own = LoadPng(ownPath);
    if (UpdatingGoldens() || !own)
    {
      WARN("Writing the compositing golden; review it before committing.");
      CHECK(SavePng(ownPath, actual));
    }
    else
    {
      const auto comparison = CompareImages(actual, *own, 2u);
      INFO("against its golden: largest difference " << comparison.LargestDifference << ", "
                                                     << comparison.PixelsOver << " pixels over 2");
      CHECK(comparison.PixelsOver == 0u);
    }

    const auto chrome = LoadPng(GoldenDirectory() / "compositing.chrome.png");
    if (!chrome)
    {
      WARN("No Chrome golden; run tools/golden/capture_chrome.py compositing --golden "
           "tests/Krystal.Booey.Tests/golden.");
      return;
    }
    const auto comparison = CompareImages(actual, *chrome, 24u);
    SavePng(output / "compositing.chrome-diff.png", DifferenceImage(actual, *chrome));
    WARN("against Chrome: largest difference " << comparison.LargestDifference << ", mean "
                                               << comparison.MeanDifference << ", " << comparison.PixelsOver
                                               << " of " << comparison.PixelCount << " pixels over 24");
    CHECK(comparison.PixelsOver <= comparison.PixelCount / 200u);
    CHECK(comparison.MeanDifference < 1.5);
  }

  TEST_CASE("Compositing: tiles cover what's visible of a layer", "[UI][GPU][Compositing]")
  {
    CompositingFixture fixture(360u, 240u);
    fixture.Client.StripeHeight = 100;

    auto root = fixture.CreateLayer(u8"root", {}, {360, 240});
    root->SetMasksToBounds(true);
    auto tall = fixture.CreateLayer(u8"tall", {0, -1'500}, {360, 6'000});
    tall->SetDrawsContent(true);
    root->AddChild(tall);

    auto checkStripes = [&](const GoldenImage &image, float offset)
    {
      for (uint32 y = 5; y < 240; y += 50)
      {
        auto band = static_cast<int32>((static_cast<float>(y) + offset) / 100);
        auto expected = band % 2 ? Array<uint8, 4> {239, 71, 111, 255} : Array<uint8, 4> {17, 138, 178, 255};
        INFO("y " << y);
        CHECK(PixelAt(image, 180, y) == expected);
      }
    };

    auto image = fixture.Composite(*root);
    checkStripes(image, 1'500);

    // What's visible of the layer, in its coordinates, and the tiles near it: none far from it.
    CHECK(tall->VisibleRect() == RectI(0, 1'500, 360, 240));
    auto *backingStore = tall->BackingStore();
    REQUIRE(backingStore);
    REQUIRE_FALSE(backingStore->Tiles().empty());
    float covered = 0;
    for (const auto &tile : backingStore->Tiles())
    {
      CHECK(tile.Rect().MaxY() > 1'500 - 240 - 240);
      CHECK(tile.Rect().Y() < 1'740 + 240 + 240);
      covered += tile.Rect().Height() * tile.Rect().Width();
    }
    CHECK(covered < 360.f * 6000.f / 4);

    // Moving the layer moves what's visible: tiles follow it.
    tall->SetPosition({0, -4'000});
    image = fixture.Composite(*root);
    checkStripes(image, 4'000);
    CHECK(tall->VisibleRect() == RectI(0, 4'000, 360, 240));
    for (const auto &tile : backingStore->Tiles())
    {
      CHECK(tile.Rect().MaxY() > 4'000 - 240 - 240);
    }
  }

  TEST_CASE("Compositing: only what's dirty is painted again", "[UI][GPU][Compositing]")
  {
    CompositingFixture fixture(200u, 100u);
    auto &client = fixture.Client;

    auto root = fixture.CreateLayer(u8"root", {}, {200, 100});
    auto drawn = fixture.CreateLayer(u8"drawn", {0, 0}, {200, 100});
    drawn->SetDrawsContent(true);
    client.ContentsByName[u8"drawn"] = {Rgb(0x118AB2), {}, {}};
    root->AddChild(drawn);

    auto image = fixture.Composite(*root);
    CHECK(PixelAt(image, 50, 50) == Array<uint8, 4> {17, 138, 178, 255});
    CHECK(PixelAt(image, 150, 50) == Array<uint8, 4> {17, 138, 178, 255});

    // Nothing changed: nothing is painted.
    auto paints = client.PaintCount;
    image = fixture.Composite(*root);
    CHECK(client.PaintCount == paints);

    // The contents change everywhere, but only the right half is dirty: the left keeps what was painted.
    client.ContentsByName[u8"drawn"] = {Rgb(0xEF476F), {}, {}};
    drawn->SetNeedsDisplayInRect({100, 0, 100, 100});
    image = fixture.Composite(*root);
    CHECK(PixelAt(image, 50, 50) == Array<uint8, 4> {17, 138, 178, 255});
    CHECK(PixelAt(image, 150, 50) == Array<uint8, 4> {239, 71, 111, 255});
  }

  TEST_CASE("Compositing: debug borders and repaint counters", "[UI][GPU][Compositing]")
  {
    CompositingFixture fixture(200u, 100u);
    auto root = fixture.CreateLayer(u8"root", {}, {200, 100});
    auto drawn = fixture.CreateLayer(u8"drawn", {0, 0}, {200, 100});
    drawn->SetDrawsContent(true);
    fixture.Client.ContentsByName[u8"drawn"] = {Rgb(0x118AB2), {}, {}};
    root->AddChild(drawn);
    constexpr Array<uint8, 4> Content {17, 138, 178, 255};
    constexpr Array<uint8, 4> White {255, 255, 255, 255};

    auto image = fixture.Composite(*root);
    CHECK(PixelAt(image, 6, 5) == Content);

    // The count is drawn in the top-left corner, as white seven-segment digits on a box of the border's
    // colour: a 1 lights the right-hand segments.
    drawn->SetShowDebugBorder(true);
    drawn->SetShowRepaintCounter(true);
    drawn->SetNeedsDisplay();
    image = fixture.Composite(*root);
    CHECK(PixelAt(image, 6, 5) == White);
    CHECK(PixelAt(image, 3, 2) != White);
    CHECK(PixelAt(image, 3, 5) != Content);
    CHECK(PixelAt(image, 3, 5) != White);
    CHECK(PixelAt(image, 100, 50) == Content);

    // Painting again counts 2, which lights the top segment too.
    drawn->SetNeedsDisplay();
    image = fixture.Composite(*root);
    CHECK(PixelAt(image, 3, 2) == White);
  }

  TEST_CASE("Compositing: filter and individual transform animations run on layers", "[UI][GPU][Compositing]")
  {
    CompositingFixture fixture(200u, 100u);
    fixture.Client.ContentsByName[u8"box"] = {Rgb(0xEF476F), {}, {}};

    auto root = fixture.CreateLayer(u8"root", {}, {200, 100});
    auto box = fixture.CreateLayer(u8"box", {}, {100, 100});
    box->SetDrawsContent(true);
    root->AddChild(box);

    SECTION("a scale animation keeps the static translate")
    {
      fixture.Client.Translate.Translate(100, 0);
      web::GraphicsLayerKeyframeValueList keyframes(web::AnimatedProperty::Scale);
      for (double keyTime : {0.0, 1.0})
      {
        keyframes.Insert({keyTime, web::TransformOperations(web::TransformOperation(
                                     {web::ScaleOperation {1, 1}, web::TransformOperationType::Scale}))});
      }
      REQUIRE(box->AddAnimation(keyframes, LongAnimation(), u8"scale", 0));

      auto image = fixture.Composite(*root);
      CHECK(PixelAt(image, 50, 50)[3] == 0);
      CHECK(PixelAt(image, 150, 50) == Array<uint8, 4> {239, 71, 111, 255});
    }

    SECTION("a filter animation filters the layer")
    {
      REQUIRE(
        box->AddAnimation(HeldFilter(web::AnimatedProperty::Filter,
                                     FilterFunction::ColourFunction(FilterFunction::Kind::Grayscale, 1)),
                          LongAnimation(), u8"grey", 0));

      auto pixel = PixelAt(fixture.Composite(*root), 50, 50);
      CHECK(pixel[0] == pixel[1]);
      CHECK(pixel[1] == pixel[2]);
      CHECK(pixel[3] == 255);
    }

    SECTION("a backdrop filter animation needs a backdrop, and doesn't filter the layer")
    {
      auto keyframes = HeldFilter(web::AnimatedProperty::WebkitBackdropFilter,
                                  FilterFunction::ColourFunction(FilterFunction::Kind::Grayscale, 1));
      CHECK_FALSE(box->AddAnimation(keyframes, LongAnimation(), u8"backdrop", 0));

      box->SetBackdropFilters({FilterFunction::ColourFunction(FilterFunction::Kind::Grayscale, 0)});
      box->SetBackdropFiltersRect(RoundedRect(RectF {0, 0, 100, 100}));
      REQUIRE(box->AddAnimation(keyframes, LongAnimation(), u8"backdrop", 0));
      CHECK(PixelAt(fixture.Composite(*root), 50, 50) == Array<uint8, 4> {239, 71, 111, 255});
    }
  }

  TEST_CASE("Compositing: contents follow the layer's scaling filters", "[UI][GPU][Compositing]")
  {
    CompositingFixture fixture(200u, 100u);
    // Two texels, red then blue, stretched over the layer.
    auto texture = fixture.Device->CreateTexture({.Format = gfx::TextureFormat::BGRA8Unorm,
                                                  .Width = 2u,
                                                  .Height = 1u,
                                                  .Usage = gfx::TextureUsage::Sampled,
                                                  .DebugName = u8"Compositing.Texels"});
    REQUIRE(texture.has_value());
    // ARGB in a 32-bit value is BGRA in memory.
    const Array<uint32, 2> texels {0xFF'FF'00'00u, 0xFF'00'00'FFu};
    fixture.Device->WriteTexture(*texture, gfx::TextureRegion::Whole2D(2u, 1u),
                                 {reinterpret_cast<const byte *>(texels.data()), sizeof(texels)});
    auto engineTexture = EngineTexture::Create(*texture, {2, 1});

    auto root = fixture.CreateLayer(u8"root", {}, {200, 100});
    root->SetContentsDisplayDelegate(engineTexture->LayerContentsDisplayDelegate(),
                                     web::GraphicsLayerContentsLayerPurpose::Canvas);
    root->SetContentsRect({0, 0, 200, 100});
    root->SetContentsClippingRect(RoundedRect(RectF {0, 0, 200, 100}));

    SECTION("linear blends the texels")
    {
      auto pixel = PixelAt(fixture.Composite(*root), 90, 50);
      CHECK(pixel[0] < 250);
      CHECK(pixel[2] > 5);
    }

    SECTION("nearest keeps them sharp")
    {
      root->SetContentsMinificationFilter(web::GraphicsLayerScalingFilter::Nearest);
      root->SetContentsMagnificationFilter(web::GraphicsLayerScalingFilter::Nearest);
      auto image = fixture.Composite(*root);
      CHECK(PixelAt(image, 90, 50) == Array<uint8, 4> {255, 0, 0, 255});
      CHECK(PixelAt(image, 110, 50) == Array<uint8, 4> {0, 0, 255, 255});
    }
    fixture.Device->Destroy(*texture);
  }

  TEST_CASE("Compositing: an image fills its layer's contents rect at any device scale",
            "[UI][GPU][Compositing]")
  {
    // An opaque blue PNG, 8 by 8.
    constexpr uint8 png[] = {137, 80,  78,  71, 13, 10, 26, 10, 0,  0,  0,   13,  73,  72,  68,
                             82,  0,   0,   0,  8,  0,  0,  0,  8,  8,  6,   0,   0,   0,   196,
                             15,  190, 139, 0,  0,  0,  17, 73, 68, 65, 84,  120, 156, 99,  96,
                             96,  248, 255, 31, 63, 30, 17, 10, 0,  67, 87,  127, 129, 155, 91,
                             117, 59,  0,   0,  0,  0,  73, 69, 78, 68, 174, 66,  96,  130};
    const auto scale = GENERATE(1.f, 2.f);
    INFO("device scale " << scale);

    CompositingFixture fixture(100u, 100u);
    fixture.Client.DeviceScale = scale;
    auto image = web::BitmapImage::Create();
    REQUIRE(image->SetData(SharedBuffer::Create(Span<const uint8>(png)), true)
            == img::EncodedDataStatus::Complete);

    auto root = fixture.CreateLayer(u8"root", {}, {100, 100});
    root->SetContentsRect({0, 0, 80, 80});
    root->SetContentsClippingRect(RoundedRect(RectF {0, 0, 80, 80}));
    root->SetContentsToImage(image.operator->());

    auto composited = fixture.Composite(*root);
    CHECK(PixelAt(composited, 4, 4) == Array<uint8, 4> {0, 0, 255, 255});
    CHECK(PixelAt(composited, 76, 76) == Array<uint8, 4> {0, 0, 255, 255});
    CHECK(PixelAt(composited, 90, 90)[3] == 0);
  }

  TEST_CASE("Compositing: a layer tree as text", "[UI][Compositing]")
  {
    TestClient client;
    GraphicsLayerFactoryTextureMapper factory;
    auto root = web::GraphicsLayer::Create(&factory, client);
    root->SetSize({100, 100});
    auto child = web::GraphicsLayer::Create(&factory, client);
    child->SetPosition({10, 20});
    child->SetSize({30, 40});
    child->SetDrawsContent(true);
    root->AddChild(Ref<web::GraphicsLayer> {child});
    CHECK(root->LayerTreeAsText() == u8R"((GraphicsLayer
  (anchor 0.50 0.50)
  (bounds 100.00 100.00)
  (children 1
    (GraphicsLayer
      (position 10.00 20.00)
      (anchor 0.50 0.50)
      (bounds 30.00 40.00)
      (drawsContent 1)
    )
  )
)
)");
  }
}
