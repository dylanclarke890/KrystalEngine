#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Animation/AnimationTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ResolverTestUtils.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Trees/MutationAlgorithms.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderLayerModelObject.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"

namespace krys::web::tests
{
  using css::tests::ResolverFixture;

  namespace
  {
    KRYS_NODISCARD List<Element *> TopLayer(const Document &document)
    {
      List<Element *> elements;
      for (auto &element : document.TopLayerElements())
      {
        elements.push_back(element.get());
      }
      return elements;
    }

    KRYS_NODISCARD RenderLayer *LayerOf(const RenderElement *renderer)
    {
      auto *layerModelObject = DynamicDowncast<RenderLayerModelObject>(renderer);
      return layerModelObject ? layerModelObject->Layer() : nullptr;
    }
  }

  TEST_CASE("TopLayer: the document's top layer", "[DOM][TopLayer]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><div id=a></div><div id=b><div id=c></div></div>)html"};
    auto &document = *fixture.Document;
    auto &a = fixture.ById(u8"a");
    auto &b = fixture.ById(u8"b");
    auto &c = fixture.ById(u8"c");

    CHECK_FALSE(document.HasTopLayerElement());
    a.AddToTopLayer();
    c.AddToTopLayer();
    CHECK(a.IsInTopLayer());
    CHECK_FALSE(b.IsInTopLayer());
    CHECK(TopLayer(document) == List<Element *> {&a, &c});

    SECTION("Removing and adding again puts an element on top")
    {
      a.RemoveFromTopLayer();
      CHECK_FALSE(a.IsInTopLayer());
      CHECK(TopLayer(document) == List<Element *> {&c});
      a.AddToTopLayer();
      CHECK(TopLayer(document) == List<Element *> {&c, &a});
    }

