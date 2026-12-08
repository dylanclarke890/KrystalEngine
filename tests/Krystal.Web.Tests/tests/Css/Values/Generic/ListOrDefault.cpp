#include "Krystal.Web/Css/Values/Generic/ListOrDefault.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedFixedList.hpp"
#include <algorithm>

namespace krys::web::css::tests
{
  namespace
  {
    struct SevenDefaulter
    {
      const int &operator()() const noexcept
      {
        static const int value = 7;
        return value;
      }

      bool operator==(const SevenDefaulter &) const noexcept = default;
    };
  }

  TEST_CASE("ListOrDefault", "[CSS][Generic]")
  {
    using Type = ListOrDefault<CommaSeparatedFixedList<int>, SevenDefaulter>;
    STATIC_CHECK(TreatAsRangeLike<Type>);
    STATIC_CHECK(SerialisationSeparator<Type> == ValueSeparator::Comma);

    Type defaulted {Type::DefaultValue};
    CHECK(defaulted.IsDefault());
    CHECK(defaulted.size() == 1);
    CHECK(defaulted[0] == 7);
    CHECK(std::ranges::equal(defaulted, List<int> {7}));

    Type list {CommaSeparatedFixedList<int> {1, 2}};
    CHECK_FALSE(list.IsDefault());
    CHECK(list.size() == 2);
    CHECK(list[1] == 2);
    CHECK(std::ranges::equal(list, List<int> {1, 2}));
    CHECK_FALSE(list == defaulted);
  }
}
