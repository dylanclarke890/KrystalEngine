#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilder.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/RuleTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/PropertyOrder.hpp"
#include "Krystal.Web/CSS/Cascade/MatchResult.hpp"
#include "Krystal.Web/CSS/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Keywords/GlobalKeyword.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/CSS/Variables/Specified/CustomProperty.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;
  using css::tests::ImmutableDeclarations;
  using css::tests::ToNarrow;

  namespace
  {
    struct BlockOptions
    {
      css::TreeContext TreeContext {css::TreeContext::Element};
      css::FromStyleAttribute FromStyleAttribute {css::FromStyleAttribute::No};
      CascadeLayerPriority CascadeLayerPriority {RuleSet::CascadeLayerPriorityForUnlayered};
    };

    KRYS_NODISCARD MatchedProperties Block(utf8_stringview css, const BlockOptions &options = {})
    {
      return MatchedProperties {.Properties = ImmutableDeclarations(css),
                                .TreeContext = options.TreeContext,
                                .FromStyleAttribute = options.FromStyleAttribute,
                                .CascadeLayerPriority = options.CascadeLayerPriority};
    }

    /// @brief Builds the fixture's style from matched declarations.
    struct BuilderTestFixture : BuilderFixture
    {
      Ref<MatchResult> Matched {MatchResult::Create()};

      void Build() noexcept
      {
        ComputedStyleBuilder builder {
          Style, ComputationInputs {.Document = Document, .ParentStyle = &ParentStyle}, *Matched};
        builder.ApplyAllProperties();
      }

      void BuildAuthor(utf8_stringview css) noexcept
      {
        Matched->AuthorDeclarations.push_back(Block(css));
        Build();
      }

      KRYS_NODISCARD static std::string Custom(const ComputedStyle &style, utf8_stringview name) noexcept
      {
        const auto *property = style.CustomPropertyValue(CSSOMStringAtom {name});
        if (!property)
        {
          return "<none>";
        }
        if (property->IsGuaranteedInvalid())
        {
          return "<invalid>";
        }
        return ToNarrow(property->PropertyValueSerialisation(style));
      }

      KRYS_NODISCARD std::string Custom(utf8_stringview name) const noexcept
      {
        return Custom(Style, name);
      }

      void Register(utf8_stringview name, utf8_stringview syntax, bool inherits, utf8_stringview initialValue)
      {
        css::tests::Tokens tokens {initialValue};
        css::PropertyRule::Descriptor descriptor {.Name = CSSOMStringAtom {name},
                                                  .Syntax = CSSOMString {syntax},
                                                  .Inherits = inherits,
                                                  .InitialValue =
                                                    css::VariableData::Create(tokens.Tokenizer.Tokens())};
        Document->TreeScopeStyle().GetCustomPropertyRegistry().RegisterFromStylesheet(descriptor);
        REQUIRE(Document->TreeScopeStyle().GetCustomPropertyRegistry().Get(CSSOMStringAtom {name}));
      }
    };
  }

  TEST_CASE_METHOD(BuilderTestFixture, "ComputedStyleBuilder: the cascade",
                   "[Style][ComputedStyleBuilder][css-cascade-5:initial-values][css-cascade-5:initial][css-"
                   "cascade-5:inherit]"
                   "[css-cascade-5:inherit-initial]")
  {
    SECTION("The winning declaration of each property is applied")
    {
      Matched->UserAgentDeclarations.push_back(Block(u8"display: block; opacity: 0.5"));
      Matched->AuthorDeclarations.push_back(Block(u8"opacity: 0.25"));
      Build();
      CHECK(Style.Display() == css::computed::Display::Block);
      CHECK(Style.Opacity() == css::computed::Opacity {0.25f});
    }

    SECTION("Font properties apply before the properties that depend on them")
    {
      BuildAuthor(u8"width: 2em; font-size: 20px; line-height: 2");
      CHECK(Serialised(Style.Width()) == "40px");
      CHECK(Style.ComputedFontSize() == 20);
    }

    SECTION("The writing mode applies before the properties that depend on it")
    {
      BuildAuthor(u8"margin-block-start: 2px; writing-mode: vertical-rl");
      CHECK(Serialised(Style.MarginRight()) == "2px");
    }

    SECTION("The zoom and line height apply before the lengths that depend on them")
    {
      BuildAuthor(u8"height: 1lh; line-height: 2em; font-size: 10px; zoom: 2");
      CHECK(Serialised(Style.Height()) == "20px");
      CHECK(Style.ComputedFontSize() == 20);
    }

    SECTION("Only what other properties depend on is ordered")
    {
      STATIC_CHECK(css::property_order::IsOrdered(PropertyId::WritingMode));
      STATIC_CHECK(css::property_order::IsOrdered(PropertyId::FontSize));
      STATIC_CHECK(css::property_order::IsOrdered(PropertyId::LineHeight));
      STATIC_CHECK(css::property_order::IsOrdered(PropertyId::BackgroundImage));
      STATIC_CHECK_FALSE(css::property_order::IsOrdered(PropertyId::Width));
      STATIC_CHECK_FALSE(css::property_order::IsOrdered(PropertyId::Display));
    }

    SECTION("Global keywords")
    {
      ParentStyle.SetOpacity(css::computed::Opacity {0.75f});
      BuildAuthor(u8"opacity: inherit; visibility: hidden");
      CHECK(Style.Opacity() == css::computed::Opacity {0.75f});

      Style = ComputedStyle::Clone(ParentStyle);
      Matched = MatchResult::Create();
      Matched->UserAgentDeclarations.push_back(Block(u8"opacity: 0.5"));
      Matched->AuthorDeclarations.push_back(Block(u8"opacity: unset"));
      Build();
      // Opacity isn't inherited, so unset is initial.
      CHECK(Style.Opacity() == css::computed::InitialOpacity());
    }

    SECTION("Explicitly inherited non-inherited properties are flagged")
    {
      BuildAuthor(u8"opacity: inherit");
      CHECK(Style.HasExplicitlyInheritedProperties());
    }

    SECTION("Logical properties are resolved against the writing mode")
    {
      BuildAuthor(u8"writing-mode: vertical-rl; margin-inline-start: 4px");
      CHECK(Serialised(Style.MarginTop()) == "4px");
    }

    SECTION("The coordinating list base properties are applied")
    {
      // Author properties that disable native appearance are applied to an element.
      auto div = Document->CreateElement(u8"div");
      REQUIRE_FALSE(div.HasException());
      Reset(div.Value().get());
      BuilderFixture::Build(PropertyId::BackgroundImage, u8"linear-gradient(red, blue), none");
      REQUIRE(Style.BackgroundLayers().ComputedLength() == 2);
      CHECK(Style.BackgroundLayers().ComputedFirst().HasImage());
      CHECK(Style.BackgroundLayers().ComputedFirst().IsImageSet());
      BuilderFixture::Build(PropertyId::MaskImage, u8"linear-gradient(red, blue)");
      CHECK(Style.MaskLayers().ComputedFirst().HasImage());
    }

    SECTION("An empty cascade applies nothing")
    {
      Build();
      CHECK(Style.Opacity() == css::computed::InitialOpacity());
    }
  }

  TEST_CASE_METHOD(BuilderTestFixture, "ComputedStyleBuilder: revert and revert-layer",
                   "[Style][ComputedStyleBuilder][css-cascade-5:defaulting-keywords][css-cascade-5:default]"
                   "[css-cascade-5:revert-layer]")
  {
    SECTION("revert rolls back to the user agent origin")
    {
      Matched->UserAgentDeclarations.push_back(Block(u8"display: block"));
      Matched->AuthorDeclarations.push_back(Block(u8"display: inline-block"));
      Matched->AuthorDeclarations.push_back(Block(u8"display: revert"));
      Build();
      CHECK(Style.Display() == css::computed::Display::Block);
    }

    SECTION("revert without a value from an earlier origin is unset")
    {
      BuildAuthor(u8"opacity: 0.5; opacity: revert");
      CHECK(Style.Opacity() == css::computed::InitialOpacity());
    }

    SECTION("revert-layer rolls back to the previous layer")
    {
      Matched->AuthorDeclarations.push_back(Block(u8"opacity: 0.25", {.CascadeLayerPriority = 1}));
      Matched->AuthorDeclarations.push_back(Block(u8"opacity: revert-layer", {.CascadeLayerPriority = 2}));
      Build();
      CHECK(Style.Opacity() == css::computed::Opacity {0.25f});
    }

    SECTION("revert on a custom property")
    {
      Matched->UserAgentDeclarations.push_back(Block(u8"--x: ua"));
      Matched->AuthorDeclarations.push_back(Block(u8"--x: author"));
      Matched->AuthorDeclarations.push_back(Block(u8"--x: revert"));
      Build();
      CHECK(Custom(u8"--x") == "ua");
    }

    SECTION("revert in the user agent origin is unset")
    {
      ParentStyle.SetOpacity(css::computed::Opacity {0.75f});
      Matched->UserAgentDeclarations.push_back(Block(u8"opacity: 0.5; opacity: revert"));
      Build();
      CHECK(Style.Opacity() == css::computed::InitialOpacity());
    }

    SECTION("revert in the user origin rolls back to the user agent origin")
    {
      Matched->UserAgentDeclarations.push_back(Block(u8"opacity: 0.5"));
      Matched->UserDeclarations.push_back(Block(u8"opacity: 0.25; opacity: revert"));
      Build();
      CHECK(Style.Opacity() == css::computed::Opacity {0.5f});
    }

    SECTION("revert rolls back presentational hints with the author origin")
    {
      Matched->UserAgentDeclarations.push_back(Block(u8"opacity: 0.5"));
      Matched->AuthorDeclarations.push_back(Block(
        u8"opacity: 0.25", {.CascadeLayerPriority = RuleSet::CascadeLayerPriorityForPresentationalHints}));
      Matched->AuthorDeclarations.push_back(Block(u8"opacity: revert"));
      Build();
      CHECK(Style.Opacity() == css::computed::Opacity {0.5f});
    }

    SECTION("revert-layer in the lowest layer rolls back to presentational hints, then the previous origin")
    {
      Matched->UserAgentDeclarations.push_back(Block(u8"opacity: 0.5; width: 1px"));
      Matched->AuthorDeclarations.push_back(Block(
        u8"opacity: 0.25", {.CascadeLayerPriority = RuleSet::CascadeLayerPriorityForPresentationalHints}));
      Matched->AuthorDeclarations.push_back(
        Block(u8"opacity: revert-layer; width: revert-layer", {.CascadeLayerPriority = 1}));
      Build();
      CHECK(Style.Opacity() == css::computed::Opacity {0.25f});
      CHECK(Serialised(Style.Width()) == "1px");
    }

    SECTION(
      "An important revert-layer rolls back past the declarations between its normal and important levels")
    {
      Matched->AuthorDeclarations.push_back(Block(u8"opacity: 0.25", {.CascadeLayerPriority = 1}));
      Matched->AuthorDeclarations.push_back(
        Block(u8"opacity: revert-layer !important", {.CascadeLayerPriority = 2}));
      Matched->AuthorDeclarations.push_back(Block(u8"opacity: 0.5 !important", {.CascadeLayerPriority = 3}));
      Matched->AuthorDeclarations.push_back(Block(u8"opacity: 0.75"));
      Build();
      CHECK(Style.Opacity() == css::computed::Opacity {0.25f});
    }

    SECTION("An important revert-layer in the style attribute keeps the important author rules")
    {
      Matched->AuthorDeclarations.push_back(Block(u8"opacity: 0.25 !important", {.CascadeLayerPriority = 1}));
      Matched->AuthorDeclarations.push_back(
        Block(u8"opacity: revert-layer !important", {.FromStyleAttribute = css::FromStyleAttribute::Yes}));
      Build();
      CHECK(Style.Opacity() == css::computed::Opacity {0.25f});
    }

    SECTION("revert-layer on one of a logical pair reverts the other")
    {
      Matched->AuthorDeclarations.push_back(Block(u8"height: 100px", {.CascadeLayerPriority = 1}));
      Matched->AuthorDeclarations.push_back(Block(u8"height: 200px", {.CascadeLayerPriority = 2}));
      Matched->AuthorDeclarations.push_back(Block(u8"block-size: revert-layer", {.CascadeLayerPriority = 2}));
      Build();
      CHECK(Serialised(Style.Height()) == "100px");
    }
  }

  TEST_CASE_METHOD(BuilderTestFixture, "ComputedStyleBuilder: var()", "[Style][ComputedStyleBuilder]")
  {
    SECTION("References are substituted")
    {
      BuildAuthor(u8"--w: 10px; width: var(--w); --nested: var(--w) var(--w)");
      CHECK(Serialised(Style.Width()) == "10px");
      CHECK(Custom(u8"--w") == "10px");
      CHECK(Custom(u8"--nested") == "10px 10px");
    }

    SECTION("Fallbacks")
    {
      BuildAuthor(u8"width: var(--missing, 5px); height: var(--missing, var(--also-missing, 6px))");
      CHECK(Serialised(Style.Width()) == "5px");
      CHECK(Serialised(Style.Height()) == "6px");
    }

    SECTION("A reference without a value or a fallback is invalid at computed-value time")
    {
      Matched->UserAgentDeclarations.push_back(Block(u8"width: 3px"));
      Matched->AuthorDeclarations.push_back(Block(u8"width: var(--missing)"));
      Build();
      // As if unset: width isn't inherited, so it's the initial value.
      CHECK(Serialised(Style.Width()) == "auto");
    }

    SECTION("A substituted value that doesn't parse is invalid at computed-value time")
    {
      BuildAuthor(u8"--c: red; width: var(--c)");
      CHECK(Serialised(Style.Width()) == "auto");
    }

    SECTION("Shorthands")
    {
      BuildAuthor(u8"--m: 1px 2px; margin: var(--m)");
      CHECK(Serialised(Style.MarginTop()) == "1px");
      CHECK(Serialised(Style.MarginLeft()) == "2px");
    }

    SECTION("Inherited custom properties")
    {
      ParentStyle.SetCustomPropertyValue(css::computed::CustomProperty::CreateForGuaranteedInvalid(u8"--p"),
                                         true);
      Matched->AuthorDeclarations.push_back(Block(u8"--q: inherit"));
      Build();
      CHECK(Custom(u8"--q") == "<invalid>");
    }

    SECTION("Cycles make the properties in them invalid")
    {
      BuildAuthor(u8"--a: var(--b); --b: var(--a); --c: var(--a, x); --d: ok; width: var(--a, 7px)");
      CHECK(Custom(u8"--a") == "<invalid>");
      CHECK(Custom(u8"--b") == "<invalid>");
      // --c isn't in the cycle: its reference to --a falls back.
      CHECK(Custom(u8"--c") == "x");
      CHECK(Custom(u8"--d") == "ok");
      CHECK(Serialised(Style.Width()) == "7px");
    }

    SECTION("Self references are cycles")
    {
      BuildAuthor(u8"--self: var(--self)");
      CHECK(Custom(u8"--self") == "<invalid>");
    }

    SECTION("Keywords in fallbacks of unregistered properties")
    {
      ParentStyle.SetCustomPropertyValue(
        css::computed::CustomProperty::CreateForVariableData(
          u8"--k", css::VariableData::Create(css::tests::Tokens {u8"parent"}.Tokenizer.Tokens())),
        true);
      BuildAuthor(u8"--k: var(--missing, inherit)");
      CHECK(Custom(u8"--k") == "parent");
    }
  }

  TEST_CASE_METHOD(BuilderTestFixture, "ComputedStyleBuilder: registered custom properties",
                   "[Style][ComputedStyleBuilder]")
  {
    SECTION("Values are computed with the syntax")
    {
      Register(u8"--len", u8"<length>", false, u8"7px");
      BuildAuthor(u8"font-size: 10px; --len: 2em");
      CHECK(Custom(u8"--len") == "20px");
    }

    SECTION("Unset is the initial value of a non-inherited property")
    {
      Register(u8"--len", u8"<length>", false, u8"7px");
      BuildAuthor(u8"--len: unset");
      CHECK(Custom(u8"--len") == "7px");
    }

    SECTION("Values that don't match are unset")
    {
      Register(u8"--len", u8"<length>", true, u8"7px");
      ParentStyle.SetCustomPropertyValue(
        Ref<const css::computed::CustomProperty> {
          Document->TreeScopeStyle().GetCustomPropertyRegistry().Get(u8"--len")->InitialValue},
        true);
      BuildAuthor(u8"--other: red; --len: var(--other)");
      // Inherited, so unset is the parent's value.
      CHECK(Custom(u8"--len") == "7px");
    }

    SECTION("Fallbacks must match the syntax")
    {
      Register(u8"--len", u8"<length>", false, u8"7px");
      BuildAuthor(u8"width: var(--len, red)");
      CHECK(Serialised(Style.Width()) == "auto");
    }

    SECTION("A font-relative value used by font-size is a cycle")
    {
      Register(u8"--f", u8"<length>", false, u8"1px");
      BuildAuthor(u8"--f: 2em; font-size: var(--f)");
      // font-size is invalid at computed-value time, so it inherits.
      CHECK(Style.ComputedFontSize() == ParentStyle.ComputedFontSize());
    }
  }

  TEST_CASE_METHOD(BuilderTestFixture, "ComputedStyleBuilder: what fonts depend on and what depends on them",
                   "[Style][ComputedStyleBuilder]")
  {
    /// Gives both styles a font size of 20px that isn't a length, such as 125%, and is inherited.
    auto setRelativeSize = [&]
    {
      auto description = ParentStyle.GetFontDescription();
      description.SetKeywordSizeFromIdentifier(css::KeywordId::Invalid);
      description.SpecifiedSize = 20;
      description.SetComputedSize(20);
      ParentStyle.SetFontDescription(FontCascadeDescription {description});
      Style.SetFontDescription(krys::move(description));
    };

    SECTION("font-size from a custom property")
    {
      BuildAuthor(u8"--size: 2em; font-size: var(--size); width: 1em");
      CHECK(Style.ComputedFontSize() == 32);
      CHECK(Serialised(Style.Width()) == "32px");
    }

    SECTION("font-size from a registered custom property")
    {
      Register(u8"--size", u8"<length>", false, u8"1px");
      BuildAuthor(u8"--size: 25px; font-size: var(--size); width: 2em");
      CHECK(Style.ComputedFontSize() == 25);
      CHECK(Serialised(Style.Width()) == "50px");
    }

    SECTION("A custom property that needs the font, used by another font property")
    {
      Register(u8"--spacing", u8"<length>", false, u8"1px");
      BuildAuthor(u8"letter-spacing: var(--spacing); --spacing: 0.5em; font-size: 20px");
      CHECK(Custom(u8"--spacing") == "10px");
      CHECK(Serialised(Style.ComputedLetterSpacing()) == "10px");
      CHECK(Style.GetFontCascade().LetterSpacing() == 10);
      CHECK(Style.GetFontDescription().DisableLigaturesForSpacing);
    }

    SECTION("A custom property uses the final size of a monospace font")
    {
      Register(u8"--len", u8"<length>", false, u8"1px");
      BuildAuthor(u8"--len: 2em; font-family: monospace");
      CHECK(Style.ComputedFontSize() == 13);
      CHECK(Custom(u8"--len") == "26px");
    }

    SECTION("An inherited relative size is scaled once for a monospace font")
    {
      setRelativeSize();
      BuildAuthor(u8"font-family: monospace");
      CHECK(Style.ComputedFontSize() == 20 * 13.0f / 16);
    }

    SECTION("It's scaled once when spacing needs the font early too")
    {
      setRelativeSize();
      BuildAuthor(u8"font-family: monospace; letter-spacing: 1em");
      CHECK(Style.ComputedFontSize() == 20 * 13.0f / 16);
      CHECK(Style.GetFontCascade().LetterSpacing() == 20 * 13.0f / 16);
    }

    SECTION("A length isn't scaled for a monospace font")
    {
      BuildAuthor(u8"font-family: monospace; font-size: 20px");
      CHECK(Style.ComputedFontSize() == 20);
    }

    SECTION("A percentage is of the parent's size, and scaled for a monospace font")
    {
      BuildAuthor(u8"font-family: monospace; font-size: 200%");
      CHECK(Style.ComputedFontSize() == 26);
    }

    SECTION("The initial family and size don't depend on the parent")
    {
      ParentStyle.SetFontFamily(
        {css::generic_font_family_names::MonospaceFamily(), css::computed::FontFamilyKind::Generic});
      Style.SetFontFamily(
        {css::generic_font_family_names::MonospaceFamily(), css::computed::FontFamilyKind::Generic});
      auto initial = ComputedStyle::Clone(*StyleResolver::DefaultStyleForElement(*Document, nullptr));
      BuildAuthor(u8"font-family: initial; font-size: initial");
      CHECK(Style.FontFamily() == initial.FontFamily());
      CHECK(Style.ComputedFontSize() == 16);
    }

    SECTION("The size follows the zoom")
    {
      BuildAuthor(u8"zoom: 2; font-size: 10px");
      CHECK(Style.GetFontDescription().SpecifiedSize == 10);
      CHECK(Style.ComputedFontSize() == 20);
      CHECK(Style.GetFontDescription().UsedZoomFactor == 2);
    }

    SECTION("An inherited size follows the zoom")
    {
      BuildAuthor(u8"zoom: 2");
      CHECK(Style.GetFontDescription().SpecifiedSize == 16);
      CHECK(Style.ComputedFontSize() == 32);
    }

    SECTION("The orientation follows the writing mode")
    {
      BuildAuthor(u8"writing-mode: vertical-rl; text-orientation: upright");
      CHECK(Style.GetFontDescription().Orientation == FontOrientation::Vertical);
      CHECK(Style.GetFontDescription().NonCJKOrientation == NonCJKGlyphOrientation::Upright);
    }

    SECTION("The furthest math depths")
    {
      ParentStyle.SetMathDepth(css::computed::MathDepth {-5});
      BuildAuthor(u8"math-depth: 2147483647; font-size: math");
      CHECK(Style.ComputedFontSize() == 0);
    }

    SECTION("Math depth scales the parent's size")
    {
      BuildAuthor(u8"math-depth: 1; font-size: math");
      CHECK(Style.ComputedFontSize() == 16 * 0.71f);
    }
  }

  TEST_CASE_METHOD(BuilderTestFixture, "ComputedStyleBuilder: custom properties for container queries",
                   "[Style][ComputedStyleBuilder]")
  {
    Register(u8"--len", u8"<length>", false, u8"7px");
    ComputedStyleBuilder builder {
      Style, ComputationInputs {.Document = Document, .ParentStyle = &ParentStyle}, *Matched};

    auto resolve = [&](utf8_stringview name, css::GlobalKeyword keyword)
    {
      return builder.Values().ResolveForContainerQuery(
        css::specified::CustomProperty {.Name = CSSOMStringAtom {name}, .Value = keyword});
    };

    auto initial = resolve(u8"--len", css::GlobalKeyword::Initial);
    REQUIRE(initial);
    CHECK(Custom(Style, u8"--len") == "<none>");
    CHECK(ToNarrow(initial->PropertyValueSerialisation(Style)) == "7px");

    CHECK(resolve(u8"--unregistered", css::GlobalKeyword::Initial)->IsGuaranteedInvalid());
    CHECK_FALSE(resolve(u8"--len", css::GlobalKeyword::Revert));
    CHECK_FALSE(resolve(u8"--unregistered", css::GlobalKeyword::RevertLayer));

    auto parentValue = css::computed::CustomProperty::CreateForVariableData(
      u8"--unregistered", css::VariableData::Create(css::tests::Tokens {u8"parent"}.Tokenizer.Tokens()));
    ParentStyle.SetCustomPropertyValue(parentValue, true);
    CHECK(resolve(u8"--unregistered", css::GlobalKeyword::Inherit)->IsVariableData());
    CHECK(resolve(u8"--unregistered", css::GlobalKeyword::Unset)->IsVariableData());
    CHECK(ToNarrow(resolve(u8"--len", css::GlobalKeyword::Inherit)->PropertyValueSerialisation(Style))
          == "7px");

    // A registration can leave out the initial value if any value is allowed.
    css::PropertyRule::Descriptor any {.Name = u8"--any", .Syntax = u8"*", .Inherits = false};
    Document->TreeScopeStyle().GetCustomPropertyRegistry().RegisterFromStylesheet(any);
    REQUIRE(Document->TreeScopeStyle().GetCustomPropertyRegistry().Get(u8"--any"));
    auto anyInitial = resolve(u8"--any", css::GlobalKeyword::Initial);
    REQUIRE(anyInitial);
    CHECK(anyInitial->IsGuaranteedInvalid());
  }

  TEST_CASE_METHOD(BuilderTestFixture, "ComputedStyleBuilder: cycles between custom properties",
                   "[Style][ComputedStyleBuilder]")
  {
    /// Gives the parent @p name with the value `parent`.
    auto setParentValue = [&](utf8_stringview name)
    {
      ParentStyle.SetCustomPropertyValue(
        css::computed::CustomProperty::CreateForVariableData(
          CSSOMStringAtom {name},
          css::VariableData::Create(css::tests::Tokens {u8"parent"}.Tokenizer.Tokens())),
        true);
      Style.SetCustomPropertyValue(ShareRef(*ParentStyle.CustomPropertyValue(CSSOMStringAtom {name})), true);
    };

    SECTION("Two cycles through the same property")
    {
      BuildAuthor(u8"--a: var(--b, 1) var(--c, 2); --b: var(--a, 3); --c: var(--a, 4); --d: var(--c, 5)");
      CHECK(Custom(u8"--a") == "<invalid>");
      CHECK(Custom(u8"--b") == "<invalid>");
      CHECK(Custom(u8"--c") == "<invalid>");
      CHECK(Custom(u8"--d") == "5");
    }

    SECTION("A cycle closed through a property that's already been resolved")
    {
      BuildAuthor(u8"--a: var(--b, 1) var(--e, 2); --b: var(--c, 3); --c: var(--a, 4); --e: var(--c, 5)");
      CHECK(Custom(u8"--a") == "<invalid>");
      CHECK(Custom(u8"--b") == "<invalid>");
      CHECK(Custom(u8"--c") == "<invalid>");
      CHECK(Custom(u8"--e") == "<invalid>");
    }

    SECTION("A cycle reached from outside")
    {
      BuildAuthor(u8"--out: var(--a, ok); --a: var(--b); --b: var(--c); --c: var(--b); --after: var(--out)");
      CHECK(Custom(u8"--out") == "ok");
      CHECK(Custom(u8"--after") == "ok");
      CHECK(Custom(u8"--a") == "<invalid>");
      CHECK(Custom(u8"--b") == "<invalid>");
    }

    SECTION("A cycle through an unused fallback")
    {
      BuildAuthor(u8"--ok: 1; --a: var(--ok, var(--a))");
      CHECK(Custom(u8"--a") == "<invalid>");
    }

    SECTION("Inherited values don't hide a cycle")
    {
      setParentValue(u8"--a");
      setParentValue(u8"--b");
      BuildAuthor(u8"--a: var(--b, 1); --b: var(--a, 2)");
      CHECK(Custom(u8"--a") == "<invalid>");
      CHECK(Custom(u8"--b") == "<invalid>");
    }

    SECTION("A cycle closed by what revert goes back to")
    {
      setParentValue(u8"--a");
      Matched->UserAgentDeclarations.push_back(Block(u8"--a: var(--b, 1)"));
      Matched->AuthorDeclarations.push_back(Block(u8"--a: revert; --b: var(--a, 2)"));
      Build();
      CHECK(Custom(u8"--a") == "<invalid>");
      CHECK(Custom(u8"--b") == "<invalid>");
    }

    SECTION("Registered properties in a cycle are unset")
    {
      Register(u8"--len", u8"<length>", false, u8"7px");
      BuildAuthor(u8"--len: var(--x); --x: var(--len)");
      CHECK(Custom(u8"--len") == "7px");
      CHECK(Custom(u8"--x") == "<invalid>");
    }

    SECTION("font-size through several custom properties")
    {
      Register(u8"--f", u8"<length>", false, u8"1px");
      BuildAuthor(u8"--f: 2em; --g: var(--f); font-size: var(--g, 30px); width: var(--f)");
      CHECK(Style.ComputedFontSize() == 16);
    }
  }

  TEST_CASE_METHOD(BuilderTestFixture, "ComputedStyleBuilder: CSS-wide keywords after substitution",
                   "[Style][ComputedStyleBuilder]")
  {
    SECTION("On other properties")
    {
      ParentStyle.SetOpacity(css::computed::Opacity {0.75f});
      Matched->UserAgentDeclarations.push_back(Block(u8"width: 3px"));
      Matched->AuthorDeclarations.push_back(
        Block(u8"opacity: var(--missing, inherit); width: var(--missing, revert)"));
      Build();
      CHECK(Style.Opacity() == css::computed::Opacity {0.75f});
      CHECK(Style.HasExplicitlyInheritedProperties());
      CHECK(Serialised(Style.Width()) == "3px");
    }

    SECTION("On unregistered custom properties")
    {
      Matched->UserAgentDeclarations.push_back(Block(u8"--ua: 1; --x: var(--ua) 2"));
      Matched->AuthorDeclarations.push_back(Block(u8"--x: var(--missing, revert)"));
      Build();
      CHECK(Custom(u8"--x") == "1 2");
    }

    SECTION("On registered custom properties")
    {
      Register(u8"--len", u8"<length>", false, u8"7px");
      ParentStyle.SetCustomPropertyValue(
        css::computed::CustomProperty::CreateForValue(
          u8"--len", css::computed::CustomPropertyValue {css::computed::Number<> {5}}),
        false);
      BuildAuthor(u8"--len: var(--missing, inherit)");
      CHECK(Custom(u8"--len") == "5");
    }

    SECTION("Explicitly inherited custom properties are flagged if they don't inherit")
    {
      Register(u8"--len", u8"<length>", false, u8"7px");
      BuildAuthor(u8"--len: inherit; --other: inherit");
      CHECK(Custom(u8"--len") == "7px");
      CHECK(Style.HasExplicitlyInheritedProperties());
    }
  }

  TEST_CASE_METHOD(BuilderTestFixture, "ComputedStyleBuilder: revert with position-try tactics",
                   "[Style][ComputedStyleBuilder]")
  {
    PositionTryFallback = ComputedStyleBuilderPositionTryFallback {
      nullptr, {css::computed::PositionTryFallbackTactic::FlipInline}};
    Matched->UserAgentDeclarations.push_back(Block(u8"left: 1px; right: 2px"));
    Matched->AuthorDeclarations.push_back(Block(u8"left: revert; right: 4px"));
    ComputedStyleBuilder builder {Style,
                                  ComputationInputs {.Document = Document,
                                                     .ParentStyle = &ParentStyle,
                                                     .PositionTryFallback = PositionTryFallback},
                                  *Matched};
    builder.ApplyAllProperties();
    // The values are the ones declared, and are then flipped.
    CHECK(Serialised(Style.Left()) == "4px");
    CHECK(Serialised(Style.Right()) == "1px");
  }

  TEST_CASE("ComputedStyleBuilder: native appearance", "[Style][ComputedStyleBuilder]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>.red { background-color: red } .blue { color: blue }
      .revert { background-color: revert }</style>
      <button id=plain></button><button id=red class=red></button><button id=blue class=blue></button>
      <button id=revert class=revert></button><p id=p class=red></p>)"};
    auto isDisabled = [&](DOMStringView id)
    {
      return fixture.Resolve(fixture.ById(id)).Style->NativeAppearanceDisabled();
    };

    // The page's background replaces a control's, but the user agent's own doesn't.
    CHECK_FALSE(isDisabled(u8"plain"));
    CHECK(isDisabled(u8"red"));
    CHECK_FALSE(isDisabled(u8"blue"));
    CHECK_FALSE(isDisabled(u8"revert"));
    CHECK_FALSE(isDisabled(u8"p"));
  }
}
