#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/DOM/TestElement.hpp"
#include "Krystal.Web/DOM/Events/EventTargetAlgorithms.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/CDATASection.hpp"
#include "Krystal.Web/DOM/Nodes/Comment.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/DocumentType.hpp"
#include "Krystal.Web/DOM/Nodes/DOMImplementation.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Nodes/XMLDocument.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTemplateElement.hpp"

namespace krys::web::dom::tests
{
#pragma region Node Trees

  TEST_CASE("Length and empty: 0 for doctypes and attributes, the data's length for character data, else the "
            "children; empty when 0",
            "[DOM][TreeQueries][dom:concept-node-length][dom:concept-node-empty]")
  {
    auto doc = CreateRef<Document>();
    auto doctype = doc->Implementation().CreateDocumentType(u8"html", u8"", u8"").ReleaseValue();
    auto attr = doc->CreateAttribute(u8"a").ReleaseValue();
    attr->Value(u8"value");
    CHECK(TreeQueries::Length(*doctype) == 0);
    CHECK(TreeQueries::Length(*attr) == 0);
    CHECK(TreeQueries::Length(*doc) == 0);
    REQUIRE_FALSE(doc->AppendChild(*doctype).HasException());
    CHECK(TreeQueries::Length(*doc) == 1);

    // Character data counts UTF-8 code units.
    CHECK(TreeQueries::Length(*CreateRef<krys::web::Text>(*doc, u8"")) == 0);
    CHECK(TreeQueries::Length(*CreateRef<krys::web::Text>(*doc, u8"\u00e9")) == 2);

    auto parent = CreateRef<TestElement>(*doc);
    auto child = CreateRef<TestElement>(*doc);
    auto textNode = CreateRef<krys::web::Text>(*doc, u8"Hello, world!");
    CHECK(TreeQueries::Length(*parent) == 0);
    CHECK(TreeQueries::IsEmpty(*parent));
    CHECK(TreeQueries::Length(*textNode) == 13);
    CHECK_FALSE(TreeQueries::IsEmpty(*textNode));

    REQUIRE_FALSE(parent->AppendChild(*child).HasException());
    CHECK(TreeQueries::Length(*parent) == 1);
    CHECK_FALSE(TreeQueries::IsEmpty(*parent));
    CHECK(TreeQueries::Length(*child) == 0);
    CHECK(TreeQueries::IsEmpty(*child));

    REQUIRE_FALSE(child->AppendChild(*textNode).HasException());
    CHECK(TreeQueries::Length(*parent) == 1);
    CHECK(TreeQueries::Length(*child) == 1);
    CHECK_FALSE(TreeQueries::IsEmpty(*child));
    CHECK(TreeQueries::Length(*textNode) == 13);
  }

#pragma endregion

#pragma region Document Trees

  TEST_CASE("In a document tree, and the document element: a node whose root is a document, and the element "
            "whose parent is the document, if any",
            "[DOM][TreeQueries][dom:document-trees][dom:in-a-document-tree][dom:in-a-document]"
            "[dom:concept-document-tree][dom:document-element]")
  {
    SECTION("Elements in and out of a document, between comments")
    {
      auto doc = CreateRef<Document>();
      auto parent = CreateRef<TestElement>(*doc);
      auto child = CreateRef<TestElement>(*doc);
      CHECK(TreeQueries::DocumentElement(*doc) == nullptr);

      REQUIRE_FALSE(parent->AppendChild(*child).HasException());
      CHECK_FALSE(TreeQueries::IsInDocumentTree(*parent));
      CHECK_FALSE(TreeQueries::IsInDocumentTree(*child));
      CHECK(TreeQueries::DocumentElement(*doc) == nullptr);

      REQUIRE_FALSE(doc->AppendChild(*doc->CreateComment(u8"c")).HasException());
      REQUIRE_FALSE(doc->AppendChild(*parent).HasException());
      REQUIRE_FALSE(doc->AppendChild(*doc->CreateComment(u8"d")).HasException());
      CHECK(TreeQueries::IsInDocumentTree(*parent));
      CHECK(TreeQueries::IsInDocumentTree(*child));
      CHECK(TreeQueries::DocumentElement(*doc) == parent.get());
      CHECK(doc->DocumentElement() == parent);
    }

    SECTION("A document, and a connected node in a shadow tree")
    {
      auto doc = CreateRef<HTMLDocument>();
      CHECK(TreeQueries::IsInDocumentTree(*doc));

      auto host = doc->CreateElement(u8"div").ReleaseValue();
      REQUIRE_FALSE(doc->AppendChild(*host).HasException());
      auto shadow = host->AttachShadow({.Mode = ShadowRootMode::Open}).ReleaseValue();
      auto inShadow = doc->CreateElement(u8"span").ReleaseValue();
      REQUIRE_FALSE(shadow->AppendChild(*inShadow).HasException());

      CHECK(TreeQueries::IsInDocumentTree(*host));
      CHECK(inShadow->IsConnected());
      CHECK_FALSE(TreeQueries::IsInDocumentTree(*shadow));
      CHECK_FALSE(TreeQueries::IsInDocumentTree(*inShadow));
    }
  }

#pragma endregion

#pragma region Shadow Trees

