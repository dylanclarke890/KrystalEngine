#include "Krystal.Web/SVG/Elements/SVGUseElement.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Loader/TestLoader.hpp"
#include "Krystal.Web.Tests/SVG/SVGTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleProperties.hpp"
#include "Krystal.Web/DOM/Events/Event.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/Rendering/RenderTreeAsText.hpp"
#include "Krystal.Web/SVG/Elements/SVGGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGLineElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGRectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSymbolElement.hpp"

namespace krys::web::svg::tests
{
  using css::tests::ResolverFixture;

  namespace
  {
    // The root of @p use's instances, after the document's style is updated.
    KRYS_NODISCARD SVGElement *TargetClone(ResolverFixture &fixture, SVGUseElement &use) noexcept
    {
      (void)fixture.Document->UpdateLayout();
      auto *root = use.UserAgentShadowRoot();
      return root ? DynamicDowncast<SVGElement>(root->FirstChild()) : nullptr;
    }
  }

  TEST_CASE("SVGUseElement: instances", "[SVG][SVGUseElement]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=200 height=100>)html"
                             u8R"html(<defs><rect id=r width=10 height=20 fill=green /></defs>)html"
                             u8R"html(<use id=u href="#r" x=30 y=40 /></svg></body>)html"};
    auto &use = ById<SVGUseElement>(*fixture.Document, u8"u");
    auto &rect = ById<SVGRectElement>(*fixture.Document, u8"r");

    // The target is cloned into the use's shadow tree, where the clone is an instance of it.
    auto *clone = TargetClone(fixture, use);
    REQUIRE(clone);
    REQUIRE(Is<SVGRectElement>(*clone));
    CHECK(clone->CorrespondingElement() == &rect);
    CHECK(clone->CorrespondingUseElement() == &use);
    REQUIRE(rect.Instances().size() == 1);
    CHECK(rect.Instances()[0].get() == clone);

    // The use is translated by its x and y, and draws the clone.
    CHECK(ExternalRepresentation(fixture.Frame.get()) == u8R"(layer at (0,0) size 800x600
  RenderView at (0,0) size 800x600
layer at (0,0) size 800x104
  RenderBlock {HTML} at (0,0) size 800x104
    RenderBody {BODY} at (0,0) size 800x104
      RenderSVGRoot {svg} at (30,40) size 10x20
        RenderSVGHiddenContainer {defs} at (0,0) size 0x0
          RenderSVGRect {rect} at (0,0) size 10x20 [fill={[type=SOLID] [color=#008000]}] [x=0.00] [y=0.00] [width=10.00] [height=20.00]
        RenderSVGContainer {use} at (30,40) size 10x20 [transform={m=((1.00,0.00)(0.00,1.00)) t=(30.00,40.00)}]
          RenderSVGRect {rect} at (30,40) size 10x20 [fill={[type=SOLID] [color=#008000]}] [x=0.00] [y=0.00] [width=10.00] [height=20.00]
)");

    // Its bounding box includes the translation.
    auto bbox = static_cast<SVGGraphicsElement &>(use).GetBBox();
    CHECK(bbox == RectF(30, 40, 10, 20));

    // The instances follow their original.
    (void)rect.SetAttribute(u8"width", u8"15");
    clone = TargetClone(fixture, use);
    REQUIRE(clone);
    CHECK(clone->GetAttribute(u8"width") == DOMString(u8"15"));
    CHECK(Downcast<SVGRectElement>(*clone).Width().Factor() == 15);

    // So do changes to its inline style through the CSSOM.
    REQUIRE_FALSE(rect.Style().SetProperty(u8"fill", u8"blue", u8"").HasException());
    clone = TargetClone(fixture, use);
    REQUIRE(clone);
    CHECK(clone->GetAttribute(u8"style") == DOMString(u8"fill: blue;"));

    // A new target is followed too.
    (void)use.SetAttribute(u8"href", u8"#missing");
    CHECK_FALSE(TargetClone(fixture, use));
    CHECK(rect.Instances().empty());
  }

  TEST_CASE("SVGUseElement: pending targets", "[SVG][SVGUseElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body><svg><use id=u href="#later" /><g id=g /></svg></body>)html"};
    auto &use = ById<SVGUseElement>(*fixture.Document, u8"u");

    // A use whose target doesn't exist yet waits for an element to take its id.
    CHECK_FALSE(TargetClone(fixture, use));
    CHECK(use.HasPendingResources());
    CHECK(fixture.Document->IsIdOfPendingSVGResource(u8"later"));

    (void)ById<SVGGElement>(*fixture.Document, u8"g").SetAttribute(u8"id", u8"later");
    auto *clone = TargetClone(fixture, use);
    REQUIRE(clone);
    CHECK(Is<SVGGElement>(*clone));
    CHECK_FALSE(use.HasPendingResources());
    CHECK_FALSE(fixture.Document->IsIdOfPendingSVGResource(u8"later"));

    // Removing the target empties the use, which waits for the id again.
    auto &target = *clone->CorrespondingElement();
    (void)target.Remove();
    CHECK_FALSE(TargetClone(fixture, use));
    CHECK(use.HasPendingResources());

    // A removed use stops waiting.
    Ref<SVGUseElement> protectedUse = ShareRef(use);
    CHECK(fixture.Document->IsPendingSVGResource(use, u8"later"));
    (void)use.Remove();
    CHECK_FALSE(use.HasPendingResources());
    CHECK_FALSE(fixture.Document->IsIdOfPendingSVGResource(u8"later"));
  }

  TEST_CASE("SVGUseElement: symbols and nested uses", "[SVG][SVGUseElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body><svg>)html"
      u8R"html(<symbol id=s viewBox="0 0 10 10" width=30><rect id=r width=10 height=10 /></symbol>)html"
      u8R"html(<g id=g><use id=inner href="#s" width=50 /><circle r=5 /><foo /></g>)html"
      u8R"html(<use id=outer href="#g" x=5 />)html"
      u8R"html(<g id=a><use id=cycle href="#a" /></g></svg></body>)html"};

    // A symbol is instanced as an <svg>, sized by the use's width and height, or else its own.
    auto *symbolClone = TargetClone(fixture, ById<SVGUseElement>(*fixture.Document, u8"inner"));
    REQUIRE(symbolClone);
    REQUIRE(Is<SVGSvgElement>(*symbolClone));
    CHECK(symbolClone->GetAttribute(u8"width") == DOMString(u8"50"));
    CHECK_FALSE(symbolClone->HasAttribute(u8"height"));
    CHECK(symbolClone->GetAttribute(u8"viewBox") == DOMString(u8"0 0 10 10"));
    CHECK(symbolClone->CorrespondingElement() == &ById<SVGElement>(*fixture.Document, u8"s"));

    // A use inside the target becomes a <g> holding its own target's instances, without its x, y, width,
    // height and href; elements a use can't instance (unknown elements here) are left out.
    auto *gClone = TargetClone(fixture, ById<SVGUseElement>(*fixture.Document, u8"outer"));
    REQUIRE(gClone);
    REQUIRE(Is<SVGGElement>(*gClone));
    auto *innerClone = DynamicDowncast<SVGElement>(gClone->FirstChild());
    REQUIRE(innerClone);
    CHECK(Is<SVGGElement>(*innerClone));
    CHECK(innerClone->GetAttribute(u8"id") == DOMString(u8"inner"));
    CHECK_FALSE(innerClone->HasAttribute(u8"href"));
    CHECK_FALSE(innerClone->HasAttribute(u8"width"));
    CHECK(innerClone->CorrespondingElement() == &ById<SVGElement>(*fixture.Document, u8"inner"));
    auto *nestedSymbolClone = DynamicDowncast<SVGElement>(innerClone->FirstChild());
    REQUIRE(nestedSymbolClone);
    CHECK(Is<SVGSvgElement>(*nestedSymbolClone));
    CHECK(nestedSymbolClone->CorrespondingElement() == &ById<SVGElement>(*fixture.Document, u8"s"));
    CHECK(gClone->ChildElementCount() == 2);

    // A use inside its own target draws nothing.
    CHECK_FALSE(TargetClone(fixture, ById<SVGUseElement>(*fixture.Document, u8"cycle")));

    // Changing the target of the inner use rebuilds the outer use's instances.
    auto &symbolRect = ById<SVGRectElement>(*fixture.Document, u8"r");
    REQUIRE(symbolRect.Instances().size() == 2);
    (void)symbolRect.SetAttribute(u8"height", u8"4");
    gClone = TargetClone(fixture, ById<SVGUseElement>(*fixture.Document, u8"outer"));
    REQUIRE(symbolRect.Instances().size() == 2);
    for (auto &instance : symbolRect.Instances())
    {
      CHECK(instance->GetAttribute(u8"height") == DOMString(u8"4"));
    }
  }

  TEST_CASE("SVGUseElement: symbols of uses of symbols", "[SVG][SVGUseElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body><svg>)html"
      u8R"html(<symbol id=s0 viewBox="0 0 3 3"><rect id=r width=1 height=1 /></symbol>)html"
      u8R"html(<symbol id=s1><use href="#s0" width=9 /><use href="#s0" height=8 /><use href="#s0" /></symbol>)html"
      u8R"html(<symbol id=s2><use href="#s1" /><use href="#s1" /><use href="#s1" /></symbol>)html"
      u8R"html(<symbol id=s3><use href="#s2" /><use href="#s2" /><use href="#s2" /></symbol>)html"
      u8R"html(<use id=u href="#s3" /></svg></body>)html"};
    auto &use = ById<SVGUseElement>(*fixture.Document, u8"u");
    auto &rect = ById<SVGRectElement>(*fixture.Document, u8"r");

    // Each symbol down from the use's is an <svg>, in the <g> of the use that instances it.
    auto *clone = TargetClone(fixture, use);
    for (const auto *id : {u8"s3", u8"s2", u8"s1", u8"s0"})
    {
      REQUIRE(clone);
      CHECK(Is<SVGSvgElement>(*clone));
      CHECK(clone->CorrespondingElement() == &ById<SVGElement>(*fixture.Document, id));
      CHECK(clone->CorrespondingUseElement() == &use);
      if (clone->CorrespondingElement() == rect.ParentNode())
      {
        break;
      }
      CHECK(clone->ChildElementCount() == 3);
      auto *group = DynamicDowncast<SVGElement>(clone->FirstChild());
      REQUIRE(group);
      CHECK(Is<SVGGElement>(*group));
      CHECK(group->ChildElementCount() == 1);
      clone = DynamicDowncast<SVGElement>(group->FirstChild());
    }
    REQUIRE(clone);
    CHECK(clone->GetAttribute(u8"width") == DOMString(u8"9"));
    CHECK(clone->GetAttribute(u8"viewBox") == DOMString(u8"0 0 3 3"));
    REQUIRE(clone->ChildElementCount() == 1);
    CHECK(Downcast<SVGElement>(*clone->FirstChild()).CorrespondingElement() == &rect);

    // 27 for the use, and those of the ones in the symbols: 3 of 9, 3 of 3 and 3 of 1.
    CHECK(rect.Instances().size() == 66);
    (void)rect.SetAttribute(u8"height", u8"2");
    (void)TargetClone(fixture, use);
    REQUIRE(rect.Instances().size() == 66);
    for (const auto &instance : rect.Instances())
    {
      CHECK(instance->GetAttribute(u8"height") == DOMString(u8"2"));
    }
  }

  TEST_CASE("SVGUseElement: style and events", "[SVG][SVGUseElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>.c { stroke: red } use rect { stroke: blue }</style><body><svg>)html"
      u8R"html(<defs><rect id=r class=c width=10 height=10 /><rect id=plain width=10 height=10 /></defs>)html"
      u8R"html(<use id=u href="#r" fill=green /><use id=v href="#plain" fill=green /></svg></body>)html"};
    auto &use = ById<SVGUseElement>(*fixture.Document, u8"u");
    auto &rect = ById<SVGRectElement>(*fixture.Document, u8"r");

    // An instance is styled as its original is (selectors match the original, not the clone), inheriting from
    // its place in the shadow tree.
    auto *clone = TargetClone(fixture, use);
    REQUIRE(clone);
    REQUIRE(clone->Renderer());
    REQUIRE(rect.Renderer());
    CHECK(clone->Renderer()->Style().Stroke().IsColor());
    CHECK(clone->Renderer()->Style().Stroke() == rect.Renderer()->Style().Stroke());
    CHECK_FALSE(clone->Renderer()->Style().Fill() == rect.Renderer()->Style().Fill());
    auto *plainClone = TargetClone(fixture, ById<SVGUseElement>(*fixture.Document, u8"v"));
    REQUIRE(plainClone);
    REQUIRE(plainClone->Renderer());
    CHECK(plainClone->Renderer()->Style().Stroke().IsNone());

    // The original's listeners hear events at its instances, whether added before or after they were made.
    int32 before = 0;
    int32 after = 0;
    auto beforeHandle = rect.AddEventListener(u8"ping", [&](Event &) { ++before; });
    (void)rect.SetAttribute(u8"x", u8"1");
    clone = TargetClone(fixture, use);
    REQUIRE(clone);
    auto afterHandle = rect.AddEventListener(u8"ping", [&](Event &) { ++after; });
    (void)clone->DispatchEvent(*CreateRef<Event>(u8"ping"));
    CHECK(before == 1);
    CHECK(after == 1);

    // Removing a listener removes it from the instances.
    afterHandle = {};
    (void)clone->DispatchEvent(*CreateRef<Event>(u8"ping"));
    CHECK(before == 2);
    CHECK(after == 1);
  }

  TEST_CASE("SVGUseElement: references to other files", "[SVG][SVGUseElement]")
  {
    web::tests::LoaderFixture loader;
    loader.Strategy.AddText(
      u8"file:///defs.svg",
      u8R"svg(<svg xmlns="http://www.w3.org/2000/svg"><rect id="r" width="7" height="3"/></svg>)svg",
      u8"image/svg+xml");
    web::tests::PageInFrameFixture fixture(
      u8R"html(<svg><use id=u href="file:///defs.svg#r" /><use id=missing href="file:///none.svg#r" /></svg>)html");
    auto &use = ById<SVGUseElement>(*fixture.Document, u8"u");
    auto &missing = ById<SVGUseElement>(*fixture.Document, u8"missing");
    auto events = web::tests::LoadEvents::ListenTo(use);
    auto missingEvents = web::tests::LoadEvents::ListenTo(missing);

    // The other file loads once, as an SVG document of its own; its element is instanced.
    web::tests::RunNetworkingTasks();
    CHECK(loader.Strategy.Requests == List<utf8_string> {u8"file:///defs.svg#r", u8"file:///none.svg#r"});
    CHECK(events->Loads == 1);
    (void)fixture.Document->UpdateLayout();
    auto *root = use.UserAgentShadowRoot();
    REQUIRE(root);
    auto *clone = DynamicDowncast<SVGElement>(root->FirstChild());
    REQUIRE(clone);
    CHECK(Is<SVGRectElement>(*clone));
    CHECK(&clone->NodeDocument() == fixture.Document.get());
    CHECK(clone->GetAttribute(u8"width") == u8"7");

    // A file that doesn't load fires error and instances nothing.
    CHECK(missingEvents->Errors == 1);
    CHECK(missingEvents->Loads == 0);
    auto *missingRoot = missing.UserAgentShadowRoot();
    CHECK((!missingRoot || !missingRoot->FirstChild()));
  }

  TEST_CASE("SVGUseElement: a symbol's view box", "[SVG][SVGUseElement][SVGSymbolElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><svg><symbol id=s viewBox="0 0 10 10"><rect width=10 height=10 />)html"
      u8R"html(</symbol><use id=u href="#s" width=20 height=20 /></svg>)html"};
    auto &use = ById<SVGUseElement>(*fixture.Document, u8"u");
    auto &symbol = ById<SVGSymbolElement>(*fixture.Document, u8"s");
    REQUIRE(TargetClone(fixture, use));
    REQUIRE(symbol.Instances().size() == 1);

    // A change to the view box has the <use> clone the symbol again.
    REQUIRE_FALSE(symbol.SetAttribute(u8"viewBox", u8"0 0 5 5").HasException());
    CHECK(symbol.Instances().empty());
    auto *clone = TargetClone(fixture, use);
    REQUIRE(clone);
    REQUIRE(Is<SVGSvgElement>(*clone));
    CHECK(Downcast<SVGSvgElement>(*clone).ViewBox() == RectF(0, 0, 5, 5));
  }

  TEST_CASE("SVGUseElement: instanceRoot is the shadow root's first child",
            "[SVG][SVGUseElement][svg:__svg__SVGUseElement__instanceRoot]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><svg><rect id=r width=10 height=10 />)html"
                             u8R"html(<use id=u href="#r" /><use id=none href="#missing" /></svg>)html"};
    auto &use = ById<SVGUseElement>(*fixture.Document, u8"u");
    auto *clone = TargetClone(fixture, use);
    REQUIRE(clone);
    CHECK(use.InstanceRoot().get() == clone);
    CHECK(use.AnimatedInstanceRoot().get() == clone);

    // Without a shadow tree, there's none.
    CHECK_FALSE(ById<SVGUseElement>(*fixture.Document, u8"none").InstanceRoot());
  }

  TEST_CASE("SVGUseElement: a width or height of 0 overrides the symbol's",
            "[SVG][SVGUseElement][svg:UseLayout]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><svg><symbol id=s width=30 height=40><rect width=10 height=10 /></symbol>)html"
      u8R"html(<use id=zero href="#s" width=0 /><use id=auto href="#s" width=auto height=-5 /></svg>)html"};

    // 0 disables the instance; auto, or a negative (invalid) value, keeps the symbol's.
    auto *zero = TargetClone(fixture, ById<SVGUseElement>(*fixture.Document, u8"zero"));
    REQUIRE(zero);
    CHECK(zero->GetAttribute(u8"width") == DOMString(u8"0"));
    CHECK(zero->GetAttribute(u8"height") == DOMString(u8"40"));
    auto *automatic = TargetClone(fixture, ById<SVGUseElement>(*fixture.Document, u8"auto"));
    REQUIRE(automatic);
    CHECK(automatic->GetAttribute(u8"width") == DOMString(u8"30"));
    CHECK(automatic->GetAttribute(u8"height") == DOMString(u8"40"));
  }

  TEST_CASE("SVGUseElement: in a clipPath it may reference a basic shape, path or text",
            "[SVG][SVGUseElement][css-masking:ClipPathElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><svg><line id=l x2=10 y2=10 /><g id=g><rect /></g>)html"
      u8R"html(<clipPath><use id=line href="#l" /><use id=group href="#g" /></clipPath></svg>)html"};
    auto &line = ById<SVGUseElement>(*fixture.Document, u8"line");
    REQUIRE(TargetClone(fixture, line));
    auto child = line.ClipChild();
    REQUIRE(child);
    CHECK(Is<SVGLineElement>(*child));

    // An indirect reference is an error.
    auto &group = ById<SVGUseElement>(*fixture.Document, u8"group");
    REQUIRE(TargetClone(fixture, group));
    CHECK_FALSE(group.ClipChild());
  }
}
