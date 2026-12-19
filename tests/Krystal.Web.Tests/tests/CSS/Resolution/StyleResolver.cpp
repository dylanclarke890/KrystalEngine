#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/StyleTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/DeclarationOrigin.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRegistry.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/CSS/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSetBuilder.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/UserAgentRules.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/RandomCachingKeyMap.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLStyleElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/HTML/Parser/DocumentParser.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"

namespace krys::web::css::tests
{
  using css::tests::ToNarrow;
  using web::tests::ParseDocument;
  using web::tests::RunTasks;

  namespace
  {
    KRYS_NODISCARD bool HasClassRule(const StyleResolver &resolver, utf8_stringview className)
    {
      return resolver.RuleSets().AuthorRules().Rules(KeyedRuleBucket::Class, Atom(className)) != nullptr;
    }
  }

  TEST_CASE("StyleResolver: the document's resolver", "[Style][StyleResolver]")
  {
    RunTasks();
    auto document =
      ParseDocument(u8"<!DOCTYPE html><style>.a {} #b {}</style><style>@media screen { .c {} }</style>");
    auto &scope = document->TreeScopeStyle();
    scope.FlushPendingUpdate();
    REQUIRE_FALSE(scope.ResolverIfExists());

    auto &resolver = scope.GetResolver();
    REQUIRE(scope.ResolverIfExists() == &resolver);
    REQUIRE(&resolver.Document() == document.get());
    REQUIRE(resolver.GetScopeType() == StyleResolver::ScopeType::Document);
    REQUIRE_FALSE(resolver.IsSharedBetweenShadowTrees());

    auto &ruleSets = resolver.RuleSets();
    REQUIRE(ruleSets.AreAuthorRulesDefined());
    REQUIRE(ruleSets.AuthorRules().RuleCount() == 2u);
    // Without a view, only the media type of the evaluator is unknown, so `screen` doesn't match.
    REQUIRE_FALSE(HasClassRule(resolver, u8"c"));
    REQUIRE(ruleSets.RulesForOrigin(DeclarationOrigin::Author) == &ruleSets.AuthorRules());
    REQUIRE_FALSE(ruleSets.RulesForOrigin(DeclarationOrigin::User));
    REQUIRE(ruleSets.RulesForOrigin(DeclarationOrigin::UserAgent) == ruleSets.UserAgentMediaRules());

    SECTION("Selectors in the rules are looked up")
    {
      REQUIRE(ruleSets.Features().IdsInRules.contains(Atom(u8"b")));
      REQUIRE_FALSE(ruleSets.Features().IdsInRules.contains(Atom(u8"a")));
      // The features include the default style's.
      REQUIRE(ruleSets.Features().PseudoClasses.contains(css::SelectorPseudoClass::FocusVisible));
      REQUIRE(ruleSets.Features().ClassRules.contains(Atom(u8"a")));
      REQUIRE_FALSE(ruleSets.HasScopeRules());
      REQUIRE_FALSE(ruleSets.HasContainerQueries());
    }

    SECTION("Sheets added at the end are appended to the resolver")
    {
      REQUIRE_FALSE(document->Body()->AppendChild(*CreateStyle(*document, u8".d {}")).HasException());
      scope.FlushPendingUpdate();
      REQUIRE(scope.ResolverIfExists() == &resolver);
      REQUIRE(HasClassRule(resolver, u8"d"));
      REQUIRE(ruleSets.AuthorRules().RuleCount() == 3u);
    }

    SECTION("Sheets inserted before others reset the author style")
    {
      RefPtr<Element> head = document->DocumentElement()->FirstElementChild();
      REQUIRE_FALSE(
        head->InsertBefore(*CreateStyle(*document, u8".e {}"), head->FirstChild()).HasException());
      scope.FlushPendingUpdate();
      REQUIRE(scope.ResolverIfExists() == &resolver);
      REQUIRE(HasClassRule(resolver, u8"e"));
      REQUIRE(resolver.RuleSets().AuthorRules().RuleCount() == 3u);
      // The inserted rule comes first.
      REQUIRE(resolver.RuleSets().AuthorRules().Rules(KeyedRuleBucket::Class, Atom(u8"e"))->front().Position()
              == 0u);
    }

    SECTION("Removing a sheet reconstructs the resolver")
    {
      RefPtr<Element> head = document->DocumentElement()->FirstElementChild();
      REQUIRE_FALSE(head->RemoveChild(*head->FirstChild()).HasException());
      scope.FlushPendingUpdate();
      REQUIRE_FALSE(scope.ResolverIfExists());
      REQUIRE_FALSE(HasClassRule(scope.GetResolver(), u8"a"));
    }

    SECTION("Changing a sheet's contents clears the resolver")
    {
      scope.DidChangeStyleSheetContents();
      REQUIRE_FALSE(scope.ResolverIfExists());
    }

    SECTION("Releasing memory clears the resolver")
    {
      scope.ReleaseMemory();
      REQUIRE_FALSE(scope.ResolverIfExists());
    }
  }

