#include "Krystal.Web/Css/Values/Generic/SpaceSeparatedEnumSet.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include <ranges>

namespace krys::web::css::tests
{
  enum class EnumSetTestFlag : uint8
  {
    A,
    B,
    C,
    D,
  };

  consteval EnumSetTestFlag MaxEnumValue(EnumSetTestFlag) noexcept
  {
    return EnumSetTestFlag::D;
  }

  TEST_CASE("SpaceSeparatedEnumSet", "[CSS][Generic]")
  {
    using Flag = EnumSetTestFlag;
    using Set = SpaceSeparatedEnumSet<Flag>;
    STATIC_CHECK(TreatAsRangeLike<Set>);
    STATIC_CHECK(SerialisationSeparator<Set> == ValueSeparator::Space);

    Set set {Flag::D, Flag::A};
    CHECK(set.size() == 2);
    CHECK_FALSE(set.empty());
    CHECK(set.contains(Flag::D));
    CHECK(set.ContainsAny({Flag::A}));
    CHECK(set.ContainsAll({Flag::A, Flag::D}));
    CHECK(set.ContainsOnly({Flag::A, Flag::B, Flag::D}));
    List<Flag> flags;
    for (Flag flag : set)
    {
      flags.push_back(flag);
    }
    CHECK(flags == List<Flag> {Flag::A, Flag::D});
    CHECK(Set::FromRaw(set.ToRaw()) == set);

    Set other {Flag::D, Flag::B};
    CHECK((set & other) == Set {Flag::D});
    CHECK((set - other) == Set {Flag::A});
    CHECK((set ^ other) == Set {Flag::A, Flag::B});
    CHECK(Set(std::from_range, List<Flag> {Flag::B, Flag::C}) == Set {Flag::B, Flag::C});
  }
}
