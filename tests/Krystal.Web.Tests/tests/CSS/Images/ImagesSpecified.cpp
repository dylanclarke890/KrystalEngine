#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web.Tests/CSS/ColorTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/PositionTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/Images/Specified/Gradient.hpp"
#include "Krystal.Web/CSS/Images/Specified/Image.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using LP = css::specified::LengthPercentage<>;
    using NLP = css::specified::LengthPercentage<NonNegative>;
    using Method = css::GradientColorInterpolationMethod;

    css::specified::Position LeftTop()
    {
      return PositionAt({keywords::Left {}}, {keywords::Top {}});
    }

    Method Standard(ColourInterpolationMethod method = {ColourInterpolationMethod::OKLab {},
                                                        AlphaPremultiplication::Premultiplied})
    {
      return Method {.Method = method, .DefaultMethod = Method::Default::OKLab};
    }

    Method Legacy()
    {
      return Method::LegacyMethod(AlphaPremultiplication::Premultiplied);
    }

    css::specified::GradientLinearColorStopList RedBlue()
    {
      return {
        css::specified::GradientLinearColorStop {.Color = ColorKeyword(KeywordId::Red), .Position = {}},
        css::specified::GradientLinearColorStop {.Color = ColorKeyword(KeywordId::Blue), .Position = {}}};
    }

    css::specified::GradientAngularColorStopList AngularRedBlue()
    {
      return {
        css::specified::GradientAngularColorStop {.Color = ColorKeyword(KeywordId::Red), .Position = {}},
        css::specified::GradientAngularColorStop {.Color = ColorKeyword(KeywordId::Blue), .Position = {}}};
    }

    css::specified::Gradient Linear(css::specified::LinearGradient::GradientLineType line,
                                    Method method = Standard(),
                                    css::specified::GradientLinearColorStopList stops = RedBlue())
    {
      return css::specified::Function<keywords::LinearGradient, css::specified::LinearGradient> {
        css::specified::LinearGradient {
          .ColourInterpolationMethod = method, .GradientLine = krys::move(line), .Stops = krys::move(stops)}};
    }

    css::specified::Gradient Radial(css::specified::RadialGradient::GradientBoxType box,
                                    Method method = Standard())
    {
      return css::specified::Function<keywords::RadialGradient, css::specified::RadialGradient> {
        css::specified::RadialGradient {
          .ColourInterpolationMethod = method, .GradientBox = krys::move(box), .Stops = RedBlue()}};
    }

    css::specified::Gradient Conic(css::specified::ConicGradient::GradientBoxType box,
                                   Method method = Standard())
    {
      return css::specified::Function<keywords::ConicGradient, css::specified::ConicGradient> {
        css::specified::ConicGradient {
          .ColourInterpolationMethod = method, .GradientBox = krys::move(box), .Stops = AngularRedBlue()}};
    }

    css::specified::Image SpecifiedImageAt(utf8_stringview url, CSSOMStringAtom initiatorType = null)
    {
      auto location = *css::specified::CompleteUrl(
        CSSOMString {url}, ParserContext {ParserMode::HTMLStandard, net::Url {u8"https://example.com/"}});
      return css::specified::Image {css::specified::ImageUrl {.Location = krys::move(location),
                                                              .InitiatorType = krys::move(initiatorType)}};
    }
  }

  TEST_CASE("Gradient(Serialise linear)", "[CSS][Images][Gradient]")
  {
    // `to bottom` and `180deg` are the default direction.
    CHECK(SerialiseForTest(Linear(css::VerticalSide::Bottom)) == u8"linear-gradient(red, blue)");
    CHECK(SerialiseForTest(Linear(css::specified::Angle<> {180_css_deg})) == u8"linear-gradient(red, blue)");
    CHECK(SerialiseForTest(Linear(css::specified::Angle<> {90_css_deg}))
          == u8"linear-gradient(90deg, red, blue)");
    CHECK(SerialiseForTest(Linear(css::VerticalSide::Top)) == u8"linear-gradient(to top, red, blue)");
    CHECK(SerialiseForTest(Linear(css::HorizontalSide::Left)) == u8"linear-gradient(to left, red, blue)");
    CHECK(
      SerialiseForTest(Linear(SpaceSeparated<css::specified::Pair<css::HorizontalSide, css::VerticalSide>> {
        css::HorizontalSide::Right, css::VerticalSide::Top}))
      == u8"linear-gradient(to right top, red, blue)");

    // The interpolation method is only written when it isn't the default.
    CHECK(SerialiseForTest(
            Linear(css::VerticalSide::Bottom,
                   Standard({ColourInterpolationMethod::SRGB {}, AlphaPremultiplication::Premultiplied})))
          == u8"linear-gradient(in srgb, red, blue)");
    CHECK(SerialiseForTest(Linear(css::specified::Angle<> {90_css_deg},
                                  Standard({ColourInterpolationMethod::HSL {HueInterpolationMethod::Longer},
                                            AlphaPremultiplication::Premultiplied})))
          == u8"linear-gradient(90deg in hsl longer hue, red, blue)");
    CHECK(SerialiseForTest(Linear(css::VerticalSide::Bottom, Legacy())) == u8"linear-gradient(red, blue)");
    CHECK(SerialiseForTest(Linear(
            css::VerticalSide::Bottom,
            Method {.Method = {ColourInterpolationMethod::OKLab {}, AlphaPremultiplication::Premultiplied},
                    .DefaultMethod = Method::Default::SRGB}))
          == u8"linear-gradient(in oklab, red, blue)");

    // Stops: colour and position, colour only, and a position-only colour hint.
    CHECK(
      SerialiseForTest(Linear(
        css::VerticalSide::Bottom, Standard(),
        {css::specified::GradientLinearColorStop {.Color = ColorKeyword(KeywordId::Red),
                                                  .Position = LP {10_css_percentage}},
         css::specified::GradientLinearColorStop {.Color = {}, .Position = LP {50_css_percentage}},
         css::specified::GradientLinearColorStop {.Color = ColorKeyword(KeywordId::Blue), .Position = {}}}))
      == u8"linear-gradient(red 10%, 50%, blue)");

    CHECK(SerialiseForTest(css::specified::Gradient {
            css::specified::Function<keywords::RepeatingLinearGradient, css::specified::LinearGradient> {
              css::specified::LinearGradient {.ColourInterpolationMethod = Standard(),
                                              .GradientLine = css::specified::Angle<> {45_css_deg},
                                              .Stops = RedBlue()}}})
          == u8"repeating-linear-gradient(45deg, red, blue)");
  }

  TEST_CASE("Gradient(Serialise radial)", "[CSS][Images][Gradient]")
  {
    using Ellipse = css::specified::RadialGradient::Ellipse;
    using Circle = css::specified::RadialGradient::Circle;

    // `farthest-corner` and a centred position are the defaults.
    CHECK(SerialiseForTest(Radial(Ellipse {.Size = css::specified::RadialGradient::Extent::FarthestCorner}))
          == u8"radial-gradient(red, blue)");
    CHECK(SerialiseForTest(Radial(Ellipse {.Size = css::specified::RadialGradient::Extent::FarthestCorner,
                                           .Position = CentrePosition()}))
          == u8"radial-gradient(red, blue)");
    CHECK(SerialiseForTest(Radial(Ellipse {.Size = css::specified::RadialGradient::Extent::ClosestSide}))
          == u8"radial-gradient(closest-side, red, blue)");
    CHECK(SerialiseForTest(Radial(Ellipse {
            .Size = Ellipse::SizeType {NLP {10_css_px}, NLP {20_css_percentage}}, .Position = LeftTop()}))
          == u8"radial-gradient(10px 20% at left top, red, blue)");
    CHECK(SerialiseForTest(Radial(
            Ellipse {.Size = css::specified::RadialGradient::Extent::FarthestCorner, .Position = LeftTop()}))
          == u8"radial-gradient(at left top, red, blue)");

    CHECK(SerialiseForTest(Radial(Circle {.Size = css::specified::RadialGradient::Extent::FarthestCorner}))
          == u8"radial-gradient(circle, red, blue)");
    CHECK(SerialiseForTest(Radial(
            Circle {.Size = css::specified::RadialGradient::Extent::ClosestSide, .Position = LeftTop()}))
          == u8"radial-gradient(circle closest-side at left top, red, blue)");
    CHECK(SerialiseForTest(Radial(Circle {.Size = Circle::Length {10_css_px}, .Position = CentrePosition()}))
          == u8"radial-gradient(10px, red, blue)");

    CHECK(SerialiseForTest(
            Radial(Ellipse {.Size = css::specified::RadialGradient::Extent::FarthestCorner},
                   Standard({ColourInterpolationMethod::SRGB {}, AlphaPremultiplication::Premultiplied})))
          == u8"radial-gradient(in srgb, red, blue)");
    CHECK(SerialiseForTest(
            Radial(Circle {.Size = css::specified::RadialGradient::Extent::FarthestCorner},
                   Standard({ColourInterpolationMethod::SRGB {}, AlphaPremultiplication::Premultiplied})))
          == u8"radial-gradient(circle in srgb, red, blue)");
  }

  TEST_CASE("Gradient(Serialise conic)", "[CSS][Images][Gradient]")
  {
    // A zero angle and a centred position are the defaults.
    CHECK(SerialiseForTest(Conic({})) == u8"conic-gradient(red, blue)");
    CHECK(
      SerialiseForTest(Conic({.Angle = css::specified::Angle<> {0_css_deg}, .Position = CentrePosition()}))
      == u8"conic-gradient(red, blue)");
    CHECK(SerialiseForTest(Conic({.Angle = css::specified::Angle<> {90_css_deg}}))
          == u8"conic-gradient(from 90deg, red, blue)");
    CHECK(SerialiseForTest(Conic({.Position = LeftTop()})) == u8"conic-gradient(at left top, red, blue)");
    CHECK(SerialiseForTest(Conic({.Angle = css::specified::Angle<> {90_css_deg}, .Position = LeftTop()}))
          == u8"conic-gradient(from 90deg at left top, red, blue)");
    CHECK(SerialiseForTest(
            Conic({.Angle = css::specified::Angle<> {90_css_deg}},
                  Standard({ColourInterpolationMethod::SRGB {}, AlphaPremultiplication::Premultiplied})))
          == u8"conic-gradient(from 90deg in srgb, red, blue)");

    CHECK(SerialiseForTest(css::specified::Gradient {
            css::specified::Function<keywords::RepeatingConicGradient, css::specified::ConicGradient> {
              css::specified::ConicGradient {
                .ColourInterpolationMethod = Standard(),
                .GradientBox = {},
                .Stops = {css::specified::GradientAngularColorStop {
                            .Color = ColorKeyword(KeywordId::Red),
                            .Position = css::specified::AnglePercentage<> {10_css_deg}},
                          css::specified::GradientAngularColorStop {
                            .Color = ColorKeyword(KeywordId::Blue),
                            .Position = css::specified::AnglePercentage<> {50_css_percentage}}}}}})
          == u8"repeating-conic-gradient(red 10deg, blue 50%)");
  }

  TEST_CASE("Gradient(Equality)", "[CSS][Images][Gradient]")
  {
    CHECK(Linear(css::specified::Angle<> {90_css_deg}) == Linear(css::specified::Angle<> {90_css_deg}));
    CHECK(Linear(css::specified::Angle<> {90_css_deg}) != Linear(css::specified::Angle<> {45_css_deg}));
    CHECK(Linear(css::specified::Angle<> {90_css_deg})
          != Linear(css::specified::Angle<> {90_css_deg}, Legacy()));
    // Same parameters, different function.
    CHECK(Linear(css::specified::Angle<> {90_css_deg})
          != css::specified::Gradient {
            css::specified::Function<keywords::RepeatingLinearGradient, css::specified::LinearGradient> {
              css::specified::LinearGradient {.ColourInterpolationMethod = Standard(),
                                              .GradientLine = css::specified::Angle<> {90_css_deg},
                                              .Stops = RedBlue()}}});
    CHECK(Conic({.Position = LeftTop()}) != Conic({.Position = CentrePosition()}));
  }

  TEST_CASE("Gradient(Dependencies)", "[CSS][Images][Gradient]")
  {
    CHECK(CollectDependencies(Linear(css::specified::Angle<> {90_css_deg})).Properties.empty());
    CHECK(CollectDependencies(Linear(css::VerticalSide::Bottom, Standard(),
                                     {css::specified::GradientLinearColorStop {
                                        .Color = ColorKeyword(KeywordId::Red), .Position = LP {1_css_em}},
                                      css::specified::GradientLinearColorStop {
                                        .Color = ColorKeyword(KeywordId::Blue), .Position = {}}}))
            .Properties
          == List<PropertyId> {PropertyId::FontSize});
    CHECK(CollectDependencies(Radial(css::specified::RadialGradient::Circle {
                                .Size = css::specified::RadialGradient::Circle::Length {2_css_em}}))
            .Properties
          == List<PropertyId> {PropertyId::FontSize});
  }

  TEST_CASE("Image: a url() or a gradient, serialised and compared as what it holds", "[CSS][Images][Image]")
  {
    auto value = SpecifiedImageAt(u8"images/a.png");
    CHECK(SerialiseForTest(value) == u8"url(\"images/a.png\")");

    // An already-resolved URL is also its text.
    CHECK(SerialiseForTest((css::specified::ImageAtUrl(net::Url {u8"https://example.com/a.png"})))
          == u8"url(\"https://example.com/a.png\")");

    // An image that can't be shown serialises as nothing.
    CHECK(SerialiseForTest((css::specified::Image {css::specified::ImageUrl::Invalid()})).empty());

    // The initiator type isn't compared.
    CHECK(value == SpecifiedImageAt(u8"images/a.png", u8"body"));
    CHECK_FALSE(value == SpecifiedImageAt(u8"images/b.png"));

    auto gradient = css::specified::Image {Linear(css::VerticalSide::Top)};
    CHECK(SerialiseForTest(gradient) == u8"linear-gradient(to top, red, blue)");
    CHECK(gradient == css::specified::Image {Linear(css::VerticalSide::Top)});
    CHECK_FALSE(gradient == css::specified::Image {Linear(css::VerticalSide::Bottom)});
    CHECK_FALSE(gradient == value);
  }
}