  TEST_CASE("StyleResolver: at-rules that change the resolver", "[Style][StyleResolver]")
  {
    RunTasks();
    auto document = ParseDocument(u8"<!DOCTYPE html><style>"
                                  u8"@counter-style thumbs { system: cyclic; symbols: x y; }"
                                  u8"@keyframes spin { from {} to {} }"
                                  u8"@font-face { font-family: f; src: local(f); }"
                                  u8"</style>");
    auto &scope = document->TreeScopeStyle();
    scope.FlushPendingUpdate();
    auto &resolver = scope.GetResolver();

    REQUIRE(ToNarrow(scope.GetCounterStyleRegistry().ResolvedCounterStyle(Atom(u8"thumbs"))->Text(2, {}))
            == "y");
    REQUIRE(resolver.IsAnimationNameValid(u8"spin"));
    REQUIRE_FALSE(resolver.IsAnimationNameValid(u8"nope"));

    SECTION("@position-try")
    {
      css::ParserContext context(css::ParserMode::HTMLStandard);
      auto sheet = css::StyleSheetContents::Create(context);
      sheet->ParseString(u8"@position-try --p { top: 0; }"
                         u8"@layer a { @position-try --q { top: 0; } } @position-try --p { top: 1px; }");
      REQUIRE(sheet->ChildRules().size() == 3uz);
      auto ruleSet = RuleSet::Create();
      {
        RuleSetBuilder builder(*ruleSet, resolver.MediaQueryEvaluator());
        builder.AddSheet(*sheet);
        (void)builder.Finish();
      }
      REQUIRE(ruleSet->RuleCount() == 0u);
      REQUIRE(ruleSet->PositionTryRuleForName(Atom(u8"--q")));
      // The last rule with a name wins.
      auto positionTry = ruleSet->PositionTryRuleForName(Atom(u8"--p"));
      REQUIRE(positionTry);
      REQUIRE(positionTry.get() == sheet->ChildRules().back().get());
    }

    SECTION("Clearing the resolver clears the author counter styles")
    {
      scope.ClearResolver();
      REQUIRE_FALSE(scope.GetCounterStyleRegistry().HasAuthorCounterStyles());
    }
  }

  TEST_CASE("StyleResolver: shadow trees share resolvers", "[Style][StyleResolver]")
  {
    RunTasks();
    auto document =
      ParseDocument(u8"<!DOCTYPE html><div id=one></div><div id=two></div><div id=three></div>");
    auto attach = [&](utf8_stringview id, DOMString &&text)
    {
      auto host = document->GetElementById(id);
      auto shadow = host->AttachShadow({}).ReleaseValue();
      REQUIRE_FALSE(shadow->AppendChild(*CreateStyle(*document, krys::move(text))).HasException());
      shadow->TreeScopeStyle().FlushPendingUpdate();
      return shadow;
    };
    auto one = attach(u8"one", u8".s {} @counter-style shadow { system: cyclic; symbols: z; }");
    auto two = attach(u8"two", u8".s {} @counter-style shadow { system: cyclic; symbols: z; }");
    auto three = attach(u8"three", u8".t {}");

    auto &first = one->TreeScopeStyle().GetResolver();
    REQUIRE(first.GetScopeType() == StyleResolver::ScopeType::ShadowTree);
    REQUIRE(HasClassRule(first, u8"s"));
    REQUIRE_FALSE(first.IsSharedBetweenShadowTrees());

    auto &second = two->TreeScopeStyle().GetResolver();
    REQUIRE(&second == &first);
    REQUIRE(first.IsSharedBetweenShadowTrees());

    auto &third = three->TreeScopeStyle().GetResolver();
    REQUIRE(&third != &first);
    REQUIRE(HasClassRule(third, u8"t"));

    // Shadow trees can't add counter styles.
    REQUIRE_FALSE(document->TreeScopeStyle().GetCounterStyleRegistry().HasAuthorCounterStyles());
    REQUIRE_FALSE(one->TreeScopeStyle().GetCounterStyleRegistry().HasAuthorCounterStyles());

    SECTION("A changed shadow tree gets its own resolver")
    {
      REQUIRE_FALSE(two->AppendChild(*CreateStyle(*document, u8".u {}")).HasException());
      two->TreeScopeStyle().FlushPendingUpdate();
      REQUIRE_FALSE(two->TreeScopeStyle().ResolverIfExists());
      auto &changed = two->TreeScopeStyle().GetResolver();
      REQUIRE(&changed != &first);
      REQUIRE(HasClassRule(changed, u8"u"));
      REQUIRE(&one->TreeScopeStyle().GetResolver() == &first);
    }
  }

