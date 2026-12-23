#include "Krystal.Web/Graphics/Images/BitmapImage.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Image.Tests/AnimatedImages.hpp"
#include "Krystal.Image.Tests/EXIFImages.hpp"
#include "Krystal.Image.Tests/TestImages.hpp"
#include "Krystal.Image/Bitmap.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListItems.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Graphics/Images/ImageObserver.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"

namespace krys::web::tests
{
  namespace
  {
    /// @brief Counts what an image tells its observer.
    class CountingObserver final : public ImageObserver
    {
    public:
      int Draws {0};
      int FramesAvailable {0};
      int64 DecodedSize {0};
      List<img::EncodedDataStatus> Statuses;

      KRYS_NODISCARD net::Url SourceUrl() const noexcept override
      {
        return {};
      }

      KRYS_NODISCARD utf8_string MimeType() const noexcept override
      {
        return u8"image/png";
      }

      KRYS_NODISCARD int64 ExpectedContentLength() const noexcept override
      {
        return 0;
      }

      void EncodedDataStatusChanged(const Image &, img::EncodedDataStatus status) noexcept override
      {
        Statuses.push_back(status);
      }

      void DecodedSizeChanged(const Image &, int64 delta) noexcept override
      {
        DecodedSize += delta;
      }

      void DidDraw(const Image &) noexcept override
      {
        ++Draws;
      }

      void ImageFrameAvailable(const Image &, ImageAnimatingState state, const RectI *,
                               img::DecodingStatus) noexcept override
      {
        if (state == ImageAnimatingState::Yes)
        {
          ++FramesAvailable;
        }
      }

      void ChangedInRect(const Image &, const RectI *) noexcept override
      {
      }

      void ImageContentChanged(const Image &) noexcept override
      {
      }

      void ScheduleRenderingUpdate(const Image &) noexcept override
      {
      }
    };

    KRYS_NODISCARD Ref<BitmapImage> ImageFrom(Span<const uint8> bytes,
                                              ImageObserver *observer = nullptr) noexcept
    {
      auto image = BitmapImage::Create(observer);
      (void)image->SetData(SharedBuffer::Create(bytes), true);
      return image;
    }

    KRYS_NODISCARD Ref<const DisplayList> Record(Image &image, const RectF &destination) noexcept
    {
      DisplayListRecorder recorder(SizeF {100, 100});
      (void)recorder.DrawImage(image, destination);
      return recorder.TakeDisplayList();
    }

    /// @brief Where drawing @p source of @p image, with @p orientation, takes its pixels from.
    KRYS_NODISCARD RectF DrawnPixels(Image &image, const RectF &source,
                                     img::ImageOrientation orientation) noexcept
    {
      DisplayListRecorder recorder(SizeF {100, 100});
      (void)recorder.DrawImage(image, {0, 0, 10, 10}, source, ImagePaintingOptions {orientation});
      auto displayList = recorder.TakeDisplayList();
      REQUIRE(displayList->Items().size() == 1u);
      return std::get<display_list::DrawNativeImage>(displayList->Items()[0]).Source();
    }

    KRYS_NODISCARD uint32 PixelAt(const NativeImage &image, int32 x, int32 y) noexcept
    {
      return image.Bitmap()->PixelAt(x, y);
    }
  }

