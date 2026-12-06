#include "Krystal.Web/Css/Modules/CSSOM/CSSComputedStyleDeclaration.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ResolverTestUtils.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/Html/Window.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD std::string PropertyValueText(CSSStyleDeclaration &declaration, CSSOMStringView property)
    {
      return ToNarrow(declaration.GetPropertyValue(CSSOMString(property)));
    }
  }

  TEST_CASE_METHOD(ValueFixture, "CSSComputedStyleDeclaration: getComputedStyle", "[CSS][CSSOM]")
  {
    style::tests::ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      #a { color: rgb(0, 0, 255); margin: 1px 2px; --x: 3 }
      #a::before { content: "b"; color: rgb(255, 0, 0) }
    </style><div id=a></div>)"};
    auto &a = fixture.ById(u8"a");
    auto style = fixture.Document->Window()->GetComputedStyle(a);

    CHECK(style->GetStyleDeclarationType() == StyleDeclarationType::Style);
    CHECK(PropertyValueText(*style, u8"color") == "rgb(0, 0, 255)");
    CHECK(PropertyValueText(*style, u8"margin") == "1px 2px");
    CHECK(PropertyValueText(*style, u8"margin-left") == "2px");
    CHECK(PropertyValueText(*style, u8"--x") == "3");
    CHECK(PropertyValueText(*style, u8"not-a-property").empty());
    CHECK(style->GetPropertyPriority(u8"color").empty());
    CHECK(style->CssText().empty());
    CHECK_FALSE(style->ParentRule());

    // The declaration is read-only.
    CHECK(style->SetProperty(u8"color", u8"red", u8"").HasException());
    CHECK(style->RemoveProperty(u8"color").HasException());
    CHECK(style->SetCssText(u8"color: red").HasException());

    // It lists every exposed computed property, then the custom properties.
    auto exposed = static_cast<uint32>(fixture.Document->ExposedComputedCSSPropertyIds().size());
    CHECK(exposed > 0);
    CHECK(style->Length() == exposed + 1);
    CHECK(ToNarrow(style->Item(0))
          == ToNarrow(ToString(fixture.Document->ExposedComputedCSSPropertyIds()[0])));
    CHECK(ToNarrow(style->Item(exposed)) == "--x");
    CHECK(style->Item(exposed + 1).empty());

    // It's live.
    REQUIRE_FALSE(a.SetAttribute(u8"style", u8"color: rgb(0, 128, 0)").HasException());
    CHECK(PropertyValueText(*style, u8"color") == "rgb(0, 128, 0)");

    auto &properties = static_cast<CSSStyleProperties &>(*style);
    CHECK(ToNarrow(properties.GetPropertyValueInternal(PropertyId::MarginTop)) == "1px");
    CHECK(ToNarrow(properties.CopyProperties()->GetPropertyValue(PropertyId::MarginTop)) == "1px");

    SECTION("pseudo-elements")
    {
      auto before = fixture.Document->Window()->GetComputedStyle(a, u8"::before");
      CHECK(PropertyValueText(*before, u8"color") == "rgb(255, 0, 0)");
      CHECK(PropertyValueText(*before, u8"content") == "\"b\"");

      // A string that doesn't start with a colon is ignored.
      CHECK(PropertyValueText(*fixture.Document->Window()->GetComputedStyle(a, u8"before"), u8"color")
            == "rgb(0, 128, 0)");

      // An invalid pseudo-element gives an empty declaration.
      auto invalid = fixture.Document->Window()->GetComputedStyle(a, u8"::nonsense");
      CHECK(invalid->Length() == 0);
      CHECK(PropertyValueText(*invalid, u8"color").empty());
    }
  }

  TEST_CASE_METHOD(ValueFixture, "CSSComputedStyleDeclaration: property names and order",
                   "[CSS][CSSOM][cssom-1:dom-window-getcomputedstyle]")
  {
    style::tests::ResolverFixture fixture {
      u8"<!DOCTYPE html><style>#a { color: rgb(0, 0, 255); --x: 3 }</style><div id=a></div>"};
    auto style = fixture.Document->Window()->GetComputedStyle(fixture.ById(u8"a"));

    // A property's name is ASCII case-insensitive; a custom property's isn't.
    CHECK(PropertyValueText(*style, u8"COLOR") == "rgb(0, 0, 255)");
    CHECK(PropertyValueText(*style, u8"--X").empty());

    // The longhands come in lexicographical order.
    auto exposed = static_cast<uint32>(fixture.Document->ExposedComputedCSSPropertyIds().size());
    auto outOfOrder = 0;
    for (uint32 index = 1; index < exposed; ++index)
    {
      outOfOrder += !(style->Item(index - 1) < style->Item(index));
    }
    CHECK(outOfOrder == 0);
  }

  TEST_CASE_METHOD(ValueFixture, "CSSComputedStyleDeclaration: a disconnected element has no declarations",
                   "[CSS][CSSOM][cssom-1:dom-window-getcomputedstyle]")
  {
    style::tests::ResolverFixture fixture {u8"<!DOCTYPE html><div id=a style=color:red></div>"};
    auto &a = fixture.ById(u8"a");
    auto style = fixture.Document->Window()->GetComputedStyle(a);
    CHECK(style->Length() > 0);
    REQUIRE_FALSE(a.Remove().HasException());
    CHECK(style->Length() == 0);
    CHECK(style->Item(0).empty());
    CHECK(PropertyValueText(*style, u8"color").empty());
  }
}
