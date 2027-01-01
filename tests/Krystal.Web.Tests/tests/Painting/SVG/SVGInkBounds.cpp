#include "Krystal.Web/Painting/SVG/SVGInkBounds.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/SVGFixture.hpp"
#include "Krystal.Web.Tests/Loader/SVGImageFiles.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include <format>
#include <string>

namespace krys::web::painting::tests
{
  namespace
  {
    using layout::tests::SVGFixture;

    /// @brief The ink bounds of the element with @p id in @p svg.
    KRYS_NODISCARD RectF InkBoundsOf(const SVGFixture &svg, utf8_stringview id,
                                     SVGInnerOutlines outlines = SVGInnerOutlines::Include) noexcept
    {
      auto scrollStates = FragmentScrollStates {};
      auto scope = FragmentPaintScope {.Tree = &svg.Tree(),
                                       .ScrollStates = &scrollStates,
                                       .Effects = svg.Root().RareData().BoxEffects.get()};
      return SVGInkBounds(svg[id], scope, 1, outlines);
    }

    KRYS_NODISCARD std::string InkRectText(const RectF &rect) noexcept
    {
      return std::format("{:g} {:g} {:g} {:g}", rect.X(), rect.Y(), rect.Width(), rect.Height());
    }
  }

  TEST_CASE("SVGInkBounds: what clips, strokes, markers, outlines and filters leave",
            "[Painting][SVGInkBounds]")
  {
    auto svg =
      SVGFixture(u8R"html(<svg><rect id=rect x=10 y=10 width=20 height=10 stroke=red stroke-width=4 /><r)html"
                 u8R"html(ect id=unstroked x=10 y=10 width=20 height=10 stroke-width=4 /><path id=miter )html"
                 u8R"html(d="M10 10h20v10" stroke=red stroke-width=4 /><path id=round d="M10 10h20v10" s)html"
                 u8R"html(troke=red stroke-width=4 stroke-linejoin=round /><path id=nothing /><marker id)html"
                 u8R"html(=m markerWidth=10 markerHeight=10 refX=5 refY=5><rect width=20 height=10 /></m)html"
                 u8R"html(arker><marker id=n markerWidth=10 markerHeight=10 refX=5 refY=5 overflow=visib)html"
                 u8R"html(le><rect width=20 height=10 /></marker><marker id=o markerWidth=10 markerHeigh)html"
                 u8R"html(t=10 refX=5 refY=5 style="outline:3px solid"><rect width=20 height=10 /></mark)html"
                 u8R"html(er><path id=marked d="M10 10h20" marker-start=url(#m) marker-end=url(#m) /><pa)html"
                 u8R"html(th id=overflowing d="M10 10h20" marker-start=url(#m) marker-end=url(#n) /><pat)html"
                 u8R"html(h id=outlinedMarker d="M10 10h20" marker-start=url(#o) marker-end=url(#o) /><g)html"
                 u8R"html( id=shapes><g transform="scale(2)"><rect width=10 height=5 style="outline:3px )html"
                 u8R"html(solid" /></g></g><g id=groups><g id=outlined transform="scale(2)" style="outli)html"
                 u8R"html(ne:3px solid"><rect width=10 height=5 /></g></g></svg>)html");
    auto bounds = [&](utf8_stringview id, SVGInnerOutlines outlines = SVGInnerOutlines::Include)
    {
      return InkBoundsOf(svg, id, outlines);
    };

    SECTION("strokes")
    {
      CHECK(bounds(u8"rect") == RectF(8, 8, 24, 14));
      CHECK(bounds(u8"unstroked") == RectF(10, 10, 20, 10));
      // As far as miters could reach.
      CHECK(bounds(u8"miter") == RectF(2, 2, 36, 26));
      CHECK(bounds(u8"round") == RectF(8, 8, 24, 14));
      CHECK(bounds(u8"nothing") == RectF());
    }

    SECTION("markers")
    {
      CHECK(bounds(u8"marked") == RectF(5, 5, 30, 10));
      CHECK(bounds(u8"overflowing") == RectF(5, 5, 40, 10));
      // One's outline is past its viewport.
      CHECK(bounds(u8"outlinedMarker") == RectF(2, 2, 46, 16));
      CHECK(bounds(u8"outlinedMarker", SVGInnerOutlines::Exclude) == RectF(5, 5, 30, 10));
    }

