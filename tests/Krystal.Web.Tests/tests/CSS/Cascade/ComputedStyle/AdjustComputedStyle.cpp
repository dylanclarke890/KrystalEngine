#include "Krystal.Web/CSS/Cascade/ComputedStyle/AdjustComputedStyle.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/RuleTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web/CSS/Align/Computed/JustifyItems.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Cascade/MatchResult.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/CSS/PointerEvents/Computed/TouchAction.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/StyleChange.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Transforms/Used/TransformStyle.hpp"
#include "Krystal.Web/CSS/WritingModes/PrincipalWritingMode.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Parser/DocumentParser.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"

namespace krys::web::css::tests
{
  using web::tests::ParseDocument;

  namespace
  {
    struct AdjusterFixture
    {
      Ref<HTMLDocument> Document {ParseDocument(u8R"(<!DOCTYPE html><body><div id=parent>
        <div id=div></div><span id=span></span><img id=img><table id=table></table><ruby id=ruby></ruby>
        <textarea id=textarea></textarea><input id=password type=PassWord><marquee id=marquee></marquee>
        <legend id=legend></legend><rt id=rt></rt>
        <svg id=svg><circle id=circle /><svg id=inner /><foreignObject id=foreignObject><svg id=nested /></foreignObject></svg>
      </div></body>)")};

      /// @brief The mode declarations are parsed in.
      css::ParserMode Mode {css::ParserMode::HTMLStandard};

      KRYS_NODISCARD Element &ById(DOMStringView id) const noexcept
      {
        auto element = Document->GetElementById(id);
        krys_assert(element);
        return *element;
      }

      /// @brief The style the builder computes from the author's `css` for `element`, inheriting from
      /// `parent` (the document's default style if null) as the resolver does, before adjusting.
      KRYS_NODISCARD UniquePtr<ComputedStyle> Build(utf8_stringview css, const Element *element = nullptr,
                                                    const ComputedStyle *parent = nullptr) noexcept
      {
        auto defaultStyle = StyleResolver::DefaultStyleForElement(*Document, nullptr);
        auto style = StyleResolver::DefaultStyleForElement(*Document, nullptr);
        if (parent)
        {
          Inheritance::Inherit(*style, *parent);
        }
        auto matched = MatchResult::Create();
        matched->AuthorDeclarations.push_back(MatchedProperties {
          .Properties = css::tests::ParseDeclarations(css, Mode)->ImmutableCopyIfNeeded()});
        ComputedStyleBuilder builder {*style,
                                      ComputationInputs {.Document = Document,
                                                         .ParentStyle = parent ? parent : defaultStyle.get(),
                                                         .Element = ShareRefPtr(element)},
                                      *matched};
        builder.ApplyAllProperties();
        return style;
      }

      /// @brief The style of `element` from `css`, adjusted for its parent's style (and parent box style).
      KRYS_NODISCARD UniquePtr<ComputedStyle> Adjusted(utf8_stringview css, Element *element = nullptr,
                                                       const ComputedStyle *parent = nullptr,
                                                       const ComputedStyle *parentBox = nullptr) noexcept
      {
        auto defaultStyle = StyleResolver::DefaultStyleForElement(*Document, nullptr);
        auto &parentStyle = parent ? *parent : *defaultStyle;
        auto style = Build(css, element, &parentStyle);
        AdjustComputedStyle(*style,
                            {.ParentStyle = parentStyle, .ParentBoxStyle = parentBox, .Element = element});
        return style;
      }
    };
  }