    SECTION("Elements leave the top layer, and stop being the target, when they're disconnected")
    {
      document.SetCSSTarget(&c);
      RefPtr<Element> keep = ShareRefPtr(&b);
      REQUIRE_FALSE(dom::MutationAlgorithms::Remove(b).HasException());
      CHECK_FALSE(c.IsInTopLayer());
      CHECK(TopLayer(document) == List<Element *> {&a});
      CHECK_FALSE(document.CSSTarget());
    }
  }

  TEST_CASE("TopLayer: rendering and ::backdrop", "[DOM][TopLayer]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
      body { margin: 0 }
      #z { position: relative; z-index: 1000; width: 100px; height: 100px }
      #top { left: 200px; top: 0; width: 50px; height: 50px }
      #top::backdrop { background: red }
    </style><div id=z></div><div id=top></div>)html"};
    auto &document = *fixture.Document;
    auto &z = fixture.ById(u8"z");
    auto &top = fixture.ById(u8"top");
    auto &viewLayer = *document.GetRenderView()->Layer();
    (void)document.UpdateLayout();
    CHECK(document.ElementFromPoint(10, 10).get() == &z);

    top.AddToTopLayer();
    (void)document.UpdateLayout();

    auto *renderer = top.Renderer();
    REQUIRE(renderer);
    CHECK(renderer->Style().Position() == css::computed::PositionType::Absolute);
    auto *backdrop = renderer->BackdropRenderer();
    REQUIRE(backdrop);
    CHECK(backdrop->Style().Position() == css::computed::PositionType::Fixed);

    // Its styleable is the element's ::backdrop.
    auto styleable = css::Styleable::FromRenderer(*backdrop);
    REQUIRE(styleable);
    CHECK(&styleable->Element == &top);
    CHECK(styleable->PseudoElementIdentifier
          == css::PseudoElementIdentifier {css::PseudoElementType::Backdrop});

    // The backdrop and the element are the view's last layers, above the z-index.
    REQUIRE(LayerOf(renderer));
    REQUIRE(LayerOf(backdrop));
    CHECK(LayerOf(renderer)->Parent() == &viewLayer);
    CHECK(LayerOf(backdrop)->Parent() == &viewLayer);
    CHECK(RenderLayer::TopLayerRenderLayers(*document.GetRenderView())
          == List<RenderLayer *> {LayerOf(backdrop), LayerOf(renderer)});
    viewLayer.UpdateLayerListsIfNeeded();
    auto zOrder = viewLayer.PositiveZOrderLayers();
    List<RenderLayer *> layers {zOrder.begin(), zOrder.end()};
    REQUIRE(layers.size() >= 2);
    CHECK(layers[layers.size() - 2] == LayerOf(backdrop));
    CHECK(layers.back() == LayerOf(renderer));

    // The element is placed in the viewport, and its backdrop hit tests to it.
    CHECK(document.ElementFromPoint(210, 10).get() == &top);
    CHECK(document.ElementFromPoint(10, 10).get() == &top);

    top.RemoveFromTopLayer();
    (void)document.UpdateLayout();
    REQUIRE(top.Renderer());
    CHECK_FALSE(top.Renderer()->BackdropRenderer());
    CHECK(top.Renderer()->Style().Position() == css::computed::PositionType::Static);
    CHECK(document.ElementFromPoint(10, 10).get() == &z);
    CHECK(document.ElementFromPoint(210, 10).get() != &top);
  }

  TEST_CASE("TopLayer: overlay and pending removals", "[DOM][TopLayer]")
  {
    using namespace std::chrono_literals;

    AnimationPageFixture fixture {u8R"html(<!DOCTYPE html><style>
      div { overlay: auto !important }
    </style><div id=top></div><div id=fade></div>)html"};
    auto &document = *fixture.Document;
    auto &viewLayer = *document.GetRenderView()->Layer();
    auto overlayOf = [&](DOMStringView id)
    {
      auto *renderer = fixture.ById(id).Renderer();
      REQUIRE(renderer);
      return renderer->Style().Overlay();
    };
    auto isRenderedInTopLayer = [&](DOMStringView id)
    {
      auto *layer = LayerOf(fixture.ById(id).Renderer());
      return layer && layer->Parent() == &viewLayer;
    };

    // Authors can't set overlay.
    CHECK(overlayOf(u8"top") == css::computed::Overlay::None);

    auto &top = fixture.ById(u8"top");
    top.AddToTopLayer();
    fixture.Frame();
    CHECK(overlayOf(u8"top") == css::computed::Overlay::Auto);
    CHECK(isRenderedInTopLayer(u8"top"));

    SECTION("An element leaves at the next rendering update")
    {
      top.RequestRemoveFromTopLayer();
      CHECK(top.IsInTopLayer());
      CHECK(document.IsPendingTopLayerRemoval(top));
      fixture.Frame();
      CHECK_FALSE(top.IsInTopLayer());
      CHECK_FALSE(document.IsPendingTopLayerRemoval(top));
      CHECK(overlayOf(u8"top") == css::computed::Overlay::None);
      CHECK_FALSE(isRenderedInTopLayer(u8"top"));
    }

    SECTION("Adding an element that's leaving moves it to the top")
    {
      auto &fade = fixture.ById(u8"fade");
      fade.AddToTopLayer();
      top.RequestRemoveFromTopLayer();
      top.AddToTopLayer();
      CHECK_FALSE(document.IsPendingTopLayerRemoval(top));
      CHECK(TopLayer(document) == List<Element *> {&fade, &top});
      fixture.Frame();
      CHECK(top.IsInTopLayer());
      CHECK(isRenderedInTopLayer(u8"top"));
    }

    SECTION("A transition on overlay keeps an element in the top layer until it ends")
    {
      auto &fade = fixture.ById(u8"fade");
      fade.AddToTopLayer();
      fixture.Frame();
      CHECK(isRenderedInTopLayer(u8"fade"));

      fixture.SetStyle(u8"fade", u8"transition: overlay 1s allow-discrete");
      fixture.Frame();
      fade.RequestRemoveFromTopLayer();
      fixture.StartAnimations();
      fixture.Frame(500ms);
      CHECK(fade.IsInTopLayer());
      CHECK(overlayOf(u8"fade") == css::computed::Overlay::Auto);
      CHECK(isRenderedInTopLayer(u8"fade"));

      fixture.Frame(600ms);
      fixture.Frame();
      CHECK_FALSE(fade.IsInTopLayer());
      CHECK(overlayOf(u8"fade") == css::computed::Overlay::None);
      CHECK_FALSE(isRenderedInTopLayer(u8"fade"));
    }
  }
}
