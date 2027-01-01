#include "Krystal.Core/Containers/SmallList.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Move.hpp"

namespace krys::tests
{
  namespace
  {
    /// @brief Counts how often it's copied.
    struct Copied
    {
      int *Count;

      explicit Copied(int &count) noexcept : Count(&count)
      {
      }

      Copied(const Copied &other) noexcept : Count(other.Count)
      {
        ++*Count;
      }

      Copied(Copied &&) noexcept = default;

      Copied &operator=(const Copied &) noexcept = default;

      Copied &operator=(Copied &&) noexcept = default;

      ~Copied() noexcept = default;
    };
  }

  TEST_CASE("SmallList: lists of them move their elements as they grow", "[Containers]")
  {
    static_assert(NoThrowMoveConstructible<SmallList<int, 2>>);
    static_assert(NoThrowMoveConstructible<SmallList<UniquePtr<int>, 2>>);
    auto copies = 0;
    List<SmallList<Copied, 2>> lists;
    for (auto count = 1; count < 20; ++count)
    {
      auto &list = lists.emplace_back();
      for (auto index = 0; index < count % 5; ++index)
      {
        list.emplace_back(copies);
      }
    }
    CHECK(copies == 0);
    for (auto count = 1; count < 20; ++count)
    {
      CHECK(lists[static_cast<size_t>(count - 1)].size() == static_cast<size_t>(count % 5));
    }
  }

  TEST_CASE("SmallList: erase_if removes what its predicate holds for", "[Containers]")
  {
    SmallList<int, 2> list {1, 2, 3, 4, 5, 6};
    auto calls = 0;
    CHECK(erase_if(list,
                   [&](int value)
                   {
                     ++calls;
                     return value % 2 == 0;
                   })
          == 3u);
    CHECK(calls == 6);
    CHECK(list == SmallList<int, 2> {1, 3, 5});
    CHECK(erase_if(list, [](int value) { return value > 9; }) == 0u);
    CHECK(list.size() == 3u);
  }

  TEST_CASE("SmallList: copies and moves have the elements", "[Containers]")
  {
    for (const auto count : {1, 2, 3, 9})
    {
      SmallList<int, 2> list;
      for (auto index = 0; index < count; ++index)
      {
        list.push_back(index);
      }
      const auto copy = list;
      CHECK(copy == list);
      auto moved = krys::move(list);
      CHECK(moved == copy);
      SmallList<int, 2> assigned {7, 8, 9};
      assigned = copy;
      CHECK(assigned == copy);
      assigned = krys::move(moved);
      CHECK(assigned == copy);
    }
  }
}
