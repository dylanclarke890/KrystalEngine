#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/MixBlendMode.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/FillRule.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeLinecap.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeLinejoin.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipRule.hpp"
#include "Krystal.Web/CSS/Overscroll/Computed/OverscrollBehavior.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Properties/PropertyParser.hpp"
#include "Krystal.Web/CSS/ScrollAnchoring/Computed/OverflowAnchor.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Values/Keywords/PlatformKeywords.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    template <typename T>
    KRYS_NODISCARD bool RoundTrips(std::initializer_list<T> values)
    {
      for (auto value : values)
      {
        if (FromKeywordId<T>(ToKeywordId(value)) != value)
        {
          return false;
        }
      }
      return true;
    }
  }

  TEST_CASE("KeywordEnum", "[CSS][KeywordEnum]")
  {
    SECTION("Enumerators named as their keywords")
    {
      CHECK(ToKeywordId(css::computed::ColumnFill::Balance) == KeywordId::Balance);
      CHECK(ToKeywordId(css::computed::OverflowWrap::Anywhere) == KeywordId::Anywhere);
      CHECK(FromKeywordId<css::computed::ColumnFill>(KeywordId::Auto) == css::computed::ColumnFill::Auto);
      CHECK(RoundTrips({css::computed::ColumnSpan::All, css::computed::ColumnSpan::None}));
      CHECK(RoundTrips({css::computed::Visibility::Visible, css::computed::Visibility::Hidden,
                        css::computed::Visibility::Collapse}));
      CHECK(RoundTrips({css::computed::FlexDirection::Row, css::computed::FlexDirection::RowReverse,
                        css::computed::FlexDirection::Column, css::computed::FlexDirection::ColumnReverse}));
      CHECK(RoundTrips({TextOrientation::Mixed, TextOrientation::Upright, TextOrientation::Sideways}));
      CHECK(RoundTrips({css::computed::PointerEvents::Auto, css::computed::PointerEvents::None,
                        css::computed::PointerEvents::Stroke}));
      CHECK(RoundTrips({ScrollAxis::Block, ScrollAxis::Inline, ScrollAxis::X, ScrollAxis::Y}));
      CHECK(
        RoundTrips({CompositeOperation::Replace, CompositeOperation::Add, CompositeOperation::Accumulate}));
      CHECK(RoundTrips({FontVariantEmoji::Normal, FontVariantEmoji::Text, FontVariantEmoji::Emoji,
                        FontVariantEmoji::Unicode}));
      CHECK(RoundTrips({BlendMode::Normal, BlendMode::Multiply, BlendMode::PlusLighter}));
      CHECK(RoundTrips({css::computed::MixBlendMode::Normal, css::computed::MixBlendMode::ColorDodge,
                        css::computed::MixBlendMode::PlusLighter}));
      CHECK(RoundTrips({css::computed::StrokeLinecap::Butt, css::computed::StrokeLinecap::Round,
                        css::computed::StrokeLinecap::Square}));
      CHECK(RoundTrips({css::computed::StrokeLinejoin::Miter, css::computed::StrokeLinejoin::Round,
                        css::computed::StrokeLinejoin::Bevel}));
      CHECK(RoundTrips({css::computed::OverscrollBehavior::Auto, css::computed::OverscrollBehavior::Contain,
                        css::computed::OverscrollBehavior::None}));
      CHECK(RoundTrips({css::computed::OverflowAnchor::Auto, css::computed::OverflowAnchor::None}));
    }

    SECTION("Conversions to the painting and scrolling enums")
    {
      for (auto mode = css::computed::MixBlendMode::Normal;;
           mode = static_cast<css::computed::MixBlendMode>(ToUnderlying(mode) + 1))
      {
        CHECK(ToKeywordId(ConvertToPlatform(mode)) == ToKeywordId(mode));
        if (mode == MaxEnumValue(css::computed::MixBlendMode {}))
        {
          break;
        }
      }
      STATIC_CHECK(ConvertToPlatform(css::computed::FillRule::Evenodd) == WindRule::EvenOdd);
      STATIC_CHECK(ConvertToPlatform(css::computed::ClipRule::Nonzero) == WindRule::NonZero);
      STATIC_CHECK(ConvertToPlatform(css::computed::StrokeLinecap::Square) == LineCap::Square);
      STATIC_CHECK(ConvertToPlatform(css::computed::StrokeLinejoin::Bevel) == LineJoin::Bevel);
      STATIC_CHECK(ConvertToPlatform(css::computed::OverscrollBehavior::Contain)
                   == OverscrollBehavior::Contain);
    }

    SECTION("Other names, and aliases")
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
      CHECK(RoundTrips({css::computed::UnicodeBidi::Normal, css::computed::UnicodeBidi::Embed,
                        css::computed::UnicodeBidi::Override, css::computed::UnicodeBidi::Isolate,
                        css::computed::UnicodeBidi::Plaintext, css::computed::UnicodeBidi::IsolateOverride}));
      CHECK(RoundTrips({StyleWritingMode::HorizontalTb, StyleWritingMode::VerticalRl,
                        StyleWritingMode::VerticalLr, StyleWritingMode::SidewaysRl,
                        StyleWritingMode::SidewaysLr}));
      CHECK(RoundTrips({text::TextDirection::LTR, text::TextDirection::RTL}));
      CHECK(RoundTrips({css::computed::FillRule::Nonzero, css::computed::FillRule::Evenodd}));
      CHECK(RoundTrips({css::computed::GeometryBox::MarginBox, css::computed::GeometryBox::BorderBox,
                        css::computed::GeometryBox::PaddingBox, css::computed::GeometryBox::ContentBox,
                        css::computed::GeometryBox::FillBox, css::computed::GeometryBox::StrokeBox,
                        css::computed::GeometryBox::ViewBox}));
      CHECK(RoundTrips({css::computed::ImageRendering::Auto, css::computed::ImageRendering::CrispEdges,
                        css::computed::ImageRendering::Pixelated}));
      CHECK(RoundTrips({Kerning::Auto, Kerning::Normal, Kerning::NoShift}));
      CHECK(RoundTrips({FontVariantCaps::Normal, FontVariantCaps::Small, FontVariantCaps::AllSmall,
                        FontVariantCaps::Petite, FontVariantCaps::AllPetite, FontVariantCaps::Unicase,
                        FontVariantCaps::Titling}));

      // Aliases map to their canonical value.
      CHECK(FromKeywordId<Kerning>(KeywordId::None) == Kerning::NoShift);
      CHECK(FromKeywordId<css::computed::BreakBetween>(KeywordId::Left)
            == css::computed::BreakBetween::LeftPage);

      CHECK(FromKeywordId<css::FontTechnology>(KeywordId::Palettes) == css::FontTechnology::Palettes);
      CHECK_FALSE(FromKeywordId<css::FontTechnology>(KeywordId::Auto));
    }
  }
}
