#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Contain/Computed/Contain.hpp"
#include "Krystal.Web/Css/Modules/Contain/Computed/ContainerName.hpp"
#include "Krystal.Web/Css/Modules/Contain/Computed/ContainerType.hpp"
#include "Krystal.Web/Css/Modules/Contain/Computed/ContentVisibility.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"
#include <algorithm>

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style contain", "[Style][Values][Contain]")
  {
    using css::computed::Contain;
    using css::computed::ContainValue;

    CHECK(Convert<Contain, PropertyId::Contain>(u8"none").IsNone());
    auto strict = Convert<Contain, PropertyId::Contain>(u8"strict");
    CHECK(strict.ContainsAll(
      {ContainValue::Size, ContainValue::Layout, ContainValue::Paint, ContainValue::Style}));
    CHECK(Serialised(strict) == "strict");
    CHECK(Serialised(Convert<Contain, PropertyId::Contain>(u8"content")) == "content");
    auto list = Convert<Contain, PropertyId::Contain>(u8"inline-size layout");
    CHECK(list.ContainsOnly({ContainValue::InlineSize, ContainValue::Layout}));
    CHECK(Serialised(list) == "inline-size layout");
    CHECK(FromValueId<ContainValue>(ToValueId(ContainValue::Paint)) == ContainValue::Paint);
  }

  TEST_CASE_METHOD(BuilderFixture, "Style container queries' keywords", "[Style][Values][Contain]")
  {
    namespace computed = css::computed;

    auto containRoundTrips = []<typename T>(std::initializer_list<T> values)
    {
      return std::ranges::all_of(values, [](T value) { return FromValueId<T>(ToValueId(value)) == value; });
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
}