    SECTION("outlines")
    {
      // A shape's is in its own user space, and a group's in its parent's.
      CHECK(bounds(u8"shapes") == RectF(-6, -6, 32, 22));
      CHECK(bounds(u8"shapes", SVGInnerOutlines::Exclude) == RectF(0, 0, 20, 10));
      CHECK(bounds(u8"groups") == RectF(-3, -3, 26, 16));
      CHECK(bounds(u8"groups", SVGInnerOutlines::Exclude) == RectF(0, 0, 20, 10));
      // Its own isn't.
      CHECK(bounds(u8"outlined") == RectF(0, 0, 10, 5));
    }

    SECTION("clips and masks")
    {
      auto clipped = SVGFixture(
        u8R"html(<svg><clipPath id=c><rect x=5 y=5 width=10 height=10 /></clipPath><clipPath id)html"
        u8R"html(=two><rect x=5 y=5 width=10 height=10 /><rect x=20 y=15 width=10 height=10 /><)html"
        u8R"html(/clipPath><clipPath id=e /><mask id=m maskUnits=userSpaceOnUse x=5 y=5 width=1)html"
        u8R"html(0 height=10 /><rect id=path width=40 height=40 clip-path=url(#c) /><rect id=se)html"
        u8R"html(veral width=40 height=40 clip-path=url(#two) /><rect id=empty width=40 height=)html"
        u8R"html(40 clip-path=url(#e) /><rect id=shape width=40 height=40 style="clip-path:circ)html"
        u8R"html(le(10px)" /><rect id=masked width=40 height=40 mask=url(#m) /><g id=group><rec)html"
        u8R"html(t width=40 height=40 clip-path=url(#c) transform="scale(2)" /></g><rect id=lay)html"
        u8R"html(ers width=40 height=40 style="mask:url(#m),linear-gradient(red,red)" /><rect i)html"
        u8R"html(d=intersected width=40 height=40 style="mask:url(#m) intersect,linear-gradient)html"
        u8R"html((red,red)" /></svg>)html");
      auto boundsOf = [&](utf8_stringview id)
      {
        return InkBoundsOf(clipped, id);
      };
      CHECK(boundsOf(u8"path") == RectF(5, 5, 10, 10));
      CHECK(boundsOf(u8"empty") == RectF());
      CHECK(boundsOf(u8"shape") == RectF(10, 10, 20, 20));
      CHECK(boundsOf(u8"masked") == RectF(5, 5, 10, 10));
      CHECK(boundsOf(u8"group") == RectF(10, 10, 20, 20));
      CHECK(boundsOf(u8"layers") == RectF(0, 0, 40, 40));
    }

    SECTION("filters")
    {
      auto filtered = SVGFixture(
        u8R"html(<svg><filter id=f filterUnits=userSpaceOnUse x=5 y=5 width=20 height=10><feFlo)html"
        u8R"html(od /></filter><filter id=none /><style>.r{x:10px;y:10px;width:20px;height:10px)html"
        u8R"html(}</style><rect id=shadow class=r style="filter:drop-shadow(5px -3px 0 red)" />)html"
        u8R"html(<rect id=region class=r filter=url(#f) /><rect id=both class=r style="filter:u)html"
        u8R"html(rl(#f) drop-shadow(5px 30px 0 red)" /><rect id=regionLast class=r style="filte)html"
        u8R"html(r:drop-shadow(5px 30px 0 red) url(#f)" /><rect id=hides class=r filter=url(#no)html"
        u8R"html(ne) /><rect id=hidden class=r visibility=hidden filter=url(#f) /><rect id=clip)html"
        u8R"html(ped class=r filter=url(#f) style="clip-path:inset(2px) fill-box" /><g id=empty)html"
        u8R"html( filter=url(#f) /><g id=holder transform=translate(100)><g filter=url(#f) tran)html"
        u8R"html(sform=translate(1) /></g><g id=hiddenHolder><rect class=r visibility=hidden fi)html"
        u8R"html(lter=url(#f) /></g></svg>)html");
      auto boundsOf = [&](utf8_stringview id)
      {
        return InkRectText(InkBoundsOf(filtered, id));
      };
      CHECK(boundsOf(u8"shadow") == "10 7 25 13");
      CHECK(boundsOf(u8"region") == "5 5 20 10");
      CHECK(boundsOf(u8"both") == "5 5 25 40");
      CHECK(boundsOf(u8"regionLast") == "5 5 20 10");
      CHECK(boundsOf(u8"hides") == "0 0 0 0");
      CHECK(boundsOf(u8"hidden") == "0 0 0 0");
      // Its clip path comes after.
      CHECK(boundsOf(u8"clipped") == "12 12 13 3");
      // One draws though there's nothing in what it's on.
      CHECK(boundsOf(u8"empty") == "5 5 20 10");
      CHECK(boundsOf(u8"holder") == "6 5 20 10");
      CHECK(boundsOf(u8"hiddenHolder") == "0 0 0 0");
    }
  }

  TEST_CASE("SVGInkBounds: images", "[Painting][SVGInkBounds]")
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
    // Only what's painted of the image counts as ink.
    CHECK(InkBoundsOf(svg, u8"meet") == RectF(0, 10, 60, 40));
    CHECK(InkBoundsOf(svg, u8"slice") == RectF(0, 0, 60, 60));
    CHECK(InkBoundsOf(svg, u8"visible") == RectF(-15, 0, 90, 60));
    CHECK(InkBoundsOf(svg, u8"hidden") == RectF());
    CHECK(InkBoundsOf(svg, u8"nothing") == RectF());
    CHECK(InkBoundsOf(svg, u8"empty") == RectF());
    CHECK(InkBoundsOf(svg, u8"group") == RectF(-3, -3, 36, 26));
    CHECK(InkBoundsOf(svg, u8"group", SVGInnerOutlines::Exclude) == RectF(0, 0, 30, 20));
  }

