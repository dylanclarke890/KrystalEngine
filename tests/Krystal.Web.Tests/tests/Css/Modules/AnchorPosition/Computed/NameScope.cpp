#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/NameScope.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"

namespace krys::web::style::tests
{
  namespace
  {
    css::CommaSeparatedListHashSet<css::CustomIdentifier> Names(std::initializer_list<const char8_t *> names)
    {
      css::CommaSeparatedListHashSet<css::CustomIdentifier> result;
      for (const auto *name : names)
      {
        result.Value.insert({CSSOMStringAtom {name}});
      }
      return result;
    }

    // Which alternative `SwitchOn` visits: 0 for `none`, 1 for `all`, 2 for names.
    int Alternative(const NameScope &scope)
    {
      return scope.SwitchOn([](css::keywords::None) { return 0; }, [](css::keywords::All) { return 1; },
                            [](const css::CommaSeparatedListHashSet<css::CustomIdentifier> &) { return 2; });
    }
  }

  TEST_CASE("NameScope", "[Style][NameScope]")
  {
    auto none = NameScope {css::keywords::None {}};
    auto all = NameScope {css::keywords::All {}, ScopeOrdinal::Element};
    auto names = NameScope {Names({u8"--a", u8"--b"}), ScopeOrdinal::Element};

    CHECK(Alternative(none) == 0);
    CHECK(Alternative(all) == 1);
    CHECK(Alternative(names) == 2);
    // An empty name list behaves as `none`.
    CHECK(Alternative(NameScope {Names({}), ScopeOrdinal::Element}) == 0);

    CHECK(names == NameScope {Names({u8"--a", u8"--b"}), ScopeOrdinal::Element});
    // Order matters.
    CHECK_FALSE(names == NameScope {Names({u8"--b", u8"--a"}), ScopeOrdinal::Element});
    CHECK_FALSE(names == NameScope {Names({u8"--a", u8"--b"}), ScopeOrdinal::Shadow});
    CHECK_FALSE(none == all);
  }

  TEST_CASE_METHOD(BuilderFixture, "NameScope: conversion", "[Style][NameScope]")
  {
    using css::PrimitiveValue;
    using css::ValueId;
    auto convert = [&](const css::Value &value)
    {
      return CSSValueConversion<NameScope> {}(*State, value);
    };

    Build(css::PropertyId::AnchorScope, u8"none");
    CHECK(Style.AnchorScope().Type == NameScope::Type::None);

    // Names are scoped to the declaration's style scope.
    Build(css::PropertyId::AnchorScope, u8"all");
    CHECK(Style.AnchorScope() == NameScope {css::keywords::All {}, ScopeOrdinal::Element});
    Build(css::PropertyId::AnchorScope, u8"--a", ScopeOrdinal::Shadow);
    CHECK(Style.AnchorScope() == NameScope {Names({u8"--a"}), ScopeOrdinal::Shadow});
    Build(css::PropertyId::TimelineScope, u8"--a, --b");
    CHECK(Style.TimelineScope() == NameScope {Names({u8"--a", u8"--b"}), ScopeOrdinal::Element});

    // A value that isn't a parsed scope is invalid at computed-value time.
    CHECK(convert(*PrimitiveValue::Create(ValueId::Auto)).Type == NameScope::Type::None);
    CHECK(IsInvalid());
  }
}