  TEST_CASE("Shadow tree: a node whose root is a shadow root",
            "[DOM][TreeQueries][dom:shadow-trees][dom:concept-shadow-tree][dom:concept-light-tree]")
  {
    SECTION("The shadow root itself and its descendants, until removed")
    {
      auto doc = CreateRef<HTMLDocument>();
      auto host = doc->CreateElement(u8"div").ReleaseValue();
      auto shadow = host->AttachShadow({.Mode = ShadowRootMode::Open}).ReleaseValue();
      auto child = doc->CreateElement(u8"span").ReleaseValue();
      auto grandchild = doc->CreateElement(u8"b").ReleaseValue();
      REQUIRE_FALSE(child->AppendChild(*grandchild).HasException());
      REQUIRE_FALSE(shadow->AppendChild(*child).HasException());

      CHECK(TreeQueries::IsInShadowTree(*shadow));
      CHECK(TreeQueries::IsInShadowTree(*child));
      CHECK(TreeQueries::IsInShadowTree(*grandchild));
      // The host is in its light tree.
      CHECK_FALSE(TreeQueries::IsInShadowTree(*host));

      REQUIRE_FALSE(child->Remove().HasException());
      CHECK_FALSE(TreeQueries::IsInShadowTree(*child));
      CHECK_FALSE(TreeQueries::IsInShadowTree(*grandchild));
    }

    SECTION("A light tree can be a shadow tree itself")
    {
      auto doc = CreateRef<HTMLDocument>();
      auto outerHost = doc->CreateElement(u8"div").ReleaseValue();
      auto outer = outerHost->AttachShadow({.Mode = ShadowRootMode::Open}).ReleaseValue();
      auto innerHost = doc->CreateElement(u8"div").ReleaseValue();
      REQUIRE_FALSE(outer->AppendChild(*innerHost).HasException());
      auto inner = innerHost->AttachShadow({.Mode = ShadowRootMode::Open}).ReleaseValue();
      auto child = doc->CreateElement(u8"span").ReleaseValue();
      REQUIRE_FALSE(inner->AppendChild(*child).HasException());

      CHECK(TreeQueries::IsInShadowTree(*innerHost));
      CHECK(TreeQueries::IsInShadowTree(*child));
      CHECK(&TreeQueries::Root(*child) == inner.get());
    }

    SECTION("Without a host, but not in a document")
    {
      auto doc = CreateRef<Document>();
      auto docChild = CreateRef<TestElement>(*doc);
      REQUIRE_FALSE(doc->AppendChild(*docChild).HasException());
      CHECK_FALSE(TreeQueries::IsInShadowTree(*docChild));

      auto shadowRoot = CreateRef<ShadowRoot>(*doc, nullptr);
      auto shadowChild = CreateRef<TestElement>(*doc);
      CHECK_FALSE(TreeQueries::IsInShadowTree(*shadowChild));
      REQUIRE_FALSE(shadowRoot->AppendChild(*shadowChild).HasException());
      CHECK(TreeQueries::IsInShadowTree(*shadowChild));
    }
  }

#pragma endregion

#pragma region Trees

  namespace
  {
    /// @brief parent > (a > a1, b > b1, c > c1), built with Build() so that it can be checked unbuilt first.
    struct TreeQueriesTestData
    {
      Ref<Document> Doc;
      Ref<TestElement> Parent;
      Ref<TestElement> A;
      Ref<TestElement> B;
      Ref<TestElement> C;
      Ref<TestElement> A1;
      Ref<TestElement> B1;
      Ref<TestElement> C1;

      TreeQueriesTestData()
          : Doc(CreateRef<Document>()), Parent(CreateRef<TestElement>(*Doc)), A(CreateRef<TestElement>(*Doc)),
            B(CreateRef<TestElement>(*Doc)), C(CreateRef<TestElement>(*Doc)),
            A1(CreateRef<TestElement>(*Doc)), B1(CreateRef<TestElement>(*Doc)),
            C1(CreateRef<TestElement>(*Doc))
      {
      }

