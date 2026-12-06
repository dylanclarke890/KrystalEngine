#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/ShapeOutside.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/ShapeOutside.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  namespace
  {
    const RectF Reference {0, 0, 100, 200};

    /// @brief The path of the shape in a `shape-outside` value, against `Reference`.
    KRYS_NODISCARD web::Path ShapePath(const css::computed::ShapeOutside &value) noexcept
    {
      const auto *shape = value.GetShape();
      REQUIRE(shape);
      return ComputePath(*shape, Reference);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style shape-outside", "[Style][Values][Shapes]")
  {
    CHECK(Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside, u8"none").IsNone());

    auto box = Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside, u8"margin-box");
    CHECK(Serialised(box) == "margin-box");
    CHECK(box.GetShape() == nullptr);
    CHECK(box.EffectiveCSSBox() == CSSBoxType::MarginBox);

    SECTION("The value getComputedStyle creates is typed, and converts back to the same value")
    {
      for (utf8_stringview text : {u8"none", u8"margin-box", u8"circle(50px at 50px 100px)",
                                   u8"circle(50px at 50px 100px) content-box"})
      {
        auto computed = Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside, text);
        auto created = CreateCSSValue(css::ValuePool::MainThreadPool(), Style, computed);
        REQUIRE(Is<css::TypedValue<css::specified::ShapeOutside>>(*created));
        CHECK(ConvertCSSValueToStyle<css::computed::ShapeOutside>(*State, *created) == computed);
      }
    }

    SECTION("circle")
    {
      auto circle = Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside,
                                                         u8"circle(50px at 50px 100px) content-box");
      CHECK(Serialised(circle) == "circle(50px at 50px 100px) content-box");
      CHECK(Created(circle) == "circle(50px at 50px 100px) content-box");
      CHECK(circle.EffectiveCSSBox() == CSSBoxType::ContentBox);
      CHECK(ShapePath(circle).BoundingRect() == RectF {0, 50, 100, 100});
    }

    SECTION("ellipse")
    {
      auto ellipse =
        Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside, u8"ellipse(50% 25% at center)");
      CHECK(Serialised(ellipse) == "ellipse(50% 25% at 50% 50%)");
      CHECK(ShapePath(ellipse).BoundingRect() == RectF {0, 50, 100, 100});
    }

    SECTION("inset and its aliases")
    {
      auto inset = Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside, u8"inset(10px 20px)");
      CHECK(Serialised(inset) == "inset(10px 20px)");
      CHECK(ShapePath(inset).BoundingRect() == RectF {20, 10, 60, 180});

      // rect() and xywh() become insets.
      auto rect =
        Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside, u8"rect(10px 80px 190px 20px)");
      CHECK(ShapePath(rect).BoundingRect() == RectF {20, 10, 60, 180});
      auto xywh =
        Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside, u8"xywh(20px 10px 60px 180px)");
      CHECK(ShapePath(xywh).BoundingRect() == RectF {20, 10, 60, 180});
    }

    SECTION("polygon")
    {
      auto polygon = Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside,
                                                          u8"polygon(evenodd, 0 0, 100% 0, 0 100%)");
      CHECK(Serialised(polygon) == "polygon(evenodd, 0px 0px, 100% 0px, 0px 100%)");
      CHECK(ShapePath(polygon).BoundingRect() == RectF {0, 0, 100, 200});
      CHECK(ComputeWindRule(*polygon.GetShape()) == WindRule::EvenOdd);

      auto nonzero =
        Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside, u8"polygon(0 0, 10px 0, 0 10px)");
      CHECK(ComputeWindRule(*nonzero.GetShape()) == WindRule::NonZero);
    }

    SECTION("shape()")
    {
      auto shape = Convert<css::computed::ShapeOutside>(
        PropertyId::ShapeOutside, u8"shape(from 10px 10px, line to 50px 10px, vline by 30px, close)");
      CHECK(ShapePath(shape).BoundingRect() == RectF {10, 10, 40, 30});
    }

    SECTION("blending")
    {
      auto from = Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside, u8"circle(10px at 0px 0px)");
      auto to = Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside, u8"circle(30px at 20px 40px)");
      CHECK(Blending<css::computed::ShapeOutside> {}.CanBlend(from, to));
      CHECK(Serialised(Blending<css::computed::ShapeOutside> {}.Blend(from, to, BlendingContext {0.5}))
            == "circle(20px at 10px 20px)");

      // Different shape kinds don't blend.
      auto inset = Convert<css::computed::ShapeOutside>(PropertyId::ShapeOutside, u8"inset(10px)");
      CHECK_FALSE(Blending<css::computed::ShapeOutside> {}.CanBlend(from, inset));
    }
  }
}
