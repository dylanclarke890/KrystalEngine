#include "Krystal.Booey.Tests/FragmentSceneTestUtils.hpp"

namespace krys::boo::tests
{
  TEST_CASE("FragmentPainting: clip paths and clip match the render tree's", "[FragmentPainting]")
  {
    // A clip path clips a box and everything in it to a basic shape in its reference box, or to the rounded
    // rect of a box; `clip` clips an absolutely positioned box and everything in it to a rect. (On an inline
    // box, a clip path's reference box is its pieces' bounds, where the render tree's is its layer's, which
    // comes out narrower: https://github.com/w3c/csswg-drafts/issues/6383.)
    CheckFragmentPaintingMatchesRenderTree(
      "clip-paths",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } .c { width: 36px; height: 28px; )html"
      u8R"html(border: 4px solid teal; padding: 4px; margin: 4px; background: orange; display: inline-block; )html"
      u8R"html(vertical-align: top }</style>)html"
      u8R"html(<div class=c style="clip-path: circle(40%)">Circle</div>)html"
      u8R"html(<div class=c style="clip-path: polygon(0 0, 100% 50%, 0 100%) content-box">Tri</div>)html"
      u8R"html(<div class=c style="clip-path: inset(5px 10px round 8px) padding-box"></div>)html"
      u8R"html(<div class=c style="clip-path: ellipse(50% 30%) margin-box"></div>)html"
      u8R"html(<div class=c style="clip-path: padding-box; border-radius: 14px"></div>)html"
      u8R"html(<div class=c style="clip-path: margin-box; border-radius: 10px"></div>)html"
      u8R"html(<div class=c style="clip-path: circle(50%); position: relative"><div style="position: absolute; left: 30px; )html"
      u8R"html(top: 20px; width: 50px; height: 50px; background: purple"></div></div>)html"
      u8R"html(<div style="position: absolute; left: 190px; top: 125px; width: 80px; height: 60px; background: pink; )html"
      u8R"html(clip: rect(10px, 60px, 50px, auto)"><div style="position: absolute; left: 30px; top: 30px; width: 60px; )html"
      u8R"html(height: 40px; background: navy"></div></div>)html");
  }

  TEST_CASE("FragmentPainting: masks match the render tree's", "[FragmentPainting]")
  {
    // A mask's layers, like a background's, and its mask border mask a box and everything in it: by alpha
    // or luminance, each layer combined with those below by its composite operator; an inline box's piece
    // by piece.
    CheckFragmentPaintingMatchesRenderTree(
      "masks",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } .m { width: 44px; height: 30px; )html"
      u8R"html(border: 3px solid teal; margin: 4px; background: orange; display: inline-block; vertical-align: top }</style>)html"
      u8R"html(<div class=m style="mask: linear-gradient(black, transparent)">Fade</div>)html"
      u8R"html(<div class=m style="mask: radial-gradient(black 40%, transparent 41%)"></div>)html"
      u8R"html(<div class=m style="mask: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 0 0 / 12px 12px"></div>)html"
      u8R"html(<div class=m style="mask: linear-gradient(white, black) luminance"></div>)html"
      u8R"html(<div class=m style="mask: linear-gradient(90deg, black, transparent), linear-gradient(black, transparent); )html"
      u8R"html(mask-composite: intersect"></div>)html"
      u8R"html(<div class=m style="mask: linear-gradient(black, black) content-box, linear-gradient(black, black) 0 0 / 10px 10px )html"
      u8R"html(no-repeat; mask-composite: exclude; padding: 4px"></div>)html"
      u8R"html(<div class=m style="mask-border: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 3 / 8px round"></div>)html"
      u8R"html(<p style="width: 150px; margin: 4px 0">Some <span style="mask: linear-gradient(90deg, black, transparent); )html"
      u8R"html(background: gold">masked inline text that wraps</span> on.</p>)html");
  }

  TEST_CASE("FragmentPainting: filters match the render tree's", "[FragmentPainting]")
  {
    // A filter applies to a box and everything in it, drawn into its bounds and as far past them as the
    // filter draws: colour functions, blurs and drop shadows, in order, and SVG filters it references. (An
    // inline box's bounds are its pieces' and what's in them; the render tree's come out narrower and cut
    // its content short.)
    CheckFragmentPaintingMatchesRenderTree(
      "css-filters",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 10px } .f { width: 44px; height: 30px; )html"
      u8R"html(border: 3px solid teal; margin: 6px; background: orange; display: inline-block; vertical-align: top }</style>)html"
      u8R"html(<svg width=0 height=0 style="position: absolute"><filter id=s><feColorMatrix type=hueRotate values=90 />)html"
      u8R"html(</filter></svg>)html"
      u8R"html(<div class=f style="filter: grayscale(1)">Grey</div>)html"
      u8R"html(<div class=f style="filter: blur(2px)"></div>)html"
      u8R"html(<div class=f style="filter: drop-shadow(3px 3px 2px navy)"></div>)html"
      u8R"html(<div class=f style="filter: sepia(1) brightness(0.8) contrast(1.5)"></div>)html"
      u8R"html(<div class=f style="filter: invert(1) opacity(0.5)"></div>)html"
      u8R"html(<div class=f style="filter: hue-rotate(120deg) saturate(3)"><div style="width: 20px; height: 20px; )html"
      u8R"html(background: blue; position: relative; left: 30px"></div></div>)html"
      u8R"html(<div class=f style="filter: url(#s)"></div>)html");
  }

  TEST_CASE("FragmentPainting: boxes on paths match the render tree's",
            "[FragmentPainting][motion-1:offset-path-property]")
  {
    // Rays, shapes and boxes of the containing block, from wherever the box is in that: in flow, absolutely
    // positioned past a box between, in one that's scrolled, and in columns.
    CheckFragmentPaintingMatchesRenderTree(
      "rays",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px } .c { position: relative; float: left; width: 80px; )html"
      u8R"html(height: 70px; margin: 4px; padding: 5px; border: 3px solid silver } .c * { width: 14px; height: 10px; )html"
      u8R"html(background: teal }</style><div class=c><p style="margin:6px;offset-path:ray(120deg closest-side);)html"
      u8R"html(offset-distance:60%"></p></div><div class=c><p style="margin:6px;offset-path:ray(200deg sides contain at )html"
      u8R"html(30% 40%);offset-distance:100%"></p></div><div class=c><i style="position:absolute;left:20px;top:9px;)html"
      u8R"html(offset-path:ray(45deg farthest-corner);offset-position:auto;offset-distance:20px"></i></div><div class=c>)html"
      u8R"html(<i style="position:absolute;offset-path:ray(-80deg closest-corner content-box);offset-position:20px 70%;)html"
      u8R"html(offset-distance:50%;offset-rotate:30deg"></i></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "shapes",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px } .c { position: relative; float: left; width: 80px; )html"
      u8R"html(height: 70px; margin: 4px; padding: 5px; border: 3px solid silver } .c * { width: 14px; height: 10px; )html"
      u8R"html(background: teal; offset-distance: 30% }</style><div class=c><p style="margin:6px;offset-path:circle(30px)">)html"
      u8R"html(</p></div><div class=c><p style="offset-path:ellipse(30px 20px at 40px 50px) padding-box"></p></div>)html"
      u8R"html(<div class=c><p style="offset-path:inset(10px 20% round 8px) content-box;offset-anchor:0 0"></p></div>)html"
      u8R"html(<div class=c style="border-radius:20px"><p style="offset-path:border-box"></p></div><div class=c>)html"
      u8R"html(<p style="offset-path:polygon(0 0,100% 50%,10px 90%);offset-rotate:0deg"></p></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "contained",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px } i { width: 14px; height: 10px; background: teal }</style>)html"
      u8R"html(<div style="position:relative;width:120px;height:80px;border:2px solid silver"><div style="margin:15px;)html"
      u8R"html(border:1px solid pink;height:40px"><i style="position:absolute;offset-path:circle(35px at 60px 40px);)html"
      u8R"html(offset-distance:70%"></i></div></div><div style="writing-mode:vertical-rl;position:relative;width:120px;)html"
      u8R"html(height:80px;margin-top:4px;border:2px solid silver"><i style="display:block;margin:5px;offset-path:)html"
      u8R"html(ray(100deg);offset-distance:80%"></i></div>)html");
  }

  TEST_CASE("FragmentPainting: clip paths of inline boxes", "[FragmentPainting][css-masking:the-clip-path]")
  {
    // In the boxes of the first piece, the whole inline box at once, as Chrome does. (The render tree takes
    // the bounds of all of its pieces, and ignores which box.)
    CheckScenesPaintLike(
      "inline-clip-paths",
      {{u8R"html(<style>i{display:inline-block;width:50px;height:10px}</style><p style="margin:0">)html"
        u8R"html(<span style="background:gold;clip-path:inset(0 10px)"><i></i><br><i></i><i></i></span></p>)html",
        u8R"html(<style>i{display:inline-block;width:50px;height:10px}</style><p style="margin:0">)html"
        u8R"html(<span style="margin-left:10px;background:gold"><i style="width:30px"></i></span></p>)html"},
       {u8R"html(<style>i{display:inline-block;width:50px;height:10px}</style><p style="margin:0">)html"
        u8R"html(<span style="background:gold;border:5px solid teal;padding:3px;clip-path:inset(0) )html"
        u8R"html(padding-box"><i></i></span></p>)html",
        u8R"html(<style>i{display:inline-block;width:50px;height:10px}</style><p style="margin:0">)html"
        u8R"html(<span style="background:gold;border:5px solid transparent;)html"
        u8R"html(background-clip:padding-box;padding:3px"><i></i></span></p>)html"},
       {u8R"html(<style>i{display:inline-block;width:50px;height:10px}</style>)html"
        u8R"html(<p style="width:160px;margin:0"><i></i>)html"
        u8R"html(<span style="background:gold;clip-path:circle()"><i></i><i></i><i></i></span></p>)html",
        u8R"html(<style>i{display:inline-block;width:50px;height:10px}</style>)html"
        u8R"html(<p style="width:160px;margin:0"><i></i><span style="display:inline-block;width:100px;)html"
        u8R"html(height:17px;vertical-align:-3px;background:gold;clip-path:circle()"></span></p>)html"}});
  }

  TEST_CASE("FragmentPainting: mask layers combine and clip as specified",
            "[FragmentPainting][css-masking:the-mask-composite][css-masking:the-mask-clip]")
  {
    // What a layer's image doesn't cover is transparent when it's intersected with or subtracted from those
    // under it, all of it for `none`.
    CheckScenesPaintLike(
      "mask-composite",
      {{u8R"html(<div style="width:100px;height:80px;background:gold;)html"
        u8R"html(mask:linear-gradient(black,black) 10px 10px/30px 30px no-repeat )html"
        u8R"html(intersect,linear-gradient(black,black)"></div>)html",
        u8R"html(<div style="width:30px;height:30px;margin:10px;position:absolute;background:gold">)html"
        u8R"html(</div>)html"},
       {u8R"html(<div style="width:100px;height:80px;background:gold;)html"
        u8R"html(mask:linear-gradient(black,black) 10px 10px/30px 30px no-repeat )html"
        u8R"html(intersect,linear-gradient(black,black) 20px 20px/50px 50px no-repeat"></div>)html",
        u8R"html(<div style="width:20px;height:20px;margin:20px;position:absolute;background:gold">)html"
        u8R"html(</div>)html"},
       {u8R"html(<div style="width:100px;height:80px;background:gold;)html"
        u8R"html(mask:linear-gradient(black,black) 10px 10px/30px 30px no-repeat )html"
        u8R"html(subtract,linear-gradient(black,black)"></div>)html",
        u8R"html(text<style>body{color:transparent}</style>)html"},
       {u8R"html(<div style="width:100px;height:80px;background:gold;)html"
        u8R"html(mask:linear-gradient(black,black) subtract,linear-gradient(black,black) 0 0/40px )html"
        u8R"html(no-repeat"></div>)html",
        u8R"html(<div style="width:60px;height:80px;margin-left:40px;background:gold"></div>)html"},
       {u8R"html(<div style="width:100px;height:80px;background:gold;padding:10px;)html"
        u8R"html(mask:linear-gradient(black,black) content-box )html"
        u8R"html(intersect,linear-gradient(black,black)"></div>)html",
        u8R"html(<div style="width:100px;height:80px;margin:10px;position:absolute;background:gold">)html"
        u8R"html(</div>)html"},
       {u8R"html(<div style="width:100px;height:80px;background:gold;mask:none )html"
        u8R"html(intersect,linear-gradient(black,black)"></div>)html",
        u8R"html(text<style>body{color:transparent}</style>)html"}});
    // Excluded, it isn't.
    CheckScenesMatchRenderTree(
      "mask-exclude",
      {u8R"html(<div style="width:100px;height:80px;background:gold;mask:linear-gradient(black,black) )html"
       u8R"html(10px 10px/30px 30px no-repeat exclude,linear-gradient(black,black)"></div>)html"});
    // `no-clip` leaves what's outside the box to the mask.
    CheckScenesPaintLike(
      "mask-no-clip",
      {{u8R"html(<div style="width:60px;height:40px;margin:20px;background:gold;box-shadow:0 0 0 10px )html"
        u8R"html(red;mask:linear-gradient(black,transparent) no-clip"></div>)html",
        u8R"html(<div style="position:absolute;inset:0;mask:linear-gradient(black,transparent) 28px )html"
        u8R"html(20px/60px 40px"><div style="width:60px;height:40px;margin:20px 28px;background:gold;)html"
        u8R"html(box-shadow:0 0 0 10px red"></div></div>)html"},
       {u8R"html(<div style="width:60px;height:40px;margin:20px;background:gold;outline:10px solid )html"
        u8R"html(red;mask:linear-gradient(black,transparent) no-clip">)html"
        u8R"html(<div style="width:80px;height:80px;background:blue"></div></div>)html",
        u8R"html(<div style="position:absolute;inset:0;mask:linear-gradient(black,transparent) 28px )html"
        u8R"html(20px/60px 40px"><div style="width:60px;height:40px;margin:20px 28px;background:gold;)html"
        u8R"html(outline:10px solid red"><div style="width:80px;height:80px;background:blue"></div>)html"
        u8R"html(</div></div>)html"}});
  }

  TEST_CASE("FragmentPainting: filtered inline boxes contain positioned boxes",
            "[FragmentPainting][filter-effects-1:FilterProperty]")
  {
    // Ones that will be filtered do too. (The render tree misplaces the boxes in the first, and has the
    // second contain none.)
    CheckScenesPaintLike(
      "filtered-inline-boxes",
      {{u8R"html(<div style="margin:20px">some <span style="filter:invert(1);)html"
        u8R"html(background:silver">inline text)html"
        u8R"html(<b style="position:absolute;right:0;top:20px;width:60px;height:40px;background:teal">)html"
        u8R"html(</b></span></div>)html",
        u8R"html(<div style="margin:20px">some <span style="position:relative;background:#3f3f3f;)html"
        u8R"html(color:white">inline text)html"
        u8R"html(<b style="position:absolute;right:0;top:20px;width:60px;height:40px;)html"
        u8R"html(background:#ff7f7f"></b></span></div>)html"},
       {u8R"html(<div style="margin:20px">some <span style="filter:invert(1);)html"
        u8R"html(background:silver">inline text)html"
        u8R"html(<b style="position:fixed;right:0;top:20px;width:60px;height:40px;background:teal">)html"
        u8R"html(</b></span></div>)html",
        u8R"html(<div style="margin:20px">some <span style="position:relative;background:#3f3f3f;)html"
        u8R"html(color:white">inline text)html"
        u8R"html(<b style="position:absolute;right:0;top:20px;width:60px;height:40px;)html"
        u8R"html(background:#ff7f7f"></b></span></div>)html"},
       {u8R"html(<div style="margin:20px">some <span style="will-change:filter;)html"
        u8R"html(background:silver">inline text)html"
        u8R"html(<b style="position:fixed;right:0;top:20px;width:60px;height:40px;background:teal">)html"
        u8R"html(</b></span></div>)html",
        u8R"html(<div style="margin:20px">some <span style="position:relative;)html"
        u8R"html(background:silver">inline text)html"
        u8R"html(<b style="position:absolute;right:0;top:20px;width:60px;height:40px;background:teal">)html"
        u8R"html(</b></span></div>)html"}});
  }

  TEST_CASE("FragmentPainting: blended elements in groups match the render tree's",
            "[FragmentPainting][compositing-1:isolation]")
  {
    // An element blends with what's in the stacking context it's in, and no further.
    CheckScenesMatchRenderTree(
      "isolated-blending",
      {u8R"html(<div style="background:gold;padding:20px"><div style="isolation:isolate;padding:10px">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:20px"><div style="translate:5px;padding:10px">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:20px">)html"
       u8R"html(<div style="position:relative;z-index:0;padding:10px">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:20px"><div style="position:relative;padding:10px">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:20px">)html"
       u8R"html(<div style="will-change:opacity;padding:10px">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:10px;display:flex">)html"
       u8R"html(<div style="z-index:0;padding:10px">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:10px">)html"
       u8R"html(<div style="mask:linear-gradient(black,transparent)">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:10px"><div style="position:fixed">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div>text</div>)html"});
    // In SVG too, where a transform doesn't make one.
    CheckScenesMatchRenderTree(
      "isolated-blending-svg",
      {u8R"html(<div style="background:gold;padding:20px">)html"
       u8R"html(<svg width="100" height="80" style="background:pink;display:block">)html"
       u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal" )html"
       u8R"html(style="mix-blend-mode:multiply"/></svg></div>)html",
       u8R"html(<div style="background:gold;padding:20px">)html"
       u8R"html(<svg width="100" height="80" style="background:pink;float:left">)html"
       u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal" )html"
       u8R"html(style="mix-blend-mode:multiply"/></svg></div>)html",
       u8R"html(<div style="background:gold;padding:20px">)html"
       u8R"html(<svg width="100" height="80" style="background:pink;position:relative">)html"
       u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal" )html"
       u8R"html(style="mix-blend-mode:multiply"/></svg></div>)html",
       u8R"html(<svg width="200" height="150"><rect width="200" height="150" fill="gold"/>)html"
       u8R"html(<g transform="translate(20)">)html"
       u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal" )html"
       u8R"html(style="mix-blend-mode:multiply"/></g></svg>)html",
       u8R"html(<svg width="200" height="150"><rect width="200" height="150" fill="gold"/>)html"
       u8R"html(<svg width="100" height="100" style="overflow:visible">)html"
       u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal" )html"
       u8R"html(style="mix-blend-mode:multiply"/></svg></svg>)html"});
  }

  TEST_CASE("FragmentPainting: CSS filters match the render tree's",
            "[FragmentPainting][filter-effects-1:FilterProperty]")
  {
    // Of a box's shadows, outlines, border images, text and its decorations, emphasis marks and annotations,
    // markers, columns and rules, fieldsets, inline boxes, and the layers and clipped content in it.
    CheckScenesMatchRenderTree(
      "filters",
      {u8R"html(<div style="filter:blur(1px);width:60px;height:40px;margin:40px;background:gold;)html"
       u8R"html(box-shadow:0 0 20px 5px red"></div>)html",
       u8R"html(<div style="filter:blur(1px);margin:40px"><div style="width:60px;height:40px;)html"
       u8R"html(background:gold;box-shadow:20px 20px 5px red"></div></div>)html",
       u8R"html(<div style="filter:opacity(.5);width:60px;height:40px;margin:40px;background:gold;)html"
       u8R"html(outline:10px solid teal"></div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;font:italic 60px 'Liberation Serif';)html"
       u8R"html(line-height:20px;width:60px">fjg</div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;font:30px 'Liberation Serif';width:160px;)html"
       u8R"html(text-shadow:30px 30px 2px red">Shadow</div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;font:30px 'Liberation Serif';width:160px;)html"
       u8R"html(text-decoration:underline 8px red;text-underline-offset:12px">Under</div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;border:10px solid;)html"
       u8R"html(border-image:linear-gradient(red,blue) 10 / 10px / 20px;width:60px;height:40px">)html"
       u8R"html(</div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:10px;width:60px;height:40px;overflow:hidden;)html"
       u8R"html(background:gold"><div style="width:200px;height:200px;background:teal"></div></div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:10px;width:200px;columns:3;column-gap:10px;)html"
       u8R"html(height:60px;background:gold">Some text in the columns of a filtered box that has )html"
       u8R"html(more columns than it can fit in its width, of course, by some way</div>)html",
       u8R"html(<div style="filter:drop-shadow(10px 10px 0 red);margin:40px;width:60px;height:40px;)html"
       u8R"html(background:gold;outline:4px solid teal;outline-offset:6px"></div>)html",
       u8R"html(<div style="filter:blur(3px);margin:40px"><p style="margin:0;)html"
       u8R"html(font:20px 'Liberation Sans'"><span style="outline:6px solid teal;)html"
       u8R"html(box-shadow:10px 10px red">Inline</span></p></div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;width:60px;height:40px;background:gold;)html"
       u8R"html(position:relative"><div style="position:absolute;left:80px;top:-20px;width:40px;)html"
       u8R"html(height:30px;background:red;box-shadow:5px 5px teal"></div></div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;width:60px;height:40px">)html"
       u8R"html(<ul style="margin:0;padding:0;font:16px 'Liberation Sans'"><li>Item</ul></div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;width:100px;)html"
       u8R"html(font:20px/1 'Liberation Sans'"><ruby>base<rt>annotation</ruby> <em )html"
       u8R"html(style="text-emphasis:sesame red;font-style:normal">marks</em></div>)html",
       u8R"html(<fieldset style="filter:drop-shadow(5px 5px 0 red);margin:20px;width:100px;)html"
       u8R"html(overflow:hidden;height:40px;font:16px 'Liberation Sans'"><legend>Legend</legend>)html"
       u8R"html(<div style="width:200px;height:100px;background:gold"></div></fieldset>)html",
       u8R"html(<div style="filter:drop-shadow(10px 10px 0 red);margin:20px;width:200px;columns:3;)html"
       u8R"html(column-gap:20px;column-rule:4px solid teal;)html"
       u8R"html(font:16px 'Liberation Sans'">Some text in the columns of a filtered box</div>)html",
       u8R"html(<div style="position:relative;z-index:0;filter:drop-shadow(10px 10px 0 red);)html"
       u8R"html(width:60px;height:40px;margin:30px;background:gold">)html"
       u8R"html(<div style="position:absolute;left:30px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal;z-index:-1"></div><div style="position:relative;left:80px;width:20px;)html"
       u8R"html(height:20px;background:blue"></div></div>)html"});
  }

  TEST_CASE("FragmentPainting: filters apply to all that their box paints",
            "[FragmentPainting][filter-effects-1:FilterProperty]")
  {
    // The render tree cuts off transformed children, what they cast, and an inline box's shadows and
    // outlines.
    CheckScenesPaintLike(
      "filtered-overflow",
      {{u8R"html(<div style="filter:opacity(.5);margin:40px;width:60px">)html"
        u8R"html(<div style="width:60px;height:40px;background:gold;transform:scale(1.5)"></div>)html"
        u8R"html(</div>)html",
        u8R"html(<div style="opacity:.5;margin:40px;width:60px">)html"
        u8R"html(<div style="width:60px;height:40px;background:gold;transform:scale(1.5)"></div>)html"
        u8R"html(</div>)html"},
       {u8R"html(<div style="filter:opacity(.5);margin:40px;width:60px">)html"
        u8R"html(<div style="width:60px;height:40px;background:gold;transform:translate(80px,20px)">)html"
        u8R"html(</div></div>)html",
        u8R"html(<div style="opacity:.5;margin:40px;width:60px">)html"
        u8R"html(<div style="width:60px;height:40px;background:gold;transform:translate(80px,20px)">)html"
        u8R"html(</div></div>)html"},
       {u8R"html(<div style="filter:grayscale(1);margin:40px;width:60px">)html"
        u8R"html(<div style="width:60px;height:40px;background:gold;)html"
        u8R"html(filter:drop-shadow(50px 30px 0 red)"></div></div>)html",
        u8R"html(<div style="margin:40px;width:60px"><div style="width:60px;height:40px;)html"
        u8R"html(background:#d0d0d0;filter:drop-shadow(50px 30px 0 #363636)"></div></div>)html"},
       {u8R"html(<span style="filter:grayscale(1);font:20px 'Liberation Sans';)html"
        u8R"html(box-shadow:10px 10px red;outline:5px solid teal">Inline filter</span>)html",
        u8R"html(<span style="font:20px 'Liberation Sans';box-shadow:10px 10px #363636;)html"
        u8R"html(outline:5px solid #656565">Inline filter</span>)html"}});
    // What's clipped off is filtered too, and may show once it's moved or blurred.
    CheckScenesMatchRenderTree(
      "filtered-clipped-content",
      {u8R"html(<div style="overflow:hidden;width:100px;height:100px">)html"
       u8R"html(<div style="filter:drop-shadow(-105px 0 0 green)">)html"
       u8R"html(<div style="width:50px;height:50px;position:relative;left:105px;background:red">)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div style="width:100px;height:100px;overflow:hidden">)html"
       u8R"html(<div style="width:200px;height:200px;margin-top:-50px;margin-left:-50px;)html"
       u8R"html(background:green;filter:blur(10px)"></div></div>)html",
       u8R"html(<div style="width:100px;height:60px;overflow:hidden">)html"
       u8R"html(<div style="width:80px;height:200px;margin-top:-50px;margin-left:-40px;)html"
       u8R"html(background:green;filter:drop-shadow(20px 0 5px red) grayscale(.5)"></div></div>)html",
       u8R"html(<div style="margin:-20px 0 0 -20px;width:60px;height:60px;)html"
       u8R"html(background:linear-gradient(red,blue);filter:blur(6px)"></div>)html"});
    // The clip's corners apply to what comes out. (The render tree leaves them square, and in another filter
    // only filters what shows.)
    CheckScenesPaintLike(
      "filtered-under-rounded-corners",
      {{u8R"html(<div style="width:100px;height:60px;overflow:hidden;border-radius:20px">)html"
        u8R"html(<div style="width:80px;height:200px;margin-top:-50px;margin-left:-40px;)html"
        u8R"html(background:green;filter:blur(8px)"></div></div>)html",
        u8R"html(<div style="width:100px;height:60px;overflow:hidden;border-radius:20px">)html"
        u8R"html(<div style="width:80px;height:200px;margin-top:-50px;margin-left:-40px;)html"
        u8R"html(position:relative;left:-500px;box-shadow:500px 0 16px green"></div></div>)html"},
       {u8R"html(<div style="width:100px;height:60px;overflow:hidden;border-radius:20px">)html"
        u8R"html(<div style="filter:blur(4px)"><div style="width:80px;height:200px;margin-top:-50px;)html"
        u8R"html(margin-left:-40px;background:green;filter:blur(4px)"></div></div></div>)html",
        u8R"html(<div style="width:100px;height:60px;overflow:hidden;border-radius:20px">)html"
        u8R"html(<div style="width:80px;height:200px;margin-top:-50px;margin-left:-40px;)html"
        u8R"html(position:relative;left:-500px;box-shadow:500px 0 11.3137px green"></div></div>)html"},
       {u8R"html(<div style="width:62px;height:60px;overflow:hidden;border-radius:0 20px 20px 0">)html"
        u8R"html(<div style="width:80px;height:200px;margin-top:-50px;margin-left:-40px;)html"
        u8R"html(background:green;filter:drop-shadow(20px 0 5px red)"></div></div>)html",
        u8R"html(<div style="width:62px;height:60px;overflow:hidden;border-radius:0 20px 20px 0">)html"
        u8R"html(<div style="width:80px;height:200px;margin-top:-50px;margin-left:-40px;)html"
        u8R"html(background:green;box-shadow:20px 0 10px red"></div></div>)html"}});
  }

  TEST_CASE("FragmentPainting: filtered images match the render tree's",
            "[FragmentPainting][filter-effects-1:FilterCSSImageValue]")
  {
    // As backgrounds, border images, markers and masks.
    CheckScenesMatchRenderTree(
      "filter-images",
      {u8R"html(<div style="background:filter(linear-gradient(red,gold), grayscale(1));width:80px;)html"
       u8R"html(height:40px"></div><div style="background:filter(linear-gradient(red,gold), )html"
       u8R"html(blur(4px));width:80px;height:40px;margin-top:5px"></div>)html",
       u8R"html(<div style="border:10px solid;border-image:filter(linear-gradient(red,gold), )html"
       u8R"html(invert(1)) 10;width:80px;height:40px"></div>)html",
       u8R"html(<div style="width:60px;height:60px;background:filter(url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==),drop-shadow(20px 0 0 green)) 0 0/40px )html"
       u8R"html(40px no-repeat;image-rendering:pixelated"></div>)html",
       u8R"html(<div style="width:60px;height:60px;border:20px solid;box-sizing:border-box;)html"
       u8R"html(border-image:filter(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==),i)html"
       u8R"html(nvert(1)) 3;image-rendering:pixelated"></div>)html",
       u8R"html(<ul style="list-style-image:filter(url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==),invert(1))"><li>item</li></ul>)html",
       u8R"html(<div style="width:60px;height:60px;background:teal;)html"
       u8R"html(mask-image:filter(linear-gradient(black,transparent),blur(4px))"></div>)html"});
  }

  TEST_CASE("FragmentPainting: boxes on motion paths inside others match the render tree's",
            "[FragmentPainting][motion-1:offset-path-property]")
  {
    CheckScenesMatchRenderTree("nested-motion-paths", {u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}.c{position:relative;width:200px;height:150px;padding:9px;background:#eee}i{display:block;width:20px;height:12px;background:teal}</style><div class=c><div style='margin:15px 0 0 25px;border:3px solid'><b style='display:block;padding:7px'>a</b><div style='padding:4px'><i style='offset-path:ray(120deg closest-side);offset-distance:60%'></i></div><i style='position:absolute;offset-path:circle(30px at 60px 70px);offset-distance:30%'></i></div><i style='offset-path:inset(10px);offset-distance:40%'></i></div>)html", u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}i{display:block;width:20px;height:12px;background:teal}</style><svg width=250 height=180><foreignObject x=20 y=15 width=200 height=150><div style='width:150px;height:100px;background:#eee'><div style='padding:6px'><i style='offset-path:circle(30px at 60px 50px);offset-distance:30%'></i></div><i style='offset-path:ray(45deg farthest-side);offset-distance:50%'></i></div></foreignObject></svg>)html", u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}i{display:block;width:20px;height:12px;background:teal}</style><div style='position:relative;width:150px;height:100px;background:#eee;margin:20px'><div style='transform:translate(9px,5px);padding:6px'><i style='offset-path:inset(5px round 9px);offset-distance:70%'></i></div><p style='margin:0 0 0 30px'><i style='offset-path:ray(200deg sides);offset-distance:50%'></i></p></div>)html"});
  }
}
