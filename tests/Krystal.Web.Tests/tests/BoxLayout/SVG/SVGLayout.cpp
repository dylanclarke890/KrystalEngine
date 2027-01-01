#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/SVGFixture.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Loader/SVGImageFiles.hpp"
#include "Krystal.Web.Tests/Loader/TestLoader.hpp"
#include "Krystal.Web.Tests/SVG/AnimationTestUtils.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGResource.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGTextFragment.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGRoot.hpp"
#include "Krystal.Web/SVG/Elements/SVGClipPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGForeignObjectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGStopElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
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
      // A clip path's transform goes with its content; its renderer has none.
      const auto &element = Downcast<SVGElement>(*tree.GeneratingElement(*fragment.GeneratingBox));
      auto &node = nodes.emplace_back(
        element, depth, Is<SVGClipPathElement>(element) ? AffineTransform {} : fragment.Transform);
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
      if (renderer.IsLegacyRenderSVGForeignObject())
      {
        // Its position is in its renderer's transform. What's in it is compared as boxes.
        const auto &element = Downcast<SVGForeignObjectElement>(Downcast<SVGElement>(*renderer.GetElement()));
        auto lengths = svg::LengthContext(&element);
        auto location = PointF(element.X().Value(lengths), element.Y().Value(lengths));
        node.Transform.Translate(-location.X(), -location.Y());
        node.ObjectBoundingBox.SetLocation(location);
        node.StrokeBoundingBox.SetLocation(location);
        return;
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

  namespace
  {
    KRYS_NODISCARD std::string SVGRectText(const RectF &rect) noexcept
    {
      return std::format("{:g},{:g} {:g}x{:g}", rect.X(), rect.Y(), rect.Width(), rect.Height());
    }

    /// @brief The rectangle of the `<image>` @p fragment, where what it shows is put, and how large that's
    /// laid out if it's an SVG image.
    KRYS_NODISCARD std::string SVGImageText(const SVGFragment &fragment) noexcept
    {
      auto text = SVGRectText(fragment.Viewport);
      if (const auto *image = fragment.Image.get())
      {
        text += " shows " + SVGRectText(image->Rect);
        if (image->Image->IsSVGImage())
        {
          text += std::format(" as {:g}x{:g}", image->ContainerSize.Width(), image->ContainerSize.Height());
        }
      }
      return text;
    }

    struct SVGImageCase
    {
      utf8_stringview Attributes;
      std::string_view Expected;
    };

    /// @brief Lays out an `<image>` with the attributes of each of @p cases in a 200x100 `<svg>`, and checks
    /// what SVGImageText() says of it.
    void CheckSVGImages(std::initializer_list<SVGImageCase> cases) noexcept
    {
      auto body = utf8_string(u8"<svg width=200 height=100>");
      auto idOf = [](size_t index)
      {
        return utf8_string(1, static_cast<char8>(u8'a' + index / 26))
               + static_cast<char8>(u8'a' + index % 26);
      };
      for (size_t i = 0; i < cases.size(); ++i)
      {
        body += u8"<image id=" + idOf(i) + u8" ";
        body += cases.begin()[i].Attributes;
        body += u8" />";
      }
      auto page = web::tests::SVGImagesPage(krys::move(body));
      auto svg = SVGFixture(*page.Page->Document);
      for (size_t i = 0; i < cases.size(); ++i)
      {
        INFO(css::tests::ToNarrow(cases.begin()[i].Attributes));
        CHECK(SVGImageText(svg[idOf(i)]) == cases.begin()[i].Expected);
      }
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
        u8R"html(<svg width=0 height=20></svg><svg width=20 height=0></svg><svg viewBox="0 0 0 10">)html"
        u8R"html(</svg>)html");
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
        u8R"html(0" style="position:absolute;left:20px;width:50%"></svg><svg style="position:absolute;top)html"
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
        u8R"html(<svg width=100 height=80><svg x=10 y=20 width=30 height=40>)html"
        u8R"html(<rect width="50%" height=10 /></svg><svg width=0 height=10><rect width=5 h)html"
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
        u8R"html( 10" refX=5><rect width=20 height=20 /></symbol><use href=#s width=50 height=20 />)html"
        u8R"html(</svg>)html");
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
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><marker id=m markerWidth=5 markerHeight=5><rect width)html"
        u8R"html(=5 height=5 /></marker><marker id=n viewBox="0 0 10 10" orient=auto refX=5><re)html"
        u8R"html(ct width=5 height=5 /></marker><mask id=k x=0 y=0 width=1 height=1 maskUnits=u)html"
        u8R"html(serSpaceOnUse><rect width=50% height=5 /></mask><clipPath id=c clipPathUnits=o)html"
        u8R"html(bjectBoundingBox transform="scale(2)"><rect width=.5 height=.5 transform="tran)html"
        u8R"html(slate(1)" /></clipPath></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=300 height=200><linearGradient id=g><stop offset=0 stop-color=red /)html"
        u8R"html(><stop offset=1 stop-color=blue /></linearGradient><pattern id=in width=4 heig)html"
        u8R"html(ht=4 patternUnits=userSpaceOnUse><rect width=2 height=2 fill=black /></pattern)html"
        u8R"html(><pattern id=a width=40 height=40 patternUnits=userSpaceOnUse><rect width=30 h)html"
        u8R"html(eight=30 fill=url(#g) /><circle cx=15 cy=15 r=10 fill=url(#in) /></pattern><re)html"
        u8R"html(ct x=10 y=10 width=280 height=180 fill=url(#a) /></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=300 height=200><symbol id=s viewBox="0 0 50 50"><linearGradient id=)html"
        u8R"html(a><stop offset=0 stop-color=currentColor /><stop offset=1 stop-color=blue /></)html"
        u8R"html(linearGradient><rect width=50 height=50 fill=url(#a) /></symbol><g id=g><patte)html"
        u8R"html(rn id=p width=10 height=10 patternUnits=userSpaceOnUse><rect width=5 height=5 )html"
        u8R"html(fill=green /></pattern><rect width=40 height=40 fill=url(#p) /></g><use href=#)html"
        u8R"html(s x=60 width=50 height=80 style="color:red" /><use href=#g x=150 y=20 /></svg>)html");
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
      // Their boxes are as if they had no dashes.
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=100 height=80><path d="M10 10h60v40" stroke=red stroke-width=4 stro)html"
        u8R"html(ke-dasharray="3 100" /><line x1=20 y1=60 x2=80 y2=60 stroke=red stroke-width=6)html"
        u8R"html( stroke-dasharray="1 200" vector-effect=non-scaling-stroke transform="scale(.5)html"
        u8R"html()" /></svg>)html");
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
        u8R"html(circle r=5 /></g><svg x=5 y=5 width=20 height=20><rect wi)html"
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

    SECTION("an inner svg is transformed")
    {
      auto svg = SVGFixture(
        u8R"html(<svg width=100 height=80><svg id=scaled x=10 y=20 width=30 height=40 viewBox="0 0 15 20" )html"
        u8R"html(transform="translate(5 6) scale(2)"></svg><svg id=turned width=20 height=20 )html"
        u8R"html(style="rotate:90deg;transform-origin:50% 50%"></svg></svg>)html");
      CHECK(svg[u8"scaled"].Transform.MapPoint(PointF(0, 0)) == PointF(25, 46));
      CHECK(svg[u8"scaled"].Transform.MapPoint(PointF(1, 1)) == PointF(29, 50));
      // Its reference box is the viewport it's in.
      auto corner = svg[u8"turned"].Transform.MapPoint(PointF(0, 0));
      CHECK(corner.X() == Catch::Approx(90));
      CHECK(corner.Y() == Catch::Approx(-10));
    }

    SECTION("a height of 0 is a natural height")
    {
      CHECK(SVGFragmentDump(
              u8R"html(<svg width=20 height=0 style="display:block;width:auto;height:auto"></svg>)html")
            == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x0
    body at (0,0) size 800x0
      svg at (0,0) size 20x0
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

    SECTION("markers aren't part of a stroke's bounds")
    {
      // @see https://svgwg.org/svg2-draft/coords.html#TermStrokeBoundingBox
      CHECK(
        SVGContentDump(
          u8R"html(<svg width=100 height=80><marker id=m markerWidth=10 markerHeight=10 refX=5 re)html"
          u8R"html(fY=5><rect width=10 height=10 /></marker><path d="M20 20h40v40" fill=none stro)html"
          u8R"html(ke=red stroke-width=2 marker-start=url(#m) marker-end=url(#m) /></svg>)html")
        == R"(svg [1.000 0.000 0.000 1.000 0.000 0.000] (20.000,20.000 40.000x40.000) (20.000,19.000 41.000x41.000)
  marker#m [1.000 0.000 0.000 1.000 0.000 0.000] (0.000,0.000 0.000x0.000) (0.000,0.000 0.000x0.000)
    rect [1.000 0.000 0.000 1.000 0.000 0.000] (0.000,0.000 10.000x10.000) (0.000,0.000 10.000x10.000)
  path [1.000 0.000 0.000 1.000 0.000 0.000] (20.000,20.000 40.000x40.000) (20.000,19.000 41.000x41.000)
)");
    }
  }

  TEST_CASE("SVGLayout: references", "[Layout][SVGLayout][svg:processingURL]")
  {
    SECTION("to gradients, patterns and markers")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><linearGradient id=linear /><radialGradient id=radial /><pattern id=p /><)html"
        u8R"html(marker id=m /><marker id=n /><path id=all d="M0 0h10v10" fill=url(#linear) str)html"
        u8R"html(oke=url(#radial) marker-start=url(#m) marker-mid=url(#n) marker-end=url(#m) />)html"
        u8R"html(<rect id=pattern width=5 height=5 fill="url(#p) red" stroke=url(#p) /><g fill=)html"
        u8R"html(url(#linear)><rect id=inherited width=5 height=5 /></g><path id=wrong d="M0 0h)html"
        u8R"html(10v10" fill=url(#m) stroke=url(#all) marker-start=url(#linear) marker-end=url()html"
        u8R"html(#p) /><circle id=circle r=5 marker-start=url(#m) marker-mid=url(#m) marker-end)html"
        u8R"html(=url(#m) /><rect id=missing width=5 height=5 fill=url(#none) stroke=red /></sv)html"
        u8R"html(g>)html");
      CHECK(svg.ReferencesOf(u8"all") == "fill=linear stroke=radial start=m mid=n end=m");
      CHECK(svg.ReferencesOf(u8"pattern") == "fill=p stroke=p");
      CHECK(svg.ReferencesOf(u8"inherited") == "fill=linear");
      // Only to what they can use, on what can have them.
      CHECK(svg.ReferencesOf(u8"wrong") == "");
      CHECK(svg.ReferencesOf(u8"circle") == "");
      CHECK(svg.ReferencesOf(u8"missing") == "");
    }

    SECTION("in other svgs, and in what uses show")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><rect id=earlier width=5 height=5 fill=url(#later) /></svg><div><svg><lin)html"
        u8R"html(earGradient id=later /></svg></div><svg><symbol id=s><linearGradient id=local )html"
        u8R"html(/><rect id=used width=5 height=5 fill=url(#local) /></symbol><use id=use href=)html"
        u8R"html(#s /></svg>)html");
      CHECK(svg.ReferencesOf(u8"earlier") == "fill=later");
      // What a use shows, which has no gradients in it, refers to what the original does.
      const auto &used = svg[u8"use"].Children[0].Children[0];
      REQUIRE(used.References);
      CHECK(used.References->Fill == svg[u8"used"].References->Fill);
      CHECK(used.References->Fill == &svg[u8"local"]);
    }

    SECTION("to elements that aren't displayed")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><defs style="display:none"><linearGradient id=inDefs /></defs><g display=)html"
        u8R"html(none><pattern id=inGroup /></g><marker id=marker style="display:none" /><linea)html"
        u8R"html(rGradient id=gradient display=none /><symbol display=none><pattern id=pattern )html"
        u8R"html(display=none /></symbol><path id=x d="M0 0h10" fill=url(#inDefs) stroke=url(#i)html"
        u8R"html(nGroup) marker-start=url(#marker) /><rect id=y width=5 height=5 fill=url(#grad)html"
        u8R"html(ient) stroke=url(#pattern) /><rect id=z width=5 height=5 fill=url(#inSvg) stro)html"
        u8R"html(ke=url(#inA) /><a display=none><pattern id=inA /></a></svg><svg style="display)html"
        u8R"html(:none"><linearGradient id=inSvg /></svg>)html");
      CHECK(svg.ReferencesOf(u8"x") == "fill=inDefs stroke=inGroup start=marker");
      CHECK(svg.ReferencesOf(u8"y") == "fill=gradient stroke=pattern");
      // What isn't displayed has no boxes in it, other than groups.
      CHECK(svg.ReferencesOf(u8"z") == "");
    }

    SECTION("patterns' content")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><pattern id=own><rect width=5 height=5 /></pattern><pattern id=described )html"
        u8R"html(href=#own><title>x</title></pattern><pattern id=indirect href=#described /><pa)html"
        u8R"html(ttern id=replaced href=#own><g /></pattern><pattern id=none /><pattern id=loop)html"
        u8R"html( href=#pool /><pattern id=pool href=#loop /></svg>)html");
      CHECK(svg.ReferencesOf(u8"own") == "content=own");
      CHECK(svg.ReferencesOf(u8"described") == "content=own");
      CHECK(svg.ReferencesOf(u8"indirect") == "content=own");
      CHECK(svg.ReferencesOf(u8"replaced") == "content=replaced");
      CHECK(svg.ReferencesOf(u8"none") == "");
      CHECK(svg.ReferencesOf(u8"loop") == "");
    }

    SECTION("to clip paths and masks")
    {
      auto svg = SVGFixture(
        u8R"html(<svg id=svg clip-path=url(#c) mask=url(#m)><clipPath id=c /><mask id=m /><g id)html"
        u8R"html(=g clip-path=url(#c) mask=url(#m) /><rect id=shape width=5 height=5 fill=red c)html"
        u8R"html(lip-path=url(#c) /><use id=use href=#shape clip-path=url(#c) /><clipPath id=cl)html"
        u8R"html(ipped clip-path=url(#c) mask=url(#m) /><linearGradient id=gradient clip-path=u)html"
        u8R"html(rl(#c) /><rect id=wrong width=5 height=5 clip-path=url(#m) mask=url(#c) /><rec)html"
        u8R"html(t id=missing width=5 height=5 clip-path=url(#none) mask=url(#none) /><rect id=)html"
        u8R"html(layers width=5 height=5 style="mask:url(#c),url(#m),linear-gradient(red,red),u)html"
        u8R"html(rl(#none),url(x.png)" /><rect id=images width=5 height=5 style="mask:linear-gr)html"
        u8R"html(adient(red,red),url(x.png)" /></svg><div id=div style="clip-path:url(#c);mask:)html"
        u8R"html(url(#m)"><span id=span style="mask:url(#m),url(#m)">x</span></div><p id=plain )html"
        u8R"html(style="clip-path:circle(5px);mask:linear-gradient(red,red)">x</p>)html");
      CHECK(svg.ReferencesOf(u8"g") == "clip=c mask=m");
      CHECK(svg.ReferencesOf(u8"shape") == "clip=c");
      CHECK(svg.ReferencesOf(u8"use") == "clip=c");
      CHECK(svg.ReferencesOf(u8"clipped") == "clip=c mask=m");
      // Only to what they can use. A mask layer that isn't one still is a layer.
      CHECK(svg.ReferencesOf(u8"wrong") == "mask=none");
      CHECK(svg.ReferencesOf(u8"missing") == "mask=none");
      CHECK(svg.ReferencesOf(u8"layers") == "mask=none mask=m mask=none mask=none mask=none");
      CHECK(svg.ReferencesOf(u8"images") == "");
      // What isn't an SVG element's box has them beside the fragments, as does an outermost svg.
      CHECK(svg.ReferencesOf(u8"svg") == "");
      CHECK(svg.BoxEffectsOf(u8"svg") == "clip=c mask=m");
      CHECK(svg.BoxEffectsOf(u8"div") == "clip=c mask=m");
      CHECK(svg.BoxEffectsOf(u8"span") == "mask=m mask=m");
      CHECK(svg.BoxEffectsOf(u8"plain") == "");
      CHECK(svg.BoxEffectsOf(u8"g") == "");
    }

    SECTION("that lead back to themselves")
    {
      // @see https://svgwg.org/svg2-draft/linking.html#TermInvalidReference
      auto svg = SVGFixture(
        u8R"html(<svg><pattern id=ok><rect width=5 height=5 /></pattern><pattern id=a><rect id=)html"
        u8R"html(inA width=5 height=5 fill=url(#a) /></pattern><rect id=toA width=5 height=5 fi)html"
        u8R"html(ll=url(#a) /><pattern id=b><rect id=inB width=5 height=5 fill=url(#c) stroke=u)html"
        u8R"html(rl(#ok) /></pattern><pattern id=c><g><rect id=inC width=5 height=5 stroke=url()html"
        u8R"html(#b) /></g></pattern><pattern id=d><rect id=inD width=5 height=5 fill=url(#b) /)html"
        u8R"html(></pattern><pattern id=e href=#f /><pattern id=f><rect id=inE width=5 height=5)html"
        u8R"html( fill=url(#e) /></pattern><marker id=m><path id=inM d="M0 0h5v5" stroke=url(#o)html"
        u8R"html(k) marker-start=url(#m) marker-mid=url(#n) marker-end=url(#o) /></marker><mark)html"
        u8R"html(er id=n><path id=inN d="M0 0h5v5" marker-end=url(#n) /></marker><marker id=o><)html"
        u8R"html(rect id=inO width=5 height=5 fill=url(#q) /></marker><pattern id=q><path id=in)html"
        u8R"html(Q d="M0 0h5" marker-end=url(#m) /></pattern><pattern id=h><defs><rect id=inDef)html"
        u8R"html(s width=5 height=5 fill=url(#h) /></defs><rect id=inH width=5 height=5 fill=ur)html"
        u8R"html(l(#ok) /></pattern><pattern id=g><pattern id=k><rect id=inK width=5 height=5 f)html"
        u8R"html(ill=url(#g) /></pattern><rect id=inG width=5 height=5 fill=url(#k) /></pattern)html"
        u8R"html(></svg>)html");
      CHECK(svg.ReferencesOf(u8"inA") == "");
      CHECK(svg.ReferencesOf(u8"toA") == "fill=a");
      // Two patterns that draw each other, and one that draws one of them.
      CHECK(svg.ReferencesOf(u8"inB") == "stroke=ok");
      CHECK(svg.ReferencesOf(u8"inC") == "");
      CHECK(svg.ReferencesOf(u8"inD") == "fill=b");
      // By way of a template's content.
      CHECK(svg.ReferencesOf(u8"inE") == "");
      // By way of a marker.
      CHECK(svg.ReferencesOf(u8"inM") == "stroke=ok mid=n");
      CHECK(svg.ReferencesOf(u8"inN") == "");
      CHECK(svg.ReferencesOf(u8"inQ") == "");
      // What's in it but isn't drawn there doesn't count.
      CHECK(svg.ReferencesOf(u8"inDefs") == "fill=h");
      CHECK(svg.ReferencesOf(u8"inH") == "fill=ok");
      CHECK(svg.ReferencesOf(u8"inG") == "");
    }

    SECTION("to clip paths and masks that lead back to themselves")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><clipPath id=a clip-path=url(#a) /><clipPath id=b clip-path=url(#c) /><cl)html"
        u8R"html(ipPath id=c clip-path=url(#b) /><clipPath id=d><rect id=inD width=5 height=5 c)html"
        u8R"html(lip-path=url(#d) /></clipPath><mask id=m><rect id=inM width=5 height=5 mask=ur)html"
        u8R"html(l(#m) /></mask><mask id=n><g id=inN clip-path=url(#e) /></mask><clipPath id=e>)html"
        u8R"html(<rect id=inE width=5 height=5 mask=url(#n) fill=url(#p) /></clipPath><pattern )html"
        u8R"html(id=p><rect id=inP width=5 height=5 clip-path=url(#e) /></pattern><g id=outer c)html"
        u8R"html(lip-path=url(#a) mask=url(#m) /></svg>)html");
      CHECK(svg.ReferencesOf(u8"a") == "");
      CHECK(svg.ReferencesOf(u8"b") == "");
      CHECK(svg.ReferencesOf(u8"c") == "");
      CHECK(svg.ReferencesOf(u8"inD") == "");
      CHECK(svg.ReferencesOf(u8"inM") == "mask=none");
      // By way of another's content.
      CHECK(svg.ReferencesOf(u8"inN") == "");
      CHECK(svg.ReferencesOf(u8"inE") == "mask=none");
      CHECK(svg.ReferencesOf(u8"inP") == "");
      CHECK(svg.ReferencesOf(u8"outer") == "clip=a mask=m");
    }
  }

  TEST_CASE("SVGLayout: references to filters",
            "[Layout][SVGLayout][filter-effects:FilterProperty][filter-effects:feImageElement]")
  {
    SECTION("from elements and boxes")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><filter id=f /><filter id=g /><rect id=r filter=url(#f) /><rect id=both s)html"
        u8R"html(tyle="filter:url(#f) blur(1px) url(#g)" /><rect id=missing style="filter:url(#)html"
        u8R"html(none) url(#r) url(#g)" /><rect id=functions style="filter:blur(1px)" /></svg><)html"
        u8R"html(div id=box style="filter:url(#g)"></div><svg id=outer style="filter:url(#f)"><)html"
        u8R"html(/svg>)html");
      CHECK(svg.ReferencesOf(u8"r") == "filter=f");
      CHECK(svg.ReferencesOf(u8"both") == "filter=f filter=g");
      CHECK(svg.ReferencesOf(u8"missing") == "filter=none filter=none filter=g");
      CHECK(svg.ReferencesOf(u8"functions") == "");
      CHECK(svg.BoxEffectsOf(u8"box") == "filter=g");
      CHECK(svg.BoxEffectsOf(u8"outer") == "filter=f");
    }

    SECTION("from filters, to the elements their images draw")
    {
      auto svg = SVGFixture(
        u8R"html(<svg id=outer><filter id=f><feFlood /><feImage href=#r /><feImage href=#g /><f)html"
        u8R"html(eImage href=#inDefs /><feImage href=#hidden /><feImage href=#none /><feImage h)html"
        u8R"html(ref=#outer /><feImage href=#other /></filter><g id=g><rect id=r /></g><defs><r)html"
        u8R"html(ect id=inDefs /></defs><rect id=hidden display=none /></svg><svg><rect id=othe)html"
        u8R"html(r /></svg>)html");
      // They have to be rendered, though they needn't be painted where they are.
      CHECK(svg.FilterImagesOf(u8"f") == "1:r 2:g 3:inDefs 4:none 5:none 6:none 7:other");
    }

    SECTION("from filters, to what's in a text")
    {
      auto svg = SVGFixture(u8R"html(<svg><filter id=f><feImage href=#t /><feImage href=#s /></filter>)html"
                            u8R"html(<text id=t>a<tspan id=s>b</tspan></text></svg>)html");
      // Only all of a text can be drawn.
      CHECK(svg.FilterImagesOf(u8"f") == "0:t 1:none");
    }

    SECTION("that lead back to themselves")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><filter id=f><feImage href=#r /></filter><rect id=r filter=url(#f) /><fil)html"
        u8R"html(ter id=a><feImage href=#x /></filter><filter id=b><feImage href=#y /></filter>)html"
        u8R"html(<g id=x><rect id=inX filter=url(#b) /></g><rect id=y filter=url(#a) /><rect id)html"
        u8R"html(=user filter=url(#a) /><filter id=ok><feImage href=#user /></filter><rect id=l)html"
        u8R"html(ast filter=url(#ok) mask=url(#m) /><filter id=masked><feImage href=#z /></filt)html"
        u8R"html(er><mask id=m><rect id=inM filter=url(#masked) /></mask><rect id=z mask=url(#m)html"
        u8R"html() /></svg>)html");
      // The filters still apply, but their images are nothing.
      CHECK(svg.ReferencesOf(u8"r") == "filter=f");
      CHECK(svg.FilterImagesOf(u8"f") == "0:none");
      CHECK(svg.ReferencesOf(u8"inX") == "filter=b");
      CHECK(svg.ReferencesOf(u8"y") == "filter=a");
      CHECK(svg.FilterImagesOf(u8"a") == "0:none");
      CHECK(svg.FilterImagesOf(u8"b") == "0:none");
      // What refers to one from outside still does.
      CHECK(svg.ReferencesOf(u8"user") == "filter=a");
      CHECK(svg.FilterImagesOf(u8"ok") == "0:user");
      CHECK(svg.ReferencesOf(u8"last") == "mask=m filter=ok");
      // By way of a mask.
      CHECK(svg.ReferencesOf(u8"inM") == "filter=masked");
      CHECK(svg.FilterImagesOf(u8"masked") == "0:none");
      CHECK(svg.ReferencesOf(u8"z") == "mask=m");
    }
  }

  TEST_CASE("SVGLayout: markers", "[Layout][SVGLayout][svg:RenderingMarkers]")
  {
    SECTION("face along the path")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><marker id=s orient=auto-start-reverse refX=1 refY=2 /><marker id=m orien)html"
        u8R"html(t=auto refX=1 refY=2 /><marker id=e orient=auto-start-reverse refX=1 refY=2 />)html"
        u8R"html(<path id=x d="M10 20h30v40" marker-start=url(#s) marker-mid=url(#m) marker-end)html"
        u8R"html(=url(#e) /></svg>)html");
      // Each is on its vertex by its reference point: the one in the middle halfway between the directions.
      CHECK(svg.MarkersOf(u8"x") == R"(s [-1.00 0.00 0.00 -1.00 11.00 22.00]
m [0.71 0.71 -0.71 0.71 40.71 17.88]
e [0.00 1.00 -1.00 0.00 42.00 59.00]
)");
    }

    SECTION("are on a polygon's corners, and where it closes")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><marker id=m /><polygon id=x points="0,0 10,0 10,10" marker=none )html"
        u8R"html(style="marker:url(#m)" /><polyline id=y points="0,0 10,0 10,10" style="marker:url(#m)" />)html"
        u8R"html(<line id=z x2=5 style="marker:url(#m)" /><rect id=r width=5 height=5 )html"
        u8R"html(style="marker:url(#m)" /></svg>)html");
      CHECK(SVGMarkersOf(svg[u8"x"]).size() == 4);
      CHECK(SVGMarkersOf(svg[u8"y"]).size() == 3);
      CHECK(SVGMarkersOf(svg[u8"z"]).size() == 2);
      CHECK(SVGMarkersOf(svg[u8"r"]).empty());
    }

    SECTION("scale with the stroke")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><marker id=s refX=1 refY=2 /><marker id=m orient=90 markerUnits=userSpace)html"
        u8R"html(OnUse refX=1 refY=2 /><path id=x d="M10 20h30v40" stroke-width=3 stroke=red ma)html"
        u8R"html(rker-start=url(#s) marker-mid=url(#m) /><path id=y d="M10 20h30v40" stroke-wid)html"
        u8R"html(th=3 marker-start=url(#s) /></svg>)html");
      CHECK(svg.MarkersOf(u8"x") == R"(s [3.00 0.00 0.00 3.00 7.00 14.00]
m [0.00 1.00 -1.00 0.00 42.00 19.00]
)");
      // Even one that isn't painted.
      CHECK(svg.MarkersOf(u8"y") == R"(s [3.00 0.00 0.00 3.00 7.00 14.00]
)");
    }

    SECTION("have reference points in their view boxes")
    {
      // Which are half as large as their viewports.
      auto svg = SVGFixture(
        u8R"html(<svg><marker id=a markerWidth=20 markerHeight=20 viewBox="0 0 10 10" refX=1 re)html"
        u8R"html(fY=2 /><marker id=b markerWidth=20 markerHeight=20 viewBox="0 0 10 10" refX=50)html"
        u8R"html(% refY=100% /><marker id=c markerWidth=20 markerHeight=20 refX=50% refY=50% />)html"
        u8R"html(<path id=x d="M10 20h30v40" marker-start=url(#a) marker-mid=url(#b) marker-end)html"
        u8R"html(=url(#c) /></svg>)html");
      CHECK(svg.MarkersOf(u8"x") == R"(a [1.00 0.00 0.00 1.00 8.00 16.00]
b [1.00 0.00 0.00 1.00 30.00 0.00]
c [1.00 0.00 0.00 1.00 30.00 50.00]
)");
    }

    SECTION("with no viewport or view box aren't drawn")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><marker id=a markerWidth=0><rect width=5 height=5 /></marker><marker id=b)html"
        u8R"html( markerHeight=0><rect width=5 height=5 /></marker><marker id=c viewBox="0 0 0 )html"
        u8R"html(5"><rect width=5 height=5 /></marker><path id=x d="M10 20h30v40" marker-start=)html"
        u8R"html(url(#a) marker-mid=url(#b) marker-end=url(#c) /></svg>)html");
      CHECK(svg.MarkersOf(u8"x") == "");
    }
  }

  TEST_CASE("SVGLayout: clip paths", "[Layout][SVGLayout][css-masking:ClipPathElement]")
  {
    auto pathIn = [](const SVGFixture &svg, utf8_stringview id, const RectF &box = {}) -> std::string
    {
      auto shape = SVGClipPathShape(svg[id], box);
      if (!shape)
      {
        return "several";
      }
      if (shape->Path.IsEmpty())
      {
        return "nothing";
      }
      auto bounds = shape->Path.FastBoundingRect();
      return std::format("{} {} {} {}{}", bounds.X(), bounds.Y(), bounds.Width(), bounds.Height(),
                         shape->WindRule == WindRule::EvenOdd ? " evenodd" : "");
    };

    SECTION("that are one path")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><clipPath id=one><title>x</title><rect x=1 y=2 width=30 height=40 /></cli)html"
        u8R"html(pPath><clipPath id=moved transform=translate(5)><rect width=30 height=40 trans)html"
        u8R"html(form=scale(2) /></clipPath><clipPath id=rule clip-rule=evenodd><path d="M0 0h1)html"
        u8R"html(0v10h-10z" /></clipPath><clipPath id=used transform=translate(5)><use href=#sh)html"
        u8R"html(ape x=100 clip-rule=evenodd /></clipPath><rect id=shape width=3 height=4 trans)html"
        u8R"html(form=scale(2) /><clipPath id=box clipPathUnits=objectBoundingBox><rect width=.)html"
        u8R"html(5 height=1 /></clipPath><clipPath id=boxMoved clipPathUnits=objectBoundingBox )html"
        u8R"html(transform=translate(5)><rect width=.5 height=1 /></clipPath></svg>)html");
      CHECK(pathIn(svg, u8"one") == "1 2 30 40");
      CHECK(pathIn(svg, u8"moved") == "5 0 60 80");
      CHECK(pathIn(svg, u8"rule") == "0 0 10 10 evenodd");
      CHECK(pathIn(svg, u8"used") == "105 0 6 8 evenodd");
      CHECK(pathIn(svg, u8"box", RectF(10, 20, 30, 40)) == "10 20 15 40");
      // Its transform is outside the box's.
      CHECK(pathIn(svg, u8"boxMoved", RectF(10, 20, 30, 40)) == "15 20 15 40");
    }

    SECTION("that are nothing")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><clipPath id=empty /><clipPath id=hidden><rect width=5 height=5 visibilit)html"
        u8R"html(y=hidden /><rect width=5 height=5 display=none /></clipPath><clipPath id=group)html"
        u8R"html(><g><rect width=5 height=5 /></g></clipPath><clipPath id=usedGroup><use href=#)html"
        u8R"html(g /></clipPath><g id=g><rect width=5 height=5 /></g><clipPath id=svg><svg><rec)html"
        u8R"html(t width=5 height=5 /></svg></clipPath><clipPath id=empties><rect width=0 heigh)html"
        u8R"html(t=5 /></clipPath><clipPath id=children><defs><rect width=5 height=5 /></defs><)html"
        u8R"html(/clipPath><clipPath id=clipped clip-path=url(#empty)><rect width=5 height=5 />)html"
        u8R"html(</clipPath></svg>)html");
      for (const auto *id :
           {u8"empty", u8"hidden", u8"group", u8"usedGroup", u8"svg", u8"empties", u8"children"})
      {
        INFO(css::tests::ToNarrow(id));
        CHECK(pathIn(svg, id) == "nothing");
      }
    }

    SECTION("that take more than one")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><clipPath id=one><rect width=5 height=5 /></clipPath><clipPath id=two><re)html"
        u8R"html(ct width=5 height=5 /><rect width=5 height=5 /></clipPath><clipPath id=clipped)html"
        u8R"html( clip-path=url(#one)><rect width=5 height=5 /></clipPath><clipPath id=child><r)html"
        u8R"html(ect width=5 height=5 clip-path=url(#one) /></clipPath><clipPath id=shape style)html"
        u8R"html(="clip-path:circle(5px)"><rect width=5 height=5 /></clipPath><clipPath id=chil)html"
        u8R"html(dShape><rect width=5 height=5 style="clip-path:circle(5px)" /></clipPath><clip)html"
        u8R"html(Path id=use><use href=#r style="clip-path:circle(5px)" /></clipPath><rect id=r)html"
        u8R"html( width=5 height=5 /><clipPath id=visible><rect width=5 height=5 /><rect width=)html"
        u8R"html(5 height=5 visibility=hidden /></clipPath></svg>)html");
      for (const auto *id : {u8"two", u8"clipped", u8"child", u8"shape", u8"childShape", u8"use"})
      {
        INFO(css::tests::ToNarrow(id));
        CHECK(pathIn(svg, id) == "several");
      }
      CHECK(pathIn(svg, u8"visible") == "0 0 5 5");
    }

    SECTION("in a box with no size")
    {
      // Which has no space to lay them out in.
      // @see https://svgwg.org/svg2-draft/coords.html#ObjectBoundingBoxUnits
      auto svg = SVGFixture(
        u8R"html(<svg><clipPath id=user /><clipPath id=box clipPathUnits=objectBoundingBox /><m)html"
        u8R"html(ask id=mask /><mask id=userMask maskUnits=userSpaceOnUse /><mask id=content ma)html"
        u8R"html(skUnits=userSpaceOnUse maskContentUnits=objectBoundingBox /></svg>)html");
      for (const auto &box : {RectF(1, 2, 0, 5), RectF(1, 2, 5, 0)})
      {
        CHECK(HasSVGEffectIn(svg[u8"user"], box));
        CHECK_FALSE(HasSVGEffectIn(svg[u8"box"], box));
        CHECK_FALSE(HasSVGEffectIn(svg[u8"mask"], box));
        CHECK(HasSVGEffectIn(svg[u8"userMask"], box));
        CHECK_FALSE(HasSVGEffectIn(svg[u8"content"], box));
      }
      CHECK(HasSVGEffectIn(svg[u8"box"], RectF(0, 0, 1, 1)));
    }
  }

  TEST_CASE("SVGLayout: basic shapes to clip to", "[Layout][SVGLayout][css-masking:the-clip-path]")
  {
    auto svg =
      SVGFixture(u8R"html(<svg viewBox="5 5 100 50" width=100 height=50><style>.r{x:10px;y:20px;width:40)html"
                 u8R"html(px;height:20px;stroke:red;stroke-width:10px}</style><rect id=plain class=r /><)html"
                 u8R"html(rect id=none class=r clip-path=url(#x) /><rect id=shape class=r style="clip-pa)html"
                 u8R"html(th:inset(1px)" /><rect id=fill class=r style="clip-path:inset(1px) fill-box" /)html"
                 u8R"html(><rect id=content class=r style="clip-path:content-box" /><rect id=padding cla)html"
                 u8R"html(ss=r style="clip-path:padding-box" /><rect id=stroke class=r style="clip-path:)html"
                 u8R"html(stroke-box" /><rect id=border class=r style="clip-path:border-box" /><rect id=)html"
                 u8R"html(margin class=r style="clip-path:margin-box" /><rect id=view class=r style="cli)html"
                 u8R"html(p-path:view-box" /><g id=group style="clip-path:fill-box"><rect class=r /></g>)html"
                 u8R"html(<svg id=inner width=20 height=10 style="clip-path:view-box"><rect class=r /></)html"
                 u8R"html(svg><path id=rule d="M0 0h10v10" style="clip-path:path(evenodd,'M0 0h5v5z')" /)html"
                 u8R"html(></svg>)html");
    auto shapeOf = [&](utf8_stringview id) -> std::string
    {
      const auto &shape = svg[id].ClipShape;
      if (!shape)
      {
        return "";
      }
      auto bounds = shape->Path.FastBoundingRect();
      return std::format("{} {} {} {}{}", bounds.X(), bounds.Y(), bounds.Width(), bounds.Height(),
                         shape->WindRule == WindRule::EvenOdd ? " evenodd" : "");
    };
    CHECK(shapeOf(u8"plain") == "");
    CHECK(shapeOf(u8"none") == "");
    // The stroke's box, unless another is asked for.
    CHECK(shapeOf(u8"shape") == "6 16 48 28");
    CHECK(shapeOf(u8"fill") == "11 21 38 18");
    CHECK(shapeOf(u8"content") == "10 20 40 20");
    CHECK(shapeOf(u8"padding") == "10 20 40 20");
    CHECK(shapeOf(u8"stroke") == "5 15 50 30");
    CHECK(shapeOf(u8"border") == "5 15 50 30");
    CHECK(shapeOf(u8"margin") == "5 15 50 30");
    // At the user space's origin, whatever the view box's.
    CHECK(shapeOf(u8"view") == "0 0 100 50");
    CHECK(shapeOf(u8"group") == "10 20 40 20");
    CHECK(shapeOf(u8"inner") == "0 0 100 50");
    CHECK(shapeOf(u8"rule") == "0 0 5 5 evenodd");
  }

  TEST_CASE("SVGLayout: masks", "[Layout][SVGLayout][css-masking:MaskElement]")
  {
    auto svg =
      SVGFixture(u8R"html(<svg width=200 height=100><mask id=plain /><mask id=box x=0 y=.5 width=50% hei)html"
                 u8R"html(ght=1 maskContentUnits=objectBoundingBox /><mask id=user maskUnits=userSpaceOn)html"
                 u8R"html(Use x=10% y=10% width=50 height=20 /></svg>)html");
    auto regionOf = [&](utf8_stringview id)
    {
      auto region = SVGMaskRegion(svg[id], RectF(10, 20, 100, 50));
      return std::format("{:g} {:g} {:g} {:g}", region.X(), region.Y(), region.Width(), region.Height());
    };
    // A tenth larger than the box on each side, by default.
    CHECK(regionOf(u8"plain") == "0 15 120 60");
    CHECK(regionOf(u8"box") == "10 45 50 50");
    CHECK(regionOf(u8"user") == "20 10 50 20");
    CHECK(SVGContentTransformIn(svg[u8"plain"], RectF(10, 20, 100, 50)).IsIdentity());
    CHECK(SVGContentTransformIn(svg[u8"box"], RectF(10, 20, 100, 50))
          == AffineTransform(100, 0, 0, 50, 10, 20));
  }

  TEST_CASE("SVGLayout: filters", "[Layout][SVGLayout][filter-effects:FilterElement]")
  {
    auto dump = [](const RectF &rect)
    {
      return std::format("{:g} {:g} {:g} {:g}", rect.X(), rect.Y(), rect.Width(), rect.Height());
    };

    SECTION("regions")
    {
      auto svg = SVGFixture(
        u8R"html(<svg width=200 height=100 font-size=2px><filter id=plain /><filter id=box x=0 )html"
        u8R"html(y=.5 width=50% height=1 /><filter id=lengths x=1em y=.5px width="calc(25% + 1p)html"
        u8R"html(x)" height=100% /><filter id=user filterUnits=userSpaceOnUse x=10% y=10% width)html"
        u8R"html(=5em height="calc(20% + 5px)" /></svg>)html");
      auto regionOf = [&](utf8_stringview id, SizeF viewport = SizeF(200, 100))
      {
        return dump(std::get<SVGFilter>(svg[id].Resource->Value).Region.In(RectF(10, 20, 100, 50), viewport));
      };
      // A tenth larger than the box on each side, by default.
      CHECK(regionOf(u8"plain") == "0 15 120 60");
      CHECK(regionOf(u8"box") == "10 45 50 50");
      // In a box's units, a length is as many of its sides as it has pixels.
      CHECK(regionOf(u8"lengths") == "210 45 125 50");
      CHECK(regionOf(u8"user") == "20 10 10 25");
      // Percentages are of the viewport of what refers to it.
      CHECK(regionOf(u8"user", SizeF(50, 10)) == "5 1 10 7");
    }

    SECTION("subregions")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><filter id=f primitiveUnits=objectBoundingBox><feFlood x=.5 width=50% /><)html"
        u8R"html(title /><feFlood /><feFlood y=1 /></filter><filter id=g><feFlood x=10% height=)html"
        u8R"html(5 /></filter></svg>)html");
      auto subregionsOf = [&](utf8_stringview id)
      {
        std::string subregions;
        for (const auto &[primitive, rect, given] : std::get<SVGFilter>(svg[id].Resource->Value).Subregions)
        {
          subregions +=
            std::format("{}: {}", primitive, dump(rect.In(RectF(10, 20, 100, 50), SizeF(200, 100))));
          for (auto side : given)
          {
            subregions += std::format(" {}", static_cast<int32>(side));
          }
          subregions += "; ";
        }
        return subregions;
      };
      // Which sides are given matters: the rest are as they are by default.
      CHECK(subregionsOf(u8"f") == "0: 60 20 50 50 0 2; 2: 10 70 100 50 1; ");
      CHECK(subregionsOf(u8"g") == "0: 20 0 200 5 0 3; ");
    }

    SECTION("effects")
    {
      auto effectOf = [&](utf8_stringview filter, const RectF &box = RectF(0, 0, 10, 10)) -> std::string
      {
        auto markup = utf8_string(
          u8"<svg><filter id=ok><feFlood /></filter><filter id=user filterUnits=userSpaceOnUse><feFlood />"
          u8"</filter><filter id=units filterUnits=userSpaceOnUse primitiveUnits=objectBoundingBox><feFlood "
          u8"/>"
          u8"</filter><filter id=empty><title /></filter><filter id=narrow width=0><feFlood /></filter>"
          u8"<filter id=negative height=-1><feFlood /></filter><rect id=r style='filter:");
        markup += filter;
        markup += u8"' /></svg>";
        auto fixture = SVGFixture(markup);
        auto filtered = FilteredBoxOf(fixture[u8"r"]);
        filtered.BoundingBox = box;
        switch (FilterEffectOn(filtered))
        {
          case FilterEffect::None:    return "none";
          case FilterEffect::Filters: return "filters";
          case FilterEffect::Hides:   return "hides";
        }
        krys_unreachable();
      };
      CHECK(effectOf(u8"none") == "none");
      CHECK(effectOf(u8"blur(0) opacity(1)") == "none");
      CHECK(effectOf(u8"blur(0) opacity(.5)") == "filters");
      CHECK(effectOf(u8"url(#ok)") == "filters");
      CHECK(effectOf(u8"url(#ok) blur(0)") == "filters");
      // A reference to something that isn't a filter has all of it ignored.
      CHECK(effectOf(u8"url(#none)") == "none");
      CHECK(effectOf(u8"blur(1px) url(#none)") == "none");
      CHECK(effectOf(u8"url(#empty) url(#r)") == "none");
      // One without primitives or a region hides what it's on.
      CHECK(effectOf(u8"url(#empty)") == "hides");
      CHECK(effectOf(u8"url(#narrow)") == "hides");
      CHECK(effectOf(u8"url(#negative)") == "hides");
      CHECK(effectOf(u8"url(#ok) url(#empty) blur(1px)") == "hides");
      // One laid out in a box with no size has no effect.
      CHECK(effectOf(u8"url(#ok)", RectF(5, 5, 0, 10)) == "none");
      CHECK(effectOf(u8"url(#units)", RectF(5, 5, 10, 0)) == "none");
      CHECK(effectOf(u8"url(#empty)", RectF(5, 5, 10, 0)) == "none");
      CHECK(effectOf(u8"url(#user)", RectF(5, 5, 10, 0)) == "filters");
      CHECK(effectOf(u8"url(#ok) blur(1px)", RectF(5, 5, 10, 0)) == "filters");
    }

    SECTION("bounds")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><filter id=f filterUnits=userSpaceOnUse x=5 y=5 width=20 height=10><feFlo)html"
        u8R"html(od /></filter><rect id=r x=10 y=10 width=20 height=10 style="filter:drop-shado)html"
        u8R"html(w(5px 30px 0 red) url(#f)" /></svg>)html");
      // What's drawn on the way counts for where it's drawn.
      auto region = RectF {};
      auto filtered = FilteredBoxOf(svg[u8"r"]);
      CHECK(dump(FilteredBounds(filtered, RectF(10, 10, 20, 10), &region)) == "5 5 20 10");
      CHECK(dump(region) == "5 5 30 45");
      // A filter that goes by a box with no height does nothing on it.
      auto flat =
        SVGFixture(u8R"html(<svg><filter id=f><feFlood /></filter><rect id=r width=20 height=10 )html"
                   u8R"html(style="filter:url(#f)" /></svg>)html");
      filtered = FilteredBoxOf(flat[u8"r"]);
      filtered.BoundingBox = RectF(5, 5, 20, 0);
      CHECK(dump(FilteredBounds(filtered, RectF(5, 3, 20, 4), nullptr)) == "5 3 20 4");
    }
  }

  TEST_CASE("SVGLayout: the sizes of images",
            "[Layout][SVGLayout][svg:Placement][svg:SizingSVGInCSS][css-images-3:default-sizing]")
  {
    SECTION("SVG images")
    {
      // The sizes Chrome gives them.
      CheckSVGImages(
        {{u8R"html(href=file:///ratio.svg)html", "0,0 300x150 shows 0,0 300x150 as 300x150"},
         {u8R"html(href=file:///ratio.svg width=80)html", "0,0 80x40 shows 0,0 80x40 as 80x40"},
         // Limits, which Chrome ignores, keep the ratio where a side is automatic.
         {u8R"html(href=file:///ratio.svg style="max-width:80px")html", "0,0 80x40 shows 0,0 80x40 as 80x40"},
         {u8R"html(href=file:///ratio.svg style="max-height:40px")html",
          "0,0 80x40 shows 0,0 80x40 as 80x40"},
         {u8R"html(href=file:///ratio.svg style="max-height:40px;min-width:100px")html",
          "0,0 100x40 shows 0,0 100x40 as 100x40"},
         {u8R"html(href=file:///ratio.svg height=40)html", "0,0 80x40 shows 0,0 80x40 as 80x40"},
         {u8R"html(href=file:///both.svg)html", "0,0 100x100 shows 0,0 100x100 as 100x100"},
         {u8R"html(href=file:///both.svg width=80)html", "0,0 80x80 shows 0,0 80x80 as 80x80"},
         {u8R"html(href=file:///both.svg height=40)html", "0,0 40x40 shows 0,0 40x40 as 40x40"},
         {u8R"html(href=file:///width.svg)html", "0,0 100x150 shows 0,0 100x150 as 100x150"},
         {u8R"html(href=file:///width.svg width=80)html", "0,0 80x150 shows 0,0 80x150 as 80x150"},
         {u8R"html(href=file:///width.svg height=40)html", "0,0 100x40 shows 0,0 100x40 as 100x40"},
         {u8R"html(href=file:///height.svg)html", "0,0 300x40 shows 0,0 300x40 as 300x40"},
         {u8R"html(href=file:///height.svg width=80)html", "0,0 80x40 shows 0,0 80x40 as 80x40"},
         {u8R"html(href=file:///height.svg height=40)html", "0,0 300x40 shows 0,0 300x40 as 300x40"},
         {u8R"html(href=file:///widthRatio.svg)html", "0,0 100x50 shows 0,0 100x50 as 100x50"},
         {u8R"html(href=file:///widthRatio.svg width=80)html", "0,0 80x40 shows 0,0 80x40 as 80x40"},
         {u8R"html(href=file:///widthRatio.svg height=40)html", "0,0 80x40 shows 0,0 80x40 as 80x40"},
         {u8R"html(href=file:///none.svg)html", "0,0 300x150 shows 0,0 300x150 as 300x150"},
         {u8R"html(href=file:///none.svg width=80)html", "0,0 80x150 shows 0,0 80x150 as 80x150"},
         {u8R"html(href=file:///none.svg height=40)html", "0,0 300x40 shows 0,0 300x40 as 300x40"},
         {u8R"html(href=file:///empty.svg)html", "0,0 0x40"},
         {u8R"html(href=file:///empty.svg width=80)html", "0,0 80x40 shows 0,0 80x40 as 80x40"}});
    }

    SECTION("other images")
    {
      CheckSVGImages(
        {{u8R"html(href=file:///image.png)html", "0,0 3x2 shows 0,0 3x2"},
         {u8R"html(href=file:///image.png width=30)html", "0,0 30x20 shows 0,0 30x20"},
         {u8R"html(href=file:///image.png height=30)html", "0,0 45x30 shows 0,0 45x30"},
         {u8R"html(href=file:///rotated.jpg)html", "0,0 8x16 shows 0,0 8x16"},
         {u8R"html(href=file:///rotated.jpg width=16)html", "0,0 16x32 shows 0,0 16x32"},
         {u8R"html(href=file:///rotated.jpg style=image-orientation:none)html", "0,0 16x8 shows 0,0 16x8"}});
    }

    SECTION("geometry properties")
    {
      // Every sizing keyword is as `auto` is.
      CheckSVGImages(
        {{u8R"html(href=file:///image.png x=10% y=10% width=50% height=50%)html",
          "20,10 100x50 shows 32.5,10 75x50"},
         {u8R"html(href=file:///image.png x=1 y=2 width=10 height=10 style="x:5px;y:6px;width:50px;height:20px")html",
          "5,6 50x20 shows 15,6 30x20"},
         {u8R"html(href=file:///image.png width=80 height=40 style="width:auto")html",
          "0,0 60x40 shows 0,0 60x40"},
         {u8R"html(href=file:///image.png width=80 height=40 style="width:min-content;height:fit-content")html",
          "0,0 3x2 shows 0,0 3x2"},
         {u8R"html(href=file:///image.png width=90 height=40 style="height:stretch")html",
          "0,0 90x60 shows 0,0 90x60"},
         {u8R"html(href=file:///image.png width=-5 height=4)html", "0,0 6x4 shows 0,0 6x4"},
         {u8R"html(href=file:///image.png x=5 width=0 height=10)html", "5,0 0x10"},
         {u8R"html(href=file:///image.png width=10 height=0)html", "0,0 10x0"},
         {u8R"html(href=file:///image.png width=60 height=40 style="zoom:2")html",
          "0,0 60x40 shows 0,0 60x40"}});
    }

    SECTION("images that failed, and none")
    {
      // They have no natural size, but one that failed shows the broken image icon.
      CheckSVGImages(
        {{u8R"html(href=file:///missing.png)html", "0,0 0x0"},
         {u8R"html(href=file:///missing.png width=80)html", "0,0 80x0"},
         {u8R"html(href=file:///missing.png x=5 width=80 height=40)html", "5,0 80x40 shows 25,0 40x40"},
         {u8R"html(width=80 height=40)html", "0,0 80x40"},
         {u8R"html(href="" width=80 height=40)html", "0,0 80x40"}});
    }
  }

  TEST_CASE("SVGLayout: how images are fitted", "[Layout][SVGLayout][svg:ImageElement]")
  {
    SECTION("by preserveAspectRatio")
    {
      CheckSVGImages(
        {{u8R"html(href=file:///image.png width=60 height=60 preserveAspectRatio="xMidYMid")html",
          "0,0 60x60 shows 0,10 60x40"},
         {u8R"html(href=file:///image.png width=60 height=60 preserveAspectRatio="xMinYMin")html",
          "0,0 60x60 shows 0,0 60x40"},
         {u8R"html(href=file:///image.png width=60 height=60 preserveAspectRatio="xMaxYMax")html",
          "0,0 60x60 shows 0,20 60x40"},
         {u8R"html(href=file:///image.png width=60 height=60 preserveAspectRatio="none")html",
          "0,0 60x60 shows 0,0 60x60"},
         {u8R"html(href=file:///image.png width=60 height=60 preserveAspectRatio="xMidYMid slice")html",
          "0,0 60x60 shows -15,0 90x60"},
         {u8R"html(href=file:///image.png width=60 height=60 preserveAspectRatio="xMinYMin slice")html",
          "0,0 60x60 shows 0,0 90x60"},
         {u8R"html(href=file:///image.png width=60 height=60 preserveAspectRatio="xMaxYMax slice")html",
          "0,0 60x60 shows -30,0 90x60"},
         {u8R"html(href=file:///image.png x=10 width=30 height=60)html", "10,0 30x60 shows 10,20 30x20"},
         {u8R"html(href=file:///image.png x=10 width=30 height=60 preserveAspectRatio=xMaxYMax)html",
          "10,0 30x60 shows 10,40 30x20"}});
    }

    SECTION("SVG images by preserveAspectRatio")
    {
      // One shows what's around its view box too, so it's as large as what it's in, or covers.
      CheckSVGImages(
        {{u8R"html(href=file:///ratio.svg width=60 height=60 preserveAspectRatio="xMidYMid")html",
          "0,0 60x60 shows 0,0 60x60 as 60x60"},
         {u8R"html(href=file:///ratio.svg width=60 height=60 preserveAspectRatio="xMaxYMax")html",
          "0,0 60x60 shows 0,0 60x60 as 60x60"},
         {u8R"html(href=file:///ratio.svg width=60 height=60 preserveAspectRatio="none")html",
          "0,0 60x60 shows 0,0 60x60 as 60x60"},
         {u8R"html(href=file:///ratio.svg width=60 height=60 preserveAspectRatio="none slice")html",
          "0,0 60x60 shows 0,0 60x60 as 60x60"},
         {u8R"html(href=file:///ratio.svg width=60 height=60 preserveAspectRatio="xMidYMid slice")html",
          "0,0 60x60 shows -30,0 120x60 as 120x60"},
         {u8R"html(href=file:///ratio.svg width=60 height=60 preserveAspectRatio="xMinYMin slice")html",
          "0,0 60x60 shows 0,0 120x60 as 120x60"},
         {u8R"html(href=file:///ratio.svg width=60 height=60 preserveAspectRatio="xMaxYMax slice")html",
          "0,0 60x60 shows -60,0 120x60 as 120x60"},
         {u8R"html(href=file:///both.svg width=60 height=60 preserveAspectRatio="xMidYMid slice")html",
          "0,0 60x60 shows -30,0 120x60 as 120x60"},
         {u8R"html(href=file:///none.svg width=60 height=60 preserveAspectRatio="xMidYMid slice")html",
          "0,0 60x60 shows 0,0 60x60 as 60x60"},
         {u8R"html(href=file:///views.svg width=60 height=60 preserveAspectRatio="xMidYMid slice")html",
          "0,0 60x60 shows -30,0 120x60 as 120x60"},
         {u8R"html(href=file:///views.svg#v width=60 height=60 preserveAspectRatio="xMidYMid slice")html",
          "0,0 60x60 shows 0,0 60x60 as 60x60"},
         {u8R"html(href=file:///views.svg#v)html", "0,0 150x150 shows 0,0 150x150 as 150x150"}});
    }

    SECTION("small SVG images")
    {
      // One is laid out in whole pixels, which mustn't distort it.
      CheckSVGImages({{u8R"html(href=file:///ratio.svg width=2.4 height=1.6)html",
                       "0,0 2.4x1.6 shows 0,0 2.4x1.6 as 150x100"},
                      {u8R"html(href=file:///ratio.svg width=.4 height=.4)html",
                       "0,0 0.4x0.4 shows 0,0 0.4x0.4 as 100x100"},
                      {u8R"html(href=file:///ratio.svg width=40.4 height=40.4)html",
                       "0,0 40.4x40.4 shows 0,0 40.4x40.4 as 40.4x40.4"},
                      {u8R"html(href=file:///none.svg width=2.4 height=1.6)html",
                       "0,0 2.4x1.6 shows 0,0 2.4x1.6 as 2.4x1.6"}});
    }

    SECTION("by object-fit")
    {
      CheckSVGImages(
        {{u8R"html(href=file:///image.png width=60 height=60  style="object-fit:contain")html",
          "0,0 60x60 shows 0,10 60x40"},
         {u8R"html(href=file:///image.png width=60 height=60  style="object-fit:none")html",
          "0,0 60x60 shows 28.5,29 3x2"},
         {u8R"html(href=file:///image.png width=60 height=60  style="object-fit:cover;object-position:0 0")html",
          "0,0 60x60 shows 0,0 90x60"},
         {u8R"html(href=file:///image.png width=60 height=60 preserveAspectRatio=none style="object-fit:contain;object-position:0 0")html",
          "0,0 60x60 shows 0,0 60x40"},
         {u8R"html(href=file:///ratio.svg width=60 height=60  style="object-fit:contain")html",
          "0,0 60x60 shows 0,15 60x30 as 60x30"},
         {u8R"html(href=file:///both.svg width=60 height=60  style="object-fit:none")html",
          "0,0 60x60 shows -20,-20 100x100 as 100x100"},
         {u8R"html(href=file:///rotated.jpg width=60 height=60  style="object-fit:none")html",
          "0,0 60x60 shows 26,22 8x16"}});
    }
  }

  TEST_CASE("SVGLayout: the bounds of images", "[Layout][SVGLayout][svg:BoundingBoxes]")
  {
    auto page = web::tests::SVGImagesPage(
      u8R"html(<svg width=200 height=100 stroke=red stroke-width=8>)html"
      u8R"html(<image id=meet href=file:///image.png width=60 height=60 />)html"
      u8R"html(<image id=slice href=file:///image.png width=60 height=60 preserveAspectRatio="xMidYMid slice" />)html"
      u8R"html(<image id=visible href=file:///image.png width=60 height=60 preserveAspectRatio="xMidYMid slice" )html"
      u8R"html(style="overflow:visible" /><image id=hidden href=file:///image.png width=60 height=60 )html"
      u8R"html(visibility=hidden /><image id=nothing width=60 height=60 />)html"
      u8R"html(<image id=empty href=file:///image.png width=0 height=60 />)html"
      u8R"html(<g id=group><image href=file:///image.png width=30 height=20 style="outline:3px solid" />)html"
      u8R"html(</g></svg>)html");
    auto svg = SVGFixture(*page.Page->Document);
    // A stroke isn't painted on one.
    for (auto id : {u8"meet", u8"slice", u8"visible", u8"hidden", u8"nothing"})
    {
      INFO(css::tests::ToNarrow(id));
      CHECK(svg[id].ObjectBoundingBox == RectF(0, 0, 60, 60));
      CHECK(SVGStrokeBoundingBox(svg[id]) == RectF(0, 0, 60, 60));
    }
    CHECK_FALSE(svg[u8"empty"].ObjectBoundingBox);
    CHECK(SVGStrokeBoundingBox(svg[u8"empty"]) == RectF());
  }

  TEST_CASE("SVGLayout: the geometry properties of nested svgs", "[Layout][SVGLayout][svg:Sizing]")
  {
    auto svg = SVGFixture(
      u8R"html(<svg width=100 height=80><svg id=attributes x=1 y=2 width=10 height=25% /><svg id=styled )html"
      u8R"html(x=1 y=2 width=10 height=10 style="x:5px;y:6px;width:50px;height:25%" /><svg id=keywords )html"
      u8R"html(x=1 width=10 height=10 style="width:auto;height:min-content" /><svg id=initial /><svg id=none viewBox="0 0 10 0" /></svg>)html");
    CHECK(svg[u8"none"].HasEmptyViewBox);
    CHECK_FALSE(svg[u8"initial"].HasEmptyViewBox);
    CHECK(SVGRectText(svg[u8"attributes"].Viewport) == "1,2 10x20");
    CHECK(SVGRectText(svg[u8"styled"].Viewport) == "5,6 50x20");
    CHECK(SVGRectText(svg[u8"keywords"].Viewport) == "1,0 100x80");
    CHECK(SVGRectText(svg[u8"initial"].Viewport) == "0,0 100x80");
  }

  TEST_CASE("SVGLayout: the geometry properties of uses",
            "[Layout][SVGLayout][svg:UseElement][svg:UseLayout]")
  {
    auto svg = SVGFixture(
      u8R"html(<svg width=200 height=100><symbol id=y viewBox="0 0 10 10"><rect width=10 height=10 /></symbol>)html"
      u8R"html(<defs><svg id=z width=40 height=20><rect width=10 height=10 /></svg></defs>)html"
      u8R"html(<use id=attributes href=#y width=50 height=50 />)html"
      u8R"html(<use id=styled href=#y width=50 height=50 style="width:30px;height:20px" />)html"
      u8R"html(<use id=automatic href=#y width=50 height=50 style="width:auto;height:auto" />)html"
      u8R"html(<use id=unsized href=#y /><use id=svg href=#z /><use id=wide href=#z width=30 />)html"
      u8R"html(<use id=tall href=#z style="height:50%" />)html"
      u8R"html(<g id=h><use href=#y width=30 height=20 style="x:5px" /></g><use id=nested href=#h />)html"
      u8R"html(<use id=placed href=#z x=1 y=2 style="x:5px;y:10%" /></svg>)html");
    // Its sizes replace those of the `<symbol>` or `<svg>` it shows, unless they're `auto`.
    auto viewportOf = [&](utf8_stringview id)
    {
      return SVGRectText(svg[id].Children[0].Viewport);
    };
    CHECK(viewportOf(u8"attributes") == "0,0 50x50");
    CHECK(viewportOf(u8"styled") == "0,0 30x20");
    CHECK(viewportOf(u8"automatic") == "0,0 200x100");
    CHECK(viewportOf(u8"unsized") == "0,0 200x100");
    CHECK(viewportOf(u8"svg") == "0,0 40x20");
    CHECK(viewportOf(u8"wide") == "0,0 30x20");
    CHECK(viewportOf(u8"tall") == "0,0 40x50");
    // In another's shadow tree, a `<g>` stands for it.
    const auto &inner = svg[u8"nested"].Children[0].Children[0];
    CHECK(inner.Transform == AffineTransform::CreateTranslation({5, 0}));
    CHECK(SVGRectText(inner.Children[0].Viewport) == "0,0 30x20");
    CHECK(svg[u8"placed"].Transform == AffineTransform::CreateTranslation({5, 10}));
  }

  TEST_CASE("SVGLayout: foreign objects", "[Layout][SVGLayout][svg:ForeignObjectElement]")
  {
    SECTION("their boxes match the render tree's")
    {
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg width=280 height=180><foreignObject x=10 y=20 width=100 height=60 id=f>)html"
        u8R"html(<p id=p style="margin:10px 5px">Some text that wraps in it</p>)html"
        u8R"html(<p id=q style="margin:15px 0">and more</p></foreignObject></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg width=280 height=180><foreignObject x=10 y=20 width=100 height=60 id=f>)html"
        u8R"html(<div id=a style="float:right;width:30px;height:30px">)html"
        u8R"html(</div>text beside it<ul id=l style="margin:0;padding-left:20px"><li id=i>x</ul>)html"
        u8R"html(<b id=b style="display:inline-block;width:20px">y</b></foreignObject></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg width=280 height=180><foreignObject x=10 y=20 width=100 height=60 id=f>)html"
        u8R"html(<div id=a style="display:flex;gap:4px"><div id=b style="flex:1">a</div>)html"
        u8R"html(<div id=c>bb</div></div><table id=t><tr><td id=x>1<td id=y>22</table>)html"
        u8R"html(</foreignObject></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg width=280 height=180><foreignObject x=10 y=20 width=100 height=60 id=f )html"
        u8R"html(style="border:5px solid;padding:3px"><div id=a style="position:absolute;right:0;)html"
        u8R"html(bottom:0;width:30px;height:20px"></div><div id=b style="position:fixed;left:5px;)html"
        u8R"html(top:5px;width:30px;height:20px"></div><div id=c )html"
        u8R"html(style="position:absolute">static</div><div id=d style="position:relative;)html"
        u8R"html(left:20px">moved<div id=e style="position:absolute;right:1px;top:2px">in</div>)html"
        u8R"html(</div></foreignObject></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg width=280 height=180><g transform="translate(20 30)">)html"
        u8R"html(<foreignObject x=10 y=20 width=100 height=60 id=f transform="translate(5)">)html"
        u8R"html(<div id=a>in a group</div></foreignObject></g><svg x=150 y=10 width=100 height=100>)html"
        u8R"html(<foreignObject x=5 y=5 width=60 height=40 id=g><div id=b>in an svg</div>)html"
        u8R"html(</foreignObject></svg></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg width=280 height=180><foreignObject x=10 y=20 width=100 height=60 id=f>)html"
        u8R"html(<svg id=s width=60 height=40><foreignObject x=5 y=5 width=50 height=30 id=g>)html"
        u8R"html(<div id=a>in both</div></foreignObject></svg> after</foreignObject></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg width=280 height=180><foreignObject x=10 y=20 width=100 height=60 id=f )html"
        u8R"html(style="writing-mode:vertical-rl"><div id=a>one two</div>)html"
        u8R"html(<div id=b style="writing-mode:horizontal-tb">across</div></foreignObject>)html"
        u8R"html(<foreignObject x=130 y=20 width=100 height=60 id=g style="direction:rtl;)html"
        u8R"html(text-align:start"><div id=c>one two</div></foreignObject></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<style>#f::before{content:"<"}#f::after{content:">"}#g::first-line{font-size:20px}#g)html"
        u8R"html(::first-letter{font-size:30px}</style><svg width=280 height=180>)html"
        u8R"html(<foreignObject x=10 y=20 width=100 height=60 id=f><b id=a>in</b></foreignObject>)html"
        u8R"html(<foreignObject x=130 y=20 width=100 height=60 id=g>one two three )html"
        u8R"html(four</foreignObject></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<svg width=280 height=180><foreignObject x=10 y=20 width=100 height=60 id=f>)html"
        u8R"html(<div id=a style="overflow:auto;height:40px"><div id=b )html"
        u8R"html(style="height:90px">scrolls</div></div></foreignObject></svg>)html");
      CheckSVGLayoutMatchesRenderTree(
        u8R"html(<div style="zoom:1.5"><svg width=280 height=180>)html"
        u8R"html(<foreignObject x=10 y=20 width=100 height=60 id=f><div id=a>zoomed</div>)html"
        u8R"html(</foreignObject></svg></div>)html");
    }

    SECTION("their transforms and bounds match the render tree's")
    {
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=280 height=180><foreignObject x=5 y=5 width=30 height=20 )html"
        u8R"html(transform="rotate(20)">text</foreignObject><g stroke=red stroke-width=6>)html"
        u8R"html(<foreignObject x=50 y=5 width=30 height=20 transform="scale(2 1)" )html"
        u8R"html(style="transform-origin:10px 20px">text</foreignObject></g></svg>)html");
      CheckSVGContentMatchesRenderTree(
        u8R"html(<svg width=280 height=180><g transform="translate(3 4)">)html"
        u8R"html(<foreignObject x=5.5 y=5.25 width=30.75 height=20.5><rect width=100 height=100 />)html"
        u8R"html(</foreignObject><rect width=5 height=5 /></g><foreignObject x=5 y=5 width=30 )html"
        u8R"html(height=20 style="padding:5px;margin:7px;outline:3px solid;border:2px solid">)html"
        u8R"html(</foreignObject></svg>)html");
    }

    SECTION("aren't in what isn't shown where it is")
    {
      auto svg = SVGFixture(
        u8R"html(<svg id=svg width=280 height=180><defs id=defs>)html"
        u8R"html(<foreignObject x=10 y=20 width=100 height=60>x</foreignObject></defs>)html"
        u8R"html(<symbol id=symbol><foreignObject x=10 y=20 width=100 height=60>x</foreignObject>)html"
        u8R"html(</symbol><clipPath id=clip><foreignObject x=10 y=20 width=100 )html"
        u8R"html(height=60>x</foreignObject></clipPath><mask id=mask>)html"
        u8R"html(<foreignObject x=10 y=20 width=100 height=60>x</foreignObject></mask>)html"
        u8R"html(<pattern id=pattern><foreignObject x=10 y=20 width=100 height=60>x</foreignObject>)html"
        u8R"html(</pattern><marker id=marker><foreignObject x=10 y=20 width=100 )html"
        u8R"html(height=60>x</foreignObject></marker><g id=none>)html"
        u8R"html(<foreignObject x=10 y=20 width=100 height=60 style="display:none">x</foreignObject>)html"
        u8R"html(<foreignObject x=10 y=20 width=100 height=60 style="display:contents">x</foreignObje)html"
        u8R"html(ct></g><g style="display:contents"><foreignObject x=1 y=2 width=3 height=4 )html"
        u8R"html(id=in>x</foreignObject></g><switch><foreignObject x=5 y=6 width=7 height=8 )html"
        u8R"html(id=switched>x</foreignObject><rect width=1 height=1 /></switch></svg>)html");
      for (auto id : {u8"defs", u8"symbol", u8"clip", u8"mask", u8"pattern", u8"marker", u8"none"})
      {
        INFO(css::tests::ToNarrow(id));
        CHECK(svg[id].Children.empty());
      }
      // One with `display: contents` isn't shown, but what's in a group that has it is.
      CHECK(SVGRectText(svg[u8"svg"].ObjectBoundingBox.value()) == "1,2 11x12");
      CHECK(svg[u8"in"].ForeignContent);
      CHECK(svg[u8"switched"].ForeignContent);
    }

    SECTION("fill their rectangles, whatever their boxes' sizes")
    {
      auto svg = SVGFixture(
        u8R"html(<svg width=280 height=180><foreignObject x=10 y=20 width=100 height=60 id=f )html"
        u8R"html(style="padding:5px;border:2px solid;margin:9px;)html"
        u8R"html(float:left;box-sizing:content-box"><div style="height:50%"></div></foreignObject>)html"
        u8R"html(<foreignObject x=0 y=0 width=100 height=60 id=g style="padding:10%"><div>ab</div>)html"
        u8R"html(</foreignObject></svg>)html");
      CHECK(DumpFragmentTree(*svg[u8"f"].ForeignContent, svg.Tree())
            == u8R"dump((initial containing block) at (0,0) size 100x60
  foreignObject#f at (0,0) size 100x60
    div at (7,7) size 86x23
)dump");
      // Percentages of them are of the rectangle's width.
      CHECK(DumpFragmentTree(*svg[u8"g"].ForeignContent, svg.Tree())
            == u8R"dump((initial containing block) at (0,0) size 100x60
  foreignObject#g at (0,0) size 100x60
    div at (10,10) size 80x10
      line at (0,0) size 80x10
        "ab" at (0,0) size 20x10
)dump");
    }

    SECTION("are transformed in their rectangles")
    {
      // (The render tree takes them to be at the origin.)
      auto svg = SVGFixture(
        u8R"html(<svg width=280 height=180><foreignObject x=50 y=5 width=30 height=20 id=f )html"
        u8R"html(transform="scale(2 1)" style="transform-box:fill-box;transform-origin:center">)html"
        u8R"html(</foreignObject><foreignObject x=50 y=5 width=30 height=20 id=g )html"
        u8R"html(style="transform-box:fill-box;transform:translate(50%,50%)"></foreignObject></svg>)html");
      CHECK(svg[u8"f"].Transform == AffineTransform(2, 0, 0, 1, -65, 0));
      CHECK(svg[u8"g"].Transform == AffineTransform::CreateTranslation({15, 10}));
    }

    SECTION("have columns, and the document's orthogonal flows")
    {
      auto svg = SVGFixture(
        u8R"html(<svg width=280 height=180><foreignObject x=10 y=20 width=100 height=60 id=f )html"
        u8R"html(style="columns:2;column-gap:10px">aa bb cc dd ee ff</foreignObject>)html"
        u8R"html(<foreignObject x=10 y=20 width=100 height=60 id=g><div>)html"
        u8R"html(<div style="writing-mode:vertical-rl">cd ef gh ij kl</div></div></foreignObject>)html"
        u8R"html(</svg>)html");
      CHECK(DumpFragmentTree(*svg[u8"f"].ForeignContent, svg.Tree())
            == u8R"dump((initial containing block) at (0,0) size 100x60
  foreignObject#f at (0,0) size 100x60
    line at (0,0) size 45x10
      "aa" at (0,0) size 20x10
    line at (0,10) size 45x10
      "bb" at (0,10) size 20x10
    line at (0,20) size 45x10
      "cc" at (0,20) size 20x10
    line at (55,0) size 45x10
      "dd" at (55,0) size 20x10
    line at (55,10) size 45x10
      "ee" at (55,10) size 20x10
    line at (55,20) size 45x10
      "ff" at (55,20) size 20x10
)dump");
      // With no definite height to fit in, it's as long as the viewport lets it be.
      CHECK(DumpFragmentTree(*svg[u8"g"].ForeignContent, svg.Tree())
            == u8R"dump((initial containing block) at (0,0) size 100x60
  foreignObject#g at (0,0) size 100x60
    div at (0,0) size 100x140
      div at (0,0) size 10x140
        line at (0,0) size 10x140
          "cd ef gh ij kl" at (0,0) size 10x140
)dump");
    }

    SECTION("hold boxes whose effects refer to SVG, and SVG that others refer to")
    {
      auto svg = SVGFixture(
        u8R"html(<svg width=280 height=180><clipPath id=c><rect width=5 height=5 />)html"
        u8R"html(<rect width=5 height=9 /></clipPath><mask id=m /><filter id=f><feFlood /></filter>)html"
        u8R"html(<foreignObject x=10 y=20 width=100 height=60 id=o filter=url(#f)>)html"
        u8R"html(<div id=a style="clip-path:url(#c)">a</div><i id=b style="mask:url(#m);)html"
        u8R"html(filter:url(#f)">b</i><svg id=s style="clip-path:url(#c)"><linearGradient id=g />)html"
        u8R"html(<clipPath id=inner /><rect id=r width=5 height=5 fill=url(#g) /></svg>)html"
        u8R"html(</foreignObject><rect id=outer width=5 height=5 clip-path=url(#inner) /></svg>)html");
      CHECK(svg.BoxEffectsOf(u8"a") == "clip=c");
      CHECK(svg.BoxEffectsOf(u8"b") == "mask=m filter=f");
      CHECK(svg.BoxEffectsOf(u8"s") == "clip=c");
      CHECK(svg.ReferencesOf(u8"r") == "fill=g");
      CHECK(svg.ReferencesOf(u8"outer") == "clip=inner");
      CHECK(svg.ReferencesOf(u8"o") == "filter=f");
    }

    SECTION("aren't drawn in what they hold")
    {
      auto svg = SVGFixture(
        u8R"html(<svg width=280 height=180><filter id=f><feImage href=#o /></filter><filter id=g>)html"
        u8R"html(<feImage href=#o /></filter><filter id=h><feImage href=#o /></filter><filter id=ok>)html"
        u8R"html(<feImage href=#o /></filter><foreignObject x=10 y=20 width=100 height=60 id=o>)html"
        u8R"html(<div id=a style="filter:url(#f)">a</div><svg style="filter:url(#g)">)html"
        u8R"html(<rect width=5 height=5 filter=url(#h) /></svg></foreignObject>)html"
        u8R"html(<rect width=5 height=5 filter=url(#ok) /></svg>)html");
      // By way of a box, an `<svg>` and what's in one.
      CHECK(svg.FilterImagesOf(u8"f") == "0:none");
      CHECK(svg.FilterImagesOf(u8"g") == "0:none");
      CHECK(svg.FilterImagesOf(u8"h") == "0:none");
      CHECK(svg.BoxEffectsOf(u8"a") == "filter=f");
      // What isn't in it can draw it.
      CHECK(svg.FilterImagesOf(u8"ok") == "0:o");
    }
  }

  TEST_CASE("SVGLayout: the geometry of foreign objects", "[Layout][SVGLayout][svg:Sizing]")
  {
    constexpr auto Cases = Array<SVGImageCase, 15> {
      {{u8R"html(x=10 y=20 width=30 height=40)html", "10,20 30x40"},
       {u8R"html(width=30 height=40 style="min-width:50px;max-height:10%")html", "0,0 50x10"},
       {u8R"html(width=30 height=40 style="max-width:10px;min-width:20px")html", "0,0 20x40"},
       {u8R"html(height=40 style="min-width:25px;max-height:min-content")html", "0,0 25x40"},
       {u8R"html(x=10 y=20 width=30 height=40 style="x:1px;y:2px;width:3px;height:4px")html", "1,2 3x4"},
       {u8R"html(x=5% y=10% width=25% height=50%)html", "10,10 50x50"},
       {u8R"html(style="x:calc(10% + 1px);y:1em;width:2em;height:calc(100% - 20px)")html", "21,10 20x80"},
       {u8R"html(width=30 height=40 style="margin:5px;padding:50px;border:5px solid;box-sizing:content-box")html",
        "0,0 30x40"},
       {u8R"html(width=30 height=40 style="float:left;position:absolute;left:5px;aspect-ratio:1/5")html",
        "0,0 30x40"},
       {u8R"html(width=30 height=40 style="zoom:2")html", "0,0 30x40"},
       {u8R"html(width=30)html", "0,0 30x0 empty"},
       {u8R"html(height=30 style="overflow:visible")html", "0,0 0x30 empty"},
       {u8R"html(width=-5 height=30)html", "0,0 0x30 empty"},
       {u8R"html(width=30 height=40 style="width:auto")html", "0,0 0x40 empty"},
       {u8R"html(width=30 height=40 style="width:min-content;height:max-content")html", "0,0 0x0 empty"}}};
    for (const auto &[attributes, expected] : Cases)
    {
      auto body = utf8_string(u8"<svg width=200 height=100><foreignObject id=f ");
      body += attributes;
      body += u8">text</foreignObject></svg>";
      auto svg = SVGFixture(body);
      const auto &fragment = svg[u8"f"];
      INFO(css::tests::ToNarrow(attributes));
      CHECK(SVGRectText(fragment.Viewport) + (fragment.ForeignContent ? "" : " empty") == expected);
      CHECK(fragment.ObjectBoundingBox == (fragment.ForeignContent ? Maybe<RectF>(fragment.Viewport) : null));
    }
  }

  TEST_CASE("SVGLayout: animated geometry properties", "[Layout][SVGLayout][svg:Sizing]")
  {
    auto page = svg::tests::AnimationFixture(
      u8R"html(<svg id=s width=200 height=100><svg id=nested width=10 height=10>)html"
      u8R"html(</svg><set href=#nested attributeName=width to=50 begin=1 /><image id=image width=10 height=10>)html"
      u8R"html(<set attributeName=x to=7 begin=1 /><animate attributeName=height from=20 to=40 begin=1 dur=2 />)html"
      u8R"html(</image><symbol id=y><rect width=10 height=10 /></symbol><use id=use href=#y width=30 height=30>)html"
      u8R"html(<set attributeName=width to=50 begin=1 /><set attributeName=x to=5 begin=1 /></use></svg>)html");
    {
      auto svg = SVGFixture(page.Document());
      CHECK(SVGRectText(svg[u8"nested"].Viewport) == "0,0 10x10");
      CHECK(SVGRectText(svg[u8"image"].Viewport) == "0,0 10x10");
      CHECK(SVGRectText(svg[u8"use"].Children[0].Viewport) == "0,0 30x30");
    }
    page.Seek(2);
    auto svg = SVGFixture(page.Document());
    CHECK(SVGRectText(svg[u8"nested"].Viewport) == "0,0 50x10");
    CHECK(SVGRectText(svg[u8"image"].Viewport) == "7,0 10x30");
    CHECK(SVGRectText(svg[u8"use"].Children[0].Viewport) == "0,0 50x30");
    CHECK(svg[u8"use"].Transform == AffineTransform::CreateTranslation({5, 0}));
  }

  TEST_CASE("SVGLayout: rectangles within their minimum and maximum sizes", "[Layout][SVGLayout][svg:Sizing]")
  {
    auto svg = SVGFixture(
      u8R"html(<svg width=200 height=100><rect id=a x=1 y=2 width=30 height=40 style="max-width:10%;min-height:60px"/>)html"
      u8R"html(<rect id=b width=30 height=40 style="max-width:10px;min-width:15px"/>)html"
      u8R"html(<rect id=c style="min-width:5px;min-height:6px"/>)html"
      u8R"html(<rect id=d width=30 height=40 style="max-width:min-content;max-height:none"/></svg>)html");
    CHECK(svg.BoundsOf(u8"a") == "1,2 20x60");
    CHECK(svg.BoundsOf(u8"b") == "0,0 15x40");
    CHECK(svg.BoundsOf(u8"c") == "0,0 5x6");
    CHECK(svg.BoundsOf(u8"d") == "0,0 30x40");
  }

  TEST_CASE("SVGLayout: what shapes are", "[Layout][SVGLayout][svg:RectElement]")
  {
    auto svg = SVGFixture(
      u8R"html(<svg><rect id=rect width=20 height=10 /><rect id=rounded width=20 height=10 rx=2 />)html"
      u8R"html(<circle id=circle r=5 /><ellipse id=ellipse rx=5 ry=3 /><line id=line x2=5 />)html"
      u8R"html(<path id=path d="M0 0h5v5" /><rect id=none width=20 /></svg>)html");
    CHECK(svg[u8"rect"].Shape.Type == SVGShapeType::Rectangle);
    CHECK(svg[u8"rounded"].Shape.Type == SVGShapeType::Path);
    CHECK(svg[u8"circle"].Shape.Type == SVGShapeType::Ellipse);
    CHECK(svg[u8"ellipse"].Shape.Type == SVGShapeType::Ellipse);
    CHECK(svg[u8"line"].Shape.Type == SVGShapeType::Line);
    CHECK(svg[u8"path"].Shape.Type == SVGShapeType::Path);
    CHECK(svg[u8"none"].Shape.Type == SVGShapeType::None);
  }

  TEST_CASE("SVGLayout: dashes", "[Layout][SVGLayout][svg:StrokeDashing][svg:PathLengthAttribute]")
  {
    auto svg = SVGFixture(
      u8R"html(<svg stroke=red stroke-dasharray="1 2" stroke-dashoffset=3><path id=plain d="M0 0h50" />)html"
      u8R"html(<path id=scaled d="M0 0h50" pathLength=10 /><path id=solid d="M0 0h50" stroke-dasharray="0 0" />)html"
      u8R"html(</svg>)html");
    CHECK(svg[u8"plain"].Shape.Stroke.Dashes == List<float> {1, 2});
    CHECK(svg[u8"plain"].Shape.Stroke.DashOffset == 3);
    // In units of a tenth of the path.
    CHECK(svg[u8"scaled"].Shape.Stroke.Dashes == List<float> {5, 10});
    CHECK(svg[u8"scaled"].Shape.Stroke.DashOffset == 15);
    CHECK(svg[u8"solid"].Shape.Stroke.Dashes.empty());
  }

  TEST_CASE("SVGLayout: the bounds of text's strokes", "[Layout][SVGLayout][svg:BoundingBoxes]")
  {
    auto svg = SVGFixture(
      u8R"html(<svg stroke=red stroke-width=4><text id=plain x=10 y=20>ab</text>)html"
      u8R"html(<text id=dashed x=10 y=20 stroke-dasharray="1 50">ab</text>)html"
      u8R"html(<text id=scaled x=10 y=20 vector-effect=non-scaling-stroke transform="scale(2)">ab</text></svg>)html");
    CHECK(SVGRectText(SVGStrokeBoundingBox(svg[u8"plain"])) == "8,10 24x14");
    // As if it had no dashes.
    CHECK(SVGRectText(SVGStrokeBoundingBox(svg[u8"dashed"])) == "8,10 24x14");
    // It's half as wide in the text's own space.
    CHECK(SVGRectText(SVGStrokeBoundingBox(svg[u8"scaled"])) == "9,11 22x12");
  }

  TEST_CASE("SVGLayout: bounds leave out children whose own aren't numbers",
            "[Layout][SVGLayout][svg:BoundingBoxes]")
  {
    auto huge = utf8_string(u8"");
    for (int i = 0; i < 9; ++i)
    {
      huge += u8"scale(1e38) ";
    }
    auto svg = SVGFixture(u8"<svg><g id=g><rect width=10 height=10 transform='" + huge
                          + u8"' /><rect width=5 height=6 /></g></svg>");
    CHECK(svg.BoundsOf(u8"g") == "0,0 5x6");
  }

  TEST_CASE("SVGLayout: an outermost svg that's been panned",
            "[Layout][SVGLayout][svg:InterfaceSVGSVGElement]")
  {
    css::tests::ResolverFixture fixture {AhemDocument(u8"", u8"<svg id=s width=100 height=80></svg>")};
    auto svg = fixture.Document->GetElementById(u8"s");
    Downcast<SVGSvgElement>(Downcast<SVGElement>(*svg)).SetCurrentTranslate(PointF(3, 4));
    auto panned = SVGFixture(*fixture.Document);
    CHECK(panned[u8"s"].Transform.MapPoint(PointF(1, 1)) == PointF(4, 5));
  }

  TEST_CASE("SVGLayout: references in shadow trees and circular ones of text",
            "[Layout][SVGLayout][svg:processingURL]")
  {
    SECTION("a box in a shadow tree refers to what's in that")
    {
      css::tests::ResolverFixture fixture {
        AhemDocument(u8"", u8"<svg><clipPath id=c /></svg><div id=host></div>")};
      auto host = fixture.Document->GetElementById(u8"host");
      auto root = host->AttachShadow({}).ReleaseValue();
      REQUIRE_FALSE(root
                      ->InnerHTML(u8"<svg><clipPath id=c><rect width=5 height=5 /></clipPath></svg>"
                                  u8"<div style='clip-path:url(#c)'></div>")
                      .HasException());
      auto svg = SVGFixture(*fixture.Document);
      REQUIRE(svg.Root().RareData().BoxEffects);
      REQUIRE(svg.Root().RareData().BoxEffects->ByBox.size() == 1);
      CHECK(svg.Root().RareData().BoxEffects->ByBox.begin()->second.ClipPath->Children.size() == 1);
    }

    SECTION("a pattern isn't in the text that it paints")
    {
      auto svg = SVGFixture(
        u8R"html(<svg><pattern id=p width=5 height=5><text id=in fill=url(#p)>a</text></pattern>)html"
        u8R"html(<text id=out fill=url(#p) stroke=url(#p)>a</text></svg>)html");
      CHECK_FALSE(svg[u8"in"].Text->Boxes.front().FillServer);
      CHECK(svg[u8"out"].Text->Boxes.front().FillServer == &svg[u8"p"]);
      CHECK(svg[u8"out"].Text->Boxes.front().StrokeServer == &svg[u8"p"]);
    }

    SECTION("a clip path's own clip, and text without a size in one")
    {
      auto svg =
        SVGFixture(u8R"html(<svg><clipPath id=c style="clip-path:circle(5px)"><text id=empty></text>)html"
                   u8R"html(<rect id=r width=5 height=5 /></clipPath></svg>)html");
      // It's laid out in the box of what it clips.
      CHECK_FALSE(svg[u8"c"].ClipShape);
      auto shapes = SVGClippingShapesOf(svg[u8"c"]);
      REQUIRE(shapes.size() == 1);
      CHECK(shapes.front().Shape == &svg[u8"r"]);
    }
  }
}
