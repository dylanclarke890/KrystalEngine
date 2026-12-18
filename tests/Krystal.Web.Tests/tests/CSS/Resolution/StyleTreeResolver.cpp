#include "Krystal.Web/CSS/Resolution/StyleTreeResolver.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/StyleTestUtils.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Conditional/ContainerQueryEvaluator.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/StyleUpdate.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/ComposedTreeIterator.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDatabase.hpp"
#include "Krystal.Web/HTML/Elements/HTMLStyleElement.hpp"

namespace krys::web::css::tests
{
  using web::tests::CreateElement;

  namespace
  {
    const Colour ResolverRed {Colour::red};
  }

  TEST_CASE("StyleTreeResolver: resolves a document", "[Style][StyleTreeResolver]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      p { color: rgb(0, 0, 255) }
      .none { display: none }
      span { display: contents; color: rgb(255, 0, 0) }
    </style><p id=p><b id=b>x</b></p><div class=none id=none><i id=i></i></div><span id=c><em id=em></em></span>)"};
    auto &document = *fixture.Document;

    // Showing the document in a view resolves its style and builds its render tree.
    CHECK_FALSE(document.NeedsStyleRecalc());
    CHECK(fixture.ById(u8"p").BoxStyle());

    CHECK_FALSE(document.UpdateStyleIfNeeded());
    CHECK_FALSE(document.NeedsStyleRecalc());
    CHECK_FALSE(document.ChildNeedsStyleRecalc());
    CHECK_FALSE(document.UpdateStyleIfNeeded());

    CHECK(Rendered(*document.DocumentElement()).Display() == css::computed::Display::Block);
    CHECK(Rendered(fixture.ById(u8"p")).Color() == Blue);
    CHECK(Rendered(fixture.ById(u8"b")).Color() == Blue);
    CHECK(fixture.ById(u8"b").StyleValidity() == StyleValidity::Valid);

    SECTION("display: none")
    {
      auto &none = fixture.ById(u8"none");
      // An element that has never been rendered keeps no style with display: none; it's resolved on demand.
      CHECK_FALSE(none.BoxStyle());
      CHECK_FALSE(none.HasDisplayNone());
      CHECK_FALSE(none.ExistingComputedStyle());
      REQUIRE(none.ComputedStyle());
      CHECK(none.ComputedStyle()->Display() == css::computed::Display::None);

      // Nor are its descendants resolved, but their computed style can be.
      auto &i = fixture.ById(u8"i");
      CHECK_FALSE(i.BoxStyle());
      CHECK_FALSE(i.ExistingComputedStyle());
      CHECK_FALSE(i.ResolveComputedStyle(web::Element::ResolveComputedStyleMode::RenderedOnly));
      auto *computed = i.ComputedStyle();
      REQUIRE(computed);
      CHECK(computed->Display() == css::computed::Display::Inline);
      CHECK(i.ExistingComputedStyle() == computed);
    }