      void Build()
      {
        for (auto *child : {A.get(), B.get(), C.get()})
        {
          REQUIRE_FALSE(Parent->AppendChild(*child).HasException());
        }
        REQUIRE_FALSE(A->AppendChild(*A1).HasException());
        REQUIRE_FALSE(B->AppendChild(*B1).HasException());
        REQUIRE_FALSE(C->AppendChild(*C1).HasException());
      }
    };
  }

  TEST_CASE("Parent, child and root: a node's parent, its children, and the root it shares with its parent",
            "[TreeQueries][dom:concept-tree-parent][dom:concept-tree-child][dom:concept-tree-root]")
  {
    TreeQueriesTestData data;
    CHECK_FALSE(TreeQueries::IsParent(*data.Parent, *data.A));
    CHECK_FALSE(TreeQueries::IsChild(*data.A, *data.Parent));
    CHECK(&TreeQueries::Root(*data.Doc) == data.Doc.get());
    CHECK(&TreeQueries::Root(*data.Parent) == data.Parent.get());
    CHECK(&TreeQueries::Root(*data.A) == data.A.get());

    data.Build();
    CHECK(TreeQueries::IsParent(*data.Parent, *data.A));
    CHECK_FALSE(TreeQueries::IsParent(*data.A, *data.Parent));
    CHECK_FALSE(TreeQueries::IsParent(*data.Parent, *data.A1));
    CHECK(TreeQueries::IsChild(*data.A, *data.Parent));
    CHECK_FALSE(TreeQueries::IsChild(*data.Parent, *data.A));
    CHECK(&TreeQueries::Root(*data.Parent) == data.Parent.get());
    CHECK(&TreeQueries::Root(*data.A1) == data.Parent.get());

    REQUIRE_FALSE(data.Doc->AppendChild(*data.Parent).HasException());
    CHECK(&TreeQueries::Root(*data.Doc) == data.Doc.get());
    CHECK(&TreeQueries::Root(*data.Parent) == data.Doc.get());
    CHECK(&TreeQueries::Root(*data.A1) == data.Doc.get());
  }

  TEST_CASE("Descendants and ancestors: inclusive ones include the node itself",
            "[TreeQueries][dom:concept-tree-descendant][dom:concept-tree-inclusive-descendant]"
            "[dom:concept-tree-ancestor][dom:concept-tree-inclusive-ancestor]")
  {
    TreeQueriesTestData data;
    CHECK_FALSE(TreeQueries::IsDescendant(*data.A, *data.Parent));
    CHECK_FALSE(TreeQueries::IsInclusiveDescendant(*data.A, *data.Parent));
    CHECK_FALSE(TreeQueries::IsAncestor(*data.Parent, *data.A));
    CHECK_FALSE(TreeQueries::IsInclusiveAncestor(*data.Parent, *data.A));

    data.Build();
    // (descendant, ancestor) pairs, and the reverse.
    for (auto [descendant, ancestor] : {std::pair {data.A.get(), data.Parent.get()},
                                        {data.A1.get(), data.Parent.get()},
                                        {data.A1.get(), data.A.get()}})
    {
      CHECK(TreeQueries::IsDescendant(*descendant, *ancestor));
      CHECK(TreeQueries::IsInclusiveDescendant(*descendant, *ancestor));
      CHECK(TreeQueries::IsAncestor(*ancestor, *descendant));
      CHECK(TreeQueries::IsInclusiveAncestor(*ancestor, *descendant));
      CHECK_FALSE(TreeQueries::IsDescendant(*ancestor, *descendant));
      CHECK_FALSE(TreeQueries::IsInclusiveDescendant(*ancestor, *descendant));
      CHECK_FALSE(TreeQueries::IsAncestor(*descendant, *ancestor));
      CHECK_FALSE(TreeQueries::IsInclusiveAncestor(*descendant, *ancestor));
    }
    CHECK_FALSE(TreeQueries::IsDescendant(*data.B1, *data.A));

    // Itself, in a tree or not.
    for (auto *node : {data.Parent.get(), data.A.get(), data.A1.get(), data.C.get()})
    {
      CHECK_FALSE(TreeQueries::IsDescendant(*node, *node));
      CHECK(TreeQueries::IsInclusiveDescendant(*node, *node));
      CHECK_FALSE(TreeQueries::IsAncestor(*node, *node));
      CHECK(TreeQueries::IsInclusiveAncestor(*node, *node));
    }
    REQUIRE_FALSE(data.C->Remove().HasException());
    CHECK_FALSE(TreeQueries::IsDescendant(*data.C, *data.C));
    CHECK(TreeQueries::IsInclusiveDescendant(*data.C, *data.C));
  }

