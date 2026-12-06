#include "catch2/catch_test_macros.hpp"
#include "Krystal.Colour/ColourBlending.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Web.Tests/Css/ColorTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Color/PlatformColorResolutionState.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/AbsoluteColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ColorLayers.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ColorLayersResolver.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ColorMix.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ContrastColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/LightDarkColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/RelativeColor.hpp"
#include "Krystal.Web/Css/Modules/ColorHDR/Specified/DynamicRangeLimit.hpp"
#include "Krystal.Web/Css/Modules/ColorHDR/Specified/DynamicRangeLimitMix.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/UnitType.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include "Krystal.Web/Css/Values/ToLengthConversionData.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    Colour ResolveColour(const css::specified::Color &color, PlatformColorResolutionState state = {})
    {
      return CreateColor(color, state);
    }

    css::specified::Color Hex(uint8 r, uint8 g, uint8 b, uint8 a = 255)
    {
      return css::specified::Color {css::specified::HexColor {SRGBA<uint8> {r, g, b, a}}};
    }

    // A number calc() that needs conversion data (its leaf is an em length).
    Ref<css::specified::calc::Value> CreateEmNumberCalc()
    {
      return css::specified::calc::Value::Create(
        Category::Number, All,
        css::specified::calc::Tree {.Root = css::specified::calc::CreateNumeric(1.0, UnitType::em),
                                    .Type = css::specified::calc::Type {},
                                    .Stage = css::specified::calc::Stage::Specified,
                                    .RequiresConversionData = true});
    }

    using LegacyRGBNumber = css::specified::AbsoluteColor<RGBFunctionLegacy<css::specified::Number<>>>;
    using ModernRGB = css::specified::AbsoluteColor<RGBFunctionModernAbsolute>;
    using RelativeRGB = css::specified::RelativeColor<RGBFunctionModernRelative>;

    struct TestDelegate : PlatformColorResolutionDelegate
    {
      mutable int Calls {0};

      Colour CurrentColor() const noexcept override
      {
        ++Calls;
        return Colour::green;
      }
    };
  }

  TEST_CASE("Keyword colours", "[CSS][Color][KeywordColor]")
  {
    SECTION("Classification")
    {
      CHECK(css::specified::IsAbsoluteColorKeyword(ValueId::Red));
      CHECK(css::specified::IsAbsoluteColorKeyword(ValueId::Aliceblue));
      CHECK(css::specified::IsAbsoluteColorKeyword(ValueId::Transparent));
      CHECK_FALSE(css::specified::IsAbsoluteColorKeyword(ValueId::Currentcolor));
      CHECK_FALSE(css::specified::IsAbsoluteColorKeyword(ValueId::Canvas));

      CHECK(css::specified::IsCurrentColorKeyword(ValueId::Currentcolor));

      CHECK(css::specified::IsSystemColorKeyword(ValueId::Canvas));
      CHECK(css::specified::IsSystemColorKeyword(ValueId::Text));
      CHECK(css::specified::IsSystemColorKeyword(ValueId::Menu));
      CHECK(css::specified::IsSystemColorKeyword(ValueId::Windowtext));
      CHECK_FALSE(css::specified::IsSystemColorKeyword(ValueId::Red));

      CHECK(css::specified::IsDeprecatedSystemColorKeyword(ValueId::Activeborder));
      CHECK(css::specified::IsDeprecatedSystemColorKeyword(ValueId::Menu));
      CHECK_FALSE(css::specified::IsDeprecatedSystemColorKeyword(ValueId::Canvas));

      CHECK(css::specified::IsColorKeyword(ValueId::Red));
      CHECK(css::specified::IsColorKeyword(ValueId::Currentcolor));
      CHECK(css::specified::IsColorKeyword(ValueId::Canvas));
      CHECK_FALSE(css::specified::IsColorKeyword(ValueId::Auto));
    }

    SECTION("Allowed colour types")
    {
      CHECK(css::specified::IsColorKeyword(ValueId::Red, ColorType::Absolute));
      CHECK_FALSE(css::specified::IsColorKeyword(ValueId::Red, {ColorType::Current, ColorType::System}));
      CHECK(css::specified::IsColorKeyword(ValueId::Currentcolor, ColorType::Current));
      CHECK_FALSE(css::specified::IsColorKeyword(ValueId::Currentcolor, ColorType::Absolute));
      CHECK(css::specified::IsColorKeyword(ValueId::Canvas, ColorType::System));
      CHECK_FALSE(css::specified::IsColorKeyword(ValueId::Canvas, {ColorType::Absolute, ColorType::Current}));
      CHECK_FALSE(css::specified::IsColorKeyword(ValueId::Red, {}));
    }

    SECTION("Colours")
    {
      CHECK(css::specified::ColorFromAbsoluteKeyword(ValueId::Red) == Colour::red);
      CHECK(css::specified::ColorFromAbsoluteKeyword(ValueId::Aliceblue)
            == Colour {SRGBA<uint8> {240, 248, 255}});
      CHECK(css::specified::ColorFromAbsoluteKeyword(ValueId::Transparent) == Colour::transparentBlack);
      // CSS grey is #808080, which is `Color::darkGray` (`Color::gray` is #a0a0a0).
      CHECK(css::specified::ColorFromKeyword(ValueId::Grey, {}) == Colour::darkGray);
      // System colours are the theme's, which are semantic.
      CHECK(
        EqualIgnoringSemanticColour(css::specified::ColorFromKeyword(ValueId::Canvas, {}), Colour::white));
    }

    SECTION("Resolution through the state")
    {
      CHECK(ResolveColour(ColorKeyword(ValueId::Red)) == Colour::red);
      CHECK(ResolveColour(ColorKeyword(ValueId::Buttonface)) == Colour::lightGray);

      // No delegate and no stored colour: the invalid colour.
      CHECK_FALSE(ResolveColour(ColorKeyword(ValueId::Currentcolor)).IsValid());

      PlatformColorResolutionState state;
      state.ResolvedCurrentColor = Colour::blue;
      state.ResolvedWebkitLink = Colour::red;
      CHECK(ResolveColour(ColorKeyword(ValueId::Currentcolor), state) == Colour::blue);
      CHECK(ResolveColour(ColorKeyword(ValueId::WebkitLink), state) == Colour::red);

      state.KeywordOptions = style::ColorOption::UseDarkAppearance;
      CHECK(ResolveColour(ColorKeyword(ValueId::Linktext), state) == Colour {SRGBA<uint8> {158, 158, 255}});
    }

    SECTION("The delegate is asked once, then the result is cached")
    {
      TestDelegate delegate;
      PlatformColorResolutionState state {.Delegate = &delegate};
      auto color = ColorKeyword(ValueId::Currentcolor);
      CHECK(CreateColor(color, state) == Colour::green);
      CHECK(CreateColor(color, state) == Colour::green);
      CHECK(delegate.Calls == 1);
      CHECK(state.ResolvedCurrentColor == Colour::green);
      CHECK_FALSE(state.ResolvedWebkitLink);

      // The base delegate gives the invalid colour.
      PlatformColorResolutionDelegate base;
      PlatformColorResolutionState baseState {.Delegate = &base};
      CHECK_FALSE(CreateColor(ColorKeyword(ValueId::WebkitFocusRingColor), baseState).IsValid());
    }

    SECTION("Serialisation and queries")
    {
      CHECK(SerialiseForTest(ColorKeyword(ValueId::Aliceblue)) == u8"aliceblue");
      CHECK(SerialiseForTest(ColorKeyword(ValueId::Currentcolor)) == u8"currentcolor");
      CHECK(ContainsCurrentColor(ColorKeyword(ValueId::Currentcolor)));
      CHECK_FALSE(ContainsCurrentColor(ColorKeyword(ValueId::Red)));
      CHECK(ContainsColorSchemeDependentColor(ColorKeyword(ValueId::Canvas)));
      CHECK_FALSE(ContainsColorSchemeDependentColor(ColorKeyword(ValueId::Red)));
    }
  }

  TEST_CASE("Hex and resolved colours", "[CSS][Color]")
  {
    CHECK(ResolveColour(Hex(1, 2, 3)) == Colour {SRGBA<uint8> {1, 2, 3}});
    CHECK(SerialiseForTest(Hex(255, 0, 0)) == u8"rgb(255, 0, 0)");
    CHECK(SerialiseForTest(Hex(255, 0, 0, 0)) == u8"rgba(255, 0, 0, 0)");

    css::specified::Color resolved {css::specified::ResolvedColor {Colour::blue}};
    CHECK(ResolveColour(resolved) == Colour::blue);
    CHECK(SerialiseForTest(resolved) == SerialisationForCss(Colour::blue));

    CHECK_FALSE(ContainsCurrentColor(Hex(1, 2, 3)));
    CHECK_FALSE(ContainsColorSchemeDependentColor(resolved));
  }

  TEST_CASE("Color", "[CSS][Color]")
  {
    SECTION("Accessors")
    {
      auto keyword = ColorKeyword(ValueId::Red);
      CHECK(keyword.IsKeyword());
      CHECK_FALSE(keyword.IsHex());
      CHECK_FALSE(keyword.IsResolved());
      REQUIRE(keyword.Keyword());
      CHECK(keyword.Keyword()->Value == ValueId::Red);
      CHECK_FALSE(keyword.Hex());

      auto hex = Hex(1, 2, 3);
      REQUIRE(hex.Hex());
      CHECK(hex.Hex()->Value == SRGBA<uint8> {1, 2, 3});

      css::specified::Color resolved {css::specified::ResolvedColor {Colour::red}};
      REQUIRE(resolved.Resolved());
      CHECK(resolved.Resolved()->Value == Colour::red);
    }

    SECTION("Absolute colour")
    {
      CHECK(ColorKeyword(ValueId::Red).GetAbsoluteColor() == Colour::red);
      CHECK_FALSE(ColorKeyword(ValueId::Currentcolor).GetAbsoluteColor().IsValid());
      CHECK_FALSE(ColorKeyword(ValueId::Canvas).GetAbsoluteColor().IsValid());
      CHECK(Hex(1, 2, 3).GetAbsoluteColor() == Colour {SRGBA<uint8> {1, 2, 3}});
      CHECK_FALSE(css::specified::Color {css::specified::ContrastColor {ColorKeyword(ValueId::Red)}}
                    .GetAbsoluteColor()
                    .IsValid());
    }

    SECTION("Copies, moves and equality, including indirect alternatives")
    {
      css::specified::Color mix {css::specified::ColorMix {
        .ColourInterpolationMethod = css::specified::DefaultInterpolationMethodForColorMix,
        .MixComponents1 = {ColorKeyword(ValueId::Red), null},
        .MixComponents2 = {Hex(0, 0, 255), null}}};
      css::specified::Color copy = mix;
      CHECK(copy == mix);
      CHECK(SerialiseForTest(copy) == SerialiseForTest(mix));

      css::specified::Color other {css::specified::ColorMix {
        .ColourInterpolationMethod = css::specified::DefaultInterpolationMethodForColorMix,
        .MixComponents1 = {ColorKeyword(ValueId::Red), null},
        .MixComponents2 = {Hex(0, 0, 254), null}}};
      CHECK_FALSE(copy == other);

      copy = other;
      CHECK(copy == other);

      css::specified::Color moved = krys::move(copy);
      CHECK(moved == other);

      CHECK_FALSE(ColorKeyword(ValueId::Red) == Hex(255, 0, 0));
      CHECK(ColorKeyword(ValueId::Red) == ColorKeyword(ValueId::Red));
    }

    SECTION("Markable")
    {
      Markable<css::specified::Color> empty;
      CHECK_FALSE(empty);
      Markable<css::specified::Color> red {ColorKeyword(ValueId::Red)};
      REQUIRE(red);
      CHECK(*red == ColorKeyword(ValueId::Red));
    }

    SECTION("SwitchOn sees through the indirection")
    {
      css::specified::Color contrast {css::specified::ContrastColor {Hex(0, 0, 0)}};
      auto isContrast = contrast.SwitchOn([](const css::specified::ContrastColor &) { return true; },
                                          [](const auto &) { return false; });
      CHECK(isContrast);
    }
  }

  TEST_CASE("Absolute colours", "[CSS][Color][AbsoluteColor]")
  {
    SECTION("Legacy rgb() is stored as 8-bit sRGB, clamped")
    {
      css::specified::Color color {
        LegacyRGBNumber {{css::specified::Number<> {255.0}, css::specified::Number<> {300.0},
                          css::specified::Number<> {-5.0}, null}}};
      CHECK(ResolveColour(color) == Colour {SRGBA<uint8> {255, 255, 0}});
      CHECK(SerialiseForTest(color) == u8"rgb(255 300 -5)");
    }

    SECTION("Alpha")
    {
      css::specified::Color color {ModernRGB {
        {css::specified::Number<> {0.0}, css::specified::Number<> {0.0}, css::specified::Number<> {255.0},
         Maybe<ModernRGB::Descriptor::R::Result> {css::specified::Percentage<> {50.0}}}}};
      CHECK(ResolveColour(color).AlphaByte() == 128);
      CHECK(SerialiseForTest(color) == u8"rgb(0 0 255 / 50%)");
    }

    SECTION("Modern rgb() with none keeps the float colour")
    {
      css::specified::Color color {ModernRGB {
        {keywords::None {}, css::specified::Number<> {0.0}, css::specified::Number<> {0.0}, null}}};
      auto resolved = ResolveColour(color);
      REQUIRE(resolved.IsValid());
      CHECK_FALSE(resolved.TryGetAsSRGBABytes());
      CHECK(resolved.AnyComponentIsNone());
      CHECK(SerialiseForTest(color) == u8"rgb(none 0 0)");
    }

    SECTION("Nested colours keep full precision")
    {
      css::specified::Color color {
        ModernRGB {{css::specified::Number<> {255.0}, css::specified::Number<> {0.0},
                    css::specified::Number<> {0.0}, null}}};
      PlatformColorResolutionState state;
      CHECK(ResolveColour(color, state).TryGetAsSRGBABytes());
      state.NestingLevel = 1;
      CHECK_FALSE(ResolveColour(color, state).TryGetAsSRGBABytes());
      CHECK(state.NestingLevel == 1);
    }

    SECTION("lab() and color()")
    {
      css::specified::Color lab {css::specified::AbsoluteColor<LabFunction> {
        {css::specified::Percentage<> {50.0}, css::specified::Number<> {20.0},
         css::specified::Number<> {-30.0}, null}}};
      auto resolved = ResolveColour(lab);
      REQUIRE(resolved.IsValid());
      CHECK(resolved.Space() == ColourSpace::Lab);
      CHECK(SerialiseForTest(lab) == u8"lab(50% 20 -30)");

      css::specified::Color p3 {css::specified::AbsoluteColor<ColorRGBFunction<ExtendedDisplayP3<float>>> {
        {css::specified::Number<> {1.0}, css::specified::Number<> {0.5}, css::specified::Percentage<> {0.0},
         null}}};
      CHECK(ResolveColour(p3).Space() == ColourSpace::ExtendedDisplayP3);
      CHECK(SerialiseForTest(p3) == u8"color(display-p3 1 0.5 0%)");
    }

    SECTION("hsl() and hwb() normalise their hue")
    {
      css::specified::Color hsl {css::specified::AbsoluteColor<HSLFunctionModern> {
        {css::specified::Angle<> {480_css_deg}, css::specified::Number<> {100.0},
         css::specified::Number<> {50.0}, null}}};
      // 480deg is 120deg: green.
      CHECK(ResolveColour(hsl) == Colour {SRGBA<uint8> {0, 255, 0}});
    }

    SECTION("Components that need conversion data")
    {
      ModernRGB absolute {{css::specified::Number<> {CreateEmNumberCalc()}, css::specified::Number<> {0.0},
                           css::specified::Number<> {0.0}, null}};
      CHECK(ComponentsRequireConversionData<RGBFunctionModernAbsolute>(absolute.Components));
      CHECK(ComponentsContainsUnevaluatedCalc<RGBFunctionModernAbsolute>(absolute.Components));

      // Without conversion data, the colour can't be resolved.
      CHECK_FALSE(ResolveColour(css::specified::Color {krys::move(absolute)}).IsValid());
    }
  }

  TEST_CASE("Relative colours", "[CSS][Color][RelativeColor]")
  {
    SECTION("Channel keywords take the origin's components")
    {
      css::specified::Color color {
        RelativeRGB {.Origin = ColorKeyword(ValueId::Red),
                     .Components = {css::specified::Symbol {SymbolRaw {ValueId::B}},
                                    css::specified::Symbol {SymbolRaw {ValueId::G}},
                                    css::specified::Symbol {SymbolRaw {ValueId::R}}, null}}};
      // Relative colours keep the extended (float) colour type.
      CHECK(ResolveColour(color).Space() == ColourSpace::ExtendedSRGB);
      CHECK(ResolveColour(color).ToColourTypeLossy<SRGBA<uint8>>() == SRGBA<uint8> {0, 0, 255});
      CHECK(SerialiseForTest(color) == u8"rgb(from red b g r)");
    }

    SECTION("Alpha defaults to the origin's")
    {
      css::specified::Color color {
        RelativeRGB {.Origin = Hex(255, 0, 0, 0),
                     .Components = {css::specified::Symbol {SymbolRaw {ValueId::R}},
                                    css::specified::Number<> {0.0}, css::specified::Number<> {0.0}, null}}};
      CHECK(ResolveColour(color).AlphaByte() == 0);
    }

    SECTION("An invalid origin gives the invalid colour")
    {
      css::specified::Color color {
        RelativeRGB {.Origin = ColorKeyword(ValueId::Currentcolor),
                     .Components = {css::specified::Symbol {SymbolRaw {ValueId::R}},
                                    css::specified::Symbol {SymbolRaw {ValueId::G}},
                                    css::specified::Symbol {SymbolRaw {ValueId::B}}, null}}};
      CHECK_FALSE(ResolveColour(color).IsValid());

      PlatformColorResolutionState state;
      state.ResolvedCurrentColor = Colour::blue;
      CHECK(ResolveColour(color, state).ToColourTypeLossy<SRGBA<uint8>>() == SRGBA<uint8> {0, 0, 255});
    }

    SECTION("color() serialises its colour space")
    {
      css::specified::Color color {css::specified::RelativeColor<ColorRGBFunction<ExtendedSRGBA<float>>> {
        .Origin = ColorKeyword(ValueId::Red),
        .Components = {css::specified::Symbol {SymbolRaw {ValueId::R}},
                       css::specified::Symbol {SymbolRaw {ValueId::G}}, css::specified::Number<> {1.0},
                       null}}};
      CHECK(SerialiseForTest(color) == u8"color(from red srgb r g 1)");
      CHECK(ResolveColour(color).ToColourTypeLossy<SRGBA<uint8>>() == SRGBA<uint8> {255, 0, 255});
    }

    SECTION("Current colour checks the origin")
    {
      css::specified::Color current {
        RelativeRGB {.Origin = ColorKeyword(ValueId::Currentcolor),
                     .Components = {css::specified::Symbol {SymbolRaw {ValueId::R}},
                                    css::specified::Symbol {SymbolRaw {ValueId::G}},
                                    css::specified::Symbol {SymbolRaw {ValueId::B}}, null}}};
      CHECK(ContainsCurrentColor(current));
      CHECK_FALSE(ContainsColorSchemeDependentColor(current));

      css::specified::Color system {
        RelativeRGB {.Origin = ColorKeyword(ValueId::Canvas),
                     .Components = {css::specified::Symbol {SymbolRaw {ValueId::R}},
                                    css::specified::Symbol {SymbolRaw {ValueId::G}},
                                    css::specified::Symbol {SymbolRaw {ValueId::B}}, null}}};
      CHECK_FALSE(ContainsCurrentColor(system));
      CHECK(ContainsColorSchemeDependentColor(system));
    }
  }

  TEST_CASE("color-mix()", "[CSS][Color][ColorMix]")
  {
    using MixPercentage = css::specified::ColorMix::Component::PercentageType;

    auto mix = [](Maybe<MixPercentage> p1, Maybe<MixPercentage> p2,
                  ColourInterpolationMethod method = css::specified::DefaultInterpolationMethodForColorMix)
    {
      return css::specified::Color {
        css::specified::ColorMix {.ColourInterpolationMethod = method,
                                  .MixComponents1 = {ColorKeyword(ValueId::Red), p1},
                                  .MixComponents2 = {ColorKeyword(ValueId::Blue), p2}}};
    };

    SECTION("Serialisation omits the defaults")
    {
      CHECK(SerialiseForTest(mix(null, null)) == u8"color-mix(red, blue)");
      CHECK(SerialiseForTest(mix(MixPercentage {50_css_percentage}, MixPercentage {50_css_percentage}))
            == u8"color-mix(red, blue)");
      CHECK(SerialiseForTest(mix(MixPercentage {30_css_percentage}, null)) == u8"color-mix(red 30%, blue)");
      CHECK(SerialiseForTest(mix(null, MixPercentage {30_css_percentage})) == u8"color-mix(red 70%, blue)");
      CHECK(SerialiseForTest(mix(MixPercentage {30_css_percentage}, MixPercentage {70_css_percentage}))
            == u8"color-mix(red 30%, blue)");
      CHECK(SerialiseForTest(mix(MixPercentage {30_css_percentage}, MixPercentage {20_css_percentage}))
            == u8"color-mix(red 30%, blue 20%)");
      CHECK(SerialiseForTest(mix(null, null,
                                 ColourInterpolationMethod {ColourInterpolationMethod::SRGB {},
                                                            AlphaPremultiplication::Premultiplied}))
            == u8"color-mix(in srgb, red, blue)");
    }

    SECTION("Resolution")
    {
      auto srgb =
        ColourInterpolationMethod {ColourInterpolationMethod::SRGB {}, AlphaPremultiplication::Premultiplied};

      auto even = ResolveColour(mix(null, null, srgb)).ToColourTypeLossy<SRGBA<uint8>>();
      CHECK(even == SRGBA<uint8> {128, 0, 128});

      auto quarter =
        ResolveColour(mix(MixPercentage {25_css_percentage}, null, srgb)).ToColourTypeLossy<SRGBA<uint8>>();
      CHECK(quarter == SRGBA<uint8> {64, 0, 191});

      // Percentages summing to less than 100% become an alpha multiplier.
      auto faded =
        ResolveColour(mix(MixPercentage {25_css_percentage}, MixPercentage {25_css_percentage}, srgb));
      CHECK(faded.AlphaByte() == 128);

      // Percentages summing to zero make the function invalid.
      CHECK_FALSE(
        ResolveColour(mix(MixPercentage {0_css_percentage}, MixPercentage {0_css_percentage})).IsValid());

      // An invalid colour makes the mix invalid.
      css::specified::Color withCurrent {css::specified::ColorMix {
        .ColourInterpolationMethod = css::specified::DefaultInterpolationMethodForColorMix,
        .MixComponents1 = {ColorKeyword(ValueId::Currentcolor), null},
        .MixComponents2 = {ColorKeyword(ValueId::Blue), null}}};
      CHECK_FALSE(ResolveColour(withCurrent).IsValid());
      CHECK(ContainsCurrentColor(withCurrent));
    }
  }

  TEST_CASE("contrast-color()", "[CSS][Color][ContrastColor]")
  {
    CHECK(ResolveColour(css::specified::Color {css::specified::ContrastColor {Hex(0, 0, 0)}})
          == Colour::white);
    CHECK(ResolveColour(css::specified::Color {css::specified::ContrastColor {Hex(255, 255, 255)}})
          == Colour::black);
    CHECK(ResolveColour(css::specified::Color {css::specified::ContrastColor {ColorKeyword(ValueId::Yellow)}})
          == Colour::black);
    CHECK(ResolveColour(css::specified::Color {css::specified::ContrastColor {ColorKeyword(ValueId::Navy)}})
          == Colour::white);
    CHECK(SerialiseForTest(css::specified::Color {css::specified::ContrastColor {ColorKeyword(ValueId::Red)}})
          == u8"contrast-color(red)");
    CHECK(ContainsCurrentColor(
      css::specified::Color {css::specified::ContrastColor {ColorKeyword(ValueId::Currentcolor)}}));
  }

  TEST_CASE("light-dark()", "[CSS][Color][LightDarkColor]")
  {
    css::specified::Color color {
      css::specified::LightDarkColor {ColorKeyword(ValueId::White), ColorKeyword(ValueId::Black)}};

    // No appearance: the invalid colour.
    CHECK_FALSE(ResolveColour(color).IsValid());

    CHECK(ResolveColour(color, {.Appearance = LightDarkColorAppearance::Light}) == Colour::white);
    CHECK(ResolveColour(color, {.Appearance = LightDarkColorAppearance::Dark}) == Colour::black);
    CHECK(SerialiseForTest(color) == u8"light-dark(white, black)");
    CHECK(ContainsColorSchemeDependentColor(color));
    CHECK_FALSE(ContainsCurrentColor(color));
    CHECK(ContainsCurrentColor(css::specified::Color {
      css::specified::LightDarkColor {ColorKeyword(ValueId::White), ColorKeyword(ValueId::Currentcolor)}}));
  }

  TEST_CASE("color-layers()", "[CSS][Color][ColorLayers]")
  {
    SECTION("An opaque layer hides the ones under it")
    {
      css::specified::Color color {css::specified::ColorLayers {.BlendMode = BlendMode::Normal,
                                                                .Colors = {Hex(255, 0, 0), Hex(0, 0, 255)}}};
      CHECK(ResolveColour(color) == Colour::red);
      CHECK(SerialiseForTest(color) == u8"color-layers(rgb(255, 0, 0), rgb(0, 0, 255))");
    }

    SECTION("Translucent layers composite source-over")
    {
      css::specified::Color color {css::specified::ColorLayers {
        .BlendMode = BlendMode::Normal, .Colors = {Hex(255, 0, 0, 0), Hex(0, 0, 255)}}};
      CHECK(ResolveColour(color) == Colour::blue);
    }

    SECTION("The blend mode is serialised unless it's normal")
    {
      css::specified::Color color {css::specified::ColorLayers {.BlendMode = BlendMode::Multiply,
                                                                .Colors = {ColorKeyword(ValueId::Red)}}};
      CHECK(SerialiseForTest(color) == u8"color-layers(multiply, red)");
      CHECK_FALSE(ContainsCurrentColor(color));
      CHECK(ContainsColorSchemeDependentColor(css::specified::Color {css::specified::ColorLayers {
        .BlendMode = BlendMode::Normal, .Colors = {ColorKeyword(ValueId::Canvas)}}}));
    }
  }

  TEST_CASE("Computed style dependencies and child visitation", "[CSS][Color]")
  {
    css::specified::Color color {
      ModernRGB {{css::specified::Number<> {CreateEmNumberCalc()}, css::specified::Number<> {0.0},
                  css::specified::Number<> {0.0}, null}}};
    auto dependencies = CollectComputedStyleDependencies(
      css::specified::Color {css::specified::LightDarkColor {color, ColorKeyword(ValueId::Red)}});
    CHECK(std::ranges::find(dependencies.Properties, PropertyId::FontSize) != dependencies.Properties.end());

    CHECK(CollectComputedStyleDependencies(ColorKeyword(ValueId::Red)).IsComputationallyIndependent());

    auto calls = 0;
    auto status = VisitValueChildren(
      [&](Value &)
      {
        ++calls;
        return IterationStatus::Continue;
      },
      color);
    CHECK(status == IterationStatus::Continue);
    CHECK(calls == 0);
  }

  TEST_CASE("DynamicRangeLimit", "[CSS][Color][DynamicRangeLimit]")
  {
    css::specified::DynamicRangeLimit standard {keywords::Standard {}};
    css::specified::DynamicRangeLimit noLimit {keywords::NoLimit {}};
    CHECK(standard == css::specified::DynamicRangeLimit {keywords::Standard {}});
    CHECK_FALSE(standard == noLimit);

    auto mix = []
    {
      css::specified::DynamicRangeLimitMixParameters parameters;
      parameters.Value.emplace_back(css::specified::DynamicRangeLimitMixComponent {
        css::specified::DynamicRangeLimit {keywords::Standard {}},
        css::specified::DynamicRangeLimitMixPercentage {40_css_percentage}});
      parameters.Value.emplace_back(css::specified::DynamicRangeLimitMixComponent {
        css::specified::DynamicRangeLimit {keywords::NoLimit {}},
        css::specified::DynamicRangeLimitMixPercentage {60_css_percentage}});
      return css::specified::DynamicRangeLimit {css::specified::DynamicRangeLimitMixFunction {
        css::specified::DynamicRangeLimitMixFunctionValue {krys::move(parameters)}}};
    };

    auto a = mix();
    auto b = mix();
    CHECK(a == b);
    CHECK_FALSE(a == standard);

    auto isMix = a.SwitchOn([](const css::specified::DynamicRangeLimitMixFunction &) { return true; },
                            [](const auto &) { return false; });
    CHECK(isMix);

    css::specified::DynamicRangeLimit moved = krys::move(a);
    CHECK(moved == b);
  }

  TEST_CASE("color-layers(): blend modes", "[CSS][Color][ColorLayers]")
  {
    auto blend = [](BlendMode mode, Colour source, Colour backdrop)
    {
      List<Colour> colors {krys::move(source), krys::move(backdrop)};
      auto color = BlendSourceOver(css::specified::ColorLayersResolver {.BlendMode = mode, .Colors = colors});
      return color.ToColourTypeLossy<SRGBA<uint8>>();
    };
    auto rgba = [](uint8 r, uint8 g, uint8 b, uint8 a = 255)
    {
      return SRGBA<uint8> {r, g, b, a};
    };
    auto color = [&](uint8 r, uint8 g, uint8 b, uint8 a = 255)
    {
      return Colour(rgba(r, g, b, a));
    };

    SECTION("separable")
    {
      CHECK(blend(BlendMode::Multiply, color(255, 0, 0), color(0, 255, 0)) == rgba(0, 0, 0));
      CHECK(blend(BlendMode::Screen, color(255, 0, 0), color(0, 255, 0)) == rgba(255, 255, 0));
      CHECK(blend(BlendMode::Darken, color(200, 10, 90), color(100, 50, 90)) == rgba(100, 10, 90));
      CHECK(blend(BlendMode::Lighten, color(200, 10, 90), color(100, 50, 90)) == rgba(200, 50, 90));
      CHECK(blend(BlendMode::Difference, color(255, 255, 255), color(100, 0, 255)) == rgba(155, 255, 0));
      CHECK(blend(BlendMode::Exclusion, color(255, 0, 255), color(255, 255, 0)) == rgba(0, 255, 255));
      CHECK(blend(BlendMode::Overlay, color(255, 255, 255), color(0, 255, 0)) == rgba(0, 255, 0));
      CHECK(blend(BlendMode::HardLight, color(255, 0, 255), color(0, 255, 0)) == rgba(255, 0, 255));
      CHECK(blend(BlendMode::ColorDodge, color(0, 0, 255), color(0, 128, 128)) == rgba(0, 128, 255));
      CHECK(blend(BlendMode::ColorBurn, color(255, 255, 0), color(255, 128, 128)) == rgba(255, 128, 0));
      CHECK(blend(BlendMode::SoftLight, color(128, 128, 128), color(100, 200, 50)) == rgba(100, 200, 50));
    }

    SECTION("non-separable")
    {
      // Red takes the luminosity of 128 grey, about 0.502, by adding 0.202 and clipping the result to 1,
      // which moves green and blue from 0.202 to 0.502 - 0.3 x 0.7115 = 0.2885.
      CHECK(blend(BlendMode::Color, color(255, 0, 0), color(128, 128, 128)) == rgba(255, 74, 74));
      CHECK(blend(BlendMode::Luminosity, color(255, 255, 255), color(0, 0, 255)) == rgba(255, 255, 255));
      // A grey has no hue or saturation to give.
      auto saturation = blend(BlendMode::Saturation, color(128, 128, 128), color(200, 100, 100)).Resolved();
      CHECK(saturation.Red == saturation.Green);
      CHECK(saturation.Blue == saturation.Green);
      auto hue = blend(BlendMode::Hue, color(0, 0, 255), color(128, 128, 128)).Resolved();
      CHECK(hue.Red == hue.Green);
      CHECK(hue.Blue == hue.Green);
    }

    SECTION("with alpha")
    {
      // The blend shows as far as the source is opaque, the source as far as the backdrop isn't.
      CHECK(blend(BlendMode::Multiply, color(255, 0, 0, 128), color(255, 255, 255)) == rgba(255, 127, 127));
      CHECK(blend(BlendMode::Multiply, color(255, 0, 0, 128), color(0, 0, 0, 0)) == rgba(255, 0, 0, 128));
      CHECK(blend(BlendMode::Multiply, color(0, 0, 0, 0), color(0, 255, 0)) == rgba(0, 255, 0));
      CHECK(blend(BlendMode::Multiply, color(0, 0, 0, 0), color(0, 0, 0, 0)) == rgba(0, 0, 0, 0));
    }

    SECTION("an opaque colour hides what's beneath it only in normal blending")
    {
      auto layers = [&](BlendMode mode)
      {
        List<Colour> colors {color(255, 255, 255), color(255, 0, 0), color(0, 255, 0)};
        return BlendSourceOver(css::specified::ColorLayersResolver {.BlendMode = mode, .Colors = colors})
          .ToColourTypeLossy<SRGBA<uint8>>();
      };
      CHECK(layers(BlendMode::Normal) == rgba(255, 255, 255));
      CHECK(layers(BlendMode::Multiply) == rgba(0, 0, 0));
    }
  }
}
