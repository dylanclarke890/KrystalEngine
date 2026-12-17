#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/Animations/Computed/AnimationComposition.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/MixBlendMode.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/FillRule.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeLinecap.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeLinejoin.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontKerning.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontOpticalSizing.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSynthesisSmallCaps.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSynthesisStyle.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSynthesisWeight.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantCaps.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantEmoji.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantPosition.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipRule.hpp"
#include "Krystal.Web/CSS/Overscroll/Computed/OverscrollBehavior.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Properties/PropertyParser.hpp"
#include "Krystal.Web/CSS/ScrollAnchoring/Computed/OverflowAnchor.hpp"
#include "Krystal.Web/CSS/SVG/Computed/TextRendering.hpp"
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

    /// @brief Whether each value of @p T has a keyword, and an engine value of its own.
    template <typename T>
    KRYS_NODISCARD bool ConvertsToPlatformAndBack()
    {
      for (uint32 i = 0; i <= static_cast<uint32>(MaxEnumValue(T {})); ++i)
      {
        auto value = static_cast<T>(i);
        if (!RoundTrips({value}) || ConvertFromPlatform<T>(ConvertToPlatform(value)) != value)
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

    SECTION("Conversions to the engine's enums")
    {
      CHECK(ConvertsToPlatformAndBack<css::computed::AnimationComposition>());
      CHECK(ConvertsToPlatformAndBack<css::computed::MixBlendMode>());
      CHECK(ConvertsToPlatformAndBack<css::computed::FontKerning>());
      CHECK(ConvertsToPlatformAndBack<css::computed::FontOpticalSizing>());
      CHECK(ConvertsToPlatformAndBack<css::computed::FontSynthesisWeight>());
      CHECK(ConvertsToPlatformAndBack<css::computed::FontSynthesisStyle>());
      CHECK(ConvertsToPlatformAndBack<css::computed::FontSynthesisSmallCaps>());
      CHECK(ConvertsToPlatformAndBack<css::computed::FontVariantCaps>());
      CHECK(ConvertsToPlatformAndBack<css::computed::FontVariantEmoji>());
      CHECK(ConvertsToPlatformAndBack<css::computed::FontVariantPosition>());
      CHECK(ConvertsToPlatformAndBack<css::computed::TextRendering>());
      STATIC_CHECK(ConvertToPlatform(css::computed::MixBlendMode::PlusLighter) == BlendMode::PlusLighter);
      STATIC_CHECK(ConvertToPlatform(css::computed::FontKerning::None) == Kerning::NoShift);
      STATIC_CHECK(ConvertToPlatform(css::computed::FontSynthesisStyle::None)
                   == FontSynthesisLonghandValue::None);
      STATIC_CHECK(ConvertToPlatform(css::computed::FontVariantCaps::TitlingCaps)
                   == FontVariantCaps::Titling);
      STATIC_CHECK(ConvertToPlatform(css::computed::FontVariantPosition::Super)
                   == FontVariantPosition::Superscript);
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

      // Aliases map to their canonical value.
      CHECK(FromKeywordId<css::computed::FontKerning>(KeywordId::None) == css::computed::FontKerning::None);
      CHECK(FromKeywordId<css::computed::BreakBetween>(KeywordId::Left)
            == css::computed::BreakBetween::LeftPage);

      CHECK(FromKeywordId<css::FontTechnology>(KeywordId::Palettes) == css::FontTechnology::Palettes);
      CHECK_FALSE(FromKeywordId<css::FontTechnology>(KeywordId::Auto));
    }
  }
}