  TEST_CASE("StyleResolver: dynamic media queries", "[Style][StyleResolver]")
  {
    RunTasks();

    // The root hides the view's scrollbars, so a resize doesn't lay the document out (and evaluate the media
    // queries) at once to fit them.
    auto document =
      ParseDocument(u8"<!DOCTYPE html><style>@media (min-width: 1000px) { .wide {} } .always {}"
                    u8"html { overflow: hidden }</style><style>@media screen { .screen {} }</style>");
    auto frame = web::Frame::Create();
    frame->CreateView({800, 600});
    frame->SetDocument(ShareRefPtr<web::Document>(document.get()));
    (void)document->UpdateLayout();
    auto &scope = document->TreeScopeStyle();
    scope.FlushPendingUpdate();
    auto &resolver = scope.GetResolver();

    REQUIRE(resolver.RuleSets().HasViewportDependentMediaQueries());
    REQUIRE(HasClassRule(resolver, u8"screen"));
    // Only rules under queries that match are added.
    REQUIRE_FALSE(HasClassRule(resolver, u8"wide"));
    REQUIRE_FALSE(resolver.MediaQueryResultsChanged());

    // A changed result rebuilds the rule sets.
    frame->View()->Resize({1'200, 600});
    REQUIRE(resolver.MediaQueryResultsChanged());
    scope.EvaluateMediaQueriesForViewportChange();
    scope.FlushPendingUpdate();
    REQUIRE(HasClassRule(scope.GetResolver(), u8"wide"));
    REQUIRE_FALSE(scope.GetResolver().MediaQueryResultsChanged());
  }

  TEST_CASE("StyleResolver: relative units in media queries use the initial values",
            "[Style][StyleResolver][mediaqueries-4:units]")
  {
    RunTasks();
    // At 100px, 20em would be 2000px; at the initial 16px, it's 320px.
    auto document = ParseDocument(u8"<!DOCTYPE html><style>html { font-size: 100px; overflow: hidden }"
                                  u8"@media (min-width: 20em) { .em {} }</style>");
    auto frame = web::Frame::Create();
    frame->CreateView({800, 600});
    frame->SetDocument(ShareRefPtr<web::Document>(document.get()));
    (void)document->UpdateLayout();
    document->TreeScopeStyle().FlushPendingUpdate();
    REQUIRE(HasClassRule(document->TreeScopeStyle().GetResolver(), u8"em"));
  }

  namespace
  {
    struct ElementStyleFixture : ResolverFixture
    {
      ElementStyleFixture() noexcept
          : ResolverFixture(u8R"(<!DOCTYPE html><style>
              html { font-size: 20px }
              .a { width: 2rem; opacity: 0.5 }
              #b { margin-top: 1em }
              div:first-child { height: 3px }
              p::before { content: "x"; width: 3px }
              #anchor::before { content: attr(data-x) }
            </style><body><div id=a class=a></div><div id=b class=a style="height: 4px"></div>
            <a id=link href="x"></a><a id=self href=""></a><a id=anchor></a><p id=p></p>
            <svg><a id=svglink xlink:href="x"></a><svg id=inner></svg></svg>)",
                            WithView::No)
      {
      }
    };
  }

  TEST_CASE_METHOD(ElementStyleFixture, "StyleResolver: element styles", "[Style][StyleResolver]")
  {
    SECTION("The document element inherits from the initial containing block")
    {
      auto resolved = Resolve(*Document->DocumentElement());
      REQUIRE(resolved.Style);
      CHECK(resolved.Style->ComputedFontSize() == 20);
      CHECK(resolved.Style->Display() == css::computed::Display::Block);
      CHECK(resolved.MatchResult);
    }

    SECTION("Rules from every origin, inline style, root-relative units and inheritance")
    {
      auto a = Resolve(ById(u8"a"));
      CHECK(Serialised(*a.Style, a.Style->Width()) == "40px");
      CHECK(a.Style->Opacity() == css::computed::Opacity {0.5f});
      CHECK(a.Style->Display() == css::computed::Display::Block);
      CHECK(a.Style->ComputedFontSize() == 20);
      CHECK(Serialised(*a.Style, a.Style->Height()) == "3px");

      auto b = Resolve(ById(u8"b"));
      CHECK(Serialised(*b.Style, b.Style->MarginTop()) == "20px");
      // The inline style wins over the author rule.
      CHECK(Serialised(*b.Style, b.Style->Height()) == "4px");
      REQUIRE(b.MatchResult);
      CHECK(b.MatchResult->AuthorDeclarations.size() >= 3u);

      auto body = Resolve(*Document->Body());
      CHECK(Serialised(*body.Style, body.Style->MarginTop()) == "8px");
    }

    SECTION("StyleRelationList")
    {
      // `:first-child` matched: the element's own style records it.
      auto a = Resolve(ById(u8"a"));
      CHECK(a.Style->FirstChildState());
      REQUIRE(a.Relations);
      CHECK(std::ranges::none_of(*a.Relations, [](const StyleRelation &relation)
                                 { return relation.RelationType == StyleRelation::FirstChild; }));

      // Failing `:first-child` still makes the parent's children depend on it.
      auto b = Resolve(ById(u8"b"));
      CHECK_FALSE(b.Style->FirstChildState());
      REQUIRE(b.Relations);
      CHECK(std::ranges::any_of(*b.Relations,
                                [&](const StyleRelation &relation)
                                {
                                  return relation.RelationType
                                           == StyleRelation::ChildrenAffectedByFirstChildRules
                                         && relation.Element == Document->Body().get();
                                }));
    }

    SECTION("Links")
    {
      auto link = Resolve(ById(u8"link"));
      CHECK(link.Style->IsLink());

      // A link to the document itself is a link like any other: none are visited.
      auto self = Resolve(ById(u8"self"));
      CHECK(self.Style->IsLink());

      auto anchor = Resolve(ById(u8"anchor"));
      CHECK_FALSE(anchor.Style->IsLink());

      auto svgLink = Resolve(ById(u8"svglink"));
      CHECK(svgLink.Style->IsLink());
    }

    SECTION("SVG zoom rules")
    {
      CHECK(Resolve(ById(u8"svglink")).Style->UseSVGZoomRulesForLength());
      // Only an `<svg>` without a parent uses them.
      CHECK_FALSE(Resolve(ById(u8"inner")).Style->UseSVGZoomRulesForLength());
      CHECK_FALSE(Resolve(ById(u8"a")).Style->UseSVGZoomRulesForLength());
    }

    SECTION("Pseudo-elements")
    {
      auto p = Resolve(ById(u8"p"));
      CHECK(p.Style->HasPseudoStyle(css::PseudoElementType::Before));
      CHECK_FALSE(p.Style->HasPseudoStyle(css::PseudoElementType::After));

      auto before = GetResolver().StyleForPseudoElement(
        ById(u8"p"), PseudoElementRequest {css::PseudoElementType::Before}, {.ParentStyle = p.Style.get()});
      REQUIRE(before);
      CHECK(Serialised(*before->Style, before->Style->Width()) == "3px");
      REQUIRE(before->Style->GetPseudoElementIdentifier());
      CHECK(before->Style->GetPseudoElementIdentifier()->Type == css::PseudoElementType::Before);

      // No rules match ::after (the user agent's ::after rules need `content`).
      auto after = GetResolver().StyleForPseudoElement(
        ById(u8"p"), PseudoElementRequest {css::PseudoElementType::After}, {.ParentStyle = p.Style.get()});
      CHECK_FALSE(after);
    }

    SECTION("Matched rules")
    {
      auto &a = ById(u8"a");
      auto author = GetResolver().StyleRulesForElement(a, null, {DeclarationOrigin::Author});
      CHECK(author.size() == 2u);
      auto all = GetResolver().StyleRulesForElement(a);
      CHECK(all.size() > author.size());
      CHECK(GetResolver().StyleRulesForElement(a, null, {DeclarationOrigin::UserAgent}).size()
            == all.size() - author.size());

      auto before = GetResolver().StyleRulesForElement(
        ById(u8"p"), PseudoElementRequest {css::PseudoElementType::Before}, {DeclarationOrigin::Author});
      CHECK(before.size() == 1u);
    }

    SECTION("Viewport units are recorded on the document")
    {
      CHECK_FALSE(Document->HasStyleWithViewportUnits());
      REQUIRE_FALSE(ById(u8"a").SetAttribute(u8"style", u8"width: 10vw").HasException());
      (void)Resolve(ById(u8"a"));
      CHECK(Document->HasStyleWithViewportUnits());
    }

    SECTION("Typed lengths resolve without a view or container")
    {
      auto &element = ById(u8"a");
      REQUIRE_FALSE(
        element.SetAttribute(u8"style", u8"width: 10vw; padding-left: 10vh; top: 10vmin; margin-left: 10cqw")
          .HasException());
      auto style = Resolve(element).Style;
      CHECK(Serialised(*style, style->Width()) == "0px");
      CHECK(Serialised(*style, style->PaddingLeft()) == "0px");
      CHECK(Serialised(*style, style->Top()) == "0px");
      CHECK(Serialised(*style, style->MarginLeft()) == "0px");
    }

    SECTION("Content attributes of ::before and ::after are registered as rule features")
    {
      auto &anchor = ById(u8"anchor");
      auto anchorStyle = Resolve(anchor);
      CHECK_FALSE(GetResolver().RuleSets().Features().ContentAttributeNamesInRules.contains(u8"data-x"));
      auto before =
        GetResolver().StyleForPseudoElement(anchor, PseudoElementRequest {css::PseudoElementType::Before},
                                            {.ParentStyle = anchorStyle.Style.get()});
      REQUIRE(before);
      CHECK(GetResolver().RuleSets().Features().ContentAttributeNamesInRules.contains(u8"data-x"));
    }
  }

  TEST_CASE("StyleResolver: root-relative units on the root element", "[Style][StyleResolver]")
  {
    SECTION("font-size uses the initial font size, and the rest its own")
    {
      ResolverFixture fixture {
        u8"<!DOCTYPE html><html style='font-size: 2rem; padding-left: 2rem; line-height: 2rem'></html>"};
      auto style = fixture.Resolve(*fixture.Document->DocumentElement()).Style;
      CHECK(style->ComputedFontSize() == 32.0f);
      CHECK(ResolverFixture::Serialised(*style, style->PaddingLeft()) == "64px");
      CHECK(style->ComputedLineHeight() == 64.0f);
    }

    SECTION("rlh uses its own line height")
    {
      ResolverFixture fixture {
        u8"<!DOCTYPE html><html style='font-size: 20px; line-height: 30px; padding-left: 2rlh'></html>"};
      auto style = fixture.Resolve(*fixture.Document->DocumentElement()).Style;
      CHECK(ResolverFixture::Serialised(*style, style->PaddingLeft()) == "60px");
    }

    SECTION("Its pseudo-elements use its font size, font-size included")
    {
      ResolverFixture fixture {u8"<!DOCTYPE html><style>html { font-size: 20px }"
                               u8"html::before { content: ''; font-size: 2rem; padding-left: 3rem }</style>"};
      auto &root = *fixture.Document->DocumentElement();
      auto rootStyle = fixture.Resolve(root).Style;
      auto before = fixture.GetResolver().StyleForPseudoElement(
        root, PseudoElementRequest {css::PseudoElementType::Before},
        {.ParentStyle = rootStyle.get(), .DocumentElementStyle = rootStyle.get()});
      REQUIRE(before);
      CHECK(before->Style->ComputedFontSize() == 40.0f);
      CHECK(ResolverFixture::Serialised(*before->Style, before->Style->PaddingLeft()) == "60px");
    }
  }

  TEST_CASE("StyleResolver: random() base values", "[Style][StyleResolver]")
  {
    auto document = ResolverFixture::Parse(u8"<!DOCTYPE html><div id=a></div><div id=b></div>");
    auto a = document->GetElementById(u8"a");
    auto b = document->GetElementById(u8"b");
    css::specified::calc::RandomCachingKey key {
      Variant<css::specified::calc::Random::SharingOptions::Auto, CSSOMStringAtom> {CSSOMStringAtom(u8"x")}};

    CHECK_FALSE(a->HasRandomCachingKeyMap());
    auto value = a->LookupCSSRandomBaseValue({}, key);
    CHECK(a->HasRandomCachingKeyMap());
    CHECK(value >= 0.0);
    CHECK(value < 1.0);
    // Values are cached per element and pseudo-element.
    CHECK(a->LookupCSSRandomBaseValue({}, key) == value);
    CHECK_FALSE(b->HasRandomCachingKeyMap());

    auto shared = document->LookupCSSRandomBaseValue(key);
    CHECK(document->LookupCSSRandomBaseValue(key) == shared);
  }
}
