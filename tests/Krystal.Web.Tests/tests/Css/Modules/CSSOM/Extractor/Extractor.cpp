#include "Krystal.Web/Css/Modules/CSSOM/Extractor/Extractor.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ResolverTestUtils.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Value.hpp"
#include "Krystal.Web/Css/Values/ValuePool.hpp"
#include "Krystal.Web/Dom/Nodes/Text.hpp"

namespace krys::web::style::tests
{
  namespace
  {
    KRYS_NODISCARD std::string Computed(const Extractor &extractor, css::PropertyId property)
    {
      return css::tests::ToNarrow(
        extractor.PropertyValueSerialisation(property, css::DefaultSerialisationContext()));
    }

    KRYS_NODISCARD std::string ComputedValue(const Extractor &extractor, css::PropertyId property)
    {
      auto value = extractor.PropertyValue(property);
      REQUIRE(value);
      return css::tests::ToNarrow(value->CssText(css::DefaultSerialisationContext()));
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Extractor: longhands", "[Style][Extractor]")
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
    Extractor ea {&a};
    Extractor eb {&b};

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
    CHECK(css::tests::ToNarrow(ea.PropertyValue(css::PropertyId::Transform, Extractor::UpdateLayout::Yes,
                                                ExtractorState::PropertyValueType::Computed)
                                 ->CssText(css::DefaultSerialisationContext()))
          == "rotate(45deg)");

    CHECK(Computed(ea, css::PropertyId::CounterReset) != "none");
    CHECK(Computed(ea, css::PropertyId::CounterIncrement) == "none");

    // Logical properties resolve against the writing mode.
    CHECK(Computed(eb, css::PropertyId::MarginInlineStart) == "7px");
    CHECK(Computed(eb, css::PropertyId::MarginRight) == "7px");
    CHECK(Computed(eb, css::PropertyId::Direction) == "rtl");

    // The document element's direction is its initial value unless it is set explicitly.
    Extractor root {fixture.Document->DocumentElement().get()};
    CHECK(Computed(root, css::PropertyId::Direction) == "ltr");

    CHECK(ComputedValue(ea, css::PropertyId::Color) == "rgb(0, 0, 255)");
    CHECK(Computed(ea, css::PropertyId::WhiteSpace) == "pre");
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Extractor: shorthands", "[Style][Extractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { margin: 1px 2px; padding: 3px; border-radius: 1px 2px; gap: 4px 5px; flex-flow: column wrap;
           border: 2px solid rgb(255, 0, 0); text-decoration: underline; overflow: hidden scroll;
           columns: 3; font: italic 12px/2 serif }
      #b { border-top: 1px solid; border-bottom: 2px solid; flex-flow: row wrap;
           font: italic small-caps bold condensed 10px "a b", serif }
      #c { font: 10px serif; font-kerning: none }
    </style><div id=a></div><div id=b></div><div id=c></div>)"};
    Extractor ea {&fixture.ById(u8"a")};
    Extractor eb {&fixture.ById(u8"b")};
    Extractor ec {&fixture.ById(u8"c")};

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

  TEST_CASE_METHOD(css::tests::ValueFixture, "Extractor: pair shorthands", "[Style][Extractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { contain-intrinsic-size: auto 10px; overscroll-behavior: contain }
      #b { contain-intrinsic-size: 10px auto none }
    </style><div id=a></div><div id=b></div>)"};
    Extractor ea {&fixture.ById(u8"a")};
    Extractor eb {&fixture.ById(u8"b")};

    CHECK(Computed(ea, css::PropertyId::ContainIntrinsicSize) == "auto 10px");
    CHECK(Computed(eb, css::PropertyId::ContainIntrinsicSize) == "10px auto none");
    CHECK(Computed(ea, css::PropertyId::OverscrollBehavior) == "contain");
    CHECK(Computed(eb, css::PropertyId::OverscrollBehavior) == "auto");
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Extractor: border-spacing", "[Style][Extractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { border-spacing: 1px 2px }
      #b { border-spacing: 3px }
    </style><div id=a></div><div id=b></div>)"};
    Extractor ea {&fixture.ById(u8"a")};
    Extractor eb {&fixture.ById(u8"b")};

    CHECK(Computed(ea, css::PropertyId::BorderSpacing) == "1px 2px");
    CHECK(Computed(eb, css::PropertyId::BorderSpacing) == "3px");
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Extractor: overscroll-behavior with different longhands",
                   "[Style][Extractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { overscroll-behavior: contain none }
      #b { overscroll-behavior: auto contain }
    </style><div id=a></div><div id=b></div>)"};
    Extractor ea {&fixture.ById(u8"a")};
    Extractor eb {&fixture.ById(u8"b")};