  TEST_CASE_METHOD(AdjusterFixture, "AdjustComputedStyle: display", "[Style][AdjustComputedStyle]")
  {
    auto &div = ById(u8"div");

    SECTION("Blockification")
    {
      CHECK(Adjusted(u8"display: inline; float: left", &div)->Display() == css::computed::Display::Block);
      CHECK(Adjusted(u8"display: inline-flex; position: absolute", &div)->Display()
            == css::computed::Display::Flex);
      CHECK(Adjusted(u8"display: inline-table; position: fixed", &div)->Display()
            == css::computed::Display::Table);
      CHECK(Adjusted(u8"display: table-cell; float: right", &div)->Display()
            == css::computed::Display::Block);
      CHECK(Adjusted(u8"display: inline", &div)->Display() == css::computed::Display::Inline);
      // The document element is always block-level.
      CHECK(Adjusted(u8"display: inline-grid", Document->DocumentElement().get())->Display()
            == css::computed::Display::Grid);
      // <legend> is blockified.
      CHECK(Adjusted(u8"display: inline", &ById(u8"legend"))->Display() == css::computed::Display::Block);

      // A flex or grid container blockifies its children, whose float computes as usual but has no effect.
      auto flex = Adjusted(u8"display: flex");
      auto child = Adjusted(u8"display: inline; float: left", &div, flex.get());
      CHECK(child->Display() == css::computed::Display::Block);
      CHECK(child->Floating() == css::computed::Float::Left);
      CHECK(child->UsedFloat() == css::computed::Float::None);
      CHECK(Adjusted(u8"float: left", &div)->UsedFloat() == css::computed::Float::Left);

      // An out-of-flow box doesn't float.
      CHECK(Adjusted(u8"position: absolute; float: left", &div)->Floating() == css::computed::Float::None);
      CHECK(Adjusted(u8"position: relative; float: left", &div)->Floating() == css::computed::Float::Left);

      // The parent box style is the one that blockifies, not the parent style.
      auto block = Adjusted(u8"display: block");
      CHECK(Adjusted(u8"display: inline", &div, block.get(), flex.get())->Display()
            == css::computed::Display::Block);
      CHECK(Adjusted(u8"display: inline", &div, flex.get(), block.get())->Display()
            == css::computed::Display::Inline);
    }

    SECTION("Ruby")
    {
      // Ruby display types are only parsed in user agent sheets.
      Mode = css::ParserMode::UASheet;

      // Only ruby elements may have ruby display types.
      CHECK(Adjusted(u8"display: ruby", &div)->Display() == css::computed::Display::Inline);
      CHECK(Adjusted(u8"display: block ruby", &div)->Display() == css::computed::Display::Block);
      CHECK(Adjusted(u8"display: ruby", &ById(u8"ruby"))->Display() == css::computed::Display::Ruby);
      CHECK(Adjusted(u8"display: ruby-text", &div)->Display() == css::computed::Display::Inline);
      CHECK(Adjusted(u8"display: ruby-text", &ById(u8"rt"))->Display()
            == css::computed::Display::RubyAnnotation);

      // Children of ruby boxes are inlinified, unless they're out of flow.
      auto ruby = Adjusted(u8"display: ruby", &ById(u8"ruby"));
      CHECK(Adjusted(u8"display: block", &div, ruby.get())->Display() == css::computed::Display::InlineBlock);
      CHECK(Adjusted(u8"display: flex", &div, ruby.get())->Display() == css::computed::Display::InlineFlex);
      CHECK(Adjusted(u8"display: flow-root", &div, ruby.get())->Display()
            == css::computed::Display::InlineBlock);
      CHECK(Adjusted(u8"display: table-cell", &div, ruby.get())->Display()
            == css::computed::Display::TableCell);
      CHECK(Adjusted(u8"display: block; position: absolute", &div, ruby.get())->Display()
            == css::computed::Display::Block);

      // Ruby boxes are isolated.
      CHECK(ruby->UnicodeBidi() == css::computed::UnicodeBidi::Isolate);
      CHECK(Adjusted(u8"display: ruby; unicode-bidi: bidi-override", &ById(u8"ruby"))->UnicodeBidi()
            == css::computed::UnicodeBidi::IsolateOverride);
    }

    SECTION("display: contents")
    {
      CHECK(Adjusted(u8"display: contents", &div)->Display() == css::computed::Display::Contents);
      // Elements that can't be unboxed don't generate boxes.
      CHECK(Adjusted(u8"display: contents", &ById(u8"img"))->Display() == css::computed::Display::None);
      CHECK(Adjusted(u8"display: contents", &ById(u8"textarea"))->Display() == css::computed::Display::None);
      CHECK(Adjusted(u8"display: contents", &ById(u8"svg"))->Display() == css::computed::Display::None);
      CHECK(Adjusted(u8"display: contents", &ById(u8"circle"))->Display() == css::computed::Display::None);
      CHECK(Adjusted(u8"display: contents", &ById(u8"inner"))->Display() == css::computed::Display::Contents);
      // The document element is a block.
      CHECK(Adjusted(u8"display: contents", Document->DocumentElement().get())->Display()
            == css::computed::Display::Block);
      // Without an element, only ::before and ::after may have display: contents.
      CHECK(Adjusted(u8"display: contents")->Display() == css::computed::Display::None);
    }

    SECTION("Table parts")
    {
      // writing-mode doesn't apply to rows.
      auto row = Adjusted(u8"display: table-row; position: relative; writing-mode: vertical-rl", &div);
      CHECK(row->GetWritingMode().ComputedWritingMode() == StyleWritingMode::HorizontalTb);
      CHECK(row->Position() == css::computed::PositionType::Relative);

      // Tables reset the internal text-align values, which only the user agent's style sheets set.
      Mode = css::ParserMode::UASheet;
      CHECK(Adjusted(u8"text-align: -internal-center", &ById(u8"table"))->TextAlign()
            == css::computed::TextAlign::Start);
      CHECK(Adjusted(u8"text-align: -internal-center", &div)->TextAlign()
            == css::computed::TextAlign::WebKitCenter);
    }

    SECTION("Writing modes")
    {
      // An inline box in a different writing mode from its parent becomes an inline block.
      CHECK(Adjusted(u8"display: inline; writing-mode: vertical-lr", &div)->Display()
            == css::computed::Display::InlineBlock);
      CHECK(Adjusted(u8"display: inline", &div)->Display() == css::computed::Display::Inline);
    }

    SECTION("Grid auto flow")
    {
      CHECK(Adjusted(u8"display: grid", &div)->GridAutoFlow().GetDirection()
            == css::computed::GridAutoFlow::Direction::Row);
      CHECK(Adjusted(u8"display: grid; grid-auto-flow: column", &div)->GridAutoFlow().GetDirection()
            == css::computed::GridAutoFlow::Direction::Column);
    }
  }