  TEST_CASE("Siblings: different nodes with the same non-null parent; inclusive ones include the node itself",
            "[TreeQueries][dom:concept-tree-sibling][dom:concept-tree-inclusive-sibling]")
  {
    TreeQueriesTestData data;
    CHECK_FALSE(TreeQueries::IsSibling(*data.A, *data.B));
    CHECK_FALSE(TreeQueries::IsInclusiveSibling(*data.A, *data.B));
    CHECK_FALSE(TreeQueries::IsSibling(*data.A, *data.A));
    CHECK(TreeQueries::IsInclusiveSibling(*data.A, *data.A));

    data.Build();
    for (auto *x : {data.A.get(), data.B.get(), data.C.get()})
    {
      for (auto *y : {data.A.get(), data.B.get(), data.C.get()})
      {
        CHECK(TreeQueries::IsSibling(*x, *y) == (x != y));
        CHECK(TreeQueries::IsInclusiveSibling(*x, *y));
      }
    }
    CHECK_FALSE(TreeQueries::IsSibling(*data.A1, *data.B1));
    CHECK_FALSE(TreeQueries::IsInclusiveSibling(*data.A, *data.A1));
  }

  TEST_CASE(
    "Preceding, following and index: tree order in the same tree, and the number of preceding siblings",
    "[TreeQueries][dom:concept-tree-preceding][dom:concept-tree-following][dom:concept-tree-index]")
  {
    TreeQueriesTestData data;
    CHECK_FALSE(TreeQueries::IsPreceding(*data.A, *data.B));
    CHECK_FALSE(TreeQueries::IsFollowing(*data.B, *data.A));
    CHECK_FALSE(TreeQueries::IsPreceding(*data.A, *data.A1));
    CHECK_FALSE(TreeQueries::IsFollowing(*data.A1, *data.A));
    for (auto *node : {static_cast<Node *>(data.Doc.get()), static_cast<Node *>(data.Parent.get()),
                       static_cast<Node *>(data.C.get())})
    {
      CHECK(TreeQueries::Index(*node) == 0);
    }

    data.Build();
    // (earlier, later) pairs in tree order.
    for (auto [earlier, later] : {std::pair<Node *, Node *> {data.A.get(), data.B.get()},
                                  {data.A.get(), data.C.get()},
                                  {data.B.get(), data.C.get()},
                                  {data.A.get(), data.A1.get()},
                                  {data.A.get(), data.B1.get()},
                                  {data.A.get(), data.C1.get()},
                                  {data.B.get(), data.B1.get()},
                                  {data.B.get(), data.C1.get()},
                                  {data.C.get(), data.C1.get()},
                                  {data.A1.get(), data.B.get()},
                                  {data.B1.get(), data.C1.get()},
                                  {data.Parent.get(), data.C1.get()}})
    {
      CHECK(TreeQueries::IsPreceding(*earlier, *later));
      CHECK(TreeQueries::IsFollowing(*later, *earlier));
      CHECK_FALSE(TreeQueries::IsPreceding(*later, *earlier));
      CHECK_FALSE(TreeQueries::IsFollowing(*earlier, *later));
    }
    CHECK_FALSE(TreeQueries::IsPreceding(*data.A, *data.A));
    CHECK_FALSE(TreeQueries::IsFollowing(*data.A, *data.A));
    // Another tree.
    CHECK_FALSE(TreeQueries::IsPreceding(*data.Doc, *data.Parent));
    CHECK_FALSE(TreeQueries::IsFollowing(*data.Parent, *data.Doc));

    CHECK(TreeQueries::Index(*data.Parent) == 0);
    CHECK(TreeQueries::Index(*data.A) == 0);
    CHECK(TreeQueries::Index(*data.B) == 1);
    CHECK(TreeQueries::Index(*data.C) == 2);
    CHECK(TreeQueries::Index(*data.C1) == 0);
    REQUIRE_FALSE(data.A->Remove().HasException());
    CHECK(TreeQueries::Index(*data.A) == 0);
    CHECK(TreeQueries::Index(*data.C) == 1);
  }

