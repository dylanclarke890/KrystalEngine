#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/SVG/TestSVGElement.hpp"
#include "Krystal.Web/CSS/CSSOM/ImmutableStyleProperties.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSymbolElement.hpp"

namespace krys::web::svg::tests
{
  using css::tests::ResolverFixture;

  namespace
  {
    KRYS_NODISCARD std::string Hints(const Element &element) noexcept
    {
      const auto *style = Downcast<StyledElement>(element).PresentationalHintStyle();
      return style ? css::tests::ToNarrow(style->AsText()) : std::string {};
    }
  }

  TEST_CASE("SVGElement: presentation attributes", "[SVG][PresentationalHints][svg:PresentationAttributes]")
  {
    auto document = ResolverFixture::Parse(u8R"svg(<svg id=svg x=3 transform-origin="1px 2px"><path id=p
      d="M0 0" x=1 /><text id=t x=1 y=2 font-stretch=condensed white-space=pre /><animate id=a fill=freeze
      stroke=red /><linearGradient id=g x1=0 r=3 font-width=condensed clip="rect(0 0 0 0)" /></svg>)svg");

    // The geometry properties' presentation attributes are only on the elements they size or place, and
    // `fill` isn't one on the animation elements.
    CHECK(Hints(*document->GetElementById(u8"svg")) == "x: 3px; transform-origin: 1px 2px;");
    CHECK(Hints(*document->GetElementById(u8"p")) == "d: path(\"M 0 0\");");
    CHECK(Hints(*document->GetElementById(u8"t")) == "font-width: condensed; white-space: pre;");
    CHECK(Hints(*document->GetElementById(u8"a")) == "stroke: red;");

    // Only the attributes SVG 2 lists are presentation attributes: not newer properties' or SVG 1.1's `clip`.
    CHECK(Hints(*document->GetElementById(u8"g")).empty());

    document = ResolverFixture::Parse(u8R"(<svg><rect id=r x=1 y=2 width=10 height=5 fill=red stroke-width=2
      opacity=0.5 bogus=1 fill-opacity=nonsense /><circle id=c cx=0 cy=0 r=4 /></svg>)");
    CHECK(Hints(*document->GetElementById(u8"r"))
          == "x: 1px; y: 2px; width: 10px; height: 5px; fill: red; stroke-width: 2px; opacity: 0.5;");
    CHECK(Hints(*document->GetElementById(u8"c")) == "cx: 0px; cy: 0px; r: 4px;");

    SECTION("Attribute changes")
    {
      auto &rect = *document->GetElementById(u8"r");
      REQUIRE_FALSE(rect.SetAttribute(u8"fill", u8"blue").HasException());
      CHECK(Hints(rect).contains("fill: blue;"));
    }

    SECTION("Resolution")
    {
      ResolverFixture fixture {u8"<!DOCTYPE html><svg><g id=g visibility=hidden display=none></g></svg>"};
      auto style = fixture.Resolve(fixture.ById(u8"g")).Style;
      CHECK(style->Display() == css::computed::Display::None);
    }
  }