  TEST_CASE_METHOD(AdjusterFixture, "AdjustComputedStyle: z-index, overflow and stacking",
                   "[Style][AdjustComputedStyle]")
  {
    auto &div = ById(u8"div");

    SECTION("Used z-index")
    {
      // z-index only applies to positioned boxes...
      CHECK(Adjusted(u8"z-index: 5", &div)->UsedZIndex().IsAuto());
      CHECK(Adjusted(u8"z-index: 5; position: relative", &div)->UsedZIndex() == css::computed::ZIndex {5});
      // ... and flex and grid items.
      auto flex = Adjusted(u8"display: flex");
      CHECK(Adjusted(u8"z-index: 5", &div, flex.get())->UsedZIndex() == css::computed::ZIndex {5});

      // Auto becomes 0 for stacking contexts and the document element.
      CHECK(Adjusted(u8"opacity: 0.5", &div)->UsedZIndex() == css::computed::ZIndex {0});
      CHECK(Adjusted(u8"transform: scale(2)", &div)->UsedZIndex() == css::computed::ZIndex {0});
      CHECK(Adjusted(u8"position: fixed", &div)->UsedZIndex() == css::computed::ZIndex {0});
      CHECK(Adjusted(u8"", Document->DocumentElement().get())->UsedZIndex() == css::computed::ZIndex {0});
      CHECK(Adjusted(u8"position: relative", &div)->UsedZIndex().IsAuto());
    }

    SECTION("The builder's adjustments")
    {
      // The builder already sets the used z-index that doesn't depend on the element or parent.
      CHECK(Build(u8"opacity: 0.5")->UsedZIndex() == css::computed::ZIndex {0});
      CHECK(Build(u8"z-index: 3; position: absolute")->UsedZIndex() == css::computed::ZIndex {3});
      CHECK(Build(u8"z-index: 3")->UsedZIndex().IsAuto());
    }

    SECTION("Overflow")
    {
      auto style = Adjusted(u8"overflow-x: hidden", &div);
      CHECK(style->OverflowY() == css::computed::Overflow::Auto);
      style = Adjusted(u8"overflow-y: scroll; overflow-x: clip", &div);
      CHECK(style->OverflowX() == css::computed::Overflow::Hidden);
      style = Adjusted(u8"overflow-x: clip", &div);
      CHECK(style->OverflowX() == css::computed::Overflow::Clip);
      CHECK(style->OverflowY() == css::computed::Overflow::Visible);

      // Tables only support hidden and visible.
      style = Adjusted(u8"display: table; overflow: scroll", &div);
      CHECK(style->OverflowX() == css::computed::Overflow::Visible);
      CHECK(style->OverflowY() == css::computed::Overflow::Visible);
      // Conflicting values become visible.
      style = Adjusted(u8"display: table; overflow-x: hidden; overflow-y: auto", &div);
      CHECK(style->OverflowX() == css::computed::Overflow::Visible);
      CHECK(style->OverflowY() == css::computed::Overflow::Visible);
      style = Adjusted(u8"display: table; overflow: hidden", &div);
      CHECK(style->OverflowX() == css::computed::Overflow::Hidden);
      CHECK(style->OverflowY() == css::computed::Overflow::Hidden);

      // Text areas treat visible as auto.
      style = Adjusted(u8"", &ById(u8"textarea"));
      CHECK(style->OverflowX() == css::computed::Overflow::Auto);
      CHECK(style->OverflowY() == css::computed::Overflow::Auto);
    }

    SECTION("Flattening 3D transforms")
    {
      CHECK(css::used::Preserves3D(*Adjusted(u8"transform-style: preserve-3d", &div)));
      CHECK_FALSE(css::used::Preserves3D(*Adjusted(u8"transform-style: preserve-3d; opacity: 0.5", &div)));
      CHECK_FALSE(
        css::used::Preserves3D(*Adjusted(u8"transform-style: preserve-3d; overflow: hidden", &div)));
    }
  }