  TEST_CASE("Next and Previous: preorder, depth-first traversal", "[TreeQueries][dom:concept-tree-order]")
  {
    // root
    // +-- a
    // |   +-- a1
    // |   +-- a2
    // +-- b
    auto doc = CreateRef<Document>();
    auto before = CreateRef<TestElement>(*doc);
    auto root = CreateRef<TestElement>(*doc);
    auto a = CreateRef<TestElement>(*doc);
    auto a1 = CreateRef<TestElement>(*doc);
    auto a2 = CreateRef<TestElement>(*doc);
    auto b = CreateRef<TestElement>(*doc);
    auto after = CreateRef<TestElement>(*doc);
    REQUIRE_FALSE(doc->AppendChild(*before).HasException());
    REQUIRE_FALSE(before->AppendChild(*root).HasException());
    REQUIRE_FALSE(root->AppendChild(*a).HasException());
    REQUIRE_FALSE(a->AppendChild(*a1).HasException());
    REQUIRE_FALSE(a->AppendChild(*a2).HasException());
    REQUIRE_FALSE(root->AppendChild(*b).HasException());
    REQUIRE_FALSE(before->AppendChild(*after).HasException());

    SECTION("Next visits a node, then its children, then its following siblings")
    {
      CHECK(TreeQueries::Next(*root) == a.get());
      CHECK(TreeQueries::Next(*a) == a1.get());
      CHECK(TreeQueries::Next(*a1) == a2.get());
      CHECK(TreeQueries::Next(*a2) == b.get());
      CHECK(TreeQueries::Next(*b) == after.get());
      CHECK(TreeQueries::Next(*after) == nullptr);
    }

    SECTION("Previous is the reverse of Next")
    {
      CHECK(TreeQueries::Previous(*after) == b.get());
      CHECK(TreeQueries::Previous(*b) == a2.get());
      CHECK(TreeQueries::Previous(*a2) == a1.get());
      CHECK(TreeQueries::Previous(*a1) == a.get());
      CHECK(TreeQueries::Previous(*a) == root.get());
      CHECK(TreeQueries::Previous(*root) == before.get());
      CHECK(TreeQueries::Previous(*doc) == nullptr);
    }

    SECTION("Within a node, Next stops after its last descendant")
    {
      CHECK(TreeQueries::Next(*a2, root.get()) == b.get());
      CHECK(TreeQueries::Next(*b, root.get()) == nullptr);
      CHECK(TreeQueries::Next(*root, root.get()) == a.get());
    }

    SECTION("Within a node, Previous stops at the node")
    {
      CHECK(TreeQueries::Previous(*a, root.get()) == root.get());
      CHECK(TreeQueries::Previous(*root, root.get()) == nullptr);
    }

    SECTION("Within a node with a previous sibling, Previous doesn't leave it")
    {
      REQUIRE_FALSE(before->InsertBefore(*after, root.get()).HasException());
      CHECK(TreeQueries::Previous(*root) == after.get());
      CHECK(TreeQueries::Previous(*root, root.get()) == nullptr);
    }
  }

#pragma endregion

#pragma region Shadow Roots

  TEST_CASE("Shadow-including root: the root, or its host's shadow-including root for a shadow root",
            "[DOM][TreeQueries][dom:concept-shadow-including-root]")
  {
    auto doc = CreateRef<Document>();
    auto parent = CreateRef<TestElement>(*doc);
    auto child = CreateRef<TestElement>(*doc);

    REQUIRE(&TreeQueries::ShadowIncludingRoot(*doc) == doc.get());
    REQUIRE(&TreeQueries::ShadowIncludingRoot(*parent) == parent.get());
    REQUIRE(&TreeQueries::ShadowIncludingRoot(*child) == child.get());

    REQUIRE_FALSE(parent->AppendChild(*child).HasException());

    REQUIRE(&TreeQueries::ShadowIncludingRoot(*doc) == doc.get());
    REQUIRE(&TreeQueries::ShadowIncludingRoot(*parent) == parent.get());
    REQUIRE(&TreeQueries::ShadowIncludingRoot(*child) == parent.get());

    REQUIRE_FALSE(doc->AppendChild(*parent).HasException());

    REQUIRE(&TreeQueries::ShadowIncludingRoot(*doc) == doc.get());
    REQUIRE(&TreeQueries::ShadowIncludingRoot(*parent) == doc.get());
    REQUIRE(&TreeQueries::ShadowIncludingRoot(*child) == doc.get());

    auto shadow = child->AttachShadow({}).ReleaseValue();
    auto inShadow = CreateRef<TestElement>(*doc);
    REQUIRE_FALSE(shadow->AppendChild(*inShadow).HasException());
    REQUIRE(&TreeQueries::ShadowIncludingRoot(*shadow) == doc.get());
    REQUIRE(&TreeQueries::ShadowIncludingRoot(*inShadow) == doc.get());

    REQUIRE_FALSE(parent->RemoveChild(*child).HasException());
    REQUIRE(&TreeQueries::ShadowIncludingRoot(*inShadow) == child.get());
  }

