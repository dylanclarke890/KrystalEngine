#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: text fields match the render tree", "[Layout][BlockLayout][html-text-fields]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("inputs")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a value="Some text"><input id=b size=5 value="Longer than its size"><input id=c><input id=d type=password value="secret">)html");
    }
    SECTION("sized inputs")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a value="x" style="height: 60px; width: 120px"><input id=b value="x" style="height: 8px"><input id=c value="x" style="display: block; padding: 5px 9px; border: 3px solid"><input id=d value="x" style="width: 50%; box-sizing: border-box"><input id=e value="x" style="font-size: 24px; line-height: 40px">)html");
    }
    SECTION("placeholders")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a placeholder="A placeholder"><input id=b placeholder="Tall" style="height: 50px"><textarea id=c placeholder="Area placeholder"></textarea>)html");
    }
    SECTION("containers")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a type=search value="query"><input id=b type=number value="12"><input id=c type=number value="12" style="height: 50px"><input id=d type=search value="q" style="height: 10px">)html");
    }
    SECTION("text areas")
    {
      CheckBlockLayoutMatchesRenderTree(utf8_string(style) + u8R"html(<textarea id=a>one
two</textarea><textarea id=b rows=4 cols=10>one two three four five six</textarea><textarea id=c style="width: 90px; height: 50px">a b c d e f g h i j k l m n o p q r s t u v w x y z</textarea><textarea id=d style="overflow: scroll">x</textarea><textarea id=e style="overflow: hidden" wrap=off>one long line of text in it</textarea>)html");
    }
    SECTION("field sizing")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a value="fits" style="field-sizing: content"><textarea id=b style="field-sizing: content">a
