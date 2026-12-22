#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Layout/LayoutTestUtils.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"
#include "Krystal.Web/Layout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGRoot.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGStopElement.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <string>

namespace krys::web::layout::tests
{
  namespace
  {
    /// @brief Lays @p body out with both engines, and compares them.
    void CheckSVGLayoutMatchesRenderTree(utf8_stringview body) noexcept
    {
      INFO(reinterpret_cast<const char *>(utf8_string(body).c_str()));
      auto markup = utf8_string(u8"<!DOCTYPE html><style>body { font: 16px/20px 'Liberation Sans' }</style>");
      markup += body;
      css::tests::ResolverFixture fixture {krys::move(markup)};
      CheckDocumentLayoutMatchesRenderTree(*fixture.Document);
    }

    /// @brief The fragments of @p body in 10px Ahem, whose characters are 10px squares.
    KRYS_NODISCARD utf8_string SVGFragmentDump(utf8_stringview body) noexcept
    {
      css::tests::ResolverFixture fixture {AhemDocument(u8"", body)};
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      return DumpFragmentTree(LayoutBoxTree(tree, LayoutSize(800_lu, 600_lu)), tree);
    }

    /// @brief An SVG element's geometry, as one of the engines lays it out. An element that isn't painted
    /// where it is has no bounds.
    struct SVGNode
    {
      std::string Name;
      AffineTransform Transform;
      RectF ObjectBoundingBox;
      RectF StrokeBoundingBox;

      SVGNode(const Element &element, size_t depth, const AffineTransform &transform) noexcept
          : Name(depth * 2, ' '), Transform(transform)
      {
        Name += css::tests::ToNarrow(element.LocalName().View());
        if (auto id = element.IdForStyleResolution(); !id.empty())
        {
          Name += "#" + css::tests::ToNarrow(id);
        }
      }

      KRYS_NODISCARD std::string ToString() const noexcept
      {
        auto rect = [](const RectF &box)
        {
          return std::format("({:.3f},{:.3f} {:.3f}x{:.3f})", box.X(), box.Y(), box.Width(), box.Height());
        };
        return std::format("{} [{:.3f} {:.3f} {:.3f} {:.3f} {:.3f} {:.3f}] {} {}\n", Name, Transform.A(),
                           Transform.B(), Transform.C(), Transform.D(), Transform.E(), Transform.F(),
                           rect(ObjectBoundingBox), rect(StrokeBoundingBox));
      }

      KRYS_NODISCARD bool Matches(const SVGNode &other) const noexcept
      {
        auto close = [](double a, double b)
        {
          return std::abs(a - b) <= 0.01;
        };
        auto closeRects = [&](const RectF &a, const RectF &b)
        {
          return close(a.X(), b.X()) && close(a.Y(), b.Y()) && close(a.Width(), b.Width())
                 && close(a.Height(), b.Height());
        };
        return Name == other.Name && close(Transform.A(), other.Transform.A())
               && close(Transform.B(), other.Transform.B()) && close(Transform.C(), other.Transform.C())
               && close(Transform.D(), other.Transform.D()) && close(Transform.E(), other.Transform.E())
               && close(Transform.F(), other.Transform.F())
               && closeRects(ObjectBoundingBox, other.ObjectBoundingBox)
               && closeRects(StrokeBoundingBox, other.StrokeBoundingBox);
      }
    };

    void AppendSVGNodes(const SVGFragment &fragment, const BoxTree &tree, size_t depth,
                        List<SVGNode> &nodes) noexcept
    {
      auto &node =
        nodes.emplace_back(*tree.GeneratingElement(*fragment.GeneratingBox), depth, fragment.Transform);
      if (fragment.Type != SVGFragmentType::Hidden)
      {
        node.ObjectBoundingBox = fragment.ObjectBoundingBox.value_or(RectF {});
        node.StrokeBoundingBox = SVGStrokeBoundingBox(fragment);
      }
      for (const auto &child : fragment.Children)
      {
        AppendSVGNodes(child, tree, depth + 1, nodes);
      }
    }

    void AppendSVGNodes(const RenderElement &renderer, size_t depth, List<SVGNode> &nodes) noexcept
    {
      const auto *root = DynamicDowncast<LegacyRenderSVGRoot>(renderer);
      auto &node =
        nodes.emplace_back(*renderer.GetElement(), depth,
                           root ? root->LocalToBorderBoxTransform() : renderer.LocalToParentTransform());
      if (!renderer.IsLegacyRenderSVGHiddenContainer())
      {
        node.ObjectBoundingBox = renderer.ObjectBoundingBox();
        node.StrokeBoundingBox = renderer.StrokeBoundingBox();
      }
      for (const auto &child : ChildrenOfType<RenderElement>(renderer))
      {
        // Gradients' stops and filters' primitives are only read from the document.
        const auto &element = Downcast<SVGElement>(*child.GetElement());
        if (!Is<SVGStopElement>(element) && !Is<SVGFilterPrimitiveStandardAttributes>(element))
        {
          AppendSVGNodes(child, depth + 1, nodes);
        }
      }
    }

