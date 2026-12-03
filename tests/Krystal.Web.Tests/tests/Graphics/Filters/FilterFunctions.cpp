#include "Krystal.Web/Graphics/Filters/FilterFunctions.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Filters/FEGaussianBlur.hpp"

namespace krys::web::tests
{
  namespace
  {
    using FilterKind = krys::FilterFunction::Kind;

    KRYS_NODISCARD krys::FilterFunction ColourFilter(FilterKind type, double amount) noexcept
    {
      return krys::FilterFunction::ColourFunction(type, amount);
    }
  }

  TEST_CASE("FilterFunctions: outsets", "[Graphics][Filters][FilterFunctions]")
  {
    CHECK(Outsets(ColourFilter(FilterKind::Sepia, 1)) == IntOutsets {});
    // The blur moves pixels 12px each way; the unblurred shadow only extends to the right and bottom.
    const List<krys::FilterFunction> functions {krys::FilterFunction::Blur(4),
                                                krys::FilterFunction::DropShadow({4, 2}, 0, Colour::black)};
    CHECK(Outsets(functions) == IntOutsets {12, 16, 14, 12});
  }

  TEST_CASE("FilterFunctions: lists match by their functions", "[Graphics][Filters][FilterFunctions]")
  {
    const List<krys::FilterFunction> a {krys::FilterFunction::Blur(4), ColourFilter(FilterKind::Sepia, 1)};
    const List<krys::FilterFunction> b {krys::FilterFunction::Blur(1), ColourFilter(FilterKind::Sepia, 0)};
    const List<krys::FilterFunction> c {krys::FilterFunction::Blur(1)};
    CHECK(FunctionKindsMatch(a, b));
    CHECK_FALSE(FunctionKindsMatch(a, c));
  }

  TEST_CASE("FilterFunctions: blending", "[Graphics][Filters][FilterFunctions]")
  {
    using Catch::Approx;
    const auto blur0 = krys::FilterFunction::Blur(0);
    const auto blur10 = krys::FilterFunction::Blur(10);
    CHECK(Blend(&blur0, &blur10, {0.5}).Amount == Approx(5));

    SECTION("a missing function is the identity")
    {
      const auto grey = ColourFilter(FilterKind::Grayscale, 1);
      CHECK(Blend(nullptr, &grey, {0.5}).Amount == Approx(0.5));
      const auto bright = ColourFilter(FilterKind::Brightness, 3);
      CHECK(Blend(&bright, nullptr, {0.5}).Amount == Approx(2));
      const auto shadow = krys::FilterFunction::DropShadow({4, 2}, 2, Colour::black);
      const auto halfShadow = Blend(nullptr, &shadow, {0.5});
      CHECK(halfShadow.Offset == PointI {2, 1});
      CHECK(halfShadow.ShadowStandardDeviation() == 1);
    }

    SECTION("amounts stay in range")
    {
      const auto from = ColourFilter(FilterKind::Opacity, 0.5);
      const auto to = ColourFilter(FilterKind::Opacity, 1);
      CHECK(Blend(&from, &to, {2}).Amount == 1);
      const auto blur = Blend(&blur10, &blur0, {2});
      CHECK(blur.Amount == 0);
    }

    SECTION("functions whose identity is 1 accumulate from it")
    {
      const auto from = ColourFilter(FilterKind::Saturate, 2);
      const auto to = ColourFilter(FilterKind::Saturate, 3);
      CHECK(Blend(&from, &to, BlendingContext {1, false, CompositeOperation::Accumulate}).Amount
            == Approx(4));
    }

    SECTION("different functions don't blend")
    {
      const auto sepia = ColourFilter(FilterKind::Sepia, 1);
      CHECK(Blend(&blur10, &sepia, {0.25}) == sepia);
    }
  }

  TEST_CASE("FEGaussianBlur: kernel sizes", "[Graphics][Filters][FilterFunctions]")
  {
    CHECK(FEGaussianBlur::CalculateUnscaledKernelSize({4, 0}) == SizeI {8, 0});
    // Small deviations still use a kernel of at least two.
    CHECK(FEGaussianBlur::CalculateUnscaledKernelSize({0.1f, 0.1f}) == SizeI {2, 2});
    CHECK(FEGaussianBlur::CalculateUnscaledKernelSize({1'000, 1'000}) == SizeI {500, 500});
    CHECK(FEGaussianBlur::CalculateOutsetSize({4, 4}) == SizeI {12, 12});
  }
}