  TEST_CASE("BitmapImage: metadata comes from the decoded data", "[Graphics][BitmapImage]")
  {
    auto image = BitmapImage::Create();
    CHECK(image->IsNull());
    CHECK(image->SetData(SharedBuffer::Create(img::tests::images::PNG), true)
          == img::EncodedDataStatus::Complete);

    CHECK(Is<BitmapImage>(static_cast<Image &>(*image)));
    CHECK(image->Size() == SizeF(3, 2));
    CHECK(image->FrameCount() == 1u);
    CHECK_FALSE(image->IsAnimated());
    CHECK(image->FilenameExtension() == u8"png");
    CHECK_FALSE(image->CurrentFrameKnownToBeOpaque());
    CHECK(image->Orientation() == img::ImageOrientation::Orientation::None);

    auto nativeImage = image->GetNativeImage();
    REQUIRE(nativeImage);
    CHECK(nativeImage->Size() == SizeI(3, 2));
    CHECK(PixelAt(*nativeImage, 2, 0) == 0xFF'00'00'FFu);
    // The frame is complete once it's decoded.
    CHECK(image->CurrentFrameIsComplete());
    // The decoded frame is cached.
    CHECK(image->GetNativeImage() == nativeImage);
  }

  TEST_CASE("BitmapImage: an empty image and data that isn't an image", "[Graphics][BitmapImage]")
  {
    CHECK(Image::NullImage().IsNull());
    CHECK(Image::NullImage().IsBitmapImage());

    const uint8 text[] = "definitely not an image";
    auto image = BitmapImage::Create();
    CHECK(image->SetData(SharedBuffer::Create(Span<const uint8> {text}), true)
          == img::EncodedDataStatus::Unknown);
    CHECK(image->IsNull());
    CHECK_FALSE(image->GetNativeImage());
    CHECK(Record(*image, {0, 0, 10, 10})->Items().empty());
  }

  TEST_CASE("BitmapImage: the EXIF orientation sizes and transforms the image", "[Graphics][BitmapImage]")
  {
    auto image = ImageFrom(img::tests::images::RotatedJPEG);
    CHECK(image->Orientation() == img::ImageOrientation::Orientation::OriginRightTop);
    CHECK(image->Size() == SizeF(8, 16));
    CHECK(image->Size(img::ImageOrientation::Orientation::None) == SizeF(16, 8));

    SECTION("Drawing passes the orientation on")
    {
      auto displayList = Record(*image, {0, 0, 8, 16});
      REQUIRE(displayList->Items().size() == 1u);
      const auto &item = std::get<display_list::DrawNativeImage>(displayList->Items()[0]);
      CHECK(item.Options().Orientation() == img::ImageOrientation::Orientation::OriginRightTop);
      CHECK(item.DestinationRect() == RectF(0, 0, 8, 16));
      CHECK(item.Source() == RectF(0, 0, 8, 16));
      CHECK(item.GetNativeImage().Size() == SizeI(16, 8));
    }

    SECTION("The pre-transformed image is rotated")
    {
      // Red on the left and blue on the right, turned clockwise: red on top and blue below.
      auto oriented = static_cast<Image &>(*image).CurrentPreTransformedNativeImage();
      REQUIRE(oriented);
      CHECK(oriented->Size() == SizeI(8, 16));
      auto red = PixelAt(*oriented, 4, 2);
      auto blue = PixelAt(*oriented, 4, 13);
      CHECK(((red >> 16) & 0xFFu) > 0xE0u);
      CHECK((red & 0xFFu) < 0x20u);
      CHECK((blue & 0xFFu) > 0xE0u);
      CHECK(((blue >> 16) & 0xFFu) < 0x20u);
    }
  }

  TEST_CASE("BitmapImage: the density-corrected size sizes and scales the image", "[Graphics][BitmapImage]")
  {
    auto image = ImageFrom(img::tests::images::DensityJPEG);
    CHECK(image->HasDensityCorrectedSize());
    CHECK(image->Size() == SizeF(8, 4));
    CHECK(image->SourceSize() == SizeF(16, 8));

    SECTION("Drawing maps the source rectangle to the decoded pixels")
    {
      auto displayList = Record(*image, {0, 0, 8, 4});
      REQUIRE(displayList->Items().size() == 1u);
      const auto &item = std::get<display_list::DrawNativeImage>(displayList->Items()[0]);
      CHECK(item.DestinationRect() == RectF(0, 0, 8, 4));
      CHECK(item.Source() == RectF(0, 0, 16, 8));
    }

    SECTION("Drawing part of a turned image goes by its density along the sides it's shown with")
    {
      auto turned = ImageFrom(img::tests::images::TurnedDensityJPEG);
      CHECK(turned->Size() == SizeF(2, 8));
      CHECK(turned->SourceSize() == SizeF(8, 16));
      CHECK(DrawnPixels(*turned, {1, 2, 1, 4}, img::ImageOrientation::Orientation::FromImage)
            == RectF(4, 4, 4, 8));
      CHECK(DrawnPixels(*turned, {2, 1, 4, 1}, img::ImageOrientation::Orientation::None)
            == RectF(4, 4, 8, 4));
    }

    SECTION("A pattern tiles the full-resolution pixels, scaled to it")
    {
      DisplayListRecorder recorder(SizeF {100, 100});
      static_cast<Image &>(*image).DrawPattern(recorder, {0, 0, 32, 8}, {0, 0, 8, 4}, AffineTransform(), {},
                                               {}, {});
      auto displayList = recorder.TakeDisplayList();
      REQUIRE(displayList->Items().size() == 1u);
      const auto &item = std::get<display_list::DrawPatternNativeImage>(displayList->Items()[0]);
      CHECK(item.GetNativeImage().Size() == SizeI(16, 8));
      CHECK(item.TileRect() == RectF(0, 0, 16, 8));
      CHECK(item.PatternTransform() == AffineTransform().Scale(0.5, 0.5));
    }

    SECTION("The pre-transformed image is scaled to it")
    {
      // Red on the left and blue on the right, each averaged down.
      auto scaled = static_cast<Image &>(*image).CurrentPreTransformedNativeImage();
      REQUIRE(scaled);
      CHECK(scaled->Size() == SizeI(8, 4));
      auto red = PixelAt(*scaled, 1, 1);
      auto blue = PixelAt(*scaled, 6, 1);
      CHECK(((red >> 16) & 0xFFu) > 0xE0u);
      CHECK((red & 0xFFu) < 0x20u);
      CHECK((blue & 0xFFu) > 0xE0u);
      CHECK(((blue >> 16) & 0xFFu) < 0x20u);
    }
  }

  TEST_CASE("BitmapImage: drawing records native image draws", "[Graphics][BitmapImage]")
  {
    auto image = ImageFrom(img::tests::images::PNG);

    SECTION("An image")
    {
      auto displayList = Record(*image, {10, 10, 30, 20});
      REQUIRE(displayList->Items().size() == 1u);
      const auto &item = std::get<display_list::DrawNativeImage>(displayList->Items()[0]);
      CHECK(item.DestinationRect() == RectF(10, 10, 30, 20));
      CHECK(item.Source() == RectF(0, 0, 3, 2));
      CHECK(&item.GetNativeImage() == image->GetNativeImage().get());
    }

    SECTION("A tiled image")
    {
      DisplayListRecorder recorder(SizeF {100, 100});
      (void)recorder.DrawTiledImage(*image, {0, 0, 30, 20}, {}, {3, 2}, {});
      auto displayList = recorder.TakeDisplayList();
      REQUIRE(displayList->Items().size() == 1u);
      const auto &item = std::get<display_list::DrawPatternNativeImage>(displayList->Items()[0]);
      CHECK(item.DestRect() == RectF(0, 0, 30, 20));
      CHECK(item.TileRect() == RectF(0, 0, 3, 2));
    }

    SECTION("A single pixel draws as its colour")
    {
      auto solid = ImageFrom(img::tests::images::SolidPNG);
      auto displayList = Record(*solid, {0, 0, 10, 10});
      bool filled = false;
      for (const auto &item : displayList->Items())
      {
        filled |= std::holds_alternative<display_list::FillRectWithColor>(item);
        CHECK_FALSE(std::holds_alternative<display_list::DrawNativeImage>(item));
      }
      CHECK(filled);
    }
  }

  TEST_CASE("BitmapImage: tells its observer about data, decoding and drawing", "[Graphics][BitmapImage]")
  {
    auto observer = AdoptRef(*new CountingObserver());
    auto image = ImageFrom(img::tests::images::PNG, observer.get());
    REQUIRE_FALSE(observer->Statuses.empty());
    CHECK(observer->Statuses.back() == img::EncodedDataStatus::Complete);
    CHECK(image->MimeType() == u8"image/png");

    (void)Record(*image, {0, 0, 3, 2});
    CHECK(observer->Draws == 1);
    CHECK(observer->DecodedSize == 3 * 2 * 4);

    image->DestroyDecodedData();
    CHECK(observer->DecodedSize == 0);

    // The frame decodes again when it's next drawn.
    (void)Record(*image, {0, 0, 3, 2});
    CHECK(observer->Draws == 2);
    CHECK(observer->DecodedSize == 3 * 2 * 4);
  }

  TEST_CASE("BitmapImage: decoding calls back once the frame is decoded", "[Graphics][BitmapImage]")
  {
    auto image = ImageFrom(img::tests::images::GIF);
    Maybe<img::DecodingStatus> status;
    image->Decode([&](img::DecodingStatus decodingStatus) { status = decodingStatus; });
    CHECK(status == img::DecodingStatus::Complete);
  }

  TEST_CASE("BitmapImage: animated images advance their frames in the host's time", "[Graphics][BitmapImage]")
  {
    using namespace std::chrono_literals;
    auto &loop = html::EventLoop::Current();
    loop.RunUntilIdle();

    for (auto bytes :
         {img::tests::images::AnimatedGIF, img::tests::images::AnimatedPNG, img::tests::images::AnimatedWebP})
    {
      auto observer = AdoptRef(*new CountingObserver());
      auto image = ImageFrom(bytes, observer.get());
      REQUIRE(image->IsAnimated());
      CHECK(image->CurrentFrameIndex() == 0u);
      CHECK_FALSE(image->IsAnimating());

      // Drawing starts the animation: the first frame shows for its 100ms.
      auto start = loop.Now();
      (void)Record(*image, RectF(0, 0, 2, 2));
      CHECK(image->IsAnimating());
      loop.Run(start + 50ms);
      CHECK(image->CurrentFrameIndex() == 0u);
      loop.Run(start + 100ms);
      CHECK(image->CurrentFrameIndex() == 1u);
      CHECK(observer->FramesAvailable == 1);
      // The next frame's timer starts when the frame is drawn.
      CHECK_FALSE(image->IsAnimating());
      loop.Run(start + 250ms);
      CHECK(image->CurrentFrameIndex() == 1u);

      // Drawn late, the frame shows for what's left of its time (none, so it advances at once).
      (void)Record(*image, RectF(0, 0, 2, 2));
      loop.Run(start + 250ms);
      CHECK(image->CurrentFrameIndex() == 2u);
      (void)Record(*image, RectF(0, 0, 2, 2));
      loop.Run(start + 350ms);
      CHECK(image->CurrentFrameIndex() == 0u);

      image->ResetAnimation();
      CHECK(image->CurrentFrameIndex() == 0u);
      CHECK_FALSE(image->IsAnimating());
    }
  }

  TEST_CASE("BitmapImage: an animation stops after its loops", "[Graphics][BitmapImage]")
  {
    using namespace std::chrono_literals;
    auto &loop = html::EventLoop::Current();
    loop.RunUntilIdle();

    auto image = ImageFrom(img::tests::images::OnceGIF);
    REQUIRE(image->IsAnimated());
    auto start = loop.Now();
    (void)Record(*image, RectF(0, 0, 2, 2));
    loop.Run(start + 100ms);
    CHECK(image->CurrentFrameIndex() == 1u);

    // It played once, so it stays on its last frame.
    (void)Record(*image, RectF(0, 0, 2, 2));
    CHECK_FALSE(image->IsAnimating());
    loop.Run(start + 300ms);
    CHECK(image->CurrentFrameIndex() == 1u);

    // Stopping keeps the frame; resetting goes back to the first.
    image->StopAnimation();
    CHECK(image->CurrentFrameIndex() == 1u);
    image->ResetAnimation();
    CHECK(image->CurrentFrameIndex() == 0u);
  }
}