  TEST_CASE("SVGInkBounds: foreign objects", "[Painting][SVGInkBounds][svg:ForeignObjectElement]")
  {
    auto svg = SVGFixture(
      u8R"html(<svg><style>div{background:red;width:100px;height:5px}</style>)html"
      u8R"html(<foreignObject x=10 y=20 width=30 height=40 id=clipped><div></div></foreignObject>)html"
      u8R"html(<foreignObject x=10 y=20 width=30 height=40 id=visible style="overflow:visible"><div>)html"
      u8R"html(</div></foreignObject><foreignObject x=10 y=20 width=30 height=40 id=shadow )html"
      u8R"html(style="box-shadow:5px 7px 0 red"><div></div></foreignObject>)html"
      u8R"html(<foreignObject x=10 y=20 width=30 height=40 id=outlined style="outline:3px solid;)html"
      u8R"html(outline-offset:1px"></foreignObject><foreignObject x=10 y=20 width=30 height=40 )html"
      u8R"html(id=layers style="overflow:visible"><div style="position:absolute;left:50px;top:-10px;)html"
      u8R"html(width:20px"></div><div style="transform:translate(-20px,60px)"></div></foreignObject>)html"
      u8R"html(<g id=group transform="scale(2)"><foreignObject x=10 y=20 width=30 height=40 )html"
      u8R"html(style="overflow:visible;outline:3px solid"><div></div></foreignObject></g>)html"
      u8R"html(<foreignObject x=10 y=20 width=30 height=40 id=cut style="overflow:visible;)html"
      u8R"html(clip-path:inset(5px)"><div></div></foreignObject>)html"
      u8R"html(<foreignObject x=10 y=20 width=0 height=40 id=empty style="overflow:visible;)html"
      u8R"html(outline:3px solid"><div></div></foreignObject><foreignObject x=10 y=20 width=30 )html"
      u8R"html(height=40 id=nested style="overflow:visible"><svg width=5 height=5 )html"
      u8R"html(style="overflow:visible;display:block"><rect x=10 y=10 width=60 height=60 /></svg>)html"
      u8R"html(</foreignObject></svg>)html");
    auto bounds = [&](utf8_stringview id, SVGInnerOutlines outlines = SVGInnerOutlines::Include)
    {
      return InkBoundsOf(svg, id, outlines);
    };
    CHECK(bounds(u8"clipped") == RectF(10, 20, 30, 40));
    CHECK(bounds(u8"visible") == RectF(10, 20, 100, 40));
    CHECK(bounds(u8"shadow") == RectF(10, 20, 35, 47));
    CHECK(bounds(u8"cut") == RectF(15, 25, 20, 30));
    CHECK(bounds(u8"empty") == RectF());
    // Its box has its outline, but that isn't in what a group's outline goes around, nor is what's past it.
    CHECK(bounds(u8"outlined") == RectF(6, 16, 38, 48));
    CHECK(bounds(u8"outlined", SVGInnerOutlines::Exclude) == RectF(10, 20, 30, 40));
    CHECK(bounds(u8"group") == RectF(7, 17, 103, 46));
    CHECK(bounds(u8"group", SVGInnerOutlines::Exclude) == RectF(10, 20, 30, 40));
    // Boxes positioned and transformed in it, and SVG.
    CHECK(bounds(u8"layers") == RectF(-10, 10, 100, 75));
    CHECK(bounds(u8"nested") == RectF(10, 20, 70, 70));
  }
}