  TEST_CASE(
    "SVGElement: owner and viewport elements",
    "[SVG][SVGElement][svg:__svg__SVGElement__ownerSVGElement][svg:__svg__SVGElement__viewportElement]")
  {
    auto document = ResolverFixture::Parse(
      u8"<svg id=outer><g id=g><svg id=inner><rect id=r /></svg></g></svg><p id=p></p>");
    auto &outer = Downcast<SVGElement>(*document->GetElementById(u8"outer"));
    auto &g = Downcast<SVGElement>(*document->GetElementById(u8"g"));
    auto &inner = Downcast<SVGElement>(*document->GetElementById(u8"inner"));
    auto &r = Downcast<SVGElement>(*document->GetElementById(u8"r"));

    CHECK(outer.IsOutermostSVGSVGElement());
    CHECK_FALSE(outer.IsInnerSVGSVGElement());
    CHECK(inner.IsInnerSVGSVGElement());
    CHECK_FALSE(inner.IsOutermostSVGSVGElement());
    CHECK_FALSE(g.IsOutermostSVGSVGElement());

    CHECK(outer.OwnerSVGElement() == nullptr);
    CHECK(g.OwnerSVGElement() == &outer);
    CHECK(inner.OwnerSVGElement() == &outer);
    CHECK(r.OwnerSVGElement() == &inner);

    CHECK(outer.ViewportElement() == nullptr);
    CHECK(g.ViewportElement() == &outer);
    CHECK(r.ViewportElement() == &inner);

    // A <symbol> establishes a viewport only where a <use> instances it.
    auto symbol = AdoptRef(*new SVGSymbolElement(*document));
    auto child = CreateTestSVGElement(*document);
    REQUIRE_FALSE(g.AppendChild(*symbol).HasException());
    REQUIRE_FALSE(symbol->AppendChild(*child).HasException());
    CHECK(child->ViewportElement() == &outer);

    // An <svg> in a <foreignObject> is outermost, so it has neither.
    auto nested = ResolverFixture::Parse(
      u8"<svg id=outer><foreignObject><svg id=inner><g id=g /></svg></foreignObject></svg>");
    auto &nestedInner = Downcast<SVGElement>(*nested->GetElementById(u8"inner"));
    CHECK(nestedInner.OwnerSVGElement() == nullptr);
    CHECK(nestedInner.ViewportElement() == nullptr);
    CHECK(Downcast<SVGElement>(*nested->GetElementById(u8"g")).ViewportElement() == &nestedInner);

    // Out of a document, an <svg> is outermost.
    auto detached = CreateTestSVGElement(*document);
    CHECK(detached->OwnerSVGElement() == nullptr);
    CHECK(detached->ViewportElement() == nullptr);
    REQUIRE_FALSE(document->GetElementById(u8"p")->AppendChild(*detached).HasException());
    CHECK(detached->OwnerSVGElement() == nullptr);
  }

  TEST_CASE("SVGElement: relative lengths", "[SVG][SVGElement]")
  {
    // Sized, so that the <svg>'s own lengths aren't relative.
    auto document = ResolverFixture::Parse(u8"<svg id=root width=10 height=10></svg>");
    auto &root = Downcast<SVGElement>(*document->GetElementById(u8"root"));
    auto group = CreateTestSVGElement(*document);
    auto relative = CreateTestSVGElement(*document, true);
    CHECK_FALSE(root.HasRelativeLengths());
    CHECK_FALSE(group->HasRelativeLengths());

    // An element with relative lengths makes its ancestors have them.
    REQUIRE_FALSE(group->AppendChild(*relative).HasException());
    CHECK(relative->HasRelativeLengths());
    CHECK(group->HasRelativeLengths());
    REQUIRE_FALSE(root.AppendChild(*group).HasException());
    CHECK(root.HasRelativeLengths());

    REQUIRE_FALSE(group->RemoveChild(*relative).HasException());
    CHECK_FALSE(group->HasRelativeLengths());
    CHECK_FALSE(root.HasRelativeLengths());

    // The tree is told again when an element's own lengths change.
    REQUIRE_FALSE(group->AppendChild(*relative).HasException());
    CHECK(root.HasRelativeLengths());
    relative->SelfRelative = false;
    relative->UpdateRelativeLengthsInformation();
    CHECK_FALSE(group->HasRelativeLengths());
    CHECK_FALSE(root.HasRelativeLengths());
  }

  TEST_CASE("SVGElement: `display` doesn't apply to what's never rendered",
            "[SVG][SVGElement][svg:NeverRenderedElement]")
  {
    // They can be referred to, for which they have renderers, as can what's in a group that isn't displayed.
    auto tag = GENERATE(as<utf8_string> {}, u8"defs", u8"symbol", u8"linearGradient", u8"radialGradient",
                        u8"pattern", u8"marker", u8"clipPath", u8"mask", u8"filter", u8"g");
    CAPTURE(css::tests::ToNarrow(tag));
    auto child = utf8_string(tag == u8"filter" ? u8"feFlood" : u8"stop");
    ResolverFixture fixture {u8"<svg><" + tag + u8" id=element style='display: none'><" + child
                             + u8" id=child /></" + tag + u8"></svg><div id=div></div>"};
    auto &document = *fixture.Document;
    auto outside = document.CreateElementNS(infra::namespaces::SVG, DOMStringAtom(tag)).ReleaseValue();
    REQUIRE_FALSE(document.GetElementById(u8"div")->AppendChild(*outside).HasException());
    (void)document.UpdateLayout();
    CHECK(document.GetElementById(u8"element")->Renderer());
    CHECK(document.GetElementById(u8"child")->ExistingComputedStyle());

    // One outside SVG isn't rendered.
    CHECK_FALSE(outside->Renderer());
  }