    void AppendSVGRoots(const BoxFragment &fragment, const BoxTree &tree, List<SVGNode> &fragments,
                        List<SVGNode> &renderers) noexcept
    {
      if (fragment.SVG)
      {
        AppendSVGNodes(fragment.SVG->Content, tree, 0, fragments);
        AppendSVGNodes(*tree.GeneratingElement(*fragment.GeneratingBox)->Renderer(), 0, renderers);
      }
      for (const auto &child : fragment.Children)
      {
        AppendSVGRoots(child, tree, fragments, renderers);
      }
    }

    /// @brief Lays @p body out with both engines.
    /// @return Where the geometry of what's in its `<svg>`s differs, or nothing.
    KRYS_NODISCARD std::string SVGContentDifferences(utf8_stringview body) noexcept
    {
      auto markup = utf8_string(u8"<!DOCTYPE html><style>body { font: 16px/20px 'Liberation Sans' }</style>");
      markup += body;
      css::tests::ResolverFixture fixture {krys::move(markup)};
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      List<SVGNode> fragments;
      List<SVGNode> renderers;
      AppendSVGRoots(LayoutBoxTree(tree, LayoutSize(800_lu, 600_lu)), tree, fragments, renderers);
      if (fragments.empty())
      {
        return "no svg";
      }
      std::string differences;
      for (size_t i = 0; i < std::max(fragments.size(), renderers.size()); ++i)
      {
        if (i < fragments.size() && i < renderers.size() && fragments[i].Matches(renderers[i]))
        {
          continue;
        }
        differences += "new " + (i < fragments.size() ? fragments[i].ToString() : "nothing\n");
        differences += "old " + (i < renderers.size() ? renderers[i].ToString() : "nothing\n");
      }
      return differences;
    }

    /// @brief Checks that both engines lay out what's in the `<svg>`s in @p body alike.
    void CheckSVGContentMatchesRenderTree(utf8_stringview body) noexcept
    {
      INFO(css::tests::ToNarrow(body));
      CHECK(SVGContentDifferences(body) == "");
    }

    /// @brief The geometry the new pipeline gives what's in the `<svg>`s in @p body.
    KRYS_NODISCARD std::string SVGContentDump(utf8_stringview body) noexcept
    {
      css::tests::ResolverFixture fixture {AhemDocument(u8"", body)};
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      List<SVGNode> fragments;
      List<SVGNode> renderers;
      AppendSVGRoots(LayoutBoxTree(tree, LayoutSize(800_lu, 600_lu)), tree, fragments, renderers);
      std::string dump;
      for (const auto &node : fragments)
      {
        dump += node.ToString();
      }
      return dump;
    }
  }

