#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ColorTestUtils.hpp"
#include "Krystal.Web.Tests/Css/PositionTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Gradient.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using LP = css::specified::LengthPercentage<>;
    using NLP = css::specified::LengthPercentage<NonNegative>;
    using Method = specified::GradientColorInterpolationMethod;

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
      return {css::specified::GradientLinearColorStop {.Color = ColorKeyword(ValueId::Red), .Position = {}},
              css::specified::GradientLinearColorStop {.Color = ColorKeyword(ValueId::Blue), .Position = {}}};
    }

    css::specified::GradientAngularColorStopList AngularRedBlue()
    {
      return {
        css::specified::GradientAngularColorStop {.Color = ColorKeyword(ValueId::Red), .Position = {}},
        css::specified::GradientAngularColorStop {.Color = ColorKeyword(ValueId::Blue), .Position = {}}};
    }

    css::specified::Gradient Linear(css::specified::LinearGradient::GradientLineType line,
                                    Method method = Standard(),
                                    css::specified::GradientLinearColorStopList stops = RedBlue())
    {
      return FunctionNotation<ValueId::LinearGradient, css::specified::LinearGradient> {
        css::specified::LinearGradient {
          .ColourInterpolationMethod = method, .GradientLine = krys::move(line), .Stops = krys::move(stops)}};
    }

    css::specified::Gradient Radial(css::specified::RadialGradient::GradientBoxType box,
                                    Method method = Standard())
    {
      return FunctionNotation<ValueId::RadialGradient, css::specified::RadialGradient> {
        css::specified::RadialGradient {
          .ColourInterpolationMethod = method, .GradientBox = krys::move(box), .Stops = RedBlue()}};
    }

    css::specified::Gradient Conic(css::specified::ConicGradient::GradientBoxType box,
                                   Method method = Standard())
    {
      return FunctionNotation<ValueId::ConicGradient, css::specified::ConicGradient> {
        css::specified::ConicGradient {
          .ColourInterpolationMethod = method, .GradientBox = krys::move(box), .Stops = AngularRedBlue()}};
    }
  }

  TEST_CASE("Gradient(Serialise linear)", "[CSS][Images][Gradient]")
  {
    // `to bottom` and `180deg` are the default direction.
    CHECK(SerialiseForTest(Linear(css::specified::Vertical {keywords::Bottom {}}))
          == u8"linear-gradient(red, blue)");
    CHECK(SerialiseForTest(Linear(css::specified::Angle<> {180_css_deg})) == u8"linear-gradient(red, blue)");
    CHECK(SerialiseForTest(Linear(css::specified::Angle<> {90_css_deg}))
          == u8"linear-gradient(90deg, red, blue)");
    CHECK(SerialiseForTest(Linear(css::specified::Vertical {keywords::Top {}}))
          == u8"linear-gradient(to top, red, blue)");
    CHECK(SerialiseForTest(Linear(css::specified::Horizontal {keywords::Left {}}))
          == u8"linear-gradient(to left, red, blue)");
    CHECK(SerialiseForTest(Linear(SpaceSeparatedTuple<css::specified::Horizontal, css::specified::Vertical> {
            keywords::Right {}, keywords::Top {}}))
          == u8"linear-gradient(to right top, red, blue)");

    // The interpolation method is only written when it isn't the default.
    CHECK(SerialiseForTest(
            Linear(css::specified::Vertical {keywords::Bottom {}},
                   Standard({ColourInterpolationMethod::SRGB {}, AlphaPremultiplication::Premultiplied})))
          == u8"linear-gradient(in srgb, red, blue)");
    CHECK(SerialiseForTest(Linear(css::specified::Angle<> {90_css_deg},
                                  Standard({ColourInterpolationMethod::HSL {HueInterpolationMethod::Longer},
                                            AlphaPremultiplication::Premultiplied})))
          == u8"linear-gradient(90deg in hsl longer hue, red, blue)");
    CHECK(SerialiseForTest(Linear(css::specified::Vertical {keywords::Bottom {}}, Legacy()))
          == u8"linear-gradient(red, blue)");
    CHECK(SerialiseForTest(Linear(
            css::specified::Vertical {keywords::Bottom {}},
            Method {.Method = {ColourInterpolationMethod::OKLab {}, AlphaPremultiplication::Premultiplied},
                    .DefaultMethod = Method::Default::SRGB}))
          == u8"linear-gradient(in oklab, red, blue)");

    // Stops: colour and position, colour only, and a position-only colour hint.
    CHECK(SerialiseForTest(Linear(
            css::specified::Vertical {keywords::Bottom {}}, Standard(),
            {css::specified::GradientLinearColorStop {.Color = ColorKeyword(ValueId::Red),
                                                      .Position = LP {10_css_percentage}},
             css::specified::GradientLinearColorStop {.Color = {}, .Position = LP {50_css_percentage}},
             css::specified::GradientLinearColorStop {.Color = ColorKeyword(ValueId::Blue), .Position = {}}}))
          == u8"linear-gradient(red 10%, 50%, blue)");

    CHECK(SerialiseForTest(css::specified::Gradient {
            FunctionNotation<ValueId::RepeatingLinearGradient, css::specified::LinearGradient> {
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
    CHECK(SerialiseForTest(
            Radial(Ellipse {.Size = css::specified::RadialGradient::Extent {keywords::FarthestCorner {}}}))
          == u8"radial-gradient(red, blue)");
    CHECK(SerialiseForTest(
            Radial(Ellipse {.Size = css::specified::RadialGradient::Extent {keywords::FarthestCorner {}},
                            .Position = CentrePosition()}))
          == u8"radial-gradient(red, blue)");
    CHECK(SerialiseForTest(
            Radial(Ellipse {.Size = css::specified::RadialGradient::Extent {keywords::ClosestSide {}}}))
          == u8"radial-gradient(closest-side, red, blue)");
    CHECK(SerialiseForTest(Radial(Ellipse {
            .Size = Ellipse::SizeType {NLP {10_css_px}, NLP {20_css_percentage}}, .Position = LeftTop()}))
          == u8"radial-gradient(10px 20% at left top, red, blue)");
    CHECK(
      SerialiseForTest(Radial(Ellipse {
        .Size = css::specified::RadialGradient::Extent {keywords::FarthestCorner {}}, .Position = LeftTop()}))
      == u8"radial-gradient(at left top, red, blue)");

    CHECK(SerialiseForTest(
            Radial(Circle {.Size = css::specified::RadialGradient::Extent {keywords::FarthestCorner {}}}))
          == u8"radial-gradient(circle, red, blue)");
    CHECK(
      SerialiseForTest(Radial(Circle {
        .Size = css::specified::RadialGradient::Extent {keywords::ClosestSide {}}, .Position = LeftTop()}))
      == u8"radial-gradient(circle closest-side at left top, red, blue)");
    CHECK(SerialiseForTest(Radial(Circle {.Size = Circle::Length {10_css_px}, .Position = CentrePosition()}))
          == u8"radial-gradient(10px, red, blue)");

    CHECK(SerialiseForTest(
            Radial(Ellipse {.Size = css::specified::RadialGradient::Extent {keywords::FarthestCorner {}}},
                   Standard({ColourInterpolationMethod::SRGB {}, AlphaPremultiplication::Premultiplied})))
          == u8"radial-gradient(in srgb, red, blue)");
    CHECK(SerialiseForTest(
            Radial(Circle {.Size = css::specified::RadialGradient::Extent {keywords::FarthestCorner {}}},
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
            FunctionNotation<ValueId::RepeatingConicGradient, css::specified::ConicGradient> {
              css::specified::ConicGradient {
                .ColourInterpolationMethod = Standard(),
                .GradientBox = {},
                .Stops = {css::specified::GradientAngularColorStop {
                            .Color = ColorKeyword(ValueId::Red),
                            .Position = css::specified::AnglePercentage<> {10_css_deg}},
                          css::specified::GradientAngularColorStop {
                            .Color = ColorKeyword(ValueId::Blue),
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
            FunctionNotation<ValueId::RepeatingLinearGradient, css::specified::LinearGradient> {
              css::specified::LinearGradient {.ColourInterpolationMethod = Standard(),
                                              .GradientLine = css::specified::Angle<> {90_css_deg},
                                              .Stops = RedBlue()}}});
    CHECK(Conic({.Position = LeftTop()}) != Conic({.Position = CentrePosition()}));
  }

  TEST_CASE("Gradient(Dependencies and visitation)", "[CSS][Images][Gradient]")
  {
    CHECK(CollectComputedStyleDependencies(Linear(css::specified::Angle<> {90_css_deg})).Properties.empty());
    CHECK(CollectComputedStyleDependencies(
            Linear(css::specified::Vertical {keywords::Bottom {}}, Standard(),
                   {css::specified::GradientLinearColorStop {.Color = ColorKeyword(ValueId::Red),
                                                             .Position = LP {1_css_em}},
                    css::specified::GradientLinearColorStop {.Color = ColorKeyword(ValueId::Blue),
                                                             .Position = {}}}))
            .Properties
          == List<PropertyId> {PropertyId::FontSize});
    CHECK(
      CollectComputedStyleDependencies(Radial(css::specified::RadialGradient::Circle {
                                         .Size = css::specified::RadialGradient::Circle::Length {2_css_em}}))
        .Properties
      == List<PropertyId> {PropertyId::FontSize});

    size_t visited = 0;
    Func<IterationStatus(Value &)> visitor = [&](Value &)
    {
      ++visited;
      return IterationStatus::Continue;
    };

    // Raw numerics and keyword colours have no child values.
    CHECK(VisitValueChildren(visitor, Linear(css::specified::Angle<> {90_css_deg}))
          == IterationStatus::Continue);
    CHECK(VisitValueChildren(visitor, Conic({.Position = LeftTop()})) == IterationStatus::Continue);
    CHECK(visited == 0);
  }
}