  TEST_CASE("Shadow-including tree order: a host's shadow tree comes just after it, before its children",
            "[DOM][TreeQueries][dom:concept-shadow-including-tree-order]"
            "[dom:shadow-including-preorder-depth-first-traversal]")
  {
    // <div host>[shadow: <b inside>] <span light/></div> <i after/>, with the host in a container.
    auto doc = CreateRef<HTMLDocument>();
    auto container = doc->CreateElement(u8"div").ReleaseValue();
    auto host = doc->CreateElement(u8"div").ReleaseValue();
    auto inside = doc->CreateElement(u8"b").ReleaseValue();
    auto light = doc->CreateElement(u8"span").ReleaseValue();
    auto after = doc->CreateElement(u8"i").ReleaseValue();
    REQUIRE_FALSE(container->AppendChild(*host).HasException());
    REQUIRE_FALSE(container->AppendChild(*after).HasException());
    REQUIRE_FALSE(host->AppendChild(*light).HasException());
    auto shadow = host->AttachShadow({}).ReleaseValue();
    REQUIRE_FALSE(shadow->AppendChild(*inside).HasException());

    // The shadow tree comes just after its host, before the host's children.
    List<Node *> order;
    for (Node *node = container.get(); node; node = TreeQueries::NextShadowIncluding(*node))
    {
      order.push_back(node);
    }
    CHECK(
      order
      == List<Node *> {container.get(), host.get(), shadow.get(), inside.get(), light.get(), after.get()});

    // Staying within the host: its shadow tree and children.
    order.clear();
    for (Node *node = host.get(); node; node = TreeQueries::NextShadowIncluding(*node, host.get()))
    {
      order.push_back(node);
    }
    CHECK(order == List<Node *> {host.get(), shadow.get(), inside.get(), light.get()});

    // Staying within the shadow root.
    CHECK(TreeQueries::NextShadowIncluding(*inside, shadow.get()) == nullptr);
  }

  TEST_CASE("Shadow-including descendants and ancestors, and retargeting",
            "[DOM][TreeQueries][dom:concept-shadow-including-descendant]"
            "[dom:concept-shadow-including-inclusive-descendant][dom:concept-shadow-including-ancestor]"
            "[dom:concept-shadow-including-inclusive-ancestor][dom:retarget]")
  {
    auto doc = CreateRef<HTMLDocument>();
    auto host = doc->CreateElement(u8"div").ReleaseValue();
    auto inner = doc->CreateElement(u8"span").ReleaseValue();
    auto deep = doc->CreateElement(u8"b").ReleaseValue();
    REQUIRE_FALSE(doc->AppendChild(*host).HasException());
    auto shadow = host->AttachShadow({}).ReleaseValue();
    REQUIRE_FALSE(shadow->AppendChild(*inner).HasException());
    REQUIRE_FALSE(inner->AppendChild(*deep).HasException());

    // Elements in a host's shadow tree are its shadow-including descendants.
    CHECK(TreeQueries::IsShadowIncludingDescendant(*inner, *host));
    CHECK(TreeQueries::IsShadowIncludingDescendant(*deep, *host));
    CHECK(TreeQueries::IsShadowIncludingInclusiveAncestor(*host, *deep));
    CHECK(TreeQueries::IsShadowIncludingAncestor(*doc, *deep));
    CHECK_FALSE(TreeQueries::IsShadowIncludingDescendant(*host, *inner));

    // Retargeting a node in a shadow tree against a node outside it gives the host.
    CHECK(EventTargetAlgorithms::Retarget(deep.get(), *doc) == host.get());
    CHECK(EventTargetAlgorithms::Retarget(deep.get(), *host) == host.get());
    // Against a node in the same shadow tree, the node itself.
    CHECK(EventTargetAlgorithms::Retarget(deep.get(), *inner) == deep.get());
    // Nodes outside shadow trees are returned as they are.
    CHECK(EventTargetAlgorithms::Retarget(host.get(), *inner) == host.get());
    // Through nested shadow trees, out to the outermost host.
    auto innerShadow = inner->AttachShadow({}).ReleaseValue();
    auto deeper = doc->CreateElement(u8"i").ReleaseValue();
    REQUIRE_FALSE(innerShadow->AppendChild(*deeper).HasException());
    CHECK(EventTargetAlgorithms::Retarget(deeper.get(), *doc) == host.get());
    CHECK(EventTargetAlgorithms::Retarget(deeper.get(), *deep) == inner.get());

    CHECK(TreeQueries::IsShadowIncludingInclusiveDescendant(*host, *host));
    CHECK_FALSE(TreeQueries::IsShadowIncludingDescendant(*host, *host));
    CHECK(TreeQueries::IsShadowIncludingInclusiveAncestor(*deep, *deep));
    CHECK_FALSE(TreeQueries::IsShadowIncludingAncestor(*deep, *deep));
  }

