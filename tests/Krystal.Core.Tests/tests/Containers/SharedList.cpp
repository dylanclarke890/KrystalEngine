#include "Krystal.Core/Containers/SharedList.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Move.hpp"

#include <string>
#include <utility>

namespace krys::tests
{
  namespace
  {
    /// @brief Something with a list of its own kind, as trees have.
    struct Branch
    {
      std::string Name;
      SharedList<Branch> Children {};
    };

    /// @brief Counts how many there are, and how often one's copied.
    struct Tracked
    {
      static inline int Alive = 0;
      static inline int Copies = 0;
      int Value;

      explicit Tracked(int value) noexcept : Value(value)
      {
        ++Alive;
      }

      Tracked(const Tracked &other) noexcept : Value(other.Value)
      {
        ++Alive;
        ++Copies;
      }

      Tracked(Tracked &&other) noexcept : Value(other.Value)
      {
        ++Alive;
      }

      Tracked &operator=(const Tracked &) noexcept = default;

      Tracked &operator=(Tracked &&) noexcept = default;

      ~Tracked() noexcept
      {
        --Alive;
      }
    };
  }

  TEST_CASE("SharedList: copies share their elements until one's changed", "[Containers]")
  {
    static_assert(NoThrowMoveConstructible<SharedList<int>>);
    static_assert(sizeof(SharedList<int>) == sizeof(void *));
    Tracked::Copies = 0;
    {
      SharedList<Tracked> list;
      CHECK(list.empty());
      CHECK(list.begin() == list.end());
      for (auto index = 0; index < 20; ++index)
      {
        list.emplace_back(index);
      }
      CHECK(Tracked::Copies == 0);
      CHECK_FALSE(list.IsShared());

      auto copy = list;
      CHECK(copy.IsShared());
      CHECK(list.IsShared());
      CHECK(std::as_const(copy).data() == std::as_const(list).data());
      auto sum = 0;
      for (const auto &element : copy.Items())
      {
        sum += element.Value;
      }
      CHECK(sum == 190);
      CHECK(Tracked::Copies == 0);

      copy[3].Value = 100;
      CHECK(Tracked::Copies == 20);
      CHECK_FALSE(copy.IsShared());
      CHECK_FALSE(list.IsShared());
      CHECK(std::as_const(list)[3].Value == 3);
      CHECK(std::as_const(copy)[3].Value == 100);
      // Not again, now that it has its own.
      copy[4].Value = 101;
      CHECK(Tracked::Copies == 20);
      CHECK(Tracked::Alive == 40);

      auto cleared = list;
      cleared.clear();
      CHECK(cleared.empty());
      CHECK(list.size() == 20);
      auto added = list;
      added.emplace_back(20);
      CHECK(added.size() == 21);
      CHECK(list.size() == 20);
    }
    CHECK(Tracked::Alive == 0);
  }

  TEST_CASE("SharedList: elements of it can be added to it", "[Containers]")
  {
    SharedList<std::string> list;
    list.push_back("the first, which is too long to be in the string itself");
    for (auto index = 0; index < 40; ++index)
    {
      list.push_back(std::as_const(list).front());
      CHECK(std::as_const(list).back() == std::as_const(list).front());
    }
    const auto copy = list;
    list.insert(std::as_const(list).begin() + 1, "second");
    CHECK(list.size() == 42);
    CHECK(list[1] == "second");
    CHECK(list[0] == list[2]);
    CHECK(copy.size() == 41);
    CHECK(copy[1] == copy[0]);
    CHECK_FALSE(copy == list);
    list = copy;
    CHECK(copy == list);
    list = krys::move(list);
    CHECK(list.size() == 41);
  }

  TEST_CASE("SharedList: only what's on the way to a change in a tree is copied", "[Containers]")
  {
    auto root = Branch {"root"};
    for (const auto *name : {"a", "b"})
    {
      auto &child = root.Children.emplace_back(Branch {name});
      child.Children.push_back({std::string(name) + "1"});
      child.Children.push_back({std::string(name) + "2"});
    }
    auto copy = root;
    copy.Children[0].Children[1].Name = "changed";
    const auto &was = std::as_const(root).Children;
    const auto &is = std::as_const(copy).Children;
    CHECK(was[0].Children[1].Name == "a2");
    CHECK(is[0].Children[1].Name == "changed");
    CHECK(was[0].Children.data() != is[0].Children.data());
    CHECK(was[1].Children.data() == is[1].Children.data());
  }
}
