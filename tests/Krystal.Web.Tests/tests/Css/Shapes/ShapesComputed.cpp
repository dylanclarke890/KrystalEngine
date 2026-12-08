#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Shapes/Computed/ShapeOutside.hpp"
#include "Krystal.Web/Css/Shapes/Specified/ShapeOutside.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordSerialisation.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Path.hpp"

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
    CHECK(Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(u8"none").IsNone());

    auto box = Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(u8"margin-box");
    CHECK(Serialised(box) == "margin-box");
    CHECK(box.GetShape() == nullptr);
    CHECK(box.EffectiveCSSBox() == CSSBoxType::MarginBox);

    SECTION("The text of the computed value parses into the same value")
    {
      for (utf8_stringview specified : {u8"none", u8"margin-box", u8"circle(50px at 50px 100px)",
                                        u8"circle(50px at 50px 100px) content-box"})
      {
        auto computed = Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(specified);
        auto text = css::Serialise(computed, Style);
        CHECK(Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(text) == computed);
      }
    }

    SECTION("circle")
    {
      auto circle = Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(
        u8"circle(50px at 50px 100px) content-box");
      CHECK(Serialised(circle) == "circle(50px at 50px 100px) content-box");
      CHECK(circle.EffectiveCSSBox() == CSSBoxType::ContentBox);
      CHECK(ShapePath(circle).BoundingRect() == RectF {0, 50, 100, 100});
    }

    SECTION("ellipse")
    {
      auto ellipse =
        Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(u8"ellipse(50% 25% at center)");
      CHECK(Serialised(ellipse) == "ellipse(50% 25% at 50% 50%)");
      CHECK(ShapePath(ellipse).BoundingRect() == RectF {0, 50, 100, 100});
    }

    SECTION("inset and its aliases")
    {
      auto inset = Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(u8"inset(10px 20px)");
      CHECK(Serialised(inset) == "inset(10px 20px)");
      CHECK(ShapePath(inset).BoundingRect() == RectF {20, 10, 60, 180});

      // rect() and xywh() become insets.
      auto rect =
        Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(u8"rect(10px 80px 190px 20px)");
      CHECK(ShapePath(rect).BoundingRect() == RectF {20, 10, 60, 180});
      auto xywh =
        Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(u8"xywh(20px 10px 60px 180px)");
      CHECK(ShapePath(xywh).BoundingRect() == RectF {20, 10, 60, 180});
    }

    SECTION("polygon")
    {
      auto polygon = Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(
        u8"polygon(evenodd, 0 0, 100% 0, 0 100%)");
      CHECK(Serialised(polygon) == "polygon(evenodd, 0px 0px, 100% 0px, 0px 100%)");
      CHECK(ShapePath(polygon).BoundingRect() == RectF {0, 0, 100, 200});
      CHECK(ComputeWindRule(*polygon.GetShape()) == WindRule::EvenOdd);

      auto nonzero =
        Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(u8"polygon(0 0, 10px 0, 0 10px)");
      CHECK(ComputeWindRule(*nonzero.GetShape()) == WindRule::NonZero);
    }

    SECTION("shape()")
    {
      auto shape = Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(
        u8"shape(from 10px 10px, line to 50px 10px, vline by 30px, close)");
      CHECK(ShapePath(shape).BoundingRect() == RectF {10, 10, 40, 30});
    }

    SECTION("Text")
    {
      auto text = [&](utf8_stringview specified)
      {
        return Serialised(Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(specified));
      };

      CHECK(text(u8"circle(closest-side)") == "circle()");
      CHECK(text(u8"circle(closest-side at 10px 20px)") == "circle(at 10px 20px)");
      CHECK(text(u8"ellipse(closest-side farthest-side)") == "ellipse(closest-side farthest-side)");
      CHECK(text(u8"inset(1px round 0px)") == "inset(1px)");
      CHECK(text(u8"inset(1px round 2px 3px)") == "inset(1px round 2px 3px)");
      CHECK(text(u8"inset(1px round 2px / 3px 4px 5px 4px)") == "inset(1px round 2px / 3px 4px 5px)");

      CHECK(text(u8"shape(evenodd from 1px 2px, move to 3px 4px, line by 5px 6px, hline to 7px, vline by 8%)")
            == "shape(evenodd from 1px 2px, move to 3px 4px, line by 5px 6px, hline to 7px, vline by 8%)");
      CHECK(text(u8"shape(from 0px 0px, curve to 1px 2px with 3px 4px from start / 5px 6px from end, "
                 u8"curve by 1px 2px with 3px 4px, smooth to 1px 2px, smooth by 1px 2px with 3px 4px from "
                 u8"origin, close)")
            == "shape(from 0px 0px, curve to 1px 2px with 3px 4px from start / 5px 6px from end, "
               "curve by 1px 2px with 3px 4px, smooth to 1px 2px, smooth by 1px 2px with 3px 4px from "
               "origin, close)");
      CHECK(text(u8"shape(from 0px 0px, arc to 1px 2px of 3px, arc by 1px 2px of 3px 4px cw large rotate "
                 u8"0.5turn)")
            == "shape(from 0px 0px, arc to 1px 2px of 3px, arc by 1px 2px of 3px 4px cw large rotate "
               "180deg)");
    }

    SECTION("blending")
    {
      auto from = Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(u8"circle(10px at 0px 0px)");
      auto to = Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(u8"circle(30px at 20px 40px)");
      CHECK(Blending<css::computed::ShapeOutside> {}.CanBlend(from, to));
      CHECK(Serialised(Blending<css::computed::ShapeOutside> {}.Blend(from, to, BlendingContext {0.5}))
            == "circle(20px at 10px 20px)");

      // Different shape kinds don't blend.
      auto inset = Convert<css::computed::ShapeOutside, PropertyId::ShapeOutside>(u8"inset(10px)");
      CHECK_FALSE(Blending<css::computed::ShapeOutside> {}.CanBlend(from, inset));
    }
  }
}
