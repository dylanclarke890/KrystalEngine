#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/RepeatStyle.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Extractor/ComputedStyleExtractor.hpp"
#include "Krystal.Web/CSS/Masking/Computed/Clip.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorder.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskLayers.hpp"
#include "Krystal.Web/CSS/Masking/Specified/ClipPath.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Painting/Effects/TransformOperationData.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style clip", "[Style][Values][Masking]")
  {
    CHECK(Convert<css::computed::Clip, PropertyId::Clip>(u8"auto").IsAuto());

    auto rect = Convert<css::computed::Clip, PropertyId::Clip>(u8"rect(1px, auto, 3px, 4px)");
    REQUIRE(rect.IsRect());
    CHECK(Serialised(rect) == "rect(1px, auto, 3px, 4px)");

    // A rect whose edges are all `auto` is `auto`.
    CHECK(Serialised(Convert<css::computed::Clip, PropertyId::Clip>(u8"rect(auto, auto, auto, auto)"))
          == "auto");

    SECTION("blending")
    {
      auto from = Convert<css::computed::Clip, PropertyId::Clip>(u8"rect(0px, 10px, 20px, 0px)");
      auto to = Convert<css::computed::Clip, PropertyId::Clip>(u8"rect(10px, 30px, 40px, 20px)");
      CHECK(css::CanBlend(from, to));
      CHECK(Serialised(css::Blend(from, to, BlendingContext {0.5})) == "rect(5px, 20px, 30px, 10px)");

      // An `auto` edge on one side blends discretely.
      auto withAuto = Convert<css::computed::Clip, PropertyId::Clip>(u8"rect(auto, 30px, 40px, 20px)");
      CHECK_FALSE(css::CanBlend(from, withAuto));
      CHECK(css::RequiresInterpolationForAccumulativeIteration(from, withAuto));
      CHECK_FALSE(css::CanBlend(from, css::computed::Clip {css::keywords::Auto {}}));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style clip-path", "[Style][Values][Masking]")
  {
    CHECK(Convert<css::computed::ClipPath, PropertyId::ClipPath>(u8"none").IsNone());

    SECTION("The text of the computed value parses into the same value")
    {
      for (utf8_stringview specified : {u8"none", u8"url(#a)", u8"padding-box", u8"circle(10px)",
                                        u8"circle(10px) content-box", u8"inset(1px) view-box"})
      {
        auto computed = Convert<css::computed::ClipPath, PropertyId::ClipPath>(specified);
        auto text = css::Serialise(computed, Style);
        CHECK(Convert<css::computed::ClipPath, PropertyId::ClipPath>(text) == computed);
      }
    }

    auto box = Convert<css::computed::ClipPath, PropertyId::ClipPath>(u8"padding-box");
    CHECK(box.IsBox());
    CHECK(Serialised(box) == "padding-box");
    REQUIRE(box.TryBox());
    CHECK(box.TryBox()->ReferenceBox() == css::computed::GeometryBox::PaddingBox);

    auto shape =
      Convert<css::computed::ClipPath, PropertyId::ClipPath>(u8"circle(10px at 20px 30px) content-box");
    REQUIRE(shape.IsBasicShape());
    CHECK(Serialised(shape) == "circle(10px at 20px 30px) content-box");
    CHECK(shape.HoldsAlternative<css::computed::BasicShapePath>());
    CHECK_FALSE(shape.HoldsAlternative<css::computed::BoxPath>());

    // A basic shape without a motion path is resolved against the bounding box.
    auto path = TryPath(shape, TransformOperationData {RectF {0, 0, 100, 100}});
    REQUIRE(path);
    CHECK(path->BoundingRect() == RectF {10, 20, 20, 20});

    // `path()` is allowed here, unlike `shape-outside`.
    auto svgPath = Convert<css::computed::ClipPath, PropertyId::ClipPath>(u8"path('M 10 10 h 30 v 40 Z')");
    REQUIRE(svgPath.IsBasicShape());
    CHECK(Serialised(svgPath) == "path(\"M 10 10 h 30 v 40 Z\")");
    CHECK(TryPath(svgPath, TransformOperationData {RectF {0, 0, 100, 100}}).value().BoundingRect()
          == RectF {10, 10, 30, 40});

    auto reference = Convert<css::computed::ClipPath, PropertyId::ClipPath>(u8"url(#clip)");
    REQUIRE(reference.IsReference());
    CHECK(reference.TryReference().value().Fragment().View() == u8"clip");
    // Without SVG geometry the reference has no path yet.
    CHECK_FALSE(TryPath(reference, TransformOperationData {RectF {0, 0, 100, 100}}));

    // Copies share the operation; equality compares the operations.
    auto copy = shape;
    CHECK(copy == shape);
    CHECK(Convert<css::computed::ClipPath, PropertyId::ClipPath>(u8"circle(10px at 20px 30px) content-box")
          == shape);
    CHECK_FALSE(shape == box);

    SECTION("blending")
    {
      auto from = Convert<css::computed::ClipPath, PropertyId::ClipPath>(u8"inset(0px)");
      auto to = Convert<css::computed::ClipPath, PropertyId::ClipPath>(u8"inset(20px)");
      CHECK(css::CanBlend(from, to));
      CHECK(Serialised(css::Blend(from, to, BlendingContext {0.5})) == "inset(10px)");
      CHECK_FALSE(css::CanBlend(from, box));
      CHECK_FALSE(css::CanBlend(from, css::computed::ClipPath {css::keywords::None {}}));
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

    CHECK(Serialised(Convert<css::computed::MaskBorderSlice, PropertyId::MaskBorderSlice>(u8"10 20% fill"))
          == "10 20% fill");
    CHECK(Serialised(Convert<css::computed::MaskBorderWidth, PropertyId::MaskBorderWidth>(u8"1px 2"))
          == "1px 2");
    CHECK(Serialised(Convert<css::computed::MaskBorderOutset, PropertyId::MaskBorderOutset>(u8"1px 2"))
          == "1px 2");
    CHECK(Serialised(Convert<css::computed::MaskBorderRepeat, PropertyId::MaskBorderRepeat>(u8"round space"))
          == "round space");

    auto slice = Convert<css::computed::MaskBorderSlice, PropertyId::MaskBorderSlice>(u8"10");
    CHECK(Serialised(slice) == "10");
    auto width = Convert<css::computed::MaskBorderWidth, PropertyId::MaskBorderWidth>(u8"auto");
    CHECK(Serialised(width) == "auto");

    SECTION("blending")
    {
      auto from = Convert<css::computed::MaskBorderWidth, PropertyId::MaskBorderWidth>(u8"0px");
      auto to = Convert<css::computed::MaskBorderWidth, PropertyId::MaskBorderWidth>(u8"10px");
      CHECK(css::CanBlend(from, to));
      CHECK(Serialised(css::Blend(from, to, BlendingContext {0.5})) == "5px");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style mask layers", "[Style][Values][Masking]")
  {
    css::computed::MaskLayer layer;
    CHECK(layer.IsInitial());
    CHECK(layer.GetOrigin() == css::computed::FillBox::BorderBox);
    CHECK(layer.GetClip() == css::computed::FillBox::BorderBox);
    CHECK(layer.GetComposite() == css::computed::MaskComposite::Add);
    CHECK(layer.GetMaskMode() == css::computed::MaskMode::MatchSource);
    CHECK(layer.GetRepeat() == css::computed::FillRepeat::Repeat);
    CHECK(layer.GetSize() == css::computed::MaskLayer::InitialSize());
    CHECK(css::computed::MaskLayer::GetAttachment() == css::computed::FillAttachment::ScrollBackground);
    CHECK(css::computed::MaskLayer::GetBlendMode() == css::computed::MixBlendMode::Normal);

    layer.SetComposite(css::computed::MaskComposite::Intersect);
    layer.SetMaskMode(css::computed::MaskMode::Luminance);
    CHECK(layer.GetComposite() == css::computed::MaskComposite::Intersect);
    CHECK(layer.IsCompositeSet());
    CHECK(layer.GetMaskMode() == css::computed::MaskMode::Luminance);

    CHECK_FALSE(layer == css::computed::MaskLayer {});
    CHECK(css::computed::MaskLayer::Clone(layer) == layer);

    css::computed::MaskLayers layers {css::computed::MaskLayer {}, css::computed::MaskLayer {}};
    layers.PrepareForUse();
    CHECK(layers[0].IsInitial());

    // Each longhand serialises its keywords, and the lists coordinate with mask-image's.
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { mask-image: linear-gradient(black, black), none, linear-gradient(red, red);
           mask-composite: subtract, exclude; mask-mode: luminance; mask-clip: content-box, no-clip }
    </style><div id=a></div>)"};
    ComputedStyleExtractor extractor {&fixture.ById(u8"a")};
    auto computed = [&](PropertyId property)
    {
      return ToNarrow(extractor.PropertyValueSerialisation(property));
    };
    CHECK(computed(PropertyId::MaskComposite) == "subtract, exclude, subtract");
    CHECK(computed(PropertyId::MaskMode) == "luminance, luminance, luminance");
    CHECK(computed(PropertyId::MaskClip) == "content-box, no-clip, content-box");
    CHECK(computed(PropertyId::MaskOrigin) == "border-box, border-box, border-box");

    // Boxes that only a mask layer has.
    ResolverFixture boxes {u8R"(<!DOCTYPE html><style>
      #a { mask: linear-gradient(black, black) fill-box stroke-box, none view-box }
    </style><div id=a></div>)"};
    ComputedStyleExtractor boxExtractor {&boxes.ById(u8"a")};
    CHECK(ToNarrow(boxExtractor.PropertyValueSerialisation(PropertyId::MaskOrigin)) == "fill-box, view-box");
    CHECK(ToNarrow(boxExtractor.PropertyValueSerialisation(PropertyId::MaskClip)) == "stroke-box, view-box");
  }
}
