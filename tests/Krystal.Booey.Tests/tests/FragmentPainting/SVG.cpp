#include "Krystal.Booey.Tests/FragmentSceneTestUtils.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/CSS/HighlightApi/Highlight.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Platform/Events/PlatformKeyboardEvent.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarThemeAdwaita.hpp"

#include <initializer_list>
#include <string>

namespace krys::boo::tests
{
  namespace
  {
    /// @brief How much the edges of groups in SVG can differ by: the render tree clips a group to its bounds,
    /// between pixels, which fades them.
    constexpr auto FadedGroupEdges = 32u;

    /// @brief How different glyphs can be from the shapes they look like: their edges are to the nearest
    /// sixty-fourth of a pixel.
    constexpr uint32 SVGTextTolerance = 6u;

    /// @brief @p content in a 280x160 `<svg>` whose text is in 20px squares, with @p style.
    KRYS_NODISCARD utf8_string SVGScene(utf8_stringview content, utf8_stringview style = u8"")
    {
      auto scene =
        utf8_string(u8"<style>body{margin:0}text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}"
                    u8"text,tspan{text-decoration-thickness:4px}");
      scene += style;
      scene += u8"</style><svg width=280 height=160 style='display:block;background:#eee'>";
      scene += content;
      scene += u8"</svg>";
      return scene;
    }

    /// @brief Checks that the new pipeline paints the first of each of @p pairs, the content of an
    /// SVGScene(), as the render tree paints the second.
    void CheckSVGScenesPaintLike(const std::string &name,
                                 std::initializer_list<Pair<utf8_stringview, utf8_stringview>> pairs)
    {
      REQUIRE(AddSquareFont());
      for (size_t index = 0; index < pairs.size(); ++index)
      {
        const auto &[content, reference] = pairs.begin()[index];
        CheckSceneIs(name, index, PaintSceneWithBoth(SVGScene(content)).first,
                     PaintSceneWithBoth(SVGScene(reference)).second, SVGTextTolerance);
      }
    }
  }