  TEST_CASE("SVGElement: instances", "[SVG][SVGElement]")
  {
    auto document = ResolverFixture::Parse(u8"<svg id=root></svg>");
    auto original = CreateTestSVGElement(*document);
    auto instance = CreateTestSVGElement(*document);
    CHECK(original->Instances().empty());
    CHECK(instance->CorrespondingElement() == nullptr);
    CHECK(instance->CorrespondingUseElement() == nullptr);

    instance->SetCorrespondingElement(original.get());
    CHECK(instance->CorrespondingElement() == original.get());
    REQUIRE(original->Instances().size() == 1);
    CHECK(original->Instances()[0].get() == instance.get());

    // Instances aren't invalidated while their updates are blocked.
    {
      SVGElement::InstanceUpdateBlocker blocker {*original};
      CHECK(original->InstanceUpdatesBlocked());
      original->InvalidateInstances();
      CHECK(original->Instances().size() == 1);
    }
    CHECK_FALSE(original->InstanceUpdatesBlocked());

    // A change to the original's presentation attribute lets go of its instances.
    REQUIRE_FALSE(original->SetAttribute(u8"fill", u8"red").HasException());
    CHECK(original->Instances().empty());
    CHECK(instance->CorrespondingElement() == nullptr);

    instance->SetCorrespondingElement(original.get());
    {
      SVGElement::InstanceInvalidationGuard guard {*original};
      CHECK(original->Instances().size() == 1);
    }
    CHECK(original->Instances().empty());

    // An instance that lets go of its original leaves its instances, and an original that's destroyed
    // leaves its instances without one.
    instance->SetCorrespondingElement(original.get());
    instance->SetCorrespondingElement(nullptr);
    CHECK(original->Instances().empty());
    {
      auto other = CreateTestSVGElement(*document);
      instance->SetCorrespondingElement(other.get());
    }
    CHECK(instance->CorrespondingElement() == nullptr);
  }

  TEST_CASE("SVGElement: referencing elements", "[SVG][SVGElement]")
  {
    auto document = ResolverFixture::Parse(u8"<svg id=root></svg>");
    auto &root = *document->GetElementById(u8"root");
    auto target = CreateTestSVGElement(*document);
    auto referencing = CreateTestSVGElement(*document);
    CHECK(target->ReferencingElements().empty());

    target->AddReferencingElement(*referencing);
    REQUIRE(target->ReferencingElements().size() == 1);
    CHECK(target->ReferencingElements()[0].get() == referencing.get());
    referencing->RemoveElementReference();
    CHECK(target->ReferencingElements().empty());

    // A target that leaves the document clears the targets of the elements that refer to it.
    REQUIRE_FALSE(root.AppendChild(*target).HasException());
    target->AddReferencingElement(*referencing);
    REQUIRE_FALSE(root.RemoveChild(*target).HasException());
    CHECK(referencing->ClearedTargets == 1);
    CHECK(target->ReferencingElements().empty());
  }

  TEST_CASE("SVGElement: a document's teardown with references to later elements", "[SVG][SVGElement]")
  {
    // A document's elements are destroyed without being removed: here the target before the element that
    // refers to it.
    RefPtr<HTMLDocument> document = ResolverFixture::Parse(u8"<svg id=root></svg>");
    {
      auto &root = *document->GetElementById(u8"root");
      auto target = CreateTestSVGElement(*document);
      auto referencing = CreateTestSVGElement(*document);
      REQUIRE_FALSE(root.AppendChild(*target).HasException());
      REQUIRE_FALSE(root.AppendChild(*referencing).HasException());
      target->AddReferencingElement(*referencing);
    }
    document = nullptr;
    SUCCEED();
  }
}
