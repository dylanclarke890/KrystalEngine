#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Masking/Computed/Clip.hpp"
#include "Krystal.Web/Css/Modules/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/Css/Modules/Masking/Computed/MaskBorder.hpp"
#include "Krystal.Web/Css/Modules/Masking/Computed/MaskLayers.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/ClipPath.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Rendering/TransformOperationData.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style clip", "[Style][Values][Masking]")
  {
    CHECK(Convert<css::computed::Clip>(PropertyId::Clip, u8"auto").IsAuto());

    auto rect = Convert<css::computed::Clip>(PropertyId::Clip, u8"rect(1px, auto, 3px, 4px)");
    REQUIRE(rect.IsRect());
    CHECK(Serialised(rect) == "rect(1px, auto, 3px, 4px)");

    // A rect whose edges are all `auto` is `auto`.
    CHECK(Serialised(Convert<css::computed::Clip>(PropertyId::Clip, u8"rect(auto, auto, auto, auto)"))
          == "auto");

    SECTION("blending")
    {
      auto from = Convert<css::computed::Clip>(PropertyId::Clip, u8"rect(0px, 10px, 20px, 0px)");
      auto to = Convert<css::computed::Clip>(PropertyId::Clip, u8"rect(10px, 30px, 40px, 20px)");
      CHECK(Blending<css::computed::Clip> {}.CanBlend(from, to));
      CHECK(Serialised(Blending<css::computed::Clip> {}.Blend(from, to, BlendingContext {0.5}))
            == "rect(5px, 20px, 30px, 10px)");

      // An `auto` edge on one side blends discretely.
      auto withAuto = Convert<css::computed::Clip>(PropertyId::Clip, u8"rect(auto, 30px, 40px, 20px)");
      CHECK_FALSE(Blending<css::computed::Clip> {}.CanBlend(from, withAuto));
      CHECK(Blending<css::computed::Clip> {}.RequiresInterpolationForAccumulativeIteration(from, withAuto)
            == false);
      CHECK_FALSE(
        Blending<css::computed::Clip> {}.CanBlend(from, css::computed::Clip {css::keywords::Auto {}}));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style clip-path", "[Style][Values][Masking]")
  {
    CHECK(Convert<css::computed::ClipPath>(PropertyId::ClipPath, u8"none").IsNone());

    SECTION("The value getComputedStyle creates is typed, and converts back to the same value")
    {
      for (utf8_stringview text : {u8"none", u8"url(#a)", u8"padding-box", u8"circle(10px)",
                                   u8"circle(10px) content-box", u8"inset(1px) view-box"})
      {
        auto computed = Convert<css::computed::ClipPath>(PropertyId::ClipPath, text);
        auto created = CreateCSSValue(css::ValuePool::MainThreadPool(), Style, computed);
        REQUIRE(Is<css::TypedValue<css::specified::ClipPath>>(*created));
        CHECK(css::tests::CssText(*created) == Serialised(computed));
        CHECK(Serialised(ConvertCSSValueToStyle<css::computed::ClipPath>(*State, *created))
              == Serialised(computed));
      }
    }

    auto box = Convert<css::computed::ClipPath>(PropertyId::ClipPath, u8"padding-box");
    CHECK(box.IsBox());
    CHECK(Serialised(box) == "padding-box");
    REQUIRE(box.TryBox());
    CHECK(box.TryBox()->ReferenceBox() == CSSBoxType::PaddingBox);

    auto shape =
      Convert<css::computed::ClipPath>(PropertyId::ClipPath, u8"circle(10px at 20px 30px) content-box");
    REQUIRE(shape.IsBasicShape());
    CHECK(Serialised(shape) == "circle(10px at 20px 30px) content-box");
    CHECK(Created(shape) == "circle(10px at 20px 30px) content-box");
    CHECK(shape.HoldsAlternative<css::computed::BasicShapePath>());
    CHECK_FALSE(shape.HoldsAlternative<css::computed::BoxPath>());

    // A basic shape without a motion path is resolved against the bounding box.
    auto path = TryPath(shape, TransformOperationData {RectF {0, 0, 100, 100}});
    REQUIRE(path);
    CHECK(path->BoundingRect() == RectF {10, 20, 20, 20});

    // `path()` is allowed here, unlike `shape-outside`.
    auto svgPath = Convert<css::computed::ClipPath>(PropertyId::ClipPath, u8"path('M 10 10 h 30 v 40 Z')");
    REQUIRE(svgPath.IsBasicShape());
    CHECK(Serialised(svgPath) == "path(\"M 10 10 h 30 v 40 Z\")");
    CHECK(TryPath(svgPath, TransformOperationData {RectF {0, 0, 100, 100}}).value().BoundingRect()
          == RectF {10, 10, 30, 40});

    auto reference = Convert<css::computed::ClipPath>(PropertyId::ClipPath, u8"url(#clip)");
    REQUIRE(reference.IsReference());
    CHECK(reference.TryReference().value().Fragment().View() == u8"clip");
    // Without SVG geometry the reference has no path yet.
    CHECK_FALSE(TryPath(reference, TransformOperationData {RectF {0, 0, 100, 100}}));

    // Copies share the operation; equality compares the operations.
    auto copy = shape;
    CHECK(copy == shape);
    CHECK(Convert<css::computed::ClipPath>(PropertyId::ClipPath, u8"circle(10px at 20px 30px) content-box")
          == shape);
    CHECK_FALSE(shape == box);

    SECTION("blending")
    {
      auto from = Convert<css::computed::ClipPath>(PropertyId::ClipPath, u8"inset(0px)");
      auto to = Convert<css::computed::ClipPath>(PropertyId::ClipPath, u8"inset(20px)");
      CHECK(Blending<css::computed::ClipPath> {}.CanBlend(from, to));
      CHECK(Serialised(Blending<css::computed::ClipPath> {}.Blend(from, to, BlendingContext {0.5}))
            == "inset(10px)");
      CHECK_FALSE(Blending<css::computed::ClipPath> {}.CanBlend(from, box));
      CHECK_FALSE(Blending<css::computed::ClipPath> {}.CanBlend(
        from, css::computed::ClipPath {css::keywords::None {}}));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style mask-border", "[Style][Values][Masking]")
  {
    css::computed::MaskBorder initial;
    CHECK(initial.Source.IsNone());
    CHECK(Serialised(initial.Slice) == "0");
    CHECK(Serialised(initial.Width) == "auto");
    CHECK(Serialised(initial.Outset) == "0");
    CHECK(Serialised(initial.Repeat) == "stretch");
    CHECK(Serialised(initial) == "none");

    CHECK(Serialised(Convert<css::computed::MaskBorderSlice>(PropertyId::MaskBorderSlice, u8"10 20% fill"))
          == "10 20% fill");
    CHECK(Serialised(Convert<css::computed::MaskBorderWidth>(PropertyId::MaskBorderWidth, u8"1px 2"))
          == "1px 2");
    CHECK(Serialised(Convert<css::computed::MaskBorderOutset>(PropertyId::MaskBorderOutset, u8"1px 2"))
          == "1px 2");
    CHECK(Serialised(Convert<css::computed::MaskBorderRepeat>(PropertyId::MaskBorderRepeat, u8"round space"))
          == "round space");

    auto slice = Convert<css::computed::MaskBorderSlice>(PropertyId::MaskBorderSlice, u8"10");
    CHECK(Created(slice) == "10");
    auto width = Convert<css::computed::MaskBorderWidth>(PropertyId::MaskBorderWidth, u8"auto");
    CHECK(Created(width) == "auto");

    SECTION("blending")
    {
      auto from = Convert<css::computed::MaskBorderWidth>(PropertyId::MaskBorderWidth, u8"0px");
      auto to = Convert<css::computed::MaskBorderWidth>(PropertyId::MaskBorderWidth, u8"10px");
      CHECK(Blending<css::computed::MaskBorderWidth> {}.CanBlend(from, to));
      CHECK(Serialised(Blending<css::computed::MaskBorderWidth> {}.Blend(from, to, BlendingContext {0.5}))
            == "5px");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style mask layers", "[Style][Values][Masking]")
  {
    css::computed::MaskLayer layer;
    CHECK(layer.IsInitial());
    CHECK(layer.GetOrigin() == css::computed::FillBox::BorderBox);
    CHECK(layer.GetClip() == css::computed::FillBox::BorderBox);
    CHECK(layer.GetComposite() == CompositeOperator::SourceOver);
    CHECK(layer.GetMaskMode() == css::computed::MaskMode::MatchSource);
    CHECK(css::computed::MaskLayer::GetAttachment() == css::computed::FillAttachment::ScrollBackground);
    CHECK(css::computed::MaskLayer::GetBlendMode() == BlendMode::Normal);

    layer.SetComposite(CompositeOperator::SourceIn);
    layer.SetMaskMode(css::computed::MaskMode::Luminance);
    CHECK(layer.GetComposite() == CompositeOperator::SourceIn);
    CHECK(layer.GetMaskMode() == css::computed::MaskMode::Luminance);
    // The last layer ignores its compositing operator.
    CHECK(layer.CompositeForPainting(false) == CompositeOperator::SourceIn);
    CHECK(layer.CompositeForPainting(true) == CompositeOperator::SourceOver);

    CHECK_FALSE(layer == css::computed::MaskLayer {});
    CHECK(css::computed::MaskLayer::Clone(layer) == layer);

    css::computed::MaskLayers layers {css::computed::MaskLayer {}, css::computed::MaskLayer {}};
    layers.PrepareForUse();
    CHECK(layers[0].IsInitial());
  }
}
