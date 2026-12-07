#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/RuleTestUtils.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/PositionTryRule.hpp"
#include "Krystal.Web/Css/Modules/Cascade/ImportRule.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/Css/Modules/MediaQueries/MediaQueryParser.hpp"
#include "Krystal.Web/Css/Modules/Mixins/FunctionRule.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("PositionTryRule", "[CSS][Rules][PositionTryRule]")
  {
    auto rule = PositionTryRule::Create(u8"--flip", ImmutableDeclarations(u8"top: 1px"));
    CHECK(rule->Type() == RuleType::PositionTry);
    CHECK(rule->IsPositionTryRule());
    CHECK(rule->Name() == u8"--flip");
    CHECK(AsText(rule->Properties()) == "top: 1px;");
    CHECK_FALSE(rule->Properties().IsMutable());

    auto copy = rule->Copy();
    CHECK(&copy->Properties() != &rule->Properties());
    CHECK(copy->Properties().IsMutable());

    auto &mutableProperties = rule->MutableProperties();
    CHECK(&mutableProperties == &rule->MutableProperties());
    CHECK(rule->Properties().IsMutable());
  }

  TEST_CASE("FunctionRule", "[CSS][Rules][FunctionRule]")
  {
    auto body = FunctionDeclarationsRule::Create(ParseDeclarations(u8"--x: 1px")->ImmutableCopyIfNeeded());
    CHECK(body->Type() == RuleType::FunctionDeclarations);
    CHECK(Is<FunctionDeclarationsRule>(static_cast<Rule &>(*body)));
    CHECK(body->CustomProperties().size() == 1);
    CHECK_FALSE(body->Result());
    CHECK(body->DeclarationCount() == 1);
    CHECK(body->DeclarationNameAt(0) == u8"--x");

    List<FunctionRule::Parameter> parameters;
    parameters.push_back({CSSOMStringAtom(u8"--a"), CustomPropertySyntax::Universal(), nullptr});
    auto rule =
      FunctionRule::Create(u8"--f", krys::move(parameters), CustomPropertySyntax::Universal(), {body});
    CHECK(rule->Type() == RuleType::Function);
    CHECK(rule->IsGroupRule());
    CHECK(Is<FunctionRule>(static_cast<Rule &>(*rule)));
    CHECK(rule->Name() == u8"--f");
    REQUIRE(rule->Parameters().size() == 1);
    CHECK(rule->Parameters()[0].Name == u8"--a");
    CHECK(rule->ReturnType().IsUniversal());

    auto copy = rule->Copy();
    REQUIRE(copy->ChildRules().size() == 1);
    CHECK(copy->ChildRules()[0].get() != body.get());
    CHECK(copy->Parameters().size() == 1);
  }

  TEST_CASE("ImportRule", "[CSS][Rules][ImportRule]")
  {
    auto rule =
      ImportRule::Create(u8"a.css", mq::MediaQueryParser::Parse(u8"print", StrictParserContext()),
                         CascadeLayerName {CSSOMStringAtom(u8"base")}, {u8"(display: grid)", false});
    CHECK(rule->Type() == RuleType::Import);
    CHECK(rule->IsImportRule());
    CHECK(rule->Href() == u8"a.css");
    CHECK(rule->MediaQueries().size() == 1);
    REQUIRE(rule->GetCascadeLayerName());
    CHECK(*rule->GetCascadeLayerName() == CascadeLayerName {CSSOMStringAtom(u8"base")});
    CHECK(rule->SupportsText() == u8"(display: grid)");
    CHECK_FALSE(rule->SupportsMatches());
    CHECK_FALSE(rule->IsLoading());
    CHECK(rule->StyleSheet() == nullptr);
    CHECK(rule->ParentStyleSheet() == nullptr);

    rule->SetMediaQueries({});
    CHECK(rule->MediaQueries().empty());

    // Not loaded, so cancelling does nothing.
    rule->CancelLoad();

    auto sheet = StyleSheetContents::Create();
    rule->SetParentStyleSheet(sheet.get());
    CHECK(rule->ParentStyleSheet() == sheet.get());
    rule->ClearParentStyleSheet();
    CHECK(rule->ParentStyleSheet() == nullptr);

    auto defaults = ImportRule::Create(u8"b.css", {}, {}, {});
    CHECK_FALSE(defaults->GetCascadeLayerName());
    CHECK(defaults->SupportsMatches());
    CHECK(defaults->SupportsText().empty());
  }
}