  TEST_CASE("Closed-shadow-hidden: in a closed shadow tree that doesn't contain the other node",
            "[DOM][TreeQueries][dom:concept-closed-shadow-hidden]")
  {
    auto doc = CreateRef<HTMLDocument>();
    auto host = doc->CreateElement(u8"div").ReleaseValue();
    REQUIRE_FALSE(doc->AppendChild(*host).HasException());
    auto closed = host->AttachShadow({.Mode = ShadowRootMode::Closed}).ReleaseValue();
    auto inClosed = doc->CreateElement(u8"span").ReleaseValue();
    REQUIRE_FALSE(closed->AppendChild(*inClosed).HasException());
    auto openHost = doc->CreateElement(u8"div").ReleaseValue();
    REQUIRE_FALSE(closed->AppendChild(*openHost).HasException());
    auto open = openHost->AttachShadow({}).ReleaseValue();
    auto inOpen = doc->CreateElement(u8"b").ReleaseValue();
    REQUIRE_FALSE(open->AppendChild(*inOpen).HasException());

    CHECK(TreeQueries::IsClosedShadowHidden(*inClosed, *doc));
    CHECK_FALSE(TreeQueries::IsClosedShadowHidden(*inClosed, *openHost));
    CHECK_FALSE(TreeQueries::IsClosedShadowHidden(*host, *doc));
    // In an open shadow tree inside a closed one: hidden through its host.
    CHECK(TreeQueries::IsClosedShadowHidden(*inOpen, *doc));
    CHECK_FALSE(TreeQueries::IsClosedShadowHidden(*inOpen, *inClosed));
  }

#pragma endregion

#pragma region Pseudo-element aware traversal

  TEST_CASE("Host-including inclusive ancestor: an inclusive ancestor, or one of a root's host",
            "[DOM][TreeQueries][dom:concept-tree-host-including-inclusive-ancestor]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto outer = document->CreateElement(u8"div").ReleaseValue();
    auto host = document->CreateElement(u8"div").ReleaseValue();
    REQUIRE_FALSE(outer->AppendChild(*host).HasException());

    SECTION("through a shadow root's host")
    {
      auto shadow = host->AttachShadow({}).ReleaseValue();
      auto inShadow = document->CreateElement(u8"p").ReleaseValue();
      REQUIRE_FALSE(shadow->AppendChild(*inShadow).HasException());
      CHECK(TreeQueries::IsHostIncludingInclusiveAncestorOf(*inShadow, *inShadow));
      CHECK(TreeQueries::IsHostIncludingInclusiveAncestorOf(*shadow, *inShadow));
      CHECK(TreeQueries::IsHostIncludingInclusiveAncestorOf(*host, *inShadow));
      CHECK(TreeQueries::IsHostIncludingInclusiveAncestorOf(*outer, *inShadow));
      CHECK_FALSE(TreeQueries::IsHostIncludingInclusiveAncestorOf(*inShadow, *host));

      // So a host can't be inserted into its own shadow tree.
      auto result = inShadow->AppendChild(*outer);
      REQUIRE(result.HasException());
      CHECK(result.GetException().Code() == ExceptionCode::HierarchyRequestError);
    }

    SECTION("through a template's contents' template element")
    {
      auto templateElement = document->CreateElement(u8"template").ReleaseValue();
      REQUIRE_FALSE(host->AppendChild(*templateElement).HasException());
      auto &content = Downcast<HTMLTemplateElement>(*templateElement).TemplateContents();
      auto inContent = document->CreateElement(u8"p").ReleaseValue();
      REQUIRE_FALSE(content.AppendChild(*inContent).HasException());
      CHECK(TreeQueries::IsHostIncludingInclusiveAncestorOf(content, *inContent));
      CHECK(TreeQueries::IsHostIncludingInclusiveAncestorOf(*templateElement, *inContent));
      CHECK(TreeQueries::IsHostIncludingInclusiveAncestorOf(*outer, *inContent));

      // So a template, or its ancestor, can't be inserted into its own contents.
      auto intoContent = content.AppendChild(*templateElement);
      REQUIRE(intoContent.HasException());
      CHECK(intoContent.GetException().Code() == ExceptionCode::HierarchyRequestError);
      auto intoDescendant = inContent->AppendChild(*outer);
      REQUIRE(intoDescendant.HasException());
      CHECK(intoDescendant.GetException().Code() == ExceptionCode::HierarchyRequestError);
    }

    SECTION("not through a fragment without a host")
    {
      auto fragment = document->CreateDocumentFragment();
      auto child = document->CreateElement(u8"p").ReleaseValue();
      REQUIRE_FALSE(fragment->AppendChild(*child).HasException());
      CHECK(TreeQueries::IsHostIncludingInclusiveAncestorOf(*fragment, *child));
      CHECK_FALSE(TreeQueries::IsHostIncludingInclusiveAncestorOf(*outer, *child));
    }
  }

