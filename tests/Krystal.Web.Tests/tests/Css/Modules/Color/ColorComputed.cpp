#include "catch2/catch_test_macros.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorResolutionState.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/ColorLayers.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/ColorMix.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/ContrastColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/RelativeColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/KeywordColor.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include "Krystal.Web/Css/Values/ToLengthConversionData.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include <string>

namespace krys::web::style::tests
{
  namespace
  {
    const auto ColorFunctionsEnabled = []
    {
      css::ParserContext context {css::ParserMode::HTMLStandard};
      context.colorLayersEnabled = true;
      return context;
    }();

    /// @brief Tokenizes `text` and consumes a colour from it; fails the test unless every token was consumed.
    css::specified::Color ParseCSS(utf8_stringview text,
                                   const css::ParserContext &context = ColorFunctionsEnabled)
    {
      css::InputStream input {text};
      css::Tokenizer tokenizer {input};
      tokenizer.PumpTokenizer();
      auto tokens = tokenizer.Tokens();

      css::PropertyParserState state {.Context = context};
      auto result = css::parse_property::ConsumeUnresolvedColor(tokens, state);
      REQUIRE(result);
      REQUIRE(tokens.IsAtEnd());
      return krys::move(*result);
    }

    /// @brief A document and style to resolve colours against.
    struct ColorResolution
    {
      Ref<web::Document> Document {CreateRef<web::Document>()};
      RenderStyle Style {RenderStyle::Create()};

      css::computed::Color Convert(const css::specified::Color &value)
      {
        return ToStyleColor(value, Document, Style, css::ToLengthConversionData {});
      }

      css::computed::Color Convert(utf8_stringview text)
      {
        return Convert(ParseCSS(text));
      }
    };

    /// @brief The colour as 8-bit sRGB, converting out-of-line colours.
    SRGBA<uint8> Bytes(const Colour &color)
    {
      return color.ToColourTypeLossy<SRGBA<uint8>>();
    }

    /// @brief Serialises for tokenization as a std::string, which Catch2 can print.
    std::string Tokenised(const css::computed::Color &color)
    {
      auto serialised = SerialisationForCSSTokenization(css::DefaultSerialisationContext(), color);
      return std::string(serialised.begin(), serialised.end());
    }

    std::string ToString(const CSSOMString &value)
    {
      return std::string(value.begin(), value.end());
    }

    /// @brief The platform colour serialised as a std::string, which Catch2 can print.
    std::string Serialised(const Colour &color)
    {
      return ToString(SerialisationForCss(color));
    }

    constexpr auto SRGBRed = SRGBA<uint8> {255, 0, 0};
    constexpr auto Green = SRGBA<uint8> {0, 128, 0};
    constexpr auto SRGBBlue = SRGBA<uint8> {0, 0, 255};
    constexpr auto White = SRGBA<uint8> {255, 255, 255};
    constexpr auto Black = SRGBA<uint8> {0, 0, 0};
  }

  TEST_CASE("Style colour(construction)", "[Style][Values][Color]")
  {
    SECTION("the default is currentcolor")
    {
      css::computed::Color color;
      CHECK(color.IsCurrentColor());
      CHECK(color.ContainsCurrentColor());
      CHECK_FALSE(color.IsResolvedColor());
      CHECK(color == css::computed::Color {css::keywords::Currentcolor {}});
      CHECK(color == css::computed::Color::GetCurrentColor());
    }

    SECTION("convenience constructors make resolved colours")
    {
      CHECK(css::computed::Color {Colour {SRGBRed}}.GetResolvedColor() == Colour {SRGBRed});
      CHECK(css::computed::Color {SRGBBlue}.GetResolvedColor() == Colour {SRGBBlue});
      CHECK(css::computed::Color {css::keywords::Transparent {}}.GetResolvedColor()
            == Colour::transparentBlack);
      CHECK(css::computed::Color {css::keywords::Black {}}.GetResolvedColor() == Colour::black);
      CHECK(css::computed::Color {css::keywords::White {}}.GetResolvedColor() == Colour::white);

      css::computed::Color resolved {SRGBRed};
      CHECK(resolved.IsResolvedColor());
      CHECK_FALSE(resolved.IsCurrentColor());
      CHECK_FALSE(resolved.IsColorMix());
      CHECK_FALSE(resolved.IsContrastColor());
      CHECK_FALSE(resolved.IsRelativeColor());
      CHECK_FALSE(resolved.ContainsCurrentColor());
      CHECK(resolved.ResolveColor(Colour {SRGBBlue}) == Colour {SRGBRed});
    }

    SECTION("currentcolor resolves to the current colour")
    {
      CHECK(css::computed::Color {}.ResolveColor(Colour {Green}) == Colour {Green});
      CHECK(ResolveColor(css::computed::Color {}, Colour {SRGBBlue}) == Colour {SRGBBlue});
    }

    SECTION("Markable")
    {
      Markable<css::computed::Color> empty;
      CHECK_FALSE(empty);

      Markable<css::computed::Color> value {css::computed::Color {SRGBRed}};
      REQUIRE(value);
      CHECK(*value == css::computed::Color {SRGBRed});
    }
  }

