#include "Krystal.Web/CSS/Cascade/ComputedStyle/Extractor/ComputedStyleExtractor.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/CSS/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Properties/PropertyParser.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/DOM/Nodes/StyledElement.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD std::string Computed(const ComputedStyleExtractor &extractor, css::PropertyId property)
    {
      return css::tests::ToNarrow(extractor.PropertyValueSerialisation(property));
    }

    KRYS_NODISCARD std::string ComputedValue(const ComputedStyleExtractor &extractor,
                                             css::PropertyId property)
    {
      auto value = extractor.GetProperty(property);
      REQUIRE(value);
      return css::tests::ToNarrow(value->CssText());
    }
  }

  TEST_CASE("ComputedStyleExtractor: longhands", "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { color: rgb(0, 0, 255); margin-top: 3px; font-size: 20px; line-height: 1.5; letter-spacing: 0;
           width: 50%; min-width: auto; max-height: none; transform: rotate(45deg); counter-reset: x 2 y;
           position: absolute; float: left; widows: 3; white-space: pre; z-index: 4 }
      #b { line-height: 150%; letter-spacing: 2px; margin-inline-start: 7px; direction: rtl }
    </style><div id=a></div><div id=b></div>)",
                             WithView::No};
    auto &a = fixture.ById(u8"a");
    auto &b = fixture.ById(u8"b");
    ComputedStyleExtractor ea {&a};
    ComputedStyleExtractor eb {&b};

    // The extractor brings the styles up to date.
    CHECK(fixture.Document->NeedsStyleRecalc());
    CHECK(Computed(ea, css::PropertyId::Color) == "rgb(0, 0, 255)");
    CHECK_FALSE(fixture.Document->NeedsStyleRecalc());

    CHECK(Computed(ea, css::PropertyId::Display) == "block");
    CHECK(Computed(ea, css::PropertyId::MarginTop) == "3px");
    CHECK(Computed(ea, css::PropertyId::FontSize) == "20px");
    CHECK(Computed(ea, css::PropertyId::LineHeight) == "30px");
    CHECK(Computed(eb, css::PropertyId::LineHeight) == "24px");
    CHECK(Computed(ea, css::PropertyId::ZIndex) == "4");
    CHECK(Computed(ea, css::PropertyId::Widows) == "3");
    CHECK(Computed(eb, css::PropertyId::Widows) == "2");

    // A computed letter-spacing of zero is `normal`.
    CHECK(Computed(ea, css::PropertyId::LetterSpacing) == "normal");
    CHECK(Computed(eb, css::PropertyId::LetterSpacing) == "2px");

    // Without a renderer, sizes are their computed values.
    CHECK(Computed(ea, css::PropertyId::Width) == "50%");
    CHECK(Computed(ea, css::PropertyId::MinWidth) == "0px");
    CHECK(Computed(ea, css::PropertyId::MaxHeight) == "none");

    // Out-of-flow boxes don't float, and a resolved transform needs a renderer.
    CHECK(Computed(ea, css::PropertyId::Float) == "none");
    CHECK(Computed(ea, css::PropertyId::Transform) == "none");
    CHECK(css::tests::ToNarrow(ea.GetProperty(css::PropertyId::Transform,
                                              ComputedStyleExtractor::UpdateLayout::Yes,
                                              ComputedStyleExtractorState::PropertyValueType::Computed)
                                 ->CssText())
          == "rotate(45deg)");

    CHECK(Computed(ea, css::PropertyId::CounterReset) != "none");
    CHECK(Computed(ea, css::PropertyId::CounterIncrement) == "none");

    // Logical properties resolve against the writing mode.
    CHECK(Computed(eb, css::PropertyId::MarginInlineStart) == "7px");
    CHECK(Computed(eb, css::PropertyId::MarginRight) == "7px");
    CHECK(Computed(eb, css::PropertyId::Direction) == "rtl");

    // The document element's direction is its initial value unless it is set explicitly.
    ComputedStyleExtractor root {fixture.Document->DocumentElement().get()};
    CHECK(Computed(root, css::PropertyId::Direction) == "ltr");

    CHECK(ComputedValue(ea, css::PropertyId::Color) == "rgb(0, 0, 255)");
    CHECK(Computed(ea, css::PropertyId::WhiteSpace) == "pre");
  }

  TEST_CASE("ComputedStyleExtractor: used values of boxes", "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      body { margin: 0 }
      #block { position: relative; width: 200px; height: 100px; padding: 10px }
      #absolute { position: absolute; top: 10%; left: 5px; width: 50px; height: 20px; margin: 3px }
      #opposite { position: absolute; right: 5px; bottom: 10%; width: 50px; height: 20px; margin: 3px }
      #relative { position: relative; top: 4px; right: 6px; height: 10px; margin-right: 10%; padding-left: 5% }
      #sized { box-sizing: border-box; width: 50%; height: 30px; padding: 5px; max-width: 80% }
      #flex { display: flex; margin-trim: inline; width: 100px }
      #flex > div { margin: 0 10px }
    </style><div id=block><div id=absolute></div><div id=opposite></div><div id=relative></div>
    <div id=sized></div></div><div id=flex><div id=first>a</div><div id=last>b</div></div>)"};
    auto computed = [&](CSSOMStringView id, css::PropertyId property)
    {
      return Computed(ComputedStyleExtractor {&fixture.ById(id)}, property);
    };

    // The insets of an out-of-flow box are from the padding box of its containing block, 220px by 120px.
    CHECK(computed(u8"absolute", css::PropertyId::Top) == "12px");
    CHECK(computed(u8"absolute", css::PropertyId::Right) == "159px");
    CHECK(computed(u8"absolute", css::PropertyId::Bottom) == "82px");
    CHECK(computed(u8"absolute", css::PropertyId::Left) == "5px");
    CHECK(computed(u8"opposite", css::PropertyId::Top) == "82px");
    CHECK(computed(u8"opposite", css::PropertyId::Right) == "5px");
    CHECK(computed(u8"opposite", css::PropertyId::Bottom) == "12px");
    CHECK(computed(u8"opposite", css::PropertyId::Left) == "159px");

    // Those of a relatively positioned box are opposites, and a static box has none.
    CHECK(computed(u8"relative", css::PropertyId::Top) == "4px");
    CHECK(computed(u8"relative", css::PropertyId::Right) == "6px");
    CHECK(computed(u8"relative", css::PropertyId::Bottom) == "-4px");
    CHECK(computed(u8"relative", css::PropertyId::Left) == "-6px");
    CHECK(computed(u8"sized", css::PropertyId::Top) == "auto");

    CHECK(computed(u8"relative", css::PropertyId::MarginRight) == "20px");
    CHECK(computed(u8"relative", css::PropertyId::MarginLeft) == "0px");
    CHECK(computed(u8"relative", css::PropertyId::PaddingLeft) == "10px");
    CHECK(computed(u8"relative", css::PropertyId::Width) == "170px");
    CHECK(computed(u8"relative", css::PropertyId::Height) == "10px");

    // The sizes follow box-sizing, and the limits are the computed values.
    CHECK(computed(u8"sized", css::PropertyId::Width) == "100px");
    CHECK(computed(u8"sized", css::PropertyId::Height) == "30px");
    CHECK(computed(u8"sized", css::PropertyId::MaxWidth) == "80%");
    CHECK(computed(u8"sized", css::PropertyId::MinWidth) == "0px");
    CHECK(computed(u8"first", css::PropertyId::MinWidth) == "auto");

    // margin-trim trims the end margin of the last item only.
    CHECK(computed(u8"first", css::PropertyId::MarginRight) == "10px");
    CHECK(computed(u8"last", css::PropertyId::MarginRight) == "0px");
  }

  TEST_CASE("ComputedStyleExtractor: what needs layout is laid out again", "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      body { margin: 0 }
      #block { position: relative; width: 200px; height: 100px }
      #absolute { position: absolute; inset: 10%; padding: 5% }
      #vertical { writing-mode: vertical-lr; padding-top: 10%; padding-left: 1px }
    </style><div id=block><div id=absolute></div><div id=vertical></div></div>)"};
    auto &block = fixture.ById(u8"block");
    ComputedStyleExtractor absolute {&fixture.ById(u8"absolute")};
    ComputedStyleExtractor vertical {&fixture.ById(u8"vertical")};
    CHECK(Computed(absolute, css::PropertyId::Left) == "20px");

    auto resize = [&](CSSOMStringView width)
    {
      REQUIRE(
        Downcast<StyledElement>(block).SetInlineStyleProperty(css::PropertyId::Width, CSSOMString(width)));
    };

    // Each is the first thing read after the change, so nothing else has laid the page out.
    resize(u8"300px");
    CHECK(Computed(absolute, css::PropertyId::Inset) == "10px 30px");
    resize(u8"400px");
    CHECK(Computed(absolute, css::PropertyId::InsetInlineStart) == "40px");
    resize(u8"500px");
    CHECK(Computed(absolute, css::PropertyId::Padding) == "25px");
    resize(u8"600px");
    // The inline start is the top in a vertical writing mode, whatever the parent's is.
    CHECK(Computed(vertical, css::PropertyId::PaddingInlineStart) == "60px");
    resize(u8"700px");
    CHECK(Computed(absolute, css::PropertyId::Width) == "490px");
  }

  TEST_CASE("ComputedStyleExtractor: shorthands", "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { margin: 1px 2px; padding: 3px; border-radius: 1px 2px; gap: 4px 5px; flex-flow: column wrap;
           border: 2px solid rgb(255, 0, 0); text-decoration: underline; overflow: hidden scroll;
           columns: 3; font: italic 12px/2 serif }
      #b { border-top: 1px solid; border-bottom: 2px solid; flex-flow: row wrap;
           font: italic small-caps bold condensed 10px "a b", serif }
      #c { font: 10px serif; font-kerning: none }
    </style><div id=a></div><div id=b></div><div id=c></div>)"};
    ComputedStyleExtractor ea {&fixture.ById(u8"a")};
    ComputedStyleExtractor eb {&fixture.ById(u8"b")};
    ComputedStyleExtractor ec {&fixture.ById(u8"c")};

    CHECK(Computed(ea, css::PropertyId::Margin) == "1px 2px");
    CHECK(Computed(ea, css::PropertyId::Padding) == "3px");
    CHECK(Computed(ea, css::PropertyId::BorderRadius) == "1px 2px");
    CHECK(Computed(ea, css::PropertyId::Gap) == "4px 5px");
    CHECK(Computed(ea, css::PropertyId::FlexFlow) == "column wrap");
    CHECK(Computed(eb, css::PropertyId::FlexFlow) == "wrap");
    CHECK(Computed(ea, css::PropertyId::Border) == "2px solid rgb(255, 0, 0)");
    CHECK(Computed(ea, css::PropertyId::Overflow) == "hidden scroll");
    CHECK(Computed(ea, css::PropertyId::Columns) == "3");
    CHECK(Computed(ea, css::PropertyId::Font) == "italic 12px / 24px serif");
    CHECK(Computed(eb, css::PropertyId::Font) == "italic small-caps 700 condensed 10px \"a b\", serif");
    // font-kerning isn't part of the shorthand's text, so a value other than auto leaves it empty.
    CHECK(Computed(ec, css::PropertyId::Font).empty());

    // A border whose sides differ has no shorthand value.
    CHECK(Computed(eb, css::PropertyId::Border).empty());
  }

  TEST_CASE("ComputedStyleExtractor: pair shorthands", "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { contain-intrinsic-size: auto 10px; overscroll-behavior: contain }
      #b { contain-intrinsic-size: 10px auto none }
    </style><div id=a></div><div id=b></div>)"};
    ComputedStyleExtractor ea {&fixture.ById(u8"a")};
    ComputedStyleExtractor eb {&fixture.ById(u8"b")};

    CHECK(Computed(ea, css::PropertyId::ContainIntrinsicSize) == "auto 10px");
    CHECK(Computed(eb, css::PropertyId::ContainIntrinsicSize) == "10px auto none");
    CHECK(Computed(ea, css::PropertyId::OverscrollBehavior) == "contain");
    CHECK(Computed(eb, css::PropertyId::OverscrollBehavior) == "auto");
  }

  TEST_CASE("ComputedStyleExtractor: border-spacing", "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { border-spacing: 1px 2px }
      #b { border-spacing: 3px }
    </style><div id=a></div><div id=b></div>)"};
    ComputedStyleExtractor ea {&fixture.ById(u8"a")};
    ComputedStyleExtractor eb {&fixture.ById(u8"b")};

    CHECK(Computed(ea, css::PropertyId::BorderSpacing) == "1px 2px");
    CHECK(Computed(eb, css::PropertyId::BorderSpacing) == "3px");
  }

  TEST_CASE("ComputedStyleExtractor: overscroll-behavior with different longhands",
            "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { overscroll-behavior: contain none }
      #b { overscroll-behavior: auto contain }
    </style><div id=a></div><div id=b></div>)"};
    ComputedStyleExtractor ea {&fixture.ById(u8"a")};
    ComputedStyleExtractor eb {&fixture.ById(u8"b")};

    CHECK(Computed(ea, css::PropertyId::OverscrollBehavior) == "contain none");
    CHECK(Computed(eb, css::PropertyId::OverscrollBehavior) == "auto contain");
  }

  TEST_CASE("ComputedStyleExtractor: page-break-* with legacy keywords", "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { break-after: page; break-before: avoid; break-inside: auto }
      #b { page-break-after: always; page-break-before: auto; page-break-inside: avoid }
    </style><div id=a></div><div id=b></div>)"};
    ComputedStyleExtractor ea {&fixture.ById(u8"a")};
    ComputedStyleExtractor eb {&fixture.ById(u8"b")};

    CHECK(Computed(ea, css::PropertyId::PageBreakAfter) == "always");
    CHECK(Computed(ea, css::PropertyId::PageBreakBefore) == "avoid");
    CHECK(Computed(ea, css::PropertyId::PageBreakInside) == "auto");
    CHECK(Computed(eb, css::PropertyId::BreakAfter) == "page");
    CHECK(Computed(eb, css::PropertyId::PageBreakAfter) == "always");
    CHECK(Computed(eb, css::PropertyId::PageBreakBefore) == "auto");
    CHECK(Computed(eb, css::PropertyId::PageBreakInside) == "avoid");
  }

  TEST_CASE("ComputedStyleExtractor: page-break-* with break-* values", "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { break-after: left; break-before: right; break-inside: avoid-page }
      #b { break-after: column; break-before: recto; break-inside: avoid-column }
      #c { break-after: avoid-page; break-before: verso }
    </style><div id=a></div><div id=b></div><div id=c></div>)"};
    ComputedStyleExtractor ea {&fixture.ById(u8"a")};
    ComputedStyleExtractor eb {&fixture.ById(u8"b")};
    ComputedStyleExtractor ec {&fixture.ById(u8"c")};

    CHECK(Computed(ea, css::PropertyId::PageBreakAfter) == "left");
    CHECK(Computed(ea, css::PropertyId::PageBreakBefore) == "right");
    CHECK(Computed(ea, css::PropertyId::PageBreakInside).empty());
    CHECK(Computed(eb, css::PropertyId::PageBreakAfter).empty());
    CHECK(Computed(eb, css::PropertyId::PageBreakBefore).empty());
    CHECK(Computed(eb, css::PropertyId::PageBreakInside).empty());
    CHECK(Computed(ec, css::PropertyId::PageBreakAfter).empty());
    CHECK(Computed(ec, css::PropertyId::PageBreakBefore).empty());
  }

  TEST_CASE("ComputedStyleExtractor: custom properties and copies", "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { --x: 1px  2px; color: rgb(1, 2, 3) }
    </style><div id=a><span id=b></span></div>)"};
    ComputedStyleExtractor ea {&fixture.ById(u8"a")};
    ComputedStyleExtractor eb {&fixture.ById(u8"b")};

    CHECK(css::tests::ToNarrow(ea.CustomPropertyValueSerialisation(u8"--x")) == "1px  2px");
    CHECK(css::tests::ToNarrow(eb.CustomPropertyValueSerialisation(u8"--x")) == "1px  2px");
    CHECK(ea.CustomPropertyValueSerialisation(u8"--y").empty());

    auto copy = ea.CopyProperties();
    CHECK(css::tests::ToNarrow(copy->GetPropertyValue(css::PropertyId::Color)) == "rgb(1, 2, 3)");

    auto value = ea.GetProperty(css::PropertyId::Color);
    REQUIRE(value);
    CHECK(ea.HasSameValue(*value));
    CHECK_FALSE(eb.HasSameValue(value->WithId(css::PropertyId::BackgroundColor)));

    // Whether a declaration is redundant: its value is compared with the computed one, and a font size
    // keyword with the keyword the size came from.
    ResolverFixture sizes {u8R"(<!DOCTYPE html>
      <div id=a style="font-size: large; width: 20px; font-weight: bold; display: flex"></div>)"};
    ComputedStyleExtractor es {&sizes.ById(u8"a")};
    auto matches = [&](css::PropertyId property, utf8_stringview text)
    {
      auto parsed = css::PropertyParser::ParseStylePropertyLonghand(property, CSSOMString {text},
                                                                    css::StrictParserContext());
      REQUIRE(parsed);
      return es.HasSameValue(*parsed);
    };
    CHECK(matches(css::PropertyId::FontSize, u8"large"));
    CHECK(matches(css::PropertyId::FontSize, u8"18px"));
    CHECK_FALSE(matches(css::PropertyId::FontSize, u8"small"));
    CHECK(matches(css::PropertyId::Width, u8"20px"));
    CHECK_FALSE(matches(css::PropertyId::Width, u8"21px"));
    CHECK(matches(css::PropertyId::FontWeight, u8"700"));
    CHECK(matches(css::PropertyId::Display, u8"flex"));

    // A copy of the computed style holds what its declarations parse into.
    auto declarations = es.CopyProperties();
    for (auto property : {css::PropertyId::FontSize, css::PropertyId::Width, css::PropertyId::FontWeight,
                          css::PropertyId::Display, css::PropertyId::Opacity, css::PropertyId::MarginTop})
    {
      INFO(css::tests::ToNarrow(css::ToString(property)));
      auto declared = declarations->GetProperty(property);
      REQUIRE(declared);
      CHECK(declared->HasSpecified());
    }

    // An extractor for a text node uses its parent element.
    auto text = fixture.Document->CreateTextNode(u8"t");
    REQUIRE_FALSE(fixture.ById(u8"a").AppendChild(*text).HasException());
    ComputedStyleExtractor et {static_cast<Node *>(text.get())};
    CHECK(Computed(et, css::PropertyId::Color) == "rgb(1, 2, 3)");
    ComputedStyleExtractor none {static_cast<Node *>(nullptr)};
    CHECK(Computed(none, css::PropertyId::Color).empty());
  }

  TEST_CASE("ComputedStyleExtractor: grid templates", "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { grid-template-columns: [x y] minmax(10px, 1fr) repeat(3, [z] 5% auto) [w] fit-content(30px);
           grid-template-rows: 20px repeat(auto-fit, [r] 5px) 30px }
      #b { grid-template-columns: subgrid; grid-template-rows: subgrid [a] [] repeat(2, [b]) }
    </style><div id=a></div><div id=b></div><div id=c></div>)"};
    ComputedStyleExtractor ea {&fixture.ById(u8"a")};
    CHECK(Computed(ea, css::PropertyId::GridTemplateColumns)
          == "[x y] minmax(10px, 1fr) repeat(3, [z] 5% auto) [w] fit-content(30px)");
    CHECK(Computed(ea, css::PropertyId::GridTemplateRows) == "20px repeat(auto-fit, [r] 5px) 30px");
    ComputedStyleExtractor eb {&fixture.ById(u8"b")};
    CHECK(Computed(eb, css::PropertyId::GridTemplateColumns) == "subgrid");
    CHECK(Computed(eb, css::PropertyId::GridTemplateRows) == "subgrid [a] [] repeat(2, [b])");
    ComputedStyleExtractor ec {&fixture.ById(u8"c")};
    CHECK(Computed(ec, css::PropertyId::GridTemplateColumns) == "none");
  }

  TEST_CASE("ComputedStyleExtractor: computed lengths are without their zoom",
            "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { zoom: 2; margin-top: 3px; border-radius: 4px 5px; column-gap: calc(10% + 6px);
           grid-template-columns: 7px; clip-path: inset(1px round 2px); shape-outside: circle(8px);
           transform: translate(9px) matrix(1, 0, 0, 1, 2, 3) }
    </style><div id=a></div>)"};
    ComputedStyleExtractor ea {&fixture.ById(u8"a")};
    CHECK(Computed(ea, css::PropertyId::MarginTop) == "3px");
    CHECK(Computed(ea, css::PropertyId::BorderRadius) == "4px 5px");
    CHECK(Computed(ea, css::PropertyId::ColumnGap) == "calc(10% + 6px)");
    CHECK(Computed(ea, css::PropertyId::GridTemplateColumns) == "7px");
    CHECK(Computed(ea, css::PropertyId::ClipPath) == "inset(1px round 2px)");
    CHECK(Computed(ea, css::PropertyId::ShapeOutside) == "circle(8px)");
    CHECK(Computed(ea, css::PropertyId::Transform) == "matrix(1, 0, 0, 1, 11, 3)");
  }

  TEST_CASE("ComputedStyleExtractor: border widths are snapped once they're zoomed",
            "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { zoom: 2; border: 1.5px solid; outline: 2.7px solid }
      #b { border: 1.5px solid }
    </style><div id=a></div><div id=b></div>)"};
    // 3 device pixels at zoom 2, and 5.4 snapped to 5.
    ComputedStyleExtractor ea {&fixture.ById(u8"a")};
    CHECK(Computed(ea, css::PropertyId::BorderTopWidth) == "1.5px");
    CHECK(Computed(ea, css::PropertyId::OutlineWidth) == "2.5px");
    ComputedStyleExtractor eb {&fixture.ById(u8"b")};
    CHECK(Computed(eb, css::PropertyId::BorderTopWidth) == "1px");
  }

  TEST_CASE("ComputedStyleExtractor: every font property keeps its own value",
            "[Style][ComputedStyleExtractor]")
  {
    struct FontProperty
    {
      css::PropertyId Id;
      utf8_string Name;
      std::string Value;
    };
    using enum css::PropertyId;
    const List<FontProperty> properties {
      {FontFeatureSettings, u8"font-feature-settings", "\"ss01\""},
      {FontKerning, u8"font-kerning", "none"},
      {FontOpticalSizing, u8"font-optical-sizing", "none"},
      {FontPalette, u8"font-palette", "dark"},
      {FontSizeAdjust, u8"font-size-adjust", "0.5"},
      {FontStyle, u8"font-style", "italic"},
      {FontSynthesisSmallCaps, u8"font-synthesis-small-caps", "none"},
      {FontSynthesisStyle, u8"font-synthesis-style", "auto"},
      {FontSynthesisWeight, u8"font-synthesis-weight", "none"},
      {FontVariantAlternates, u8"font-variant-alternates", "historical-forms"},
      {FontVariantCaps, u8"font-variant-caps", "small-caps"},
      {FontVariantEastAsian, u8"font-variant-east-asian", "jis78 full-width ruby"},
      {FontVariantEmoji, u8"font-variant-emoji", "text"},
      {FontVariantLigatures, u8"font-variant-ligatures",
       "no-common-ligatures discretionary-ligatures historical-ligatures no-contextual"},
      {FontVariantNumeric, u8"font-variant-numeric",
       "lining-nums tabular-nums diagonal-fractions ordinal slashed-zero"},
      {FontVariantPosition, u8"font-variant-position", "super"},
      {FontVariationSettings, u8"font-variation-settings", "\"wght\" 500"},
      {FontWeight, u8"font-weight", "300"},
      {FontWidth, u8"font-width", "75%"},
      {TextAutospace, u8"text-autospace", "no-autospace"},
      {TextRendering, u8"text-rendering", "geometricprecision"},
      {TextSpacingTrim, u8"text-spacing-trim", "trim-all"},
    };

    utf8_string style;
    for (const auto &property : properties)
    {
      style += property.Name + u8": " + utf8_string(property.Value.begin(), property.Value.end()) + u8"; ";
    }
    ResolverFixture fixture {u8"<!DOCTYPE html><style>#a { " + style
                               + u8"}</style><div id=a><div id=child></div></div>",
                             WithView::No};
    ComputedStyleExtractor parent {&fixture.ById(u8"a")};
    ComputedStyleExtractor child {&fixture.ById(u8"child")};
    for (const auto &property : properties)
    {
      CAPTURE(property.Value);
      CHECK(Computed(parent, property.Id) == property.Value);
      CHECK(Computed(child, property.Id) == property.Value);
    }
  }

  TEST_CASE("ComputedStyleExtractor: auto colours", "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8"<!DOCTYPE html><div id=a style='color: rgb(0, 0, 255)'></div>"
                             u8"<div id=b style='caret-color: red'></div>",
                             WithView::No};
    ComputedStyleExtractor automatic {&fixture.ById(u8"a")};
    CHECK(Computed(automatic, css::PropertyId::CaretColor) == "rgb(0, 0, 255)");
    CHECK(Computed(automatic, css::PropertyId::AccentColor) == "auto");
    CHECK(Computed(ComputedStyleExtractor {&fixture.ById(u8"b")}, css::PropertyId::CaretColor)
          == "rgb(255, 0, 0)");
  }

  TEST_CASE("ComputedStyleExtractor: counters are in the order they're written",
            "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { counter-reset: zeta 1 alpha 2 mid 3 beta 4 a 5; counter-increment: a mid 2 zeta a 3;
           counter-set: none }
    </style><div id=a></div>)"};
    ComputedStyleExtractor ea {&fixture.ById(u8"a")};
    CHECK(Computed(ea, css::PropertyId::CounterReset) == "zeta 1 alpha 2 mid 3 beta 4 a 5");
    CHECK(Computed(ea, css::PropertyId::CounterIncrement) == "a 4 mid 2 zeta 1");
    CHECK(Computed(ea, css::PropertyId::CounterSet) == "none");
  }

  TEST_CASE("ComputedStyleExtractor: the text of computed values parses back into them",
            "[Style][ComputedStyleExtractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { animation: 2s ease-in 1s infinite reverse both paused spin; transition: opacity 1s;
           background: url(https://example.com/a.png) no-repeat 10px 20px / cover, rgb(0, 128, 0); mask: none;
           grid-template: [a] 10px [b] / 1fr repeat(2, 20px); counter-increment: c 2; content: "x";
           box-shadow: 1px 1px red; text-shadow: 2px 2px blue; offset: 10px 20px; scale: 2;
           translate: 1px 2px; rotate: 10deg; font-variant: small-caps; text-wrap: nowrap balance;
           line-clamp: 3; container: card / inline-size; view-timeline: --v inline; scroll-timeline: --s }
    </style><div id=a></div>)"};
    ComputedStyleExtractor ea {&fixture.ById(u8"a")};
    CHECK(Computed(ea, css::PropertyId::AnimationName) == "spin");
    CHECK(Computed(ea, css::PropertyId::AnimationDuration) == "2s");
    CHECK(Computed(ea, css::PropertyId::GridTemplateColumns) == "1fr repeat(2, 20px)");
    CHECK(Computed(ea, css::PropertyId::GridTemplateRows) == "[a] 10px [b]");
    CHECK(Computed(ea, css::PropertyId::BackgroundImage) == "url(\"https://example.com/a.png\"), none");
    CHECK(Computed(ea, css::PropertyId::BackgroundRepeat) == "no-repeat, repeat");
    CHECK(Computed(ea, css::PropertyId::BoxShadow) == "rgb(255, 0, 0) 1px 1px 0px 0px");
    CHECK(Computed(ea, css::PropertyId::Content) == "\"x\"");
    CHECK(Computed(ea, css::PropertyId::CounterIncrement) == "c 2");
    CHECK(Computed(ea, css::PropertyId::Scale) == "2");
    CHECK(Computed(ea, css::PropertyId::Animation) == "2s ease-in 1s infinite reverse both paused spin");
    CHECK(Computed(ea, css::PropertyId::Transition) == "opacity 1s");
    CHECK(Computed(ea, css::PropertyId::Container) == "card / inline-size");
    CHECK(Computed(ea, css::PropertyId::TextWrap) == "nowrap balance");
    CHECK(Computed(ea, css::PropertyId::Background)
          == "url(\"https://example.com/a.png\") no-repeat scroll 10px 20px / cover padding-box border-box, "
             "rgb(0, 128, 0) none repeat scroll 0% 0% / auto auto padding-box border-box");
    CHECK(Computed(ea, css::PropertyId::Mask) == "none");
    CHECK(Computed(ea, css::PropertyId::Offset) == "10px 20px");
    CHECK(Computed(ea, css::PropertyId::FontVariant) == "small-caps");
    CHECK(Computed(ea, css::PropertyId::ViewTimeline) == "--v inline");

    // Parsing a computed value's text gives a value with the same text.
    for (auto property : css::ComputedPropertyIds)
    {
      CAPTURE(css::tests::ToNarrow(css::ToString(property)));
      auto direct = Computed(ea, property);
      if (css::IsShorthand(property))
      {
        continue;
      }
      auto value = ea.GetProperty(property);
      if (!value)
      {
        CHECK(direct.empty());
        continue;
      }
      CHECK(direct == css::tests::ToNarrow(value->CssText()));
    }
  }
}
