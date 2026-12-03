#include "Krystal.Web/Graphics/ImageBuffers/PixelBuffer.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ByteArrayPixelBuffer.hpp"
#include "Krystal.Web/Html/ImageData/Uint8ClampedArray.hpp"
#include <cmath>
#include <limits>

namespace krys::web::tests
{
  namespace
  {
    using Pixel = Array<uint8, 4>;

    KRYS_NODISCARD img::PixelBufferFormat Format(AlphaPremultiplication alpha,
                                                 img::PixelFormat format) noexcept
    {
      return {alpha, format, DestinationColourSpace::SRGB};
    }
  }

  TEST_CASE("Uint8ClampedArray: writes are clamped and rounded to even", "[Graphics][PixelBuffer]")
  {
    using dom::Uint8ClampedArray;
    CHECK(Uint8ClampedArray::ToNativeFromDouble(-1) == 0);
    CHECK(Uint8ClampedArray::ToNativeFromDouble(300) == 255);
    CHECK(Uint8ClampedArray::ToNativeFromDouble(std::numeric_limits<double>::quiet_NaN()) == 0);
    CHECK(Uint8ClampedArray::ToNativeFromDouble(0.5) == 0);
    CHECK(Uint8ClampedArray::ToNativeFromDouble(1.5) == 2);
    CHECK(Uint8ClampedArray::ToNativeFromDouble(2.5) == 2);
    CHECK(Uint8ClampedArray::ToNativeFromDouble(2.6) == 3);
    CHECK(Uint8ClampedArray::ToNativeFromDouble(254.5) == 254);

    auto array = Uint8ClampedArray::Create(4u);
    CHECK(array->Length() == 4u);
    array->Set(1, 99.7);
    CHECK(array->Item(0) == 0);
    CHECK(array->Item(1) == 100);
  }

  TEST_CASE("PixelBuffer: sizes, ranges and the byte array buffer", "[Graphics][PixelBuffer]")
  {
    CHECK(PixelBuffer::BytesPerPixel(img::PixelFormat::RGBA8) == 4u);
    CHECK(PixelBuffer::ComputeBufferSize(img::PixelFormat::RGBA8, SizeI(3, 2)) == 24u);
    CHECK(PixelBuffer::ComputePixelCount(SizeI(3, 2)) == 6u);
    // Sizes that don't fit in an int32 overflow.
    CHECK_FALSE(PixelBuffer::ComputeBufferSize(img::PixelFormat::RGBA8, SizeI(40'000, 40'000)));
    CHECK(PixelBuffer::SupportedPixelFormat(img::PixelFormat::BGRA8));
    CHECK_FALSE(PixelBuffer::SupportedPixelFormat(img::PixelFormat::BGRX8));

    const auto format = Format(AlphaPremultiplication::Unpremultiplied, img::PixelFormat::RGBA8);
    auto buffer = ByteArrayPixelBuffer::TryCreate(format, SizeI(2, 1));
    REQUIRE(buffer);
    CHECK(buffer->GetType() == PixelBuffer::Type::ByteArray);
    CHECK(buffer->Bytes().size() == 8u);
    CHECK(buffer->Item(0) == 0);

    const uint8 bytes[] {1, 2, 3, 4};
    CHECK(buffer->SetRange(bytes, 4u));
    CHECK(buffer->Item(4) == 1);
    CHECK(buffer->Item(7) == 4);
    CHECK_FALSE(buffer->SetRange(bytes, 5u));
    buffer->Set(0, 512.0);
    CHECK(buffer->Item(0) == 255);
    CHECK(buffer->ZeroRange(4u, 4u));
    CHECK(buffer->Item(4) == 0);
    CHECK_FALSE(buffer->ZeroRange(6u, 4u));

    // The bytes are shared with the array the buffer was made from.
    auto data = dom::Uint8ClampedArray::Create(8u);
    auto shared = ByteArrayPixelBuffer::TryCreate(format, SizeI(2, 1), Ref<dom::Uint8ClampedArray>(data));
    REQUIRE(shared);
    shared->Set(3, 7);
    CHECK(data->Item(3) == 7);
    CHECK(&shared->Data() == data.get());
    CHECK_FALSE(ByteArrayPixelBuffer::TryCreate(format, SizeI(3, 1), Ref<dom::Uint8ClampedArray>(data)));

    // A copy of the right length makes a buffer; the source view checks the length too.
    auto copied = ByteArrayPixelBuffer::Create(format, SizeI(1, 1), Span<const uint8>(bytes));
    REQUIRE(copied);
    CHECK((*copied)->Item(2) == 3);
    CHECK(PixelBufferSourceView::Create(format, SizeI(1, 1), bytes));
    CHECK_FALSE(PixelBufferSourceView::Create(format, SizeI(2, 1), bytes));
    CHECK(shared->CreateScratchPixelBuffer(SizeI(4, 4))->Size() == SizeI(4, 4));
  }
}
