#include "Krystal.Web/Rendering/Painting/CSSFilterChain.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Context/NullGraphicsContext.hpp"
#include "Krystal.Web/Graphics/Filters/ResolvedFilter.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/RenderLayerModelObject.hpp"

namespace krys::web::tests
{
  namespace
  {
    using Catch::Approx;

    /// @brief The layer filter @p filterStyle draws with, which must be a @p kind.
    KRYS_NODISCARD const LayerFilter &FilterOf(const FilterStyle &filterStyle,
                                               LayerFilter::Kind kind) noexcept
    {
      krys_assert(filterStyle.Filter && filterStyle.Filter->Type == kind);
      return *filterStyle.Filter;
    }

    /// @brief A document with a 40x30 box `#box` styled with @p filter, laid out.
    struct FilterFixture : PaintFixture
    {
      explicit FilterFixture(utf8_stringview filter) noexcept
          : PaintFixture(
              u8"<!DOCTYPE html><style>body{margin:0}#box{width:40px;height:30px;background:red;filter:"
              + utf8_string(filter) + u8"}</style><div id=box></div>")
      {
        (void)Document->UpdateLayout();
      }

      KRYS_NODISCARD RenderElement &Box() noexcept
      {
        auto *renderer = ById(u8"box").Renderer();
        krys_assert(renderer);
        return *renderer;
      }

      KRYS_NODISCARD RenderLayer &BoxLayer() noexcept
      {
        auto *layer = Downcast<RenderLayerModelObject>(Box()).Layer();
        krys_assert(layer);
        return *layer;
      }

      /// @brief The filter of the box.
      KRYS_NODISCARD Maybe<FilterChain> Chain() noexcept
      {
        NullGraphicsContext context;
        auto geometry = FilterGeometry {
          .ReferenceBox = {0, 0, 40, 30},
          .FilterRegion = {-20, -20, 80, 70},
          .Scale = {1, 1},
        };
        return BuildFilterChain(Box(), Box().Style().Filter(), geometry, context);
      }

      /// @brief The styles the box's filter draws with, outermost first.
      KRYS_NODISCARD FilterStyleVector Styles() noexcept
      {
        auto chain = Chain();
        REQUIRE(chain);
        REQUIRE(CanApplyAsLayerFilters(*chain));
        return ToLayerFilters(*chain, RectF {0, 0, 40, 30});
      }
    };
  }

  TEST_CASE("BuildFilterChain: a primitive per function, after a copy of the source",
            "[Rendering][CSSFilterChain]")
  {
    FilterFixture fixture(u8"grayscale(1) blur(2px) drop-shadow(1px 2px 3px red)");
    auto chain = fixture.Chain();
    REQUIRE(chain);
    CHECK(chain->CopiesSource);
    REQUIRE(chain->Steps.size() == 3u);
    auto primitive = [&](size_t index) -> const FilterPrimitive::Effect &
    {
      REQUIRE(std::holds_alternative<FilterPrimitive>(chain->Steps[index]));
      return std::get<FilterPrimitive>(chain->Steps[index]).Value;
    };
    REQUIRE(std::holds_alternative<FilterPrimitive::ColourMatrix>(primitive(0)));
    CHECK(std::get<FilterPrimitive::ColourMatrix>(primitive(0)).Type
          == ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX);
    REQUIRE(std::holds_alternative<FilterPrimitive::GaussianBlur>(primitive(1)));
    CHECK(std::get<FilterPrimitive::GaussianBlur>(primitive(1)).StandardDeviation == SizeF {2, 2});
    REQUIRE(std::holds_alternative<FilterPrimitive::DropShadow>(primitive(2)));
    const auto &shadow = std::get<FilterPrimitive::DropShadow>(primitive(2));
    CHECK(shadow.Offset == SizeF {1, 2});
    CHECK(shadow.StandardDeviation == SizeF {3, 3});
    CHECK(CanApplyAsLayerFilters(*chain));
  }