  TEST_CASE("FragmentPainting: SVG images match the render tree's",
            "[FragmentPainting][css-images-3][css-backgrounds-3]")
  {
    // Each is laid out at the size it's drawn at, whatever sizes others show the same image at.
    CheckFragmentPaintingMatchesRenderTree(
      "svg images",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" }</style>)html"
      u8R"html(<style>i { display: inline-block; width: 40px; height: 40px; margin-right: 6px)html"
      u8R"html(; border: 1px solid }</style><i style="background: url(&quot;data:image/svg+xm)html"
      u8R"html(l,%3Csvg xmlns='http://www.w3.org/2000/svg' width='16' height='16'%3E%3Cpath d)html"
      u8R"html(='M0 0h16v16z' fill='%23238'/%3E%3Ccircle cx='5' cy='11' r='4' fill='%23c35'/%)html"
      u8R"html(3E%3C/svg%3E&quot;)"></i><i style="background: url(&quot;data:image/svg+xml,%3)html"
      u8R"html(Csvg xmlns='http://www.w3.org/2000/svg' width='16' height='16'%3E%3Cpath d='M0)html"
      u8R"html( 0h16v16z' fill='%23238'/%3E%3Ccircle cx='5' cy='11' r='4' fill='%23c35'/%3E%3)html"
      u8R"html(C/svg%3E&quot;) 0 0/10px 10px"></i><i style="background: url(&quot;data:image/)html"
      u8R"html(svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 20 10'%3E%3Cell)html"
      u8R"html(ipse cx='10' cy='5' rx='9' ry='4' fill='%23283'/%3E%3C/svg%3E&quot;) no-repeat)html"
      u8R"html("></i><i style="background: #c35; mask: url(&quot;data:image/svg+xml,%3Csvg xm)html"
      u8R"html(lns='http://www.w3.org/2000/svg' width='16' height='16'%3E%3Cpath d='M0 0h16v1)html"
      u8R"html(6z' fill='%23238'/%3E%3Ccircle cx='5' cy='11' r='4' fill='%23c35'/%3E%3C/svg%3)html"
      u8R"html(E&quot;) 0 0/13px 13px"></i><i style="border: 8px solid; border-image: url(&qu)html"
      u8R"html(ot;data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='16' hei)html"
      u8R"html(ght='16'%3E%3Cpath d='M0 0h16v16z' fill='%23238'/%3E%3Ccircle cx='5' cy='11' r)html"
      u8R"html(='4' fill='%23c35'/%3E%3C/svg%3E&quot;) 5"></i><br><img src="data:image/svg+xm)html"
      u8R"html(l,%3Csvg xmlns='http://www.w3.org/2000/svg' width='16' height='16'%3E%3Cpath d)html"
      u8R"html(='M0 0h16v16z' fill='%23238'/%3E%3Ccircle cx='5' cy='11' r='4' fill='%23c35'/%)html"
      u8R"html(3E%3C/svg%3E"> <img src="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/20)html"
      u8R"html(00/svg' width='16' height='16'%3E%3Cpath d='M0 0h16v16z' fill='%23238'/%3E%3Cc)html"
      u8R"html(ircle cx='5' cy='11' r='4' fill='%23c35'/%3E%3C/svg%3E" width=37 height=29> <i)html"
      u8R"html(mg src="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox=')html"
      u8R"html(0 0 20 10'%3E%3Cellipse cx='10' cy='5' rx='9' ry='4' fill='%23283'/%3E%3C/svg%)html"
      u8R"html(3E" width=50> <img src="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/200)html"
      u8R"html(0/svg' viewBox='0 0 20 10'%3E%3Cellipse cx='10' cy='5' rx='9' ry='4' fill='%23)html"
      u8R"html(283'/%3E%3C/svg%3E" style="object-fit: contain; width: 40px; height: 40px"> <i)html"
      u8R"html(mg src="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='16)html"
      u8R"html(' height='16'%3E%3Cpath d='M0 0h16v16z' fill='%23238'/%3E%3Ccircle cx='5' cy=')html"
      u8R"html(11' r='4' fill='%23c35'/%3E%3C/svg%3E" style="zoom: 1.5">)html");
  }

  TEST_CASE("FragmentPainting: SVG shapes match the render tree's", "[FragmentPainting][SVG]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "svg shapes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100><rect x=10 y=10 wid)html"
      u8R"html(th=50 height=30 fill=red /><circle cx=100 cy=40 r=25 fill=blue stroke=lime str)html"
      u8R"html(oke-width=5 /><path d="M130 10L180 60L140 90z" fill=orange stroke=black stroke)html"
      u8R"html(-width=3 /></svg><br><svg width=200 height=100 fill=none stroke=teal stroke-wi)html"
      u8R"html(dth=8><line x1=10 y1=10 x2=80 y2=80 stroke-linecap=round /><polyline points="1)html"
      u8R"html(00,10 130,80 160,10" stroke-linejoin=round /><polygon points="170,10 190,80 17)html"
      u8R"html(5,80" stroke-linejoin=bevel /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg strokes and opacity",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 stroke=purple strok)html"
      u8R"html(e-width=6><rect x=10 y=10 width=60 height=40 fill=gold stroke-dasharray="10 5")html"
      u8R"html( /><circle cx=120 cy=40 r=30 fill=pink stroke-dasharray="3 6" stroke-dashoffse)html"
      u8R"html(t=4 stroke-linecap=round /></svg><br><svg width=200 height=100 fill="rgb(255 0)html"
      u8R"html( 0 / 50%)" stroke="rgb(0 0 255 / 50%)" stroke-width=10><rect x=10 y=10 width=6)html"
      u8R"html(0 height=40 fill-opacity=.5 stroke-opacity=.5 /><rect x=100 y=10 width=60 heig)html"
      u8R"html(ht=40 opacity=.5 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg groups",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100><g opacity=.5><rect)html"
      u8R"html( x=10 y=10 width=60 height=40 fill=red /><rect x=40 y=30 width=60 height=40 fi)html"
      u8R"html(ll=blue /></g><g transform="translate(100 0) rotate(20)" opacity=.3><rect x=10)html"
      u8R"html( y=10 width=60 height=40 fill=red stroke=black stroke-width=6 /></g></svg><br>)html"
      u8R"html(<svg width=200 height=100 style="background:yellow"><rect x=10 y=10 width=60 h)html"
      u8R"html(eight=40 fill=red style="mix-blend-mode:multiply" /><rect x=40 y=30 width=60 h)html"
      u8R"html(eight=40 fill=cyan style="mix-blend-mode:multiply" /><g style="isolation:isola)html"
      u8R"html(te"><rect x=120 y=30 width=60 height=40 fill=cyan style="mix-blend-mode:multip)html"
      u8R"html(ly" /></g></svg>)html",
      {}, {}, FadedGroupEdges);
    CheckFragmentPaintingMatchesRenderTree(
      "svg fill rules and edges",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100><path fill-rule=eve)html"
      u8R"html(nodd d="M10 10h80v80h-80z M30 30h40v40h-40z" /><path fill-rule=nonzero d="M110)html"
      u8R"html( 10h80v80h-80z M130 30h40v40h-40z" /></svg><br><svg width=200 height=100 shape)html"
      u8R"html(-rendering=crispEdges><circle cx=50 cy=50 r=40 fill=red /><line x1=100.5 y1=10)html"
      u8R"html(.3 x2=190 y2=90 stroke=black /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg paint order and view boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 stroke-width=10 str)html"
      u8R"html(oke=blue fill=red><rect x=10 y=10 width=40 height=40 paint-order=stroke /><rec)html"
      u8R"html(t x=70 y=10 width=40 height=40 paint-order="stroke fill" /><rect x=130 y=10 wi)html"
      u8R"html(dth=40 height=40 paint-order=markers /></svg><br><svg width=200 height=100 vie)html"
      u8R"html(wBox="0 0 100 100"><rect width=100 height=100 fill=red /><circle cx=50 cy=50 r)html"
      u8R"html(=50 fill=blue /></svg><svg width=80 height=100 viewBox="0 0 100 100" preserveA)html"
      u8R"html(spectRatio=none><circle cx=50 cy=50 r=50 fill=blue /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg boxes and rounded corners",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=80 height=60 style="border:3px sol)html"
      u8R"html(id;padding:5px 10px;background:#eee"><rect x=-20 y=-20 width=200 height=200 fi)html"
      u8R"html(ll=orange opacity=.6 /></svg><svg width=60 height=60 style="overflow:visible;b)html"
      u8R"html(order:3px solid;padding:5px 10px"><circle cx=60 cy=60 r=40 fill=green opacity=)html"
      u8R"html(.6 /></svg><br><svg width=100 height=80 style="border-radius:20px"><rect width)html"
      u8R"html(=100 height=80 fill=red /></svg><svg width=80 height=60 style="border-radius:2)html"
      u8R"html(0px;border:5px solid blue;padding:5px"><rect width=100 height=80 fill=red /></)html"
      u8R"html(svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg zoom and viewports",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><div style="zoom:2"><svg width=100 height=60>)html"
      u8R"html(<rect x=5.5 y=5 width=30 height=20 fill=red stroke=blue stroke-width=2 /><circ)html"
      u8R"html(le cx=70 cy=30 r=20 /></svg></div><br><svg width=200 height=100><svg x=10 y=10)html"
      u8R"html( width=50 height=50><circle r=40 fill=red /></svg><svg x=80 y=10 width=50 heig)html"
      u8R"html(ht=50 overflow=visible><circle r=40 fill=blue opacity=.5 /></svg><svg x=140 y=)html"
      u8R"html(10 width=50 height=50 viewBox="0 0 10 10"><rect width=5 height=20 fill=green /)html"
      u8R"html(></svg></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg uses and symbols",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100><defs><rect id=r wi)html"
      u8R"html(dth=30 height=30 stroke=black /></defs><use href=#r x=10 y=10 fill=red /><use )html"
      u8R"html(href=#r x=60 y=10 fill=blue opacity=.5 /><use href=#r x=100 y=10 fill=green tr)html"
      u8R"html(ansform="rotate(10)" /></svg><br><svg width=200 height=100><symbol id=s viewBo)html"
      u8R"html(x="0 0 10 10"><circle cx=5 cy=5 r=7 /></symbol><use href=#s width=50 height=50)html"
      u8R"html( fill=red /><use href=#s x=60 width=50 height=50 fill=blue style="overflow:vis)html"
      u8R"html(ible" /></svg>)html",
      {}, {}, FadedGroupEdges);
    CheckFragmentPaintingMatchesRenderTree(
      "svg colours and visibility",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 color=teal><g fill=)html"
      u8R"html(currentColor><rect width=30 height=30 /></g><rect x=40 width=30 height=30 fill)html"
      u8R"html(=none stroke=currentColor /><rect x=80 width=30 height=30 fill="url(#missing) )html"
      u8R"html(red" /><rect x=120 width=30 height=30 fill="url(#missing)" stroke=blue /><rect)html"
      u8R"html( x=160 width=30 height=30 fill="url(#missing) none" stroke=blue /></svg><br><s)html"
      u8R"html(vg width=200 height=100><g visibility=hidden><rect width=30 height=30 /><rect )html"
      u8R"html(x=40 width=30 height=30 visibility=visible /></g><rect x=80 width=30 height=30)html"
      u8R"html( display=none /><g display=none><rect x=120 width=30 height=30 /></g></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg hidden roots and dots",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 style="visibility:h)html"
      u8R"html(idden"><rect width=30 height=30 /><rect x=40 width=30 height=30 /></svg>)html"
      u8R"html(<svg width=50 height=50 style="visibility:hidden;border:4px solid)html"
      u8R"html("><rect width=30 height=30 /></svg><br><svg width=200 height=100 stroke=red st)html"
      u8R"html(roke-width=20><path d="M20 20h0" stroke-linecap=round /><path d="M60 20h0" str)html"
      u8R"html(oke-linecap=square /><path d="M100 20h0" /><path d="M20 60z M60 60h0 M100 60h3)html"
      u8R"html(0" stroke-linecap=round opacity=.5 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg non-scaling strokes and outlines",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100><rect x=5 y=5 width)html"
      u8R"html(=20 height=20 transform="scale(3 1)" stroke=red stroke-width=6 vector-effect=n)html"
      u8R"html(on-scaling-stroke /><circle cx=30 cy=20 r=10 transform="translate(60 20) scale)html"
      u8R"html((2)" stroke=blue stroke-width=6 stroke-dasharray=4 fill=none vector-effect=non)html"
      u8R"html(-scaling-stroke /></svg><br><svg width=200 height=100><rect x=20 y=20 width=40)html"
      u8R"html( height=40 fill=red style="outline:4px solid blue" /><g style="outline:4px das)html"
      u8R"html(hed green;outline-offset:3px"><circle cx=100 cy=40 r=20 stroke=black stroke-wi)html"
      u8R"html(dth=6 /><rect x=130 y=60 width=20 height=20 /></g></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg outlines in transforms",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100><rect x=20 y=20 wid)html"
      u8R"html(th=40 height=40 fill=red style="outline:auto" /><g transform="rotate(10)"><rec)html"
      u8R"html(t x=100 y=20 width=40 height=40 fill=red style="outline:4px solid blue" transf)html"
      u8R"html(orm="rotate(10)" /></g></svg><br><svg width=200 height=100><style>rect { trans)html"
      u8R"html(form-box: fill-box; transform-origin: center; rotate: 30deg }</style><rect x=2)html"
      u8R"html(0 y=20 width=40 height=40 fill=red /><rect x=80 y=20 width=60 height=20 fill=b)html"
      u8R"html(lue style="scale:1.5" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg root effects",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 style="opacity:.5">)html"
      u8R"html(<rect x=10 y=10 width=60 height=40 fill=red /><rect x=40 y=30 width=60 height=)html"
      u8R"html(40 fill=blue /></svg><svg width=60 height=60 style="mix-blend-mode:multiply;ma)html"
      u8R"html(rgin-left:-40px"><rect width=60 height=60 fill=yellow /></svg><br><svg width=2)html"
      u8R"html(00 height=100 style="transform:rotate(10deg) scale(.8)"><rect x=10 y=10 width=)html"
      u8R"html(60 height=40 fill=red /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg root outlines and lines",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 style="outline:3px )html"
      u8R"html(solid red"><rect x=10 y=10 width=60 height=40 /></svg><svg width=20 height=20 )html"
      u8R"html(style="box-shadow:3px 3px 5px"><rect x=5 y=5 width=10 height=10 /></svg><br><p)html"
      u8R"html( style="margin:0">a<svg width=20 height=20><rect width=20 height=20 fill=red /)html"
      u8R"html(></svg>b<span style="position:relative;top:5px"><svg width=20 height=20><rect )html"
      u8R"html(width=20 height=20 fill=blue /></svg></span>c<svg width=20 height=20 style="po)html"
      u8R"html(sition:absolute"><rect width=20 height=20 fill=green /></svg></p>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg fractional and empty boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=100.5 height=80.3 style="margin-le)html"
      u8R"html(ft:0.4px"><rect width=100% height=100% fill=red /></svg><svg width=33.3 height)html"
      u8R"html(=20.7 style="padding:0.3px"><rect width=100% height=100% fill=blue /></svg><br)html"
      u8R"html(><svg width=200 height=100 viewBox="0 0 0 10"><rect width=100 height=100 /></s)html"
      u8R"html(vg><svg width=100 height=0 style="overflow:visible"><rect width=100 height=100)html"
      u8R"html( fill=red /></svg><br><svg width=0 height=50 style="overflow:visible"><rect wi)html"
      u8R"html(dth=100 height=100 fill=red /></svg><svg width=50 height=0 style="border:5px s)html"
      u8R"html(olid"><rect width=100 height=100 fill=red /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg overflowing layers and curves",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 style="overflow:vis)html"
      u8R"html(ible;opacity:.5"><rect x=150 y=50 width=90 height=90 fill=orange /><rect x=120)html"
      u8R"html( y=20 width=90 height=90 fill=blue /></svg><br><svg width=200 height=100><path)html"
      u8R"html( d="M10 80 C 40 10, 65 10, 95 80 S 150 150, 180 80" stroke=black fill=transpar)html"
      u8R"html(ent stroke-width=5 /><path d="M10 10 A 30 50 -45 0 1 162.55 62.45" stroke=red )html"
      u8R"html(fill=none /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg joins and rounded rectangles",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 stroke=black stroke)html"
      u8R"html(-width=10 fill=none><path d="M10 90L50 10L60 90" stroke-miterlimit=2 /><path d)html"
      u8R"html(="M110 90L150 10L160 90" stroke-miterlimit=20 /></svg><br><svg width=200 heigh)html"
      u8R"html(t=100><g transform="skewX(30) scale(1 .5)"><rect x=10 y=10 width=50 height=50 )html"
      u8R"html(fill=red stroke=blue stroke-width=8 /></g></svg><br><svg width=100 height=50><)html"
      u8R"html(rect width=50 height=50 rx=10 fill=red /><rect x=52 width=48 height=50 rx=30 r)html"
      u8R"html(y=10 stroke=blue stroke-width=4 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg containment and filters",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=100 height=60 style="overflow:visi)html"
      u8R"html(ble;contain:paint"><rect x=-20 y=-20 width=200 height=200 fill=orange opacity=)html"
      u8R"html(.6 /></svg><svg width=50 height=0 style="overflow:visible;border:5px solid"><r)html"
      u8R"html(ect width=60 height=60 fill=red /></svg><br><svg width=100 height=60 style="fi)html"
      u8R"html(lter:grayscale(1)"><rect x=-20 y=-20 width=200 height=200 fill=orange /></svg>)html"
      u8R"html(<br><svg width=100 height=60 style="filter:drop-shadow(5px 5px 2px blue)"><cir)html"
      u8R"html(cle cx=50 cy=30 r=20 fill=orange /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg overflowing filters",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=100 height=60 style="overflow:visi)html"
      u8R"html(ble;margin:20px;filter:grayscale(1)"><rect x=-10 y=-10 width=180 height=100 fi)html"
      u8R"html(ll=orange /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg overflowing filtered boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><div style="filter:grayscale(1)"><svg width=1)html"
      u8R"html(00 height=60 style="overflow:visible;margin:20px"><rect x=-10 y=-10 width=180 )html"
      u8R"html(height=100 fill=orange /></svg></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg positioned boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=60 height=40 style="position:absol)html"
      u8R"html(ute;left:20px;top:30px"><circle cx=30 cy=20 r=18 fill=orange /></svg><svg widt)html"
      u8R"html(h=60 height=40 style="float:right"><circle cx=30 cy=20 r=18 fill=blue /></svg>)html"
      u8R"html(<div style="display:flex"><svg width=60 height=40><circle cx=30 cy=20 r=18 fil)html"
      u8R"html(l=green /></svg></div>)html");
  }

  TEST_CASE("FragmentPainting: an svg clips each axis by its own overflow", "[FragmentPainting][SVG]")
  {
    // The render tree clips both when it clips one (KNOWN-ISSUES.md).
    auto image = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=100 height=100 style="overflow-x:c)html"
      u8R"html(lip;overflow-y:visible"><rect width=200 height=200 fill=red /></svg>)html");
    CHECK(image.first.Pixels[50u * image.first.Width + 50u] == Array<uint8, 4> {255, 0, 0, 255});
    CHECK(image.first.Pixels[150u * image.first.Width + 50u] == Array<uint8, 4> {255, 0, 0, 255});
    CHECK(image.first.Pixels[50u * image.first.Width + 150u] == Array<uint8, 4> {255, 255, 255, 255});
  }

  TEST_CASE("FragmentPainting: SVG gradients, patterns and markers match the render tree's",
            "[FragmentPainting][SVG]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradients in bounding boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=a><stop offset=0 stop-color=red /><)html"
      u8R"html(stop offset=1 stop-color=blue /></linearGradient><rect x=10 y=10 width=120 hei)html"
      u8R"html(ght=60 fill=url(#a) /><circle cx=200 cy=50 r=40 fill=url(#a) /><path d="M10 10)html"
      u8R"html(0h100v60z" fill=url(#a) /><rect x=140 y=110 width=120 height=60 fill=none stro)html"
      u8R"html(ke=url(#a) stroke-width=12 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradients in user space",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=a gradientUnits=userSpaceOnUse x1=2)html"
      u8R"html(0 y1=20 x2=50% y2=50%><stop offset=.2 stop-color=lime /><stop offset=.8 stop-c)html"
      u8R"html(olor=navy /></linearGradient><rect x=10 y=10 width=120 height=60 fill=url(#a) )html"
      u8R"html(/><rect x=150 y=10 width=120 height=60 fill=url(#a) /><rect x=10 y=100 width=2)html"
      u8R"html(60 height=80 fill=url(#a) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradient spreads",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=a x1=.3 x2=.6 spreadMethod=reflect>)html"
      u8R"html(<stop offset=0 stop-color=red /><stop offset=1 stop-color=blue /></linearGradi)html"
      u8R"html(ent><linearGradient id=b x1=.3 x2=.6 spreadMethod=repeat><stop offset=0 stop-c)html"
      u8R"html(olor=red /><stop offset=1 stop-color=blue /></linearGradient><linearGradient i)html"
      u8R"html(d=c x1=.3 x2=.6><stop offset=0 stop-color=red /><stop offset=1 stop-color=blue)html"
      u8R"html( /></linearGradient><rect x=10 y=10 width=280 height=50 fill=url(#a) /><rect x)html"
      u8R"html(=10 y=70 width=280 height=50 fill=url(#b) /><rect x=10 y=130 width=280 height=)html"
      u8R"html(50 fill=url(#c) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg radial gradients",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><radialGradient id=a><stop offset=0 stop-color=white /)html"
      u8R"html(><stop offset=1 stop-color=green /></radialGradient><radialGradient id=b fx=.3)html"
      u8R"html( fy=.3 fr=.1 r=.4><stop offset=0 stop-color=yellow /><stop offset=1 stop-color)html"
      u8R"html(=purple /></radialGradient><rect x=10 y=10 width=130 height=80 fill=url(#a) />)html"
      u8R"html(<circle cx=220 cy=60 r=50 fill=url(#b) /><ellipse cx=100 cy=150 rx=90 ry=40 fi)html"
      u8R"html(ll=url(#b) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg transformed gradients",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><radialGradient id=a gradientUnits=userSpaceOnUse cx=1)html"
      u8R"html(00 cy=80 r=40 spreadMethod=repeat gradientTransform="rotate(20) scale(1.5 1)">)html"
      u8R"html(<stop offset=0 stop-color=white /><stop offset=1 stop-color=green /></radialGr)html"
      u8R"html(adient><rect x=10 y=10 width=280 height=180 fill=url(#a) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradient templates",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=base gradientTransform="rotate(45 .)html"
      u8R"html(5 .5)" spreadMethod=reflect><stop offset=0 stop-color=red stop-opacity=.5 /><s)html"
      u8R"html(top offset=.5 stop-color=yellow /><stop offset=1 stop-color=blue /></linearGra)html"
      u8R"html(dient><linearGradient id=a href=#base x2=.5 /><radialGradient id=b href=#a r=.)html"
      u8R"html(3 /><rect x=10 y=10 width=120 height=80 fill=url(#a) /><rect x=150 y=10 width=)html"
      u8R"html(120 height=80 fill=url(#b) /><rect x=10 y=110 width=120 height=80 fill=url(#ba)html"
      u8R"html(se) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradients on lines, and fallbacks",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=a><stop offset=0 stop-color=red /><)html"
      u8R"html(stop offset=1 stop-color=blue /></linearGradient><line x1=10 y1=20 x2=200 y2=2)html"
      u8R"html(0 stroke=url(#a) stroke-width=10 /><line x1=10 y1=50 x2=200 y2=50 stroke="url()html"
      u8R"html(#a) green" stroke-width=10 /><path d="M10 80L200 100" stroke=url(#a) stroke-wi)html"
      u8R"html(dth=10 /><rect x=10 y=120 width=50 height=50 fill="url(#none) orange" /><rect )html"
      u8R"html(x=80 y=120 width=50 height=50 fill="url(#none) none" /><rect x=150 y=120 width)html"
      u8R"html(=50 height=50 fill=url(#none) stroke=black /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradients with few stops or no length",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=none /><linearGradient id=one><stop)html"
      u8R"html( offset=.5 stop-color=teal /></linearGradient><linearGradient id=flat gradient)html"
      u8R"html(Transform=scale(0)><stop offset=0 stop-color=red /><stop offset=1 stop-color=b)html"
      u8R"html(lue /></linearGradient><linearGradient id=same x1=.5 x2=.5><stop offset=0 stop)html"
      u8R"html(-color=red /><stop offset=1 stop-color=blue /></linearGradient><radialGradient)html"
      u8R"html( id=r0 r=0><stop offset=0 stop-color=red /><stop offset=1 stop-color=blue /></)html"
      u8R"html(radialGradient><rect x=10 y=10 width=50 height=50 fill="url(#none) gold" strok)html"
      u8R"html(e=black /><rect x=70 y=10 width=50 height=50 fill=url(#one) /><rect x=130 y=10)html"
      u8R"html( width=50 height=50 fill="url(#flat) gold" /><rect x=190 y=10 width=50 height=)html"
      u8R"html(50 fill=url(#same) /><rect x=10 y=80 width=50 height=50 fill=url(#r0) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradient opacities and dots",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=a><stop offset=0 stop-color=red /><)html"
      u8R"html(stop offset=1 stop-color=blue /></linearGradient><g opacity=.5><rect x=10 y=10)html"
      u8R"html( width=120 height=60 fill=url(#a) fill-opacity=.5 stroke=url(#a) stroke-width=)html"
      u8R"html(10 stroke-opacity=.7 /></g><path d="M20 100h60v60h-60zM40 120h20v20h-20z" fill)html"
      u8R"html(=url(#a) fill-rule=evenodd /><path d="M150 120h0M200 120h0" stroke=url(#a) str)html"
      u8R"html(oke-width=30 stroke-linecap=round /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradients on non-scaling strokes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200 viewBox="0 0 30 20"><linearGradient id=a><stop offset=)html"
      u8R"html(0 stop-color=red /><stop offset=1 stop-color=blue /></linearGradient><rect x=2)html"
      u8R"html( y=2 width=10 height=6 fill=none stroke=url(#a) stroke-width=8 vector-effect=n)html"
      u8R"html(on-scaling-stroke /><ellipse cx=20 cy=10 rx=6 ry=8 fill=url(#a) stroke=url(#a))html"
      u8R"html( stroke-width=10 vector-effect=non-scaling-stroke transform="rotate(20 20 10)")html"
      u8R"html( /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg patterns",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=a width=20 height=20 patternUnits=userSpac)html"
      u8R"html(eOnUse><rect width=10 height=10 fill=red /><circle cx=15 cy=15 r=5 fill=blue /)html"
      u8R"html(></pattern><rect x=10 y=10 width=120 height=80 fill=url(#a) /><circle cx=220 c)html"
      u8R"html(y=60 r=50 fill=url(#a) /><rect x=20 y=120 width=200 height=60 fill=none stroke)html"
      u8R"html(=url(#a) stroke-width=20 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg patterns in bounding boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=a width=.25 height=.5><rect width=10 heigh)html"
      u8R"html(t=10 fill=red /><circle cx=15 cy=15 r=5 fill=blue /></pattern><rect x=10 y=10 )html"
      u8R"html(width=120 height=80 fill=url(#a) /><circle cx=220 cy=60 r=50 fill=url(#a) /></)html"
      u8R"html(svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg pattern contents in bounding boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=a width=.25 height=.25 patternContentUnits)html"
      u8R"html(=objectBoundingBox><rect width=.1 height=.1 fill=red /><circle cx=.15 cy=.15 r)html"
      u8R"html(=.05 fill=blue /></pattern><rect x=10 y=10 width=120 height=80 fill=url(#a) />)html"
      u8R"html(<circle cx=220 cy=60 r=50 fill=url(#a) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg pattern view boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=a width=30 height=20 patternUnits=userSpac)html"
      u8R"html(eOnUse viewBox="0 0 10 10"><path d="M0 0L10 10M10 0L0 10" stroke=green /></pat)html"
      u8R"html(tern><pattern id=b width=30 height=20 patternUnits=userSpaceOnUse viewBox="0 0)html"
      u8R"html( 10 10" preserveAspectRatio=none><path d="M0 0L10 10M10 0L0 10" stroke=green /)html"
      u8R"html(></pattern><rect x=10 y=10 width=120 height=80 fill=url(#a) /><rect x=150 y=10)html"
      u8R"html( width=120 height=80 fill=url(#b) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg transformed patterns",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=a x=5 y=5 width=20 height=20 patternUnits=)html"
      u8R"html(userSpaceOnUse patternTransform="rotate(30) scale(1.5)"><rect width=10 height=)html"
      u8R"html(10 fill=red /></pattern><rect x=10 y=10 width=280 height=180 fill=url(#a) /></)html"
      u8R"html(svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg pattern templates",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=base width=20 height=20 patternUnits=userS)html"
      u8R"html(paceOnUse><rect width=10 height=10 fill=red /></pattern><pattern id=a href=#ba)html"
      u8R"html(se width=30 /><pattern id=b href=#a patternTransform=skewX(20)><title>t</title)html"
      u8R"html(></pattern><pattern id=c href=#base><circle cx=10 cy=10 r=8 fill=orange /></pa)html"
      u8R"html(ttern><rect x=10 y=10 width=80 height=80 fill=url(#a) /><rect x=100 y=10 width)html"
      u8R"html(=80 height=80 fill=url(#b) /><rect x=190 y=10 width=80 height=80 fill=url(#c) )html"
      u8R"html(/></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradients and patterns in patterns",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=g><stop offset=0 stop-color=red /><)html"
      u8R"html(stop offset=1 stop-color=blue /></linearGradient><pattern id=in width=4 height)html"
      u8R"html(=4 patternUnits=userSpaceOnUse><rect width=2 height=2 fill=black /></pattern><)html"
      u8R"html(pattern id=a width=40 height=40 patternUnits=userSpaceOnUse><rect width=30 hei)html"
      u8R"html(ght=30 fill=url(#g) /><circle cx=15 cy=15 r=10 fill=url(#in) /></pattern><rect)html"
      u8R"html( x=10 y=10 width=280 height=180 fill=url(#a) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg patterns without effect",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=none width=10 height=10 /><pattern id=zero)html"
      u8R"html( width=0 height=10 patternUnits=userSpaceOnUse><rect width=10 height=10 /></pa)html"
      u8R"html(ttern><pattern id=empty width=10 height=10 patternUnits=userSpaceOnUse viewBox)html"
      u8R"html(="0 0 0 10"><rect width=10 height=10 /></pattern><pattern id=flat width=10 hei)html"
      u8R"html(ght=10 patternUnits=userSpaceOnUse patternTransform=scale(0)><rect width=10 he)html"
      u8R"html(ight=10 /></pattern><rect x=10 y=10 width=50 height=50 fill="url(#none) gold" )html"
      u8R"html(/><rect x=70 y=10 width=50 height=50 fill="url(#zero) gold" /><rect x=130 y=10)html"
      u8R"html( width=50 height=50 fill="url(#empty) gold" /><rect x=190 y=10 width=50 height)html"
      u8R"html(=50 fill="url(#flat) gold" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg pattern units",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=a width=20 height=20 patternUnits=userSpac)html"
      u8R"html(eOnUse viewBox="0 0 20 20" patternContentUnits=objectBoundingBox><rect width=1)html"
      u8R"html(0 height=10 fill=red /></pattern><pattern id=b width=20 height=20 patternUnits)html"
      u8R"html(=userSpaceOnUse patternContentUnits=objectBoundingBox><rect width=.1 height=.1)html"
      u8R"html( fill=red /></pattern><rect x=10 y=10 width=100 height=80 fill=url(#a) /><rect)html"
      u8R"html( x=130 y=10 width=100 height=80 fill=url(#b) /><line x1=10 y1=120 x2=200 y2=12)html"
      u8R"html(0 stroke="url(#b) lime" stroke-width=10 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg patterns on non-scaling strokes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200 viewBox="0 0 60 40"><pattern id=a width=5 height=5 pat)html"
      u8R"html(ternUnits=userSpaceOnUse><rect width=3 height=3 fill=red opacity=.5 /></patter)html"
      u8R"html(n><g transform="rotate(10)"><rect x=5 y=5 width=40 height=20 fill=url(#a) stro)html"
      u8R"html(ke=url(#a) stroke-width=20 vector-effect=non-scaling-stroke fill-opacity=.8 />)html"
      u8R"html(</g></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg markers",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=m viewBox="0 0 10 10" refX=5 refY=5 markerW)html"
      u8R"html(idth=6 markerHeight=6 orient=auto><path d="M0 0L10 5L0 10z" fill=red /></marke)html"
      u8R"html(r><path d="M20 20L80 20L80 80L20 80" fill=none stroke=black stroke-width=3 mar)html"
      u8R"html(ker-start=url(#m) marker-mid=url(#m) marker-end=url(#m) /><polyline points="12)html"
      u8R"html(0,20 180,40 150,90" fill=none stroke=black marker-mid=url(#m) marker-end=url(#)html"
      u8R"html(m) /><line x1=200 y1=20 x2=280 y2=80 stroke=blue stroke-width=4 marker-end=url)html"
      u8R"html((#m) /><polygon points="40,110 100,120 60,170" fill=none stroke=black marker-s)html"
      u8R"html(tart=url(#m) marker-mid=url(#m) marker-end=url(#m) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg marker directions",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=m refX=5 refY=5 markerWidth=10 markerHeight)html"
      u8R"html(=10 orient=auto-start-reverse markerUnits=userSpaceOnUse><path d="M0 0L10 5L0 )html"
      u8R"html(10z" fill=green /></marker><marker id=n markerWidth=10 markerHeight=10 orient=)html"
      u8R"html(45 markerUnits=userSpaceOnUse><rect width=20 height=6 fill=blue /></marker><ma)html"
      u8R"html(rker id=o style="overflow:visible" markerWidth=10 markerHeight=10 orient=1rad>)html"
      u8R"html(<rect width=20 height=6 fill=orange opacity=.5 /></marker><path d="M20 20h80v6)html"
      u8R"html(0" fill=none stroke=black stroke-width=5 style="marker:url(#m)" /><path d="M15)html"
      u8R"html(0 20h80v60" fill=none stroke=black style="marker:url(#n)" /><path d="M20 120h8)html"
      u8R"html(0v60" fill=none stroke=black style="marker:url(#o)" /></svg>)html",
      {}, {}, FadedGroupEdges);
    CheckFragmentPaintingMatchesRenderTree(
      "svg marker reference points",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=m viewBox="0 0 20 10" refX=center refY=bott)html"
      u8R"html(om markerWidth=30 markerHeight=10 markerUnits=userSpaceOnUse preserveAspectRat)html"
      u8R"html(io="xMinYMid slice"><rect width=20 height=10 fill=red /><circle cx=10 cy=5 r=5)html"
      u8R"html( fill=blue /></marker><marker id=p refX=50% refY=100% markerWidth=20 markerHei)html"
      u8R"html(ght=10 markerUnits=userSpaceOnUse opacity=.5><rect width=30 height=10 fill=red)html"
      u8R"html( /><circle cx=10 cy=5 r=5 fill=blue /></marker><path d="M50 50h80v60" fill=non)html"
      u8R"html(e stroke=black style="marker:url(#m)" /><path d="M180 50h80v60" fill=none stro)html"
      u8R"html(ke=black style="marker:url(#p)" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg markers in markers",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=in markerWidth=4 markerHeight=4 refX=2 refY)html"
      u8R"html(=2 markerUnits=userSpaceOnUse><circle cx=2 cy=2 r=2 fill=lime /></marker><mark)html"
      u8R"html(er id=m markerWidth=20 markerHeight=20 refX=10 refY=10 markerUnits=userSpaceOn)html"
      u8R"html(Use><path d="M4 4h12v12" fill=none stroke=red style="marker:url(#in)" /></mark)html"
      u8R"html(er><path d="M50 50h80v60" fill=none stroke=black style="marker:url(#m)" /></sv)html"
      u8R"html(g>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg markers on curves and closed paths",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=m markerWidth=10 markerHeight=10 refX=5 ref)html"
      u8R"html(Y=5><circle cx=5 cy=5 r=4 fill=red /></marker><path d="M20 20h40v40z M100 20h4)html"
      u8R"html(0v40z" fill=none stroke=black style="marker:url(#m)" /><path d="M20 100h40v40M)html"
      u8R"html(100 100c20 20 40 20 60 0q20 40 40 0" fill=none stroke=black style="marker:url()html"
      u8R"html(#m)" /><path d="M240 40h0h20h0v30" fill=none stroke=black stroke-width=2 style)html"
      u8R"html(="marker:url(#m)" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg marker painting orders",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=m markerWidth=10 markerHeight=10 refX=5 ref)html"
      u8R"html(Y=5><circle cx=5 cy=5 r=4 fill=red /></marker><path d="M20 20h40v40" fill=none)html"
      u8R"html( stroke-width=2 style="marker:url(#m)" /><path d="M100 20h40v40" fill=none str)html"
      u8R"html(oke=black stroke-width=6 paint-order=markers style="marker:url(#m)" /><path d=)html"
      u8R"html("M180 20h40v40" fill=teal stroke=black stroke-width=6 style="paint-order:strok)html"
      u8R"html(e markers;marker:url(#m)" fill-opacity=.5 /><path d="M20 100h40v40" fill=none )html"
      u8R"html(stroke=black visibility=hidden style="marker:url(#m)" /><rect x=100 y=100 widt)html"
      u8R"html(h=40 height=40 style="marker:url(#m)" /><path d="M180 100h40v40" fill=none str)html"
      u8R"html(oke=black opacity=.5 stroke-width=3 style="marker:url(#m)" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg markers without a viewport or view box",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=z markerWidth=0 markerHeight=10 style=overf)html"
      u8R"html(low:visible><rect width=10 height=10 /></marker><marker id=e viewBox="0 0 0 10)html"
      u8R"html(" style=overflow:visible><rect width=10 height=10 /></marker><path d="M20 20h4)html"
      u8R"html(0v40" fill=none stroke=black style="marker:url(#z)" /><path d="M100 20h40v40" )html"
      u8R"html(fill=none stroke=black style="marker:url(#e)" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg marker outlines",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=m markerWidth=10 markerHeight=10 refX=5 ref)html"
      u8R"html(Y=5 style="outline:2px solid blue"><circle cx=5 cy=5 r=4 fill=red /></marker><)html"
      u8R"html(path d="M40 40h80v40" fill=none stroke=black style="outline:1px solid green;ma)html"
      u8R"html(rker:url(#m)" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg resources in another svg",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=60><rect x=10 y=10 width=100 height=40 fill=url(#later) />)html"
      u8R"html(<path d="M150 30h80" stroke=black marker-end=url(#m) /></svg><br><svg width=30)html"
      u8R"html(0 height=60><linearGradient id=later><stop offset=0 stop-color=red /><stop off)html"
      u8R"html(set=1 stop-color=blue /></linearGradient><marker id=m markerWidth=20 markerHei)html"
      u8R"html(ght=20 refX=10 refY=10><circle cx=10 cy=10 r=8 fill=orange /></marker></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg resources that are not displayed",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><defs style="display:none"><linearGradient id=a style=)html"
      u8R"html("display:none"><stop offset=0 stop-color=red /><stop offset=1 stop-color=blue )html"
      u8R"html(style="display:none" /></linearGradient></defs><g display=none><pattern id=p w)html"
      u8R"html(idth=10 height=10 patternUnits=userSpaceOnUse><rect width=5 height=5 fill=gree)html"
      u8R"html(n /></pattern><marker id=m style="display:none" markerWidth=10 markerHeight=10)html"
      u8R"html(><rect width=8 height=8 fill=orange /></marker></g><rect x=10 y=10 width=100 h)html"
      u8R"html(eight=60 fill=url(#a) /><rect x=130 y=10 width=100 height=60 fill=url(#p) /><p)html"
      u8R"html(ath d="M20 120h80" stroke=black marker-end=url(#m) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg resources in uses",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><symbol id=s viewBox="0 0 50 50"><linearGradient id=a>)html"
      u8R"html(<stop offset=0 stop-color=currentColor /><stop offset=1 stop-color=blue /></li)html"
      u8R"html(nearGradient><rect width=50 height=50 fill=url(#a) /></symbol><g id=g><pattern)html"
      u8R"html( id=p width=10 height=10 patternUnits=userSpaceOnUse><rect width=5 height=5 fi)html"
      u8R"html(ll=green /></pattern><rect width=40 height=40 fill=url(#p) /></g><use href=#s )html"
      u8R"html(x=60 width=50 height=80 style="color:red" /><use href=#g x=150 y=20 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg resources and currentcolor",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200 style="color:purple"><pattern id=p width=20 height=20 )html"
      u8R"html(patternUnits=userSpaceOnUse><rect width=10 height=10 fill=currentColor /></pat)html"
      u8R"html(tern><linearGradient id=a color=orange><stop offset=0 stop-color=currentColor )html"
      u8R"html(/><stop offset=1 stop-color=currentColor stop-opacity=0 /></linearGradient><re)html"
      u8R"html(ct x=10 y=10 width=100 height=60 fill=url(#p) color=red /><rect x=130 y=10 wid)html"
      u8R"html(th=100 height=60 fill=url(#a) color=red /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg circular resources",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=p width=20 height=20 patternUnits=userSpac)html"
      u8R"html(eOnUse><rect width=20 height=20 fill="url(#p) gold" /><rect width=10 height=10)html"
      u8R"html( fill=red /></pattern><marker id=m markerWidth=20 markerHeight=20 refX=10 refY)html"
      u8R"html(=10><path d="M2 10h14v6" stroke=green fill=none style="marker:url(#m)" /></mar)html"
      u8R"html(ker><rect x=10 y=10 width=100 height=60 fill=url(#p) /><path d="M150 50h80" st)html"
      u8R"html(roke=black marker-end=url(#m) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg pattern percentages",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=p width=10% height=10% patternUnits=userSp)html"
      u8R"html(aceOnUse><rect width=5% height=5% fill=red /></pattern><rect x=10 y=10 width=2)html"
      u8R"html(80 height=100 fill=url(#p) /><svg x=20 y=120 width=200 height=60 viewBox="0 0 )html"
      u8R"html(100 30"><pattern id=q width=10% height=10% patternUnits=userSpaceOnUse><rect w)html"
      u8R"html(idth=5% height=5% fill=blue /></pattern><rect width=100 height=30 fill=url(#q))html"
      u8R"html( /></svg></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg patterns and gradients in a scaled box",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><d)html"
      u8R"html(iv style="width:200px;height:150px;overflow:hidden;transform:scale(1.5);transf)html"
      u8R"html(orm-origin:0 0"><svg width=200 height=133><pattern id=p width=7 height=7 patte)html"
      u8R"html(rnUnits=userSpaceOnUse><circle cx=3.5 cy=3.5 r=3 fill=red /></pattern><linearG)html"
      u8R"html(radient id=a><stop offset=0 stop-color=red /><stop offset=1 stop-color=blue />)html"
      u8R"html(</linearGradient><rect x=10 y=10 width=80 height=100 fill=url(#p) /><rect x=10)html"
      u8R"html(0 y=10 width=80 height=100 fill=url(#a) /></svg></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg outlines of groups with outlines in them",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><svg x=20 y=20 width=100 height=80 style="outline:2px )html"
      u8R"html(solid green"><rect x=40 y=40 width=100 height=100 fill=gold style="outline:3px)html"
      u8R"html( solid blue" /></svg><svg x=150 y=20 width=100 height=80 style="outline:2px so)html"
      u8R"html(lid green;overflow:visible"><rect x=40 y=40 width=100 height=100 fill=gold sty)html"
      u8R"html(le="outline:3px solid blue" /></svg></svg>)html");
  }

  TEST_CASE("FragmentPainting: SVG groups' layers show the outlines in them", "[FragmentPainting][SVG]")
  {
    // The render tree clips them (KNOWN-ISSUES.md).
    auto image = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=100><g opacity=.5><rect x=20 y=20 width=40 height=40 fill=)html"
      u8R"html(gold style="outline:3px solid blue;outline-offset:6px" /></g><rect x=120 y=20 )html"
      u8R"html(width=40 height=40 fill=gold style="outline:3px solid blue;outline-offset:6px;)html"
      u8R"html(opacity:.5" /><marker id=m markerWidth=8 markerHeight=8 refX=4 refY=4 markerUn)html"
      u8R"html(its=userSpaceOnUse style="outline:3px solid blue;outline-offset:1px"><rect wid)html"
      u8R"html(th=8 height=8 fill=red /></marker><path d="M210 40h40" stroke=black marker-sta)html"
      u8R"html(rt=url(#m) opacity=.5 /></svg>)html");
    auto pixel = [&](size_t x, size_t y)
    {
      return image.first.Pixels[y * image.first.Width + x];
    };
    // A translucent group's shape has its outline 6 pixels out, as translucent as the group.
    CHECK(pixel(12, 40) == Array<uint8, 4> {127, 127, 255, 255});
    // A translucent shape's own isn't part of what's translucent.
    CHECK(pixel(112, 40) == Array<uint8, 4> {0, 0, 255, 255});
    // A translucent path's marker has its outline past its viewport.
    CHECK(pixel(203, 40) == Array<uint8, 4> {127, 127, 255, 255});
    CHECK(pixel(216, 40) == Array<uint8, 4> {127, 127, 255, 255});
  }

  TEST_CASE("FragmentPainting: SVG patterns' content units", "[FragmentPainting][SVG]")
  {
    // Fractions of the bounding box, unless it has a view box, even one that changes nothing.
    // @see https://svgwg.org/svg2-draft/pservers.html#PatternElementPatternContentUnitsAttribute
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=200 height=100><pattern id=a width=20 height=20 patternUnits=userSpac)html"
      u8R"html(eOnUse patternContentUnits=objectBoundingBox viewBox="0 0 20 20"><rect width=1)html"
      u8R"html(0 height=10 fill=red /></pattern><pattern id=b width=20 height=20 patternUnits)html"
      u8R"html(=userSpaceOnUse patternContentUnits=objectBoundingBox><rect width=10 height=10)html"
      u8R"html( fill=blue /></pattern><rect width=100 height=40 fill=url(#a) /><rect y=50 wid)html"
      u8R"html(th=100 height=40 fill=url(#b) /></svg>)html");
    for (const auto &image : {painted, renderTree})
    {
      auto pixel = [&](size_t x, size_t y)
      {
        return image.Pixels[y * image.Width + x];
      };
      CHECK(pixel(5, 5) == Array<uint8, 4> {255, 0, 0, 255});
      CHECK(pixel(15, 5) == Array<uint8, 4> {255, 255, 255, 255});
      CHECK(pixel(5, 55) == Array<uint8, 4> {0, 0, 255, 255});
      CHECK(pixel(15, 55) == Array<uint8, 4> {0, 0, 255, 255});
    }
  }

  TEST_CASE("FragmentPainting: SVG clip paths match the render tree's",
            "[FragmentPainting][SVG][css-masking:the-clip-path]")
  {
    // Of one path, or shapes with or without clip paths of their own, `use`s of them, in user space or the
    // bounding box, on shapes, groups, inner `<svg>`s, markers and an outermost one. One with nothing in it
    // clips everything, and a reference to anything else nothing.
    CheckScenesMatchRenderTree(
      "svg-clip-paths",
      {u8R"html(<svg width=280 height=180><clipPath id=c><rect x=20 y=20 width=50 height=40 />)html"
       u8R"html(</clipPath><rect width=100 height=80 fill=gold clip-path=url(#c) />)html"
       u8R"html(<g transform=translate(120) clip-path=url(#c)><rect width=60 height=80 fill=teal />)html"
       u8R"html(<circle cx=70 cy=40 r=30 fill=tomato /></g>)html"
       u8R"html(<rect y=90 width=100 height=80 fill=gold transform="rotate(10)" clip-path=url(#d) />)html"
       u8R"html(<clipPath id=d clipPathUnits=objectBoundingBox><circle cx=.5 cy=.5 r=.5 /></clipPath>)html"
       u8R"html(</svg>)html",
       u8R"html(<svg width=280 height=180><clipPath id=c><rect x=10 y=10 width=50 height=40 />)html"
       u8R"html(<circle cx=60 cy=50 r=30 /></clipPath>)html"
       u8R"html(<rect width=130 height=80 fill=gold clip-path=url(#c) />)html"
       u8R"html(<g transform=translate(120) clip-path=url(#c)><rect width=60 height=80 fill=teal />)html"
       u8R"html(<circle cx=70 cy=40 r=30 fill=tomato /></g><clipPath id=e clip-rule=evenodd>)html"
       u8R"html(<path d="M10 100h80v60h-80zM30 110h40v40h-40z" /></clipPath>)html"
       u8R"html(<rect y=90 width=200 height=80 fill=purple clip-path=url(#e) /></svg>)html",
       u8R"html(<svg width=280 height=180><clipPath id=a><rect x=30 y=20 width=50 height=40 />)html"
       u8R"html(</clipPath><clipPath id=b clip-path=url(#a)><circle cx=50 cy=50 r=30 /></clipPath>)html"
       u8R"html(<rect width=100 height=80 fill=gold clip-path=url(#b) /><clipPath id=k>)html"
       u8R"html(<circle cx=50 cy=50 r=30 clip-path=url(#a) /><rect x=80 y=50 width=20 height=20 />)html"
       u8R"html(</clipPath><rect x=0 width=100 height=80 fill=teal clip-path=url(#k) )html"
       u8R"html(transform=translate(110) /></svg>)html",
       u8R"html(<svg width=280 height=180><defs><circle id=s cx=40 cy=40 r=30 /></defs><clipPath id=c>)html"
       u8R"html(<use href=#s x=10 y=5 /></clipPath>)html"
       u8R"html(<rect width=100 height=80 fill=gold clip-path=url(#c) /><clipPath id=d>)html"
       u8R"html(<use href=#s transform=scale(.5) /><use href=#s x=60 y=10 /></clipPath>)html"
       u8R"html(<rect width=130 height=80 fill=teal clip-path=url(#d) transform=translate(110) />)html"
       u8R"html(<clipPath id=f><g><rect width=300 height=300 /></g></clipPath>)html"
       u8R"html(<rect y=90 width=100 height=80 fill=red clip-path=url(#f) /></svg>)html",
       u8R"html(<svg width=280 height=180><clipPath id=e></clipPath>)html"
       u8R"html(<rect width=100 height=80 fill=gold clip-path=url(#e) />)html"
       u8R"html(<rect x=110 width=50 height=80 fill=gold clip-path=url(#missing) />)html"
       u8R"html(<linearGradient id=g /><rect x=170 width=50 height=80 fill=gold clip-path=url(#g) />)html"
       u8R"html(<clipPath id=h><rect width=40 height=40 visibility=hidden y=90 />)html"
       u8R"html(<rect x=50 y=100 width=40 height=40 />)html"
       u8R"html(<rect x=0 y=100 width=40 height=40 display=none /></clipPath>)html"
       u8R"html(<rect y=90 width=200 height=80 fill=teal clip-path=url(#h) /></svg>)html",
       u8R"html(<svg width=280 height=180><rect width=280 height=60 y=30 fill=lightblue />)html"
       u8R"html(<clipPath id=c><circle cx=50 cy=50 r=40 /></clipPath><clipPath id=c2>)html"
       u8R"html(<circle cx=50 cy=50 r=40 /><rect width=30 height=30 /></clipPath>)html"
       u8R"html(<g opacity=.5 clip-path=url(#c)><rect width=60 height=60 fill=red />)html"
       u8R"html(<rect x=30 y=30 width=60 height=60 fill=blue /></g>)html"
       u8R"html(<g opacity=.5 clip-path=url(#c2) transform=translate(100)>)html"
       u8R"html(<rect width=60 height=60 fill=red /><rect x=30 y=30 width=60 height=60 fill=blue />)html"
       u8R"html(</g><rect x=200 width=80 height=90 fill=gold style="mix-blend-mode:multiply;)html"
       u8R"html(clip-path:circle(30px)" /></svg>)html",
       u8R"html(<svg width=280 height=180><clipPath id=c><rect x=5 y=5 width=30 height=50 />)html"
       u8R"html(<rect x=30 y=20 width=30 height=50 /></clipPath>)html"
       u8R"html(<svg x=20 y=10 width=100 height=80 viewBox="0 0 50 40" clip-path=url(#c)>)html"
       u8R"html(<rect width=50 height=40 fill=gold /></svg>)html"
       u8R"html(<marker id=m markerWidth=20 markerHeight=20 refX=10 refY=10 )html"
       u8R"html(markerUnits=userSpaceOnUse clip-path=url(#cm)><rect width=20 height=20 fill=red />)html"
       u8R"html(</marker><clipPath id=cm><circle cx=10 cy=10 r=8 /></clipPath>)html"
       u8R"html(<path d="M150 40h60v60" fill=none stroke=black style=marker:url(#m) /></svg>)html",
       u8R"html(<svg width=280 height=180>)html"
       u8R"html(<rect width=90 height=70 x=10 y=10 fill=gold style="clip-path:circle()" />)html"
       u8R"html(<rect width=70 height=50 x=120 y=20 fill=gold stroke=teal stroke-width=20 )html"
       u8R"html(style="clip-path:inset(5px round 10px)" />)html"
       u8R"html(<rect width=70 height=50 x=20 y=110 fill=gold stroke=teal stroke-width=20 )html"
       u8R"html(style="clip-path:inset(5px round 10px) fill-box" />)html"
       u8R"html(<rect x=120 y=100 width=150 height=70 fill=purple style="clip-path:ellipse(25% 25%) )html"
       u8R"html(view-box" /></svg>)html",
       u8R"html(<svg width=120 height=90 style="background:lightblue;clip-path:url(#c)">)html"
       u8R"html(<clipPath id=c><circle cx=60 cy=50 r=35 /></clipPath>)html"
       u8R"html(<rect width=100 height=70 fill=gold />)html"
       u8R"html(</svg> <svg width=120 height=90 style="background:lightblue;clip-path:circle(40px)">)html"
       u8R"html(<rect width=100 height=70 fill=gold /></svg>)html"});
    // On boxes, in their border boxes, zoomed with them.
    CheckScenesMatchRenderTree(
      "svg-clip-paths-on-boxes",
      {u8R"html(<svg width=0 height=0 style=position:absolute><clipPath id=c>)html"
       u8R"html(<circle cx=50 cy=40 r=35 /></clipPath><clipPath id=o clipPathUnits=objectBoundingBox>)html"
       u8R"html(<circle cx=.5 cy=.5 r=.5 /></clipPath></svg>)html"
       u8R"html(<div style="width:100px;height:80px;background:gold;clip-path:url(#c);border:5px )html"
       u8R"html(solid teal"></div><div style="width:100px;height:50px;background:gold;)html"
       u8R"html(clip-path:url(#o);margin:10px 20px"></div>)html",
       u8R"html(<svg width=0 height=0 style=position:absolute><clipPath id=c>)html"
       u8R"html(<circle cx=50 cy=40 r=35 /><rect width=30 height=30 /></clipPath></svg>)html"
       u8R"html(<div style="width:100px;height:80px;background:gold;clip-path:url(#c);border:5px )html"
       u8R"html(solid teal"></div><div style="zoom:1.5">)html"
       u8R"html(<div style="width:100px;height:50px;background:gold;clip-path:url(#c);margin:0 )html"
       u8R"html(60px">text in the box</div></div>)html"});
  }

  TEST_CASE("FragmentPainting: SVG masks match the render tree's",
            "[FragmentPainting][SVG][css-masking:the-mask-image]")
  {
    // By luminance or alpha, in their regions, on shapes, groups, masks and boxes, with clip paths and
    // opacity.
    CheckScenesMatchRenderTree(
      "svg-masks",
      {u8R"html(<svg width=280 height=180><mask id=m><rect width=60 height=60 fill=white />)html"
       u8R"html(<circle cx=70 cy=50 r=30 fill=gray /></mask>)html"
       u8R"html(<rect width=110 height=80 fill=gold mask=url(#m) />)html"
       u8R"html(<g transform=translate(130) mask=url(#m)><rect width=60 height=80 fill=teal />)html"
       u8R"html(<circle cx=70 cy=40 r=30 fill=tomato /></g></svg>)html",
       u8R"html(<svg width=280 height=180><mask id=m maskContentUnits=objectBoundingBox>)html"
       u8R"html(<circle cx=.5 cy=.5 r=.5 fill=white /></mask>)html"
       u8R"html(<rect width=100 height=80 fill=gold mask=url(#m) />)html"
       u8R"html(<mask id=n x=0 y=0 width=.5 height=.5><rect width=400 height=400 fill=white /></mask>)html"
       u8R"html(<rect x=120 width=100 height=80 fill=teal mask=url(#n) />)html"
       u8R"html(<mask id=u maskUnits=userSpaceOnUse x=20 y=100 width=50 height=50>)html"
       u8R"html(<rect width=400 height=400 fill=white /></mask>)html"
       u8R"html(<rect y=90 width=100 height=80 fill=purple mask=url(#u) /></svg>)html",
       u8R"html(<svg width=280 height=180><mask id=m style=mask-type:alpha>)html"
       u8R"html(<rect width=60 height=60 fill=black />)html"
       u8R"html(<circle cx=70 cy=50 r=30 fill=black fill-opacity=.5 /></mask>)html"
       u8R"html(<rect width=110 height=80 fill=gold mask=url(#m) /><linearGradient id=g>)html"
       u8R"html(<stop stop-color=white /><stop offset=1 stop-color=black /></linearGradient>)html"
       u8R"html(<mask id=n><rect width=400 height=80 fill=url(#g) /></mask>)html"
       u8R"html(<rect x=120 width=150 height=80 fill=teal mask=url(#n) opacity=.8 /></svg>)html",
       u8R"html(<svg width=280 height=180><mask id=a><circle cx=50 cy=40 r=35 fill=white /></mask>)html"
       u8R"html(<mask id=b><rect width=60 height=60 fill=white mask=url(#a) /></mask>)html"
       u8R"html(<rect width=110 height=80 fill=gold mask=url(#b) /><clipPath id=c>)html"
       u8R"html(<rect x=20 y=20 width=60 height=60 /></clipPath>)html"
       u8R"html(<rect width=110 height=80 fill=teal mask=url(#a) clip-path=url(#c) )html"
       u8R"html(transform=translate(120) />)html"
       u8R"html(<rect width=100 height=80 y=90 fill=purple mask=url(#missing) /></svg>)html",
       u8R"html(<svg width=280 height=180><mask id=m><rect width=400 height=400 fill=white /></mask>)html"
       u8R"html(<path d="M20 20h80v60h-80z" fill=gold stroke=teal stroke-width=30 mask=url(#m) />)html"
       u8R"html(<path d="M140 20h80v60h-80z" fill=gold stroke=teal stroke-width=10 mask=url(#m) />)html"
       u8R"html(</svg>)html",
       u8R"html(<svg width=0 height=0 style=position:absolute><mask id=m style=mask-type:alpha>)html"
       u8R"html(<circle cx=50 cy=40 r=35 /></mask></svg>)html"
       u8R"html(<div style="width:100px;height:80px;background:gold;mask:url(#m);border:5px solid )html"
       u8R"html(teal"></div>)html"});
  }

  TEST_CASE("FragmentPainting: SVG clip paths and masks where the render tree is wrong",
            "[FragmentPainting][SVG][css-masking:the-clip-path]")
  {
    // A basic shape is in the element's own space.
    CheckScenesPaintLike(
      "svg-clip-path-scaled",
      {{u8R"html(<svg width=200 height=100>)html"
        u8R"html(<rect width=60 height=60 fill=gold transform=scale(1.5) )html"
        u8R"html(style="clip-path:circle(20px)" /></svg>)html",
        u8R"html(<svg width=200 height=100><circle cx=45 cy=45 r=30 fill=gold /></svg>)html"}});
    // A clip path of several shapes leaves strokes past the bounding box.
    CheckScenesPaintLike(
      "svg-clip-path-strokes",
      {{u8R"html(<svg width=200 height=100><clipPath id=c><rect width=60 height=60 />)html"
        u8R"html(<rect x=70 y=70 width=20 height=20 /></clipPath>)html"
        u8R"html(<path d="M10 10h70v70h-70z" fill=gold stroke=teal stroke-width=20 clip-path=url(#c) )html"
        u8R"html(/></svg>)html",
        u8R"html(<svg width=200 height=100><clipPath id=c>)html"
        u8R"html(<path d="M0 0h60v60h-60zM70 70h20v20h-20z" /></clipPath>)html"
        u8R"html(<path d="M10 10h70v70h-70z" fill=gold stroke=teal stroke-width=20 clip-path=url(#c) )html"
        u8R"html(/></svg>)html"}});
    // Images mask SVG elements, and so do several layers.
    CheckScenesPaintLike(
      "svg-image-masks",
      {{u8R"html(<svg width=200 height=100>)html"
        u8R"html(<rect width=100 height=80 fill=gold style="mask:linear-gradient(to )html"
        u8R"html(right,black,transparent)" /></svg>)html",
        u8R"html(<div style="width:100px;height:80px;background:gold;mask:linear-gradient(to )html"
        u8R"html(right,black,transparent)"></div>)html"},
       {u8R"html(<svg width=200 height=100><mask id=m><rect width=60 height=60 fill=white /></mask>)html"
        u8R"html(<mask id=n><rect x=30 width=60 height=60 fill=white /></mask>)html"
        u8R"html(<rect width=100 height=80 fill=gold style="mask:url(#m) intersect,url(#n)" /></svg>)html",
        u8R"html(<svg width=200 height=100><rect x=30 width=30 height=60 fill=gold /></svg>)html"}});
    // A `<mask>` masks other boxes by its luminance too, wherever the mask layer's properties would place an
    // image; and its luminance is of its colours in its own interpolation space.
    CheckScenesPaintLike(
      "luminance-masks",
      {{u8R"html(<svg width=0 height=0 style="position:absolute"><mask id=m>)html"
        u8R"html(<rect width=400 height=400 fill="#808080" /></mask></svg>)html"
        u8R"html(<div style="width:100px;height:80px;background:gold;mask:url(#m)"></div>)html",
        u8R"html(<div style="width:100px;height:80px;background:gold;opacity:.50196"></div>)html"},
       {u8R"html(<svg width=0 height=0 style="position:absolute"><mask id=m>)html"
        u8R"html(<rect width=400 height=400 fill="#808080" /></mask></svg>)html"
        u8R"html(<div style="width:100px;height:80px;background:gold;)html"
        u8R"html(mask:url(#m) 30px 30px/20px no-repeat content-box"></div>)html",
        u8R"html(<div style="width:100px;height:80px;background:gold;opacity:.50196"></div>)html"},
       {u8R"html(<svg width=200 height=100><mask id=m style="color-interpolation:linearRGB">)html"
        u8R"html(<rect width=400 height=400 fill="#808080" /></mask>)html"
        u8R"html(<rect width=100 height=80 fill=gold mask=url(#m) /></svg>)html",
        u8R"html(<svg width=200 height=100><rect width=100 height=80 fill=gold opacity=.2159 /></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG's stacking contexts isolate the blending in them",
            "[FragmentPainting][SVG][svg2:EstablishingStackingContex]")
  {
    // An outermost `<svg>`, a clipped group, a `use` and an inner `<svg>` that clips. (The render tree and
    // Chrome don't isolate them all.)
    CheckScenesPaintLike(
      "svg-isolation",
      {{u8R"html(<div style="background:gold;padding:20px">)html"
        u8R"html(<svg width="100" height="80" style="background:pink">)html"
        u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal" )html"
        u8R"html(style="mix-blend-mode:multiply"/></svg></div>)html",
        u8R"html(<div style="background:gold;padding:20px">)html"
        u8R"html(<svg width="100" height="80" style="background:pink">)html"
        u8R"html(<rect x="10" y="10" width="60" height="60" fill="rgb(0 96 102)"/></svg></div>)html"},
       {u8R"html(<div style="background:gold;padding:20px">)html"
        u8R"html(<svg width=100 height=80 style=display:block>)html"
        u8R"html(<rect x=10 y=10 width=60 height=60 fill=teal style=mix-blend-mode:multiply /></svg>)html"
        u8R"html(</div>)html",
        u8R"html(<div style="background:gold;padding:20px">)html"
        u8R"html(<svg width=100 height=80 style=display:block>)html"
        u8R"html(<rect x=10 y=10 width=60 height=60 fill=teal /></svg></div>)html"},
       {u8R"html(<svg width=200 height=150><rect width=200 height=150 fill=gold />)html"
        u8R"html(<g style=clip-path:inset(0)>)html"
        u8R"html(<rect x=10 y=10 width=60 height=60 fill=teal style=mix-blend-mode:multiply /></g>)html"
        u8R"html(</svg>)html",
        u8R"html(<svg width=200 height=150><rect width=200 height=150 fill=gold />)html"
        u8R"html(<g style=clip-path:inset(0)><rect x=10 y=10 width=60 height=60 fill=teal /></g></svg>)html"},
       {u8R"html(<svg width=200 height=150><rect width=200 height=150 fill=gold />)html"
        u8R"html(<svg width=100 height=100>)html"
        u8R"html(<rect x=10 y=10 width=60 height=60 fill=teal style=mix-blend-mode:multiply /></svg>)html"
        u8R"html(</svg>)html",
        u8R"html(<svg width=200 height=150><rect width=200 height=150 fill=gold />)html"
        u8R"html(<svg width=100 height=100><rect x=10 y=10 width=60 height=60 fill=teal /></svg></svg>)html"},
       {u8R"html(<svg width=200 height=150><defs>)html"
        u8R"html(<rect id=r x=10 y=10 width=60 height=60 fill=teal style=mix-blend-mode:multiply />)html"
        u8R"html(</defs><rect width=200 height=150 fill=gold /><use href=#r x=50 /></svg>)html",
        u8R"html(<svg width=200 height=150><rect width=200 height=150 fill=gold />)html"
        u8R"html(<rect x=60 y=10 width=60 height=60 fill=teal /></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: a hidden svg paints what's visible in it",
            "[FragmentPainting][SVG][svg2:VisibilityControl]")
  {
    // The render tree paints none of it.
    CheckScenesPaintLike(
      "hidden-svg",
      {{u8R"html(<svg width="200" height="150" style="visibility:hidden;background:pink">)html"
        u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal"/>)html"
        u8R"html(<rect x="80" y="10" width="60" height="60" fill="gold" visibility="visible"/></svg>)html",
        u8R"html(<svg width="200" height="150">)html"
        u8R"html(<rect x="80" y="10" width="60" height="60" fill="gold"/></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG filters on SVG elements match the render tree's",
            "[FragmentPainting][filter-effects-1:FilterElement]")
  {
    // On shapes, groups, a `<use>`, an inner and an outermost `<svg>`, in patterns, markers, clip paths and
    // masks, under transforms and view boxes, with a clip path, mask and opacity; in chains, in box units,
    // with regions and subregions, and with invalid values.
    CheckScenesMatchRenderTree(
      "svg-filters",
      {u8R"html(<svg width="200" height="120"><rect x="20" y="20" width="60" height="40" fill="gold" )html"
       u8R"html(style="filter:blur(3px)"/><circle cx="140" cy="50" r="25" fill="teal" )html"
       u8R"html(style="filter:drop-shadow(8px 6px 2px red)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feFlood flood-color="teal" )html"
       u8R"html(flood-opacity=".5"/></filter><rect x="40" y="20" width="60" height="40" fill="gold" )html"
       u8R"html(filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" x="0" y="0" width="1" height="1">)html"
       u8R"html(<feGaussianBlur stdDeviation="6"/></filter><rect x="40" y="20" width="60" )html"
       u8R"html(height="40" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" filterUnits="userSpaceOnUse" x="10%" )html"
       u8R"html(y="10" width="50%" height="80"><feOffset dx="20" dy="10" result="o"/><feMerge>)html"
       u8R"html(<feMergeNode in="o"/><feMergeNode in="SourceGraphic"/></feMerge></filter>)html"
       u8R"html(<rect x="40" y="20" width="60" height="40" fill="gold" stroke="teal" )html"
       u8R"html(stroke-width="6" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" primitiveUnits="objectBoundingBox">)html"
       u8R"html(<feFlood x=".25" y=".25" width=".5" height=".5" flood-color="red" result="a"/>)html"
       u8R"html(<feMerge><feMergeNode in="SourceGraphic"/><feMergeNode in="a"/></feMerge></filter>)html"
       u8R"html(<rect x="40" y="20" width="80" height="60" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" primitiveUnits="objectBoundingBox">)html"
       u8R"html(<feOffset dx=".2" dy=".5"/></filter><rect x="40" y="20" width="80" height="60" )html"
       u8R"html(fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="10" dy="10"/></filter>)html"
       u8R"html(<g filter="url(#f)"><rect x="20" y="20" width="40" height="40" fill="gold"/>)html"
       u8R"html(<circle cx="100" cy="60" r="20" fill="teal"/></g></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" filterUnits="userSpaceOnUse" x="20" )html"
       u8R"html(y="20" width="60" height="40"><feFlood flood-color="teal"/></filter>)html"
       u8R"html(<g filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" filterUnits="userSpaceOnUse" x="20" )html"
       u8R"html(y="20" width="60" height="40"><feFlood flood-color="teal"/></filter>)html"
       u8R"html(<rect x="20" y="20" width="0" height="40" filter="url(#f)"/>)html"
       u8R"html(<rect x="100" y="20" width="20" height="40" visibility="hidden" filter="url(#f)"/>)html"
       u8R"html(</svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"/><rect x="20" y="20" width="60" )html"
       u8R"html(height="40" fill="gold" filter="url(#f)"/><rect x="100" y="20" width="60" )html"
       u8R"html(height="40" fill="teal"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feColorMatrix type="saturate" )html"
       u8R"html(values="0"/></filter><g transform="rotate(20) scale(1.5)">)html"
       u8R"html(<rect x="40" y="10" width="60" height="30" fill="gold" filter="url(#f)"/></g></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feGaussianBlur stdDeviation="4"/>)html"
       u8R"html(</filter><clipPath id="c"><circle cx="70" cy="40" r="25"/></clipPath>)html"
       u8R"html(<rect x="40" y="20" width="60" height="40" fill="gold" filter="url(#f)" )html"
       u8R"html(clip-path="url(#c)" opacity=".5"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feGaussianBlur stdDeviation="4"/>)html"
       u8R"html(</filter><mask id="m"><rect x="0" y="0" width="200" height="40" fill="white"/>)html"
       u8R"html(</mask><rect x="40" y="20" width="60" height="40" fill="gold" filter="url(#f)" )html"
       u8R"html(mask="url(#m)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="5" dy="5"/></filter>)html"
       u8R"html(<g style="filter:url(#f) blur(2px) url(#f)"><rect x="40" y="20" width="60" )html"
       u8R"html(height="40" fill="gold"/></g></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="5"/></filter>)html"
       u8R"html(<pattern id="p" width="20" height="20" patternUnits="userSpaceOnUse">)html"
       u8R"html(<rect width="10" height="10" fill="red" filter="url(#f)"/></pattern>)html"
       u8R"html(<rect x="40" y="20" width="80" height="60" fill="url(#p)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="5"/></filter>)html"
       u8R"html(<marker id="m" markerWidth="20" markerHeight="20" refX="5" refY="5" )html"
       u8R"html(markerUnits="userSpaceOnUse"><rect width="10" height="10" fill="red" )html"
       u8R"html(filter="url(#f)"/></marker><path d="M40 40H120V80" fill="none" stroke="teal" )html"
       u8R"html(marker-start="url(#m)" marker-end="url(#m)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="5"/></filter>)html"
       u8R"html(<clipPath id="c"><rect x="40" y="20" width="40" height="40" filter="url(#f)"/>)html"
       u8R"html(</clipPath><rect x="20" y="10" width="160" height="100" fill="gold" )html"
       u8R"html(clip-path="url(#c)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="15"/></filter>)html"
       u8R"html(<mask id="c"><rect x="40" y="20" width="40" height="40" fill="white" )html"
       u8R"html(filter="url(#f)"/></mask><rect x="20" y="10" width="160" height="100" fill="gold" )html"
       u8R"html(mask="url(#c)"/></svg>)html",
       u8R"html(<svg width="200" height="120" style="filter:drop-shadow(10px 10px 0 red)">)html"
       u8R"html(<rect x="20" y="10" width="60" height="50" fill="gold"/></svg>)html",
       u8R"html(<svg width="100" height="60" style="overflow:visible;)html"
       u8R"html(filter:drop-shadow(10px 10px 0 red)"><rect x="50" y="30" width="100" height="50" )html"
       u8R"html(fill="gold"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feTurbulence baseFrequency=".05" )html"
       u8R"html(numOctaves="2" seed="3"/></filter><rect x="20" y="10" width="100" height="80" )html"
       u8R"html(filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feDiffuseLighting )html"
       u8R"html(lighting-color="gold" surfaceScale="3"><fePointLight x="60" y="40" z="30"/>)html"
       u8R"html(</feDiffuseLighting></filter><rect x="20" y="10" width="100" height="80" )html"
       u8R"html(filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feSpecularLighting )html"
       u8R"html(lighting-color="teal" specularExponent="4"><feSpotLight x="0" y="0" z="60" )html"
       u8R"html(pointsAtX="80" pointsAtY="60"/></feSpecularLighting></filter>)html"
       u8R"html(<rect x="20" y="10" width="100" height="80" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feMorphology operator="dilate" )html"
       u8R"html(radius="4"/></filter><path d="M20 20h60l-30 60z" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feFlood x="25" y="15" width="8" )html"
       u8R"html(height="8" flood-color="red"/><feTile/></filter>)html"
       u8R"html(<rect x="20" y="10" width="100" height="80" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feDropShadow dx="6" dy="4" )html"
       u8R"html(stdDeviation="2" flood-color="red" flood-opacity=".8"/></filter>)html"
       u8R"html(<rect x="20" y="10" width="100" height="80" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feFlood flood-color="red" )html"
       u8R"html(flood-opacity=".5"/><feComposite in2="SourceGraphic" operator="in" result="x"/>)html"
       u8R"html(<feBlend in="SourceGraphic" in2="x" mode="multiply"/></filter>)html"
       u8R"html(<circle cx="60" cy="50" r="30" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" color-interpolation-filters="sRGB">)html"
       u8R"html(<feComponentTransfer><feFuncR type="table" tableValues="1 0"/>)html"
       u8R"html(<feFuncA type="linear" slope=".5" intercept=".2"/></feComponentTransfer></filter>)html"
       u8R"html(<circle cx="60" cy="50" r="30" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feConvolveMatrix order="3" )html"
       u8R"html(kernelMatrix="1 0 0 0 1 0 0 0 1"/></filter><circle cx="60" cy="50" r="30" )html"
       u8R"html(fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="20" x="40"/></filter>)html"
       u8R"html(<use href="#r" x="20" filter="url(#f)"/><defs><rect id="r" x="20" y="10" width="60" )html"
       u8R"html(height="50" fill="gold"/></defs></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="10"/></filter>)html"
       u8R"html(<svg x="20" y="10" width="80" height="60" filter="url(#f)">)html"
       u8R"html(<rect width="100" height="40" fill="gold"/></svg></svg>)html",
       u8R"html(<svg width="200" height="120" viewBox="0 0 400 240">)html"
       u8R"html(<rect x="40" y="40" width="120" height="80" fill="gold" )html"
       u8R"html(style="filter:drop-shadow(16px 12px 4px red)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><rect x="40" y="40" width="60" height="40" fill="gold" )html"
       u8R"html(style="filter:blur(0) opacity(1)"/><rect x="120" y="40" width="60" height="40" )html"
       u8R"html(fill="gold" style="filter:none"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feGaussianBlur stdDeviation="-2"/>)html"
       u8R"html(</filter><rect x="40" y="40" width="60" height="40" fill="gold" filter="url(#f)"/>)html"
       u8R"html(</svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" width="0"><feOffset/></filter>)html"
       u8R"html(<filter id="g" height="-1"><feOffset/></filter>)html"
       u8R"html(<rect x="40" y="40" width="60" height="40" fill="gold" filter="url(#f)"/>)html"
       u8R"html(<rect x="120" y="40" width="60" height="40" fill="gold" filter="url(#g)"/></svg>)html"});
    // `<feImage>`s of elements, ones that aren't there, ones in `<defs>`, and of images.
    CheckScenesMatchRenderTree(
      "svg-filter-images",
      {u8R"html(<svg width="200" height="120"><filter id="f" filterUnits="userSpaceOnUse" x="0" )html"
       u8R"html(y="0" width="200" height="120"><feImage href="#i"/></filter>)html"
       u8R"html(<circle id="i" cx="20" cy="20" r="15" fill="teal"/>)html"
       u8R"html(<rect x="100" y="40" width="60" height="40" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" filterUnits="userSpaceOnUse" x="0" )html"
       u8R"html(y="0" width="200" height="120"><feImage href="#i" x="50" y="30" width="60" )html"
       u8R"html(height="50"/></filter><circle id="i" cx="20" cy="20" r="15" fill="teal"/>)html"
       u8R"html(<rect x="100" y="40" width="60" height="40" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feImage href="#none" result="i"/>)html"
       u8R"html(<feMerge><feMergeNode in="SourceGraphic"/><feMergeNode in="i"/></feMerge></filter>)html"
       u8R"html(<rect x="100" y="40" width="60" height="40" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feImage href="data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAIAAAACCAYAAABytg0kAAAAFElEQVR4nGP8z8Dwn4GBgYGJAQoAHx)html"
       u8R"html(cCAk+Uzr4AAAAASUVORK5CYII=" preserveAspectRatio="none"/></filter>)html"
       u8R"html(<rect x="100" y="40" width="60" height="40" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feImage href="#d"/></filter><defs>)html"
       u8R"html(<rect id="d" width="30" height="30" fill="gold"/></defs>)html"
       u8R"html(<rect x="100" y="40" width="60" height="40" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120" viewBox="0 0 100 60">)html"
       u8R"html(<filter id="f" filterUnits="userSpaceOnUse" x="0" y="0" width="100" height="60">)html"
       u8R"html(<feImage href="#i"/></filter><circle id="i" cx="20" cy="20" r="15" fill="teal"/>)html"
       u8R"html(<rect x="50" y="20" width="30" height="20" filter="url(#f)"/></svg>)html"});
    // Lighting without a light source is transparent black, and a kernel of the wrong size does nothing.
    CheckScenesMatchRenderTree(
      "svg-filter-invalid-primitives",
      {u8R"html(<svg width="200" height="120"><filter id="f"><feDiffuseLighting )html"
       u8R"html(lighting-color="blue"/><feColorMatrix values="1 0 0 0 0 0 1 0 0 .5 0 0 1 0 0 0 0 0 1 )html"
       u8R"html(1"/></filter><rect x="20" y="10" width="100" height="80" fill="gold" )html"
       u8R"html(filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feFlood flood-color="teal" )html"
       u8R"html(result="t"/><feConvolveMatrix in="SourceGraphic" kernelMatrix="1 2"/>)html"
       u8R"html(<feBlend in2="t"/></filter><rect x="20" y="10" width="100" height="80" fill="gold" )html"
       u8R"html(filter="url(#f)"/></svg>)html"});
  }

  TEST_CASE("FragmentPainting: SVG filters on boxes match the render tree's",
            "[FragmentPainting][filter-effects-1:FilterElement]")
  {
    // Of blocks, inline-blocks, tables, empty boxes and ones with layers in them, alone and in chains, and a
    // missing filter, which leaves them unfiltered.
    CheckScenesMatchRenderTree(
      "box-svg-filters",
      {u8R"html(<svg width="0" height="0"><filter id="f"><feFlood flood-color="teal"/></filter>)html"
       u8R"html(</svg><div style="filter:url(#f);width:60px;height:40px;margin:40px;)html"
       u8R"html(background:gold"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feFlood flood-color="teal" )html"
       u8R"html(flood-opacity=".4" result="a"/><feMerge><feMergeNode in="SourceGraphic"/>)html"
       u8R"html(<feMergeNode in="a"/></feMerge></filter></svg><div style="filter:url(#f);width:60px;)html"
       u8R"html(height:40px;margin:40px;background:gold;box-shadow:20px 20px 0 red"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feOffset dx="20" dy="10"/></filter></svg>)html"
       u8R"html(<div style="filter:url(#f) blur(2px);width:100px;height:60px;margin:20px;)html"
       u8R"html(background:gold;border:4px solid teal;border-radius:12px"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feFlood flood-color="teal" )html"
       u8R"html(flood-opacity=".4" result="a"/><feMerge><feMergeNode in="SourceGraphic"/>)html"
       u8R"html(<feMergeNode in="a"/></feMerge></filter></svg><div style="filter:url(#f);)html"
       u8R"html(position:relative;width:60px;height:40px;margin:40px;background:gold">)html"
       u8R"html(<div style="position:absolute;left:100px;top:-20px;width:40px;height:40px;)html"
       u8R"html(background:red"></div></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feFlood flood-color="teal" )html"
       u8R"html(flood-opacity=".4" result="a"/><feMerge><feMergeNode in="SourceGraphic"/>)html"
       u8R"html(<feMergeNode in="a"/></feMerge></filter></svg><div style="filter:url(#f);width:60px;)html"
       u8R"html(height:40px;margin:40px;overflow:hidden;background:gold">)html"
       u8R"html(<div style="width:200px;height:100px;background:red"></div></div>)html",
       u8R"html(<div style="filter:url(#f);width:60px;height:40px;margin:40px;background:gold"></div>)html",
       u8R"html(<div style="filter:url(#f) blur(5px);width:60px;height:40px;margin:40px;)html"
       u8R"html(background:gold"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feFlood flood-color="teal"/></filter>)html"
       u8R"html(</svg><div style="filter:url(#f)"></div><div style="width:50px;height:20px;)html"
       u8R"html(background:gold"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feOffset dx="10"/></filter></svg>)html"
       u8R"html(<div style="filter:url(#f);clip-path:inset(0 0 10px 0);opacity:.5;width:60px;)html"
       u8R"html(height:40px;margin:40px;background:gold"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f" primitiveUnits="objectBoundingBox">)html"
       u8R"html(<feOffset dx=".5" dy=".25"/></filter></svg><div style="filter:url(#f);width:60px;)html"
       u8R"html(height:40px;margin:40px;background:gold"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feOffset dx="10" dy="10"/></filter></svg>)html"
       u8R"html(<div style="filter:url(#f);display:inline-block;margin:20px;border:3px solid">)html"
       u8R"html(<div style="filter:url(#f);width:50px;height:30px;background:gold;margin:5px"></div>)html"
       u8R"html(</div>)html",
       u8R"html(<table style="filter:drop-shadow(5px 5px 0 red);border-collapse:collapse;)html"
       u8R"html(margin:20px"><tr><td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html"});
    // Only what shows of a large filtered box is drawn, from all that it's made from.
    CheckScenesMatchRenderTree(
      "box-svg-filters-clipped",
      {u8R"html(<svg width="0" height="0"><filter id="f" x="0" y="0" width="999999" height="99999">)html"
       u8R"html(<feColorMatrix type="saturate" values="0"/></filter></svg>)html"
       u8R"html(<div style="filter:url(#f)"><div style="position:absolute;left:-100000px">x</div>)html"
       u8R"html(<div style="width:100px;height:60px;background:gold;)html"
       u8R"html(font:italic 30px 'Liberation Serif'">Sharp</div></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feGaussianBlur stdDeviation="2"/></filter>)html"
       u8R"html(</svg><div style="filter:url(#f);width:200px;height:9000px;)html"
       u8R"html(background:linear-gradient(red,blue) 0 0/100% 40px"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feOffset dy="-3000"/></filter></svg>)html"
       u8R"html(<div style="height:100px;overflow:hidden"><div style="filter:url(#f);height:9000px">)html"
       u8R"html(<div style="height:3010px"></div><div style="width:50px;height:20px;)html"
       u8R"html(background:teal"></div></div></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feMorphology operator="dilate" )html"
       u8R"html(radius="5"/></filter></svg><div style="height:40px;width:60px;overflow:hidden">)html"
       u8R"html(<div style="filter:url(#f);height:900px;margin:-10px 0 0 -30px">)html"
       u8R"html(<div style="width:26px;height:300px;background:teal"></div></div></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feDiffuseLighting lighting-color="gold" )html"
       u8R"html(surfaceScale="3"><feDistantLight azimuth="45" elevation="45"/></feDiffuseLighting>)html"
       u8R"html(</filter></svg><div style="height:40px;width:60px;overflow:hidden">)html"
       u8R"html(<div style="filter:url(#f);height:900px;width:900px;margin:-10px 0 0 -30px">)html"
       u8R"html(<div style="width:56px;height:300px;background:teal"></div></div></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feFlood x="0" y="0" width="10" height="10" )html"
       u8R"html(flood-color="red"/><feTile/></filter></svg><div style="height:40px;width:60px;)html"
       u8R"html(overflow:hidden"><div style="filter:url(#f);height:900px;width:900px;)html"
       u8R"html(margin:-105px 0 0 -35px"></div></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feConvolveMatrix order="5" kernelMatrix="1 )html"
       u8R"html(0 0 0 0 0 1 0 0 0 0 0 1 0 0 0 0 0 1 0 0 0 0 0 1"/></filter></svg>)html"
       u8R"html(<div style="height:60px;width:90px;overflow:hidden">)html"
       u8R"html(<div style="filter:url(#f);height:900px;width:900px;margin:-105px 0 0 -35px;)html"
       u8R"html(background:linear-gradient(red,blue) 0 0/100% 20px"></div></div>)html"});
  }

  TEST_CASE("FragmentPainting: SVG filters where the render tree is wrong",
            "[FragmentPainting][filter-effects-1:FilterElement][filter-effects-1:feImageElement]")
  {
    // A reference to nothing, or to another element, leaves an element unfiltered, and so does a filter in
    // box units on a line with no height.
    CheckScenesPaintLike(
      "element-filter-references",
      {{u8R"html(<svg width="200" height="120"><rect x="20" y="20" width="60" height="40" )html"
        u8R"html(fill="gold" filter="url(#none)"/><rect x="100" y="20" width="60" height="40" )html"
        u8R"html(fill="teal" id="r" style="filter:url(#r)"/></svg>)html",
        u8R"html(<svg width="200" height="120"><rect x="20" y="20" width="60" height="40" )html"
        u8R"html(fill="gold"/><rect x="100" y="20" width="60" height="40" fill="teal"/></svg>)html"},
       {u8R"html(<svg width="200" height="120"><filter id="f" x="-1" y="-1" width="3" height="3">)html"
        u8R"html(<feOffset dx="5"/></filter><line x1="20" y1="20" x2="120" y2="20" stroke="red" )html"
        u8R"html(stroke-width="10" filter="url(#f)"/><line x1="20" y1="60" x2="120" y2="100" )html"
        u8R"html(stroke="teal" stroke-width="10" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="200" height="120"><line x1="20" y1="20" x2="120" y2="20" stroke="red" )html"
        u8R"html(stroke-width="10"/><line x1="25" y1="60" x2="125" y2="100" stroke="teal" )html"
        u8R"html(stroke-width="10"/></svg>)html"}});
    // On boxes, a filter's user space starts at their border box's corner and is zoomed with them, its box
    // units are of all that they paint, and an empty filter hides them.
    CheckScenesPaintLike(
      "box-filter-regions",
      {{u8R"html(<svg width="0" height="0"><filter id="f" color-interpolation-filters="sRGB" )html"
        u8R"html(filterUnits="userSpaceOnUse" x="-10" y="-10" width="50%" height="50">)html"
        u8R"html(<feFlood flood-color="teal" flood-opacity=".4" result="a"/><feMerge>)html"
        u8R"html(<feMergeNode in="SourceGraphic"/><feMergeNode in="a"/></feMerge></filter></svg>)html"
        u8R"html(<div style="filter:url(#f);width:100px;height:60px;margin:40px;background:gold">)html"
        u8R"html(</div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="position:relative;width:40px;)html"
        u8R"html(height:40px;margin:40px;background:gold"><div style="position:absolute;left:-10px;)html"
        u8R"html(top:-10px;width:50px;height:50px;background:rgb(0 128 128/.4)"></div></div>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f"><feOffset dx="20" dy="10"/></filter></svg>)html"
        u8R"html(<div style="filter:url(#f);width:100px;height:60px;margin:20px;background:gold;)html"
        u8R"html(zoom:1.5"></div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="width:135px;height:84px;)html"
        u8R"html(margin:45px 60px 0;background:gold"></div>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f" color-interpolation-filters="sRGB">)html"
        u8R"html(<feFlood flood-color="teal" flood-opacity=".4" result="a"/><feMerge>)html"
        u8R"html(<feMergeNode in="SourceGraphic"/><feMergeNode in="a"/></feMerge></filter></svg>)html"
        u8R"html(<div style="filter:url(#f);width:60px;height:40px;margin:40px">)html"
        u8R"html(<div style="width:60px;height:40px;background:gold;transform:translate(80px,20px)">)html"
        u8R"html(</div></div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="position:relative;width:60px;)html"
        u8R"html(height:40px;margin:40px"><div style="position:absolute;left:80px;top:20px;)html"
        u8R"html(width:60px;height:40px;background:gold"></div><div style="position:absolute;)html"
        u8R"html(left:-14px;top:-6px;width:168px;height:72px;background:rgb(0 128 128/.4)"></div>)html"
        u8R"html(</div>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f" color-interpolation-filters="sRGB" )html"
        u8R"html(filterUnits="userSpaceOnUse" x="10" y="2" width="60" height="10">)html"
        u8R"html(<feFlood flood-color="teal" flood-opacity=".4" result="a"/><feMerge>)html"
        u8R"html(<feMergeNode in="SourceGraphic"/><feMergeNode in="a"/></feMerge></filter></svg>)html"
        u8R"html(<p style="margin:40px">Text <span style="filter:url(#f);)html"
        u8R"html(color:transparent">filtered inline</span> more</p>)html",
        u8R"html(<svg width="0" height="0"></svg><p style="margin:40px">Text <span )html"
        u8R"html(style="position:relative;color:transparent">filtered inline<b )html"
        u8R"html(style="position:absolute;left:10px;top:2px;width:60px;height:10px;)html"
        u8R"html(background:rgb(0 128 128/.4)"></b></span> more</p>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f"/></svg>)html"
        u8R"html(<div style="filter:url(#f);width:60px;height:40px;margin:40px;background:gold">)html"
        u8R"html(</div>x)html",
        u8R"html(<svg width="0" height="0"></svg><div style="width:60px;height:40px;margin:40px">)html"
        u8R"html(</div>x)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f" filterUnits="userSpaceOnUse" x="10" y="10" )html"
        u8R"html(width="50" height="50"><feFlood flood-color="teal"/></filter></svg>)html"
        u8R"html(<div style="filter:url(#f)"></div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="position:relative">)html"
        u8R"html(<div style="position:absolute;left:10px;top:10px;width:50px;height:50px;)html"
        u8R"html(background:teal"></div></div>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f" color-interpolation-filters="sRGB">)html"
        u8R"html(<feFlood flood-color="teal" flood-opacity=".4" result="a"/><feMerge>)html"
        u8R"html(<feMergeNode in="SourceGraphic"/><feMergeNode in="a"/></feMerge></filter></svg>)html"
        u8R"html(<div style="filter:url(#f);width:200px;columns:2;column-gap:20px;margin:30px;)html"
        u8R"html(font:16px/20px 'Liberation Sans';background:gold">Some text in the columns of a )html"
        u8R"html(filtered box to show</div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="position:relative;width:200px;)html"
        u8R"html(margin:30px;font:16px/20px 'Liberation Sans'"><div style="columns:2;column-gap:20px;)html"
        u8R"html(background:gold">Some text in the columns of a filtered box to show</div>)html"
        u8R"html(<div style="position:absolute;left:-10%;top:-10%;width:120%;height:120%;)html"
        u8R"html(background:rgb(0 128 128/.4)"></div></div>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f"><feOffset dx="10" dy="10"/></filter></svg>)html"
        u8R"html(<svg width="100" height="60" style="filter:url(#f);margin:20px">)html"
        u8R"html(<rect width="60" height="40" fill="gold"/></svg>)html",
        u8R"html(<svg width="0" height="0"></svg><svg width="100" height="60" style="margin:20px">)html"
        u8R"html(<rect x="10" y="10" width="60" height="40" fill="gold"/></svg>)html"}});
    // An `<feImage>`'s element is drawn from its subregion's corner, wherever it is itself. If it's the one
    // that's filtered, or has that in it, the `<feImage>` is empty, and the rest of the filter goes on.
    CheckScenesPaintLike(
      "filter-image-elements",
      {{u8R"html(<svg width="200" height="120"><filter id="f"><feImage href="#i"/></filter>)html"
        u8R"html(<g id="i" transform="translate(10,5)"><rect width="20" height="20" fill="teal"/>)html"
        u8R"html(<rect x="25" width="20" height="20" fill="red"/></g>)html"
        u8R"html(<rect x="100" y="40" width="60" height="40" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="200" height="120"><g id="i" transform="translate(10,5)">)html"
        u8R"html(<rect width="20" height="20" fill="teal"/><rect x="25" width="20" height="20" )html"
        u8R"html(fill="red"/></g><rect x="104" y="41" width="20" height="20" fill="teal"/>)html"
        u8R"html(<rect x="129" y="41" width="20" height="20" fill="red"/></svg>)html"},
       {u8R"html(<svg width="200" height="120"><filter id="f"><feImage href="#r"/></filter>)html"
        u8R"html(<rect id="r" x="100" y="40" width="60" height="40" fill="gold" filter="url(#f)"/>)html"
        u8R"html(</svg>)html",
        u8R"html(<svg width="200" height="120"></svg>)html"},
       {u8R"html(<svg width="200" height="120"><filter id="f"><feImage href="#r"/>)html"
        u8R"html(<feOffset in="SourceGraphic" dx="5"/></filter><g id="r"><rect x="100" y="40" )html"
        u8R"html(width="60" height="40" fill="gold" filter="url(#f)"/></g></svg>)html",
        u8R"html(<svg width="200" height="120"><rect x="105" y="40" width="60" height="40" )html"
        u8R"html(fill="gold"/></svg>)html"},
       {u8R"html(<svg width="100" height="20"><filter id="f" filterUnits="userSpaceOnUse" x="0" )html"
        u8R"html(y="0" width="50" height="50"><feImage href="#i"/></filter></svg>)html"
        u8R"html(<svg width="100" height="50"><circle id="i" cx="20" cy="20" r="15" fill="teal"/>)html"
        u8R"html(</svg><div style="width:50px;height:20px;background:gold;filter:url(#f)"></div>)html",
        u8R"html(<svg width="100" height="20"></svg><svg width="100" height="50">)html"
        u8R"html(<circle id="i" cx="20" cy="20" r="15" fill="teal"/></svg>)html"
        u8R"html(<div style="width:50px;height:20px"><svg width="50" height="50" )html"
        u8R"html(style="display:block"><circle cx="20" cy="20" r="15" fill="teal"/></svg></div>)html"}});
    // Noise starts from the box's corner, whatever shows of it.
    CheckScenesPaintLike(
      "box-filter-noise",
      {{u8R"html(<svg width="0" height="0"><filter id="f"><feTurbulence baseFrequency=".05"/>)html"
        u8R"html(</filter></svg><div style="height:60px;width:90px;overflow:hidden">)html"
        u8R"html(<div style="filter:url(#f);height:900px;width:900px;margin:-105px 0 0 -35px"></div>)html"
        u8R"html(</div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="height:60px;width:90px;)html"
        u8R"html(overflow:hidden"><svg style="display:block;margin:-105px 0 0 -35px" width="900" )html"
        u8R"html(height="900"><filter id="f"><feTurbulence baseFrequency=".05"/></filter>)html"
        u8R"html(<rect width="900" height="900" filter="url(#f)"/></svg></div>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f"><feTurbulence baseFrequency=".05" )html"
        u8R"html(result="t"/><feDisplacementMap in="SourceGraphic" in2="t" scale="30"/></filter>)html"
        u8R"html(</svg><div style="height:60px;width:90px;overflow:hidden">)html"
        u8R"html(<div style="filter:url(#f);height:900px;width:900px;margin:-105px 0 0 -35px;)html"
        u8R"html(background:linear-gradient(red,blue) 0 0/100% 20px"></div></div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="height:60px;width:90px;)html"
        u8R"html(overflow:hidden"><svg style="display:block;margin:-105px 0 0 -35px" width="900" )html"
        u8R"html(height="900"><filter id="f"><feTurbulence baseFrequency=".05" result="t"/>)html"
        u8R"html(<feDisplacementMap in="SourceGraphic" in2="t" scale="30"/></filter>)html"
        u8R"html(<linearGradient id="g" x2="0" y2="1"><stop stop-color="red"/>)html"
        u8R"html(<stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<pattern id="p" width="900" height="20" patternUnits="userSpaceOnUse">)html"
        u8R"html(<rect width="900" height="20" fill="url(#g)"/></pattern>)html"
        u8R"html(<rect width="900" height="900" fill="url(#p)" filter="url(#f)"/></svg></div>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG image elements", "[FragmentPainting][svg:ImageElement]")
  {
    // Fitted by `preserveAspectRatio`, smoothed or not, transformed, with effects, in masks, patterns and
    // clips, none, broken ones, and in a `<use>`.
    CheckScenesMatchRenderTree(
      "svg-image-elements",
      {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@picture@" x="10" y="10"/><image href="@picture@" x="80" y="10" )html"
       u8R"html(width="100"/><image href="@picture@" x="10" y="80" height="30"/>)html"
       u8R"html(<image href="@picture@" x="100" y="80" width="60" height="60"/>)html"
       u8R"html(<image href="@picture@" x="180" y="80" width="90" height="20"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@picture@" x="5" y="5" width="80" height="50" )html"
       u8R"html(preserveAspectRatio="none"/><image href="@picture@" x="97" y="5" width="80" )html"
       u8R"html(height="50" preserveAspectRatio="xMinYMin"/><image href="@picture@" x="189" y="5" )html"
       u8R"html(width="80" height="50" preserveAspectRatio="xMidYMin"/>)html"
       u8R"html(<image href="@picture@" x="5" y="63" width="80" height="50" )html"
       u8R"html(preserveAspectRatio="xMaxYMin"/><image href="@picture@" x="97" y="63" width="80" )html"
       u8R"html(height="50" preserveAspectRatio="xMinYMid"/><image href="@picture@" x="189" y="63" )html"
       u8R"html(width="80" height="50" preserveAspectRatio="xMidYMid slice"/>)html"
       u8R"html(<image href="@picture@" x="5" y="121" width="80" height="50" )html"
       u8R"html(preserveAspectRatio="xMaxYMax slice"/><image href="@picture@" x="97" y="121" )html"
       u8R"html(width="80" height="50" preserveAspectRatio="xMinYMin slice"/>)html"
       u8R"html(<image href="@picture@" x="189" y="121" width="80" height="50" )html"
       u8R"html(preserveAspectRatio="xMidYMax"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@picture@" x="5" y="5" width="40" height="50" )html"
       u8R"html(preserveAspectRatio="none"/><image href="@picture@" x="97" y="5" width="40" )html"
       u8R"html(height="50" preserveAspectRatio="xMinYMin"/><image href="@picture@" x="189" y="5" )html"
       u8R"html(width="40" height="50" preserveAspectRatio="xMidYMin"/>)html"
       u8R"html(<image href="@picture@" x="5" y="63" width="40" height="50" )html"
       u8R"html(preserveAspectRatio="xMaxYMin"/><image href="@picture@" x="97" y="63" width="40" )html"
       u8R"html(height="50" preserveAspectRatio="xMinYMid"/><image href="@picture@" x="189" y="63" )html"
       u8R"html(width="40" height="50" preserveAspectRatio="xMidYMid slice"/>)html"
       u8R"html(<image href="@picture@" x="5" y="121" width="40" height="50" )html"
       u8R"html(preserveAspectRatio="xMaxYMax slice"/><image href="@picture@" x="97" y="121" )html"
       u8R"html(width="40" height="50" preserveAspectRatio="xMinYMin slice"/>)html"
       u8R"html(<image href="@picture@" x="189" y="121" width="40" height="50" )html"
       u8R"html(preserveAspectRatio="xMidYMax"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@dots@" x="10" y="10" width="70" height="70"/>)html"
       u8R"html(<image href="@dots@" x="100" y="10" width="70" height="70" )html"
       u8R"html(style="image-rendering:pixelated"/><image href="@dots@" x="190" y="10" width="70" )html"
       u8R"html(height="70" style="image-rendering:crisp-edges"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@picture@" x="10" y="10" width="80" height="40" transform="rotate(12 50 )html"
       u8R"html(30)"/><image href="@picture@" x="110" y="10" width="80" height="40" )html"
       u8R"html(transform="skewX(20)"/><image href="@picture@" x="10" y="100" width="80" height="40" )html"
       u8R"html(style="transform-box:fill-box;transform-origin:center;rotate:45deg"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@picture@" x="10" y="10" width="80" height="40" opacity=".5"/>)html"
       u8R"html(<image href="@picture@" x="10" y="70" width="80" height="40" )html"
       u8R"html(style="clip-path:circle(18px)"/><image href="@picture@" x="110" y="70" width="80" )html"
       u8R"html(height="40" style="filter:blur(3px)"/><image href="@picture@" x="10" y="125" )html"
       u8R"html(width="80" height="40" style="outline:3px solid #a40;outline-offset:2px"/>)html"
       u8R"html(<image href="@picture@" x="110" y="125" width="80" height="40" )html"
       u8R"html(style="mix-blend-mode:multiply"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><defs>)html"
       u8R"html(<mask id="m"><image href="@picture@" width="280" height="180" )html"
       u8R"html(preserveAspectRatio="none"/></mask><pattern id="p" width="30" height="15" )html"
       u8R"html(patternUnits="userSpaceOnUse"><image href="@picture@" width="30" height="15"/>)html"
       u8R"html(</pattern><clipPath id="c"><rect x="120" y="20" width="40" height="60"/></clipPath>)html"
       u8R"html(</defs><rect width="100" height="80" fill="#238" mask="url(#m)"/>)html"
       u8R"html(<rect x="10" y="90" width="120" height="70" fill="url(#p)"/><g clip-path="url(#c)">)html"
       u8R"html(<image href="@picture@" x="110" y="10" width="100" height="80"/></g></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@picture@" x="10" y="10" width="80" height="40" visibility="hidden"/>)html"
       u8R"html(<image href="@picture@" x="110" y="10" width="0" height="40"/>)html"
       u8R"html(<image href="@picture@" x="10" y="70" width="80" height="0"/>)html"
       u8R"html(<image href="data:image/png;base64,AAAA" x="110" y="70" width="80" height="40"/>)html"
       u8R"html(<image href="data:image/png;base64,AAAA" x="200" y="70" width="80"/>)html"
       u8R"html(<image href="" x="10" y="120" width="80" height="40"/>)html"
       u8R"html(<rect x="200" y="10" width="20" height="20" fill="green"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<use href="#i" x="20" y="10"/><g transform="translate(120 20) scale(1.5)">)html"
       u8R"html(<image href="@picture@" id="i" width="40" height="40" )html"
       u8R"html(preserveAspectRatio="xMinYMax"/></g></svg>)html"});
    // What an SVG image shows is fitted as in an `<svg>` in its place, whatever its root's
    // `preserveAspectRatio`, by its view box, or the view its URL names. A small one isn't distorted. (The
    // render tree ignores the attribute; KNOWN-ISSUES.md.)
    CheckScenesPaintLike(
      "svg-image-elements-fitted",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="5" y="5" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="none"/><image href="@svg and above viewBox='0 0 )html"
        u8R"html(100 50'@" x="97" y="5" width="80" height="50" preserveAspectRatio="xMinYMin"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="189" y="5" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMidYMin"/><image href="@svg and above viewBox='0 )html"
        u8R"html(0 100 50'@" x="5" y="63" width="80" height="50" preserveAspectRatio="xMaxYMin"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="97" y="63" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMinYMid"/><image href="@svg and above viewBox='0 )html"
        u8R"html(0 100 50'@" x="189" y="63" width="80" height="50" preserveAspectRatio="xMidYMid )html"
        u8R"html(slice"/><image href="@svg and above viewBox='0 0 100 50'@" x="5" y="121" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMaxYMax slice"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="97" y="121" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMinYMin slice"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="189" y="121" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMidYMax"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="5" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMin">@shapes and above@</svg>)html"
        u8R"html(<svg x="189" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMin">@shapes and above@</svg>)html"
        u8R"html(<svg x="5" y="63" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMaxYMin">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="63" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMid">@shapes and above@</svg>)html"
        u8R"html(<svg x="189" y="63" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="5" y="121" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMaxYMax slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="121" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMin slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="189" y="121" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMax">@shapes and above@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="5" y="5" width="40" )html"
        u8R"html(height="50" preserveAspectRatio="none"/><image href="@svg and above viewBox='0 0 )html"
        u8R"html(100 50'@" x="97" y="5" width="40" height="50" preserveAspectRatio="xMinYMin"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="189" y="5" width="40" )html"
        u8R"html(height="50" preserveAspectRatio="xMidYMin"/><image href="@svg and above viewBox='0 )html"
        u8R"html(0 100 50'@" x="5" y="63" width="40" height="50" preserveAspectRatio="xMaxYMin"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="97" y="63" width="40" )html"
        u8R"html(height="50" preserveAspectRatio="xMinYMid"/><image href="@svg and above viewBox='0 )html"
        u8R"html(0 100 50'@" x="189" y="63" width="40" height="50" preserveAspectRatio="xMidYMid )html"
        u8R"html(slice"/><image href="@svg and above viewBox='0 0 100 50'@" x="5" y="121" width="40" )html"
        u8R"html(height="50" preserveAspectRatio="xMaxYMax slice"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="97" y="121" width="40" )html"
        u8R"html(height="50" preserveAspectRatio="xMinYMin slice"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="189" y="121" width="40" )html"
        u8R"html(height="50" preserveAspectRatio="xMidYMax"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="5" y="5" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="5" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMin">@shapes and above@</svg>)html"
        u8R"html(<svg x="189" y="5" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMin">@shapes and above@</svg>)html"
        u8R"html(<svg x="5" y="63" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMaxYMin">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="63" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMid">@shapes and above@</svg>)html"
        u8R"html(<svg x="189" y="63" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="5" y="121" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMaxYMax slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="121" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMin slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="189" y="121" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMax">@shapes and above@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="5" y="5" width="80" )html"
        u8R"html(height="50"/><image href="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@" )html"
        u8R"html(x="97" y="5" width="80" height="50"/><image href="@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='xMaxYMax'@" x="189" y="5" width="80" height="50"/>)html"
        u8R"html(<image href="@svg width='100' height='50'@" x="5" y="63" width="80" height="50"/>)html"
        u8R"html(<image href="@svg width='60' height='60' viewBox='0 0 100 50'@" x="97" y="63" )html"
        u8R"html(width="80" height="50"/><image href="@svg@" x="189" y="63" width="80" height="50"/>)html"
        u8R"html(<image href="@svg width='60'@" x="5" y="121" width="80" height="50"/>)html"
        u8R"html(<image href="@svg width='60' viewBox='0 0 100 50'@" x="97" y="121" width="80" )html"
        u8R"html(height="50"/><image href="@svg viewBox='0 0 100 50'@#v" x="189" y="121" width="80" )html"
        u8R"html(height="50"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="5" y="5" width="80" height="50" viewBox="0 0 100 50">@shapes and )html"
        u8R"html(above@</svg><svg x="97" y="5" width="80" height="50" viewBox="0 0 100 )html"
        u8R"html(50">@shapes@</svg><svg x="189" y="5" width="80" height="50" viewBox="0 0 100 )html"
        u8R"html(50">@shapes@</svg><svg x="5" y="63" width="80" height="50" viewBox="0 0 100 )html"
        u8R"html(50">@shapes@</svg><svg x="97" y="63" width="80" height="50" viewBox="0 0 100 )html"
        u8R"html(50">@shapes@</svg><svg x="189" y="63" width="80" height="50">@shapes@</svg>)html"
        u8R"html(<svg x="5" y="121" width="80" height="50">@shapes@</svg>)html"
        u8R"html(<svg x="97" y="121" width="80" height="50" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="189" y="121" width="80" height="50" viewBox="30 5 40 40">@shapes@</svg>)html"
        u8R"html(</svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="5" y="5" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="none"/><image href="@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@" x="97" y="5" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="none"/><image href="@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='xMaxYMax'@" x="189" y="5" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="none"/><image href="@svg width='100' height='50'@" x="5" )html"
        u8R"html(y="63" width="80" height="50" preserveAspectRatio="none"/>)html"
        u8R"html(<image href="@svg width='60' height='60' viewBox='0 0 100 50'@" x="97" y="63" )html"
        u8R"html(width="80" height="50" preserveAspectRatio="none"/>)html"
        u8R"html(<image href="@svg@" x="189" y="63" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="none"/><image href="@svg width='60'@" x="5" y="121" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="none"/><image href="@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@" x="97" y="121" width="80" height="50" preserveAspectRatio="none"/>)html"
        u8R"html(<image href="@svg viewBox='0 0 100 50'@#v" x="189" y="121" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="none"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="5" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes@</svg><svg x="189" y="5" width="80" height="50" )html"
        u8R"html(viewBox="0 0 100 50" preserveAspectRatio="none">@shapes@</svg>)html"
        u8R"html(<svg x="5" y="63" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes@</svg><svg x="97" y="63" width="80" height="50" )html"
        u8R"html(viewBox="0 0 100 50" preserveAspectRatio="none">@shapes@</svg>)html"
        u8R"html(<svg x="189" y="63" width="80" height="50" preserveAspectRatio="none">@shapes@</svg>)html"
        u8R"html(<svg x="5" y="121" width="80" height="50" preserveAspectRatio="none">@shapes@</svg>)html"
        u8R"html(<svg x="97" y="121" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes@</svg><svg x="189" y="121" width="80" )html"
        u8R"html(height="50" viewBox="30 5 40 40" preserveAspectRatio="none">@shapes@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="5" y="5" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMidYMid slice"/>)html"
        u8R"html(<image href="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@" x="97" y="5" )html"
        u8R"html(width="80" height="50" preserveAspectRatio="xMidYMid slice"/>)html"
        u8R"html(<image href="@svg viewBox='0 0 100 50' preserveAspectRatio='xMaxYMax'@" x="189" )html"
        u8R"html(y="5" width="80" height="50" preserveAspectRatio="xMidYMid slice"/>)html"
        u8R"html(<image href="@svg width='100' height='50'@" x="5" y="63" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice"/><image href="@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@" x="97" y="63" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice"/><image href="@svg@" x="189" y="63" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMidYMid slice"/>)html"
        u8R"html(<image href="@svg width='60'@" x="5" y="121" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice"/><image href="@svg width='60' viewBox='0 0 100 )html"
        u8R"html(50'@" x="97" y="121" width="80" height="50" preserveAspectRatio="xMidYMid slice"/>)html"
        u8R"html(<image href="@svg viewBox='0 0 100 50'@#v" x="189" y="121" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="5" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg>)html"
        u8R"html(<svg x="189" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg>)html"
        u8R"html(<svg x="5" y="63" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg>)html"
        u8R"html(<svg x="97" y="63" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg>)html"
        u8R"html(<svg x="189" y="63" width="80" height="50" preserveAspectRatio="xMidYMid )html"
        u8R"html(slice">@shapes@</svg><svg x="5" y="121" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg>)html"
        u8R"html(<svg x="97" y="121" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg>)html"
        u8R"html(<svg x="189" y="121" width="80" height="50" viewBox="30 5 40 40" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;)html"
        u8R"html(background:#eee" viewBox="0 0 10 6"><image href="@svg and above viewBox='0 0 100 )html"
        u8R"html(50'@" x="4.25" y="0.5" width="2.5" height="1.25"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="1" y="3" width="1" )html"
        u8R"html(height="0.5"/><image href="@svg and above viewBox='0 0 100 50'@" x="7" y="0.5" )html"
        u8R"html(width="2" height="2" preserveAspectRatio="xMidYMid slice"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;)html"
        u8R"html(background:#eee" viewBox="0 0 10 6"><svg x="4.25" y="0.5" width="2.5" height="1.25" )html"
        u8R"html(viewBox="0 0 100 50">@shapes and above@</svg><svg x="1" y="3" width="1" )html"
        u8R"html(height="0.5" viewBox="0 0 100 50">@shapes and above@</svg>)html"
        u8R"html(<svg x="7" y="0.5" width="2" height="2" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes and above@</svg></svg>)html"}});
    // What a visible overflow shows, `object-fit`, and effects on SVG images, or with them.
    CheckScenesPaintLike(
      "svg-image-elements-clipped",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@picture@" x="40" y="20" width="60" height="60" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice" style="overflow:visible"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="160" y="20" width="60" )html"
        u8R"html(height="60" preserveAspectRatio="xMidYMid slice" style="overflow:visible"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@picture@" x="10" y="20" width="120" height="60"/>)html"
        u8R"html(<svg x="130" y="20" width="120" height="60" viewBox="0 0 100 50">@shapes and )html"
        u8R"html(above@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@picture@" x="10" y="10" width="60" height="60" )html"
        u8R"html(style="object-fit:fill"/><image href="@picture@" x="80" y="10" width="60" )html"
        u8R"html(height="60" style="object-fit:contain"/><image href="@picture@" x="150" y="10" )html"
        u8R"html(width="60" height="60" style="object-fit:cover"/>)html"
        u8R"html(<image href="@picture@" x="220" y="10" width="60" height="60" )html"
        u8R"html(style="object-fit:none"/><image href="@picture@" x="10" y="90" width="60" )html"
        u8R"html(height="60" style="object-fit:scale-down"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="10" y="10" width="60" height="60"><image href="@picture@" x="0" y="15" )html"
        u8R"html(width="60" height="30" preserveAspectRatio="none"/></svg>)html"
        u8R"html(<svg x="80" y="10" width="60" height="60"><image href="@picture@" x="0" y="15" )html"
        u8R"html(width="60" height="30" preserveAspectRatio="none"/></svg>)html"
        u8R"html(<svg x="150" y="10" width="60" height="60"><image href="@picture@" x="-30" y="0" )html"
        u8R"html(width="120" height="60" preserveAspectRatio="none"/></svg>)html"
        u8R"html(<svg x="220" y="10" width="60" height="60"><image href="@picture@" x="10" y="20" )html"
        u8R"html(width="40" height="20" preserveAspectRatio="none"/></svg>)html"
        u8R"html(<svg x="10" y="90" width="60" height="60"><image href="@picture@" x="10" y="20" )html"
        u8R"html(width="40" height="20" preserveAspectRatio="none"/></svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="10" y="10" width="80" )html"
        u8R"html(height="40" opacity=".5"/><image href="@svg and above viewBox='0 0 100 50'@" )html"
        u8R"html(x="110" y="10" width="80" height="40" transform="translate(10 5) scale(.8 1.2)"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="10" y="70" width="80" )html"
        u8R"html(height="40" style="clip-path:circle(18px)"/><image href="@svg and above viewBox='0 )html"
        u8R"html(0 100 50'@" x="110" y="70" width="80" height="40" style="filter:blur(3px)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<g style="opacity:.5"><svg x="10" y="10" width="80" height="40" viewBox="0 0 100 )html"
        u8R"html(50">@shapes@</svg></g><g transform="translate(10 5) scale(.8 1.2)">)html"
        u8R"html(<svg x="110" y="10" width="80" height="40" viewBox="0 0 100 50">@shapes@</svg></g>)html"
        u8R"html(<clipPath id="c"><circle cx="50" cy="90" r="18"/></clipPath><g clip-path="url(#c)">)html"
        u8R"html(<svg x="10" y="70" width="80" height="40" viewBox="0 0 100 50">@shapes@</svg></g>)html"
        u8R"html(<g style="filter:blur(3px)"><svg x="110" y="70" width="80" height="40" viewBox="0 0 )html"
        u8R"html(100 50">@shapes@</svg></g></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><defs>)html"
        u8R"html(<mask id="m"><image href="@svg and above viewBox='0 0 100 50'@" x="0" y="0" )html"
        u8R"html(width="120" height="60"/></mask><pattern id="p" width="30" height="15" )html"
        u8R"html(patternUnits="userSpaceOnUse"><image href="@svg and above viewBox='0 0 100 50'@" )html"
        u8R"html(x="0" y="0" width="30" height="15"/></pattern></defs>)html"
        u8R"html(<rect width="100" height="80" fill="#238" mask="url(#m)"/>)html"
        u8R"html(<rect x="10" y="90" width="120" height="70" fill="url(#p)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><defs>)html"
        u8R"html(<mask id="m"><svg x="0" y="0" width="120" height="60" viewBox="0 0 100 )html"
        u8R"html(50">@shapes@</svg></mask><pattern id="p" width="30" height="15" )html"
        u8R"html(patternUnits="userSpaceOnUse"><svg x="0" y="0" width="30" height="15" viewBox="0 0 )html"
        u8R"html(100 50">@shapes@</svg></pattern></defs><rect width="100" height="80" fill="#238" )html"
        u8R"html(mask="url(#m)"/><rect x="10" y="90" width="120" height="70" fill="url(#p)"/></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@picture@" x="10" y="10" width="80" height="40" )html"
        u8R"html(style="mask-image:linear-gradient(90deg,#000,transparent)"/></svg>)html",
        u8R"html(<div style="width:280px;height:180px;background:#eee;position:relative">)html"
        u8R"html(<img src="@picture@" style="position:absolute;left:10px;top:10px;width:80px;)html"
        u8R"html(height:40px;mask-image:linear-gradient(90deg,#000,transparent)"></div>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG images in filters", "[FragmentPainting][filter-effects-1:feImageElement]")
  {
    // An `<feImage>` fits one in its subregion as an `<image>` would be there, and draws it as large as it
    // shows. (The render tree draws nothing; KNOWN-ISSUES.md.)
    CheckScenesPaintLike(
      "svg-filter-svg-images",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg and above viewBox='0 0 100 50'@"/></filter>)html"
        u8R"html(<rect x="20" y="20" width="160" height="120" fill="gold" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="160" height="120" viewBox="0 0 100 50">@shapes and )html"
        u8R"html(above@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg and above viewBox='0 0 100 50'@" preserveAspectRatio="none"/>)html"
        u8R"html(</filter><rect x="20" y="20" width="160" height="120" fill="gold" )html"
        u8R"html(filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="160" height="120" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg and above viewBox='0 0 100 50'@" preserveAspectRatio="xMinYMax )html"
        u8R"html(slice"/></filter><rect x="20" y="20" width="160" height="120" fill="gold" )html"
        u8R"html(filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="160" height="120" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMax slice">@shapes@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg width='100' height='50'@"/></filter>)html"
        u8R"html(<rect x="20" y="20" width="160" height="120" fill="gold" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="160" height="120" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(</svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg@"/></filter><rect x="20" y="20" width="160" height="120" )html"
        u8R"html(fill="gold" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="160" height="120">@shapes@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg viewBox='0 0 100 50'@#v"/></filter>)html"
        u8R"html(<rect x="20" y="20" width="160" height="120" fill="gold" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="160" height="120" viewBox="30 5 40 40">@shapes@</svg>)html"
        u8R"html(</svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg and above viewBox='0 0 100 50'@" x="40" y="30" width="60" )html"
        u8R"html(height="50"/></filter><rect x="20" y="20" width="160" height="120" fill="gold" )html"
        u8R"html(filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="40" y="30" width="60" height="50" viewBox="0 0 100 50">@shapes and )html"
        u8R"html(above@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" primitiveUnits="objectBoundingBox" )html"
        u8R"html(color-interpolation-filters="sRGB"><feImage href="@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@" x="0.25" y="0" width="0.25" height="0.5"/><feTile/>)html"
        u8R"html(</filter><rect x="20" y="20" width="160" height="120" fill="gold" )html"
        u8R"html(filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="20" y="80" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="60" y="20" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="60" y="80" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="100" y="20" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="100" y="80" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="140" y="20" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="140" y="80" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;)html"
        u8R"html(background:#eee" viewBox="0 0 70 45"><filter id="f" x="0" y="0" width="1" )html"
        u8R"html(height="1" color-interpolation-filters="sRGB"><feImage href="@svg and above )html"
        u8R"html(viewBox='0 0 100 50'@"/></filter><rect x="5" y="5" width="40" height="30" )html"
        u8R"html(fill="gold" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;)html"
        u8R"html(background:#eee" viewBox="0 0 70 45"><svg x="5" y="5" width="40" height="30" )html"
        u8R"html(viewBox="0 0 100 50">@shapes and above@</svg></svg>)html"},
       {u8R"html(<svg width="0" height="0" style="position:absolute">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg and above viewBox='0 0 100 50'@"/></filter></svg>)html"
        u8R"html(<div style="width:200px;height:120px;background:gold;filter:url(#f)"></div>)html",
        u8R"html(<svg style="display:block" width="200" height="120">)html"
        u8R"html(<svg x="0" y="0" width="200" height="120" viewBox="0 0 100 50">@shapes and )html"
        u8R"html(above@</svg></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: the sizes of SVG images",
            "[FragmentPainting][css-images-3:default-sizing][css-images-3:the-object-fit]")
  {
    // With a natural ratio, width, height, both or none; one that's 0 wide isn't drawn.
    CheckScenesPaintLike(
      "svg-image-backgrounds",
      {{u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:auto}.b1{background-image:url("@sv)html"
        u8R"html(g viewBox='0 0 100 50' preserveAspectRatio='none'@");)html"
        u8R"html(background-size:auto}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:auto}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:auto}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:auto}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:auto}.b6{background-image:url("@svg width='60' viewBox='0 0 100 )html"
        u8R"html(50'@");background-size:auto}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:auto}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:auto}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html",
        u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:80px )html"
        u8R"html(40px}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:80px )html"
        u8R"html(40px}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:100px 50px}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:60px 60px}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:80px 50px}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:60px 50px}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:60px 30px}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:80px 30px}.b8{background-image:none;background-size:auto}</style>)html"
        u8R"html(<div class="b0"></div><div class="b1"></div><div class="b2"></div><div class="b3">)html"
        u8R"html(</div><div class="b4"></div><div class="b5"></div><div class="b6"></div>)html"
        u8R"html(<div class="b7"></div><div class="b8"></div>)html"},
       {u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:contain}.b1{background-image:url(")html"
        u8R"html(@svg viewBox='0 0 100 50' preserveAspectRatio='none'@");)html"
        u8R"html(background-size:contain}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:contain}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:contain}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:contain}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:contain}.b6{background-image:url("@svg width='60' viewBox='0 0 100 )html"
        u8R"html(50'@");background-size:contain}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:contain}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:contain}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html",
        u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:80px )html"
        u8R"html(40px}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:80px )html"
        u8R"html(40px}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:80px 40px}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:50px 50px}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:80px 50px}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:80px 50px}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:80px 40px}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:80px 50px}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:80px 50px}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html"},
       {u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:cover}.b1{background-image:url("@s)html"
        u8R"html(vg viewBox='0 0 100 50' preserveAspectRatio='none'@");)html"
        u8R"html(background-size:cover}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:cover}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:cover}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:cover}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:cover}.b6{background-image:url("@svg width='60' viewBox='0 0 100 )html"
        u8R"html(50'@");background-size:cover}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:cover}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:cover}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html",
        u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:100px )html"
        u8R"html(50px}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:100px )html"
        u8R"html(50px}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:100px 50px}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:80px 80px}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:80px 50px}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:80px 50px}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:100px 50px}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:80px 50px}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:80px 50px}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html"},
       {u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:40px )html"
        u8R"html(auto}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:40px )html"
        u8R"html(auto}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:40px auto}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:40px auto}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:40px auto}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:40px auto}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:40px auto}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:40px auto}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:40px auto}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html",
        u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:40px )html"
        u8R"html(20px}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:40px )html"
        u8R"html(20px}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:40px 20px}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:40px 40px}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:40px 50px}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:40px 50px}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:40px 20px}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:40px 30px}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:40px 30px}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html"},
       {u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:auto )html"
        u8R"html(20px}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:auto )html"
        u8R"html(20px}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:auto 20px}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:auto 20px}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:auto 20px}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:auto 20px}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:auto 20px}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:auto 20px}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:auto 20px}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html",
        u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:40px )html"
        u8R"html(20px}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:40px )html"
        u8R"html(20px}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:40px 20px}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:20px 20px}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:80px 20px}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:60px 20px}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:40px 20px}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:80px 20px}.b8{background-image:none;background-size:auto}</style>)html"
        u8R"html(<div class="b0"></div><div class="b1"></div><div class="b2"></div><div class="b3">)html"
        u8R"html(</div><div class="b4"></div><div class="b5"></div><div class="b6"></div>)html"
        u8R"html(<div class="b7"></div><div class="b8"></div>)html"}});
    CheckScenesPaintLike(
      "svg-image-object-fit",
      {{u8R"html(<style>body{margin:4px}img,div{width:80px;height:50px;float:left;)html"
        u8R"html(margin:2px 6px 2px 2px;background-color:#eee}img{object-fit:contain}div{position:rel)html"
        u8R"html(ative;overflow:hidden}div img{position:absolute;object-fit:fill;margin:0;)html"
        u8R"html(float:none}</style><img src="@svg and above viewBox='0 0 100 50'@">)html"
        u8R"html(<img src="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@">)html"
        u8R"html(<img src="@svg width='100' height='50'@"><img src="@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@"><img src="@svg@"><img src="@svg width='60'@">)html"
        u8R"html(<img src="@svg width='60' viewBox='0 0 100 50'@"><img src="@svg height='30'@">)html",
        u8R"html(<style>body{margin:4px}img,div{width:80px;height:50px;float:left;)html"
        u8R"html(margin:2px 6px 2px 2px;background-color:#eee}img{object-fit:contain}div{position:rel)html"
        u8R"html(ative;overflow:hidden}div img{position:absolute;object-fit:fill;margin:0;)html"
        u8R"html(float:none}</style><div><img src="@svg and above viewBox='0 0 100 50'@" )html"
        u8R"html(style="left:0px;top:5px;width:80px;height:40px"></div><div>)html"
        u8R"html(<img src="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@" style="left:0px;)html"
        u8R"html(top:5px;width:80px;height:40px"></div><div><img src="@svg width='100' height='50'@" )html"
        u8R"html(style="left:0px;top:5px;width:80px;height:40px"></div><div>)html"
        u8R"html(<img src="@svg width='60' height='60' viewBox='0 0 100 50'@" style="left:15px;)html"
        u8R"html(top:0px;width:50px;height:50px"></div><div><img src="@svg@" style="left:0px;top:0px;)html"
        u8R"html(width:80px;height:50px"></div><div><img src="@svg width='60'@" style="left:0px;)html"
        u8R"html(top:0px;width:80px;height:50px"></div><div><img src="@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@" style="left:0px;top:5px;width:80px;height:40px"></div><div>)html"
        u8R"html(<img src="@svg height='30'@" style="left:0px;top:0px;width:80px;height:50px"></div>)html"},
       {u8R"html(<style>body{margin:4px}img,div{width:80px;height:50px;float:left;)html"
        u8R"html(margin:2px 6px 2px 2px;background-color:#eee}img{object-fit:cover}div{position:relat)html"
        u8R"html(ive;overflow:hidden}div img{position:absolute;object-fit:fill;margin:0;)html"
        u8R"html(float:none}</style><img src="@svg and above viewBox='0 0 100 50'@">)html"
        u8R"html(<img src="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@">)html"
        u8R"html(<img src="@svg width='100' height='50'@"><img src="@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@"><img src="@svg@"><img src="@svg width='60'@">)html"
        u8R"html(<img src="@svg width='60' viewBox='0 0 100 50'@"><img src="@svg height='30'@">)html",
        u8R"html(<style>body{margin:4px}img,div{width:80px;height:50px;float:left;)html"
        u8R"html(margin:2px 6px 2px 2px;background-color:#eee}img{object-fit:cover}div{position:relat)html"
        u8R"html(ive;overflow:hidden}div img{position:absolute;object-fit:fill;margin:0;)html"
        u8R"html(float:none}</style><div><img src="@svg and above viewBox='0 0 100 50'@" )html"
        u8R"html(style="left:-10px;top:0px;width:100px;height:50px"></div><div>)html"
        u8R"html(<img src="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@" style="left:-10px;)html"
        u8R"html(top:0px;width:100px;height:50px"></div><div><img src="@svg width='100' )html"
        u8R"html(height='50'@" style="left:-10px;top:0px;width:100px;height:50px"></div><div>)html"
        u8R"html(<img src="@svg width='60' height='60' viewBox='0 0 100 50'@" style="left:0px;)html"
        u8R"html(top:-15px;width:80px;height:80px"></div><div><img src="@svg@" style="left:0px;)html"
        u8R"html(top:0px;width:80px;height:50px"></div><div><img src="@svg width='60'@" )html"
        u8R"html(style="left:0px;top:0px;width:80px;height:50px"></div><div>)html"
        u8R"html(<img src="@svg width='60' viewBox='0 0 100 50'@" style="left:-10px;top:0px;)html"
        u8R"html(width:100px;height:50px"></div><div><img src="@svg height='30'@" style="left:0px;)html"
        u8R"html(top:0px;width:80px;height:50px"></div>)html"},
       {u8R"html(<style>body{margin:4px}img,div{width:80px;height:50px;float:left;)html"
        u8R"html(margin:2px 6px 2px 2px;background-color:#eee}img{object-fit:none}div{position:relati)html"
        u8R"html(ve;overflow:hidden}div img{position:absolute;object-fit:fill;margin:0;)html"
        u8R"html(float:none}</style><img src="@svg and above viewBox='0 0 100 50'@">)html"
        u8R"html(<img src="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@">)html"
        u8R"html(<img src="@svg width='100' height='50'@"><img src="@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@"><img src="@svg@"><img src="@svg width='60'@">)html"
        u8R"html(<img src="@svg width='60' viewBox='0 0 100 50'@"><img src="@svg height='30'@">)html",
        u8R"html(<style>body{margin:4px}img,div{width:80px;height:50px;float:left;)html"
        u8R"html(margin:2px 6px 2px 2px;background-color:#eee}img{object-fit:none}div{position:relati)html"
        u8R"html(ve;overflow:hidden}div img{position:absolute;object-fit:fill;margin:0;)html"
        u8R"html(float:none}</style><div><img src="@svg and above viewBox='0 0 100 50'@" )html"
        u8R"html(style="left:0px;top:5px;width:80px;height:40px"></div><div>)html"
        u8R"html(<img src="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@" style="left:0px;)html"
        u8R"html(top:5px;width:80px;height:40px"></div><div><img src="@svg width='100' height='50'@" )html"
        u8R"html(style="left:-10px;top:0px;width:100px;height:50px"></div><div>)html"
        u8R"html(<img src="@svg width='60' height='60' viewBox='0 0 100 50'@" style="left:10px;)html"
        u8R"html(top:-5px;width:60px;height:60px"></div><div><img src="@svg@" style="left:0px;)html"
        u8R"html(top:0px;width:80px;height:50px"></div><div><img src="@svg width='60'@" )html"
        u8R"html(style="left:10px;top:0px;width:60px;height:50px"></div><div>)html"
        u8R"html(<img src="@svg width='60' viewBox='0 0 100 50'@" style="left:10px;top:10px;)html"
        u8R"html(width:60px;height:30px"></div><div><img src="@svg height='30'@" style="left:0px;)html"
        u8R"html(top:10px;width:80px;height:30px"></div>)html"}});
  }

  TEST_CASE("FragmentPainting: what scrolls in foreign objects",
            "[FragmentPainting][svg:ForeignObjectElement]")
  {
    // A scrolled box, with one it contains and one it doesn't, and one that sticks to it.
    auto scene = utf8_string(
      u8R"html(<!DOCTYPE html><style>body{margin:8px}svg{display:block;background:#eee}.s{overflow:hidden;)html"
      u8R"html(width:80px;height:50px}.t{height:120px;background:linear-gradient(#fd6,#238)}.a{position:)html"
      u8R"html(absolute;width:20px;height:20px}.k{position:sticky;top:5px;height:20px;background:#c35}</style>)html"
      u8R"html(<svg width=280 height=180><foreignObject x=10 y=10 width=110 height=70><div id=a class=s )html"
      u8R"html(style="position:relative"><div class=t></div><div class=a style="left:20px;top:40px;)html"
      u8R"html(background:#c35"></div></div><div class=a style="left:70px;top:30px;background:#3a6"></div>)html"
      u8R"html(</foreignObject><foreignObject x=130 y=10 width=110 height=70><div id=b class=s><div )html"
      u8R"html(style="height:20px"></div><div class=k></div><div class=t></div></div></foreignObject></svg>)html");
    CheckFragmentPaintingMatchesRenderTree("svg-foreign-scrolled", scene,
                                           {{u8"a", {0, 20}}, {u8"b", {0, 40}}});
    {
      // Overlay scrollbars are over everything in it, as they are over boxes. (The render tree leaves them
      // out.)
      web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(true);
      auto classic = MakeScopeExit([] { web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(false); });
      auto inForeign = scene;
      inForeign.replace(inForeign.find(u8"overflow:hidden"), 15, u8"overflow:scroll");
      auto inBoxes = inForeign;
      auto replace = [&](utf8_stringview from, utf8_stringview to)
      {
        auto at = inBoxes.find(from);
        REQUIRE(at != utf8_string::npos);
        inBoxes.replace(at, from.size(), to);
      };
      replace(u8"height=180>", u8"height=180></svg>");
      replace(u8"<foreignObject x=10 y=10 width=110 height=70>",
              u8"<div style='position:absolute;left:18px;top:18px;width:110px;height:70px'>");
      replace(u8"</foreignObject>", u8"</div>");
      replace(u8"<foreignObject x=130 y=10 width=110 height=70>",
              u8"<div style='position:absolute;left:138px;top:18px;width:110px;height:70px'>");
      replace(u8"</foreignObject></svg>", u8"</div>");
      auto scrolls = List<Pair<utf8_string, PointI>> {{u8"a", {0, 20}}, {u8"b", {0, 40}}};
      CheckSceneIs("svg-foreign-overlay-scrollbars", 0, PaintFragmentsAndRenderTree(inForeign, scrolls).first,
                   PaintFragmentsAndRenderTree(inBoxes, scrolls).second);
    }

    // With the page scrolled, the render tree gets these wrong: a fixed background is the viewport's, and a
    // box sticks to that in one whose overflow is visible.
    auto paintScrolled = [](utf8_stringview content)
    {
      auto html = utf8_string(
        u8R"html(<!DOCTYPE html><style>body{margin:8px;height:400px}svg{display:block;background:#eee}div{)html"
        u8R"html(width:80px;height:20px}.f{background:linear-gradient(red,blue) fixed;height:60px}.k{)html"
        u8R"html(position:sticky;top:5px;background:#c35}.c{background:#cde;height:100px}.o{position:)html"
        u8R"html(absolute;left:18px}</style>)html");
      html += content;
      return PaintFragmentsAndRenderTree(krys::move(html), {{u8"", {0, 60}}});
    };
    CheckSceneIs(
      "svg-foreign-page-scrolled", 0,
      paintScrolled(
        u8R"html(<svg width=280 height=180><foreignObject x=10 y=50 width=80 height=60><div )html"
        u8R"html(class=f></div></foreignObject><foreignObject x=130 y=10 width=80 height=160 )html"
        u8R"html(overflow=visible><div></div><div class=k></div><div class=c></div></foreignObject>)html"
        u8R"html(</svg>)html")
        .first,
      paintScrolled(
        u8R"html(<svg width=280 height=180></svg><div class="f o" style="top:58px"></div><div )html"
        u8R"html(class="c o" style="left:138px;top:58px"></div><div class=o style="left:138px;)html"
        u8R"html(top:65px;background:#c35"></div>)html")
        .second);
  }

  TEST_CASE("FragmentPainting: a selection through foreign objects",
            "[FragmentPainting][svg:ForeignObjectElement][css-pseudo-4:selectordef-selection]")
  {
    // Text in them is selected as it is anywhere else, with the gaps around it. The render tree leaves those
    // out, so it draws what should be there as boxes over the `<svg>`.
    auto paint = [](utf8_stringview content)
    {
      auto html = utf8_string(
        u8R"html(<!DOCTYPE html><style>body{margin:8px;font:16px/20px 'Liberation Sans'}svg{display:block;)html"
        u8R"html(background:#eee}p{margin:5px 0}.o{position:absolute;overflow:hidden;width:100px;height:60px;)html"
        u8R"html(top:18px}</style>)html");
      html += content;
      return PaintFragmentsAndRenderTree(krys::move(html), {}, [](web::Document &document)
                                         { SelectForFragmentPainting(document, u8"a", 2, u8"b", 4); });
    };
    constexpr auto Text = utf8_stringview(
      u8R"html(<div id=a>one two</div><div style="float:left;width:30px;height:10px;background:#3a6">)html"
      u8R"html(</div><p>three</p><div id=b>four five</div>)html");
    auto inForeign = utf8_string(u8"<svg width=280 height=180><foreignObject x=10 y=10 width=100 height=60>");
    inForeign += Text;
    inForeign += u8"</foreignObject></svg>";
    auto inBox = utf8_string(u8"<svg width=280 height=180></svg><div class=o style='left:18px'>");
    inBox += Text;
    inBox += u8"</div>";
    CheckSceneIs("svg-foreign-selection", 0, paint(inForeign).first, paint(inBox).second);
    // Its overflow makes no difference.
    auto visible = inForeign;
    visible.insert(visible.find(u8" x=10"), u8" style='overflow:visible'");
    inBox.insert(inBox.find(u8"left:18px"), u8"overflow:visible;position:absolute;");
    CheckSceneIs("svg-foreign-selection", 1, paint(visible).first, paint(inBox).second);

    // One that goes on past the `<svg>` doesn't highlight that. (Its text would be at a fraction of a pixel
    // in the box.)
    constexpr auto Before = utf8_stringview(u8"<div><span id=a>one two</span> <svg width=150 height=60 "
                                            u8"style='display:inline'><rect width=20 height=20 />");
    auto through = utf8_string(Before);
    through += u8"<foreignObject x=30 y=5 width=60 height=50 color=transparent>in it</foreignObject></svg> "
               u8"after</div>"
               u8"<p id=b>four five</p>";
    auto over = utf8_string(Before);
    over += u8"</svg><span class=o style='left:auto;top:auto;margin:5px 0 0 "
            u8"-120px;width:60px;height:50px;color:transparent'>"
            u8"in it</span> after</div><p id=b>four five</p>";
    CheckSceneIs("svg-foreign-selection", 2, paint(through).first, paint(over).second);
  }

  TEST_CASE("FragmentPainting: foreign objects match the render tree's",
            "[FragmentPainting][svg:ForeignObjectElement]")
  {
    CheckScenesMatchRenderTree(
      "svg-foreign-objects",
      {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="10" y="10" width="100" height="60">)html"
       u8R"html(<p style="margin:0;background:#cde">Some text that wraps in it and goes past its )html"
       u8R"html(end, twice over</p></foreignObject><foreignObject x="20" y="90" width="80" )html"
       u8R"html(height="50" style="background:#fd6;border:5px solid #238;padding:6px;)html"
       u8R"html(margin:20px">ab</foreignObject><foreignObject x="130" y="90" width="80" height="50" )html"
       u8R"html(style="border-radius:20px;background:#3a6;box-sizing:content-box;border:4px solid">)html"
       u8R"html(</foreignObject><foreignObject x="130" y="10" width="40" height="20" )html"
       u8R"html(style="overflow:visible"><div style="background:#c35;height:30px;)html"
       u8R"html(width:60px">ab cd</div></foreignObject></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="5" y="5" width="120" height="80">)html"
       u8R"html(<div style="display:flex;gap:4px"><div style="flex:1;background:#cde">a</div>)html"
       u8R"html(<div style="background:#fd6">bb</div></div><div style="float:right;width:30px;)html"
       u8R"html(height:30px;background:#3a6"></div>text beside it<ul style="margin:0;)html"
       u8R"html(padding-left:20px"><li>x</ul></foreignObject><foreignObject x="135" y="5" )html"
       u8R"html(width="120" height="80"><table border=1><tr><td>1<td>22<tr><td>3<td>4</table>)html"
       u8R"html(</foreignObject><foreignObject x="5" y="95" width="120" height="80">)html"
       u8R"html(<button>Press</button> <input value="text" style="width:60px"></foreignObject></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="20" y="20" width="100" height="100" style="background:#fd6">)html"
       u8R"html(<div style="position:absolute;right:0;bottom:0;width:30px;height:30px;)html"
       u8R"html(background:#c35"></div><div style="position:fixed;left:5px;top:5px;width:30px;)html"
       u8R"html(height:30px;background:#3a6"></div><div style="position:relative;left:20px;top:20px;)html"
       u8R"html(width:50px;height:50px;background:#238"></div></foreignObject>)html"
       u8R"html(<rect x="60" y="60" width="150" height="20" fill="teal"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="10" y="10" width="100" height="100">)html"
       u8R"html(<rect width="50" height="50" fill="red"/><svg width="50" height="50" )html"
       u8R"html(style="background:#cde"><circle cx="25" cy="25" r="20" fill="#3a6"/>)html"
       u8R"html(<foreignObject x="10" y="15" width="30" height="20"><i style="font-size:12px">in</i>)html"
       u8R"html(</foreignObject></svg> after</foreignObject></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="10" y="10" width="80" height="40" style="opacity:.5;)html"
       u8R"html(background:#238"><div style="background:#c35;height:30px;width:60px">ab cd</div>)html"
       u8R"html(</foreignObject><foreignObject x="10" y="90" width="80" height="40" )html"
       u8R"html(style="clip-path:circle(18px)"><div style="background:#c35;height:30px;)html"
       u8R"html(width:60px">ab cd</div></foreignObject><foreignObject x="230" y="10" width="40" )html"
       u8R"html(height="40" style="backdrop-filter:invert(1)"><div style="background:#c35;)html"
       u8R"html(height:30px;width:60px">ab cd</div></foreignObject><g opacity=".5">)html"
       u8R"html(<foreignObject x="130" y="130" width="80" height="40">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(<rect x="170" y="140" width="40" height="30" fill="teal"/></g><g>)html"
       u8R"html(<foreignObject x="130" y="70" width="80" height="40" )html"
       u8R"html(style="mix-blend-mode:multiply"><div style="background:#c35;height:30px;)html"
       u8R"html(width:60px">ab cd</div></foreignObject></g></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="10" y="10" width="80" height="40" style="direction:rtl;)html"
       u8R"html(background:#cde">abc</foreignObject><foreignObject x="130" y="10" width="80" )html"
       u8R"html(height="60" style="writing-mode:vertical-rl;background:#cde">abc def</foreignObject>)html"
       u8R"html(<foreignObject x="10" y="90" width="80" height="60" style="writing-mode:vertical-lr;)html"
       u8R"html(background:#cde">abc def</foreignObject></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><defs>)html"
       u8R"html(<foreignObject x="0" y="0" width="50" height="50" id="d">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(</defs><symbol id="s"><foreignObject x="0" y="0" width="50" height="50">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(</symbol><use href="#s"/><use href="#d"/><g id="g">)html"
       u8R"html(<foreignObject x="10" y="100" width="60" height="40">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(<rect x="80" y="100" width="20" height="20"/></g><use href="#g" x="120"/>)html"
       u8R"html(<mask id="m"><foreignObject x="0" y="0" width="280" height="180">)html"
       u8R"html(<div style="height:180px;background:#fff"></div></foreignObject></mask>)html"
       u8R"html(<rect x="150" y="10" width="50" height="50" fill="red" mask="url(#m)"/>)html"
       u8R"html(<clipPath id="c"><foreignObject x="0" y="0" width="280" height="180">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(</clipPath><rect x="210" y="10" width="50" height="50" fill="red" )html"
       u8R"html(clip-path="url(#c)"/><pattern id="p" width="1" height="1">)html"
       u8R"html(<foreignObject x="0" y="0" width="50" height="50">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(</pattern><rect x="210" y="70" width="50" height="50" fill="url(#p)"/>)html"
       u8R"html(<marker id="k" markerWidth="60" markerHeight="60" markerUnits="userSpaceOnUse">)html"
       u8R"html(<foreignObject x="0" y="0" width="50" height="50">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(</marker><path d="M200 130h9" marker-start="url(#k)"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="10" y="10" width="80" height="40" style="display:contents">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(<foreignObject x="130" y="10" width="80" height="40" style="display:none">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(<foreignObject x="10" y="90" width="80" height="40" style="visibility:hidden;)html"
       u8R"html(background:#cde"><div style="background:#c35;height:30px;width:60px">ab cd</div>)html"
       u8R"html(<div style="visibility:visible;height:10px;width:20px;background:#3a6"></div>)html"
       u8R"html(</foreignObject><g style="display:contents"><foreignObject x="130" y="90" width="80" )html"
       u8R"html(height="40"><div style="background:#c35;height:30px;width:60px">ab cd</div>)html"
       u8R"html(</foreignObject></g><g style="display:none"><foreignObject x="130" y="90" width="80" )html"
       u8R"html(height="40">xx</foreignObject></g></svg>)html",
       u8R"html(<style>.b::before{content:"<";color:red}.b::after{content:">";)html"
       u8R"html(color:red}.l::first-line{color:blue}.f::first-letter{color:green;)html"
       u8R"html(font-size:2em}</style><svg width="280" height="180" style="display:block;)html"
       u8R"html(background:#eee"><foreignObject x="10" y="10" width="80" height="40" )html"
       u8R"html(class="b">ab</foreignObject><foreignObject x="130" y="10" width="80" height="60" )html"
       u8R"html(class="l">one two three four</foreignObject><foreignObject x="10" y="90" width="80" )html"
       u8R"html(height="60" class="f">one two three</foreignObject>)html"
       u8R"html(<foreignObject x="130" y="90" width="80" height="60">)html"
       u8R"html(<p class="f l" style="margin:0">one two three</p></foreignObject></svg>)html",
       u8R"html(<div style="text-transform:capitalize;counter-reset:n">ab<svg width="60" )html"
       u8R"html(height="30"><foreignObject x="0" y="0" width="60" height="30">cd <i )html"
       u8R"html(style="counter-increment:n"></i></foreignObject></svg>ef<svg width="60" height="30">)html"
       u8R"html(<foreignObject x="0" y="0" width="60" height="30">g<b>h</b></foreignObject></svg>)html"
       u8R"html(<span class="n" style="counter-increment:n"></span></div>)html"
       u8R"html(<style>.n::before{content:counter(n)}</style><ol><li>a<li>)html"
       u8R"html(<svg width="100" height="50"><foreignObject x="0" y="0" width="100" height="50">)html"
       u8R"html(<ol style="margin:0"><li value="4">b<li>c</ol></foreignObject></svg><li>d</ol>)html",
       u8R"html(<div style="zoom:1.5"><svg width="180" height="120" style="background:#eee">)html"
       u8R"html(<foreignObject x="10" y="10" width="80" height="40" style="background:#cde">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(<foreignObject x="10" y="60" width="80" height="40" style="zoom:2;background:#cde">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(</svg></div>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="130" y="10" width="80" height="40"><svg width="60" height="30">)html"
       u8R"html(<linearGradient id="g"><stop stop-color="red"/><stop offset="1" stop-color="blue"/>)html"
       u8R"html(</linearGradient><rect width="60" height="30" fill="url(#g)"/></svg></foreignObject>)html"
       u8R"html(<rect x="10" y="90" width="80" height="40" fill="url(#g)"/></svg>)html"});
  }

  TEST_CASE("FragmentPainting: foreign objects where the render tree is wrong",
            "[FragmentPainting][svg:ForeignObjectElement]")
  {
    CheckScenesPaintLike(
      "svg-foreign-objects-fixed",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="130" y="10" width="60" height="60" style="width:100px;height:20px;)html"
        u8R"html(x:140px;y:30px"><div style="background:#c35;height:30px;width:60px">ab cd</div>)html"
        u8R"html(</foreignObject><foreignObject x="10" y="90" width="0" height="0" style="width:25%;)html"
        u8R"html(height:calc(10% + 2px)"><div style="background:#c35;height:30px;)html"
        u8R"html(width:60px">ab cd</div></foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="140" y="30" width="100" height="20">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="10" y="90" width="70" height="20">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(</svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="10" y="10" style="overflow:visible">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="130" y="10" width="40" height="0" style="overflow:visible">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="10" y="90" width="0" height="20" style="overflow:visible">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="130" y="90" width="40" height="20" style="overflow:visible;)html"
        u8R"html(width:auto"><div style="background:#c35;height:30px;width:60px">ab cd</div>)html"
        u8R"html(</foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="130" y="20" width="80" height="50" style="box-shadow:4px 4px 3px )html"
        u8R"html(#000;background:#fff">cd</foreignObject><foreignObject x="20" y="100" width="80" )html"
        u8R"html(height="50" style="outline:3px solid #c35;outline-offset:2px">ef</foreignObject>)html"
        u8R"html(</svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:138px;top:28px;width:80px;height:50px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;box-shadow:4px 4px 3px #000;)html"
        u8R"html(background:#fff">cd</div><div style="position:absolute;left:28px;top:108px;)html"
        u8R"html(width:80px;height:50px;box-sizing:border-box;overflow:hidden;outline:3px solid #c35;)html"
        u8R"html(outline-offset:2px">ef</div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="130" y="90" width="80" height="50" style="border-radius:20px;)html"
        u8R"html(background:#3a6;border:4px solid">gh</foreignObject>)html"
        u8R"html(<foreignObject x="130" y="10" width="80" height="40" style="filter:blur(2px)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<filter id="f" color-interpolation-filters="sRGB"><feOffset dx="10" dy="5"/>)html"
        u8R"html(</filter><foreignObject x="10" y="10" width="80" height="40" )html"
        u8R"html(style="filter:url(#f)"><div style="background:#c35;height:30px;)html"
        u8R"html(width:60px">ab cd</div></foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:138px;top:98px;width:80px;height:50px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;border-radius:20px;background:#3a6;)html"
        u8R"html(border:4px solid">gh</div><div style="position:absolute;left:138px;top:18px;)html"
        u8R"html(width:80px;height:40px;box-sizing:border-box;overflow:hidden;filter:blur(2px)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></div>)html"
        u8R"html(<div style="position:absolute;left:28px;top:23px;width:80px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;"><div style="background:#c35;height:30px;)html"
        u8R"html(width:60px">ab cd</div></div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1"><feFlood flood-color="#3a6"/>)html"
        u8R"html(</filter><filter id="i" filterUnits="userSpaceOnUse" x="0" y="0" width="280" )html"
        u8R"html(height="180"><feImage href="#o"/></filter><filter id="c"><feImage href="#p"/>)html"
        u8R"html(</filter><foreignObject x="10" y="10" width="80" height="40" )html"
        u8R"html(style="background:#fd6"><div style="filter:url(#f);width:40px;height:20px"></div>)html"
        u8R"html(</foreignObject><foreignObject x="10" y="90" width="80" height="40" id="o">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<g transform="translate(120 -80)"><rect width="1" height="1" filter="url(#i)"/></g>)html"
        u8R"html(<foreignObject x="130" y="90" width="80" height="40" style="background:#fd6" )html"
        u8R"html(id="p"><div style="filter:url(#c);background:#c35;width:40px;height:20px"></div>)html"
        u8R"html(</foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="10" y="10" width="80" height="40" style="background:#fd6">)html"
        u8R"html(<div style="width:40px;height:20px;background:#3a6"></div></foreignObject>)html"
        u8R"html(<foreignObject x="10" y="90" width="80" height="40">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="130" y="10" width="80" height="40">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="130" y="90" width="80" height="40" style="background:#fd6">)html"
        u8R"html(</foreignObject></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="20" y="20" width="100" height="100" style="background:#fd6">)html"
        u8R"html(<div style="position:relative;z-index:-1;left:20px;top:20px;width:50px;height:50px;)html"
        u8R"html(background:#238"></div></foreignObject><foreignObject x="140" y="20" width="100" )html"
        u8R"html(height="60" style="background:#cde"><div style="height:50%;width:50%;)html"
        u8R"html(background:#3a6"></div></foreignObject><rect x="60" y="60" width="150" height="20" )html"
        u8R"html(fill="teal"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:28px;top:28px;width:100px;height:100px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:#fd6">)html"
        u8R"html(<div style="margin:20px;width:50px;height:50px;background:#238"></div></div>)html"
        u8R"html(<div style="position:absolute;left:148px;top:28px;width:100px;height:60px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:#cde">)html"
        u8R"html(<div style="height:30px;width:50px;background:#3a6"></div></div>)html"
        u8R"html(<div style="position:absolute;left:68px;top:68px;width:150px;height:20px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:teal"></div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="10" y="10" width="100" height="50" style="columns:2;)html"
        u8R"html(column-rule:1px solid red;background:#cde">one two three four five six )html"
        u8R"html(seven</foreignObject><foreignObject x="130.5" y="10.5" width="50.3" height="40.7" )html"
        u8R"html(style="background:#cde;border:1px solid">ab</foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:18px;top:18px;width:100px;height:50px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;columns:2;column-rule:1px solid red;)html"
        u8R"html(background:#cde">one two three four five six seven</div>)html"
        u8R"html(<div style="position:absolute;left:138.5px;top:18.5px;width:50.3px;height:40.7px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:#cde;border:1px solid">ab</div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<clipPath id="c"><circle cx="40" cy="30" r="15"/></clipPath><mask id="m">)html"
        u8R"html(<rect x="10" y="90" width="40" height="40" fill="#fff"/></mask>)html"
        u8R"html(<foreignObject x="10" y="10" width="80" height="40" style="clip-path:url(#c)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="10" y="90" width="80" height="40" style="mask:url(#m)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="130" y="10" width="80" height="40" )html"
        u8R"html(style="mask-image:linear-gradient(90deg,#000,transparent)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(</svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:18px;top:18px;width:80px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;clip-path:circle(15px at 30px 20px)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></div>)html"
        u8R"html(<div style="position:absolute;left:18px;top:98px;width:40px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;"><div style="background:#c35;height:30px;)html"
        u8R"html(width:60px">ab cd</div></div><div style="position:absolute;left:138px;top:18px;)html"
        u8R"html(width:80px;height:40px;box-sizing:border-box;overflow:hidden;)html"
        u8R"html(mask-image:linear-gradient(90deg,#000,transparent)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="10" y="10" width="80" height="40">)html"
        u8R"html(<div style="mix-blend-mode:multiply;background:#c35;width:60px;height:30px"></div>)html"
        u8R"html(</foreignObject><foreignObject x="130" y="10" width="80" height="40" )html"
        u8R"html(style="background:#fd6"><div style="mix-blend-mode:multiply;background:#c35;)html"
        u8R"html(width:60px;height:30px"></div></foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:18px;top:18px;width:60px;height:30px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:#c35"></div>)html"
        u8R"html(<div style="position:absolute;left:138px;top:18px;width:80px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:#fd6">)html"
        u8R"html(<div style="mix-blend-mode:multiply;background:#c35;width:60px;height:30px"></div>)html"
        u8R"html(</div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="10" y="10" width="80" height="40">)html"
        u8R"html(<div style="background:linear-gradient(90deg,red,blue) fixed;width:70px;)html"
        u8R"html(height:30px"></div></foreignObject><foreignObject x="10" y="90" width="80" )html"
        u8R"html(height="40" style="background:linear-gradient(90deg,red,blue) fixed">)html"
        u8R"html(</foreignObject><g transform="translate(120)"><foreignObject x="10" y="10" )html"
        u8R"html(width="80" height="40" style="background:linear-gradient(90deg,red,blue) fixed">)html"
        u8R"html(</foreignObject></g><foreignObject x="10" y="90" width="80" height="40" )html"
        u8R"html(style="transform:translate(120px);background:linear-gradient(90deg,red,blue) )html"
        u8R"html(fixed"></foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:18px;top:18px;width:70px;height:30px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:linear-gradient(90deg,red,blue) )html"
        u8R"html(fixed"></div><div style="position:absolute;left:18px;top:98px;width:80px;)html"
        u8R"html(height:40px;box-sizing:border-box;overflow:hidden;)html"
        u8R"html(background:linear-gradient(90deg,red,blue) fixed"></div>)html"
        u8R"html(<div style="position:absolute;left:138px;top:18px;width:80px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:linear-gradient(90deg,red,blue)">)html"
        u8R"html(</div><div style="position:absolute;left:138px;top:98px;width:80px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:linear-gradient(90deg,red,blue)">)html"
        u8R"html(</div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;)html"
        u8R"html(background:#eee" viewBox="0 0 140 90"><foreignObject x="5" y="5" width="40" )html"
        u8R"html(height="20" style="background:linear-gradient(90deg,red,blue) fixed">)html"
        u8R"html(</foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:18px;top:18px;width:80px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:linear-gradient(90deg,red,blue) )html"
        u8R"html(fixed"></div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<g opacity=".5"><foreignObject x="20" y="20" width="20" height="10" )html"
        u8R"html(style="overflow:visible"><div style="background:#c35;height:30px;)html"
        u8R"html(width:60px">ab cd</div></foreignObject></g><g style="filter:drop-shadow(3px 3px 0 )html"
        u8R"html(#238)"><foreignObject x="130" y="20" width="20" height="10" )html"
        u8R"html(style="overflow:visible"><div style="position:relative;left:20px;)html"
        u8R"html(transform:scale(1.2,1.5);width:60px;height:20px;background:#3a6"></div>)html"
        u8R"html(</foreignObject></g><g style="outline:2px solid red">)html"
        u8R"html(<foreignObject x="20" y="90" width="40" height="20" style="overflow:visible">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject></g>)html"
        u8R"html(<g style="outline:2px solid red"><foreignObject x="130" y="90" width="40" )html"
        u8R"html(height="20" style="box-shadow:8px 8px 0 #238"></foreignObject></g></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:28px;top:28px;width:20px;height:10px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;overflow:visible;opacity:.5">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></div>)html"
        u8R"html(<div style="position:absolute;left:138px;top:28px;width:20px;height:10px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;overflow:visible">)html"
        u8R"html(<div style="position:absolute;left:23px;top:3px;transform:scale(1.2,1.5);width:60px;)html"
        u8R"html(height:20px;background:#238"></div><div style="position:relative;left:20px;)html"
        u8R"html(transform:scale(1.2,1.5);width:60px;height:20px;background:#3a6"></div></div>)html"
        u8R"html(<div style="position:absolute;left:28px;top:98px;width:40px;height:20px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;overflow:visible">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></div>)html"
        u8R"html(<div style="position:absolute;left:138px;top:98px;width:40px;height:20px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;box-shadow:8px 8px 0 #238"></div>)html"
        u8R"html(<div style="position:absolute;left:26px;top:96px;width:44px;height:24px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;border:2px solid red"></div>)html"
        u8R"html(<div style="position:absolute;left:136px;top:96px;width:44px;height:24px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;border:2px solid red"></div>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG text is filled where it is laid out", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-fill",
      {{u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10" y="26" fill="#238">XX</text>)html"
        u8R"html(<text x="60" y="26" fill="none">XX</text><text x="110" y="26" color="#3a6" )html"
        u8R"html(fill="currentcolor">X X</text><text x="10" y="66">X<tspan fill="#c35">X</tspan>)html"
        u8R"html(<tspan fill="#238" dx="10" dy="5">Xp</tspan></text>)html"
        u8R"html(<text x="110" y="66" fill="#c35">X<tspan visibility="hidden">X</tspan>X<tspan )html"
        u8R"html(style="display:none">X</tspan>X</text><text x="200" y="66" )html"
        u8R"html(visibility="hidden">X<tspan visibility="visible" fill="#238">X</tspan></text>)html"
        u8R"html(<text x="10" y="106" style="fill:url(#none)">XX</text>)html"
        u8R"html(<text x="60" y="106" style="fill:url(#none) #c35">XX</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 10h40v20H10z" fill="#238"/><path d="M110 10h20v20h-20zM150 )html"
        u8R"html(10h20v20h-20z" fill="#3a6"/><path d="M10 50h20v20H10z"/>)html"
        u8R"html(<path d="M30 50h20v20H30z" fill="#c35"/><path d="M60 55h20v20H60zM80 71h20v4H80z" )html"
        u8R"html(fill="#238"/><path d="M110 50h20v20h-20zM150 50h40v20h-40z" fill="#c35"/>)html"
        u8R"html(<path d="M220 50h20v20h-20z" fill="#238"/><path d="M60 90h40v20H60z" fill="#c35"/>)html"
        u8R"html(</svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10 40 80" y="26 36" )html"
        u8R"html(fill="#238">XXX</text><text x="150" y="40" rotate="45 0" fill="#c35">XX</text>)html"
        u8R"html(<text x="10" y="96" textLength="80" fill="#3a6">XX</text>)html"
        u8R"html(<text x="120" y="96" textLength="80" lengthAdjust="spacingAndGlyphs" )html"
        u8R"html(fill="#238">XX</text><path id="p" d="M20 150h60v-40" fill="none"/>)html"
        u8R"html(<text fill="#c35"><textPath href="#p" startOffset="20">XXX</textPath></text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 10h20v20H10zM40 20h20v20H40zM80 20h20v20H80z" fill="#238"/>)html"
        u8R"html(<path d="M150 24h20v20h-20z" transform="rotate(45 150 40)" fill="#c35"/>)html"
        u8R"html(<path d="M170 24h20v20h-20z" fill="#c35"/><path d="M10 80h20v20H10zM70 )html"
        u8R"html(80h20v20H70z" fill="#3a6"/><path d="M120 80h80v20h-80z" fill="#238"/>)html"
        u8R"html(<path d="M40 134h20v20H40zM60 134h20v20H60zM64 150v-20h20v20z" fill="#c35"/></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10" y="26" fill="#238" )html"
        u8R"html(fill-opacity=".5">X<tspan dx="-10">X</tspan></text>)html"
        u8R"html(<text x="60" y="26" fill="rgb(200 50 80/.5)" fill-opacity=".5">X<tspan dx="-10" )html"
        u8R"html(dy="5">X</tspan></text><text x="110 120" y="26" fill="#238" )html"
        u8R"html(fill-opacity=".5">XX</text><text x="160" y="26" fill="#238" )html"
        u8R"html(fill-opacity=".5">X<tspan dx="-10" fill="#c35">X</tspan></text>)html"
        u8R"html(<text x="10" y="66" fill="#238" fill-opacity=".5">X<tspan dx="-10" )html"
        u8R"html(stroke-width="3">X</tspan></text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 10h30v20H10z" fill="#238" fill-opacity=".5"/>)html"
        u8R"html(<path d="M60 10h20v20H60zM70 15h20v20H70z" fill="rgb(200 50 80)" )html"
        u8R"html(fill-opacity=".25"/><g fill="#238" fill-opacity=".5"><path d="M110 10h20v20h-20z"/>)html"
        u8R"html(<path d="M120 10h20v20h-20z"/><path d="M160 10h20v20h-20z"/></g>)html"
        u8R"html(<path d="M170 10h20v20h-20z" fill="#c35" fill-opacity=".5"/>)html"
        u8R"html(<path d="M10 50h30v20H10z" fill="#238" fill-opacity=".5"/></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text chunks are stroked as one shape", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-stroke",
      {{u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><g stroke="#c35" stroke-width="6" )html"
        u8R"html(fill="#238"><text x="10" y="26">XX</text><text x="70" y="26">X<tspan )html"
        u8R"html(fill="#3a6">X</tspan></text><text x="130" y="26" paint-order="stroke">X<tspan )html"
        u8R"html(fill="#3a6">X</tspan></text><text x="190 210" y="26" fill="#238">XX</text>)html"
        u8R"html(<text x="10" y="76" paint-order="markers stroke">X</text>)html"
        u8R"html(<text x="50" y="76">X<tspan paint-order="stroke" fill="#3a6">X</tspan></text>)html"
        u8R"html(<text x="110" y="76" stroke="none">X</text><text x="150" y="76" )html"
        u8R"html(stroke-width="0">X</text><text x="190" y="76" fill="none">XX</text></g></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<g stroke="#c35" stroke-width="6" fill="#238"><path d="M10 10h20v20h-20z M30 )html"
        u8R"html(10h20v20h-20z"/><path d="M70 10h20v20h-20z" stroke="none"/>)html"
        u8R"html(<path d="M90 10h20v20h-20z" stroke="none" fill="#3a6"/>)html"
        u8R"html(<path d="M70 10h20v20h-20z M90 10h20v20h-20z" fill="none"/>)html"
        u8R"html(<path d="M130 10h20v20h-20z M150 10h20v20h-20z" fill="none"/>)html"
        u8R"html(<path d="M130 10h20v20h-20z" stroke="none"/><path d="M150 10h20v20h-20z" )html"
        u8R"html(stroke="none" fill="#3a6"/><path d="M190 10h20v20h-20z"/>)html"
        u8R"html(<path d="M210 10h20v20h-20z"/><path d="M10 60h20v20h-20z" paint-order="stroke"/>)html"
        u8R"html(<path d="M50 60h20v20h-20z" stroke="none"/><path d="M70 60h20v20h-20z" )html"
        u8R"html(fill="none"/><path d="M50 60h20v20h-20z" fill="none"/>)html"
        u8R"html(<path d="M70 60h20v20h-20z" stroke="none" fill="#3a6"/>)html"
        u8R"html(<path d="M110 60h20v20h-20zM150 60h20v20h-20z" stroke="none"/>)html"
        u8R"html(<path d="M190 60h20v20h-20z M210 60h20v20h-20z" fill="none"/></g></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><g stroke="#c35" fill="none" )html"
        u8R"html(stroke-width="6"><text x="10" y="26" stroke-opacity=".5">XX</text>)html"
        u8R"html(<text x="70" y="26" stroke-opacity=".5">X<tspan fill-opacity=".3">X</tspan></text>)html"
        u8R"html(<text x="130" y="26" stroke-dasharray="6 4" stroke-dashoffset="3" )html"
        u8R"html(stroke-width="3">XX</text><text x="190" y="26" stroke-linejoin="round">X</text>)html"
        u8R"html(<text x="230" y="26" stroke-linejoin="bevel">X</text>)html"
        u8R"html(<text x="10" y="76" stroke-width="2%">X</text><g transform="translate(50 40) )html"
        u8R"html(scale(2 1)"><text x="0" y="36">X</text><text x="30" y="36" )html"
        u8R"html(vector-effect="non-scaling-stroke">X<tspan>X</tspan></text>)html"
        u8R"html(<text x="80" y="36">X<tspan vector-effect="non-scaling-stroke">X</tspan></text></g>)html"
        u8R"html(<text x="10" y="136" stroke-dasharray="none" rotate="20">XX</text></g></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<g stroke="#c35" fill="none" stroke-width="6"><path d="M10 10h20v20h-20z M30 )html"
        u8R"html(10h20v20h-20z" stroke-opacity=".5"/><path d="M70 10h20v20h-20z M90 10h20v20h-20z" )html"
        u8R"html(stroke-opacity=".5"/><path d="M130 10h20v20h-20z M150 10h20v20h-20z" )html"
        u8R"html(stroke-dasharray="6 4" stroke-dashoffset="3" stroke-width="3"/>)html"
        u8R"html(<path d="M190 10h20v20h-20z" stroke-linejoin="round"/>)html"
        u8R"html(<path d="M230 10h20v20h-20z" stroke-linejoin="bevel"/>)html"
        u8R"html(<path d="M10 60h20v20h-20z" stroke-width="2%"/>)html"
        u8R"html(<g transform="translate(50 40) scale(2 1)"><path d="M0 20h20v20h-20z"/>)html"
        u8R"html(<path d="M30 20h20v20h-20z" vector-effect="non-scaling-stroke"/>)html"
        u8R"html(<path d="M50 20h20v20h-20z"/><path d="M80 20h20v20h-20z"/>)html"
        u8R"html(<path d="M100 20h20v20h-20z" vector-effect="non-scaling-stroke"/></g>)html"
        u8R"html(<path d="M10 120h20v20h-20z" transform="rotate(20 10 136)"/>)html"
        u8R"html(<path d="M30 120h20v20h-20z" transform="rotate(20 30 136)"/></g></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text takes gradients and patterns", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-paint-servers",
      {{u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><linearGradient id="g">)html"
        u8R"html(<stop stop-color="red"/><stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<linearGradient id="u" gradientUnits="userSpaceOnUse" x1="50" x2="200">)html"
        u8R"html(<stop stop-color="lime"/><stop offset="1" stop-color="navy"/></linearGradient>)html"
        u8R"html(<linearGradient id="v" x2="0" y2="1"><stop stop-color="red"/>)html"
        u8R"html(<stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<pattern id="p" width="8" height="8" patternUnits="userSpaceOnUse">)html"
        u8R"html(<rect width="8" height="8" fill="#fd6"/><circle cx="4" cy="4" r="3" fill="#238"/>)html"
        u8R"html(</pattern><pattern id="q" width=".25" height=".5">)html"
        u8R"html(<rect width="7" height="5" fill="#3a6"/></pattern>)html"
        u8R"html(<text x="10" y="26" fill="url(#g)">XX XX</text>)html"
        u8R"html(<text x="130" y="26">X<tspan fill="url(#g)">X<tspan dx="20">X</tspan>)html"
        u8R"html(</tspan>X</text><text x="10" y="66" fill="url(#u)">XX<tspan dx="50" )html"
        u8R"html(dy="5">XX</tspan></text><text x="10" y="106" fill="url(#p)">XX<tspan dx="4" )html"
        u8R"html(dy="3">X</tspan></text><text x="110" y="106" fill="url(#q)">XX<tspan )html"
        u8R"html(dy="20">XX</tspan></text><text x="10" y="156" fill="none" stroke="url(#g)" )html"
        u8R"html(stroke-width="5">XX X</text><text x="110" y="156" fill="url(#g)" )html"
        u8R"html(fill-opacity=".5">XX</text><text x="180" y="156" fill="url(#g)" rotate="30 0" )html"
        u8R"html(textLength="60">XX</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<linearGradient id="g"><stop stop-color="red"/><stop offset="1" stop-color="blue"/>)html"
        u8R"html(</linearGradient><linearGradient id="u" gradientUnits="userSpaceOnUse" x1="50" )html"
        u8R"html(x2="200"><stop stop-color="lime"/><stop offset="1" stop-color="navy"/>)html"
        u8R"html(</linearGradient><linearGradient id="v" x2="0" y2="1"><stop stop-color="red"/>)html"
        u8R"html(<stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<pattern id="p" width="8" height="8" patternUnits="userSpaceOnUse">)html"
        u8R"html(<rect width="8" height="8" fill="#fd6"/><circle cx="4" cy="4" r="3" fill="#238"/>)html"
        u8R"html(</pattern><pattern id="q" width=".25" height=".5">)html"
        u8R"html(<rect width="7" height="5" fill="#3a6"/></pattern>)html"
        u8R"html(<path d="M10 10h40v20H10zM70 10h40v20H70z" fill="url(#g)"/>)html"
        u8R"html(<path d="M130 10h20v20h-20zM210 10h20v20h-20z"/>)html"
        u8R"html(<path d="M130 10h0v20h0z M150 10h20v20h-20zM190 10h20v20h-20zM230 10h0v20h0z" )html"
        u8R"html(fill="url(#g)"/><path d="M10 50h40v20H10zM100 55h40v20h-40z" fill="url(#u)"/>)html"
        u8R"html(<path d="M10 90h40v20H10zM54 93h20v20H54z" fill="url(#p)"/>)html"
        u8R"html(<path d="M110 90h40v20h-40zM150 110h40v20h-40z" fill="url(#q)"/>)html"
        u8R"html(<path d="M10 140h20v20h-20z M30 140h20v20h-20z M70 140h20v20h-20z" fill="none" )html"
        u8R"html(stroke="url(#g)" stroke-width="5"/><path d="M110 140h40v20h-40z" fill="url(#g)" )html"
        u8R"html(fill-opacity=".5"/><path d="M188 142.144l17.321 10l-10 17.321l-17.321-10zM220 )html"
        u8R"html(140h20v20h-20z" fill="url(#g)"/></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><linearGradient id="g">)html"
        u8R"html(<stop stop-color="red"/><stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<linearGradient id="u" gradientUnits="userSpaceOnUse" x1="50" x2="200">)html"
        u8R"html(<stop stop-color="lime"/><stop offset="1" stop-color="navy"/></linearGradient>)html"
        u8R"html(<linearGradient id="v" x2="0" y2="1"><stop stop-color="red"/>)html"
        u8R"html(<stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<pattern id="p" width="8" height="8" patternUnits="userSpaceOnUse">)html"
        u8R"html(<rect width="8" height="8" fill="#fd6"/><circle cx="4" cy="4" r="3" fill="#238"/>)html"
        u8R"html(</pattern><pattern id="q" width=".25" height=".5">)html"
        u8R"html(<rect width="7" height="5" fill="#3a6"/></pattern>)html"
        u8R"html(<text x="30" y="10" style="writing-mode:vertical-rl;)html"
        u8R"html(text-orientation:upright" fill="url(#v)">XX</text>)html"
        u8R"html(<text x="80" y="10" style="writing-mode:vertical-rl" fill="url(#v)">XX</text>)html"
        u8R"html(<text x="130" y="10" style="writing-mode:vertical-rl;)html"
        u8R"html(text-orientation:upright" fill="url(#p)">XX</text>)html"
        u8R"html(<text x="180" y="10" style="writing-mode:vertical-rl;)html"
        u8R"html(text-orientation:upright" fill="none" stroke="url(#v)" stroke-width="6">XX</text>)html"
        u8R"html(<text x="10" y="100" lengthAdjust="spacingAndGlyphs" textLength="100" )html"
        u8R"html(fill="url(#p)">XX</text><g transform="translate(140 100) skewX(20)">)html"
        u8R"html(<text fill="url(#g)">X</text></g></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<linearGradient id="g"><stop stop-color="red"/><stop offset="1" stop-color="blue"/>)html"
        u8R"html(</linearGradient><linearGradient id="u" gradientUnits="userSpaceOnUse" x1="50" )html"
        u8R"html(x2="200"><stop stop-color="lime"/><stop offset="1" stop-color="navy"/>)html"
        u8R"html(</linearGradient><linearGradient id="v" x2="0" y2="1"><stop stop-color="red"/>)html"
        u8R"html(<stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<pattern id="p" width="8" height="8" patternUnits="userSpaceOnUse">)html"
        u8R"html(<rect width="8" height="8" fill="#fd6"/><circle cx="4" cy="4" r="3" fill="#238"/>)html"
        u8R"html(</pattern><pattern id="q" width=".25" height=".5">)html"
        u8R"html(<rect width="7" height="5" fill="#3a6"/></pattern>)html"
        u8R"html(<path d="M20 10h20v40H20z" fill="url(#v)"/><path d="M70 10h20v40H70z" )html"
        u8R"html(fill="url(#v)"/><path d="M120 10h20v40h-20z" fill="url(#p)"/>)html"
        u8R"html(<path d="M170 10h20v20h-20zM170 30h20v20h-20z" fill="none" stroke="url(#v)" )html"
        u8R"html(stroke-width="6"/><path d="M10 84h100v20H10z" fill="url(#p)"/>)html"
        u8R"html(<g transform="translate(140 100) skewX(20)"><path d="M0-16h20v20H0z" )html"
        u8R"html(fill="url(#g)"/></g></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: effects on SVG text and elements in it", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-effects",
      {{u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><clipPath id="c" )html"
        u8R"html(clipPathUnits="objectBoundingBox"><path d="M0 0h.75v.5H0z"/></clipPath>)html"
        u8R"html(<clipPath id="d"><path d="M0 0h300v20H0z"/></clipPath>)html"
        u8R"html(<mask id="m" maskContentUnits="objectBoundingBox">)html"
        u8R"html(<path d="M0 0h.5v1H0z" fill="#fff"/><path d="M.5 0h.5v1H.5z" fill="#888"/></mask>)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1"><feFlood flood-color="#3a6"/>)html"
        u8R"html(</filter><filter id="o" x="-1" y="-1" width="3" height="3">)html"
        u8R"html(<feOffset dx="5" dy="5"/></filter><text x="10" y="26" opacity=".5" stroke="#c35" )html"
        u8R"html(stroke-width="6">XX</text><text x="70" y="26" clip-path="url(#c)">XX</text>)html"
        u8R"html(<text x="130" y="26" style="clip-path:inset(0 25% 0 0)">XX</text>)html"
        u8R"html(<text x="190" y="26" mask="url(#m)">XX</text><text x="10" y="76" )html"
        u8R"html(filter="url(#f)">XX</text><text x="70" y="76" filter="url(#o)">XX</text>)html"
        u8R"html(<text x="130" y="76" fill="#3a6" style="mix-blend-mode:multiply">XX</text>)html"
        u8R"html(<text x="190" y="76" clip-path="url(#d)" transform="translate(0 0)">XX</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<clipPath id="c" clipPathUnits="objectBoundingBox"><path d="M0 0h.75v.5H0z"/>)html"
        u8R"html(</clipPath><clipPath id="d"><path d="M0 0h300v20H0z"/></clipPath>)html"
        u8R"html(<mask id="m" maskContentUnits="objectBoundingBox">)html"
        u8R"html(<path d="M0 0h.5v1H0z" fill="#fff"/><path d="M.5 0h.5v1H.5z" fill="#888"/></mask>)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1"><feFlood flood-color="#3a6"/>)html"
        u8R"html(</filter><filter id="o" x="-1" y="-1" width="3" height="3">)html"
        u8R"html(<feOffset dx="5" dy="5"/></filter><path d="M10 10h20v20h-20z M30 10h20v20h-20z" )html"
        u8R"html(opacity=".5" stroke="#c35" stroke-width="6"/><path d="M70 10h30v10H70zM130 )html"
        u8R"html(10h30v20h-30z"/><path d="M190 10h40v20h-40z" mask="url(#m)"/>)html"
        u8R"html(<path d="M10 60h40v20H10z" fill="#3a6"/><path d="M75 65h40v20H75z"/>)html"
        u8R"html(<path d="M130 60h40v20h-40z" fill="#3a6" style="mix-blend-mode:multiply"/></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><clipPath id="c" )html"
        u8R"html(clipPathUnits="objectBoundingBox"><path d="M0 0h.75v.5H0z"/></clipPath>)html"
        u8R"html(<clipPath id="d"><path d="M0 0h300v20H0z"/></clipPath>)html"
        u8R"html(<mask id="m" maskContentUnits="objectBoundingBox">)html"
        u8R"html(<path d="M0 0h.5v1H0z" fill="#fff"/><path d="M.5 0h.5v1H.5z" fill="#888"/></mask>)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1"><feFlood flood-color="#3a6"/>)html"
        u8R"html(</filter><filter id="o" x="-1" y="-1" width="3" height="3">)html"
        u8R"html(<feOffset dx="5" dy="5"/></filter><text x="10" y="26">X<tspan opacity=".5" )html"
        u8R"html(stroke="#c35" stroke-width="6">X</tspan>X</text>)html"
        u8R"html(<text x="90" y="26">XX<tspan clip-path="url(#c)">XX</tspan></text>)html"
        u8R"html(<text x="190" y="26">X<tspan style="clip-path:inset(0 25% 0 0)">XX</tspan>X</text>)html"
        u8R"html(<text x="10" y="76">XX<tspan mask="url(#m)">XX</tspan></text>)html"
        u8R"html(<text x="110" y="76" fill="#c35">X<tspan filter="url(#f)">X</tspan>X</text>)html"
        u8R"html(<text x="190" y="76" fill="#c35">X<tspan fill="#238" )html"
        u8R"html(filter="url(#o)">X</tspan>X</text><text x="10" y="126" fill="#fd6">X<tspan )html"
        u8R"html(style="mix-blend-mode:multiply" dx="-10" fill="#3a6">X</tspan></text>)html"
        u8R"html(<text x="70" y="126" fill="#c35">X<tspan opacity=".5" dx="-10" fill="#238">X<tspan )html"
        u8R"html(opacity=".5" dx="-10">X</tspan></tspan>X</text>)html"
        u8R"html(<text x="150" y="126" opacity=".5" fill="#c35">X<tspan fill="#238" )html"
        u8R"html(dx="-10">X</tspan></text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<clipPath id="c" clipPathUnits="objectBoundingBox"><path d="M0 0h.75v.5H0z"/>)html"
        u8R"html(</clipPath><clipPath id="d"><path d="M0 0h300v20H0z"/></clipPath>)html"
        u8R"html(<mask id="m" maskContentUnits="objectBoundingBox">)html"
        u8R"html(<path d="M0 0h.5v1H0z" fill="#fff"/><path d="M.5 0h.5v1H.5z" fill="#888"/></mask>)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1"><feFlood flood-color="#3a6"/>)html"
        u8R"html(</filter><filter id="o" x="-1" y="-1" width="3" height="3">)html"
        u8R"html(<feOffset dx="5" dy="5"/></filter><path d="M10 10h20v20H10z"/>)html"
        u8R"html(<path d="M30 10h20v20H30z" opacity=".5" stroke="#c35" stroke-width="6"/>)html"
        u8R"html(<path d="M50 10h20v20H50z"/><path d="M90 10h40v20H90zM130 10h20v10h-20z"/>)html"
        u8R"html(<path d="M190 10h60v20h-60zM250 10h20v20h-20z"/><path d="M10 60h40v20H10z"/>)html"
        u8R"html(<g mask="url(#m)"><path d="M10 60h80v20H10z" fill="none"/>)html"
        u8R"html(<path d="M50 60h40v20H50z"/></g><path d="M110 60h60v20h-60z" fill="#3a6"/>)html"
        u8R"html(<path d="M150 60h20v20h-20z" fill="#c35"/><path d="M190 60h20v20h-20z" )html"
        u8R"html(fill="#c35"/><path d="M215 65h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M230 60h20v20h-20z" fill="#c35"/><path d="M10 110h20v20H10z" fill="#fd6"/>)html"
        u8R"html(<path d="M20 110h20v20H20z" fill="#3a6" style="mix-blend-mode:multiply"/>)html"
        u8R"html(<path d="M70 110h20v20H70z" fill="#c35"/><g opacity=".5" fill="#238">)html"
        u8R"html(<path d="M80 110h20v20H80z"/><path d="M90 110h20v20H90z" opacity=".5"/></g>)html"
        u8R"html(<path d="M110 110h20v20h-20z" fill="#c35"/><g opacity=".5">)html"
        u8R"html(<path d="M150 110h20v20h-20z" fill="#c35"/><path d="M160 110h20v20h-20z" )html"
        u8R"html(fill="#238"/></g></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text's line decorations", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-lines",
      {{u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10" y="30" fill="#238" )html"
        u8R"html(text-decoration="underline">XX</text><text x="70" y="30" fill="#238" )html"
        u8R"html(text-decoration="overline underline" stroke="#c35">X</text>)html"
        u8R"html(<g fill="#3a6" text-decoration="underline"><text x="110" y="30" fill="#238">X<tspan )html"
        u8R"html(fill="#fd6" text-decoration="line-through">X</tspan></text></g>)html"
        u8R"html(<text x="170" y="30" fill="#238" text-decoration="underline">X<tspan fill="#c35" )html"
        u8R"html(text-decoration="underline">X</tspan>X</text><text x="10" y="80" fill="none" )html"
        u8R"html(text-decoration="line-through">XX</text><text x="70" y="80" fill="none" )html"
        u8R"html(stroke="#c35" stroke-width="2" paint-order="stroke" )html"
        u8R"html(text-decoration="line-through">X</text><text x="110" y="80" fill="#238" )html"
        u8R"html(fill-opacity=".5" text-decoration="underline">X<tspan fill="none">XX</tspan></text>)html"
        u8R"html(<text x="190" y="80" fill="#238" text-decoration="underline">X<tspan )html"
        u8R"html(visibility="hidden">X</tspan>X</text><text x="10" y="130" fill="#238" )html"
        u8R"html(text-decoration="underline">X<tspan opacity=".5">X</tspan>X</text>)html"
        u8R"html(<text x="90" y="130" fill="#238" text-decoration="underline">X<tspan fill="#c35" )html"
        u8R"html(baseline-shift="10">X</tspan>X</text><text x="170" y="130" fill="#238" )html"
        u8R"html(text-decoration="underline">X<tspan fill="#c35" dy="10">X</tspan>X</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 31h40v4h-40z" fill="#238"/><path d="M10 14h20v20h-20z M30 )html"
        u8R"html(14h20v20h-20z" fill="#238"/><path d="M70 31h20v4h-20z" fill="#238" stroke="#c35"/>)html"
        u8R"html(<path d="M70 11.25h20v4h-20z" fill="#238" stroke="#c35"/>)html"
        u8R"html(<path d="M70 14h20v20h-20z" fill="#238" stroke="#c35"/>)html"
        u8R"html(<path d="M110 31h40v4h-40z" fill="#3a6"/><path d="M110 14h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M130 14h20v20h-20z" fill="#fd6"/><path d="M130 23.2917h20v4h-20z" )html"
        u8R"html(fill="#fd6"/><path d="M170 31h60v4h-60z" fill="#238"/>)html"
        u8R"html(<path d="M190 31h20v4h-20z" fill="#c35"/><path d="M170 14h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M190 14h20v20h-20z" fill="#c35"/><path d="M210 14h20v20h-20z" )html"
        u8R"html(fill="#238"/><path d="M70 64h20v20h-20z" fill="none" stroke="#c35" )html"
        u8R"html(stroke-width="2"/><path d="M70 73.2917h20v4h-20z" fill="none" stroke="#c35" )html"
        u8R"html(stroke-width="2"/><path d="M110 81h60v4h-60z" fill="#238" fill-opacity=".5"/>)html"
        u8R"html(<path d="M110 64h20v20h-20z" fill="#238" fill-opacity=".5"/>)html"
        u8R"html(<path d="M190 81h20v4h-20zM230 81h20v4h-20zM190 64h20v20h-20zM230 64h20v20h-20z" )html"
        u8R"html(fill="#238"/><path d="M10 131h20v4h-20zM10 114h20v20h-20zM50 131h20v4h-20zM50 )html"
        u8R"html(114h20v20h-20z" fill="#238"/><g opacity=".5" fill="#238">)html"
        u8R"html(<path d="M30 131h20v4h-20z" /><path d="M30 114h20v20h-20z" /></g>)html"
        u8R"html(<path d="M90 131h60v4h-60z" fill="#238"/><path d="M90 114h20v20h-20zM130 )html"
        u8R"html(114h20v20h-20z" fill="#238"/><path d="M110 104h20v20h-20z" fill="#c35"/>)html"
        u8R"html(<path d="M170 131h20v4h-20zM190 141h40v4h-40z" fill="#238"/>)html"
        u8R"html(<path d="M170 114h20v20h-20zM210 124h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M190 124h20v20h-20z" fill="#c35"/></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><g fill="none"><g fill="#238">)html"
        u8R"html(<text x="10" y="10" style="text-decoration:underline double">  </text>)html"
        u8R"html(<text x="70" y="10" style="text-decoration:underline dashed">  </text>)html"
        u8R"html(<text x="130" y="10" style="text-decoration:underline dotted">  </text>)html"
        u8R"html(<text x="190" y="10" style="text-decoration:underline;)html"
        u8R"html(text-underline-offset:9px"> <tspan style="text-decoration:overline"> </tspan>)html"
        u8R"html(</text><text x="10" y="60" style="text-decoration:underline" )html"
        u8R"html(textLength="60">  </text><text x="90" y="60" style="text-decoration:underline" )html"
        u8R"html(textLength="60" lengthAdjust="spacingAndGlyphs">  </text>)html"
        u8R"html(<text x="170" y="60" style="text-decoration:underline" rotate="30">  </text>)html"
        u8R"html(<text x="10" y="110" style="text-decoration:underline;)html"
        u8R"html(text-underline-position:under"> <tspan font-size="40"> </tspan></text>)html"
        u8R"html(<text x="100" y="110" style="text-decoration:underline" stroke="#c35" )html"
        u8R"html(stroke-width="2"> <tspan> </tspan> </text><text x="190" y="110" )html"
        u8R"html(style="text-decoration:underline;text-decoration-thickness:auto!important"> <tspan )html"
        u8R"html(font-size="40"> </tspan></text></g></g></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><g fill="#238">)html"
        u8R"html(<path d="M10 11h40v4h-40zM10 19h40v4h-40z" /><path d="M70 11h8v4h-8zM86 )html"
        u8R"html(11h8v4h-8zM102 11h8v4h-8z" /><ellipse cx="132" cy="13" rx="2" ry="2"/>)html"
        u8R"html(<ellipse cx="140" cy="13" rx="2" ry="2"/><ellipse cx="148" cy="13" rx="2" ry="2"/>)html"
        u8R"html(<ellipse cx="156" cy="13" rx="2" ry="2"/><ellipse cx="164" cy="13" rx="2" ry="2"/>)html"
        u8R"html(<path d="M190 19h40v4h-40z" /><path d="M210 -8.75h20v4h-20z" />)html"
        u8R"html(<path d="M10 61h20v4h-20zM50 61h20v4h-20z" /><path d="M90 61h60v4h-60z" />)html"
        u8R"html(<g transform="rotate(30 170 60)"><path d="M170 61h20v4h-20z" /></g>)html"
        u8R"html(<g transform="rotate(30 190 60)"><path d="M190 61h20v4h-20z" /></g>)html"
        u8R"html(<path d="M10 119h60v4H10z" /><path d="M100 111h60v4h-60z" stroke="#c35" )html"
        u8R"html(stroke-width="2"/><path d="M190 111h60v1.25h-60z" /></g></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text's shadows", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-shadows",
      {{u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10" y="30" fill="#238" )html"
        u8R"html(style="text-shadow:5px 8px #c35">XX</text><text x="70" y="30" fill="#238" )html"
        u8R"html(stroke="#3a6" stroke-width="4" style="text-shadow:8px 8px rgb(200 50 )html"
        u8R"html(80/.5)">X</text><text x="120" y="30" fill="#238" text-decoration="underline" )html"
        u8R"html(style="text-shadow:30px 0 #c35">X</text><text x="190" y="30" fill="#238" )html"
        u8R"html(style="text-shadow:4px 4px #c35,8px 8px #3a6">X</text>)html"
        u8R"html(<text x="230" y="30" fill="none" style="text-shadow:4px 4px #c35">X</text>)html"
        u8R"html(<text x="10" y="80" fill="#238" fill-opacity=".3" style="text-shadow:25px 0 )html"
        u8R"html(#c35">X</text><text x="70" y="80" fill="transparent" style="text-shadow:5px 5px )html"
        u8R"html(#c35">X</text><text x="120" y="80" fill="#238" color="#fd6" style="text-shadow:0 )html"
        u8R"html(10px">X<tspan style="text-shadow:none">X</tspan>)html"
        u8R"html(<tspan style="text-shadow:0 10px #c35">X</tspan></text>)html"
        u8R"html(<text x="200" y="80" fill="#238" rotate="90" style="text-shadow:25px 0 )html"
        u8R"html(#c35">X</text><text x="10" y="130" fill="#238" style="text-shadow:0 10px )html"
        u8R"html(#c35">X<tspan dx="-10" fill="#fd6">X</tspan></text>)html"
        u8R"html(<g transform="translate(70 100) scale(2 1)"><text y="20" fill="#238" )html"
        u8R"html(style="text-shadow:10px 10px #c35">X</text></g></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M15 22h20v20h-20z M35 22h20v20h-20z" fill="#c35"/>)html"
        u8R"html(<path d="M10 14h20v20h-20z M30 14h20v20h-20z" fill="#238"/><g opacity=".5">)html"
        u8R"html(<path d="M78 22h20v20h-20z" fill="rgb(200 50 80)" stroke="rgb(200 50 80)" )html"
        u8R"html(stroke-width="4"/></g><path d="M70 14h20v20h-20z" fill="#238" stroke="#3a6" )html"
        u8R"html(stroke-width="4"/><path d="M150 14h20v20h-20zM150 31h20v4h-20z" fill="#c35"/>)html"
        u8R"html(<path d="M120 14h20v20h-20zM120 31h20v4h-20z" fill="#238"/>)html"
        u8R"html(<path d="M198 22h20v20h-20z" fill="#3a6"/><path d="M194 18h20v20h-20z" )html"
        u8R"html(fill="#c35"/><path d="M190 14h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M35 64h20v20h-20z" fill="#c35"/><path d="M10 64h20v20h-20z" fill="#238" )html"
        u8R"html(fill-opacity=".3"/><path d="M75 69h20v20h-20z" fill="#c35"/>)html"
        u8R"html(<path d="M120 74h20v20h-20z" fill="#fd6"/><path d="M160 74h20v20h-20z" )html"
        u8R"html(fill="#c35"/><path d="M120 64h20v20h-20z M140 64h20v20h-20z M160 64h20v20h-20z" )html"
        u8R"html(fill="#238"/><path d="M221 80h20v20h-20z" fill="#c35"/>)html"
        u8R"html(<path d="M196 80h20v20h-20z" fill="#238"/><path d="M10 124h30v20H10z" fill="#c35"/>)html"
        u8R"html(<path d="M10 114h20v20h-20z" fill="#238"/><path d="M20 114h20v20h-20z" )html"
        u8R"html(fill="#fd6"/><g transform="translate(70 100) scale(2 1)">)html"
        u8R"html(<path d="M10 14h20v20h-20z" fill="#c35"/><path d="M0 4h20v20h-20z" fill="#238"/>)html"
        u8R"html(</g></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="30" y="60" fill="#238" )html"
        u8R"html(style="text-shadow:5px 5px 6px #c35">XX</text><text x="150" y="60" fill="#238" )html"
        u8R"html(opacity=".5" style="text-shadow:5px 5px 6px #c35">XX</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M30 44h20v20h-20z M50 44h20v20h-20z" fill="#238" )html"
        u8R"html(style="filter:drop-shadow(5px 5px 3px #c35)"/><g opacity=".5">)html"
        u8R"html(<path d="M150 44h20v20h-20z M170 44h20v20h-20z" fill="#238" )html"
        u8R"html(style="filter:drop-shadow(5px 5px 3px #c35)"/></g></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text in clip paths and other resources", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-clips",
      {{u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><clipPath id="a">)html"
        u8R"html(<text x="10" y="30" fill="none" stroke="red" stroke-width="9" opacity="0">X<tspan )html"
        u8R"html(visibility="hidden">X</tspan>X<tspan opacity=".5" dx="5">X</tspan></text>)html"
        u8R"html(</clipPath><clipPath id="b"><text x="130" y="30" )html"
        u8R"html(text-decoration="underline">XX</text><path d="M190 20h30v5h-30z"/></clipPath>)html"
        u8R"html(<clipPath id="c"><text x="10" y="80" clip-path="url(#h)">XX</text></clipPath>)html"
        u8R"html(<clipPath id="h"><path d="M20 60h30v15H20z"/></clipPath><clipPath id="d">)html"
        u8R"html(<text x="70" y="80">X<tspan clip-path="url(#i)">X</tspan>X</text></clipPath>)html"
        u8R"html(<clipPath id="i"><path d="M70 60h80v15H70z"/></clipPath>)html"
        u8R"html(<clipPath id="e" clipPathUnits="objectBoundingBox">)html"
        u8R"html(<text transform="scale(.025)" x="0" y="16">XX</text></clipPath><clipPath id="g">)html"
        u8R"html(<use href="#t" x="5"/></clipPath><text id="t" x="200" y="80" fill="none">XX</text>)html"
        u8R"html(<path d="M0 0h120v45H0z" fill="#238" clip-path="url(#a)"/>)html"
        u8R"html(<path d="M120 0h120v45H120z" fill="#c35" clip-path="url(#b)"/>)html"
        u8R"html(<path d="M0 50h60v45H0z" fill="#3a6" clip-path="url(#c)"/>)html"
        u8R"html(<path d="M60 50h80v45H60z" fill="#238" clip-path="url(#d)"/>)html"
        u8R"html(<path d="M10 110h80v40H10z" fill="#c35" clip-path="url(#e)"/>)html"
        u8R"html(<path d="M180 50h90v45h-90z" fill="#3a6" clip-path="url(#g)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 14h20v20h-20zM50 14h20v20h-20zM75 14h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M130 14h20v20h-20z M150 14h20v20h-20zM130 31h40v4h-40zM190 20h30v5h-30z" )html"
        u8R"html(fill="#c35"/><path d="M20 64h30v11H20z" fill="#3a6"/>)html"
        u8R"html(<path d="M70 64h20v20h-20zM110 64h20v20h-20zM90 64h20v11H90z" fill="#238"/>)html"
        u8R"html(<path d="M10 110h80v20H10z" fill="#c35"/><path d="M205 64h20v20h-20z M225 )html"
        u8R"html(64h20v20h-20z" fill="#3a6"/></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><mask id="m">)html"
        u8R"html(<text x="10" y="30" fill="#fff">XX</text></mask>)html"
        u8R"html(<path d="M0 0h60v45H0z" fill="#238" mask="url(#m)"/>)html"
        u8R"html(<pattern id="p" width="30" height="30" patternUnits="userSpaceOnUse">)html"
        u8R"html(<text y="16" fill="#c35">X</text></pattern><path d="M90 0h60v60H90z" )html"
        u8R"html(fill="url(#p)"/><marker id="k" markerWidth="20" markerHeight="20" )html"
        u8R"html(markerUnits="userSpaceOnUse"><text y="16" fill="#3a6">X</text></marker>)html"
        u8R"html(<path d="M170 10h50" marker-start="url(#k)" marker-end="url(#k)"/>)html"
        u8R"html(<g transform="translate(10 60)"><text id="t" y="16" fill="#238">X</text></g>)html"
        u8R"html(<use href="#t" x="60" y="60"/><filter id="f" x="0" y="0" width="1" height="1">)html"
        u8R"html(<feImage href="#t"/></filter><path d="M100 60h40v40h-40z" fill="red" )html"
        u8R"html(filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 14h20v20h-20z M30 14h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M90 0h20v20H90zM120 0h20v20h-20zM90 30h20v20H90zM120 30h20v20h-20z" )html"
        u8R"html(fill="#c35"/><path d="M170 10h20v20h-20zM220 10h20v20h-20z" fill="#3a6"/>)html"
        u8R"html(<path d="M10 60h20v20H10zM60 60h20v20H60zM100 60h20v20h-20z" fill="#238"/></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text's outlines, boxes and first letters", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    // The reference's wave is stroked as a curve, not drawn in short lines.
    CheckScenesPaintLike(
      "svg-text-boxes",
      {{u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10" y="26" fill="#fd6" )html"
        u8R"html(style="outline:2px solid #c35">XX</text><text x="80" y="26" fill="#fd6">X<tspan )html"
        u8R"html(style="outline:2px solid #238">X</tspan>X</text><g style="outline:2px solid #3a6">)html"
        u8R"html(<text x="170" y="26" fill="#fd6">XX</text></g><text x="10" y="76" fill="#238" )html"
        u8R"html(stroke="#c35" stroke-width="8" style="clip-path:inset(0 0 0 50%) )html"
        u8R"html(stroke-box">XX</text><text x="80" y="76" fill="#238">)html"
        u8R"html(<tspan stroke="#c35" stroke-width="8">X</tspan>)html"
        u8R"html(<tspan style="clip-path:inset(0 0 0 50%) stroke-box">X</tspan>X</text>)html"
        u8R"html(<text x="170" y="76" fill="#238" transform="rotate(90)" )html"
        u8R"html(style="transform-box:stroke-box;transform-origin:0 0" stroke="#c35" )html"
        u8R"html(stroke-width="8">X</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 10h20v20h-20z M30 10h20v20h-20z" fill="#fd6"/>)html"
        u8R"html(<path d="M9 9h42v22h-42z" fill="none" stroke="#c35" stroke-width="2"/>)html"
        u8R"html(<path d="M80 10h20v20h-20z M100 10h20v20h-20z M120 10h20v20h-20z" fill="#fd6"/>)html"
        u8R"html(<path d="M99 9h22v22h-22z" fill="none" stroke="#238" stroke-width="2"/>)html"
        u8R"html(<path d="M170 10h20v20h-20z M190 10h20v20h-20z" fill="#fd6"/>)html"
        u8R"html(<path d="M169 9h42v22h-42z" fill="none" stroke="#3a6" stroke-width="2"/>)html"
        u8R"html(<g transform="translate(0 0)"><clipPath id="r"><path d="M30 0h40v180H30z"/>)html"
        u8R"html(</clipPath><path d="M10 60h20v20h-20z M30 60h20v20h-20z" clip-path="url(#r)" )html"
        u8R"html(fill="#238" stroke="#c35" stroke-width="8"/></g>)html"
        u8R"html(<path d="M80 60h20v20h-20z" fill="#238" stroke="#c35" stroke-width="8"/>)html"
        u8R"html(<path d="M108 60h32v20h-32z" fill="#238"/><path d="M142 60h20v20h-20z" fill="#238" )html"
        u8R"html(stroke="#c35" stroke-width="8"/></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF';}text,tspan,g{text-decoration-thickness:4px!importa)html"
        u8R"html(nt}</style><svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<text x="10" y="16" fill="#238" text-decoration="underline">X  X </text>)html"
        u8R"html(<text x="10" y="30" fill="#c35" style="text-decoration:underline wavy">    </text>)html"
        u8R"html(<linearGradient id="g"><stop stop-color="red"/><stop offset="1" stop-color="blue"/>)html"
        u8R"html(</linearGradient><text x="130" y="30" fill="url(#g)" )html"
        u8R"html(text-decoration="line-through">  <tspan fill="none">  </tspan></text>)html"
        u8R"html(<text x="30" y="60" fill="#238" style="writing-mode:vertical-rl" )html"
        u8R"html(text-decoration="line-through">  </text><style>.l::first-letter{fill:#c35;)html"
        u8R"html(font-size:40px}.n::first-line{fill:#3a6}</style>)html"
        u8R"html(<text class="l" x="60" y="92" fill="#238">XX</text>)html"
        u8R"html(<text class="n" x="140" y="76" fill="#238">XX</text>)html"
        u8R"html(<text x="220" y="60" fill="#238" style="writing-mode:vertical-rl;)html"
        u8R"html(text-combine-upright:all">XX</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 0h20v20h-20zM70 0h20v20h-20zM34 17h32v4H34zM94 17h16v4H94z" )html"
        u8R"html(fill="#238"/><path d="M10 32c4.44444 1.875 4.44444 -1.875 8.88889 0c4.44444 1.875 )html"
        u8R"html(4.44444 -1.875 8.88889 0c4.44444 1.875 4.44444 -1.875 8.88889 0c4.44444 1.875 )html"
        u8R"html(4.44444 -1.875 8.88889 0c4.44444 1.875 4.44444 -1.875 8.88889 0c4.44444 1.875 )html"
        u8R"html(4.44444 -1.875 8.88889 0c4.44444 1.875 4.44444 -1.875 8.88889 0c4.44444 1.875 )html"
        u8R"html(4.44444 -1.875 8.88889 0c4.44444 1.875 4.44444 -1.875 8.88889 0" fill="none" )html"
        u8R"html(stroke="#c35" stroke-width="4"/><linearGradient id="g"><stop stop-color="red"/>)html"
        u8R"html(<stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<path d="M130 23.2917h80v4h-80z" fill="url(#g)"/>)html"
        u8R"html(<path d="M26.7083 60h4v40h-4z" fill="#238"/><path d="M60 60h40v40H60z" )html"
        u8R"html(fill="#c35"/><path d="M100 76h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M140 60h20v20h-20z M160 60h20v20h-20z" fill="#3a6"/>)html"
        u8R"html(<path d="M210 60h20v20h-20z" fill="#238"/></svg>)html"}},
      2 * SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: wrapped SVG text is clipped where it overflows",
            "[FragmentPainting][svg:TextOverflowProperty]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-overflow",
      {{u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10" y="26" fill="#238" )html"
        u8R"html(style="inline-size:50px;" >XXXX</text><text x="110" y="26" fill="#238" )html"
        u8R"html(style="inline-size:50px;" text-anchor="middle">XXXX</text>)html"
        u8R"html(<text x="210" y="26" fill="#238" style="inline-size:50px;)html"
        u8R"html(" text-anchor="end">XXXX</text><text x="10" y="76" fill="#238" )html"
        u8R"html(style="inline-size:50px;text-shadow:0 5px #c35" stroke="#c35" stroke-width="6">XXXX )html"
        u8R"html(X</text><text x="100" y="76" fill="#238" style="inline-size:50px;)html"
        u8R"html(" text-decoration="underline">XX XXX</text><text x="220" y="76" fill="#238" )html"
        u8R"html(style="inline-size:50px;direction:rtl" >XXXX</text>)html"
        u8R"html(<text x="20" y="110" fill="#238" style="inline-size:50px;)html"
        u8R"html(writing-mode:vertical-rl" >XXXX</text><text x="60" y="120" fill="#238" )html"
        u8R"html(style="inline-size:50px;" >X<tspan opacity=".5">XXX</tspan></text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 10h50v20H10zM85 10h50v20H85zM160 10h50v20h-50z" fill="#238"/>)html"
        u8R"html(<clipPath id="z"><path d="M10 0h50v180H10z"/></clipPath><g clip-path="url(#z)">)html"
        u8R"html(<path d="M10 65h20v20h-20z M30 65h20v20h-20z M50 65h20v20h-20z M70 65h20v20h-20z" )html"
        u8R"html(fill="#c35" stroke="#c35" stroke-width="6"/><path d="M10 60h20v20h-20z M30 )html"
        u8R"html(60h20v20h-20z M50 60h20v20h-20z M70 60h20v20h-20z" fill="#238" stroke="#c35" )html"
        u8R"html(stroke-width="6"/></g><path d="M10 85h20v20h-20z" fill="#c35" stroke="#c35" )html"
        u8R"html(stroke-width="6"/><path d="M10 80h20v20h-20z" fill="#238" stroke="#c35" )html"
        u8R"html(stroke-width="6"/><path d="M100 77h40v4h-40zM100 60h20v20h-20z M120 )html"
        u8R"html(60h20v20h-20zM100 80h50v20h-50zM100 97h50v4h-50z" fill="#238"/>)html"
        u8R"html(<path d="M170 60h50v20h-50z" fill="#238"/><path d="M10 110h20v50H10z" fill="#238"/>)html"
        u8R"html(<path d="M60 104h20v20H60z" fill="#238"/><path d="M80 104h30v20H80z" fill="#238" )html"
        u8R"html(opacity=".5"/></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text's highlights", "[FragmentPainting][css-pseudo-4:highlight-pseudos]")
  {
    REQUIRE(AddSquareFont());
    auto scene = [](utf8_stringview style, utf8_stringview content)
    {
      return utf8_string(u8"<!DOCTYPE html><style>body{margin:0}text{font:20px 'Ahem CFF';")
             + u8"text-decoration-skip-ink:none}" + utf8_string(style)
             + u8"</style><svg width='280' height='160' style='display:block;background:#eee'>"
             + utf8_string(content) + u8"</svg>";
    };
    auto textOf = [](web::Document &document, utf8_stringview id) -> web::Node &
    {
      return *document.GetElementById(utf8_string(id))->FirstChild();
    };

    SECTION("the selection goes behind the cells it covers, and changes their paint, as in the render tree")
    {
      auto [actual, expected] = PaintFragmentsAndRenderTree(
        scene(u8"::selection{fill:#c35;stroke:#238;background:#fd6}",
              u8"<text x='10' y='26' fill='#3a6' id='a'>XpX<tspan fill='none' dx='10'>XX</tspan></text>"
              u8"<text x='10' y='66' dx='0 20 20 20'>pp<tspan id='c'>pp</tspan></text>"),
        {},
        [&](web::Document &document)
        {
          document.Selection().MoveTo(
            web::CreateContainerOffsetPosition(ShareRefPtr(&textOf(document, u8"a")), 1),
            web::CreateContainerOffsetPosition(ShareRefPtr(&textOf(document, u8"c")), 1),
            web::Affinity::Downstream);
          document.Selection().UpdateAppearance();
        });
      CheckSceneIs("svg-text-selection", 0, actual, expected, SVGTextTolerance);
    }

    SECTION("custom highlights are over each other by priority, with their lines and shadows")
    {
      auto highlighted = PaintFragmentsAndRenderTree(
        scene(u8"::highlight(under){background-color:#fd6;fill:#c35;text-decoration:underline 4px}"
              u8"::highlight(over){background-color:rgb(0 0 255/.5);text-shadow:0 30px #3a6}",
              u8"<text x='10' y='26' fill='#238' id='a'>XppXp</text>"),
        {},
        [&](web::Document &document)
        {
          auto &text = textOf(document, u8"a");
          auto highlight = [&](const char8 *name, uint32 start, uint32 end, int32 priority)
          {
            auto init = web::dom::StaticRangeInit::Create({ShareRef(text), start}, {ShareRef(text), end});
            REQUIRE_FALSE(init.HasException());
            auto made = web::Highlight::Create(
              {Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()))});
            made->SetPriority(priority);
            document.GetHighlightRegistry().Set(name, krys::move(made));
          };
          highlight(u8"over", 2, 5, 1);
          highlight(u8"under", 1, 3, 0);
          document.UpdateHighlightPositions();
        });
      // The one on top paints what they're both over, but both decorate it.
      auto reference = PaintFragmentsAndRenderTree(scene(
        u8"", u8"<path d='M30 10h40v20H30z' fill='#fd6'/><path d='M50 10h60v20H50z' fill='rgb(0 0 255/.5)'/>"
              u8"<path d='M50 56h20v5H50zM70 40h20v20H70zM90 56h20v4H90z' fill='#3a6'/>"
              u8"<path d='M30 27h40v4H30z' fill='#c35'/>"
              u8"<path d='M10 10h20v20H10zM50 26h20v4H50zM70 10h20v20H70zM90 26h20v4H90z' fill='#238'/>"
              u8"<path d='M30 26h20v4H30z' fill='#c35'/>"));
      CheckSceneIs("svg-text-highlights", 0, highlighted.first, reference.second, SVGTextTolerance);
    }
  }

  TEST_CASE("FragmentPainting: context-fill and context-stroke in what a use element draws",
            "[FragmentPainting][svg:SpecifyingPaint]")
  {
    CheckScenesPaintLike(
      "svg-use-context-paint",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><defs>)html"
        u8R"html(<linearGradient id="g"><stop stop-color="red"/><stop offset="1" stop-color="blue"/>)html"
        u8R"html(</linearGradient><rect id="a" width="40" height="40" fill="context-stroke" )html"
        u8R"html(stroke="context-fill" stroke-width="4"/><use id="b" href="#a" fill="context-stroke" )html"
        u8R"html(stroke="#3a6"/><g id="c" color="green"><rect width="30" height="30" )html"
        u8R"html(fill="context-fill"/></g><g id="d"><rect width="40" height="20" )html"
        u8R"html(fill="context-fill"/><g transform="translate(60) scale(2)">)html"
        u8R"html(<rect width="20" height="10" fill="context-fill"/></g></g></defs>)html"
        u8R"html(<use href="#a" x="10" y="10" fill="#238" stroke="#c35"/>)html"
        u8R"html(<use href="#b" x="70" y="10" fill="#238" stroke="#c35"/>)html"
        u8R"html(<use href="#c" x="130" y="10" color="#c35" fill="currentcolor"/>)html"
        u8R"html(<rect x="190" y="10" width="40" height="40" fill="context-fill" )html"
        u8R"html(stroke="context-stroke"/><use href="#d" x="10" y="80" fill="url(#g)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<linearGradient id="g" gradientUnits="userSpaceOnUse" x1="10" x2="110">)html"
        u8R"html(<stop stop-color="red"/><stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<rect x="10" y="10" width="40" height="40" fill="#c35" stroke="#238" )html"
        u8R"html(stroke-width="4"/><rect x="70" y="10" width="40" height="40" fill="#3a6" )html"
        u8R"html(stroke="#c35" stroke-width="4"/><rect x="130" y="10" width="30" height="30" )html"
        u8R"html(fill="green"/><path d="M10 80h40v20H10zM70 80h40v20H70z" fill="url(#g)"/></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG markers take the paint and stroke width of what they're on",
            "[FragmentPainting][svg:MarkerElement]")
  {
    CheckScenesPaintLike(
      "svg-marker-context",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><defs>)html"
        u8R"html(<linearGradient id="g" gradientUnits="userSpaceOnUse" x1="0" x2="200">)html"
        u8R"html(<stop stop-color="red"/><stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<marker id="m" markerUnits="userSpaceOnUse" markerWidth="20" markerHeight="20" )html"
        u8R"html(refX="10" refY="10" orient="auto"><rect width="20" height="10" )html"
        u8R"html(fill="context-fill"/><rect y="10" width="20" height="10" fill="context-stroke"/>)html"
        u8R"html(</marker></defs><path d="M20 40H120V100" fill="url(#g)" fill-opacity=".5" )html"
        u8R"html(stroke="#3a6" stroke-width="2" marker-end="url(#m)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<linearGradient id="g" gradientUnits="userSpaceOnUse" x1="0" x2="200">)html"
        u8R"html(<stop stop-color="red"/><stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<path d="M20 40H120V100" fill="url(#g)" fill-opacity=".5" stroke="#3a6" )html"
        u8R"html(stroke-width="2"/><path d="M120 90h10v20h-10z" fill="url(#g)"/>)html"
        u8R"html(<path d="M110 90h10v20h-10z" fill="#3a6"/></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<marker id="m" refY="5" orient="0" markerWidth="10" markerHeight="10">)html"
        u8R"html(<rect width="10" height="10" fill="#238"/></marker>)html"
        u8R"html(<path d="M1 5h1" vector-effect="non-scaling-stroke" stroke="none" stroke-width="5" )html"
        u8R"html(marker-start="url(#m)" transform="scale(10)"/><path d="M10 60h10" stroke="none" )html"
        u8R"html(stroke-width="5" marker-start="url(#m)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 25h50v50H10zM10 35h50v50H10z" fill="#238"/></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: an inner svg element is transformed with its viewport",
            "[FragmentPainting][svg:TransformProperty]")
  {
    CheckScenesPaintLike(
      "svg-inner-transform",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="10" width="40" height="30" viewBox="0 0 20 15" )html"
        u8R"html(transform="translate(50 20) scale(2)"><rect width="30" height="15" fill="#238"/>)html"
        u8R"html(</svg><svg x="200" y="100" width="40" height="20" style="transform:rotate(90deg);)html"
        u8R"html(transform-box:fill-box;transform-origin:center">)html"
        u8R"html(<rect width="40" height="20" fill="#c35"/></svg>)html"
        u8R"html(<svg transform="scale(.5)" overflow="visible"><path d="M20 240h40" stroke="#3a6" )html"
        u8R"html(stroke-width="10" vector-effect="non-scaling-stroke"/></svg></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M90 40h80v60H90z" fill="#238"/><path d="M210 90h20v40h-20z" fill="#c35"/>)html"
        u8R"html(<path d="M10 115h20v10H10z" fill="#3a6"/></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG text's line decorations over moved, raised and right-to-left text",
            "[FragmentPainting][svg:text]")
  {
    CheckSVGScenesPaintLike(
      "svg-text-line-parts",
      {{u8R"html(<text x=10 y=26 fill=#238 text-decoration='underline dashed' )html"
        u8R"html(style='text-underline-position:under'><tspan fill=none>XX<tspan dy=2>XXX</tspan>)html"
        u8R"html(<tspan dx=20>XX</tspan></tspan></text>)html",
        u8R"html(<path d='M10 31h8v4h-8zM26 31h8v4h-8zM42 31h8v4h-8zM58 33h8v4h-8zM74 33h8v4h-8zM90 )html"
        u8R"html(33h8v4h-8zM106 33h4v4h-4zM130 33h8v4h-8zM146 33h8v4h-8zM162 33h8v4h-8z' fill=#238 )html"
        u8R"html(/>)html"},
       {u8R"html(<text x=110 y=26 fill=#c35 text-decoration='underline dashed' style='direction:rtl;)html"
        u8R"html(unicode-bidi:bidi-override;text-underline-position:under'>XX<tspan )html"
        u8R"html(fill=#238>X</tspan>X</text>)html",
        u8R"html(<path d='M30 31h8v4h-8zM46 31h8v4h-8zM62 31h8v4h-8zM78 31h8v4h-8zM94 31h8v4h-8zM30 )html"
        u8R"html(10h20v20H30zM70 10h40v20H70z' fill=#c35 /><path d='M50 10h20v20H50z' fill=#238 />)html"},
       {u8R"html(<g transform='scale(4) translate(0 -10)'><text y=26 fill=#238 )html"
        u8R"html(text-decoration='underline dashed' style='text-decoration-thickness:.5px'>)html"
        u8R"html(<tspan fill=none>XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX)html"
        u8R"html(XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX</tspan></text></g>)html",
        u8R"html(<path d='M0 68h280v2H0z' fill=#238 />)html"},
       {u8R"html(<text x=10 y=26 fill=red text-decoration=underline>)html"
        u8R"html(<tspan fill=blue text-decoration=underline>XX</tspan>XX</text>)html",
        u8R"html(<path d='M10 10h40v21H10z' fill=blue /><path d='M50 10h40v21H50z' fill=red />)html"},
       {u8R"html(<text x=10 y=26 fill=#c35 text-decoration=line-through )html"
        u8R"html(style='text-decoration-skip-ink:auto'>X<tspan fill=#238>XX</tspan></text>)html",
        u8R"html(<path d='M10 10h20v20H10z' fill=#c35 /><path d='M30 10h40v20H30z' fill=#238 />)html"
        u8R"html(<path d='M30 19.31h40v4H30z' fill=#c35 />)html"},
       {u8R"html(<text x=60 y=10 fill=#c35 text-decoration=overline style='writing-mode:vertical-rl;)html"
        u8R"html(text-decoration-skip-ink:auto'>X<tspan fill=#238>XpX</tspan></text>)html",
        u8R"html(<path d='M69.75 10h4v80h-4zM50 10h20v20H50z' fill=#c35 />)html"
        u8R"html(<path d='M50 30h20v20H50zM50 50h4v20h-4zM50 70h20v20H50z' fill=#238 />)html"},
       {u8R"html(<text x=10 y=26 fill=#c35 text-decoration=underline )html"
        u8R"html(style='text-underline-position:under'>X<tspan fill=#238 )html"
        u8R"html(baseline-shift=-10>X</tspan>X</text>)html",
        u8R"html(<path d='M10 10h20v20H10zM50 10h20v20H50zM10 41h60v4H10z' fill=#c35 />)html"
        u8R"html(<path d='M30 20h20v20H30z' fill=#238 />)html"}});
  }

  TEST_CASE("FragmentPainting: SVG text next to other text that's painted another way",
            "[FragmentPainting][svg:text]")
  {
    CheckSVGScenesPaintLike(
      "svg-text-paints",
      {{u8R"html(<text x=10 y=26 fill=#238 stroke=red vector-effect=non-scaling-stroke )html"
        u8R"html(transform='scale(0 1)'>XX</text>)html",
        u8R"html()html"},
       {u8R"html(<text x=10 y=26 fill=#238 fill-opacity=.5>XX<tspan fill-opacity=1>XX</tspan></text>)html",
        u8R"html(<path d='M10 10h40v20H10z' fill=#238 fill-opacity=.5 />)html"
        u8R"html(<path d='M50 10h40v20H50z' fill=#238 />)html"},
       {u8R"html(<text x=10 y=26 fill=currentcolor color=#238>XX<tspan color=#c35>XX</tspan></text>)html",
        u8R"html(<path d='M10 10h40v20H10z' fill=#238 /><path d='M50 10h40v20H50z' fill=#c35 />)html"},
       {u8R"html(<text x=10 y=26 fill=none stroke=#238 stroke-width=6 stroke-opacity=.5>XX<tspan )html"
        u8R"html(stroke-opacity=1>XX</tspan></text>)html",
        u8R"html(<path d='M10 10h20v20H10zM30 10h20v20H30z' fill=none stroke=#238 stroke-width=6 )html"
        u8R"html(stroke-opacity=.5 /><path d='M50 10h20v20H50zM70 10h20v20H70z' fill=none )html"
        u8R"html(stroke=#238 stroke-width=6 />)html"},
       {u8R"html(<text x=10 y=26 fill=none stroke=#238 stroke-width=4 stroke-opacity=.3 )html"
        u8R"html(style='text-shadow:0 50px #c35'>XX</text>)html",
        u8R"html(<path d='M10 60h20v20H10zM30 60h20v20H30z' fill=none stroke=#c35 stroke-width=4 />)html"
        u8R"html(<path d='M10 10h20v20H10zM30 10h20v20H30z' fill=none stroke=#238 stroke-width=4 )html"
        u8R"html(stroke-opacity=.3 />)html"},
       {u8R"html(<text x=10 y=26 fill=#238>X<tspan style='isolation:isolate'>X<tspan )html"
        u8R"html(style='outline:4px solid rgb(204 51 85/.5)'>X</tspan></tspan>X</text>)html",
        u8R"html(<path d='M10 10h60v20H10z' fill=#238 /><path d='M48 8h24v24H48z' fill=none )html"
        u8R"html(stroke='rgb(204 51 85/.5)' stroke-width=4 /><path d='M70 10h20v20H70z' fill=#238 />)html"},
       {u8R"html(<g opacity=.5><text x=30 y=46 fill=#238>X<tspan style='outline:6px solid #c35;)html"
        u8R"html(outline-offset:4px'>X</tspan></text></g>)html",
        u8R"html(<g opacity=.5><path d='M30 30h40v20H30z' fill=#238 />)html"
        u8R"html(<path d='M43 23h34v34H43z' fill=none stroke=#c35 stroke-width=6 /></g>)html"},
       {u8R"html(<g style='outline:4px solid #c35'><text x=30 y=46 fill=#238 )html"
        u8R"html(style='inline-size:50px'>XXXX</text></g>)html",
        u8R"html(<path d='M30 30h50v20H30z' fill=#238 /><path d='M28 28h54v24H28z' fill=none )html"
        u8R"html(stroke=#c35 stroke-width=4 />)html"}});
  }

  TEST_CASE("FragmentPainting: SVG shapes' rarer strokes, patterns, images and outlines",
            "[FragmentPainting][SVG]")
  {
    CheckSVGScenesPaintLike(
      "svg-rarer-shapes",
      {{u8R"html(<linearGradient id=g gradientUnits=userSpaceOnUse x2=120><stop stop-color=red />)html"
        u8R"html(<stop offset=1 stop-color=blue /></linearGradient>)html"
        u8R"html(<path d='M100 40h0' stroke=url(#g) stroke-width=40 stroke-linecap=square />)html",
        u8R"html(<linearGradient id=g gradientUnits=userSpaceOnUse x2=120><stop stop-color=red />)html"
        u8R"html(<stop offset=1 stop-color=blue /></linearGradient>)html"
        u8R"html(<path d='M80 20h40v40H80z' fill=url(#g) />)html"},
       {u8R"html(<pattern id=t width=10 height=10 patternUnits=userSpaceOnUse>)html"
        u8R"html(<rect width=5 height=10 fill=#c35 /></pattern>)html"
        u8R"html(<path d='M100 40h0' stroke=url(#t) stroke-width=40 stroke-linecap=square />)html",
        u8R"html(<pattern id=t width=10 height=10 patternUnits=userSpaceOnUse>)html"
        u8R"html(<rect width=5 height=10 fill=#c35 /></pattern>)html"
        u8R"html(<path d='M80 20h40v40H80z' fill=url(#t) />)html"},
       {u8R"html(<rect x=10 y=10 width=40 height=40 fill=none stroke=red stroke-width=0 />)html"
        u8R"html(<circle cx=90 cy=30 r=20 fill=none stroke=red stroke-width=0 />)html"
        u8R"html(<path d='M130 10h40v40M200 30h0' fill=none stroke=red stroke-width=0 )html"
        u8R"html(stroke-linecap=round />)html",
        u8R"html()html"},
       {u8R"html(<path d='M40 40L100 100' stroke=#238 stroke-width=30 stroke-linecap=square )html"
        u8R"html(stroke-linejoin=round opacity=.5 />)html",
        u8R"html(<path d='M40 40L100 100' stroke=#238 stroke-width=30 stroke-linecap=square )html"
        u8R"html(stroke-opacity=.5 />)html"},
       {u8R"html(<path d='M10 10h30v20' fill=none stroke=#238 stroke-width=16 )html"
        u8R"html(vector-effect=non-scaling-stroke transform=scale(3) opacity=.5 />)html"
        u8R"html(<path d='M400 100h200v200' fill=none stroke=#c35 stroke-width=16 )html"
        u8R"html(vector-effect=non-scaling-stroke transform=scale(.3) opacity=.5 />)html",
        u8R"html(<path d='M30 30h90v60' fill=none stroke=#238 stroke-width=16 stroke-opacity=.5 />)html"
        u8R"html(<path d='M120 30h60v60' fill=none stroke=#c35 stroke-width=16 stroke-opacity=.5 />)html"},
       {u8R"html(<rect x=20 y=20 width=40 height=40 fill=#238 visibility=hidden style='outline:4px )html"
        u8R"html(solid red' /><g visibility=hidden style='outline:4px solid red'>)html"
        u8R"html(<rect x=100 y=20 width=40 height=40 fill=#238 visibility=visible /></g>)html",
        u8R"html(<path d='M100 20h40v40h-40z' fill=#238 />)html"},
       {u8R"html(<defs><pattern id=t width=20 height=20 patternUnits=userSpaceOnUse>)html"
        u8R"html(<rect width=10 height=20 fill=context-fill /><rect x=10 width=5 height=20 )html"
        u8R"html(fill=#c35 /></pattern><rect id=r width=80 height=60 fill=url(#t) /></defs>)html"
        u8R"html(<use href=#r x=20 y=20 fill=#238 />)html",
        u8R"html(<path d='M30 20h5v60h-5zM50 20h5v60h-5zM70 20h5v60h-5zM90 20h5v60h-5z' fill=#c35 />)html"},
       {u8R"html(<image href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' )html"
        u8R"html(width='40' height='20'%3E%3Crect width='40' height='20' )html"
        u8R"html(fill='%23238'/%3E%3C/svg%3E" x=10.5 y=10 width=30.5 height=60 )html"
        u8R"html(preserveAspectRatio="xMidYMid slice" /><image href="data:image/svg+xml,%3Csvg )html"
        u8R"html(xmlns='http://www.w3.org/2000/svg' width='40' height='20'%3E%3Crect width='40' )html"
        u8R"html(height='20' fill='%23238'/%3E%3C/svg%3E" x=80 y=10.3 width=60 height=20.4 )html"
        u8R"html(preserveAspectRatio="xMidYMid slice" />)html",
        u8R"html(<rect x=10.5 y=10 width=30.5 height=60 fill=#238 />)html"
        u8R"html(<rect x=80 y=10.3 width=60 height=20.4 fill=#238 />)html"}});
  }

  TEST_CASE("FragmentPainting: SVG clip paths, masks and filters of more than one part",
            "[FragmentPainting][SVG]")
  {
    CheckSVGScenesPaintLike(
      "svg-effect-parts",
      {{u8R"html(<clipPath id=c clipPathUnits=objectBoundingBox><rect width=.5 height=1 />)html"
        u8R"html(</clipPath><path d='M10 30h100' stroke=#238 stroke-width=20 clip-path=url(#c) />)html"
        u8R"html(<path d='M150 10v60' stroke=#c35 stroke-width=20 clip-path=url(#c) />)html",
        u8R"html(<path d='M10 20h100v20H10z' fill=#238 /><path d='M140 10h20v60h-20z' fill=#c35 />)html"},
       {u8R"html(<clipPath id=c><path d='M10 10h100v100H10zM40 40h40v40H40z' clip-rule=evenodd />)html"
        u8R"html(<path d='M130 10h30v30h-30z' /></clipPath><path d='M0 0h280v160H0z' fill=#238 )html"
        u8R"html(clip-path=url(#c) />)html",
        u8R"html(<path d='M10 10h100v100H10zM40 40v40h40V40zM130 10h30v30h-30z' fill=#238 />)html"},
       {u8R"html(<defs><rect id=r width=60 height=60 /></defs><clipPath id=c>)html"
        u8R"html(<use href=#r x=10 y=10 style='clip-path:inset(0 30px 0 0)' />)html"
        u8R"html(<path d='M100 10h30v30h-30z' /></clipPath><path d='M0 0h280v160H0z' fill=#238 )html"
        u8R"html(clip-path=url(#c) />)html",
        u8R"html(<path d='M10 10h30v60H10zM100 10h30v30h-30z' fill=#238 />)html"},
       {u8R"html(<mask id=m maskUnits=userSpaceOnUse x=0 width=40 height=100>)html"
        u8R"html(<path d='M0 0h200v100H0z' fill=#fff /></mask><mask id=n maskUnits=userSpaceOnUse )html"
        u8R"html(x=80 width=40 height=100><path d='M0 0h200v100H0z' fill=#fff /></mask>)html"
        u8R"html(<path d='M0 0h200v80H0z' fill=#238 style='mask:url(#m),url(#n)' />)html",
        u8R"html(<path d='M0 0h40v80H0zM80 0h40v80H80z' fill=#238 />)html"},
       {u8R"html(<defs><rect id=r x=10.4 y=10.4 width=40.3 height=30.3 fill=#238 /></defs>)html"
        u8R"html(<filter id=f filterUnits=userSpaceOnUse x=-20 y=-10 width=280 height=160>)html"
        u8R"html(<feImage href=#r /></filter><path d='M0 0h100v100H0z' filter=url(#f) />)html",
        u8R"html(<rect x=-9.6 y=.4 width=40.3 height=30.3 fill=#238 />)html"},
       {u8R"html(<filter id=u filterUnits=userSpaceOnUse x=0 y=0 width=280 height=160>)html"
        u8R"html(<feOffset dy=30 /></filter><filter id=b><feFlood flood-color=red /></filter>)html"
        u8R"html(<path d='M10 20h100' stroke=#238 stroke-width=10 style='filter:url(#u) url(#b)' />)html",
        u8R"html(<path d='M10 45h100v10H10z' fill=#238 />)html"}});
  }

  TEST_CASE("FragmentPainting: selected SVG text keeps what the selection doesn't change",
            "[FragmentPainting][css-pseudo-4:highlight-pseudos]")
  {
    REQUIRE(AddSquareFont());

    struct Scene
    {
      utf8_stringview Style;
      utf8_stringview Content;
      uint32 SelectionEnd;
      utf8_stringview Reference;
    };

    size_t index = 0;
    for (const auto &[style, content, selectionEnd, reference] : std::initializer_list<Scene> {
           {u8R"html(::selection{fill:#c35})html",
            u8R"html(<text x=5 y=16 id=a fill=#238 stroke=#3a6 stroke-width=6 )html"
            u8R"html(vector-effect=non-scaling-stroke transform=scale(2)>XXX</text>)html",
            2,
            u8R"html(<path d='M10 0h80v40H10z' fill=#c35 /><path d='M90 0h40v40H90z' fill=#238 />)html"
            u8R"html(<path d='M10 0h40v40H10zM50 0h40v40H50zM90 0h40v40H90z' fill=none stroke=#3a6 )html"
            u8R"html(stroke-width=6 />)html"},
           {u8R"html(::selection{stroke:#c35})html",
            u8R"html(<linearGradient id=g gradientUnits=userSpaceOnUse x2=120><stop stop-color=red />)html"
            u8R"html(<stop offset=1 stop-color=blue /></linearGradient>)html"
            u8R"html(<text x=10 y=26 id=a fill=url(#g) stroke=#3a6 stroke-width=4>XXX</text>)html",
            2,
            u8R"html(<linearGradient id=g gradientUnits=userSpaceOnUse x2=120><stop stop-color=red />)html"
            u8R"html(<stop offset=1 stop-color=blue /></linearGradient>)html"
            u8R"html(<path d='M10 10h60v20H10z' fill=url(#g) /><path d='M10 10h20v20H10zM30 )html"
            u8R"html(10h20v20H30z' fill=none stroke=#c35 stroke-width=4 />)html"
            u8R"html(<path d='M50 10h20v20H50z' fill=none stroke=#3a6 stroke-width=4 />)html"},
           {u8R"html(::selection{fill:#c35})html",
            u8R"html(<linearGradient id=g gradientUnits=userSpaceOnUse x2=120><stop stop-color=red />)html"
            u8R"html(<stop offset=1 stop-color=blue /></linearGradient>)html"
            u8R"html(<text x=10 y=26 id=a fill=#3a6 stroke=url(#g) stroke-width=6>XXX</text>)html",
            2,
            u8R"html(<linearGradient id=g gradientUnits=userSpaceOnUse x2=120><stop stop-color=red />)html"
            u8R"html(<stop offset=1 stop-color=blue /></linearGradient>)html"
            u8R"html(<path d='M10 10h40v20H10z' fill=#c35 /><path d='M50 10h20v20H50z' fill=#3a6 />)html"
            u8R"html(<path d='M10 10h20v20H10zM30 10h20v20H30zM50 10h20v20H50z' fill=none )html"
            u8R"html(stroke=url(#g) stroke-width=6 />)html"},
           {u8R"html(::selection{background:rgb(204 51 85/.5)})html",
            u8R"html(<text x=10 y=26 id=a fill=none dx='0 -10 -10'>XXX</text>)html", 3,
            u8R"html(<path d='M10 10h40v20H10z' fill='rgb(204 51 85/.5)' />)html"},
           {u8R"html(::selection{background:#fd6})html",
            u8R"html(<text x=10 y=26 id=a fill=none style='inline-size:50px'>XXXX</text>)html", 4,
            u8R"html(<path d='M10 10h50v20H10z' fill=#fd6 />)html"},
           {u8R"html(::selection{background:#fd6})html",
            u8R"html(<g opacity=.5><text x=10 y=26 id=a fill=#238>ppp</text></g>)html", 2,
            u8R"html(<g opacity=.5><path d='M10 10h40v20H10z' fill=#fd6 />)html"
            u8R"html(<path d='M10 26h60v4H10z' fill=#238 /></g>)html"},
           {u8R"html(::selection{text-decoration:overline 4px;fill:#c35})html",
            u8R"html(<text x=10 y=26 id=a fill=#238>ppp</text>)html", 2,
            u8R"html(<path d='M10 26h40v4H10z' fill=#c35 /><path d='M50 26h20v4H50z' fill=#238 />)html"}})
    {
      auto [actual, unused] = PaintFragmentsAndRenderTree(
        utf8_string(u8"<!DOCTYPE html>") + SVGScene(content, style), {},
        [&](web::Document &document)
        {
          web::Node &text = *document.GetElementById(u8"a")->FirstChild();
          document.Selection().MoveTo(web::CreateContainerOffsetPosition(ShareRefPtr(&text), 0),
                                      web::CreateContainerOffsetPosition(ShareRefPtr(&text), selectionEnd),
                                      web::Affinity::Downstream);
          document.Selection().UpdateAppearance();
        });
      // The selection's background is a little see-through.
      CheckSceneIs("svg-text-selections", index++, actual, PaintSceneWithBoth(SVGScene(reference)).second,
                   8u);
    }
  }

  TEST_CASE("FragmentPainting: a wavy line goes on where SVG text is moved a little",
            "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    auto scene = [](utf8_stringview left, utf8_stringview right)
    {
      auto content = utf8_string(u8"<clipPath id=l><path d='M0 0h48v160H0z' /></clipPath><clipPath id=r>"
                                 u8"<path d='M52 0h228v160H52z' /></clipPath><g fill=none><g fill=#238 "
                                 u8"text-decoration='underline wavy' "
                                 u8"style='text-decoration-thickness:4px;text-underline-position:under'>"
                                 u8"<g clip-path=url(#l)>");
      content += left;
      content += u8"</g><g clip-path=url(#r)>";
      content += right;
      content += u8"</g></g></g>";
      return SVGScene(content);
    };
    // Its ends are cut off where the text is, but not straight down, so the last few pixels aren't compared.
    auto moved = utf8_stringview(u8"<text x=10 y=26 fill=none>XX<tspan dy=3>XXX</tspan></text>");
    CheckSceneIs("svg-text-wave", 0, PaintSceneWithBoth(scene(moved, moved)).first,
                 PaintSceneWithBoth(
                   scene(u8"<text x=10 y=26 fill=none>XX</text>", u8"<text x=10 y=29 fill=none>XXXXX</text>"))
                   .first,
                 SVGTextTolerance);
  }

  // FIXME: The renderer always antialiases: nothing reads GraphicsContext::ShouldAntialias().
  TEST_CASE("FragmentPainting: SVG shapes with crisp edges aren't antialiased",
            "[FragmentPainting][SVG][svg:ShapeRendering][!shouldfail]")
  {
    CheckSVGScenesPaintLike("svg-crisp-edges",
                            {{u8"<path d='M10.5 10.5h40v40h-40z' fill=#238 shape-rendering=crispEdges />",
                              u8"<path d='M11 11h40v40h-40z' fill=#238 />"}});
  }

  // FIXME: The edges of an SVG image that are between pixels are antialiased by each clip around it too.
  TEST_CASE("FragmentPainting: an SVG image's edges between pixels are antialiased once",
            "[FragmentPainting][SVG][!shouldfail]")
  {
    CheckSVGScenesPaintLike(
      "svg-image-edges",
      {{u8R"html(<image href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' )html"
        u8R"html(width='40' height='20'%3E%3Crect width='40' height='20' )html"
        u8R"html(fill='%23238'/%3E%3C/svg%3E" x=10.5 y=10.5 width=60 height=30 />)html",
        u8"<path d='M10.5 10.5h60v30h-60z' fill=#238 />"}});
  }

  TEST_CASE("FragmentPainting: lines around an <svg> don't decorate its text",
            "[FragmentPainting][css-text-decor-4:line-decoration]")
  {
    CheckScenesPaintAlike(
      "decorated-svg-text",
      {{u8R"html(<span style='text-decoration:underline'><svg width=200 height=50><text x=5 y=30>Not underlined</text></svg></span>)html",
        u8R"html(<svg width=200 height=50><text x=5 y=30>Not underlined</text></svg>)html"},
       {u8R"html(<svg width=200 height=50 style='text-decoration:underline'><text x=5 y=30>Underlined</text></svg>)html",
        u8R"html(<svg width=200 height=50><text x=5 y=30 style='text-decoration:underline'>Underlined</text></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG text in a zoomed page", "[FragmentPainting][css-viewport-1:zoom-property]")
  {
    CheckScenesPaintAlike(
      "zoomed-svg-text",
      {{u8R"html(<div style='zoom:2'><svg width=100 height=40><text x=5 y=20>zoomed</text></svg></div>)html",
        u8R"html(<svg width=200 height=80><text x=10 y=40 font-size=32>zoomed</text></svg>)html"},
       {u8R"html(<div style='zoom:2'><svg width=100 height=40><text x=5 y=20 font-size=20>zoomed</text></svg></div>)html",
        u8R"html(<svg width=200 height=80><text x=10 y=40 font-size=40>zoomed</text></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG images with a size of 0 keep the ratio of their view box",
            "[FragmentPainting][css-images-3:natural-dimensions]")
  {
    CheckScenesPaintAlike(
      "svg-image-ratio",
      {{u8R"html(<img style='display:block;width:100px;background:green' src="data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' width='0' height='50px' viewBox='0 0 1 1'></svg>">)html",
        u8R"html(<div style='width:100px;height:100px;background:green'></div>)html"},
       {u8R"html(<img style='display:block;height:50px;background:green' src="data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' width='0' height='0' viewBox='0 0 2 1'></svg>">)html",
        u8R"html(<div style='width:100px;height:50px;background:green'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: groups in SVG keep the edges of what they hold",
            "[FragmentPainting][svg2:Groups]")
  {
    CheckScenesPaintAlike(
      "svg-group-edges",
      {{u8R"html(<svg width=100 height=60><rect x=10.5 y=10.3 width=40.2 height=30.4 opacity=.5 /></svg>)html",
        u8R"html(<svg width=100 height=60><rect x=10.5 y=10.3 width=40.2 height=30.4 fill-opacity=.5 /></svg>)html"}});
  }

  TEST_CASE(
    "FragmentPainting: image buttons without images and strokes scaled by an `<svg>` match the render tree's",
    "[FragmentPainting][svg-2:VectorEffectProperty]")
  {
    CheckScenesMatchRenderTree(
      "image-buttons-and-svg-strokes",
      {u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px Arial}</style><input type=image><input type=image alt='abc'><input type=image style='width:50px;height:30px' alt=''>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0}</style><svg viewBox='0 0 50 40' width=200 height=160 style='vector-effect:non-scaling-stroke'><rect x=5 y=5 width=30 height=20 fill=pink stroke=teal stroke-width=4 /><g style='mix-blend-mode:multiply'><circle cx=30 cy=20 r=12 fill=orange stroke=navy stroke-width=3 /></g></svg>)html"});
  }
}