  TEST_CASE_METHOD(AdjusterFixture, "AdjustComputedStyle: inherited used values",
                   "[Style][AdjustComputedStyle]")
  {
    auto &div = ById(u8"div");

    SECTION("Text decorations in effect")
    {
      auto parent = Adjusted(u8"text-decoration-line: underline", &div);
      CHECK(parent->TextDecorationLineInEffect()
            == css::computed::TextDecorationLine {css::computed::TextDecorationLine::Flag::Underline});

      auto child = Adjusted(u8"text-decoration-line: overline", &div, parent.get());
      CHECK(child->TextDecorationLineInEffect()
            == css::computed::TextDecorationLine {{css::computed::TextDecorationLine::Flag::Underline,
                                                   css::computed::TextDecorationLine::Flag::Overline}});

      // Floats, out-of-flow boxes, inline blocks and outermost <svg> elements don't inherit them.
      CHECK(Adjusted(u8"text-decoration-line: overline; float: left", &div, parent.get())
              ->TextDecorationLineInEffect()
            == css::computed::TextDecorationLine {css::computed::TextDecorationLine::Flag::Overline});
      CHECK(Adjusted(u8"display: inline-block", &div, parent.get())->TextDecorationLineInEffect().IsNone());
      CHECK(Adjusted(u8"", &ById(u8"svg"), parent.get())->TextDecorationLineInEffect().IsNone());
      CHECK(Adjusted(u8"", &ById(u8"circle"), parent.get())->TextDecorationLineInEffect()
            == css::computed::TextDecorationLine {css::computed::TextDecorationLine::Flag::Underline});
    }

    SECTION("A bare legacy justify-items computes from the parent's")
    {
      auto legacyParent = Adjusted(u8"justify-items: legacy right", &div);
      CHECK(legacyParent->JustifyItems().Legacy() == css::computed::LegacyPosition::Right);
      CHECK(Adjusted(u8"", &div, legacyParent.get(), legacyParent.get())->JustifyItems()
            == legacyParent->JustifyItems());
      CHECK(Adjusted(u8"justify-items: legacy", &div, legacyParent.get(), legacyParent.get())->JustifyItems()
            == legacyParent->JustifyItems());

      // Otherwise it's `normal`.
      auto centerParent = Adjusted(u8"justify-items: center", &div);
      CHECK(Adjusted(u8"", &div, centerParent.get(), centerParent.get())->JustifyItems().IsNormal());
    }

    SECTION("Touch action")
    {
      using TouchActions = EnumSet<web::TouchAction>;
      auto parent = Adjusted(u8"touch-action: pan-x pinch-zoom", &div);
      CHECK(ConvertToPlatform(parent->UsedTouchAction())
            == TouchActions {web::TouchAction::PanX, web::TouchAction::PinchZoom});

      // The used touch action is the intersection with the ancestors'...
      auto child = Adjusted(u8"touch-action: pan-x pan-y", &div, parent.get());
      CHECK(ConvertToPlatform(child->UsedTouchAction()) == TouchActions {web::TouchAction::PanX});
      CHECK(Adjusted(u8"touch-action: pan-y", &div, parent.get())->UsedTouchAction().IsNone());
      CHECK(Adjusted(u8"", &div, parent.get())->UsedTouchAction() == parent->UsedTouchAction());
      // ... up to the nearest scroll container.
      CHECK(Adjusted(u8"overflow: auto", &div, parent.get())->UsedTouchAction().IsAuto());
    }

    SECTION("Legacy justify-items")
    {
      auto parent = Adjusted(u8"justify-items: legacy left", &div);
      auto child = Adjusted(u8"", &div, parent.get());
      CHECK(child->JustifyItems() == parent->JustifyItems());
      CHECK_FALSE(Adjusted(u8"justify-items: center", &div, parent.get())->JustifyItems()
                  == parent->JustifyItems());
    }
  }