  TEST_CASE("Style colour(conversion of resolved colours)", "[Style][Values][Color]")
  {
    ColorResolution resolution;

    SECTION("absolute colours resolve during conversion")
    {
      for (auto text : {u8"red", u8"#ff0000", u8"rgb(255 0 0)", u8"rgb(calc(200 + 55), 0, 0)",
                        u8"hsl(0 100% 50%)", u8"color(srgb 1 0 0)"})
      {
        auto color = resolution.Convert(text);
        INFO(ToString(CSSOMString(text)));
        REQUIRE(color.IsResolvedColor());
        CHECK(Bytes(color.GetResolvedColor()) == SRGBRed);
      }
    }

    SECTION("transparent")
    {
      CHECK(resolution.Convert(u8"transparent").GetResolvedColor() == Colour::transparentBlack);
    }

    SECTION("composites of resolved colours resolve during conversion")
    {
      auto mix = resolution.Convert(u8"color-mix(in srgb, red, blue)");
      REQUIRE(mix.IsResolvedColor());
      CHECK(Bytes(mix.GetResolvedColor()) == SRGBA<uint8> {128, 0, 128});

      auto contrast = resolution.Convert(u8"contrast-color(white)");
      REQUIRE(contrast.IsResolvedColor());
      CHECK(Bytes(contrast.GetResolvedColor()) == Black);

      auto relative = resolution.Convert(u8"rgb(from red b g r)");
      REQUIRE(relative.IsResolvedColor());
      CHECK(Bytes(relative.GetResolvedColor()) == SRGBBlue);

      // Every layer is resolved, so the layers are blended now.
      auto layers = resolution.Convert(u8"color-layers(rgb(0 0 255 / 0.5), red)");
      REQUIRE(layers.IsResolvedColor());
      CHECK(Serialised(layers.GetResolvedColor()) == "rgb(127, 0, 128)");
    }

    SECTION("the nesting level is restored")
    {
      auto state = ColorResolutionState {
        .Document = resolution.Document, .Style = resolution.Style, .ConversionData = {}};
      auto color =
        ToStyleColor(ParseCSS(u8"color-mix(in srgb, rgb(from red r g b), contrast-color(red))"), state);
      CHECK(color.IsResolvedColor());
      CHECK(state.NestingLevel == 0);
    }
  }