  TEST_CASE("SVGLayout: outermost svg boxes match the render tree",
            "[Layout][SVGLayout][css-images-3:default-sizing]")
  {
    SECTION("in blocks and lines")
    {
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg width=200 height=100 viewBox="0 0 100 50"></svg><svg></svg><svg width=20>)html"
        u8R"html(</svg><svg height=20></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(a<svg viewBox="0 0 40 20" style="width:100px;border:2px solid;padding:3px"></s)html"
        u8R"html(vg>b)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="width:300px"><svg viewBox="0 0 40 20" style="border:2px solid;marg)html"
        u8R"html(in:5px"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="width:300px"><svg viewBox="0 0 40 20" style="display:block;margin:)html"
        u8R"html(0 10px"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="width:300px"><svg width=50 viewBox="0 0 40 20" style="width:auto">)html"
        u8R"html(</svg><svg height=50 viewBox="0 0 40 20" style="height:auto"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="width:300px"><svg width=50 height=30 style="width:auto;height:auto)html"
        u8R"html("></svg><svg width=50 height=30 style="width:auto;height:60px"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="width:300px"><svg width="50%" height=30></svg><svg width="50%" vie)html"
        u8R"html(wBox="0 0 10 10"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="float:left"><svg viewBox="0 0 40 20"></svg></div><div style="float)html"
        u8R"html(:left"><svg width="50%" viewBox="0 0 40 20"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="float:left"><svg></svg></div><div style="float:left"><svg height=4)html"
        u8R"html(0 viewBox="0 0 40 20"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="width:300px"><svg viewBox="0 0 40 20" style="max-width:100px"></sv)html"
        u8R"html(g><svg viewBox="0 0 40 20" style="max-height:30px"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="width:300px"><svg style="aspect-ratio:3"></svg><svg viewBox="0 0 4)html"
        u8R"html(0 20" style="aspect-ratio:3"></svg><svg viewBox="0 0 40 20" style="aspect-rati)html"
        u8R"html(o:auto 3"></svg><svg style="aspect-ratio:auto 3"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg style="vertical-align:middle" width=20 height=20></svg>text<svg style="ve)html"
        u8R"html(rtical-align:-5px;margin:3px 0 4px" width=20 height=20></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg width=20 height=30 style="object-fit:contain;min-width:50px"></svg><svg v)html"
        u8R"html(iewBox="0 0 40 20" style="min-width:500px;max-height:100px"></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="height:200px;width:300px"><svg height="50%" viewBox="0 0 40 20"></)html"
        u8R"html(svg></div><div style="width:300px"><svg height="50%" viewBox="0 0 40 20"></svg)html"
        u8R"html(></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg width=0 height=20></svg><svg width=20 height=0></svg><svg width=20 height)html"
        u8R"html(=0 style="width:auto;height:auto"></svg><svg viewBox="0 0 0 10"></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="columns:2;width:300px;column-gap:0"><svg viewBox="0 0 40 20"></svg)html"
        u8R"html(><svg viewBox="0 0 40 20"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg style="box-sizing:border-box;border:5px solid" width=50 viewBox="0 0 40 2)html"
        u8R"html(0"></svg><svg style="box-sizing:border-box;border:5px solid;aspect-ratio:2;wid)html"
        u8R"html(th:50px"></svg>)html");
    }

    SECTION("contained, positioned and in columns")
    {
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg style="contain:size"></svg><svg width=20 height=30 style="contain:size;wi)html"
        u8R"html(dth:auto;height:auto"></svg><svg viewBox="0 0 40 20" style="contain:size;conta)html"
        u8R"html(in-intrinsic-size:30px 40px"></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg viewBox="0 0 40 20" style="contain:inline-size"></svg><svg style="contain)html"
        u8R"html(:inline-size"></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="position:relative;width:300px;height:200px"><svg viewBox="0 0 40 2)html"
        u8R"html(0" style="position:absolute;left:20px"></svg><svg style="position:absolute;top)html"
        u8R"html(:0;bottom:0;right:4px"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg width=20 height=20><g/></svg><g></g><div><svg width="10em" height="2ex" s)html"
        u8R"html(tyle="font-size:20px"></svg></div>)html");
    }

    SECTION("in flex containers")
    {
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;width:300px"><svg viewBox="0 0 40 20"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;width:300px"><svg viewBox="0 0 40 20"></svg><p>text</)html"
        u8R"html(div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;width:300px;height:100px"><svg viewBox="0 0 40 20"></)html"
        u8R"html(svg><svg></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;width:300px"><svg width=50 height=20></svg><svg width)html"
        u8R"html(=50 height=20 style="flex:1"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;width:300px;align-items:center"><svg viewBox="0 0 40 )html"
        u8R"html(20" style="width:50px"></svg><svg viewBox="0 0 40 20" style="height:50px"></sv)html"
        u8R"html(g></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;flex-direction:column;width:300px"><svg viewBox="0 0 )html"
        u8R"html(40 20"></svg><svg></svg><svg height=10></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="writing-mode:vertical-lr;height:300px;display:flex"><svg viewBox=")html"
        u8R"html(0 0 40 20"></svg><svg width=20 height=50></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;width:100px"><svg width=80 height=20></svg><svg width)html"
        u8R"html(=80 height=20></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;width:100px"><svg height=20></svg><svg style="min-wid)html"
        u8R"html(th:0" height=20></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;width:100px"><svg viewBox="0 0 40 20"></svg><svg view)html"
        u8R"html(Box="0 0 40 20"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;width:300px"><svg viewBox="0 0 40 20" style="margin:3)html"
        u8R"html(px;border:2px solid"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;width:300px;align-items:start"><svg viewBox="0 0 40 2)html"
        u8R"html(0"></svg><svg></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;width:300px;flex-wrap:wrap"><svg viewBox="0 0 40 20">)html"
        u8R"html(</svg><svg></svg><svg height=20 viewBox="0 0 40 20" style="height:auto"></svg>)html"
        u8R"html(</div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;float:left"><svg viewBox="0 0 40 20"></svg>x</div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;width:300px;align-items:center"><svg viewBox="0 0 40 )html"
        u8R"html(20" style="flex:1"></svg><svg viewBox="0 0 40 20" style="flex:2"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex;flex-direction:column;width:300px;height:100px"><svg )html"
        u8R"html(viewBox="0 0 40 20"></svg><svg viewBox="0 0 40 20"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="writing-mode:vertical-rl;height:300px"><svg viewBox="0 0 40 20"></)html"
        u8R"html(svg><svg height=50 viewBox="0 0 40 20" style="height:auto"></svg></div>)html");
    }

    SECTION("in grids and tables")
    {
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:grid;width:300px"><svg viewBox="0 0 40 20" style="justify-)html"
        u8R"html(self:center"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<table><tr><td><svg viewBox="0 0 40 20"></svg><td><svg width="100%" height="10)html"
        u8R"html(0%"></svg><td>x</table>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<table style="width:300px"><tr><td><svg viewBox="0 0 40 20"></svg><td>x</table)html"
        u8R"html(>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="display:grid;grid-template-columns:auto auto;width:300px"><svg></s)html"
        u8R"html(vg><svg width=20 height=20></svg></div>)html");
    }

    SECTION("displays")
    {
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg style="display:flex" width=20 height=20></svg><svg style="display:inline-)html"
        u8R"html(flex" width=20 height=20></svg><svg style="display:grid" width=20 height=20></)html"
        u8R"html(svg><svg style="display:table" width=20 height=20></svg><svg style="display:in)html"
        u8R"html(line-block" width=20 height=20></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(x<svg style="display:contents" width=20 height=20></svg>y<svg style="display:n)html"
        u8R"html(one" width=20 height=20></svg>z<svg style="float:left" width=20 height=20></sv)html"
        u8R"html(g><svg systemLanguage=xx width=20 height=20></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<img style="display:flex" alt=x><img style="display:grid" alt=y><img style="di)html"
        u8R"html(splay:table" alt=z>)html");
    }

    SECTION("absolutely positioned where they would be in flow")
    {
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<p>a<svg width=20 height=20 style="position:absolute"><rect width=20 height=20)html"
        u8R"html( /></svg></p>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<p>a<img width=20 height=20 style="position:absolute" src="data:,"></p>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<p style="margin:0">a<svg width=20 height=20></svg>c<svg width=20 height=20 st)html"
        u8R"html(yle="position:absolute"></svg></p>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div>a<svg width=20 height=20 style="position:absolute;display:block"></svg></)html"
        u8R"html(div>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<p style="position:relative">a<svg width=20 height=20 style="position:absolute)html"
        u8R"html(;display:inline-block"></svg>b<img width=20 height=20 style="position:absolute)html"
        u8R"html(;display:block" src="data:,"></p>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<p>text text<svg width=20 height=20 style="position:absolute;display:block"></)html"
        u8R"html(svg>text</p><div>aaa <span>b<svg viewBox="0 0 2 1" width=20 style="position:ab)html"
        u8R"html(solute"></svg></span></div>)html");
    }

    SECTION("vertical writing modes")
    {
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="writing-mode:vertical-rl;height:300px">a<svg width=20 height=50></)html"
        u8R"html(svg><svg viewBox="0 0 40 20"></svg><svg></svg><svg width=20 height=50 style="w)html"
        u8R"html(idth:auto;height:auto"></svg></div>)html");
    }

    SECTION("zoomed")
    {
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="zoom:2"><svg width=20 height=30></svg><svg viewBox="0 0 40 20"></s)html"
        u8R"html(vg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="zoom:2"><svg></svg></div>)html");
    }
  }

  TEST_CASE("SVGLayout: an svg's content", "[Layout][SVGLayout]")
  {
    SECTION("groups and viewports")
    {
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><g id=a transform="translate(10 5) rotate(30)"><rect )html"
        u8R"html(x=10 y=5 width=20 height=30 stroke=red /></g></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><g><g><circle cx=20 cy=30 r=10 stroke=red stroke-widt)html"
        u8R"html(h=4 /></g><g/></g></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 viewBox="0 0 50 50"><rect width=20 height=30 /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 viewBox="0 0 50 50" preserveAspectRatio=none><rect wi)html"
        u8R"html(dth=20 height=30 /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 viewBox="0 0 50 50" preserveAspectRatio="xMinYMax sli)html"
        u8R"html(ce"><rect width=20 height=30 /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 viewBox="0 0 50 0"><rect width=20 height=30 /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 style="padding:3px 4px 5px 6px;border:2px solid"><rec)html"
        u8R"html(t width="50%" height="50%" /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<div style="zoom:2"><svg width=100 height=80><g transform="translate(5)"><rect)html"
        u8R"html( width="50%" height=20 stroke=red /></g></svg></div>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<div style="zoom:1.5"><svg width=100 height=80 viewBox="0 0 40 40"><rect width)html"
        u8R"html(="50%" height=2em stroke=red /></svg></div>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><svg x=10 y=20 width=30 height=40><rect width="50%" h)html"
        u8R"html(eight=10 /></svg><svg x=10 y=20 width=30 height=40 viewBox="0 0 10 10"><rect w)html"
        u8R"html(idth=5 height=5 /></svg><svg viewBox="0 0 10 0"><rect width=5 height=5 /></svg)html"
        u8R"html(></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><svg x=10 y=20 width=30 height=40 transform="rotate(2)html"
        u8R"html(0)"><rect width="50%" height=10 /></svg><svg width=0 height=10><rect width=5 h)html"
        u8R"html(eight=5 /></svg></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 viewBox="0 0 50 50"><svg x=5% y=10% width=50% height=)html"
        u8R"html(50% viewBox="0 0 10 20"><rect x=10% y=10% width=50% height=50% stroke=red stro)html"
        u8R"html(ke-width=10% /></svg><svg x=5 width=50%><circle cx=50% cy=50% r=10% /></svg></)html"
        u8R"html(svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 style="overflow:visible" viewBox="0 0 10 10"><rect x=)html"
        u8R"html(-5 y=-5 width=20 height=20 /></svg><svg width=100 height=80 style="box-sizing:)html"
        u8R"html(border-box;padding:10px;border:3px solid" viewBox="0 0 10 10"><rect width=100%)html"
        u8R"html( height=20 /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg style="height:0" width=30><rect width=50% height=50% /></svg><svg width=0)html"
        u8R"html( height=0><rect width=50% height=5 /></svg><svg viewBox="0 0 10 10" width=0 he)html"
        u8R"html(ight=20><rect width=50% height=5 /></svg>)html");
    }

    SECTION("what a use shows")
    {
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><defs><rect id=r width=5 height=6 stroke=red /><g><re)html"
        u8R"html(ct width=3 height=4 /></g></defs><use href=#r x=10 y=10 /><use href=#r x=10 y=)html"
        u8R"html(10 transform="scale(2)" /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><symbol id=s viewBox="0 0 10 10"><rect width=5 height)html"
        u8R"html(=5 /></symbol><use href=#s x=5 y=5 width=20 height=30 /><use href=#s /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><defs><svg id=n viewBox="0 0 10 10" width=10 height=1)html"
        u8R"html(0><rect width=5 height=5 /></svg></defs><use href=#n x=5 y=5 width=20 height=3)html"
        u8R"html(0 /><use href=#n /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><g id=g><rect width=5 height=6 /></g><use href=#g /><)html"
        u8R"html(use href=#missing /><use /><use id=u href=#u /><g id=h><use href=#h /></g></sv)html"
        u8R"html(g>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><g id=g><rect id=r width=5 height=6 /></g><use id=u h)html"
        u8R"html(ref=#r x=1 y=2 transform="translate(3)" /><use href=#u x=10 y=20 /><use href=#)html"
        u8R"html(g x=1em y=10% /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><symbol id=s><rect width=50% height=50% /></symbol><s)html"
        u8R"html(ymbol id=t viewBox="0 0 10 10" preserveAspectRatio=none><rect width=50% height)html"
        u8R"html(=50% /></symbol><use href=#s width=50 height=20 /><use href=#t width=50 height)html"
        u8R"html(=20 /><use href=#t width=50% /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><symbol id=s style="overflow:visible" viewBox="0 0 10)html"
        u8R"html( 10" refX=5><rect width=20 height=20 /></symbol><use href=#s width=50 height=2)html"
        u8R"html(0 style="width:30px" /></svg>)html");
    }

    SECTION("what isn't painted where it is")
    {
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><clipPath id=c><rect width=5 height=5 /></clipPath><m)html"
        u8R"html(ask id=m><circle r=5 /></mask><pattern id=p width=5 height=5><rect width=5 hei)html"
        u8R"html(ght=5 /></pattern><marker id=k><path d="M0 0h5" /></marker><linearGradient id=)html"
        u8R"html(l><stop offset=0 /></linearGradient><radialGradient id=d /><filter id=f><feFlo)html"
        u8R"html(od /></filter></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><g display=none><rect width=5 height=5 /></g><rect di)html"
        u8R"html(splay=none width=5 height=5 /><g visibility=hidden><rect width=5 height=6 /></)html"
        u8R"html(g></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><switch><g systemLanguage=xx><rect width=5 height=5 /)html"
        u8R"html(></g><g><rect width=6 height=6 /></g><g><rect width=7 height=7 /></g></switch>)html"
        u8R"html(</svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><a><rect width=5 height=5 /></a><title>x</title><desc)html"
        u8R"html(>y</desc><metadata>z</metadata><g>text</g></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><g><rect x=5 y=5 width=0 height=20 /></g><g><rect x=5)html"
        u8R"html(0 y=50 width=10 height=10 /><path /></g></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><style>#a { display: contents } #b { display: block })html"
        u8R"html( #c { display: inline }</style><g id=a><rect width=5 height=5 /></g><g id=b><r)html"
        u8R"html(ect width=5 height=5 /></g><g id=c><rect width=5 height=5 /></g></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect style="display:contents" x=5 y=5 width=10 heigh)html"
        u8R"html(t=20 /><rect style="display:inline" x=5 y=5 width=10 height=20 /><rect style=")html"
        u8R"html(display:block" x=5 y=5 width=10 height=20 /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><switch><g systemLanguage=xx><rect width=5 height=5 /)html"
        u8R"html(></g></switch><switch><rect systemLanguage=en width=5 height=5 /><rect width=6)html"
        u8R"html( height=6 /></switch><switch><title>a</title><rect width=7 height=7 /></switch)html"
        u8R"html(></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><foo><rect width=5 height=5 /></foo><g><foo /></g><vi)html"
        u8R"html(ew id=v /><script>x</script><animate /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><pattern id=p width=10 height=10 viewBox="0 0 5 5" pa)html"
        u8R"html(tternTransform="scale(2)"><rect width=50% height=5 /></pattern><defs transform)html"
        u8R"html(="scale(3)"><g transform="scale(2)"><rect width=50% height=5 /></g></defs></sv)html"
        u8R"html(g>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><g><rect x=5 y=5 width=10 height=20 /><g display=none)html"
        u8R"html(><rect width=100 height=100 /></g><defs><rect width=100 height=100 /></defs><g)html"
        u8R"html(><g /></g><svg x=50 y=50 width=20 height=20><rect x=-10 width=5 height=5 /></s)html"
        u8R"html(vg></g></svg>)html");
    }

    SECTION("shapes")
    {
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=10 y=5 width=20 height=30 /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><ellipse cx=20 cy=30 rx=10 ry=5 stroke=red /><ellipse)html"
        u8R"html( cx=20 cy=30 rx=10 stroke=red /><ellipse cx=20 cy=30 ry=10 stroke=red /><ellip)html"
        u8R"html(se cx=20 cy=30 stroke=red /><circle r=0 stroke=red /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><line x1=5 y1=6 x2=50 y2=40 stroke=red stroke-width=6)html"
        u8R"html( /><line x1=5 y1=6 x2=5 y2=6 stroke=red stroke-width=6 stroke-linecap=round />)html"
        u8R"html(<line x1=5 y1=6 x2=5 y2=60 stroke-linecap=square stroke=red /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><polyline points="5,5 20,40 50,10" stroke=red stroke-)html"
        u8R"html(width=5 /><polygon points="5,5 20,40 50,10" stroke=red stroke-width=5 /><polyg)html"
        u8R"html(on points="5,5 20,40 50,10" stroke=red stroke-width=5 stroke-linejoin=round />)html"
        u8R"html(</svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><path d="M5 5L20 40Q30 50 50 10Z" stroke=red stroke-w)html"
        u8R"html(idth=3 /><path d="M5 5C 20 40 30 50 50 10" /><path d="" stroke=red /><path str)html"
        u8R"html(oke=red /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=5 y=5 width=40 height=30 rx=5 stroke=red /><r)html"
        u8R"html(ect x=5 y=5 width=40 height=30 rx=5 ry=10 /><rect x=5 y=5 width=40 height=30 r)html"
        u8R"html(y=100 /><rect width=0 height=5 stroke=red /><rect height=5 stroke=red /><rect )html"
        u8R"html(width=20 height=0 stroke=red /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><polygon points="5,5 5" /><polyline points="5,5" stro)html"
        u8R"html(ke=red stroke-width=5 stroke-linecap=round /><polygon points="5,5 7,7,q" /></s)html"
        u8R"html(vg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><path style="d:path('M5 5L20 30L40 5z')" stroke=red /)html"
        u8R"html(><path d="M0 0h5" style="d:none" stroke=red /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=5 y=5 width=30 height=20 rx=50% ry=10% /><rec)html"
        u8R"html(t x=5 y=5 width=30 height=20 rx=-5 /><circle cx=20 cy=20 r=10% /><ellipse cx=2)html"
        u8R"html(0 cy=20 rx=10% ry=10% /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><path d="M5 5 A 10 20 30 1 0 40 40 S 20 20 5 60 T 80 )html"
        u8R"html(5 V 20 H 3 Z M 60 60 L 70 70" stroke=red stroke-width=3 stroke-linejoin=bevel )html"
        u8R"html(/></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><path d="M5 5 L" stroke=red /><path d="M5 5 L 10 10 Q)html"
        u8R"html(" stroke=red /><path d="L 10 10" stroke=red /><path d="M nan" stroke=red /></s)html"
        u8R"html(vg>)html");
    }

    SECTION("strokes")
    {
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><path d="M10 10h0M20 20z" stroke=red stroke-width=8 s)html"
        u8R"html(troke-linecap=round /><path d="M10 10h0M20 20z" stroke=red stroke-width=8 stro)html"
        u8R"html(ke-linecap=square /><path d="M10 10h0" stroke=red stroke-width=8 /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=5 y=5 width=40 height=30 stroke=red stroke-da)html"
        u8R"html(sharray="5 3" stroke-dashoffset=2 /><rect x=5 y=5 width=40 height=30 stroke=re)html"
        u8R"html(d stroke-dasharray="5%" /><circle cx=30 cy=30 r=20 stroke=red stroke-dasharray)html"
        u8R"html(="5 3 1" stroke-width=7 /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=5 y=5 width=20 height=10 stroke=red stroke-wi)html"
        u8R"html(dth=2 vector-effect=non-scaling-stroke transform="scale(2 3)" /><path d="M5 5L)html"
        u8R"html(20 10" stroke=red stroke-width=4 vector-effect=non-scaling-stroke transform="s)html"
        u8R"html(cale(2)" /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 viewBox="0 0 50 40"><g transform="scale(2)"><circle c)html"
        u8R"html(x=5 cy=5 r=4 stroke=red stroke-width=2 vector-effect=non-scaling-stroke /></g>)html"
        u8R"html(</svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><g transform="scale(0)"><rect x=5 y=5 width=10 height)html"
        u8R"html(=20 stroke=red vector-effect=non-scaling-stroke /></g><rect x=5 y=5 width=10 h)html"
        u8R"html(eight=20 stroke=red vector-effect=non-scaling-stroke transform="scale(0 1)" />)html"
        u8R"html(</svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=5 y=5 width=10 height=20 stroke=red stroke-wi)html"
        u8R"html(dth=0 /><rect x=5 y=5 width=10 height=20 stroke=none stroke-width=5 /><rect x=)html"
        u8R"html(5 y=5 width=10 height=20 stroke=red stroke-opacity=0 stroke-width=6 /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><g transform="skewX(20)"><polygon points="5,5 20,40 5)html"
        u8R"html(0,10" stroke=red stroke-width=5 stroke-miterlimit=1 /><polyline points="5,5 6,)html"
        u8R"html(40 7,5" stroke=red stroke-width=5 stroke-miterlimit=20 /></g></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<div style="zoom:2"><svg width=100 height=80><rect x=5 y=5 width=10 height=20 )html"
        u8R"html(stroke=red vector-effect=non-scaling-stroke transform="scale(2)" /></svg></div)html"
        u8R"html(>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><path d="M5 5h50" pathLength=10 stroke=red stroke-das)html"
        u8R"html(harray=1 /><rect x=5 y=5 width=10 height=20 pathLength=10 stroke=red stroke-da)html"
        u8R"html(sharray=1 stroke-dashoffset=5% /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><path d="M5 5 L 30 5 L 5 6" stroke=red stroke-width=6)html"
        u8R"html( stroke-miterlimit=100 /><path d="M5 5 L 30 5 L 5 6" stroke=red stroke-width=6)html"
        u8R"html( stroke-linecap=square /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 stroke=red stroke-width=4 stroke-linecap=round><path )html"
        u8R"html(d="M10 10L10 10" /><path d="M10 10C10 10 10 10 10 10" /><path d="M5 5L20 20M30)html"
        u8R"html( 30z" /><path d="M30 30m1 1h0" /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><line x1=10% y1=10% x2=90% y2=90% stroke=red stroke-w)html"
        u8R"html(idth=2% /><line x1=10 x2=90 y1=5 y2=5 stroke=red stroke-width=6 vector-effect=)html"
        u8R"html(non-scaling-stroke transform="scale(2 1)" /><line stroke=red stroke-width=6 st)html"
        u8R"html(roke-linecap=square /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=5 y=5 width=10 height=20 fill=none stroke=non)html"
        u8R"html(e /><rect x=5 y=5 width=10 height=20 fill=none stroke="url(#x)" stroke-width=5)html"
        u8R"html( /><rect x=5 y=5 width=10 height=20 stroke="url(#x) blue" stroke-width=5 /><re)html"
        u8R"html(ct x=5 y=5 width=10 height=20 stroke="url(#x) none" stroke-width=5 /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=5 y=5 width=1e9 height=20 stroke=red /><g tra)html"
        u8R"html(nsform="scale(1e-9)"><rect x=5 y=5 width=1e9 height=20 stroke=red /></g></svg>)html");
    }

    SECTION("transforms")
    {
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><style>rect { x: 5px; width: calc(10% + 3px); height:)html"
        u8R"html( 1em; transform: rotate(10deg); transform-box: fill-box; transform-origin: cen)html"
        u8R"html(ter }</style><rect stroke=red /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=5 y=5 width=10 height=20 style="transform:sca)html"
        u8R"html(le(2);transform-origin:50% 50%" /><rect x=5 y=5 width=10 height=20 style="tran)html"
        u8R"html(sform:translate(50%,10%);transform-box:fill-box" /><rect x=5 y=5 width=10 heig)html"
        u8R"html(ht=20 stroke=red stroke-width=4 style="transform:translate(50%,10%);transform-)html"
        u8R"html(box:stroke-box" /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=5 y=5 width=10 height=20 style="translate:5px)html"
        u8R"html( 6px" /><rect x=5 y=5 width=10 height=20 style="rotate:20deg;scale:2" /><g sty)html"
        u8R"html(le="scale:2;transform:translate(3px)"><rect x=5 y=5 width=10 height=20 /></g><)html"
        u8R"html(/svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 viewBox="10 20 50 50"><g style="transform:rotate(45de)html"
        u8R"html(g);transform-origin:center"><rect x=5 y=5 width=10 height=20 /></g></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<div style="zoom:2"><svg width=100 height=80><rect x=5 y=5 width=10 height=20 )html"
        u8R"html(stroke=red style="transform:translate(10px,20px);transform-origin:5px 5px;rota)html"
        u8R"html(te:10deg" /><rect x=5 y=5 width=10 height=20 stroke=red style="transform:rotat)html"
        u8R"html(e(10deg);transform-origin:50% 50%;transform-box:fill-box" /></svg></div>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=5 y=5 width=30 height=20 style="offset-path:p)html"
        u8R"html(ath('M0 0L50 50');offset-distance:50%" /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=5 y=5 width=30 height=20 style="transform:rot)html"
        u8R"html(ateY(30deg)" /><rect x=5 y=5 width=30 height=20 style="transform:perspective(1)html"
        u8R"html(00px) rotateX(30deg)" /><g style="perspective:100px"><rect x=5 y=5 width=30 he)html"
        u8R"html(ight=20 style="transform:rotateX(30deg)" /></g></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><g transform="matrix(1 2 3 4 5 6)"><g transform="rota)html"
        u8R"html(te(90 10 10)"><polygon points="0,0 10,0 10,20" stroke=red /></g></g></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><rect x=10 y=10 width=20 height=20 stroke=red stroke-)html"
        u8R"html(width=4 style="transform-box:border-box;transform-origin:0 0;transform:scale(2)html"
        u8R"html()" /><rect x=10 y=10 width=20 height=20 stroke=red stroke-width=4 style="trans)html"
        u8R"html(form-box:content-box;transform-origin:0 0;transform:scale(2)" /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 viewBox="5 5 20 20"><rect x=10 y=10 width=20 height=2)html"
        u8R"html(0 style="transform-origin:50% 50%;transform:scale(2)" /><svg viewBox="5 5 40 4)html"
        u8R"html(0"><rect x=10 y=10 width=20 height=20 style="transform-origin:50% 50%;transfor)html"
        u8R"html(m:scale(2)" /></svg></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><g transform="translate(5 5)" style="transform-box:fi)html"
        u8R"html(ll-box;transform-origin:center;scale:2"><rect x=10 y=10 width=20 height=20 /><)html"
        u8R"html(circle r=5 /></g><svg x=5 y=5 width=20 height=20 style="rotate:45deg"><rect wi)html"
        u8R"html(dth=5 height=5 /></svg></svg>)html");
    }

    SECTION("lengths and zoom")
    {
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 style="font-size:20px"><rect x=1em y=1ex width=1rem h)html"
        u8R"html(eight=1vw stroke=red stroke-width=0.1em /><line x2=1in y2=1cm stroke=red strok)html"
        u8R"html(e-width="5%" /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><g style="zoom:2"><rect x=5 y=5 width=10 height=20 st)html"
        u8R"html(roke=red /></g><rect style="zoom:2" x=5 y=5 width=10 height=1em stroke=red /><)html"
        u8R"html(/svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<div style="font-size:10px"><svg width=100 height=80 style="font-size:2em"><g )html"
        u8R"html(style="font-size:50%"><rect width=1em height=1ex x=1ch /><rect width=1rem heig)html"
        u8R"html(ht=1vh x=1vmin y=1lh /></g></svg></div>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=33.3 height=20.7 style="margin-left:0.4px"><rect width=100% height=)html"
        u8R"html(100% /></svg><svg width=33.3 height=20.7 viewBox="0 0 10 10" style="padding:0.)html"
        u8R"html(3px"><rect width=100% height=100% /></svg>)html");
    }

    SECTION("svgs in other layouts")
    {
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg style="width:auto" viewBox="0 0 20 10"><rect width="100%" height="100%" /)html"
        u8R"html(></svg><div style="writing-mode:vertical-rl"><svg width=30 height=40 style="pa)html"
        u8R"html(dding-left:5px"><rect width="100%" height=10 /></svg></div>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80 style="direction:rtl;writing-mode:vertical-rl"><rect )html"
        u8R"html(x=5 y=5 width=10 height=50% /></svg><svg dir=rtl style="padding:1px 2px 3px 4p)html"
        u8R"html(x" width=30 height=20><rect width=5 height=5 /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<p>a<svg width=20 height=20><rect width=5 height=5 /></svg>b<svg width=20 heig)html"
        u8R"html(ht=20 style="position:absolute"><rect width=50% height=5 /></svg></p><div styl)html"
        u8R"html(e="columns:2"><svg width=20 height=20><rect width=5 height=5 /></svg></div>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<table><tr><td><svg width=20 height=20><rect width=50% height=5 /></svg></tabl)html"
        u8R"html(e><ul><li><svg width=20 height=20><rect width=50% height=5 /></svg></ul><div s)html"
        u8R"html(tyle="display:flex"><svg style="flex:1" height=20><rect width=50% height=5 /><)html"
        u8R"html(/svg></div><div style="display:grid"><svg height=20><rect width=50% height=5 /)html"
        u8R"html(></svg></div>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<div style="float:left;width:50px"><svg viewBox="0 0 10 5"><rect width=50% hei)html"
        u8R"html(ght=5 /></svg></div><div style="position:relative;transform:rotate(10deg)"><sv)html"
        u8R"html(g width=20 height=20><rect width=50% height=5 /></svg></div>)html");
    }
  }

  TEST_CASE("SVGLayout: where the render tree is wrong", "[Layout][SVGLayout]")
  {
    SECTION("an svg with only a ratio is as wide as its grid area")
    {
      CHECK(SVGFragmentDump(
              u8R"html(<div style="display:grid;grid-template-columns:100px 1fr;width:300px"><svg vie)html"
              u8R"html(wBox="0 0 40 20"></svg></div>)html")
            == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x50
    body at (0,0) size 800x50
      div at (0,0) size 300x50
        svg at (0,0) size 100x50
)");
    }

    SECTION("a replaced table part is inline")
    {
      CHECK(SVGFragmentDump(
              u8R"html(x<svg style="display:table-cell" width=20 height=20></svg><img style="display:)html"
              u8R"html(table-row" alt=y>)html")
            == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x22
    body at (0,0) size 800x22
      line at (0,0) size 800x22
        "x" at (0,12) size 10x10
        svg at (10,0) size 20x20
        img at (30,6) size 14x14
      svg at (10,0) size 20x20
      img at (30,6) size 14x14
)");
    }

    SECTION("a minimum height doesn't replace a natural width")
    {
      CHECK(
        SVGFragmentDump(u8R"html(<svg viewBox="0 0 40 20" style="display:block;min-height:50px"></svg>)html")
        == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x400
    body at (0,0) size 800x400
      svg at (0,0) size 800x400
)");
    }

    SECTION("the dots of a non-scaling stroke don't scale")
    {
      CHECK(
        SVGContentDump(
          u8R"html(<svg width=100 height=80><path d="M10 10h0M30 30h0" stroke=red stroke-width=8 )html"
          u8R"html(stroke-linecap=round transform="scale(2 1)" vector-effect=non-scaling-stroke /)html"
          u8R"html(></svg>)html")
        == R"(svg [1.000 0.000 0.000 1.000 0.000 0.000] (20.000,10.000 40.000x20.000) (16.000,6.000 48.000x28.000)
  path [2.000 0.000 0.000 1.000 0.000 0.000] (10.000,10.000 20.000x20.000) (8.000,6.000 24.000x28.000)
)");
    }
  }
}
