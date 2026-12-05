#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/PositionTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/ShapeFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using LP = css::specified::LengthPercentage<>;

    css::specified::Position ShapeLeftTop()
    {
      return PositionAt({keywords::Left {}}, {keywords::Top {}});
    }

    css::specified::CoordinatePair Coordinates(LP x, LP y)
    {
      return css::specified::CoordinatePair {krys::move(x), krys::move(y)};
    }

    css::specified::ArcCommand
      Arc(Variant<css::specified::ArcCommand::To, css::specified::ArcCommand::By> toBy,
          css::specified::ArcCommand::SizeOfEllipse size, css::specified::ArcSweep sweep = keywords::Ccw {},
          css::specified::ArcSize arcSize = keywords::Small {}, css::specified::Angle<> rotation = 0_css_deg)
    {
      return css::specified::ArcCommand {.ToBy = krys::move(toBy),
                                         .Size = krys::move(size),
                                         .ArcSweep = sweep,
                                         .ArcSize = arcSize,
                                         .Rotation = krys::move(rotation)};
    }

    css::specified::ShapeFunction MakeShape(css::specified::Shape::CommandsType commands,
                                            Maybe<css::specified::FillRule> fillRule = {})
    {
      return css::specified::ShapeFunction {css::specified::Shape {
        .FillRule = krys::move(fillRule), .StartingPoint = ShapeLeftTop(), .Commands = krys::move(commands)}};
    }
  }

  TEST_CASE("ShapeFunction(Serialise move and line)", "[CSS][Shapes][ShapeFunction]")
  {
    CHECK(SerialiseForTest(css::specified::MoveCommand {css::specified::ToPosition {CentrePosition()}})
          == u8"move to center center");
    CHECK(SerialiseForTest(css::specified::MoveCommand {
            css::specified::ByCoordinatePair {Coordinates(LP {1_css_px}, LP {2_css_percentage})}})
          == u8"move by 1px 2%");
    CHECK(SerialiseForTest(css::specified::LineCommand {css::specified::ToPosition {ShapeLeftTop()}})
          == u8"line to left top");
    CHECK(SerialiseForTest(css::specified::LineCommand {
            css::specified::ByCoordinatePair {Coordinates(LP {-1_css_px}, LP {0_css_px})}})
          == u8"line by -1px 0px");
  }

  TEST_CASE("ShapeFunction(Serialise hline and vline)", "[CSS][Shapes][ShapeFunction]")
  {
    CHECK(SerialiseForTest(css::specified::HLineCommand {css::specified::HLineCommand::To {
            css::specified::TwoComponentPositionHorizontal {keywords::XEnd {}}}})
          == u8"hline to x-end");
    CHECK(SerialiseForTest(css::specified::HLineCommand {css::specified::HLineCommand::To {
            css::specified::TwoComponentPositionHorizontal {LP {10_css_px}}}})
          == u8"hline to 10px");
    CHECK(SerialiseForTest(
            css::specified::HLineCommand {css::specified::HLineCommand::By {LP {5_css_percentage}}})
          == u8"hline by 5%");
    CHECK(SerialiseForTest(css::specified::VLineCommand {css::specified::VLineCommand::To {
            css::specified::TwoComponentPositionVertical {keywords::Bottom {}}}})
          == u8"vline to bottom");
    CHECK(SerialiseForTest(css::specified::VLineCommand {css::specified::VLineCommand::By {LP {-5_css_px}}})
          == u8"vline by -5px");
  }

  TEST_CASE("ShapeFunction(Serialise curve and smooth)", "[CSS][Shapes][ShapeFunction]")
  {
    CHECK(SerialiseForTest(css::specified::CurveCommand {css::specified::CurveCommand::To {
            .Offset = CentrePosition(),
            .ControlPoint1 = css::specified::AbsoluteControlPoint {.Offset = ShapeLeftTop()}}})
          == u8"curve to center center with left top");
    CHECK(SerialiseForTest(css::specified::CurveCommand {css::specified::CurveCommand::To {
            .Offset = CentrePosition(),
            .ControlPoint1 =
              css::specified::AbsoluteControlPoint {.Offset = ShapeLeftTop(), .Anchor = keywords::Start {}},
            .ControlPoint2 =
              css::specified::AbsoluteControlPoint {.Offset = CentrePosition(), .Anchor = keywords::End {}}}})
          == u8"curve to center center with left top from start / center center from end");
    CHECK(SerialiseForTest(css::specified::CurveCommand {css::specified::CurveCommand::By {
            .Offset = Coordinates(LP {1_css_px}, LP {2_css_px}),
            .ControlPoint1 =
              css::specified::RelativeControlPoint {.Offset = Coordinates(LP {3_css_px}, LP {4_css_px})},
            .ControlPoint2 =
              css::specified::RelativeControlPoint {.Offset = Coordinates(LP {5_css_px}, LP {6_css_px}),
                                                    .Anchor = keywords::Origin {}}}})
          == u8"curve by 1px 2px with 3px 4px / 5px 6px from origin");

    CHECK(SerialiseForTest(
            css::specified::SmoothCommand {css::specified::SmoothCommand::To {.Offset = ShapeLeftTop()}})
          == u8"smooth to left top");
    CHECK(SerialiseForTest(css::specified::SmoothCommand {css::specified::SmoothCommand::To {
            .Offset = ShapeLeftTop(),
            .ControlPoint = css::specified::AbsoluteControlPoint {.Offset = CentrePosition()}}})
          == u8"smooth to left top with center center");
    CHECK(SerialiseForTest(css::specified::SmoothCommand {css::specified::SmoothCommand::By {
            .Offset = Coordinates(LP {1_css_px}, LP {2_css_px}),
            .ControlPoint =
              css::specified::RelativeControlPoint {.Offset = Coordinates(LP {3_css_px}, LP {4_css_px}),
                                                    .Anchor = keywords::Start {}}}})
          == u8"smooth by 1px 2px with 3px 4px from start");
  }

  TEST_CASE("ShapeFunction(Serialise arc)", "[CSS][Shapes][ShapeFunction]")
  {
    // `ccw`, `small` and a zero rotation are the defaults, so they're omitted.
    CHECK(SerialiseForTest(Arc(css::specified::ArcCommand::To {CentrePosition()}, {LP {10_css_px}}))
          == u8"arc to center center of 10px");
    // Equal radii are written once.
    CHECK(SerialiseForTest(
            Arc(css::specified::ArcCommand::To {CentrePosition()}, {LP {10_css_px}, LP {10_css_px}}))
          == u8"arc to center center of 10px");
    CHECK(SerialiseForTest(Arc(css::specified::ArcCommand::By {Coordinates(LP {1_css_px}, LP {2_css_px})},
                               {LP {10_css_px}, LP {20_css_percentage}}))
          == u8"arc by 1px 2px of 10px 20%");
    CHECK(SerialiseForTest(Arc(css::specified::ArcCommand::To {CentrePosition()}, {LP {10_css_px}},
                               keywords::Cw {}, keywords::Large {}, css::specified::Angle<> {45_css_deg}))
          == u8"arc to center center of 10px cw large rotate 45deg");
    CHECK(SerialiseForTest(Arc(css::specified::ArcCommand::To {CentrePosition()}, {LP {10_css_px}},
                               keywords::Ccw {}, keywords::Large {}))
          == u8"arc to center center of 10px large");
  }

  TEST_CASE("ShapeFunction(Serialise)", "[CSS][Shapes][ShapeFunction]")
  {
    CHECK(SerialiseForTest(
            MakeShape({css::specified::MoveCommand {css::specified::ToPosition {CentrePosition()}}}))
          == u8"shape(from left top, move to center center)");
    CHECK(SerialiseForTest(
            MakeShape({css::specified::LineCommand {
                         css::specified::ByCoordinatePair {Coordinates(LP {10_css_px}, LP {0_css_px})}},
                       css::specified::VLineCommand {css::specified::VLineCommand::By {LP {10_css_px}}},
                       css::specified::HLineCommand {css::specified::HLineCommand::To {
                         css::specified::TwoComponentPositionHorizontal {keywords::Left {}}}},
                       css::specified::CloseCommand {}}))
          == u8"shape(from left top, line by 10px 0px, vline by 10px, hline to left, close)");

    // `nonzero` is the default, so it's omitted.
    CHECK(SerialiseForTest(
            MakeShape({css::specified::CloseCommand {}}, css::specified::FillRule {keywords::Nonzero {}}))
          == u8"shape(from left top, close)");
    CHECK(SerialiseForTest(
            MakeShape({css::specified::CloseCommand {}}, css::specified::FillRule {keywords::Evenodd {}}))
          == u8"shape(evenodd from left top, close)");
  }

  TEST_CASE("ShapeFunction(Equality)", "[CSS][Shapes][ShapeFunction]")
  {
    CHECK(MakeShape({css::specified::CloseCommand {}}) == MakeShape({css::specified::CloseCommand {}}));
    CHECK(MakeShape({css::specified::CloseCommand {}})
          != MakeShape({css::specified::CloseCommand {}}, css::specified::FillRule {keywords::Nonzero {}}));
    CHECK(MakeShape({css::specified::MoveCommand {css::specified::ToPosition {CentrePosition()}}})
          != MakeShape({css::specified::LineCommand {css::specified::ToPosition {CentrePosition()}}}));
    // `to` and `by` are different commands, even if they reach the same point.
    CHECK(MakeShape({css::specified::LineCommand {css::specified::ToPosition {ShapeLeftTop()}}})
          != MakeShape({css::specified::LineCommand {
            css::specified::ByCoordinatePair {Coordinates(LP {0_css_px}, LP {0_css_px})}}}));
    CHECK(Arc(css::specified::ArcCommand::To {CentrePosition()}, {LP {10_css_px}})
          == Arc(css::specified::ArcCommand::To {CentrePosition()}, {LP {10_css_px}, LP {10_css_px}}));
    CHECK(Arc(css::specified::ArcCommand::To {CentrePosition()}, {LP {10_css_px}})
          != Arc(css::specified::ArcCommand::To {CentrePosition()}, {LP {10_css_px}}, keywords::Cw {}));
  }

  TEST_CASE("ShapeFunction(Dependencies and visitation)", "[CSS][Shapes][ShapeFunction]")
  {
    CHECK(CollectComputedStyleDependencies(
            MakeShape({css::specified::MoveCommand {css::specified::ToPosition {CentrePosition()}},
                       css::specified::CloseCommand {}}))
            .Properties.empty());
    CHECK(CollectComputedStyleDependencies(
            MakeShape({css::specified::SmoothCommand {css::specified::SmoothCommand::By {
              .Offset = Coordinates(LP {1_css_px}, LP {2_css_px}),
              .ControlPoint = css::specified::RelativeControlPoint {.Offset = Coordinates(LP {3_css_em},
                                                                                          LP {4_css_px})}}}}))
            .Properties
          == List<PropertyId> {PropertyId::FontSize});
    CHECK(CollectComputedStyleDependencies(
            MakeShape({Arc(css::specified::ArcCommand::To {CentrePosition()}, {LP {1_css_em}})}))
            .Properties
          == List<PropertyId> {PropertyId::FontSize});

    size_t visited = 0;
    Func<IterationStatus(Value &)> visitor = [&](Value &)
    {
      ++visited;
      return IterationStatus::Continue;
    };
    CHECK(VisitValueChildren(
            visitor, MakeShape({css::specified::MoveCommand {css::specified::ToPosition {CentrePosition()}},
                                css::specified::CloseCommand {}}))
          == IterationStatus::Continue);
    CHECK(visited == 0);
  }
}