  TEST_CASE_METHOD(AdjusterFixture, "AdjustComputedStyle: elements", "[Style][AdjustComputedStyle]")
  {
    auto &div = ById(u8"div");

    SECTION("The used values follow the final computed ones")
    {
      // A flex item isn't a table row, so it has its own writing mode.
      auto flex = Adjusted(u8"display: flex");
      auto item = Adjusted(u8"display: table-row; writing-mode: vertical-rl", &div, flex.get());
      CHECK(item->Display() == css::computed::Display::Block);
      CHECK(item->GetWritingMode().ComputedWritingMode() == StyleWritingMode::VerticalRl);

      // The theme makes an inline control an inline block, which its parent's underline doesn't reach.
      auto underlined = Adjusted(u8"text-decoration-line: underline", &div);
      auto control = Adjusted(u8"appearance: auto; display: inline", &ById(u8"password"), underlined.get());
      CHECK(control->Display() == css::computed::Display::InlineBlock);
      CHECK(control->TextDecorationLineInEffect().IsNone());

      // SVG elements aren't positioned, so they don't stack or lose their parent's underline for it.
      auto circle = Adjusted(u8"position: fixed", &ById(u8"circle"), underlined.get());
      CHECK(circle->UsedZIndex().IsAuto());
      CHECK(circle->TextDecorationLineInEffect() == underlined->TextDecorationLineInEffect());
    }

    SECTION("Password fields")
    {
      CHECK(Adjusted(u8"", &ById(u8"password"))->TextSecurity() == css::computed::TextSecurity::Disc);
      CHECK(Adjusted(u8"", &div)->TextSecurity() == css::computed::TextSecurity::None);
    }

    SECTION("hidden=until-found")
    {
      CHECK_FALSE(Adjusted(u8"", &div)->AutoRevealsWhenFound());
      REQUIRE_FALSE(div.SetAttribute(u8"hidden", u8"Until-Found").HasException());
      CHECK(Adjusted(u8"", &div)->AutoRevealsWhenFound());
      REQUIRE_FALSE(div.SetAttribute(u8"hidden", u8"").HasException());
      CHECK_FALSE(Adjusted(u8"", &div)->AutoRevealsWhenFound());
    }

    SECTION("inert")
    {
      CHECK_FALSE(Adjusted(u8"", &div)->EffectiveInert());
      REQUIRE_FALSE(div.SetAttribute(u8"inert", u8"").HasException());
      CHECK(Adjusted(u8"", &div)->EffectiveInert());
      // The inert attribute only applies to HTML elements.
      REQUIRE_FALSE(ById(u8"circle").SetAttribute(u8"inert", u8"").HasException());
      CHECK_FALSE(Adjusted(u8"", &ById(u8"circle"))->EffectiveInert());
    }

    SECTION("SVG")
    {
      auto &svg = ById(u8"svg");
      auto &inner = ById(u8"inner");
      auto &nested = ById(u8"nested");
      CHECK(DynamicDowncast<SVGElement>(svg)->IsOutermostSVGSVGElement());
      CHECK_FALSE(DynamicDowncast<SVGElement>(svg)->IsInnerSVGSVGElement());
      CHECK_FALSE(DynamicDowncast<SVGElement>(inner)->IsOutermostSVGSVGElement());
      CHECK(DynamicDowncast<SVGElement>(inner)->IsInnerSVGSVGElement());
      // An <svg> in a <foreignObject> is an outermost one (and an inner one).
      CHECK(DynamicDowncast<SVGElement>(nested)->IsOutermostSVGSVGElement());
      CHECK_FALSE(DynamicDowncast<SVGElement>(ById(u8"circle"))->IsOutermostSVGSVGElement());

      // Only outermost <svg> elements are positioned.
      CHECK(Adjusted(u8"position: absolute", &svg)->Position() == css::computed::PositionType::Absolute);
      CHECK(Adjusted(u8"position: absolute", &inner)->Position() == css::computed::PositionType::Static);
      CHECK(Adjusted(u8"position: absolute", &ById(u8"circle"))->Position()
            == css::computed::PositionType::Static);

      // <foreignObject> isn't zoomed again, and is a block.
      auto foreignObject = Adjusted(u8"display: inline; zoom: 2", &ById(u8"foreignObject"));
      CHECK(foreignObject->Display() == css::computed::Display::Block);
      CHECK(foreignObject->UsedZoom() == 1.0f);
      // So text in it isn't either: neither by its size, nor by an inherited one.
      CHECK(Adjusted(u8"font-size: 10px; zoom: 2", &ById(u8"div"))->ComputedFontSize() == 20);
      CHECK(Adjusted(u8"font-size: 10px; zoom: 2", &ById(u8"foreignObject"))->ComputedFontSize() == 10);
      auto zoomed = Build(u8"font-size: 10px; zoom: 2");
      CHECK(zoomed->ComputedFontSize() == 20);
      CHECK(Adjusted(u8"", &ById(u8"foreignObject"), zoomed.get())->ComputedFontSize() == 10);
      CHECK(Adjusted(u8"font-size: 2em", &ById(u8"foreignObject"), zoomed.get())->ComputedFontSize() == 20);
    }
  }

