#include "Krystal.Web/Page/Scrolling/ScrollTree.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"

namespace krys::web::tests
{
  TEST_CASE("ScrollTree: scroll containers go as far as the render tree's", "[ScrollTree]")
  {
    PageInFrameFixture fixture(
      u8R"html(<style>.s { overflow: scroll; width: 100px; height: 80px; border: 3px solid; padding: 5px } .s > div { width: 250px; height: 300px }</style>)html"
      u8R"html(<div class=s id=a><div></div></div><div class=s id=b style="direction: rtl"><div></div></div>)html"
      u8R"html(<div class=s id=c style="writing-mode: vertical-rl"><div></div></div><div class=s id=d style="overflow: hidden"><div></div></div>)html"
      u8R"html(<div class=s id=e style="overflow: auto; height: 80.4px"><div style="width: 20.3px; height: 20px"></div></div>)html"
      u8R"html(<div class=s id=f style="writing-mode: vertical-lr; direction: rtl"><div></div></div>)html");
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)fixture.Document->UpdateLayout();
    const auto *tree = fixture.Document->View()->ScrollContainers();
    REQUIRE(tree);
    CHECK(tree->Nodes().size() == 6);
    for (auto id : {u8"a", u8"b", u8"c", u8"d", u8"e", u8"f"})
    {
      INFO(reinterpret_cast<const char *>(id));
      auto &element = fixture.ById(id);
      const auto *node = tree->NodeOf(element);
      const auto *area = Downcast<RenderBox>(*element.Renderer()).Layer()->GetScrollableArea();
      REQUIRE(node);
      REQUIRE(area);
      CHECK(!node->Parent);
      CHECK(node->VisibleSize == area->VisibleSize());
      CHECK(node->ContentsSize == area->ContentsSize());
      CHECK(node->MinimumPosition() == area->MinimumScrollPosition());
      CHECK(node->MaximumPosition() == area->MaximumScrollPosition());
    }
  }

  TEST_CASE("ScrollTree: a scroll container moves with the one that contains it", "[ScrollTree]")
  {
    PageInFrameFixture fixture(
      u8R"html(<style>div { overflow: auto; height: 50px }</style><div id=outer style="position: relative"><div id=middle>)html"
      u8R"html(<div id=inner></div><div id=absolute style="position: absolute"></div><div id=fixed style="position: fixed"></div></div></div>)html");
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)fixture.Document->UpdateLayout();
    const auto *tree = fixture.Document->View()->ScrollContainers();
    REQUIRE(tree);
    auto parentOf = [&](const char8_t *id) -> const Element *
    {
      const auto *node = tree->NodeOf(fixture.ById(id));
      REQUIRE(node);
      return node->Parent ? tree->Nodes()[*node->Parent].ScrolledElement : nullptr;
    };
    CHECK(!parentOf(u8"outer"));
    CHECK(parentOf(u8"middle") == &fixture.ById(u8"outer"));
    CHECK(parentOf(u8"inner") == &fixture.ById(u8"middle"));
    CHECK(parentOf(u8"absolute") == &fixture.ById(u8"outer"));
    CHECK(!parentOf(u8"fixed"));
  }
}
