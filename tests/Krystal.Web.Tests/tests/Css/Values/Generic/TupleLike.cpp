#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Values/Generic/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Generic/RangeLike.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"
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

  struct ConformingRange : SpaceSeparatedList<int>
  {
    using SpaceSeparatedList<int>::SpaceSeparatedList;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::tests::ConformingWrapper, 1)
KRYS_DEFINE_COALESCING_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::tests::ConformingPair, 2)
KRYS_DEFINE_SPACE_SEPARATED_RANGE_LIKE_CONFORMANCE(krys::web::css::tests::ConformingRange)

namespace krys::web::css::tests
{
  TEST_CASE("TupleLike and RangeLike: macros", "[CSS][Generic]")
  {
    STATIC_CHECK(TreatAsTupleLike<ConformingWrapper>);
    STATIC_CHECK(std::tuple_size_v<ConformingWrapper> == 1);
    STATIC_CHECK(SerialisationSeparator<ConformingWrapper> == null);
    CHECK(get<0>(ConformingWrapper {4}) == 4);

    STATIC_CHECK(TreatAsTupleLike<ConformingPair>);
    STATIC_CHECK(std::tuple_size_v<ConformingPair> == 2);
    STATIC_CHECK(SerialisationSeparator<ConformingPair> == ValueSeparator::Space);
    STATIC_CHECK(SerialisationCoalescing<ConformingPair>);

    STATIC_CHECK(TreatAsRangeLike<ConformingRange>);
    STATIC_CHECK(SerialisationSeparator<ConformingRange> == ValueSeparator::Space);
  }

  TEST_CASE("TupleLike and RangeLike: types that are neither", "[CSS][Generic]")
  {
    STATIC_CHECK(TreatAsOptionalLike<Maybe<int>>);
    STATIC_CHECK_FALSE(TreatAsTupleLike<int>);
    STATIC_CHECK_FALSE(TreatAsRangeLike<int>);
    STATIC_CHECK(SerialisationSeparator<int> == null);
    STATIC_CHECK(SerialisationSeparatorString<int>.empty());
    STATIC_CHECK_FALSE(SerialisationCoalescing<int>);
  }
}
