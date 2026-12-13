#include "Krystal.Web/Css/Values/Computed/Storage/EnumSetOrKeyword.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::tests
{
  enum class KeywordTestFlag : uint8
  {
    A,
    B,
    C,
  };

  consteval KeywordTestFlag MaxEnumValue(KeywordTestFlag) noexcept
  {
    return KeywordTestFlag::C;
  }

  namespace
  {
    struct TestFlagsOrNone : computed::EnumSetOrKeyword<TestFlagsOrNone, KeywordTestFlag, keywords::None>
    {
      using Base::Base;
    };
  }

  TEST_CASE("EnumSetOrKeyword", "[CSS][Generic]")
  {
    using Flag = KeywordTestFlag;
    STATIC_CHECK(VariantLike<TestFlagsOrNone>);
    auto sizeOrMinusOne = [](const TestFlagsOrNone &value)
    {
      return value.SwitchOn([](keywords::None) { return -1; },
                            [](const TestFlagsOrNone::Set &set) { return static_cast<int>(set.size()); });
    };

    TestFlagsOrNone none {keywords::None {}};
    CHECK(none.IsKeyword());
    CHECK_FALSE(none.Contains(Flag::A));
    CHECK(sizeOrMinusOne(none) == -1);
    CHECK(TestFlagsOrNone::FromRaw(0) == none);

    TestFlagsOrNone flags {Flag::A, Flag::C};
    CHECK_FALSE(flags.IsKeyword());
    CHECK(flags.Contains(Flag::A));
    CHECK_FALSE(flags.Contains(Flag::B));
    CHECK(flags.ContainsAny({Flag::B, Flag::C}));
    CHECK_FALSE(flags.ContainsAny({Flag::B}));
    CHECK(sizeOrMinusOne(flags) == 2);
    CHECK(TestFlagsOrNone::FromRaw(flags.ToRaw()) == flags);
    CHECK_FALSE(flags == none);
  }
}