  TEST_CASE("Style colour(conversion of keywords)", "[Style][Values][Color]")
  {
    ColorResolution resolution;
    auto keyword = [&](css::ValueId id)
    {
      return resolution.Convert(css::specified::Color {css::specified::KeywordColor {id}});
    };

    SECTION("currentcolor stays unresolved")
    {
      CHECK(keyword(css::ValueId::Currentcolor).IsCurrentColor());
    }

    SECTION("document colours")
    {
      CHECK(keyword(css::ValueId::InternalDocumentTextColor).GetResolvedColor() == Colour::black);

      auto link = css::specified::ColorFromKeyword(css::ValueId::WebkitLink, {});
      CHECK(keyword(css::ValueId::WebkitLink).GetResolvedColor() == link);

      CHECK(keyword(css::ValueId::WebkitActivelink).GetResolvedColor()
            == css::specified::ColorFromKeyword(css::ValueId::WebkitActivelink, {}));
      CHECK(keyword(css::ValueId::WebkitFocusRingColor).GetResolvedColor()
            == RenderTheme::Singleton().FocusRingColor({}));
    }

    SECTION("system colours follow the style's colour scheme")
    {
      auto light = css::specified::ColorFromKeyword(css::ValueId::Linktext, {});
      auto dark = css::specified::ColorFromKeyword(css::ValueId::Linktext, ColorOption::UseDarkAppearance);
      REQUIRE(light != dark);

      CHECK(keyword(css::ValueId::Linktext).GetResolvedColor() == light);

      resolution.Style.SetColorScheme(css::computed::ColorScheme {
        css::SpaceSeparatedList<css::CustomIdentifier> {css::CustomIdentifier {CSSOMStringAtom {u8"dark"}}},
        null});
      CHECK(keyword(css::ValueId::Linktext).GetResolvedColor() == dark);
      CHECK(keyword(css::ValueId::WebkitLink).GetResolvedColor()
            == css::specified::ColorFromKeyword(css::ValueId::WebkitLink, ColorOption::UseDarkAppearance));
    }

    SECTION("light-dark() picks by the style's colour scheme")
    {
      CHECK(Bytes(resolution.Convert(u8"light-dark(red, blue)").GetResolvedColor()) == SRGBRed);

      resolution.Style.SetColorScheme(css::computed::ColorScheme {
        css::SpaceSeparatedList<css::CustomIdentifier> {css::CustomIdentifier {CSSOMStringAtom {u8"dark"}}},
        null});
      CHECK(Bytes(resolution.Convert(u8"light-dark(red, blue)").GetResolvedColor()) == SRGBBlue);

      CHECK(resolution.Convert(u8"light-dark(currentcolor, blue)").IsResolvedColor());
      resolution.Style.SetColorScheme(css::computed::ColorScheme {css::keywords::Normal {}});
      CHECK(resolution.Convert(u8"light-dark(currentcolor, blue)").IsCurrentColor());
    }
  }

