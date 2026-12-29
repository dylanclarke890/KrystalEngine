#include "Krystal.Core/Containers/SmallHashMap.hpp"
#include "catch2/catch_test_macros.hpp"

#include <string>

namespace krys::tests
{
  TEST_CASE("SmallHashMap: elements are found before and after it grows past those inline",
            "[Core][Containers][SmallHashMap]")
  {
    SmallHashMap<int, std::string, 4> map;
    CHECK(map.empty());
    CHECK(map.find(1) == map.end());
    for (auto key = 0; key < 20; ++key)
    {
      const auto [added, isNew] = map.try_emplace(key * 3, std::to_string(key));
      CHECK(isNew);
      CHECK(added->first == key * 3);
      CHECK(map.size() == static_cast<size_t>(key) + 1);
      for (auto earlier = 0; earlier <= key; ++earlier)
      {
        const auto found = map.find(earlier * 3);
        REQUIRE(found != map.end());
        CHECK(found->second == std::to_string(earlier));
      }
      CHECK_FALSE(map.contains(key * 3 + 1));
      CHECK(map.find(key * 3 + 1) == map.end());
    }
    // In the order they were added.
    auto next = 0;
    for (const auto &[key, value] : map)
    {
      CHECK(key == next++ * 3);
    }
  }

  TEST_CASE("SmallHashMap: a key keeps its value unless it's assigned another",
            "[Core][Containers][SmallHashMap]")
  {
    for (const auto count : {3, 9})
    {
      SmallHashMap<int, int, 4> map;
      map.reserve(static_cast<size_t>(count));
      for (auto key = 0; key < count; ++key)
      {
        map[key] = key;
      }
      const auto [kept, isNew] = map.try_emplace(2, 50);
      CHECK_FALSE(isNew);
      CHECK(kept->second == 2);
      CHECK_FALSE(map.insert_or_assign(2, 60).second);
      CHECK(map[2] == 60);
      CHECK(map.insert_or_assign(count, 70).second);
      CHECK(map.find(count)->second == 70);
      CHECK(map.size() == static_cast<size_t>(count) + 1);
      auto copy = map;
      map.clear();
      CHECK(map.empty());
      CHECK_FALSE(map.contains(2));
      CHECK(copy[2] == 60);
      map[7] = 1;
      CHECK(map.size() == 1);
      CHECK(map.contains(7));
    }
  }
}
