#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Contain/Computed/Contain.hpp"
#include "Krystal.Web/Css/Contain/Computed/ContainerName.hpp"
#include "Krystal.Web/Css/Contain/Computed/ContainerType.hpp"
#include "Krystal.Web/Css/Contain/Computed/ContentVisibility.hpp"
#include "Krystal.Web/Css/Contain/Used/Contain.hpp"
#include "Krystal.Web/Css/Values/Computed/Storage/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrNoneConversion.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <algorithm>

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style contain", "[Style][Values][Contain]")
  {
    using css::computed::Contain;
    using css::computed::ContainValue;

    CHECK(Convert<Contain, PropertyId::Contain>(u8"none").IsNone());
    auto strict = Convert<Contain, PropertyId::Contain>(u8"strict");
    CHECK(strict
          == Contain {ContainValue::Size, ContainValue::Layout, ContainValue::Paint, ContainValue::Style});
    CHECK(Serialised(strict) == "strict");
    CHECK(Serialised(Convert<Contain, PropertyId::Contain>(u8"content")) == "content");
    auto list = Convert<Contain, PropertyId::Contain>(u8"inline-size layout");
    CHECK(list == Contain {ContainValue::InlineSize, ContainValue::Layout});
    CHECK(Serialised(list) == "inline-size layout");
    CHECK(css::FromKeywordId<ContainValue>(css::ToKeywordId(ContainValue::Paint)) == ContainValue::Paint);
  }

  TEST_CASE_METHOD(BuilderFixture, "Style container queries' keywords", "[Style][Values][Contain]")
  {
    namespace computed = css::computed;

    auto containRoundTrips = []<typename T>(std::initializer_list<T> values)
    {
      return std::ranges::all_of(values, [](T value)
                                 { return css::FromKeywordId<T>(css::ToKeywordId(value)) == value; });
    };

    SECTION("container-name")
    {
      // Names are scoped to the tree they're declared in, so they're built as the resolver builds them.
      Build(PropertyId::ContainerName, u8"none");
      CHECK(Style.ContainerNames().IsNone());
      Build(PropertyId::ContainerName, u8"sidebar main");
      CHECK(Serialised(Style.ContainerNames()) == "sidebar main");
    }

    SECTION("container-type")
    {
      CHECK(Convert<computed::ContainerType, PropertyId::ContainerType>(u8"inline-size")
            == computed::ContainerType::InlineSize);
      CHECK(containRoundTrips({computed::ContainerType::Normal, computed::ContainerType::Size,
                               computed::ContainerType::InlineSize}));
      CHECK(Serialised(computed::ContainerType::Normal) == "normal");
    }

    SECTION("content-visibility")
    {
      CHECK(Convert<computed::ContentVisibility, PropertyId::ContentVisibility>(u8"auto")
            == computed::ContentVisibility::Auto);
      CHECK(containRoundTrips({computed::ContentVisibility::Visible, computed::ContentVisibility::Auto,
                               computed::ContentVisibility::Hidden}));
      CHECK(Serialised(computed::ContentVisibility::Hidden) == "hidden");
    }
  }

  TEST_CASE("content-visibility: blending", "[Style][Values][Contain]")
  {
    using css::computed::ContentVisibility;
    CHECK_FALSE(css::CanBlend(computed::ContentVisibility::Hidden, computed::ContentVisibility::Visible));

    // Discrete, but hidden only holds at its end.
    CHECK(css::Blend(computed::ContentVisibility::Hidden, computed::ContentVisibility::Auto,
                     BlendingContext {0, true})
          == computed::ContentVisibility::Hidden);
    CHECK(css::Blend(computed::ContentVisibility::Hidden, computed::ContentVisibility::Auto,
                     BlendingContext {0.1, true})
          == computed::ContentVisibility::Auto);
    CHECK(css::Blend(computed::ContentVisibility::Visible, computed::ContentVisibility::Hidden,
                     BlendingContext {0.9, true})
          == computed::ContentVisibility::Visible);
    CHECK(css::Blend(computed::ContentVisibility::Visible, computed::ContentVisibility::Auto,
                     BlendingContext {0.6, true})
          == computed::ContentVisibility::Auto);
  }

  TEST_CASE("Used containment", "[Style][Values][Contain]")
  {
    using css::computed::ContainerType;
    using css::computed::ContainValue;
    css::computed::Contain paint {krys::EnumSet<ContainValue> {ContainValue::Paint}};
    CHECK(css::used::Contain(paint, computed::ContainerType::Normal) == paint);

    auto size = css::used::Contain(paint, computed::ContainerType::Size);
    CHECK(size.Contains(ContainValue::Paint));
    CHECK(size.Contains(ContainValue::Style));
    CHECK(size.Contains(ContainValue::Size));
    CHECK_FALSE(size.Contains(ContainValue::InlineSize));

    auto inlineSize = css::used::Contain(css::keywords::None {}, computed::ContainerType::InlineSize);
    CHECK(inlineSize.Contains(ContainValue::InlineSize));
    CHECK(inlineSize.Contains(ContainValue::Style));
    CHECK_FALSE(inlineSize.Contains(ContainValue::Size));
  }
}
