#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ResolverTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Motion/Computed/OffsetAnchor.hpp"
#include "Krystal.Web/Css/Modules/Motion/Computed/OffsetDistance.hpp"
#include "Krystal.Web/Css/Modules/Motion/Computed/OffsetPath.hpp"
#include "Krystal.Web/Css/Modules/Motion/Computed/OffsetPosition.hpp"
#include "Krystal.Web/Css/Modules/Motion/Computed/OffsetRotate.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetPath.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Rendering/MotionPath.hpp"
#include "Krystal.Web/Rendering/PathOperation.hpp"
#include "Krystal.Web/Rendering/TransformOperationData.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using Catch::Approx;
  using css::PropertyId;

  namespace
  {
    /// @brief A 200x100 containing block with the element's offset starting position at its centre.
    KRYS_NODISCARD TransformOperationData MotionData() noexcept
    {
      return TransformOperationData {
        RectF {0, 0, 20, 20},
        MotionPathData {.ContainingBlockBoundingRect = RoundedRect {RectF {0, 0, 200, 100}},
                        .OffsetFromContainingBlock = PointF {0, 0},
                        .UsedStartingPosition = PointF {100, 50}}};
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style offset-path", "[Style][Values][Motion]")
  {
    auto none = Convert<css::computed::OffsetPath>(PropertyId::OffsetPath, u8"none");
    CHECK(none.IsNone());
    CHECK_FALSE(none.AffectedByTransformOrigin());
    CHECK_FALSE(TryPath(none, MotionData()));

    SECTION("The value getComputedStyle creates is typed, and converts back to the same value")
    {
      for (utf8_stringview text : {u8"none", u8"url(#p)", u8"padding-box", u8"ray(90deg)",
                                   u8"ray(90deg) padding-box", u8"circle(10px) content-box"})
      {
        auto computed = Convert<css::computed::OffsetPath>(PropertyId::OffsetPath, text);
        auto created = CreateCSSValue(css::ValuePool::MainThreadPool(), Style, computed);
        REQUIRE(Is<css::TypedValue<css::specified::OffsetPath>>(*created));
        CHECK(css::tests::CssText(*created) == Serialised(computed));
        CHECK(Serialised(ConvertCSSValueToStyle<css::computed::OffsetPath>(*State, *created))
              == Serialised(computed));
      }
    }

    SECTION("ray()")
    {
      auto ray = Convert<css::computed::OffsetPath>(PropertyId::OffsetPath, u8"ray(90deg closest-side)");
      REQUIRE(ray.IsRay());
      CHECK(Serialised(ray) == "ray(90deg)");
      CHECK(Created(ray) == "ray(90deg)");
      CHECK(ray.AffectedByTransformOrigin());
      CHECK(MotionPath::NeedsUpdateAfterContainingBlockLayout(ray));

      // From the centre, the closest side is 50px away; 90deg points right.
      auto path = TryPath(ray, MotionData());
      REQUIRE(path);
      CHECK(path->Length() == Approx(50));
      CHECK(path->CurrentPoint().X() == Approx(150));
      CHECK(path->CurrentPoint().Y() == Approx(50).margin(1e-4));

      // `contain` shortens the ray by half the element's larger side.
      auto contained =
        Convert<css::computed::OffsetPath>(PropertyId::OffsetPath, u8"ray(90deg closest-side contain)");
      CHECK(TryPath(contained, MotionData()).value().Length() == Approx(40));

      // `farthest-corner` reaches the corner diagonally.
      auto corner = Convert<css::computed::OffsetPath>(PropertyId::OffsetPath, u8"ray(0deg farthest-corner)");
      CHECK(TryPath(corner, MotionData()).value().Length() == Approx(std::hypot(100.0, 50.0)));

      // A ray needs the containing block.
      CHECK_FALSE(TryPath(ray, TransformOperationData {RectF {0, 0, 20, 20}}));

      // The computed value keeps the coordinate box, and converting it back keeps it again.
      auto boxed = Convert<css::computed::OffsetPath>(PropertyId::OffsetPath, u8"ray(90deg) padding-box");
      CHECK(Serialised(boxed) == "ray(90deg) padding-box");
      auto created = CreateCSSValue(css::ValuePool::MainThreadPool(), Style, boxed);
      CHECK(Serialised(ConvertCSSValueToStyle<css::computed::OffsetPath>(*State, *created))
            == "ray(90deg) padding-box");
    }

    SECTION("basic shapes and boxes")
    {
      auto circle = Convert<css::computed::OffsetPath>(PropertyId::OffsetPath, u8"circle(10px)");
      REQUIRE(circle.IsBasicShape());
      // Without a position, the circle is centred on the starting position.
      CHECK(TryPath(circle, MotionData()).value().BoundingRect() == RectF {90, 40, 20, 20});

      auto box = Convert<css::computed::OffsetPath>(PropertyId::OffsetPath, u8"border-box");
      REQUIRE(box.IsBox());
      CHECK(TryPath(box, MotionData()).value().BoundingRect() == RectF {0, 0, 200, 100});
      CHECK_FALSE(TryPath(box, TransformOperationData {RectF {0, 0, 20, 20}}));

      auto reference = Convert<css::computed::OffsetPath>(PropertyId::OffsetPath, u8"url(#path)");
      CHECK(reference.IsReference());
      CHECK_FALSE(MotionPath::NeedsUpdateAfterContainingBlockLayout(reference));
    }

    SECTION("blending")
    {
      auto from = Convert<css::computed::OffsetPath>(PropertyId::OffsetPath, u8"ray(0deg)");
      auto to = Convert<css::computed::OffsetPath>(PropertyId::OffsetPath, u8"ray(90deg)");
      CHECK(Blending<css::computed::OffsetPath> {}.CanBlend(from, to));
      CHECK(Serialised(Blending<css::computed::OffsetPath> {}.Blend(from, to, BlendingContext {0.5}))
            == "ray(45deg)");
      CHECK_FALSE(Blending<css::computed::OffsetPath> {}.CanBlend(
        from, Convert<css::computed::OffsetPath>(PropertyId::OffsetPath, u8"circle(10px)")));
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Style offset-path: references", "[Style][Values][Motion]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><svg><path id=p d="M10 10 L60 10" /><line id=l x1=5 x2=5 y2=20 /><g id=g /></svg>)html"
      u8R"html(<div id=path style="offset-path: url(#p)"></div><div id=line style="offset-path: url(#l)"></div>)html"
      u8R"html(<div id=group style="offset-path: url(#g)"></div><div id=missing style="offset-path: url(#none)"></div>)html"};

    // A reference to an SVG path or geometry element takes its path; other elements give none.
    auto pathOf = [&](DOMStringView id)
    {
      return TryPath(fixture.Resolve(fixture.ById(id)).Style->OffsetPath(), MotionData());
    };
    auto path = pathOf(u8"path");
    REQUIRE(path);
    CHECK(path->BoundingRect() == RectF {10, 10, 50, 0});
    REQUIRE(pathOf(u8"line"));
    CHECK(pathOf(u8"line")->BoundingRect() == RectF {5, 0, 0, 20});
    CHECK_FALSE(pathOf(u8"group"));
    CHECK_FALSE(pathOf(u8"missing"));
  }

  TEST_CASE("Path operations", "[Rendering][PathOperation]")
  {
    auto box = BoxPathOperation::Create(CSSBoxType::ContentBox);
    CHECK(box->GetType() == PathOperation::Type::Box);
    CHECK(*box == *box->Clone());
    CHECK_FALSE(*box == *BoxPathOperation::Create(CSSBoxType::BorderBox));
    auto operation = box->Clone();
    CHECK(Is<BoxPathOperation>(*operation));
    CHECK_FALSE(Is<RayPathOperation>(*operation));
    CHECK_FALSE(box->CanBlend(*box->Clone()));

    web::Path square;
    square.AddRect({0, 0, 10, 10});
    auto reference = ReferencePathOperation::Create(Maybe<web::Path> {square});
    REQUIRE(reference->GetPath());
    CHECK(reference->GetPath(TransformOperationData {RectF {}})->BoundingRect() == RectF {0, 0, 10, 10});
    CHECK(Downcast<ReferencePathOperation>(*reference->Clone()).GetPath().value().BoundingRect()
          == RectF {0, 0, 10, 10});
  }

  TEST_CASE("Motion path transform", "[Rendering][MotionPath]")
  {
    web::Path line;
    line.MoveTo({0, 0});
    line.AddLineTo({100, 0});

    TransformationMatrix matrix;
    MotionPath::ApplyMotionPathTransform(matrix, TransformOperationData {RectF {0, 0, 10, 10}}, PointF {5, 5},
                                         css::computed::TransformBox::BorderBox, line, std::nullopt, 40, 0,
                                         false);
    // The anchor (the transform origin) moves to 40px along the line.
    CHECK(matrix.MapPoint(PointF {5, 5}).X() == Approx(40));
    CHECK(matrix.MapPoint(PointF {5, 5}).Y() == Approx(0).margin(1e-4));

    // Distances wrap around closed paths and clamp on open ones.
    TransformationMatrix clamped;
    MotionPath::ApplyMotionPathTransform(clamped, TransformOperationData {RectF {0, 0, 10, 10}},
                                         PointF {5, 5}, css::computed::TransformBox::BorderBox, line,
                                         std::nullopt, 400, 0, false);
    CHECK(clamped.MapPoint(PointF {5, 5}).X() == Approx(100));
  }

  TEST_CASE_METHOD(BuilderFixture, "Style offset values", "[Style][Values][Motion]")
  {
    CHECK(Convert<css::computed::OffsetAnchor>(PropertyId::OffsetAnchor, u8"auto").IsAuto());
    CHECK(Serialised(Convert<css::computed::OffsetAnchor>(PropertyId::OffsetAnchor, u8"left top"))
          == "0% 0%");

    CHECK(Convert<css::computed::OffsetPosition>(PropertyId::OffsetPosition, u8"normal").IsNormal());
    CHECK(Convert<css::computed::OffsetPosition>(PropertyId::OffsetPosition, u8"auto").IsAuto());
    CHECK(Serialised(Convert<css::computed::OffsetPosition>(PropertyId::OffsetPosition, u8"10px 20%"))
          == "10px 20%");

    auto rotate = Convert<css::computed::OffsetRotate>(PropertyId::OffsetRotate, u8"reverse 10deg");
    CHECK(rotate.HasAuto());
    CHECK(rotate.GetAngle().Value == Approx(190));
    CHECK(Serialised(Convert<css::computed::OffsetRotate>(PropertyId::OffsetRotate, u8"30deg")) == "30deg");

    auto from = Convert<css::computed::OffsetRotate>(PropertyId::OffsetRotate, u8"auto 0deg");
    auto to = Convert<css::computed::OffsetRotate>(PropertyId::OffsetRotate, u8"auto 90deg");
    CHECK(Blending<css::computed::OffsetRotate> {}.CanBlend(from, to));
    CHECK(Blending<css::computed::OffsetRotate> {}.Blend(from, to, BlendingContext {0.5}).GetAngle().Value
          == Approx(45));
    CHECK_FALSE(Blending<css::computed::OffsetRotate> {}.CanBlend(
      from, Convert<css::computed::OffsetRotate>(PropertyId::OffsetRotate, u8"0deg")));

    CHECK(Serialised(Convert<css::computed::OffsetDistance>(PropertyId::OffsetDistance, u8"50%")) == "50%");
  }
}