b
c</textarea><input id=c placeholder="holds a place" style="field-sizing: content">)html");
    }
    SECTION("text fields in context")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex"><input id=b value="x"><input id=c value="y" style="flex: 1"></div><div id=d style="float: left"><input id=e size=8></div><div id=f>text <input id=g value="base" style="font-size: 24px"> after <textarea id=h rows=2 cols=6>t</textarea></div>)html");
    }
    SECTION("block-level text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a value="x" style="display: block; margin: 0 auto"><textarea id=b style="display: block; margin-left: auto">y</textarea><input id=c value="z" style="display: flex"><input id=d value="w" style="display: inline-grid"><input id=e value="v" style="display: inline"><div style="display: inline-block"><textarea id=f style="display: block; height: 30px">u</textarea></div> after <div style="display: inline-block"><input id=g value="t" style="display: block; height: 40px"></div>)html");
    }
    SECTION("items and positioned text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div style="display: flex; flex-direction: column"><input id=a value="x"><input id=b value="y" style="align-self: center"></div><div style="display: grid; grid-template-columns: 200px 300px"><input id=c value="z"><textarea id=d>w</textarea><input id=e value="v" style="justify-self: end"></div><div style="position: relative; height: 90px"><input id=f value="u" style="position: absolute; left: 10px; right: 10px"><textarea id=g style="position: absolute; top: 30px; right: 5px">t</textarea></div><table><tr><td><input id=h value="s" style="width: 100%"></td><td>cell text</td></tr></table>)html");
    }
    SECTION("text field attributes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a disabled value="off"><input id=b readonly value="read"><input id=c type=number min=1 max=1000 step=0.5 value="5"><input id=d type=number step=any value="6"><input id=e type=search size=12 value="find"><input id=f type=email value="a@b.c"><input id=g type=password value="p&eacute;ss"><input id=h type=search placeholder="Search for">)html");
    }
    SECTION("text field limits")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a value="x" style="min-width: 300px"><input id=b value="x" style="max-width: 50px"><input id=c value="x" style="min-height: 70px"><textarea id=d style="max-height: 20px; width: calc(100px + 10%)">x</textarea><textarea id=f style="contain: inline-size; contain-intrinsic-width: 70px">x</textarea><input id=g value="x" style="padding: 5%; width: 50%">)html");
    }
    SECTION("right to left text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div dir=rtl><input id=a value="abc"><input id=b placeholder="hold" type=search><textarea id=c rows=2 cols=9>one two three four five six seven</textarea><textarea id=d placeholder="area"></textarea></div>)html");
    }
    SECTION("editing hosts")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a contenteditable></div><div id=b contenteditable style="display: inline-block; width: 30px; padding: 4px; background: #eee"></div> text <div id=c contenteditable style="display: flex; padding: 3px"></div><div id=d contenteditable style="display: grid"></div><div id=e contenteditable> </div><table contenteditable><tr><td id=f></td><td>x</td></tr></table><div id=g contenteditable style="margin: 20px 0">filled</div>)html");
    }
    SECTION("overflowing text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="overflow: auto; width: 200px; height: 30px"><input id=b type=number value=1 style="height: 4px; border: 0; padding: 0; margin-top: 24px"></div><div id=e style="overflow: auto; width: 60px; height: 50px"><input id=f placeholder="A long placeholder" style="width: 40px; border: 0; padding: 0"></div>)html");
    }
    SECTION("statically positioned text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div>text <input id=a value="x" style="position: absolute"> after</div><div style="height: 40px">text <input id=b value="x" style="position: absolute; display: inline-flex"> after</div><div style="height: 40px">text <textarea id=c style="position: absolute; display: grid">y</textarea> after</div>)html");
    }
    SECTION("vertical placeholders")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div style="writing-mode: vertical-rl"><input id=a placeholder="hold"><textarea id=b placeholder="area" rows=2 cols=9></textarea><input id=c type=search placeholder="find"></div>)html");
    }
    SECTION("tall placeholders")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<style>.t::placeholder { font-size: 30px; line-height: 50px }</style><input id=a class=t placeholder="tall"><input id=b class=t type=search placeholder="tall"><textarea id=c class=t placeholder="tall" rows=1 cols=9></textarea>)html");
    }
    SECTION("empty editable cells")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<table contenteditable style="border-spacing: 0"><tr><td id=a></td><td id=b></td></tr></table><table><tr><td id=c></td></tr></table>)html");
    }
    SECTION("text fields in shrink-to-fit boxes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="float: left; width: min-content; border: 1px solid"><input id=b style="width: 50%"></div><div id=c style="float: left; width: min-content; border: 1px solid"><input id=d style="width: calc(30px + 10%)"></div><div id=e style="float: left; border: 1px solid"><textarea id=f style="width: 50%"></textarea></div><div id=g style="float: left; width: min-content; border: 1px solid"><input id=h size=4></div>)html");
    }
    SECTION("vertical text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="writing-mode: vertical-rl"><input id=b value="abc"><textarea id=c rows=3 cols=8>one two</textarea></div>)html");
    }
  }

  TEST_CASE("BlockLayout: a text field's parts don't take the sizes the render tree gives them",
            "[Layout][BlockLayout][html-text-fields]")
  {
    // Its layout sets them in its own copy of their style. The placeholder's width isn't the page's to set.
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><input id=a type=search placeholder="hold" style="height: 8px"><style>::placeholder { width: 5px }</style>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto &input =
      Downcast<HTMLInputElement>(static_cast<Element &>(*fixture.Document->GetElementById(u8"a")));
    CHECK(input.ContainerElement()->ExistingComputedStyle()->LogicalHeight().IsAuto());
    auto styleOf = [&](const Element &element) -> const css::ComputedStyle &
    {
      const auto *part = FindBlockLayoutFragment(fragments, tree, element);
      REQUIRE(part);
      return part->GeneratingBox->Style();
    };
    CHECK(styleOf(*input.ContainerElement()).LogicalHeight().IsAuto());
    CHECK(styleOf(*input.InnerBlockElement()).LogicalHeight().IsAuto());
    CHECK(styleOf(*input.InnerTextElement()).LogicalHeight().IsAuto());
    CHECK(styleOf(*input.PlaceholderElement()).LogicalWidth().IsAuto());
  }

  TEST_CASE("BlockLayout: buttons match the render tree", "[Layout][BlockLayout][html-buttons]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("inputs")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a type=button value="Press me"> <input id=b type=submit> <input id=c type=reset> <input id=d type=button> <input id=e type=button value="two  spaces" style="text-transform: uppercase">)html");
    }
    SECTION("buttons")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<button id=a>Text</button> <button id=b><b id=c>Bold</b> and <i id=d>more</i></button> <button id=e></button> <button id=f> </button> <button id=g>one<br>two</button>)html");
    }
    SECTION("sized")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <button id=a style="height: 60px; width: 120px">Mid</button> <button id=b style="height: 8px">Low</button> <button id=c style="width: 40px">several words wrap</button> <input id=d type=button value="Narrow button" style="width: 40px"> <button id=e style="min-height: 50px">Min</button> <button id=f style="height: 50px"></button>)html");
    }
    SECTION("block content")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <button id=a><div id=b>One</div><div id=c style="margin: 5px">Two</div></button> <button id=d><div id=e style="width: 50%; height: 50%">Half</div></button> <button id=f style="height: 80px; width: 90px"><div id=g style="height: 50%; background: red">Half</div></button> <button id=h>a<div id=i>b</div>c</button>)html");
    }
    SECTION("displays without an appearance")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<style>button, input { appearance: none }</style>x <button id=a0 style="displa)html"
          u8R"html(y: inline">inline</button><input id=b0 type=button value="inline" style="displ)html"
          u8R"html(ay: inline"> <button id=a1 style="display: inline-table">inline-table</button>)html"
          u8R"html(<input id=b1 type=button value="inline-table" style="display: inline-table"> <)html"
          u8R"html(button id=a2 style="display: table">table</button><input id=b2 type=button val)html"
          u8R"html(ue="table" style="display: table"> <button id=a3 style="display: list-item">li)html"
          u8R"html(st-item</button><input id=b3 type=button value="list-item" style="display: lis)html"
          u8R"html(t-item"> <button id=a4 style="display: table-cell">table-cell</button><input i)html"
          u8R"html(d=b4 type=button value="table-cell" style="display: table-cell"> <button id=a5)html"
          u8R"html( style="display: flex">flex</button><input id=b5 type=button value="flex" styl)html"
          u8R"html(e="display: flex"> <button id=a6 style="display: inline-grid">inline-grid</but)html"
          u8R"html(ton><input id=b6 type=button value="inline-grid" style="display: inline-grid">)html"
          u8R"html( <button id=a7 style="display: flow-root">flow-root</button><input id=b7 type=)html"
          u8R"html(button value="flow-root" style="display: flow-root">)html");
    }
    SECTION("floats and positioned boxes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<button id=a style="width: 120px"><span id=b style="float: left; width: 20px; height: 30px"></span>By it</button> <button id=c style="position: relative; width: 90px; height: 50px">In<span id=d style="position: absolute">st</span><span id=e style="position: absolute; right: 0; bottom: 0">ab</span></button>)html");
    }
    SECTION("in blocks")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<button id=a style="display: block">Block</button><input id=b type=button value=Block style="display: block; margin: 0 auto"><button id=c style="float: left">Float</button><button id=d style="display: block; width: 50%">Half</button><div id=e><button id=f style="display: block">In</button></div><button id=g style="position: absolute; left: 200px">Abs</button>)html");
    }
    SECTION("displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(x <button id=a style="display: inline">inline</button> <button id=b style="display: inline-flex">a<span id=c>b</span></button> <button id=d style="display: inline-grid">a<span id=e>b</span></button> <button id=f style="display: table">table</button> <button id=g style="display: list-item">item</button> <input id=h type=button value=flex style="display: flex"> <input id=i type=button value=grid style="display: inline-grid">)html");
    }
    SECTION("items")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; height: 60px"><button id=b>Item</button><button id=c style="flex: 1">Grown</button><input id=d type=button value="Aligned" style="align-self: center"></div><div id=e style="display: grid; grid-template-columns: 100px 100px; grid-auto-rows: 50px"><button id=f>Item</button><input id=g type=button value="Item"></div><div id=h style="display: inline-flex; align-items: baseline; font-size: 30px">x<button id=i>Base</button></div>)html");
    }
    SECTION("vertical")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="writing-mode: vertical-rl; height: 200px">text <button id=b>Upright</button> <button id=c style="width: 60px; height: 90px">Mid</button> <input id=d type=button value=in></div><p>text <button id=e style="writing-mode: vertical-lr">orth</button> <button id=f style="writing-mode: horizontal-tb; direction: rtl; width: 90px">rtl</button>)html");
    }
    SECTION("containment and overflow")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <button id=a style="contain: layout">Lay</button> <button id=b style="contain: size; width: 50px">Size</button> <button id=c style="overflow: hidden; height: 12px">Hid</button> <button id=d style="overflow: scroll; width: 60px; height: 60px">Scroll and more words</button> <input id=e type=button value="Hidden" style="overflow: hidden; width: 30px"> <button id=f style="content-visibility: hidden">None</button>)html");
    }
    SECTION("line heights and trimming")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <button id=a style="line-height: 50px">Tall</button> <button id=b style="text-box: trim-both cap alphabetic; line-height: 40px">Trim</button> <button id=c style="vertical-align: middle; font-size: 24px">Middle</button> <button id=d style="vertical-align: top">Top</button> <button id=e style="padding: 11.5px 3.25px; margin: 2.5px"></button>)html");
    }
    SECTION("shrink to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="float: left; border: 1px solid"><button id=b>Some words</button></div><div id=c style="float: left; width: min-content; border: 1px solid"><button id=d>Some words</button><input id=e type=button value="Some words"></div><table id=f><tr><td id=g><button id=h style="width: 100%">Cell</button></td></tr></table>)html");
    }
    SECTION("nested controls")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<button id=a><input id=b size=4 value=in></button> <button id=c><span id=d style="display: inline-block; height: 30px; width: 10px"></span></button> <button id=e><table id=f><tr><td id=g>1</td></tr></table></button>)html");
    }
    SECTION("first letters and lines")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<style>.l::first-letter { font-size: 30px } .f::first-line { font-size: 24px } .n::before { content: "[" } .n::after { content: "]" }</style><button id=a class=l>Letter</button> <input id=b class=l type=button value=Letter> <button id=c class=f style="width: 60px">first line and more</button> <div id=d class=l><button id=e>Not</button> this</div> <button id=f class=n>gen</button> <input id=g class=n type=button value=gen> <div id=h class=f><button id=i>In</button> line</div>)html");
    }
  }

  TEST_CASE("BlockLayout: checkboxes and radio buttons match the render tree",
            "[Layout][BlockLayout][html-checkables]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("inline")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <input id=a type=checkbox> <input id=b type=radio checked> more)html");
    }
    SECTION("sized")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <input id=a type=checkbox style="width: 30px; height: 40px"> <input id=b )html"
          u8R"html(type=radio style="width: 20.5px; height: 20.7px; margin: 1.3px 5px"> <input id)html"
          u8R"html(=c type=checkbox style="padding: 5px; border: 3px solid"> <input id=d type=rad)html"
          u8R"html(io style="zoom: 2"> <input id=e type=checkbox style="min-height: 25px">)html");
    }
    SECTION("aligned")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <input id=a type=checkbox style="vertical-align: middle"> <input id=b typ)html"
          u8R"html(e=radio style="vertical-align: top"> <input id=c type=checkbox style="vertical)html"
          u8R"html(-align: 5px; margin: 0"> <span id=d style="display: inline-block"><input id=e )html"
          u8R"html(type=checkbox style="display: block"></span>)html");
    }
    SECTION("without an appearance")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <input id=a type=checkbox style="appearance: none"> <input id=b type=radi)html"
          u8R"html(o style="appearance: none; width: 20px; height: 20px; border: 1px solid"> <inp)html"
          u8R"html(ut id=c type=checkbox style="appearance: none; display: inline-flex; width: 15)html"
          u8R"html(px; height: 15px">)html");
    }
    SECTION("in context")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a type=checkbox style="display: block"><input id=b type=radio style=)html"
          u8R"html("float: left">by <div id=c style="display: flex"><input id=d type=checkbox><la)html"
          u8R"html(bel id=e>Label</label></div><div id=f style="display: flex; align-items: basel)html"
          u8R"html(ine"><input id=g type=radio>text</div><div id=h style="display: grid"><input i)html"
          u8R"html(d=i type=checkbox></div><input id=j type=checkbox style="position: absolute; l)html"
          u8R"html(eft: 90px">)html");
    }
    SECTION("in vertical text")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="writing-mode: vertical-rl; height: 90px">text <input id=b typ)html"
          u8R"html(e=checkbox> <input id=c type=radio style="width: 20px"></div>)html");
    }
  }

  TEST_CASE("BlockLayout: a checkbox without an appearance sits on its text's baseline",
            "[Layout][BlockLayout][html-checkables]")
  {
    // The render tree puts its bottom margin edge there.
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
      input { appearance: none; margin: 0 0 9px; font: inherit }
      input::before { content: "text" }
      span { display: inline-block }
      </style><div id=a><input id=b type=checkbox><span id=c>text</span></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto *checkbox = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"b"));
    REQUIRE(checkbox);
    REQUIRE(checkbox->Lines.size() == 1u);
    const auto *text = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"c"));
    REQUIRE(text);
    CHECK(checkbox->BorderBoxRect.Y().ToFloat() == text->BorderBoxRect.Y().ToFloat());
  }

  TEST_CASE("BlockLayout: drop-down menus match the render tree", "[Layout][BlockLayout][html-menu-lists]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("menus")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a><option>One<option selected>Second option<option>3</select> )html"
          u8R"html(<select id=b><option>x</select> <select id=c></select> <select id=d><option></)html"
          u8R"html(select> <select id=e><optgroup label=Group><option>In a group</optgroup></sele)html"
          u8R"html(ct> <select id=f disabled><option>  spaces  </select>)html");
    }
    SECTION("sized")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a style="width: 60px"><option>One<option selected>Second optio)html"
          u8R"html(n<option>3</select> <select id=b style="height: 50px"><option>One<option selec)html"
          u8R"html(ted>Second option<option>3</select> <select id=c style="height: 10px"><option>)html"
          u8R"html(One<option selected>Second option<option>3</select> <select id=d style="paddin)html"
          u8R"html(g: 5px 9px; border-width: 4px"><option>One<option selected>Second option<optio)html"
          u8R"html(n>3</select> <select id=e style="font-size: 24px"><option>One<option selected>)html"
          u8R"html(Second option<option>3</select> <select id=f style="zoom: 2"><option>z</select)html"
          u8R"html(> <select id=g style="min-width: 150px; max-height: 15px"><option>m</select>)html");
    }
    SECTION("option text")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<select id=a style="text-transform: uppercase"><option>One<option selected>Sec)html"
          u8R"html(ond option<option>3</select> <select id=b><option label="A longer label">x</se)html"
          u8R"html(lect> <select id=c><option>wide wide wide wide wide wide wide wide wide wide w)html"
          u8R"html(ide wide </select> <select id=d style="field-sizing: content"><option>long lon)html"
          u8R"html(g long<option selected>s</select> <select id=e style="field-sizing: content"><)html"
          u8R"html(/select> <select id=f style="letter-spacing: 3px"><option>One<option selected>)html"
          u8R"html(Second option<option>3</select>)html");
    }
    SECTION("without an appearance")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a style="appearance: none"><option>One<option selected>Second )html"
          u8R"html(option<option>3</select> <select id=b style="appearance: none; border: 0"></se)html"
          u8R"html(lect> <select id=c style="background: #cde"><option>One<option selected>Second)html"
          u8R"html( option<option>3</select> <select id=d style="align-items: start; height: 50px)html"
          u8R"html("><option>One<option selected>Second option<option>3</select> <select id=e sty)html"
          u8R"html(le="align-items: end; height: 50px"><option>One<option selected>Second option<)html"
          u8R"html(option>3</select> <select id=f style="appearance: none; display: inline"><opti)html"
          u8R"html(on>One<option selected>Second option<option>3</select>)html");
    }
    SECTION("directions")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<select id=a dir=rtl><option>One<option selected>Second option<option>3</selec)html"
          u8R"html(t> <select id=b style="width: 200px"><option dir=rtl>One (1)</select> <select )html"
          u8R"html(id=c dir=rtl style="width: 200px"><option dir=ltr>One (1)</select> <select id=)html"
          u8R"html(d style="width: 200px"><option style="unicode-bidi: bidi-override; direction: )html"
          u8R"html(rtl">abc</select>)html");
    }
    SECTION("in blocks")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<select id=a style="display: block"><option>One<option selected>Second option<)html"
          u8R"html(option>3</select><select id=b style="float: right"><option>One<option selected)html"
          u8R"html(>Second option<option>3</select><div id=c><select id=d style="display: block; )html"
          u8R"html(width: 50%"><option>One<option selected>Second option<option>3</select></div><)html"
          u8R"html(span id=e style="display: inline-block"><select id=f style="display: block"><o)html"
          u8R"html(ption>One<option selected>Second option<option>3</select></span> text <select )html"
          u8R"html(id=g style="position: absolute; right: 0"><option>One<option selected>Second o)html"
          u8R"html(ption<option>3</select>)html");
    }
    SECTION("items")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; height: 50px"><select id=b><option>One<option )html"
          u8R"html(selected>Second option<option>3</select><select id=c style="flex: 1"><option>O)html"
          u8R"html(ne<option selected>Second option<option>3</select></div><div id=x0 style="disp)html"
          u8R"html(lay: flex; align-items: baseline; font-size: 30px">x<select id=y0><option>One<)html"
          u8R"html(option selected>Second option<option>3</select><select id=z0></select></div><d)html"
          u8R"html(iv id=x1 style="display: flex; align-items: last baseline; font-size: 30px">x<)html"
          u8R"html(select id=y1><option>One<option selected>Second option<option>3</select><selec)html"
          u8R"html(t id=z1></select></div><div id=g style="display: grid; grid-template-columns: )html"
          u8R"html(90px 1fr"><select id=h><option>One<option selected>Second option<option>3</sel)html"
          u8R"html(ect><select id=i><option>One<option selected>Second option<option>3</select></)html"
          u8R"html(div>)html");
    }
    SECTION("shrink to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=x0 style="float: left; width: auto; border: 1px solid"><select id=y0 s)html"
          u8R"html(tyle="width: auto"><option>One<option selected>Second option<option>3</select>)html"
          u8R"html(</div><div id=x1 style="float: left; width: min-content; border: 1px solid"><s)html"
          u8R"html(elect id=y1 style="width: auto"><option>One<option selected>Second option<opti)html"
          u8R"html(on>3</select></div><div id=x2 style="float: left; width: min-content; border: )html"
          u8R"html(1px solid"><select id=y2 style="width: 50%"><option>One<option selected>Second)html"
          u8R"html( option<option>3</select></div><div id=x3 style="float: left; width: min-conte)html"
          u8R"html(nt; border: 1px solid"><select id=y3 style="width: calc(20px + 10%)"><option>O)html"
          u8R"html(ne<option selected>Second option<option>3</select></div><div id=x4 style="floa)html"
          u8R"html(t: left; width: auto; border: 1px solid"><select id=y4 style="width: 50%"><opt)html"
          u8R"html(ion>One<option selected>Second option<option>3</select></div>)html");
    }
    SECTION("containment")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a style="contain: size"><option>One<option selected>Second opt)html"
          u8R"html(ion<option>3</select> <select id=b style="contain: inline-size"><option>One<op)html"
          u8R"html(tion selected>Second option<option>3</select> <select id=c style="contain: siz)html"
          u8R"html(e; contain-intrinsic-size: 90px 40px"><option>One<option selected>Second optio)html"
          u8R"html(n<option>3</select> <select id=d style="contain: layout"><option>One<option se)html"
          u8R"html(lected>Second option<option>3</select>)html"
          u8R"html( <select id=e style="contain: layout; height: 30.6px"><option>1</select>)html");
    }
    SECTION("first lines and letters")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<style>.l::first-letter { font-size: 30px } .f::first-line { font-size: 24px })html"
          u8R"html( .g::before { content: "x" }</style><select id=a class="l f g"><option>One<opt)html"
          u8R"html(ion selected>Second option<option>3</select> <div id=b class=l><select id=c><o)html"
          u8R"html(ption>One<option selected>Second option<option>3</select> after</div><div id=d)html"
          u8R"html( class=f><select id=e><option>One<option selected>Second option<option>3</sele)html"
          u8R"html(ct> after</div>)html");
    }
    SECTION("vertical text")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="writing-mode: vertical-rl; height: 200px">text <select id=b><)html"
          u8R"html(option>One<option selected>Second option<option>3</select></div>)html");
    }
    SECTION("options outside a menu")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a>x<option>One</option><optgroup label=G><option>Two</option></optgrou)html"
          u8R"html(p>y</div>)html");
    }
    SECTION("base appearance")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a style="appearance: base-select"><option>One<option selected>)html"
          u8R"html(Second option<option>3</select> <select id=b style="appearance: base-select; w)html"
          u8R"html(idth: 200px"><button><b id=c>Own</b> content</button><option>One<option select)html"
          u8R"html(ed>Second option<option>3</select>)html");
    }
    SECTION("picker icons")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<style>select { appearance: base-select } #b::picker-icon { content: "a" "b"; )html"
          u8R"html(font-size: 30px } #c::picker-icon { content: none } #d::picker-icon { display:)html"
          u8R"html( none } #e::after { content: "z" } #f::picker-icon { content: "i"; border: 2px)html"
          u8R"html( solid; padding: 3px }</style><select id=b><option>One<option selected>Second )html"
          u8R"html(option<option>3</select> <select id=c><option>One<option selected>Second optio)html"
          u8R"html(n<option>3</select> <select id=d><option>One<option selected>Second option<opt)html"
          u8R"html(ion>3</select> <select id=e><option>One<option selected>Second option<option>3)html"
          u8R"html(</select> <select id=f style="display: block"><option>One<option selected>Seco)html"
          u8R"html(nd option<option>3</select>)html");
    }
    SECTION("checkmarks")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<style>select, select::picker(select) { appearance: base-select } select::pick)html"
          u8R"html(er(select) { display: block; position: static }</style><select id=a><option>On)html"
          u8R"html(e<option selected>Second option<option>3<optgroup label=G><option id=o>4</optg)html"
          u8R"html(roup></select>)html");
    }
  }

  TEST_CASE("BlockLayout: the client says how menus align their options",
            "[Layout][BlockLayout][html-menu-lists]")
  {
    for (auto isNatural : {false, true})
    {
      krys::web::tests::EditorFixture fixture(
        u8R"html(<style>select { width: 200px; font: 16px/20px "Liberation Sans" }</style><sele)html"
        u8R"html(ct><option>abc (1)</select> <select><option dir=rtl>abc (1)</select> <select><)html"
        u8R"html(option>&#x5d0;&#x5d1;&#x5d2; (1)</select> <select dir=rtl><option>abc (1)</sel)html"
        u8R"html(ect> <select dir=rtl><option dir=rtl>abc (1)</select> <select dir=rtl><option>)html"
        u8R"html(&#x5d0;&#x5d1;&#x5d2; (1)</select> )html",
        CreateUnique<BlockLayoutMenuClient>(isNatural));
      fixture.Document->View()->Resize({800, 600});
      CheckDocumentLayoutMatchesRenderTree(*fixture.Document);
    }
  }

  TEST_CASE("BlockLayout: list boxes match the render tree", "[Layout][BlockLayout][html-list-boxes]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("list boxes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a multiple><option>One<option selected>Second option<option>3<)html"
          u8R"html(optgroup label="A group of options"><option>In it<option disabled>Off</optgrou)html"
          u8R"html(p><option>Six</select> <select id=b size=2><option>One<option selected>Second )html"
          u8R"html(option<option>3<optgroup label="A group of options"><option>In it<option disab)html"
          u8R"html(led>Off</optgroup><option>Six</select> <select id=c size=8><option>One<option )html"
          u8R"html(selected>Second option<option>3<optgroup label="A group of options"><option>In)html"
          u8R"html( it<option disabled>Off</optgroup><option>Six</select> <select id=d multiple><)html"
          u8R"html(/select> <select id=e multiple size=1><option>One<option selected>Second optio)html"
          u8R"html(n<option>3</select> after)html");
    }
    SECTION("list box sizes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a multiple style="width: 60px"><option>One<option selected>Sec)html"
          u8R"html(ond option<option>3<optgroup label="A group of options"><option>In it<option d)html"
          u8R"html(isabled>Off</optgroup><option>Six</select> <select id=b multiple style="height)html"
          u8R"html(: 50.5px"><option>One<option selected>Second option<option>3<optgroup label="A)html"
          u8R"html( group of options"><option>In it<option disabled>Off</optgroup><option>Six</se)html"
          u8R"html(lect> <select id=c multiple style="padding: 5px 9px 7px; border-width: 4px; ma)html"
          u8R"html(rgin: 3px 0 4.5px"><option>One<option selected>Second option<option>3<optgroup)html"
          u8R"html( label="A group of options"><option>In it<option disabled>Off</optgroup><optio)html"
          u8R"html(n>Six</select> <select id=d multiple style="font-size: 24px"><option>One<optio)html"
          u8R"html(n selected>Second option<option>3</select> <select id=e multiple style="zoom: )html"
          u8R"html(2"><option>z</select> <select id=f multiple style="box-sizing: content-box; wi)html"
          u8R"html(dth: 50px; height: 40px"></select> <select id=g multiple style="min-width: 150)html"
          u8R"html(px; max-height: 25px"><option>m</select>)html");
    }
    SECTION("list box text")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<select id=a multiple style="text-transform: uppercase"><option>One<option sel)html"
          u8R"html(ected>Second option<option>3<optgroup label="A group of options"><option>In it)html"
          u8R"html(<option disabled>Off</optgroup><option>Six</select> <select id=b multiple><opt)html"
          u8R"html(ion label="A longer label">x</select> <select id=c multiple style="field-sizin)html"
          u8R"html(g: content"><option>One<option selected>Second option<option>3<optgroup label=)html"
          u8R"html("A group of options"><option>In it<option disabled>Off</optgroup><option>Six</)html"
          u8R"html(select> <select id=d multiple style="field-sizing: content; width: 30%"><optio)html"
          u8R"html(n>One<option selected>Second option<option>3</select> <select id=e multiple st)html"
          u8R"html(yle="letter-spacing: 3px"><option>One<option selected>Second option<option>3</)html"
          u8R"html(select> <select id=f multiple dir=rtl><option>One<option selected>Second optio)html"
          u8R"html(n<option>3<optgroup label="A group of options"><option>In it<option disabled>O)html"
          u8R"html(ff</optgroup><option>Six</select>)html");
    }
    SECTION("list box styles")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a multiple style="appearance: none"><option>One<option selecte)html"
          u8R"html(d>Second option<option>3<optgroup label="A group of options"><option>In it<opt)html"
          u8R"html(ion disabled>Off</optgroup><option>Six</select> <select id=b multiple style="d)html"
          u8R"html(isplay: inline"><option>One<option selected>Second option<option>3</select> <s)html"
          u8R"html(elect id=c multiple style="scrollbar-width: thin"><option>One<option selected>)html"
          u8R"html(Second option<option>3</select> <select id=d multiple style="scrollbar-width: )html"
          u8R"html(none"><option>One<option selected>Second option<option>3</select> <select id=e)html"
          u8R"html( multiple style="display: inline-flex"><option>One<option selected>Second opti)html"
          u8R"html(on<option>3</select>)html");
    }
    SECTION("list boxes in blocks")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<select id=a multiple style="display: block"><option>One<option selected>Secon)html"
          u8R"html(d option<option>3</select><select id=b multiple style="float: right"><option>O)html"
          u8R"html(ne<option selected>Second option<option>3</select><div id=c><select id=d multi)html"
          u8R"html(ple style="display: block; width: 50%"><option>One<option selected>Second opti)html"
          u8R"html(on<option>3</select></div><span id=e style="display: inline-block"><select id=)html"
          u8R"html(f multiple style="display: block"><option>One<option selected>Second option<op)html"
          u8R"html(tion>3</select></span> text <select id=g multiple style="position: absolute; r)html"
          u8R"html(ight: 0"><option>One<option selected>Second option<option>3</select>)html");
    }
    SECTION("list box items")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; height: 50px"><select id=b multiple><option>On)html"
          u8R"html(e<option selected>Second option<option>3</select><select id=c multiple style=")html"
          u8R"html(flex: 1"><option>One<option selected>Second option<option>3</select></div><div)html"
          u8R"html( id=x0 style="display: flex; align-items: baseline; font-size: 30px">x<select )html"
          u8R"html(id=y0 multiple><option>One<option selected>Second option<option>3</select></di)html"
          u8R"html(v><div id=x1 style="display: flex; align-items: last baseline; font-size: 30px)html"
          u8R"html(">x<select id=y1 multiple><option>One<option selected>Second option<option>3</)html"
          u8R"html(select></div><div id=x2 style="display: flex; align-items: center; font-size: )html"
          u8R"html(30px">x<select id=y2 multiple><option>One<option selected>Second option<option)html"
          u8R"html(>3</select></div><div id=g style="display: grid; grid-template-columns: 90px 1)html"
          u8R"html(fr"><select id=h multiple><option>One<option selected>Second option<option>3</)html"
          u8R"html(select><select id=i multiple><option>One<option selected>Second option<option>)html"
          u8R"html(3</select></div>)html");
    }
    SECTION("list boxes shrunk to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=x0 style="float: left; width: auto; border: 1px solid"><select id=y0 m)html"
          u8R"html(ultiple style="width: auto"><option>One<option selected>Second option<option>3)html"
          u8R"html(</select></div><div id=x1 style="float: left; width: min-content; border: 1px )html"
          u8R"html(solid"><select id=y1 multiple style="width: auto"><option>One<option selected>)html"
          u8R"html(Second option<option>3</select></div><div id=x2 style="float: left; width: min)html"
          u8R"html(-content; border: 1px solid"><select id=y2 multiple style="width: calc(60px + )html"
          u8R"html(10%)"><option>One<option selected>Second option<option>3</select></div><div id)html"
          u8R"html(=x3 style="float: left; width: auto; border: 1px solid"><select id=y3 multiple)html"
          u8R"html( style="width: 50%"><option>One<option selected>Second option<option>3</select)html"
          u8R"html(></div>)html");
    }
    SECTION("contained list boxes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a multiple style="contain: size"><option>One<option selected>S)html"
          u8R"html(econd option<option>3</select> <select id=b multiple style="contain: inline-si)html"
          u8R"html(ze"><option>One<option selected>Second option<option>3</select> <select id=c m)html"
          u8R"html(ultiple style="contain: size; contain-intrinsic-size: 90px 40px"><option>One<o)html"
          u8R"html(ption selected>Second option<option>3</select> <select id=d multiple style="co)html"
          u8R"html(ntain: layout"><option>One<option selected>Second option<option>3</select>)html");
    }
    SECTION("overflow around list boxes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="overflow: auto; width: 200px; height: 90px"><select id=b size)html"
          u8R"html(=2><option>One<option selected>Second option<option>3<optgroup label="A group )html"
          u8R"html(of options"><option>In it<option disabled>Off</optgroup><option>Six<option>One)html"
          u8R"html(<option selected>Second option<option>3<optgroup label="A group of options"><o)html"
          u8R"html(ption>In it<option disabled>Off</optgroup><option>Six<option>One<option select)html"
          u8R"html(ed>Second option<option>3<optgroup label="A group of options"><option>In it<op)html"
          u8R"html(tion disabled>Off</optgroup><option>Six</select></div><div id=c style="overflo)html"
          u8R"html(w: auto; width: 60px; height: 40px"><select id=d size=5><option>One<option sel)html"
          u8R"html(ected>Second option<option>3<optgroup label="A group of options"><option>In it)html"
          u8R"html(<option disabled>Off</optgroup><option>Six</select></div>)html");
    }
  }

  TEST_CASE("BlockLayout: ranges match the render tree", "[Layout][BlockLayout][html-ranges]")
  {
    SECTION("ranges")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <input id=a type=range> <input id=b type=range value=0> <input id=)html"
        u8R"html(c type=range value=100> <input id=d type=range min=10 max=20 value=12.3 step=a)html"
        u8R"html(ny> <input id=e type=range value=30 style="width: 77.5px"> <input id=f type=ra)html"
        u8R"html(nge min=5 max=5> text)html");
    }
    SECTION("range displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=range style="display: block" value=20><input id=b type)html"
        u8R"html(=range style="display: grid" value=20><input id=c type=range style="display: i)html"
        u8R"html(nline"><input id=d type=range style="float: right"><input id=e type=range styl)html"
        u8R"html(e="position: absolute; right: 10px; top: 200px"><input id=f type=range style=")html"
        u8R"html(display: flex; flex-direction: column; height: 60px; width: 90px">)html");
    }
    SECTION("range sizes")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=range style="height: 10px"><input id=b type=range styl)html"
        u8R"html(e="height: 50px; border: 2px solid; padding: 3px 7px; margin: 5px 6px 9px"><in)html"
        u8R"html(put id=c type=range style="width: 12px"><input id=d type=range style="width: 1)html"
        u8R"html(00%; max-width: 200px"><input id=e type=range style="min-height: 44px; box-siz)html"
        u8R"html(ing: border-box; padding: 4px"><input id=f type=range style="zoom: 1.5" value=)html"
        u8R"html(25>)html");
    }
    SECTION("ranges shrunk to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div id=a style="float: left; border: 1px solid"><input id=b type=range)html"
        u8R"html(></div><div id=c style="float: left; width: min-content; border: 1px solid"><i)html"
        u8R"html(nput id=d type=range style="width: 50%"></div><div id=e style="float: left; wi)html"
        u8R"html(dth: min-content; border: 1px solid"><input id=f type=range style="width: calc)html"
        u8R"html((20px + 10%)"></div><div id=i style="float: left"><input id=j type=range style="contain: inline-size; contain-intrinsic)html"
        u8R"html(-width: 50px"></div>)html");
    }
    SECTION("range directions")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=range dir=rtl value=20> <input id=b type=range value=2)html"
        u8R"html(0 style="writing-mode: vertical-lr"> <input id=c type=range value=20 style="wr)html"
        u8R"html(iting-mode: vertical-rl; direction: rtl"> <input id=d type=range value=20 styl)html"
        u8R"html(e="writing-mode: sideways-lr"> <input id=e type=range value=20 style="writing-)html"
        u8R"html(mode: vertical-lr; width: 40px; height: 90px">)html");
    }
    SECTION("range ticks")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><datalist id=ticks><option value=0><option value=30><option value=100><)html"
        u8R"html(/datalist><input id=a type=range list=ticks> <input id=b type=range list=ticks)html"
        u8R"html( style="height: 14px"> <input id=c type=range list=ticks style="zoom: 2; paddi)html"
        u8R"html(ng: 3px"> <input id=d type=range list=ticks style="appearance: none"> <input i)html"
        u8R"html(d=e type=range list=ticks style="writing-mode: vertical-lr"> <input id=f type=)html"
        u8R"html(range list=ticks style="max-height: 25px"> <input id=g type=range list=none>)html");
    }
    SECTION("ranges without an appearance")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=range style="appearance: none" value=40> <input id=b t)html"
        u8R"html(ype=range style="appearance: none; height: 50px; width: 90px" list=ticks value)html"
        u8R"html(=40><datalist id=ticks><option value=0><option value=30><option value=100></da)html"
        u8R"html(talist>)html");
    }
    SECTION("range baselines")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <input id=a type=range style="contain: layout; margin-bottom: 9px")html"
        u8R"html(> text)html");
    }
    SECTION("range items")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div id=a style="display: flex; height: 50px; width: 300px"><input id=b)html"
        u8R"html( type=range value=10><input id=c type=range style="flex: 1" value=10><span>tex)html"
        u8R"html(t</span></div><div id=d style="display: flex; align-items: baseline"><input id)html"
        u8R"html(=e type=range><span>text</span></div><div id=f style="display: grid; width: 20)html"
        u8R"html(0px"><input id=g type=range value=60></div><table><tr><td id=h style="vertical)html"
        u8R"html(-align: baseline; font-size: 40px; line-height: 50px">x<td id=i style="vertica)html"
        u8R"html(l-align: baseline"><input id=j type=range></table>)html");
    }
  }

  TEST_CASE("BlockLayout: progress bars match the render tree", "[Layout][BlockLayout][html-progress-bars]")
  {
    SECTION("progress bars")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <progress id=a value=1 max=4></progress> <progress id=b></progress)html"
        u8R"html(> <progress id=c value=0.5 style="height: 40px; width: 70px"></progress> <prog)html"
        u8R"html(ress id=d value=0 style="border: 5px solid; padding: 3px; margin: 4px"></progr)html"
        u8R"html(ess> text)html");
    }
    SECTION("progress bar displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><progress id=a style="display: block"></progress><progress id=b style=")html"
        u8R"html(display: flex"></progress><progress id=c style="display: inline"></progress><p)html"
        u8R"html(rogress id=d style="float: left"></progress><progress id=e style="position: ab)html"
        u8R"html(solute; top: 100px; bottom: 100px; left: 4px"></progress><progress id=f style=)html"
        u8R"html("display: none"></progress><progress id=g style="min-height: 30px; zoom: 2"></)html"
        u8R"html(progress><progress id=h style="overflow: hidden"></progress>)html");
    }
    SECTION("progress bars without an appearance")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><progress id=a value=1 max=4 style="appearance: none"></progress> <prog)html"
        u8R"html(ress id=b style="appearance: none; height: 30px; border: 1px solid; padding: 2)html"
        u8R"html(px"></progress> <progress id=c value=1 style="appearance: none; display: block)html"
        u8R"html("></progress><progress id=d dir=rtl value=0.3 style="appearance: none"></progr)html"
        u8R"html(ess>)html");
    }
    SECTION("bordered progress bars")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <progress id=a style="appearance: auto; border: 5px solid; padding)html"
        u8R"html(: 3px; margin: 4px"></progress> <progress id=b style="appearance: auto; border)html"
        u8R"html(: 1px solid; width: 60px"></progress> <progress id=c style="appearance: auto; )html"
        u8R"html(border: 1px solid; box-sizing: content-box"></progress><div style="display: fl)html"
        u8R"html(ex; height: 40px"><progress id=d style="appearance: auto; border: 4px solid"><)html"
        u8R"html(/progress></div>)html");
    }
    SECTION("progress bar items")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div id=a style="display: flex; height: 50px; width: 300px"><progress i)html"
        u8R"html(d=b></progress><progress id=c style="flex: 1; align-self: center"></progress><)html"
        u8R"html(/div><div id=d style="display: flex; flex-direction: column; height: 60px"><pr)html"
        u8R"html(ogress id=e style="flex: 1"></progress><progress id=f></progress></div><div id)html"
        u8R"html(=g style="display: grid; grid: 30px / 90px"><progress id=h style="width: auto")html"
        u8R"html(></progress></div><div id=i style="float: left; width: min-content"><progress )html"
        u8R"html(id=j style="width: 50%"></progress></div>)html");
    }
  }

  TEST_CASE("BlockLayout: a themed progress bar is a block with no boxes in it",
            "[Layout][BlockLayout][html-progress-bars]")
  {
    ResolverFixture fixture {u8"<progress id=bar style='display: inline'></progress>"};
    (void)fixture.Document->UpdateLayout();
    // Its parts can have styles without showing.
    const auto *inner = DynamicDowncast<Element>(*fixture.ById(u8"bar").UserAgentShadowRoot()->FirstChild());
    REQUIRE(inner);
    (void)const_cast<Element *>(inner)->ComputedStyle({});
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto &body = fragments.Children[0].Children[0];
    REQUIRE(body.Children.size() == 1);
    const auto &bar = Downcast<ElementBox>(*body.Children[0].GeneratingBox);
    CHECK(bar.IsInlineBlockBox());
    CHECK_FALSE(bar.HasChild());
  }

  TEST_CASE("BlockLayout: a progress bar's scrollbars don't move it",
            "[Layout][BlockLayout][html-progress-bars]")
  {
    // The render tree puts one that always has scrollbars, which don't fit in the bar, below the line.
    ResolverFixture fixture {AhemDocument(u8"body { margin: 0 } progress { vertical-align: baseline }",
                                          u8"x<progress style='overflow: scroll'></progress>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto &body = fragments.Children[0].Children[0];
    CHECK(BlockLayoutRectText(body.Children[0].BorderBoxRect) == u8"(10,2) 100x6");
  }

  TEST_CASE("BlockLayout: meters match the render tree", "[Layout][BlockLayout][html-meters]")
  {
    SECTION("meters")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <meter id=a value=0.6></meter> <meter id=b min=1 max=5 value=2 low)html"
        u8R"html(=3 high=4 optimum=5></meter> <meter id=c value=0 style="width: 70.5px; height:)html"
        u8R"html( 21px; border: 2px solid; padding: 3px"></meter> <meter id=d dir=rtl value=0.2)html"
        u8R"html(5></meter> <meter id=e value=1 style="appearance: none"></meter> text)html");
    }
    SECTION("meter displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><meter id=a value=0.6 style="display: block"></meter><meter id=b value=)html"
        u8R"html(0.6 style="display: flex"></meter><meter id=c value=0.6 style="display: inline)html"
        u8R"html("></meter><meter id=d value=0.6 style="float: left; height: auto; width: auto")html"
        u8R"html(></meter><div style="display: flex; height: 40px"><meter id=e value=0.6 style=)html"
        u8R"html("height: auto"></meter></div><meter id=f value=0.6 style="overflow: hidden"></)html"
        u8R"html(meter>)html");
    }
  }

  TEST_CASE("BlockLayout: file inputs match the render tree", "[Layout][BlockLayout][html-file-inputs]")
  {
    SECTION("file inputs")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <input id=a type=file> text<br><input id=b type=file multiple styl)html"
        u8R"html(e="width: 200px; border: 2px solid; padding: 3px 7.5px"> <input id=c type=file)html"
        u8R"html( dir=rtl disabled>)html");
    }
    SECTION("file input buttons")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(#a::file-selector-button { margin: 3px 20px 5px 7px } #b::file-selector-button)html"
        u8R"html( { display: none } #c::file-selector-button { width: 330.4px; margin-right: 10)html"
        u8R"html(% } #d::file-selector-button { display: block; height: 40px } #e::file-selecto)html"
        u8R"html(r-button { float: right } #f::file-selector-button { font-size: 30px; padding:)html"
        u8R"html( 9px }</style>x <input id=a type=file> x<br>x <input id=b type=file> x<br>x <i)html"
        u8R"html(nput id=c type=file> x<br>x <input id=d type=file> x<br>x <input id=e type=fil)html"
        u8R"html(e> x<br>x <input id=f type=file> x)html");
    }
    SECTION("file input displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=file style="display: block"><input id=b type=file styl)html"
        u8R"html(e="display: flex"><input id=c type=file style="display: grid; height: 40px"><i)html"
        u8R"html(nput id=d type=file style="display: inline"><input id=e type=file style="float)html"
        u8R"html(: left"><input id=f type=file style="position: absolute; top: 200px">)html");
    }
    SECTION("file input sizes")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="width: 100px"><input id=a type=file style="width: 50%"></di)html"
        u8R"html(v><div style="float: left"><input id=b type=file style="width: 50%"></div><div)html"
        u8R"html( style="float: left"><input id=c type=file style="width: calc(50% + 40px)"></d)html"
        u8R"html(iv><input id=d type=file style="min-width: 400px; max-height: 10px"> x <input id=g type=file style="overflow: hidden; text-indent: 30px; zo)html"
        u8R"html(om: 1.5; font-size: 30px">)html");
    }
    SECTION("file input minimum widths")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(#a::file-selector-button { margin: 0 150px 0 9.5px }</style><div style="displa)html"
        u8R"html(y: inline-block"><input id=a type=file></div><div style="width: min-content"><)html"
        u8R"html(input id=b type=file style="width: 50%"></div><div style="width: min-content; )html"
        u8R"html(border: 1px solid">x<input id=c type=file style="width: calc(20% + 40px)"></di)html"
        u8R"html(v>)html");
    }
    SECTION("file input baselines")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(input { padding: 5px }</style>x <input id=a type=file style="overflow: hidden")html"
        u8R"html(> x<br>x <input id=b type=file style="height: 6px"> x<br>x <input id=c type=fi)html"
        u8R"html(le style="contain: layout"> x)html");
    }
    SECTION("file input items")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="display: flex; width: 200px; height: 50px"><input id=a type)html"
        u8R"html(=file><input id=b type=file style="align-self: center"></div><div style="displ)html"
        u8R"html(ay: grid; grid-template-columns: auto auto"><input id=c type=file><input id=d )html"
        u8R"html(type=file style="width: 100%"></div>)html");
    }
  }

  TEST_CASE("BlockLayout: colour inputs match the render tree", "[Layout][BlockLayout][html-colour-inputs]")
  {
    SECTION("colour inputs")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <input id=a type=color> text <input id=b type=color value="#ff8000)html"
        u8R"html(" style="width: 80.5px; height: 40px; padding: 3px; border: 3px solid"> text <)html"
        u8R"html(input id=c type=color style="appearance: none"> text <input id=d type=color di)html"
        u8R"html(r=rtl disabled>)html");
    }
    SECTION("colour input displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=color style="display: block"><input id=b type=color st)html"
        u8R"html(yle="display: flex"><input id=c type=color style="display: grid"><input id=d t)html"
        u8R"html(ype=color style="display: inline"><input id=e type=color style="float: left; w)html"
        u8R"html(idth: auto; height: auto"><div style="display: flex; height: 60px"><input id=f)html"
        u8R"html( type=color style="height: auto"></div><input id=g type=color style="contain: )html"
        u8R"html(layout; margin-bottom: 7px">x<input id=h type=color style="overflow: hidden">)html");
    }
  }

  TEST_CASE("BlockLayout: date and time inputs match the render tree",
            "[Layout][BlockLayout][html-date-inputs]")
  {
    SECTION("date and time inputs")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>x <input id=a type=date> x <input id=b type=date value=2026-12-22> x <i)html"
        u8R"html(nput id=c type=time value=13:45:06.789 step=0.001> x<br>x <input id=d type=dat)html"
        u8R"html(etime-local value=2026-12-22T09:30> x<br>x <input id=e type=month value=2026-1)html"
        u8R"html(2> x <input id=f type=week value=2026-W52> x)html");
    }
    SECTION("date input styles")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>x <input id=a type=date style="width: 200.5px; height: 50px; padding: 3)html"
        u8R"html(px; border: 4px solid"> x <input id=b type=date dir=rtl disabled> x<br><input )html"
        u8R"html(id=c type=time style="width: 40px"> x <input id=d type=date style="appearance:)html"
        u8R"html( none; font-size: 30px"> x <input id=e type=date style="contain: layout"> x)html");
    }
    SECTION("date input displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=date style="display: block"><input id=b type=date styl)html"
        u8R"html(e="display: flex"><input id=c type=date style="display: grid"><input id=d type)html"
        u8R"html(=date style="display: inline"><input id=e type=date style="float: left"><div s)html"
        u8R"html(tyle="display: flex; height: 60px"><input id=f type=date></div><div style="wid)html"
        u8R"html(th: 100px"><input id=g type=date style="width: 50%"></div>)html");
    }
  }

  TEST_CASE("BlockLayout: a slider is centred on a vertical line", "[Layout][BlockLayout][html-ranges]")
  {
    // Vertical lines align the centres of their boxes; the render tree stands a slider on its bottom edge
    // there, as on a horizontal line, which makes the line wider.
    for (auto style : {u8"", u8"writing-mode: vertical-lr"})
    {
      ResolverFixture fixture {AhemDocument(
        u8"body { margin: 0 } div { writing-mode: vertical-rl; height: 300px } input { margin: 0 }",
        utf8_string(u8"<div>x<input type=range style='") + style + u8"'></div>")};
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
      const auto &div = fragments.Children[0].Children[0].Children[0];
      CHECK(div.BorderBoxRect.Width() == 20_lu);
      CHECK(BlockLayoutRectText(div.Children[0].BorderBoxRect) == u8"(0,10) 20x129");
    }
  }

  TEST_CASE("BlockLayout: a field sized by its content fits its placeholder inside its padding",
            "[Layout][BlockLayout][html-text-fields]")
  {
    // The render tree makes it only as high as the placeholder, with its own borders and padding in that
    // (KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(::placeholder { font-size: 30px; line-height: 50px } #a, #b { field-sizing: content; )html"
      u8R"html(padding: 7px; border: 1px solid }</style><textarea id=a placeholder="tall"></textarea>)html"
      u8R"html(<input id=b placeholder="tall">)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    // The user agent style sheet gives an `input`'s placeholder a normal line height, 34px.
    for (auto [id, height] : {Pair {u8"a", 66.f}, Pair {u8"b", 50.f}})
    {
      const auto *field = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(id));
      REQUIRE(field);
      INFO("#" << Catch::Detail::stringify(utf8_string(id)));
      CHECK(field->BorderBoxRect.Height().ToFloat() == height);
      CHECK_FALSE(field->HasVerticalScrollbar);
    }
  }

  TEST_CASE("BlockLayout: a block-level text field's text adds no scrollable overflow",
            "[Layout][BlockLayout][html-text-fields]")
  {
    // A text field clips its text. The render tree clears its overflow only on a line, and as a block keeps
    // what it was before its text was centred (KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" }</style>)html"
      u8R"html(<div id=a style="overflow: auto; height: 26px"><input value="x" style="display: block; )html"
      u8R"html(height: 3px; margin-top: 18px; padding: 1px; border: 1px solid"></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto *scroller = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"a"));
    REQUIRE(scroller);
    CHECK_FALSE(scroller->HasVerticalScrollbar);
    CHECK(scroller->ScrollableOverflow.Height() == LayoutUnit(26));
  }

  TEST_CASE("BlockLayout: fieldsets laid out as in Chrome match the render tree",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    // The layouts tests/Rendering/RenderFieldset.cpp has Chrome's measurements for.
    struct Case
    {
      const char8_t *Name;
      const char8_t *Style;
      const char8_t *Body;
    };

    auto testCase = GENERATE(values<Case>({
      {u8"no legend", u8"", u8"<div id=c></div>"},
      {u8"basic", u8"", u8"<legend id=l></legend><div id=c></div>"},
      {u8"short legend", u8"legend{height:4px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"thin border", u8"fieldset{border-width:2px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"padding", u8"fieldset{padding:7px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"text-align center", u8"legend{text-align:center}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"text-align right", u8"legend{text-align:right}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"margin-left auto", u8"legend{margin-left:auto}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"margin auto", u8"legend{margin-inline:auto}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"margin-left 15", u8"legend{margin-left:15px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"align center", u8"", u8"<legend id=l align=center></legend><div id=c></div>"},
      {u8"align right", u8"", u8"<legend id=l align=right></legend><div id=c></div>"},
      {u8"justify-self center", u8"legend{justify-self:center}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"justify-self end", u8"legend{justify-self:end}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"rtl", u8"fieldset{direction:rtl}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"rtl margin-right 15", u8"fieldset{direction:rtl}legend{margin-right:15px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"margin-bottom", u8"legend{margin-bottom:9px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"margin-top", u8"legend{margin-top:9px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"margin-top short", u8"legend{margin-top:3px;height:4px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"height content-box", u8"fieldset{height:100px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"height border-box", u8"fieldset{height:100px;box-sizing:border-box}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"min-height", u8"fieldset{min-height:100px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"floated legend", u8"legend{float:left}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"abspos legend", u8"legend{position:absolute}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"relative legend", u8"legend{position:relative;left:5px;top:5px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"second legend", u8"", u8"<legend id=l></legend><legend id=m></legend><div id=c></div>"},
      {u8"legend not first", u8"", u8"<div id=c></div><legend id=l></legend>"},
      {u8"wide legend", u8"legend{width:400px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"shrink to legend", u8"fieldset{width:auto;display:inline-block}legend{width:400px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"shrink to content", u8"fieldset{width:auto;display:inline-block}#c{width:80px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"auto width legend", u8"legend{width:auto}",
       u8"<legend id=l><div style='width:70px;height:20px'></div></legend><div id=c></div>"},
      {u8"min-content", u8"fieldset{width:10px}legend{width:auto}",
       u8"<legend id=l><div style='width:70px;height:20px'></div></legend><div id=c></div>"},
      {u8"vertical-rl",
       u8"fieldset{writing-mode:vertical-rl;height:200px;width:auto}#c{height:auto;width:30px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"vertical-lr",
       u8"fieldset{writing-mode:vertical-lr;height:200px;width:auto}#c{height:auto;width:30px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"display flex", u8"fieldset{display:flex}#c{width:40px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"display grid", u8"fieldset{display:grid}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"overflow auto", u8"fieldset{overflow:auto;height:60px;scrollbar-width:none}#c{height:300px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"display inline", u8"fieldset{display:inline}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"hidden legend", u8"legend{display:none}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"nested in div", u8"", u8"<div><legend id=l></legend></div><div id=c></div>"},
    }));
    INFO(reinterpret_cast<const char *>(testCase.Name));
    CheckBlockLayoutMatchesRenderTree(
      u8"<!DOCTYPE html><style>body{margin:0}fieldset{margin:0;padding:0;border:10px solid #000;width:300px;"
      u8"box-sizing:content-box}legend{padding:0;width:50px;height:20px}#c{height:30px}"
      + utf8_string(testCase.Style) + u8"</style><fieldset id=f>" + testCase.Body + u8"</fieldset>");
  }

  TEST_CASE("BlockLayout: fieldsets match the render tree",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    SECTION("fieldsets")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><fieldset id=a>text</fieldset><fieldset id=b><legend id=l>Legend</legen)html"
        u8R"html(d>text</fieldset><fieldset id=c><p>block</p><legend id=m>Legend</legend><p>blo)html"
        u8R"html(ck</p></fieldset><fieldset id=d></fieldset><fieldset id=e><legend>only</legend)html"
        u8R"html(></fieldset><fieldset id=f><legend></legend>text</fieldset>)html");
    }
    SECTION("fieldset legends in rtl")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { direction: rtl; padding: 3px 5px 7px 21px; border-width: 9px 2px 4p)html"
        u8R"html(x 6px }</style><fieldset><legend id=l0 style="">Leg</legend>text</fieldset><fi)html"
        u8R"html(eldset><legend id=l1 style="text-align: center; width: 31px">Leg</legend>text<)html"
        u8R"html(/fieldset><fieldset><legend id=l2 style="text-align: right">Leg</legend>text</)html"
        u8R"html(fieldset><fieldset><legend id=l3 style="margin: 3px 12px 5px 40px">Leg</legend)html"
        u8R"html(>text</fieldset><fieldset><legend id=l4 style="margin-right: auto">Leg</legend)html"
        u8R"html(>text</fieldset><fieldset><legend id=l5 style="margin: 0 auto; width: 31px">Le)html"
        u8R"html(g</legend>text</fieldset><fieldset><legend id=l6 style="text-align: start">Leg)html"
        u8R"html(</legend>text</fieldset><fieldset><legend id=l7 style="text-align: end">Leg</l)html"
        u8R"html(egend>text</fieldset>)html");
    }
    SECTION("fieldset legends across")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { padding: 3px 5px 7px 21px; border-width: 9px 2px 4px 6px }</style><)html"
        u8R"html(fieldset><legend id=l0 style="">Leg</legend>text</fieldset><fieldset><legend i)html"
        u8R"html(d=l1 style="text-align: center; width: 31px">Leg</legend>text</fieldset><field)html"
        u8R"html(set><legend id=l2 style="text-align: left">Leg</legend>text</fieldset><fieldse)html"
        u8R"html(t><legend id=l3 style="text-align: right">Leg</legend>text</fieldset><fieldset)html"
        u8R"html(><legend id=l4 style="margin: 3px 12px 5px 40px">Leg</legend>text</fieldset><f)html"
        u8R"html(ieldset><legend id=l5 style="margin: 0 auto; width: 31px">Leg</legend>text</fi)html"
        u8R"html(eldset><fieldset><legend id=l6 style="text-align: end">Leg</legend>text</field)html"
        u8R"html(set><fieldset><legend id=l7 style="width: 50%; height: 50%">Leg</legend>text</)html"
        u8R"html(fieldset><fieldset><legend id=l8 style="position: relative; left: 7px; top: 3p)html"
        u8R"html(x">Leg</legend>text</fieldset>)html");
    }
    SECTION("fieldset heights")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { border: 6px solid; padding: 5px } legend { height: 27px }</style><f)html"
        u8R"html(ieldset style="height: 60px"><legend id=l>Legend</legend><div style="height: 5)html"
        u8R"html(0%; border: 1px solid">text</div></fieldset><fieldset style="height: 60px; box)html"
        u8R"html(-sizing: border-box"><legend id=l>Legend</legend><div style="height: 50%; bord)html"
        u8R"html(er: 1px solid">text</div></fieldset><fieldset style="height: 0"><legend id=l>L)html"
        u8R"html(egend</legend><div style="height: 50%; border: 1px solid">text</div></fieldset)html"
        u8R"html(><fieldset style="height: 12px; box-sizing: border-box"><legend id=l>Legend</l)html"
        u8R"html(egend><div style="height: 50%; border: 1px solid">text</div></fieldset><fields)html"
        u8R"html(et style="min-height: 70px"><legend id=l>Legend</legend><div style="height: 50)html"
        u8R"html(%; border: 1px solid">text</div></fieldset><fieldset style="max-height: 9px"><)html"
        u8R"html(legend id=l>Legend</legend><div style="height: 50%; border: 1px solid">text</d)html"
        u8R"html(iv></fieldset><fieldset style="height: 4px; max-height: 2px; box-sizing: borde)html"
        u8R"html(r-box"><legend id=l>Legend</legend><div style="height: 50%; border: 1px solid")html"
        u8R"html(>text</div></fieldset><div style="height: 100px"><fieldset style="height: 60%")html"
        u8R"html(><legend style="height: 50%">x</legend>text</fieldset></div>)html");
    }
    SECTION("fieldset borders")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(legend { padding: 0; line-height: 13px }</style><fieldset style="border: 0 sol)html"
        u8R"html(id"><legend id=l>Legend</legend> text</fieldset><fieldset style="border: 1px s)html"
        u8R"html(olid"><legend id=l>Legend</legend> text</fieldset><fieldset style="border: 12p)html"
        u8R"html(x solid"><legend id=l>Legend</legend> text</fieldset><fieldset style="border: )html"
        u8R"html(13px solid"><legend id=l>Legend</legend> text</fieldset><fieldset style="borde)html"
        u8R"html(r: 14px solid"><legend id=l>Legend</legend> text</fieldset><fieldset style="bo)html"
        u8R"html(rder: 20.5px solid"><legend id=l>Legend</legend> text</fieldset><fieldset styl)html"
        u8R"html(e="border-width: 20px"><legend style="margin: 30px 0 9px">x</legend></fieldset)html"
        u8R"html(>)html");
    }
    SECTION("fieldset margins")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(div { background: tan } p { margin: 12px 0 }</style><div><p>before</p><fieldse)html"
        u8R"html(t style="margin: 20px 5px; border: 0; padding: 0"><legend style="padding: 0; m)html"
        u8R"html(argin: 5px 0">L</legend><p>first</p><p>last</p></fieldset><p>after</p></div><d)html"
        u8R"html(iv><fieldset style="margin: 20px 5px; border: 0; padding: 0"><p>collapses?</p>)html"
        u8R"html(</fieldset></div>)html");
    }
    SECTION("fieldset floats")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.f { float: left; width: 50px; height: 60px; background: tan }</style><div cla)html"
        u8R"html(ss=f></div><fieldset id=a><legend id=l>Legend</legend><div class=f></div>text<)html"
        u8R"html(/fieldset><div style="clear: both"></div><fieldset id=b><legend><div class=f><)html"
        u8R"html(/div>x</legend>text</fieldset><fieldset style="float: right"><legend id=l>Lege)html"
        u8R"html(nd</legend>floated</fieldset><fieldset style="position: absolute; right: 10px;)html"
        u8R"html( bottom: 40px; width: 90px; height: 50px"><legend id=l>Legend</legend>placed</)html"
        u8R"html(fieldset><fieldset style="position: absolute; top: 300px; bottom: 100px"><lege)html"
        u8R"html(nd id=l>Legend</legend>stretched</fieldset>)html");
    }
    SECTION("fieldset displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { width: 90px }</style>x <fieldset style="display: inline"><legend id)html"
        u8R"html(=l>Legend</legend><span>text</span></fieldset> y x <fieldset style="display: i)html"
        u8R"html(nline-block"><legend id=l>Legend</legend><span>text</span></fieldset> y x <fie)html"
        u8R"html(ldset style="display: inline-table"><legend id=l>Legend</legend><span>text</sp)html"
        u8R"html(an></fieldset> y x <fieldset style="display: table"><legend id=l>Legend</legen)html"
        u8R"html(d><span>text</span></fieldset> y x <fieldset style="display: table-row"><legen)html"
        u8R"html(d id=l>Legend</legend><span>text</span></fieldset> y x <fieldset style="displa)html"
        u8R"html(y: table-cell"><legend id=l>Legend</legend><span>text</span></fieldset> y x <f)html"
        u8R"html(ieldset style="display: list-item"><legend id=l>Legend</legend><span>text</spa)html"
        u8R"html(n></fieldset> y x <fieldset style="display: flow-root"><legend id=l>Legend</le)html"
        u8R"html(gend><span>text</span></fieldset> y x <fieldset style="display: inline-flex"><)html"
        u8R"html(legend id=l>Legend</legend><span>text</span></fieldset> y x <fieldset style="d)html"
        u8R"html(isplay: inline-grid"><legend id=l>Legend</legend><span>text</span></fieldset> )html"
        u8R"html(y )html");
    }
    SECTION("flex and grid fieldsets")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { width: 300px; margin: 0 } legend { margin-bottom: 4px } i { width: )html"
        u8R"html(40px; background: tan }</style><fieldset style="display: flex; height: 80px; a)html"
        u8R"html(lign-items: center"><i>a</i><legend id=l>Legend</legend><i>b</i>bare</fieldset)html"
        u8R"html(><fieldset style="display: flex; flex-direction: column"><legend style="order:)html"
        u8R"html( 3">L</legend><i>a</i><i>b</i></fieldset><fieldset style="display: grid; grid-)html"
        u8R"html(template-columns: 1fr 1fr; gap: 5px"><legend id=l>Legend</legend><i>a</i><i>b<)html"
        u8R"html(/i><i>c</i></fieldset><fieldset style="display: grid; height: 90px; align-cont)html"
        u8R"html(ent: end"><i>a</i><legend id=l>Legend</legend></fieldset><div style="float: le)html"
        u8R"html(ft"><fieldset style="display: flex; width: auto"><legend style="width: 200px">)html"
        u8R"html(L</legend><i>a</i></fieldset></div><div style="float: left"><fieldset style="d)html"
        u8R"html(isplay: grid; width: auto"><legend style="width: 200px">L</legend><i>a</i></fi)html"
        u8R"html(eldset></div>)html");
    }
    SECTION("fieldset items")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { margin: 3px }</style><div style="display: flex; height: 120px"><fie)html"
        u8R"html(ldset><legend id=l>Legend</legend>stretched</fieldset><fieldset style="flex: 1)html"
        u8R"html(; align-self: start"><legend id=l>Legend</legend>grows</fieldset><fieldset sty)html"
        u8R"html(le="align-self: center; height: 40px"><legend id=l>Legend</legend>fixed</field)html"
        u8R"html(set></div><div style="display: flex; flex-direction: column; height: 200px"><f)html"
        u8R"html(ieldset style="flex: 1"><legend id=l>Legend</legend>grows</fieldset><fieldset>)html"
        u8R"html(<legend id=l>Legend</legend>text</fieldset></div><div style="display: grid; gr)html"
        u8R"html(id-template-columns: auto auto; grid-auto-rows: 80px"><fieldset><legend id=l>L)html"
        u8R"html(egend</legend>text</fieldset><fieldset style="align-self: end"><legend id=l>Le)html"
        u8R"html(gend</legend>text</fieldset></div>)html");
    }
    SECTION("fieldset widths")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="float: left"><fieldset><legend>a wide legend it is</legend>)html"
        u8R"html(x</fieldset></div><div style="float: left"><fieldset><legend style="margin: 0 )html"
        u8R"html(10px 0 30px">a wide legend</legend>x</fieldset></div><div style="width: 20px">)html"
        u8R"html(<fieldset><legend>narrow legend</legend>x</fieldset></div><div style="width: 2)html"
        u8R"html(0px"><fieldset><legend>x</legend>unbreakable</fieldset></div><div style="float)html"
        u8R"html(: left; clear: left"><fieldset style="overflow: scroll"><legend>a wide legend )html"
        u8R"html(it is</legend>x</fieldset></div><fieldset style="width: max-content"><legend s)html"
        u8R"html(tyle="width: 50%">x</legend>text text</fieldset>)html");
    }
    SECTION("scrolling fieldsets")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { width: 150px; height: 60px; padding: 4px 10px } p { margin: 5px 0 })html"
        u8R"html(</style><fieldset style="overflow: auto"><legend>Legend</legend><p>one</p><p>t)html"
        u8R"html(wo</p><p>three</p></fieldset><fieldset style="overflow: scroll"><legend style=)html"
        u8R"html("text-align: right">Legend</legend><p>one</p></fieldset><fieldset style="overf)html"
        u8R"html(low: hidden; border-width: 20px"><legend style="width: 300px">Legend</legend><)html"
        u8R"html(p>one</p><p>two</p><p>three</p></fieldset><fieldset style="overflow: scroll; d)html"
        u8R"html(irection: rtl"><legend>Legend</legend><p>one</p></fieldset><fieldset style="ov)html"
        u8R"html(erflow: auto; height: 25px; width: 5px"><legend>Legend</legend><p>one</p></fie)html"
        u8R"html(ldset>)html");
    }
    SECTION("fieldsets in other writing modes")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { border-width: 5px 7px 9px 11px; padding: 3px 5px 7px 9px; display: )html"
        u8R"html(inline-block; height: 90px }</style><fieldset style="writing-mode: vertical-rl)html"
        u8R"html(; direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: start">L)html"
        u8R"html(eg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; )html"
        u8R"html(direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: left">Leg<)html"
        u8R"html(/legend>text<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; dir)html"
        u8R"html(ection: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: center">Leg</)html"
        u8R"html(legend>text<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; dire)html"
        u8R"html(ction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: right">Leg</le)html"
        u8R"html(gend>text<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; direct)html"
        u8R"html(ion: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: start">Leg</lege)html"
        u8R"html(nd>text<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; directio)html"
        u8R"html(n: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: left">Leg</legend>)html"
        u8R"html(text<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; direction: )html"
        u8R"html(rtl"><legend style="margin: 2px 3px 4px 6px; text-align: center">Leg</legend>t)html"
        u8R"html(ext<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; direction: r)html"
        u8R"html(tl"><legend style="margin: 2px 3px 4px 6px; text-align: right">Leg</legend>tex)html"
        u8R"html(t<p>p</p></fieldset><fieldset style="writing-mode: vertical-lr; direction: ltr)html"
        u8R"html("><legend style="margin: 2px 3px 4px 6px; text-align: start">Leg</legend>text<)html"
        u8R"html(p>p</p></fieldset><fieldset style="writing-mode: vertical-lr; direction: ltr">)html"
        u8R"html(<legend style="margin: 2px 3px 4px 6px; text-align: left">Leg</legend>text<p>p)html"
        u8R"html(</p></fieldset><fieldset style="writing-mode: vertical-lr; direction: ltr"><le)html"
        u8R"html(gend style="margin: 2px 3px 4px 6px; text-align: center">Leg</legend>text<p>p<)html"
        u8R"html(/p></fieldset><fieldset style="writing-mode: vertical-lr; direction: ltr"><leg)html"
        u8R"html(end style="margin: 2px 3px 4px 6px; text-align: right">Leg</legend>text<p>p</p)html"
        u8R"html(></fieldset><fieldset style="writing-mode: vertical-lr; direction: rtl"><legen)html"
        u8R"html(d style="margin: 2px 3px 4px 6px; text-align: start">Leg</legend>text<p>p</p><)html"
        u8R"html(/fieldset><fieldset style="writing-mode: vertical-lr; direction: rtl"><legend )html"
        u8R"html(style="margin: 2px 3px 4px 6px; text-align: left">Leg</legend>text<p>p</p></fi)html"
        u8R"html(eldset><fieldset style="writing-mode: vertical-lr; direction: rtl"><legend sty)html"
        u8R"html(le="margin: 2px 3px 4px 6px; text-align: center">Leg</legend>text<p>p</p></fie)html"
        u8R"html(ldset><fieldset style="writing-mode: vertical-lr; direction: rtl"><legend styl)html"
        u8R"html(e="margin: 2px 3px 4px 6px; text-align: right">Leg</legend>text<p>p</p></field)html"
        u8R"html(set><fieldset style="writing-mode: sideways-lr; direction: ltr"><legend style=)html"
        u8R"html("margin: 2px 3px 4px 6px; text-align: start">Leg</legend><i style="display: bl)html"
        u8R"html(ock; width: 20px; height: 20px"></i></fieldset><fieldset style="writing-mode: )html"
        u8R"html(sideways-lr; direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-alig)html"
        u8R"html(n: left">Leg</legend><i style="display: block; width: 20px; height: 20px"></i>)html"
        u8R"html(</fieldset><fieldset style="writing-mode: sideways-lr; direction: ltr"><legend)html"
        u8R"html( style="margin: 2px 3px 4px 6px; text-align: center">Leg</legend><i style="dis)html"
        u8R"html(play: block; width: 20px; height: 20px"></i></fieldset><fieldset style="writin)html"
        u8R"html(g-mode: sideways-lr; direction: ltr"><legend style="margin: 2px 3px 4px 6px; t)html"
        u8R"html(ext-align: right">Leg</legend><i style="display: block; width: 20px; height: 2)html"
        u8R"html(0px"></i></fieldset><fieldset style="writing-mode: sideways-lr; direction: rtl)html"
        u8R"html("><legend style="margin: 2px 3px 4px 6px; text-align: start">Leg</legend><i st)html"
        u8R"html(yle="display: block; width: 20px; height: 20px"></i></fieldset><fieldset style)html"
        u8R"html(="writing-mode: sideways-lr; direction: rtl"><legend style="margin: 2px 3px 4p)html"
        u8R"html(x 6px; text-align: left">Leg</legend><i style="display: block; width: 20px; he)html"
        u8R"html(ight: 20px"></i></fieldset><fieldset style="writing-mode: sideways-lr; directi)html"
        u8R"html(on: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: center">Leg</lege)html"
        u8R"html(nd><i style="display: block; width: 20px; height: 20px"></i></fieldset><fields)html"
        u8R"html(et style="writing-mode: sideways-lr; direction: rtl"><legend style="margin: 2p)html"
        u8R"html(x 3px 4px 6px; text-align: right">Leg</legend><i style="display: block; width:)html"
        u8R"html( 20px; height: 20px"></i></fieldset><fieldset style="writing-mode: horizontal-)html"
        u8R"html(tb; direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: start")html"
        u8R"html(>Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-)html"
        u8R"html(tb; direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: left">)html"
        u8R"html(Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-t)html"
        u8R"html(b; direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: center")html"
        u8R"html(>Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-)html"
        u8R"html(tb; direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: right")html"
        u8R"html(>Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-)html"
        u8R"html(tb; direction: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: start")html"
        u8R"html(>Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-)html"
        u8R"html(tb; direction: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: left">)html"
        u8R"html(Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-t)html"
        u8R"html(b; direction: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: center")html"
        u8R"html(>Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-)html"
        u8R"html(tb; direction: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: right")html"
        u8R"html(>Leg</legend>text<p>p</p></fieldset><fieldset><legend style="writing-mode: ver)html"
        u8R"html(tical-rl">Leg</legend>text</fieldset><div style="writing-mode: vertical-rl"><f)html"
        u8R"html(ieldset><legend style="writing-mode: horizontal-tb">Leg</legend>text</fieldset)html"
        u8R"html(></div>)html");
    }
    SECTION("fieldset baselines")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { display: inline-block; margin: 2px 0 5px; padding: 3px }</style>x <)html"
        u8R"html(fieldset><legend id=l>Legend</legend>text</fieldset> <fieldset><legend id=l>Le)html"
        u8R"html(gend</legend><p>one</p><p>two</p></fieldset> <fieldset><legend id=l>Legend</le)html"
        u8R"html(gend></fieldset> <fieldset>text<br>more</fieldset> <fieldset></fieldset> <fiel)html"
        u8R"html(dset style="overflow: hidden"><legend id=l>Legend</legend>text</fieldset> <fie)html"
        u8R"html(ldset style="contain: layout"><legend id=l>Legend</legend>text</fieldset> <fie)html"
        u8R"html(ldset><p>one</p><legend id=l>Legend</legend></fieldset> y)html");
    }
    SECTION("fieldset containment")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><fieldset style="contain: size"><legend id=l>Legend</legend>text</field)html"
        u8R"html(set><fieldset style="contain: inline-size; float: left"><legend id=l>Legend</l)html"
        u8R"html(egend>text</fieldset><fieldset style="content-visibility: hidden"><legend id=l)html"
        u8R"html(>Legend</legend>text</fieldset><fieldset style="contain: size; contain-intrins)html"
        u8R"html(ic-size: 90px 50px; float: left"><legend id=l>Legend</legend>text</fieldset>)html");
    }
    SECTION("fieldset ratios")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { margin: 0; aspect-ratio: 2; border: 4px solid }</style><fieldset st)html"
        u8R"html(yle="width: 200px; box-sizing: border-box"><legend>Legend</legend>text</fields)html"
        u8R"html(et><fieldset style="height: 100px; box-sizing: border-box"><legend>Legend</leg)html"
        u8R"html(end>text</fieldset>)html");
    }
    SECTION("fieldsets placing boxes")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { position: relative; height: 70px } b { position: absolute; width: 2)html"
        u8R"html(0px; height: 10px }</style><fieldset><legend id=l>Legend</legend><b style="top)html"
        u8R"html(: 0; left: 0"></b><b style="bottom: 0; right: 0"></b><b style="top: 10%; heigh)html"
        u8R"html(t: 100%"></b>text<b></b></fieldset><fieldset><legend>L<b style="top: 1px; left)html"
        u8R"html(: 1px"></b><b></b></legend>text</fieldset><fieldset><legend style="position: r)html"
        u8R"html(elative">L<b style="top: 1px; left: 1px"></b></legend>text</fieldset>)html");
    }
    SECTION("fieldset legends of other kinds")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><fieldset><legend style="display: flex">Leg<i>end</i></legend>text</fie)html"
        u8R"html(ldset><fieldset><legend style="display: grid">Leg<i>end</i></legend>text</fiel)html"
        u8R"html(dset><fieldset><legend style="display: inline">Leg<i>end</i></legend>text</fie)html"
        u8R"html(ldset><fieldset><legend style="display: table">Leg<i>end</i></legend>text</fie)html"
        u8R"html(ldset><fieldset><legend style="display: table-cell">Leg<i>end</i></legend>text)html"
        u8R"html(</fieldset><fieldset><legend style="display: list-item; margin-left: 40px">Leg)html"
        u8R"html(<i>end</i></legend>text</fieldset><fieldset><legend style="overflow: hidden; h)html"
        u8R"html(eight: 9px">Leg<i>end</i></legend>text</fieldset><fieldset><legend style="colu)html"
        u8R"html(mns: 2; width: 120px">Leg<i>end</i></legend>text</fieldset><fieldset><legend s)html"
        u8R"html(tyle="display: contents">Leg<i>end</i></legend>text</fieldset><fieldset><legen)html"
        u8R"html(d style="visibility: hidden">Leg<i>end</i></legend>text</fieldset><fieldset><s)html"
        u8R"html(pan style="display: contents"><legend>in contents</legend></span>text</fieldse)html"
        u8R"html(t><fieldset><legend id=l>Legend</legend><legend>second</legend><legend style=")html"
        u8R"html(float: right">third</legend>text</fieldset><fieldset><legend style="float: lef)html"
        u8R"html(t">f</legend><legend style="position: absolute">a</legend><legend id=l>Legend<)html"
        u8R"html(/legend>text</fieldset>)html");
    }
    SECTION("fieldsets in cells")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><table style="height: 200px"><tr><td><fieldset>text</fieldset><td><fieldset><legend>Legend)html"
        u8R"html(</legend>text</fieldset></table>)html");
    }
    SECTION("fieldset first lines")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset::first-line { font-size: 24px } #b::first-letter { font-size: 30px }<)html"
        u8R"html(/style><fieldset><legend id=l>Legend</legend>text</fieldset><fieldset id=b><le)html"
        u8R"html(gend id=l>Legend</legend>text</fieldset><fieldset style="display: list-item; m)html"
        u8R"html(argin-left: 30px"><legend id=l>Legend</legend>text</fieldset>)html");
    }
  }

  TEST_CASE("BlockLayout: what a legend adds to its fieldset's border counts once",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    // The render tree counts it twice in these (KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { margin: 0; padding: 0; border: 10px solid } legend { width: 50px; )html"
      u8R"html(height: 30px; padding: 0 } table { height: 200px; border-spacing: 0 } td { padding: 0 }</style>)html"
      u8R"html(<fieldset style="width: 200px; aspect-ratio: 2"><legend></legend></fieldset>)html"
      u8R"html(<fieldset style="height: 100px; aspect-ratio: 2"><legend></legend></fieldset>)html"
      u8R"html(<table><tr><td><fieldset style="height: 50%"><legend></legend></fieldset></table>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto &body = fragments.Children.front().Children.front();
    REQUIRE(body.Children.size() == 3);
    CHECK(body.Children[0].BorderBoxRect.Size() == LayoutSize(220_lu, 120_lu));
    CHECK(body.Children[1].BorderBoxRect.Size() == LayoutSize(220_lu, 120_lu));
    auto dump = DumpFragmentTree(fragments, tree);
    INFO(reinterpret_cast<const char *>(dump.c_str()));
    CHECK(dump.find(u8"fieldset at (0,40) size 70x120") != utf8_string::npos);
  }

  TEST_CASE("BlockLayout: a floated fieldset too short for its scrollbar is contained at its height",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    // The render tree's formatting context keeps a height the float had before (KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { margin: 4px; height: 30px; width: 90px; border: 4px solid; padding:)html"
      u8R"html( 3px }</style><fieldset style="overflow: scroll; float: left"><legend>Legend</)html"
      u8R"html(legend>one</fieldset>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    CHECK(fragments.Children.front().BorderBoxRect.Height() == 60_lu);
  }

  TEST_CASE("BlockLayout: fieldsets with uncommon legends match the render tree",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    SECTION("baselines from clipping fieldsets")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <div style="display: inline-block"><fieldset style="overflow: hidd)html"
        u8R"html(en"><legend>Legend</legend>one<br>two</fieldset></div>)html");
    }
    SECTION("legends taller than columns")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><fieldset style="columns: 2; height: 30px"><legend>one<br>two<br>three<)html"
        u8R"html(p style="break-before: column">four</p></legend>one two three four</fieldset><)html"
        u8R"html(fieldset style="columns: 2"><legend><p style="column-span: all">s</p>x</legend)html"
        u8R"html(>one two</fieldset>)html");
    }
    SECTION("legends pulled up by their margin")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><fieldset style="border-width: 6px"><legend style="margin-bottom: -20px)html"
        u8R"html(">Legend</legend>text</fieldset><fieldset style="border-width: 6px"><legend st)html"
        u8R"html(yle="margin-bottom: -4px">Legend</legend>text</fieldset>)html");
    }
  }

  TEST_CASE("BlockLayout: items flex in the height a size contained fieldset has past its legend",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    // The render tree doesn't flex them in a contained height (KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } fi)html"
      u8R"html(eldset, legend { margin: 0; padding: 0; border: 0 }</style><fieldset style="di)html"
      u8R"html(splay: flex; flex-direction: column; contain: size; contain-intrinsic-size: 10)html"
      u8R"html(0px 90px"><legend style="height: 20px"></legend><p style="flex: 1; margin: 0">)html"
      u8R"html(</p></fieldset>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto dump = DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    INFO(reinterpret_cast<const char *>(dump.c_str()));
    CHECK(dump.find(u8"p at (0,20) size 800x70") != utf8_string::npos);
  }
}
