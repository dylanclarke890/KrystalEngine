#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Transforms/Computed/Perspective.hpp"
#include "Krystal.Web/Css/Transforms/Computed/PerspectiveOrigin.hpp"
#include "Krystal.Web/Css/Transforms/Computed/Rotate.hpp"
#include "Krystal.Web/Css/Transforms/Computed/Scale.hpp"
#include "Krystal.Web/Css/Transforms/Computed/Transform.hpp"
#include "Krystal.Web/Css/Transforms/Computed/TransformOrigin.hpp"
#include "Krystal.Web/Css/Transforms/Computed/Translate.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Computed/Storage/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrNoneConversion.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Css/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperationsSharedPrimitivesPrefix.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  namespace
  {
    KRYS_NODISCARD TransformationMatrix Applied(const css::computed::Transform &transform,
                                                SizeF size = {100, 50},
                                                css::ZoomFactor zoom = css::ZoomFactor {1.0f, 1.0f}) noexcept
    {
      TransformationMatrix matrix;
      transform.Apply(matrix, size, zoom);
      return matrix;
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style Transform", "[Style][Values][Transforms]")
  {
    CHECK(Convert<css::computed::Transform, PropertyId::Transform>(u8"none").IsNone());
    CHECK(Serialised(Convert<css::computed::Transform, PropertyId::Transform>(u8"none")) == "none");

    auto transform = Convert<css::computed::Transform, PropertyId::Transform>(
      u8"translate(10px, 20%) rotate(45deg) scale(2)");
    CHECK(Serialised(transform) == "translate(10px, 20%) rotate(45deg) scale(2)");
    CHECK(transform.HasTransformOfType<css::computed::TransformFunctionType::Rotate>());
    CHECK_FALSE(transform.Has3DOperation());
    CHECK(transform.AffectedByTransformOrigin());
    // The percentage resolves against the box height.
    CHECK(transform.ComputeSizeDependencies().IsHeightDependent);
    CHECK_FALSE(transform.ComputeSizeDependencies().IsWidthDependent);

    auto matrix = Applied(Convert<css::computed::Transform, PropertyId::Transform>(u8"translate(10px, 20%)"));
    CHECK(matrix.E() == 10);
    CHECK(matrix.F() == 10);

    // The lengths are used at the zoom, and the percentages of the box, which has it already.
    auto zoomed = Applied(Convert<css::computed::Transform, PropertyId::Transform>(u8"translate(10px, 20%)"),
                          {100, 50}, css::ZoomFactor {2.0f, 1.0f});
    CHECK(zoomed.E() == 20);
    CHECK(zoomed.F() == 10);
    auto zoomedMatrix =
      Applied(Convert<css::computed::Transform, PropertyId::Transform>(u8"matrix(2, 0, 0, 2, 10, 20)"),
              {100, 50}, css::ZoomFactor {2.0f, 1.0f});
    CHECK(zoomedMatrix.A() == 2);
    CHECK(zoomedMatrix.E() == 20);
    CHECK(zoomedMatrix.F() == 40);

    auto platform = ConvertToPlatform(transform, SizeF {100, 50}, css::ZoomFactor {1.0f, 1.0f});
    REQUIRE(platform.size() == 3);
    CHECK(platform[0].GetType() == TransformOperationType::Translate);
    TransformationMatrix platformMatrix;
    platform.Apply(platformMatrix);
    CHECK(platformMatrix == Applied(transform));

    SECTION("shared primitives prefix")
    {
      // Keyframes' lists share primitives up to the first pair that has none.
      TransformOperationsSharedPrimitivesPrefix<css::computed::TransformFunctionType> prefix;
      prefix.Update(
        Convert<css::computed::Transform, PropertyId::Transform>(u8"translateX(1px) rotate(1deg)"));
      prefix.Update(Convert<css::computed::Transform, PropertyId::Transform>(u8"translateZ(1px) scale(1)"));
      CHECK(prefix.HadIncompatibleTransformFunctions());
      REQUIRE(prefix.Primitives().size() == 1);
      CHECK(prefix.Primitives()[0] == css::computed::TransformFunctionType::Translate3D);
    }

    SECTION("functions")
    {
      CHECK(
        Serialised(Convert<css::computed::Transform, PropertyId::Transform>(u8"translate3d(1px, 2px, 3px)"))
        == "translate3d(1px, 2px, 3px)");
      CHECK(Serialised(
              Convert<css::computed::Transform, PropertyId::Transform>(u8"translateX(5px) translateY(0)"))
            == "translateX(5px) translateY(0px)");
      CHECK(
        Serialised(Convert<css::computed::Transform, PropertyId::Transform>(u8"scale(2, 2) scale3d(1, 2, 3)"))
        == "scale(2) scale3d(1, 2, 3)");
      CHECK(Serialised(Convert<css::computed::Transform, PropertyId::Transform>(
              u8"rotate3d(0, 0, 1, 10deg) rotateX(1turn)"))
            == "rotate3d(0, 0, 1, 10deg) rotateX(360deg)");
      CHECK(Serialised(Convert<css::computed::Transform, PropertyId::Transform>(
              u8"skew(10deg) skew(10deg, 20deg) skewY(5deg)"))
            == "skew(10deg) skew(10deg, 20deg) skewY(5deg)");
      CHECK(Serialised(Convert<css::computed::Transform, PropertyId::Transform>(u8"perspective(100px)"))
            == "perspective(100px)");
      CHECK(Serialised(Convert<css::computed::Transform, PropertyId::Transform>(u8"matrix(1, 2, 3, 4, 5, 6)"))
            == "matrix(1, 2, 3, 4, 5, 6)");
      CHECK(Serialised(Convert<css::computed::Transform, PropertyId::Transform>(
              u8"matrix3d(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 2)"))
            == "matrix3d(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 2)");
      CHECK(Convert<css::computed::Transform, PropertyId::Transform>(u8"translateZ(1px)").Has3DOperation());
    }

    SECTION("blending")
    {
      auto from = Convert<css::computed::Transform, PropertyId::Transform>(u8"translate(0px) rotate(0deg)");
      auto to = Convert<css::computed::Transform, PropertyId::Transform>(u8"translate(20px) rotate(90deg)");
      CHECK(css::CanBlend(from, to, BlendingContext {}));
      auto blended = css::Blend(from, to, css::lerp::Context {Style, Style, 0.5});
      CHECK(Serialised(blended) == "translate(10px) rotate(45deg)");

      // Different primitives blend as matrices from there on.
      auto mismatched =
        css::Blend(Convert<css::computed::Transform, PropertyId::Transform>(u8"rotate(90deg)"),
                   Convert<css::computed::Transform, PropertyId::Transform>(u8"translate(10px)"),
                   css::lerp::Context {Style, Style, 0});
      CHECK(Serialised(mismatched).starts_with("matrix("));

      auto added = css::Blend(
        from, to, css::lerp::Context {Style, Style, BlendingContext {1, false, CompositeOperation::Add}});
      CHECK(Serialised(added) == "translate(0px) rotate(0deg) translate(20px) rotate(90deg)");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style individual transforms", "[Style][Values][Transforms]")
  {
    SECTION("rotate")
    {
      CHECK(Convert<css::computed::Rotate, PropertyId::Rotate>(u8"none").IsNone());
      CHECK(Serialised(Convert<css::computed::Rotate, PropertyId::Rotate>(u8"45deg")) == "45deg");
      CHECK(Serialised(Convert<css::computed::Rotate, PropertyId::Rotate>(u8"x 90deg")) == "x 90deg");
      CHECK(Serialised(Convert<css::computed::Rotate, PropertyId::Rotate>(u8"1 2 3 10deg")) == "1 2 3 10deg");
      CHECK(Convert<css::computed::Rotate, PropertyId::Rotate>(u8"y 10deg").Is3DOperation());
      auto blended =
        css::Blend(css::computed::Rotate {css::keywords::None {}},
                   Convert<css::computed::Rotate, PropertyId::Rotate>(u8"90deg"), BlendingContext {0.5});
      CHECK(Serialised(blended) == "45deg");
    }

    SECTION("scale")
    {
      CHECK(Convert<css::computed::Scale, PropertyId::Scale>(u8"none").IsNone());
      CHECK(Serialised(Convert<css::computed::Scale, PropertyId::Scale>(u8"2")) == "2");
      CHECK(Serialised(Convert<css::computed::Scale, PropertyId::Scale>(u8"2 3")) == "2 3");
      CHECK(Serialised(Convert<css::computed::Scale, PropertyId::Scale>(u8"50% 1 2")) == "0.5 1 2");
      auto blended =
        css::Blend(Convert<css::computed::Scale, PropertyId::Scale>(u8"1"),
                   Convert<css::computed::Scale, PropertyId::Scale>(u8"3"), BlendingContext {0.5});
      CHECK(Serialised(blended) == "2");
    }

    SECTION("translate")
    {
      CHECK(Convert<css::computed::Translate, PropertyId::Translate>(u8"none").IsNone());
      CHECK(Serialised(Convert<css::computed::Translate, PropertyId::Translate>(u8"10px")) == "10px");
      CHECK(Serialised(Convert<css::computed::Translate, PropertyId::Translate>(u8"10px 20%")) == "10px 20%");
      CHECK(Serialised(Convert<css::computed::Translate, PropertyId::Translate>(u8"10px 20px 30px"))
            == "10px 20px 30px");
      auto translate = Convert<css::computed::Translate, PropertyId::Translate>(u8"10% 5px");
      CHECK(translate.ComputeSizeDependencies().IsWidthDependent);
      TransformationMatrix matrix;
      translate.Apply(matrix, SizeF {200, 100}, css::ZoomFactor {1.0f, 1.0f});
      CHECK(matrix.E() == 20);
      auto blended = css::Blend(Convert<css::computed::Translate, PropertyId::Translate>(u8"0px"),
                                Convert<css::computed::Translate, PropertyId::Translate>(u8"10px 20px"),
                                BlendingContext {0.5});
      CHECK(Serialised(blended) == "5px 10px");
    }

    SECTION("origins")
    {
      using namespace css::literals;
      css::computed::TransformOrigin origin {
        Convert<css::computed::TransformOriginX, PropertyId::TransformOriginX>(u8"left"),
        Convert<css::computed::TransformOriginY, PropertyId::TransformOriginY>(u8"25%"),
        css::computed::TransformOriginZ {5_css_px}};
      CHECK(Serialised(Convert<css::computed::TransformOriginZ, PropertyId::TransformOriginZ>(u8"2em"))
            == "32px");
      CHECK(origin.XY() == css::computed::TransformOriginXY {origin.X, origin.Y});
      CHECK(Serialised(origin) == "0% 25% 5px");
      css::computed::PerspectiveOrigin perspectiveOrigin {
        Convert<css::computed::PerspectiveOriginX, PropertyId::PerspectiveOriginX>(u8"right"),
        Convert<css::computed::PerspectiveOriginY, PropertyId::PerspectiveOriginY>(u8"10px")};
      CHECK(Serialised(perspectiveOrigin) == "100% 10px");
    }

    SECTION("perspective")
    {
      CHECK(Convert<css::computed::Perspective, PropertyId::Perspective>(u8"none").IsNone());
      auto perspective = Convert<css::computed::Perspective, PropertyId::Perspective>(u8"100px");
      CHECK(perspective.IsLength());
      CHECK(perspective.UsedPerspective(css::ZoomFactor {1.0f, 1.0f}) == 100);
      CHECK(perspective.UsedPerspective(css::ZoomFactor {2.0f, 1.0f}) == 200);
      CHECK(Serialised(perspective) == "100px");
      CHECK(Serialised(Convert<css::computed::Perspective, PropertyId::Perspective>(u8"2em")) == "32px");
      // Out-of-range calculations are clamped.
      CHECK(Serialised(Convert<css::computed::Perspective, PropertyId::Perspective>(u8"calc(1px - 1em)"))
            == "0px");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style transform functions' text", "[Style][Values][Transforms]")
  {
    auto text = [&](utf8_stringview specified)
    {
      return Serialised(Convert<css::computed::Transform, PropertyId::Transform>(specified));
    };

    for (const char8_t *functions : {u8"translate(1px, 50%)",
                                     u8"translate(1px)",
                                     u8"translateX(10%)",
                                     u8"translateY(2px)",
                                     u8"translateZ(3px)",
                                     u8"scale(2)",
                                     u8"scale(2, 3)",
                                     u8"scaleX(2)",
                                     u8"scaleY(0.5)",
                                     u8"scaleZ(4)",
                                     u8"scale3d(1, 2, 3)",
                                     u8"rotate(10deg)",
                                     u8"rotateX(10deg)",
                                     u8"rotateY(20deg)",
                                     u8"rotateZ(30deg)",
                                     u8"rotate3d(1, 2, 3, 40deg)",
                                     u8"skew(10deg)",
                                     u8"skew(10deg, 20deg)",
                                     u8"skewX(10deg)",
                                     u8"skewY(20deg)",
                                     u8"perspective(100px)",
                                     u8"perspective(none)",
                                     u8"matrix(1, 2, 3, 4, 5, 6)",
                                     u8"matrix3d(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16)"})
    {
      CHECK(text(functions) == reinterpret_cast<const char *>(functions));
    }

    // A zero percentage is a zero length, and a zero y is left out.
    CHECK(text(u8"translate(0%, 0px)") == "translate(0px)");
    CHECK(text(u8"translate(1px, 0%)") == "translate(1px)");
  }
}
