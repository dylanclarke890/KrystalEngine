#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageOutset.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageSlice.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageWidth.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/ZIndex.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridTemplateList.hpp"
#include "Krystal.Web/CSS/Inline/Computed/LineHeight.hpp"
#include "Krystal.Web/CSS/Inline/Computed/VerticalAlign.hpp"
#include "Krystal.Web/CSS/Masking/Computed/Clip.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderOutset.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderSlice.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderWidth.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarColor.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE("Css blending: member by member", "[Css][Blending]")
  {
    using Size = css::SpaceSeparated<css::WidthAndHeight<css::computed::Number<>>>;
    const Size from {css::computed::Number<> {0}, css::computed::Number<> {10}};
    const Size to {css::computed::Number<> {4}, css::computed::Number<> {20}};

    CHECK(css::EqualsForBlending(from, from));
    CHECK_FALSE(css::EqualsForBlending(from, to));
    CHECK(css::CanBlend(from, to));
    CHECK_FALSE(css::RequiresInterpolationForAccumulativeIteration(from, to));

    auto blended = css::Blend(from, to, BlendingContext(0.5));
    CHECK(blended->Width() == css::computed::Number<> {2});
    CHECK(blended->Height() == css::computed::Number<> {15});

    const Maybe<css::computed::Number<>> none;
    const Maybe<css::computed::Number<>> some {css::computed::Number<> {1}};
    CHECK(css::EqualsForBlending(none, none));
    CHECK_FALSE(css::CanBlend(none, some));
    CHECK(css::Blend(some, Maybe<css::computed::Number<>> {css::computed::Number<> {3}}, BlendingContext(0.5))
          == css::computed::Number<> {2});

    using Choice = Variant<css::computed::Number<>, css::computed::Percentage<>>;
    CHECK(css::CanBlend(Choice {css::computed::Number<> {0}}, Choice {css::computed::Number<> {2}}));
    CHECK_FALSE(
      css::CanBlend(Choice {css::computed::Number<> {0}}, Choice {css::computed::Percentage<> {2}}));
    CHECK(css::Blend(Choice {css::computed::Number<> {0}}, Choice {css::computed::Number<> {2}},
                     BlendingContext(0.5))
          == Choice {css::computed::Number<> {1}});

    const css::CommaSeparated<SmallList<css::computed::Number<>, 0>> listFrom {css::computed::Number<> {0},
                                                                               css::computed::Number<> {2}};
    const css::CommaSeparated<SmallList<css::computed::Number<>, 0>> listTo {css::computed::Number<> {2},
                                                                             css::computed::Number<> {6}};
    auto blendedList = css::Blend(listFrom, listTo, BlendingContext(0.5));
    REQUIRE(blendedList.size() == 2);
    CHECK(blendedList[0] == css::computed::Number<> {1});
    CHECK(blendedList[1] == css::computed::Number<> {4});
    CHECK_FALSE(css::CanBlend(
      listFrom, css::CommaSeparated<SmallList<css::computed::Number<>, 0>> {css::computed::Number<> {1}}));

    CHECK(css::Blend(css::keywords::Auto {}, css::keywords::Auto {}, BlendingContext(0.5))
          == css::keywords::Auto {});
  }

  // The ends are what's computed, whether or not the type could blend them.
  TEST_CASE_METHOD(BuilderFixture, "Css blending: discrete", "[Css][Blending]")
  {
    auto check = [&]<typename TComputed>(const TComputed &from, const TComputed &to)
    {
      CHECK_FALSE(css::CanBlend(from, to, css::lerp::Context {Style, Style}));
      CHECK((css::Blend(from, to, css::lerp::Context {Style, Style, BlendingContext {0, true}}) == from));
      CHECK((css::Blend(from, to, css::lerp::Context {Style, Style, BlendingContext {1, true}}) == to));
    };

    check(Convert<css::computed::ZIndex, PropertyId::ZIndex>(u8"auto"),
          Convert<css::computed::ZIndex, PropertyId::ZIndex>(u8"3"));
    check(Convert<css::computed::PreferredSize, PropertyId::Width>(u8"auto"),
          Convert<css::computed::PreferredSize, PropertyId::Width>(u8"10px"));
    check(Convert<css::computed::LineHeight, PropertyId::LineHeight>(u8"normal"),
          Convert<css::computed::LineHeight, PropertyId::LineHeight>(u8"20px"));
    check(Convert<css::computed::VerticalAlign, PropertyId::VerticalAlign>(u8"top"),
          Convert<css::computed::VerticalAlign, PropertyId::VerticalAlign>(u8"4px"));
    check(Convert<css::computed::ScrollbarColor, PropertyId::ScrollbarColor>(u8"auto"),
          Convert<css::computed::ScrollbarColor, PropertyId::ScrollbarColor>(u8"red blue"));
    check(Convert<css::computed::Clip, PropertyId::Clip>(u8"auto"),
          Convert<css::computed::Clip, PropertyId::Clip>(u8"rect(1px, 2px, 3px, 4px)"));
    check(Convert<css::computed::GridTemplateList, PropertyId::GridTemplateColumns>(u8"10px"),
          Convert<css::computed::GridTemplateList, PropertyId::GridTemplateColumns>(u8"10px 20px"));
  }

  // Accumulating iterations interpolate first if any edge has to, not only if they all do.
  TEST_CASE_METHOD(BuilderFixture, "Css blending: accumulating edges", "[Css][Blending]")
  {
    auto check = [&]<typename TComputed>(const TComputed &from, const TComputed &oneDiffers)
    {
      CHECK_FALSE(css::RequiresInterpolationForAccumulativeIteration(from, from));
      CHECK(css::RequiresInterpolationForAccumulativeIteration(from, oneDiffers));
    };

    check(Convert<css::computed::BorderImageOutset, PropertyId::BorderImageOutset>(u8"1 2 3 4"),
          Convert<css::computed::BorderImageOutset, PropertyId::BorderImageOutset>(u8"1 2 3px 4"));
    check(Convert<css::computed::BorderImageSlice, PropertyId::BorderImageSlice>(u8"1 2 3 4"),
          Convert<css::computed::BorderImageSlice, PropertyId::BorderImageSlice>(u8"1 2 3% 4"));
    check(Convert<css::computed::BorderImageWidth, PropertyId::BorderImageWidth>(u8"1 2 3 4"),
          Convert<css::computed::BorderImageWidth, PropertyId::BorderImageWidth>(u8"1 2 3px 4"));
    check(Convert<css::computed::MaskBorderOutset, PropertyId::MaskBorderOutset>(u8"1 2 3 4"),
          Convert<css::computed::MaskBorderOutset, PropertyId::MaskBorderOutset>(u8"1 2 3px 4"));
    check(Convert<css::computed::MaskBorderSlice, PropertyId::MaskBorderSlice>(u8"1 2 3 4"),
          Convert<css::computed::MaskBorderSlice, PropertyId::MaskBorderSlice>(u8"1 2 3% 4"));
    check(Convert<css::computed::MaskBorderWidth, PropertyId::MaskBorderWidth>(u8"1 2 3 4"),
          Convert<css::computed::MaskBorderWidth, PropertyId::MaskBorderWidth>(u8"1 2 3px 4"));
    check(Convert<css::computed::Clip, PropertyId::Clip>(u8"rect(1px, 2px, 3px, 4px)"),
          Convert<css::computed::Clip, PropertyId::Clip>(u8"rect(1px, 2px, auto, 4px)"));
  }

  TEST_CASE_METHOD(BuilderFixture, "Css blending: the context reaches members", "[Css][Blending]")
  {
    auto red = ComputedStyle::Create();
    red.SetColor(Colour {SRGBA<uint8> {255, 0, 0}});
    auto blue = ComputedStyle::Create();
    blue.SetColor(Colour {SRGBA<uint8> {0, 0, 255}});

    // `currentcolor` is each style's own.
    using Pair = css::SpaceSeparated<Tuple<css::computed::Color, Maybe<css::computed::Color>>>;
    const Pair current {css::computed::Color {}, css::computed::Color {}};
    const Pair blues {css::computed::Color {Colour {SRGBA<uint8> {0, 0, 255}}},
                      css::computed::Color {Colour {SRGBA<uint8> {0, 0, 255}}}};
    CHECK(css::EqualsForBlending(current, blues, css::lerp::Context {blue, red}));
    CHECK_FALSE(css::EqualsForBlending(current, blues, css::lerp::Context {red, blue}));
    CHECK(css::Blend(current, blues, css::lerp::Context {blue, red, 0.5}) == blues);
  }
}
