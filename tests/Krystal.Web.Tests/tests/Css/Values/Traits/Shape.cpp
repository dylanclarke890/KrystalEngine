#include "Krystal.Web/Css/Values/Traits/Shape.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/RangeLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::tests
{
  struct ShapeTestWrapper
  {
    int Value;
  };

  struct ShapeTestPair
  {
    int First;
    int Second;
  };

  class ShapeTestAccessors
  {
    int _first;
    int _second;

  public:
    constexpr ShapeTestAccessors(int first, int second) noexcept : _first(first), _second(second)
    {
    }

    KRYS_NODISCARD constexpr const int &First() const noexcept
    {
      return _first;
    }

    KRYS_NODISCARD constexpr const int &Second() const noexcept
    {
      return _second;
    }
  };

  struct ShapeTestRange : SpaceSeparated<SmallList<int, 0>>
  {
    using SpaceSeparated<SmallList<int, 0>>::SpaceSeparated;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<tests::ShapeTestWrapper> : TupleShape<&tests::ShapeTestWrapper::Value>
  {
  };

  template <>
  struct Shape<tests::ShapeTestPair> : TupleShape<&tests::ShapeTestPair::First, &tests::ShapeTestPair::Second>
  {
  };

  template <>
  struct Shape<tests::ShapeTestAccessors>
      : TupleShape<&tests::ShapeTestAccessors::First, &tests::ShapeTestAccessors::Second>
  {
  };

  template <>
  struct Shape<tests::ShapeTestRange> : RangeShape
  {
  };
}

namespace krys::web::css::tests
{
  TEST_CASE("Shape: a TupleShape of data members", "[CSS][Generic]")
  {
    STATIC_CHECK(TupleLike<ShapeTestWrapper>);
    STATIC_CHECK(PartCount<ShapeTestWrapper> == 1uz);
    CHECK(GetPart<0>(ShapeTestWrapper {4}) == 4);

    STATIC_CHECK(TupleLike<ShapeTestPair>);
    STATIC_CHECK(PartCount<ShapeTestPair> == 2uz);
    CHECK(GetPart<1>(ShapeTestPair {4, 5}) == 5);
  }

  TEST_CASE("Shape: a TupleShape of accessors", "[CSS][Generic]")
  {
    constexpr ShapeTestAccessors value {4, 5};
    STATIC_CHECK(TupleLike<ShapeTestAccessors>);
    STATIC_CHECK(PartCount<ShapeTestAccessors> == 2uz);
    STATIC_CHECK(GetPart<0>(value) == 4);
    STATIC_CHECK(GetPart<1>(value) == 5);
  }

  TEST_CASE("Shape: standard tuples and wrapped tuples", "[CSS][Generic]")
  {
    STATIC_CHECK(TupleLike<Tuple<int, char>>);
    STATIC_CHECK(PartCount<Tuple<int, char>> == 2uz);
    CHECK(GetPart<1>(Tuple<int, char> {4, 'a'}) == 'a');

    using Separated = SpaceSeparated<Tuple<int, int>>;
    STATIC_CHECK(TupleLike<Separated>);
    STATIC_CHECK(PartCount<Separated> == 2uz);
    CHECK(GetPart<1>(Separated {Tuple<int, int> {4, 5}}) == 5);
  }

  TEST_CASE("Shape: variants and ranges", "[CSS][Generic]")
  {
    STATIC_CHECK(VariantLike<Variant<int, float>>);
    STATIC_CHECK_FALSE(TupleLike<Variant<int, float>>);
    STATIC_CHECK(RangeLike<ShapeTestRange>);
  }

  TEST_CASE("Shape: types that are none of them", "[CSS][Generic]")
  {
    STATIC_CHECK(OptionalLike<Maybe<int>>);
    STATIC_CHECK_FALSE(TupleLike<int>);
    STATIC_CHECK_FALSE(VariantLike<int>);
    STATIC_CHECK_FALSE(RangeLike<int>);
  }
}