  TEST_CASE("Exclusive DocumentFragment node: a DocumentFragment node that isn't a ShadowRoot node",
            "[DOM][TreeQueries][dom:exclusive-documentfragment-node]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto host = document->CreateElement(u8"div").ReleaseValue();
    auto shadow = host->AttachShadow({}).ReleaseValue();
    auto templateElement = document->CreateElement(u8"template").ReleaseValue();

    CHECK(TreeQueries::IsExclusiveDocumentFragmentNode(*document->CreateDocumentFragment()));
    CHECK(TreeQueries::IsExclusiveDocumentFragmentNode(
      Downcast<HTMLTemplateElement>(*templateElement).TemplateContents()));
    CHECK_FALSE(TreeQueries::IsExclusiveDocumentFragmentNode(*shadow));
    CHECK_FALSE(TreeQueries::IsExclusiveDocumentFragmentNode(*host));
    CHECK_FALSE(TreeQueries::IsExclusiveDocumentFragmentNode(*document));
  }

  TEST_CASE("Exclusive Text node: a Text node that isn't a CDATASection node",
            "[DOM][TreeQueries][dom:exclusive-text-node]")
  {
    auto document = CreateRef<XMLDocument>();
    CHECK(TreeQueries::IsExclusiveTextNode(*document->CreateTextNode(u8"a")));
    CHECK_FALSE(TreeQueries::IsExclusiveTextNode(*document->CreateCDATASection(u8"a").ReleaseValue()));
    CHECK_FALSE(TreeQueries::IsExclusiveTextNode(*document->CreateComment(u8"a")));
    CHECK_FALSE(TreeQueries::IsExclusiveTextNode(nullptr));
  }

  TEST_CASE("CountChildNodes: a node's children, none for character data", "[TreeQueries]")
  {
    auto doc = CreateRef<Document>();
    auto parent = CreateRef<TestElement>(*doc);
    CHECK(TreeQueries::CountChildNodes(*parent) == 0);

    auto element = CreateRef<TestElement>(*doc);
    auto child = CreateRef<krys::web::Text>(*doc, u8"text");
    REQUIRE_FALSE(parent->AppendChild(*element).HasException());
    REQUIRE_FALSE(parent->AppendChild(*child).HasException());
    CHECK(TreeQueries::CountChildNodes(*parent) == 2);

    // Unlike its length, a text node's data doesn't count.
    auto text = CreateRef<krys::web::Text>(*doc, u8"text");
    CHECK(TreeQueries::Length(*text) == 4);
    CHECK(TreeQueries::CountChildNodes(*text) == 0);
  }

  TEST_CASE("IsDescendant and IsShadowIncludingDescendant: never of a null node",
            "[TreeQueries][dom:concept-tree-descendant][dom:concept-shadow-including-descendant]")
  {
    auto doc = CreateRef<Document>();
    auto parent = CreateRef<TestElement>(*doc);
    auto child = CreateRef<TestElement>(*doc);
    REQUIRE_FALSE(parent->AppendChild(*child).HasException());

    const Node *none = nullptr;
    CHECK(TreeQueries::IsDescendant(*child, parent.get()));
    CHECK_FALSE(TreeQueries::IsDescendant(*child, none));
    CHECK(TreeQueries::IsShadowIncludingDescendant(*child, parent.get()));
    CHECK_FALSE(TreeQueries::IsShadowIncludingDescendant(*child, none));
  }

#pragma endregion
}