    SECTION("display: contents")
    {
      auto &c = fixture.ById(u8"c");
      CHECK_FALSE(c.BoxStyle());
      CHECK(c.HasDisplayContents());
      REQUIRE(c.RenderOrDisplayContentsStyle());
      CHECK(c.RenderOrDisplayContentsStyle()->Display() == css::computed::Display::Contents);
      CHECK(Rendered(fixture.ById(u8"em")).Color() == ResolverRed);
    }
  }

  TEST_CASE("StyleTreeResolver: restyles after changes", "[Style][StyleTreeResolver]")
  {
    ResolverFixture fixture {
      u8R"(<!DOCTYPE html><style>.x { color: rgb(0, 0, 255) }</style><div id=d class=x></div>)"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();
    auto &d = fixture.ById(u8"d");

    SECTION("Insertion and removal")
    {
      auto span = CreateElement(document, u8"span");
      REQUIRE_FALSE(d.AppendChild(*span).HasException());
      CHECK(span->StyleValidity() == StyleValidity::SubtreeInvalid);
      CHECK(d.ChildNeedsStyleRecalc());
      CHECK(d.DirectChildNeedsStyleRecalc());
      CHECK(document.NeedsStyleRecalc());
      CHECK_FALSE(span->BoxStyle());

      CHECK(document.UpdateStyleIfNeeded());
      CHECK(Rendered(*span).Color() == Blue);
      CHECK_FALSE(d.ChildNeedsStyleRecalc());

      REQUIRE_FALSE(d.RemoveChild(*span).HasException());
      CHECK_FALSE(span->BoxStyle());
      CHECK_FALSE(span->ComputedStyle());
    }

    SECTION("Inline style")
    {
      auto span = CreateElement(document, u8"span");
      REQUIRE_FALSE(d.AppendChild(*span).HasException());
      document.UpdateStyleIfNeeded();

      REQUIRE_FALSE(d.SetAttribute(u8"style", u8"color: rgb(255, 0, 0)").HasException());
      CHECK(d.StyleValidity() == StyleValidity::InlineStyleInvalid);
      CHECK(document.UpdateStyleIfNeeded());
      CHECK(Rendered(d).Color() == ResolverRed);
      // The inherited change reaches the children.
      CHECK(Rendered(*span).Color() == ResolverRed);
    }

    SECTION("Presentational hints")
    {
      REQUIRE_FALSE(d.SetAttribute(u8"hidden", u8"").HasException());
      CHECK(d.StyleValidity() == StyleValidity::ElementInvalid);
      document.UpdateStyleIfNeeded();
      CHECK_FALSE(d.BoxStyle());
      CHECK(d.HasDisplayNone());

      d.RemoveAttribute(u8"hidden");
      document.UpdateStyleIfNeeded();
      CHECK(Rendered(d).Display() == css::computed::Display::Block);
      CHECK_FALSE(d.HasDisplayNone());
    }

    SECTION("Explicit invalidation")
    {
      d.InvalidateStyleForSubtree();
      CHECK(d.StyleValidity() == StyleValidity::SubtreeInvalid);
      CHECK(document.DocumentElement()->ChildNeedsStyleRecalc());
      CHECK(document.UpdateStyleIfNeeded());
      CHECK(d.StyleValidity() == StyleValidity::Valid);
    }
  }

  TEST_CASE("StyleTreeResolver: font-size-adjust: from-font is inherited as a number",
            "[Style][StyleTreeResolver]")
  {
    (void)FontDatabase::Singleton().AddFontFile(std::filesystem::path {KRYS_WEB_TESTS_DATA_DIR} / "fonts"
                                                / "Ahem.ttf");
    ResolverFixture fixture {u8R"(<!DOCTYPE html>
      <div id=a style="font: 20px 'Liberation Sans'; font-size-adjust: from-font"><span id=b
        style="font-family: Ahem">x</span></div>)"};

    // The div's primary font is Liberation Sans, whose x-height is 1082/2048em.
    auto &a = Rendered(fixture.ById(u8"a"));
    auto aspect = a.GetFontDescription().SizeAdjust.Value;
    REQUIRE(aspect);
    CHECK(*aspect == Catch::Approx(1082.f / 2048.f));
    CHECK(a.GetFontCascade().PrimaryFont()->Instance().Size == Catch::Approx(20.f));

    // The span inherits the number, so Ahem (x-height 0.8em) is scaled to match.
    auto &b = Rendered(fixture.ById(u8"b"));
    CHECK(b.GetFontDescription().SizeAdjust.Value == aspect);
    CHECK(b.GetFontCascade().PrimaryFont()->Instance().Size == Catch::Approx(20.f * *aspect / 0.8f));
  }

  TEST_CASE("StyleTreeResolver: the document element and body", "[Style][StyleTreeResolver]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><html style="font-size: 20px">
      <body text=red style="writing-mode: vertical-rl"><p id=p style="width: 2rem"></p></body></html>)"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();

    CHECK(ResolverFixture::Serialised(Rendered(fixture.ById(u8"p")), Rendered(fixture.ById(u8"p")).Width())
          == "40px");

    // <body>'s colour becomes the document's text colour.
    CHECK(document.TextColor() == ResolverRed);

    // <body>'s writing mode propagates to the initial containing block and the document element's used style.
    CHECK(document.RenderViewStyle().GetWritingMode().ComputedWritingMode() == StyleWritingMode::VerticalRl);
    CHECK(Rendered(*document.DocumentElement()).GetWritingMode().ComputedWritingMode()
          == StyleWritingMode::VerticalRl);
    CHECK(document.InitialContainingBlockStyle()->GetWritingMode().ComputedWritingMode()
          == StyleWritingMode::HorizontalTb);

    // A font size change of the document element changes root-relative units everywhere.
    REQUIRE_FALSE(document.DocumentElement()->SetAttribute(u8"style", u8"font-size: 10px").HasException());
    document.UpdateStyleIfNeeded();
    CHECK(ResolverFixture::Serialised(Rendered(fixture.ById(u8"p")), Rendered(fixture.ById(u8"p")).Width())
          == "20px");
  }

  TEST_CASE("StyleTreeResolver: the principal direction", "[Style][StyleTreeResolver]")
  {
    auto viewDirection = [](utf8_string source)
    {
      ResolverFixture fixture {krys::move(source)};
      fixture.Document->UpdateStyleIfNeeded();
      return fixture.Document->RenderViewStyle().GetWritingMode().ComputedTextDirection();
    };
    using krys::text::TextDirection;
    CHECK(viewDirection(u8"<!DOCTYPE html><html dir=rtl><body>") == TextDirection::RTL);
    CHECK(viewDirection(u8"<!DOCTYPE html><html dir=rtl><body dir=ltr>") == TextDirection::LTR);
    CHECK(viewDirection(u8"<!DOCTYPE html><html><body dir=rtl>") == TextDirection::RTL);
    CHECK(viewDirection(u8"<!DOCTYPE html><html><body dir=rtl style='display: none'>") == TextDirection::LTR);
    CHECK(viewDirection(u8"<!DOCTYPE html><html><body dir=rtl style='contain: layout'>")
          == TextDirection::LTR);
  }

  TEST_CASE("StyleTreeResolver: root-relative units of the document element's pseudo-elements",
            "[Style][StyleTreeResolver]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><html style="font-size: 20px"><style>
      html::before { content: "x"; padding-left: 2rem }</style></html>)"};
    auto &root = *fixture.Document->DocumentElement();
    auto padding = [&]
    {
      fixture.Document->UpdateStyleIfNeeded();
      auto *before = Rendered(root).GetCachedPseudoStyle({css::PseudoElementType::Before});
      REQUIRE(before);
      return ResolverFixture::Serialised(*before, before->PaddingLeft());
    };
    CHECK(padding() == "40px");
    // The new font size, not the one before the change.
    REQUIRE_FALSE(root.SetAttribute(u8"style", u8"font-size: 10px").HasException());
    CHECK(padding() == "20px");
  }

  TEST_CASE("StyleTreeResolver: style relations and pseudo-elements", "[Style][StyleTreeResolver]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      li:first-child { color: rgb(0, 0, 255) }
      li:nth-child(2) { color: rgb(255, 0, 0) }
      p:empty { width: 1px }
      q::before { content: "x"; color: rgb(255, 0, 0) }
      q::first-line { color: rgb(0, 0, 255) }
      q { display: block }
    </style><ul id=u><li id=a></li><li id=b></li></ul><p id=e></p><q id=q>text</q>)"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();

    auto &u = fixture.ById(u8"u");
    CHECK(u.ChildrenAffectedByFirstChildRules());
    CHECK(u.ChildrenAffectedByForwardPositionalRules());
    CHECK(Rendered(fixture.ById(u8"a")).FirstChildState());
    CHECK(Rendered(fixture.ById(u8"a")).Color() == Blue);
    CHECK(fixture.ById(u8"b").ChildIndex() == 2);
    CHECK(Rendered(fixture.ById(u8"b")).Color() == ResolverRed);
    CHECK(fixture.ById(u8"e").StyleAffectedByEmpty());
    CHECK(Rendered(fixture.ById(u8"e")).EmptyState());

    auto &q = Rendered(fixture.ById(u8"q"));
    auto *before = q.GetCachedPseudoStyle({css::PseudoElementType::Before});
    REQUIRE(before);
    CHECK(before->Color() == ResolverRed);
    auto *firstLine = q.GetCachedPseudoStyle({css::PseudoElementType::FirstLine});
    REQUIRE(firstLine);
    CHECK(firstLine->Color() == Blue);
    // ::before has a pseudo-element, whose own style is its computed style.
    auto *beforeElement = fixture.ById(u8"q").BeforePseudoElement();
    REQUIRE(beforeElement);
    CHECK(fixture.ById(u8"q").ComputedStyle(PseudoElementIdentifier {css::PseudoElementType::Before})
          == beforeElement->BoxStyle());
    CHECK(fixture.ById(u8"q").ComputedStyle(PseudoElementIdentifier {css::PseudoElementType::Before})->Color()
          == ResolverRed);
  }

  TEST_CASE("StyleTreeResolver: shadow trees", "[Style][StyleTreeResolver][css-cascade-5:inheriting]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><div id=host style="color: rgb(255, 0, 0)"><span id=light></span></div>)html"};
    auto &document = *fixture.Document;
    auto &host = fixture.ById(u8"host");
    document.UpdateStyleIfNeeded();
    REQUIRE(fixture.ById(u8"light").BoxStyle());

    auto shadow = host.AttachShadow({}).ReleaseValue();
    // Attaching a shadow root removes the light children from the composed tree until they're slotted.
    CHECK_FALSE(fixture.ById(u8"light").BoxStyle());

    auto style = CreateRef<HTMLStyleElement>(document);
    REQUIRE_FALSE(style->TextContent(u8"slot { color: rgb(0, 0, 255) } div { width: 5px }").HasException());
    auto inner = CreateElement(document, u8"div");
    auto slot = CreateElement(document, u8"slot");
    REQUIRE_FALSE(shadow->AppendChild(*style).HasException());
    REQUIRE_FALSE(shadow->AppendChild(*inner).HasException());
    REQUIRE_FALSE(shadow->AppendChild(*slot).HasException());

    document.UpdateStyleIfNeeded();
    CHECK(Rendered(*inner).Color() == ResolverRed);
    CHECK(ResolverFixture::Serialised(Rendered(*inner), Rendered(*inner).Width()) == "5px");
    // The slotted element inherits from its slot, and the shadow tree's rules don't apply to it.
    CHECK(Rendered(fixture.ById(u8"light")).Color() == Blue);
    CHECK(ResolverFixture::Serialised(Rendered(fixture.ById(u8"light")),
                                      Rendered(fixture.ById(u8"light")).Width())
          == "auto");
  }

  TEST_CASE("StyleTreeResolver: container queries", "[Style][StyleTreeResolver]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #c { container-type: inline-size; --x: 1 }
      #n { container-name: foo; --y: a }
      @container style(--x: 1) { #p { color: rgb(0, 0, 255) } }
      @container style(--x: 2) { #p { width: 1px } }
      @container (width > 0px) { #p { height: 5px } }
      @container foo style(--y: a) { #q { color: rgb(255, 0, 0) } }
      @container bar style(--y: a) { #q { width: 5px } }
      @container bar style(--y: a), foo style(--y: a) { #q { height: 7px } }
      @container bar, style(--y: b) { #q { min-width: 3px } }
      #r { --len: 20px; --num: 3; --zero: 0; --deg: 90deg; --word: a }
      @container style(--len > 10px) { #s { width: 1px } }
      @container style(1em < --len < 2em) { #s { height: 2px } }
      @container style(--num >= 3) { #s { min-width: 3px } }
      @container style(--zero < --len) { #s { min-height: 4px } }
      @container style(0.25turn = --deg) { #s { max-width: 5px } }
      @container style(--len > 1) { #s { max-height: 6px } }
      @container style(--word > 1) { #s { padding-top: 7px } }
      @container style(--missing < 1) { #s { margin-left: 8px } }
    </style><div id=c><p id=p></p></div><div id=n><p id=q></p></div><div id=r><p id=s></p></div>)"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();

    // Descendants of size containers are resolved after the container and its layout.
    auto &p = Rendered(fixture.ById(u8"p"));
    CHECK(p.Color() == Blue);
    CHECK(ResolverFixture::Serialised(p, p.Width()) == "auto");
    // The size query is evaluated against the container's box, which is as wide as the viewport.
    CHECK(ResolverFixture::Serialised(p, p.Height()) == "5px");

    auto &q = Rendered(fixture.ById(u8"q"));
    CHECK(q.Color() == ResolverRed);
    CHECK(ResolverFixture::Serialised(q, q.Width()) == "auto");
    // A list applies if any of its queries is true, each against its own container.
    CHECK(ResolverFixture::Serialised(q, q.Height()) == "7px");
    CHECK(ResolverFixture::Serialised(q, q.MinWidth()) == "auto");

    // Style ranges compare numeric values of the same type.
    auto &s = Rendered(fixture.ById(u8"s"));
    CHECK(ResolverFixture::Serialised(s, s.Width()) == "1px");
    CHECK(ResolverFixture::Serialised(s, s.Height()) == "2px");
    CHECK(ResolverFixture::Serialised(s, s.MinWidth()) == "3px");
    // A unitless zero is a zero length against a length.
    CHECK(ResolverFixture::Serialised(s, s.MinHeight()) == "4px");
    CHECK(ResolverFixture::Serialised(s, s.MaxWidth()) == "5px");
    // Mismatched types, values that aren't numeric and missing properties are false.
    CHECK(ResolverFixture::Serialised(s, s.MaxHeight()) == "none");
    CHECK(ResolverFixture::Serialised(s, s.PaddingTop()) == "0px");
    CHECK(ResolverFixture::Serialised(s, s.MarginLeft()) == "0px");

    SECTION("Selecting containers")
    {
      using css::cq::Axis;
      auto &c = fixture.ById(u8"c");
      auto &n = fixture.ById(u8"n");
      CHECK(ContainerQueryEvaluator::SelectContainer(Axis::Width, {}, fixture.ById(u8"p")).get() == &c);
      CHECK_FALSE(ContainerQueryEvaluator::SelectContainer(Axis::Width, {}, fixture.ById(u8"q")));
      CHECK(ContainerQueryEvaluator::SelectContainer({}, u8"foo", fixture.ById(u8"q")).get() == &n);
      CHECK_FALSE(ContainerQueryEvaluator::SelectContainer({}, u8"bar", fixture.ById(u8"q")));
      // Any ancestor is a style container.
      CHECK(ContainerQueryEvaluator::SelectContainer({}, {}, fixture.ById(u8"q")).get() == &n);
    }

    SECTION("Changes")
    {
      REQUIRE_FALSE(fixture.ById(u8"c").SetAttribute(u8"style", u8"--x: 2").HasException());
      document.UpdateStyleIfNeeded();
      auto &changed = Rendered(fixture.ById(u8"p"));
      CHECK(changed.Color() != Blue);
      CHECK(ResolverFixture::Serialised(changed, changed.Width()) == "1px");
    }
  }

  TEST_CASE("StyleUpdate", "[Style][StyleTreeResolver]")
  {
    ResolverFixture fixture {u8"<!DOCTYPE html><div id=d><span id=s></span></div><p id=p></p>"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();
    auto &d = fixture.ById(u8"d");
    auto &s = fixture.ById(u8"s");
    auto &body = *document.Body();

    auto update = CreateUnique<StyleUpdate>(document);
    CHECK(update->IsEmpty());
    update->AddElement(s, &d, {ComputedStyle::ClonePtr(Rendered(s)), {StyleChange::NonInherited}});
    CHECK(update->Size() == 1);
    CHECK(update->Roots().contains(ShareRefPtr<ContainerNode>(&d)));

    // Adding the parent makes its own parent the root.
    update->AddElement(d, &body, {ComputedStyle::ClonePtr(Rendered(d)), {StyleChange::NonInherited}});
    CHECK_FALSE(update->Roots().contains(ShareRefPtr<ContainerNode>(&d)));
    CHECK(update->Roots().contains(ShareRefPtr<ContainerNode>(&body)));

    CHECK(update->ElementStyle(s) == update->GetElementUpdate(s)->Style.get());
    CHECK(update->ElementStyle(fixture.ById(u8"p")) == fixture.ById(u8"p").BoxStyle());
  }

  TEST_CASE("StyleTreeResolver: trigonometric functions of sibling-index() angles",
            "[Style][StyleTreeResolver]")
  {
    // The angle is only known per element, so the calculation is evaluated unsimplified, in canonical
    // degrees.
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      div { opacity: sin(sibling-index() * 30deg) }
    </style><div id=a></div><div id=b></div><div id=c></div>)"};
    CHECK(Rendered(fixture.ById(u8"a")).Opacity().Value.Value == Catch::Approx(0.5f));
    CHECK(Rendered(fixture.ById(u8"c")).Opacity().Value.Value == Catch::Approx(1.0f));
  }
}