  TEST_CASE("Style colour(currentcolor-dependent colours)", "[Style][Values][Color]")
  {
    ColorResolution resolution;

    SECTION("color-mix()")
    {
      auto color = resolution.Convert(u8"color-mix(in srgb, currentcolor 25%, blue)");
      REQUIRE(color.IsColorMix());
      CHECK(color.ContainsCurrentColor());
      CHECK(Bytes(color.ResolveColor(Colour {SRGBRed})) == SRGBA<uint8> {64, 0, 191});
      CHECK(Tokenised(color) == "color-mix(in srgb, currentcolor 25%, rgb(0, 0, 255))");

      CHECK(Tokenised(resolution.Convert(u8"color-mix(currentcolor, blue)"))
            == "color-mix(currentcolor, rgb(0, 0, 255))");
      CHECK(Tokenised(resolution.Convert(u8"color-mix(in srgb, currentcolor 50%, blue 50%)"))
            == "color-mix(in srgb, currentcolor, rgb(0, 0, 255))");
      CHECK(Tokenised(resolution.Convert(u8"color-mix(in srgb, currentcolor 30%, blue 70%)"))
            == "color-mix(in srgb, currentcolor 30%, rgb(0, 0, 255))");
      CHECK(Tokenised(resolution.Convert(u8"color-mix(in srgb, currentcolor 30%, blue 20%)"))
            == "color-mix(in srgb, currentcolor 30%, rgb(0, 0, 255) 20%)");
      CHECK(Tokenised(resolution.Convert(u8"color-mix(in srgb, currentcolor, blue 20%)"))
            == "color-mix(in srgb, currentcolor 80%, rgb(0, 0, 255))");
      CHECK(Tokenised(resolution.Convert(u8"color-mix(in srgb, currentcolor, blue calc(10% + 10%))"))
            == "color-mix(in srgb, currentcolor 80%, rgb(0, 0, 255))");
    }

    SECTION("contrast-color()")
    {
      auto color = resolution.Convert(u8"contrast-color(currentcolor)");
      REQUIRE(color.IsContrastColor());
      CHECK(color.ContainsCurrentColor());
      CHECK(color.ResolveColor(Colour {White}) == Colour::black);
      CHECK(color.ResolveColor(Colour {Black}) == Colour::white);
      CHECK(Tokenised(color) == "contrast-color(currentcolor)");
    }

    SECTION("relative colours")
    {
      auto color = resolution.Convert(u8"rgb(from currentcolor b g r / calc(alpha / 2))");
      REQUIRE(color.IsRelativeColor());
      CHECK(color.ContainsCurrentColor());
      CHECK(Bytes(color.ResolveColor(Colour {SRGBRed})) == SRGBA<uint8> {0, 0, 255, 128});
      // The calc is simplified during conversion.
      CHECK(Tokenised(color) == "rgb(from currentcolor b g r / calc(0.5 * alpha))");

      auto lab = resolution.Convert(u8"lab(from currentcolor l a b)");
      REQUIRE(lab.IsRelativeColor());
      CHECK(Tokenised(lab) == "lab(from currentcolor l a b)");
      CHECK(Bytes(lab.ResolveColor(Colour {Green})) == Green);

      auto colorFunction = resolution.Convert(u8"color(from currentcolor display-p3 r g b)");
      REQUIRE(colorFunction.IsRelativeColor());
      CHECK(Tokenised(colorFunction) == "color(from currentcolor display-p3 r g b)");
    }

    SECTION("color-layers()")
    {
      // A layer depends on currentcolor, so the blend waits until use time.
      auto layers = resolution.Convert(u8"color-layers(rgb(0 0 255 / 0.5), red)").GetResolvedColor();
      auto color = resolution.Convert(u8"color-layers(rgb(0 0 255 / 0.5), currentcolor)");
      CHECK_FALSE(color.IsResolvedColor());
      CHECK(color.ContainsCurrentColor());
      CHECK(Serialised(color.ResolveColor(Colour {SRGBRed})) == Serialised(layers));
      CHECK(Tokenised(color) == "color-layers(rgba(0, 0, 255, 0.5), currentcolor)");

      // The parser doesn't take a blend mode yet.
      auto multiply = css::computed::Color {
        css::computed::ColorLayers {.BlendMode = BlendMode::Multiply,
                                    .Colors = {css::computed::Color {}, css::computed::Color {SRGBRed}}}};
      CHECK(Tokenised(multiply) == "color-layers(multiply, currentcolor, rgb(255, 0, 0))");
    }

    SECTION("nested")
    {
      auto color = resolution.Convert(u8"color-mix(in srgb, contrast-color(currentcolor), red)");
      REQUIRE(color.IsColorMix());
      CHECK(Bytes(color.ResolveColor(Colour {White})) == SRGBA<uint8> {128, 0, 0});
      CHECK(Tokenised(color) == "color-mix(in srgb, contrast-color(currentcolor), rgb(255, 0, 0))");
    }
  }

  TEST_CASE("Style colour(copies and equality)", "[Style][Values][Color]")
  {
    ColorResolution resolution;

    for (auto text : {u8"color-mix(in srgb, currentcolor 25%, blue)", u8"contrast-color(currentcolor)",
                      u8"rgb(from currentcolor r g b)", u8"color-layers(currentcolor, red)"})
    {
      INFO(ToString(CSSOMString(text)));
      auto original = resolution.Convert(text);
      auto copy = original;
      CHECK(copy == original);
      CHECK(Tokenised(copy) == Tokenised(original));

      css::computed::Color assigned {SRGBRed};
      assigned = original;
      CHECK(assigned == original);

      auto moved = krys::move(copy);
      CHECK(moved == original);
    }

    CHECK(resolution.Convert(u8"contrast-color(currentcolor)")
          == resolution.Convert(u8"contrast-color(currentcolor)"));
    CHECK(resolution.Convert(u8"rgb(from currentcolor r g b)")
          != resolution.Convert(u8"rgb(from currentcolor g g b)"));
    CHECK(resolution.Convert(u8"rgb(from currentcolor r g b)")
          != resolution.Convert(u8"hsl(from currentcolor h s l)"));
    CHECK(css::computed::Color {SRGBRed} != css::computed::Color {});
    CHECK(css::computed::Color {SRGBRed} != css::computed::Color {SRGBBlue});
  }