    CHECK(Computed(ea, css::PropertyId::OverscrollBehavior) == "contain none");
    CHECK(Computed(eb, css::PropertyId::OverscrollBehavior) == "auto contain");
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Extractor: page-break-* with legacy keywords",
                   "[Style][Extractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { break-after: page; break-before: avoid; break-inside: auto }
      #b { page-break-after: always; page-break-before: auto; page-break-inside: avoid }
    </style><div id=a></div><div id=b></div>)"};
    Extractor ea {&fixture.ById(u8"a")};
    Extractor eb {&fixture.ById(u8"b")};

    CHECK(Computed(ea, css::PropertyId::PageBreakAfter) == "always");
    CHECK(Computed(ea, css::PropertyId::PageBreakBefore) == "avoid");
    CHECK(Computed(ea, css::PropertyId::PageBreakInside) == "auto");
    CHECK(Computed(eb, css::PropertyId::BreakAfter) == "page");
    CHECK(Computed(eb, css::PropertyId::PageBreakAfter) == "always");
    CHECK(Computed(eb, css::PropertyId::PageBreakBefore) == "auto");
    CHECK(Computed(eb, css::PropertyId::PageBreakInside) == "avoid");
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Extractor: page-break-* with break-* values",
                   "[Style][Extractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { break-after: left; break-before: right; break-inside: avoid-page }
      #b { break-after: column; break-before: recto; break-inside: avoid-column }
      #c { break-after: avoid-page; break-before: verso }
    </style><div id=a></div><div id=b></div><div id=c></div>)"};
    Extractor ea {&fixture.ById(u8"a")};
    Extractor eb {&fixture.ById(u8"b")};
    Extractor ec {&fixture.ById(u8"c")};

    CHECK(Computed(ea, css::PropertyId::PageBreakAfter) == "left");
    CHECK(Computed(ea, css::PropertyId::PageBreakBefore) == "right");
    CHECK(Computed(ea, css::PropertyId::PageBreakInside).empty());
    CHECK(Computed(eb, css::PropertyId::PageBreakAfter).empty());
    CHECK(Computed(eb, css::PropertyId::PageBreakBefore).empty());
    CHECK(Computed(eb, css::PropertyId::PageBreakInside).empty());
    CHECK(Computed(ec, css::PropertyId::PageBreakAfter).empty());
    CHECK(Computed(ec, css::PropertyId::PageBreakBefore).empty());
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Extractor: custom properties and copies", "[Style][Extractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { --x: 1px  2px; color: rgb(1, 2, 3) }
    </style><div id=a><span id=b></span></div>)"};
    Extractor ea {&fixture.ById(u8"a")};
    Extractor eb {&fixture.ById(u8"b")};

    CHECK(
      css::tests::ToNarrow(ea.CustomPropertyValueSerialisation(u8"--x", css::DefaultSerialisationContext()))
      == "1px  2px");
    CHECK(
      css::tests::ToNarrow(eb.CustomPropertyValueSerialisation(u8"--x", css::DefaultSerialisationContext()))
      == "1px  2px");
    CHECK(ea.CustomPropertyValueSerialisation(u8"--y", css::DefaultSerialisationContext()).empty());
    CHECK_FALSE(ea.CustomPropertyValue(u8"--y"));
    REQUIRE(ea.CustomPropertyValue(u8"--x"));

    auto copy = ea.CopyProperties();
    CHECK(css::tests::ToNarrow(copy->GetPropertyValue(css::PropertyId::Color)) == "rgb(1, 2, 3)");

    auto value = ea.PropertyValue(css::PropertyId::Color);
    CHECK(ea.PropertyMatches(css::PropertyId::Color, value.get()));
    CHECK_FALSE(eb.PropertyMatches(css::PropertyId::Display, value.get()));

    // Whether a declaration is redundant: its value is compared with the computed one, and a font size
    // keyword with the keyword the size came from.
    ResolverFixture sizes {u8R"(<!DOCTYPE html>
      <div id=a style="font-size: large; width: 20px; font-weight: bold; display: flex"></div>)"};
    Extractor es {&sizes.ById(u8"a")};
    auto matches = [&](css::PropertyId property, utf8_stringview text)
    {
      auto parsed = css::PropertyParser::ParseStylePropertyLonghand(property, CSSOMString {text},
                                                                    css::StrictParserContext());
      REQUIRE(parsed);
      return es.PropertyMatches(property, parsed.get());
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
      auto declared = declarations->GetPropertyCSSValue(property);
      REQUIRE(declared);
      CHECK(Is<css::TypedValueBase>(*declared));
    }

    // An extractor for a text node uses its parent element.
    auto text = fixture.Document->CreateTextNode(u8"t");
    REQUIRE_FALSE(fixture.ById(u8"a").AppendChild(*text).HasException());
    Extractor et {static_cast<Node *>(text.get())};
    CHECK(Computed(et, css::PropertyId::Color) == "rgb(1, 2, 3)");
    Extractor none {static_cast<Node *>(nullptr)};
    CHECK(Computed(none, css::PropertyId::Color).empty());
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "Extractor: the text of computed values parses back into them",
                   "[Style][Extractor]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { animation: 2s ease-in 1s infinite reverse both paused spin; transition: opacity 1s;
           background: url(https://example.com/a.png) no-repeat 10px 20px / cover, rgb(0, 128, 0); mask: none;
           grid-template: [a] 10px [b] / 1fr repeat(2, 20px); counter-increment: c 2; content: "x";
           box-shadow: 1px 1px red; text-shadow: 2px 2px blue; offset: 10px 20px; scale: 2;
           translate: 1px 2px; rotate: 10deg; font-variant: small-caps; text-wrap: nowrap balance;
           line-clamp: 3; container: card / inline-size; view-timeline: --v inline; scroll-timeline: --s }
    </style><div id=a></div>)"};
    Extractor ea {&fixture.ById(u8"a")};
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
             "rgb(0, 128, 0) none repeat scroll 0% 0% / auto padding-box border-box");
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
      auto value = ea.PropertyValue(property);
      if (!value)
      {
        CHECK(direct.empty());
        continue;
      }
      CHECK(direct == css::tests::ToNarrow(value->CssText(css::DefaultSerialisationContext())));
    }
  }
}
