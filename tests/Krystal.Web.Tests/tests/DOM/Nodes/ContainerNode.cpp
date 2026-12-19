#include "Krystal.Web/DOM/Nodes/ContainerNode.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/DOM/TestElement.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"

namespace krys::web::dom::tests
{
  namespace
  {
    /// @brief Whether @p parent's children are @p children, in order, with matching parents and siblings.
    bool ChildrenAre(const Node &parent, std::initializer_list<const Node *> children)
    {
      const Node *previous = nullptr;
      const Node *child = parent.FirstChild();
      for (auto *expected : children)
      {
        if (child != expected || child->ParentNode() != &parent || child->PreviousSibling() != previous)
        {
          return false;
        }
        previous = child;
        child = child->NextSibling();
      }
      return child == nullptr && parent.LastChild() == previous;
    }
  }

  TEST_CASE("ContainerNode: a child appended again moves to the end, and one inserted before, or replaced "
            "with, itself stays",
            "[ContainerNode]")
  {
    Ref<Document> doc = CreateRef<Document>();
    auto parent = CreateRef<TestElement>(*doc);
    auto childA = CreateRef<TestElement>(*doc);
    auto childB = CreateRef<TestElement>(*doc);
    auto childC = CreateRef<TestElement>(*doc);

    REQUIRE_FALSE(parent->AppendChild(*childA).HasException());
    CHECK(ChildrenAre(*parent, {childA.get()}));
    REQUIRE_FALSE(parent->AppendChild(*childB).HasException());
    CHECK(ChildrenAre(*parent, {childA.get(), childB.get()}));

    REQUIRE_FALSE(parent->InsertBefore(*childA, childA.get()).HasException());
    CHECK(ChildrenAre(*parent, {childA.get(), childB.get()}));
    REQUIRE_FALSE(parent->ReplaceChild(*childA, *childA).HasException());
    CHECK(ChildrenAre(*parent, {childA.get(), childB.get()}));

    REQUIRE_FALSE(parent->InsertBefore(*childC, childA.get()).HasException());
    CHECK(ChildrenAre(*parent, {childC.get(), childA.get(), childB.get()}));

    REQUIRE_FALSE(parent->AppendChild(*childA).HasException());
    CHECK(ChildrenAre(*parent, {childC.get(), childB.get(), childA.get()}));

    REQUIRE_FALSE(parent->RemoveChild(*childB).HasException());
    CHECK(ChildrenAre(*parent, {childC.get(), childA.get()}));
  }
}
