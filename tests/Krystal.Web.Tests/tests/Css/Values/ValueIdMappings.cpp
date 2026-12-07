#include "Krystal.Web/Css/Values/ValueIdMappings.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    template <typename T>
    KRYS_NODISCARD bool RoundTrips(std::initializer_list<T> values)
    {
      for (auto value : values)
      {
        if (FromValueId<T>(web::ToValueId(value)) != value)
        {
          return false;
        }
      }
      return true;
    }

    template <typename T>
    KRYS_NODISCARD ValueId Represented(T value)
    {
      return style::valueRepresentation(value, []<ValueId Id>(KeywordValueConstant<Id>) { return Id; });
    }
  }

  TEST_CASE("ValueIdMappings", "[CSS][ValueIdMappings]")
  {
    SECTION("Generated mappings")
    {
      CHECK(web::ToValueId(css::computed::ColumnFill::Balance) == ValueId::Balance);
      CHECK(FromValueId<css::computed::ColumnFill>(ValueId::Auto) == css::computed::ColumnFill::Auto);
      CHECK(RoundTrips({css::computed::ColumnSpan::All, css::computed::ColumnSpan::None}));
      CHECK(RoundTrips({css::computed::Visibility::Visible, css::computed::Visibility::Hidden,
                        css::computed::Visibility::Collapse}));
      CHECK(RoundTrips({css::computed::FlexDirection::Row, css::computed::FlexDirection::RowReverse,
                        css::computed::FlexDirection::Column, css::computed::FlexDirection::ColumnReverse}));
      CHECK(RoundTrips({TextOrientation::Mixed, TextOrientation::Upright, TextOrientation::Sideways}));
      CHECK(RoundTrips({PointerEvents::Auto, PointerEvents::None, PointerEvents::Stroke}));
      CHECK(RoundTrips({ScrollAxis::Block, ScrollAxis::Inline, ScrollAxis::X, ScrollAxis::Y}));
      CHECK(
        RoundTrips({CompositeOperation::Replace, CompositeOperation::Add, CompositeOperation::Accumulate}));
      CHECK(RoundTrips({FontVariantEmoji::Normal, FontVariantEmoji::Text, FontVariantEmoji::Emoji,
                        FontVariantEmoji::Unicode}));
      CHECK(RoundTrips({BlendMode::Normal, BlendMode::Multiply, BlendMode::PlusLighter}));
    }

    SECTION("Value representations")
    {
      CHECK(Represented(css::computed::ColumnFill::Balance) == ValueId::Balance);
      CHECK(Represented(css::computed::Visibility::Collapse) == ValueId::Collapse);
      CHECK(Represented(css::computed::OverflowWrap::Anywhere) == ValueId::Anywhere);
    }

    SECTION("Hand-written mappings")
    {
      CHECK(RoundTrips({css::computed::BorderStyle::None, css::computed::BorderStyle::Hidden,
                        css::computed::BorderStyle::Inset, css::computed::BorderStyle::Groove,
                        css::computed::BorderStyle::Outset, css::computed::BorderStyle::Ridge,
                        css::computed::BorderStyle::Dotted, css::computed::BorderStyle::Dashed,
                        css::computed::BorderStyle::Solid, css::computed::BorderStyle::Double}));
      CHECK(RoundTrips(
        {css::computed::Display::Inline, css::computed::Display::Block, css::computed::Display::ListItem,
         css::computed::Display::InlineBlock, css::computed::Display::Table, css::computed::Display::Flex,
         css::computed::Display::Grid, css::computed::Display::None, css::computed::Display::Contents}));
      CHECK(RoundTrips({css::computed::CursorType::Auto, css::computed::CursorType::Pointer,
                        css::computed::CursorType::ZoomOut, css::computed::CursorType::Copy,
                        css::computed::CursorType::None}));
      CHECK(RoundTrips({css::computed::Appearance::None, css::computed::Appearance::Auto,
                        css::computed::Appearance::Checkbox, css::computed::Appearance::TextField}));
      CHECK(RoundTrips({UnicodeBidi::Normal, UnicodeBidi::Embed, UnicodeBidi::Override, UnicodeBidi::Isolate,
                        UnicodeBidi::Plaintext, UnicodeBidi::IsolateOverride}));
      CHECK(RoundTrips({StyleWritingMode::HorizontalTb, StyleWritingMode::VerticalRl,
                        StyleWritingMode::VerticalLr, StyleWritingMode::SidewaysRl,
                        StyleWritingMode::SidewaysLr}));
      CHECK(RoundTrips({text::TextDirection::LTR, text::TextDirection::RTL}));
      CHECK(RoundTrips({WindRule::NonZero, WindRule::EvenOdd}));
      CHECK(RoundTrips({CSSBoxType::MarginBox, CSSBoxType::BorderBox, CSSBoxType::PaddingBox,
                        CSSBoxType::ContentBox, CSSBoxType::FillBox, CSSBoxType::StrokeBox,
                        CSSBoxType::ViewBox}));
      CHECK(RoundTrips({css::computed::ImageRendering::Auto, css::computed::ImageRendering::CrispEdges,
                        css::computed::ImageRendering::Pixelated}));
      CHECK(RoundTrips({Kerning::Auto, Kerning::Normal, Kerning::NoShift}));
      CHECK(RoundTrips({FontVariantCaps::Normal, FontVariantCaps::Small, FontVariantCaps::AllSmall,
                        FontVariantCaps::Petite, FontVariantCaps::AllPetite, FontVariantCaps::Unicase,
                        FontVariantCaps::Titling}));

      // Aliases map to their canonical value.
      CHECK(FromValueId<css::computed::Overflow>(ValueId::Overlay) == css::computed::Overflow::Auto);
      CHECK(FromValueId<Kerning>(ValueId::None) == Kerning::NoShift);
      CHECK(FromValueId<css::computed::BreakBetween>(ValueId::Left) == css::computed::BreakBetween::LeftPage);

      CHECK(FromValueId<css::FontTechnology>(ValueId::Palettes) == css::FontTechnology::Palettes);
      CHECK(FromValueId<css::FontTechnology>(ValueId::Auto) == css::FontTechnology::Invalid);
    }

    SECTION("FromCSSValue")
    {
      CHECK(FromCSSValue<css::computed::Visibility>(*PropertyParser::ParseStylePropertyLonghand(
              PropertyId::Visibility, u8"hidden", StrictParserContext()))
            == css::computed::Visibility::Hidden);
    }
  }
}