  TEST_CASE("ToLayerFilters: a layer filter per function, the last outermost", "[Rendering][CSSFilterChain]")
  {
    SECTION("a chain")
    {
      FilterFixture fixture(u8"saturate(0) blur(3px) drop-shadow(4px 5px 2px rgb(0 0 255))");
      auto styles = fixture.Styles();
      REQUIRE(styles.size() == 3u);

      REQUIRE((styles[0].Filter && styles[0].Filter->Type == LayerFilter::Kind::DropShadow));
      const auto &shadow = FilterOf(styles[0], LayerFilter::Kind::DropShadow).Shadow;
      CHECK(shadow.Offset == SizeF {4, 5});
      // Shadows' blur radii are twice the standard deviation.
      CHECK(shadow.BlurRadius == SizeF {4, 4});
      CHECK(shadow.Colour == SRGBA<uint8> {0, 0, 255});

      REQUIRE((styles[1].Filter && styles[1].Filter->Type == LayerFilter::Kind::Blur));
      CHECK(FilterOf(styles[1], LayerFilter::Kind::Blur).BlurRadius == SizeF {6, 6});

      REQUIRE((styles[2].Filter && styles[2].Filter->Type == LayerFilter::Kind::ColourMatrix));
      const auto &values = FilterOf(styles[2], LayerFilter::Kind::ColourMatrix).Matrix;
      // saturate(0) is the luminance in every channel.
      CHECK(values[0] == Approx(0.213f));
      CHECK(values[1] == Approx(0.715f));
      CHECK(values[2] == Approx(0.072f));
      CHECK(values[18] == 1.f);
    }

    SECTION("component transfers and opacity are colour matrices")
    {
      FilterFixture fixture(u8"brightness(2) contrast(0.5) invert(1) opacity(0.25)");
      auto styles = fixture.Styles();
      REQUIRE(styles.size() == 4u);
      for (const auto &style : styles)
      {
        CHECK((style.Filter && style.Filter->Type == LayerFilter::Kind::ColourMatrix));
      }
      // opacity(0.25), outermost, scales alpha.
      CHECK(FilterOf(styles[0], LayerFilter::Kind::ColourMatrix).Matrix[18] == Approx(0.25f));
      // invert(1): 1 - c.
      CHECK(FilterOf(styles[1], LayerFilter::Kind::ColourMatrix).Matrix[0] == Approx(-1.f));
      CHECK(FilterOf(styles[1], LayerFilter::Kind::ColourMatrix).Matrix[4] == Approx(1.f));
      // contrast(0.5): 0.5c + 0.25.
      CHECK(FilterOf(styles[2], LayerFilter::Kind::ColourMatrix).Matrix[0] == Approx(0.5f));
      CHECK(FilterOf(styles[2], LayerFilter::Kind::ColourMatrix).Matrix[4] == Approx(0.25f));
      // brightness(2): 2c.
      CHECK(FilterOf(styles[3], LayerFilter::Kind::ColourMatrix).Matrix[0] == Approx(2.f));
    }

    SECTION("identity functions in a chain still build their effects")
    {
      FilterFixture fixture(u8"blur(0) saturate(1) grayscale(1)");
      auto styles = fixture.Styles();
      REQUIRE(styles.size() == 3u);
      CHECK(FilterOf(styles[2], LayerFilter::Kind::Blur).BlurRadius == SizeF {});
    }
  }

  TEST_CASE("FilterOutsets: blurs and shadows reach past the box", "[Rendering][CSSFilterChain]")
  {
    SECTION("blur")
    {
      FilterFixture fixture(u8"blur(4px)");
      auto outsets = FilterOutsets(fixture.Box(), fixture.Box().Style().Filter(), RectF {0, 0, 40, 30});
      // Three standard deviations.
      CHECK(outsets == IntOutsets {12, 12, 12, 12});
      CHECK(fixture.BoxLayer().HasFilterOutsets());
      CHECK(fixture.BoxLayer().FilterMovesPixels());
    }

    SECTION("drop shadow")
    {
      FilterFixture fixture(u8"drop-shadow(4px -6px 0 black)");
      auto outsets = FilterOutsets(fixture.Box(), fixture.Box().Style().Filter(), RectF {0, 0, 40, 30});
      // Top, right, bottom, left: the offset moves the shadow up and right.
      CHECK(outsets == IntOutsets {6, 4, 0, 0});
      CHECK(fixture.BoxLayer().FilterMovesPixels());
    }

    SECTION("colour matrices don't")
    {
      FilterFixture fixture(u8"sepia(1) hue-rotate(30deg)");
      CHECK_FALSE(fixture.BoxLayer().HasFilterOutsets());
      CHECK_FALSE(fixture.BoxLayer().FilterMovesPixels());
      CHECK(fixture.BoxLayer().ShouldPaintWithFilters());
    }

    SECTION("an identity filter doesn't paint")
    {
      FilterFixture fixture(u8"blur(0)");
      CHECK_FALSE(fixture.BoxLayer().ShouldPaintWithFilters());
    }
  }

  TEST_CASE("RenderLayer: paints its contents through its filter", "[Rendering][RenderLayer][Filters]")
  {
    // A transparency layer per function, the last outermost, each clipped to what it paints (the box grown by
    // the blur's reach) and composited with its function's layer filter.
    FilterFixture fixture(u8"blur(2px) sepia(1)");
    CHECK(fixture.Painted()
          == Canvas()
               + u8R"(
(save)
(begin-transparency-layer
  (opacity 1.00))
(save)
(clip
  (rect at (-6,-6) size 52x42))
(set-state
  (change-flags [layer-filter])
  (layer-filter)"
                 u8" "
                 u8R"(
    (type colour-matrix)
    (values [0.39, 0.77, 0.19, 0.00, 0.00, 0.35, 0.69, 0.17, 0.00, 0.00, 0.27, 0.53, 0.13, 0.00, 0.00, 0.00, 0.00, 0.00, 1.00, 0.00])
    (on-premultiplied 0)
    (colour-space srgb)))
(begin-transparency-layer
  (opacity 1.00))
(save)
(clip
  (rect at (-6,-6) size 52x42))
(set-state
  (change-flags [layer-filter])
  (layer-filter)"
                 u8" "
                 u8R"(
    (type blur)
    (blur-radius width=4 height=4)
    (edge-mode none)))
(begin-transparency-layer
  (opacity 1.00))
(fill-composited-rect
  (rect at (0,0) size 40x30)
  (color #FF0000)
  (composite-operation source-over)
  (blend-mode normal))
(end-transparency-layer)
(restore)
(end-transparency-layer)
(restore)
(end-transparency-layer)
(restore))");
  }

  TEST_CASE("RenderLayer: an identity filter paints as no filter", "[Rendering][RenderLayer][Filters]")
  {
    FilterFixture fixture(u8"blur(0) saturate(1)");
    CHECK(fixture.Painted() == Canvas() + u8R"(
(fill-composited-rect
  (rect at (0,0) size 40x30)
  (color #FF0000)
  (composite-operation source-over)
  (blend-mode normal)))");
  }
}