  TEST_CASE_METHOD(AdjusterFixture, "AdjustComputedStyle: content-visibility", "[Style][AdjustComputedStyle]")
  {
    // Elements are inline without the user agent sheet.
    auto &div = ById(u8"div");

    auto hidden = Adjusted(u8"display: block; content-visibility: hidden", &div);
    CHECK(hidden->UsedContentVisibility() == css::computed::ContentVisibility::Hidden);
    CHECK(css::used::IsSkippedContentRoot(*hidden, div));
    // Its descendants aren't skipped content roots themselves.
    CHECK(
      Adjusted(u8"display: block; content-visibility: hidden", &div, hidden.get())->UsedContentVisibility()
      == css::computed::ContentVisibility::Hidden);

    // Size containment, and so skipping, doesn't apply to non-atomic inline boxes...
    auto &span = ById(u8"span");
    auto inlineHidden = Adjusted(u8"display: inline; content-visibility: hidden", &span);
    CHECK_FALSE(css::used::IsSkippedContentRoot(*inlineHidden, span));
    CHECK(inlineHidden->UsedContentVisibility() == css::computed::ContentVisibility::Visible);
    // ... but does to replaced ones.
    auto &img = ById(u8"img");
    CHECK(img.IsReplaced());
    CHECK(
      css::used::IsSkippedContentRoot(*Adjusted(u8"display: inline; content-visibility: hidden", &img), img));
    CHECK_FALSE(div.IsReplaced());
    CHECK(DynamicDowncast<SVGElement>(ById(u8"svg"))->IsReplaced());
    CHECK_FALSE(ById(u8"inner").IsReplaced());

    // No element is relevant to the user yet, so `auto` skips its contents.
    auto autoVisibility = Adjusted(u8"display: block; content-visibility: auto", &div);
    CHECK(autoVisibility->UsedContentVisibility() == css::computed::ContentVisibility::Auto);
    CHECK(autoVisibility->ContainIntrinsicWidth().HasAuto());
    CHECK(autoVisibility->ContainIntrinsicHeight().HasAuto());

    CHECK(css::used::ShouldApplyLayoutContainment(*Adjusted(u8"display: block; contain: layout", &div), div));
    CHECK_FALSE(
      css::used::ShouldApplyLayoutContainment(*Adjusted(u8"contain: layout; display: table-row", &div), div));
    CHECK(
      css::used::ShouldApplyPaintContainment(*Adjusted(u8"contain: paint; display: table-cell", &div), div));
    CHECK(css::used::ShouldApplyStyleContainment(
      *Adjusted(u8"display: block; content-visibility: auto", &div), div));
    CHECK(css::used::ShouldApplyInlineSizeContainment(
      *Adjusted(u8"display: block; contain: inline-size", &div), div));
    CHECK_FALSE(
      css::used::ShouldApplySizeContainment(*Adjusted(u8"contain: size; display: table", &div), div));
  }

