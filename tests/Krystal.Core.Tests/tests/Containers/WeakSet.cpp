#include "Krystal.Core/Containers/WeakSet.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"

namespace krys::tests
{
  namespace
  {
    struct WeaklyHeld final : RefCounted<WeaklyHeld>, CanMakeWeakPtr<WeaklyHeld>
    {
      int Number;

      explicit WeaklyHeld(int number) noexcept : Number(number)
      {
      }
    };

    KRYS_NODISCARD List<int> NumbersIn(const WeakSet<WeaklyHeld> &set) noexcept
    {
      auto numbers = List<int> {};
      for (const auto &item : set.Items())
      {
        numbers.push_back(item->Number);
      }
      return numbers;
    }
  }

  TEST_CASE("WeakSet: few and many items stay in order as some are removed and others go", "[Containers]")
  {
    for (const auto count : {3, 15, 16, 17, 40, 500})
    {
      CAPTURE(count);
      auto set = WeakSet<WeaklyHeld> {};
      auto items = List<RefPtr<WeaklyHeld>> {};
      auto expected = List<int> {};
      CHECK(set.IsEmpty());
      for (auto number = 0; number < count; ++number)
      {
        items.push_back(AdoptRefPtr(new WeaklyHeld(number)));
        set.Add(*items.back());
        set.Add(*items.front());
      }
      for (auto number = 0; number < count; ++number)
      {
        if (number % 3 == 0)
        {
          set.Remove(*items[number]);
          set.Remove(*items[number]);
          CHECK_FALSE(set.Contains(*items[number]));
        }
        else if (number % 3 == 1)
        {
          items[number] = nullptr;
        }
        else
        {
          CHECK(set.Contains(*items[number]));
          expected.push_back(number);
        }
      }
      CHECK(NumbersIn(set) == expected);

      // What's added after that may have the addresses of those that have gone.
      for (auto number = count; number < 3 * count; ++number)
      {
        items.push_back(AdoptRefPtr(new WeaklyHeld(number)));
        CHECK_FALSE(set.Contains(*items.back()));
        set.Add(*items.back());
        CHECK(set.Contains(*items.back()));
        expected.push_back(number);
      }
      set.Add(*items[0]);
      expected.push_back(0);
      CHECK(NumbersIn(set) == expected);

      CHECK(set.Take().size() == expected.size());
      CHECK(set.IsEmpty());
      set.Add(*items[0]);
      CHECK(NumbersIn(set) == List<int> {0});
    }
  }
}