  TEST_CASE("Style colour(serialisation)", "[Style][Values][Color]")
  {
    CHECK(Tokenised(css::computed::Color {}) == "currentcolor");
    CHECK(Tokenised(css::computed::Color {SRGBRed}) == "rgb(255, 0, 0)");
    CHECK(ToString(SerialisationForCSSTokenization(css::DefaultSerialisationContext(),
                                                   css::computed::CurrentColor {}))
          == "currentcolor");
    CHECK(ToString(SerialisationForCSSTokenization(css::DefaultSerialisationContext(),
                                                   css::computed::ResolvedColor {Colour {SRGBBlue}}))
          == "rgb(0, 0, 255)");

    // Computed values serialise the used colour.
    RenderStyle style {RenderStyle::Create()};
    style.SetColor(Colour {Green});
    CHECK(ToString(Serialise(css::DefaultSerialisationContext(), style, css::computed::Color {}))
          == "rgb(0, 128, 0)");
    CHECK(ToString(Serialise(css::DefaultSerialisationContext(), style, css::computed::Color {SRGBRed}))
          == "rgb(255, 0, 0)");

    auto cssColor = ConvertToCSS(css::computed::Color {}, style);
    REQUIRE(cssColor.Resolved());
    CHECK(cssColor.Resolved()->Value == Colour {Green});
  }

  TEST_CASE("Style colour(RenderStyle)", "[Style][Values][Color]")
  {
    RenderStyle style {RenderStyle::Create()};
    CHECK(style.Color() == Colour::black);

    style.SetColor(Colour {SRGBRed});
    CHECK(style.ColorResolvingCurrentColor(css::computed::Color {}) == Colour {SRGBRed});
    CHECK(style.ColorResolvingCurrentColor(css::computed::Color {Green}) == Colour {Green});
  }

  TEST_CASE("Style colour(blending)", "[Style][Values][Color]")
  {
    RenderStyle aStyle {RenderStyle::Create()};
    aStyle.SetColor(Colour {SRGBRed});
    RenderStyle bStyle {RenderStyle::Create()};
    bStyle.SetColor(Colour {SRGBBlue});

    SECTION("equality")
    {
      CHECK(EqualsForBlending(css::computed::Color {}, css::computed::Color {}, aStyle, bStyle));
      CHECK(
        EqualsForBlending(css::computed::Color {SRGBRed}, css::computed::Color {SRGBRed}, aStyle, bStyle));
      CHECK_FALSE(
        EqualsForBlending(css::computed::Color {SRGBRed}, css::computed::Color {SRGBBlue}, aStyle, bStyle));
      CHECK(EqualsForBlending(css::computed::Color {}, css::computed::Color {SRGBRed}, aStyle, bStyle));
      CHECK_FALSE(EqualsForBlending(css::computed::Color {SRGBRed}, css::computed::Color {}, aStyle, bStyle));
    }

    SECTION("can blend unless both are currentcolor")
    {
      CHECK_FALSE(CanBlend(css::computed::Color {}, css::computed::Color {}));
      CHECK(CanBlend(css::computed::Color {}, css::computed::Color {SRGBRed}));
      CHECK(CanBlend(css::computed::Color {SRGBRed}, css::computed::Color {SRGBBlue}));
      CHECK(Blending<css::computed::Color> {}.RequiresInterpolationForAccumulativeIteration(
        css::computed::Color {}, css::computed::Color {}));
    }

    SECTION("blends the used colours")
    {
      auto context = BlendingContext {0.5};
      auto blended = Blending<css::computed::Color> {}.Blend(css::computed::Color {}, css::computed::Color {},
                                                             aStyle, bStyle, context);
      REQUIRE(blended.IsResolvedColor());
      CHECK(Bytes(blended.GetResolvedColor()) == SRGBA<uint8> {128, 0, 128});
    }
  }
}