  TEST_CASE_METHOD(AdjusterFixture, "AdjustComputedStyle: first-letter, first-line and the document element",
                   "[Style][AdjustComputedStyle]")
  {
    auto displayOf = [&](utf8_stringview css, css::PseudoElementType type)
    {
      auto parent = Build(u8"");
      auto style = Build(css);
      style->SetPseudoElementIdentifier(PseudoElementIdentifier {type});
      AdjustComputedStyle(*style, {.ParentStyle = *parent});
      return style->Display();
    };
    CHECK(displayOf(u8"display: block; float: left", css::PseudoElementType::FirstLetter)
          == css::computed::Display::Block);
    CHECK(displayOf(u8"display: block", css::PseudoElementType::FirstLetter)
          == css::computed::Display::Inline);
    CHECK(displayOf(u8"display: block", css::PseudoElementType::FirstLine) == css::computed::Display::Inline);
    CHECK(displayOf(u8"display: block", css::PseudoElementType::Before) == css::computed::Display::Block);

    // The document element's used writing mode and direction (propagated from <body>) are restored to its
    // computed ones.
    CHECK_FALSE(StyleWithoutPropagatedWritingMode(*Build(u8"")));
    auto used = Build(u8"");
    std::ignore = used->SetWritingMode(StyleWritingMode::VerticalRl);
    auto restored = StyleWithoutPropagatedWritingMode(*used);
    REQUIRE(restored);
    CHECK(restored->GetWritingMode().ComputedWritingMode() == StyleWritingMode::HorizontalTb);
    auto explicitlySet = Build(u8"writing-mode: vertical-rl");
    CHECK(StyleWithoutPropagatedWritingMode(*explicitlySet)->GetWritingMode().ComputedWritingMode()
          == StyleWritingMode::VerticalRl);
  }

