#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Generic/RangeLike.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"

// The macros are used at global scope.
namespace krys::web::css::tests
{
  struct ConformingWrapper
  {
    int Value;

    bool operator==(const ConformingWrapper &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ConformingWrapper, Value);

  struct ConformingPair
  {
    int First;
    int Second;

    bool operator==(const ConformingPair &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const int &get(const ConformingPair &pair) noexcept
  {
    if constexpr (I == 0)
    {
      return pair.First;
    }
    else
    {
      return pair.Second;
    }
  }

  struct ConformingRange : SpaceSeparated<SmallList<int, 0>>
  {
    using SpaceSeparated<SmallList<int, 0>>::SpaceSeparated;
  };
}

namespace krys::web::css
{
  template <>
  struct traits::Serialise<tests::ConformingPair> : SerialiseCoalescing<ValueSeparator::Space>
  {
  };

  template <>
  struct traits::Serialise<tests::ConformingRange> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::tests::ConformingWrapper, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::tests::ConformingPair, 2)
KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(krys::web::css::tests::ConformingRange)

namespace krys::web::css::tests
{
  TEST_CASE("TupleLike and RangeLike: macros", "[CSS][Generic]")
  {
    STATIC_CHECK(TreatAsTupleLike<ConformingWrapper>);
    STATIC_CHECK(std::tuple_size_v<ConformingWrapper> == 1);
    CHECK(get<0>(ConformingWrapper {4}) == 4);

    STATIC_CHECK(TreatAsTupleLike<ConformingPair>);
    STATIC_CHECK(std::tuple_size_v<ConformingPair> == 2);
    CHECK(get<1>(ConformingPair {4, 5}) == 5);

    STATIC_CHECK(TreatAsRangeLike<ConformingRange>);
  }

  TEST_CASE("TupleLike and RangeLike: types that are neither", "[CSS][Generic]")
  {
    STATIC_CHECK(TreatAsOptionalLike<Maybe<int>>);
    STATIC_CHECK_FALSE(TreatAsTupleLike<int>);
    STATIC_CHECK_FALSE(TreatAsRangeLike<int>);
  }
}