  TEST_CASE("AdjustComputedStyle: what the user agent's style sheet holds elements to",
            "[Style][AdjustComputedStyle]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html>
      <marquee id=marquee style="white-space: pre-wrap; text-align: center"></marquee>
      <ruby>a<rt id=rt style="float: left; position: relative">b</rt></ruby>)"};
    auto marquee = fixture.Resolve(fixture.ById(u8"marquee"));
    CHECK(marquee.Style->WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::Collapse);
    CHECK(marquee.Style->TextWrapMode() == css::computed::TextWrapMode::NoWrap);
    CHECK(marquee.Style->TextAlign() == css::computed::TextAlign::Start);

    auto rt = fixture.Resolve(fixture.ById(u8"rt"));
    CHECK(rt.Style->Floating() == css::computed::Float::None);
    CHECK(rt.Style->Position() == css::computed::PositionType::Static);

    ResolverFixture frames {u8R"(<!DOCTYPE html>
      <frameset id=frameset style="display: inline; float: left; position: absolute"></frameset>)"};
    auto frameset = frames.Resolve(frames.ById(u8"frameset"));
    CHECK(frameset.Style->Display() == css::computed::Display::Block);
    CHECK(frameset.Style->Floating() == css::computed::Float::None);
    CHECK(frameset.Style->Position() == css::computed::PositionType::Static);
  }

  TEST_CASE_METHOD(AdjusterFixture, "StyleChange: determining changes", "[Style][StyleChange]")
  {
    auto base = Build(u8"display: block; color: red");
    CHECK(DetermineChanges(*base, *Build(u8"display: block; color: red")).empty());

    // Colour is inherited through the fast path.
    CHECK(DetermineChanges(*base, *Build(u8"display: block; color: blue"))
          == EnumSet<StyleChange> {StyleChange::InheritedFastPath});
    CHECK(DetermineChanges(*base, *Build(u8"display: block; color: red; font-size: 30px"))
            .contains(StyleChange::Inherited));
    CHECK(DetermineChanges(*base, *Build(u8"display: block; color: red; margin-top: 3px"))
          == EnumSet<StyleChange> {StyleChange::NonInherited});

    // Changing display needs a new renderer.
    CHECK(DetermineChanges(*base, *Build(u8"display: inline; color: red"))
          == EnumSet<StyleChange> {StyleChange::NonInherited, StyleChange::Renderer});
    CHECK(DetermineChanges(*base, *Build(u8"display: block; color: red; column-span: all"))
            .contains(StyleChange::Renderer));

    // Query container changes affect descendants.
    CHECK(DetermineChanges(*base, *Build(u8"display: block; color: red; container-type: size"))
            .contains(StyleChange::Container));

    CHECK(InheritedChanges()
          == EnumSet<StyleChange> {StyleChange::Inherited, StyleChange::InheritedFastPath});
  }
}
