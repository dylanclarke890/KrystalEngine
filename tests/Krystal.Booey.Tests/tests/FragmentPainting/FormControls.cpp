#include "Krystal.Booey.Tests/FragmentSceneTestUtils.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/CSS/HighlightApi/Highlight.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Platform/Events/PlatformKeyboardEvent.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarThemeAdwaita.hpp"

#include <initializer_list>

namespace krys::boo::tests
{
  TEST_CASE("FragmentPainting: checkboxes and radio buttons match the render tree's",
            "[FragmentPainting][html-checkables]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" }<)html"
      u8R"html(/style>)html";
    CheckFragmentPaintingMatchesRenderTree(
      "checkboxes and radio buttons",
      utf8_string(style)
        + u8R"html(<input type=checkbox> <input type=checkbox checked> <input type=checkbox id=mi)html"
          u8R"html(xed checked> <input type=radio> <input type=radio checked> <br><input type=che)html"
          u8R"html(ckbox disabled> <input type=checkbox checked disabled> <input type=radio disab)html"
          u8R"html(led checked> text <br><input type=checkbox checked style="width: 30px; height:)html"
          u8R"html( 30px"> <input type=radio checked style="width: 30px; height: 30px"> <input ty)html"
          u8R"html(pe=checkbox checked style="accent-color: #c35"> <input type=radio checked styl)html"
          u8R"html(e="accent-color: #283"> <input type=checkbox style="outline: auto"> <span styl)html"
          u8R"html(e="color-scheme: dark"><input type=checkbox checked> <input type=radio></span>)html",
      {},
      [](web::Document &document)
      {
        Downcast<web::HTMLInputElement>(
          Downcast<web::HTMLElement>(static_cast<web::Element &>(*document.GetElementById(u8"mixed"))))
          .SetIndeterminate(true);
      });
    CheckFragmentPaintingMatchesRenderTree(
      "styled checkboxes",
      utf8_string(style)
        + u8R"html(<style>.p { appearance: none; width: 20px; height: 20px; border: 2px solid #23)html"
          u8R"html(8; border-radius: 5px } .p:checked { background: #9cf } .r { border-radius: 50)html"
          u8R"html(% }</style><input class=p type=checkbox> <input class=p type=checkbox checked>)html"
          u8R"html( <input class="p r" type=radio checked> <input type=checkbox checked style="bo)html"
          u8R"html(rder: 3px solid red; background: lime; box-shadow: 2px 2px black"> <input type)html"
          u8R"html(=radio style="opacity: .5"> <input type=checkbox checked style="transform: rot)html"
          u8R"html(ate(20deg); zoom: 2"> <span style="float: right"><input type=checkbox checked )html"
          u8R"html(style="display: block"></span>)html");
  }

  TEST_CASE("FragmentPainting: ranges match the render tree's", "[FragmentPainting][html-ranges]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "ranges", u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
                u8R"html(/style><input type=range value=20> <input type=range value=70 disabled><input )html"
                u8R"html(type=range value=30 dir=rtl> <input type=range value=30 style="accent-color: r)html"
                u8R"html(ed; width: 80px"><br><input type=range value=60 style="background: yellow; bor)html"
                u8R"html(der: 3px solid blue; padding: 4px; box-shadow: 2px 2px 3px"> <input type=range)html"
                u8R"html( value=50 style="appearance: none; background: lime"><br><input type=range val)html"
                u8R"html(ue=40 style="color-scheme: dark"> <input type=range min=5 max=5>)html");

    CheckFragmentPaintingMatchesRenderTree(
      "focused range",
      u8R"html(<!DOCTYPE html><style>input:focus { outline: auto } #b:focus { outline: 2px so)html"
      u8R"html(lid red }</style><input id=a type=range value=20>)html",
      {},
      [](web::Document &document)
      {
        document.Selection().SetFocused(true);
        Downcast<web::HTMLElement>(*document.GetElementById(u8"a")).Focus();
      });

    CheckFragmentPaintingMatchesRenderTree(
      "vertical ranges",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><input type=range value=20 style="writing-mode: vertical-lr"> <input ty)html"
      u8R"html(pe=range value=20 style="writing-mode: vertical-rl; direction: rtl"> <input ty)html"
      u8R"html(pe=range value=20 style="writing-mode: sideways-lr; accent-color: green"><data)html"
      u8R"html(list id=ticks><option value=0><option value=30><option value=100></datalist> <)html"
      u8R"html(input type=range value=70 list=ticks style="writing-mode: vertical-lr">)html");

    CheckFragmentPaintingMatchesRenderTree(
      "range ticks",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><datalist id=ticks><option value=0><option value=30><option value=100><)html"
      u8R"html(/datalist><input type=range list=ticks value=10> <input type=range list=ticks )html"
      u8R"html(dir=rtl value=10 style="color: red"><br><input type=range list=ticks style="zo)html"
      u8R"html(om: 1.5; padding: 3px 9.5px; margin-left: 3.3px"><br><input type=range list=ti)html"
      u8R"html(cks style="width: 80.5px">)html");
  }

  TEST_CASE("FragmentPainting: progress bars match the render tree's",
            "[FragmentPainting][html-progress-bars]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "progress bars",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><progress value=1 max=4></progress><br><progress value=0></progress> <p)html"
      u8R"html(rogress value=1 style="width: 70.5px; accent-color: red"></progress><br><progr)html"
      u8R"html(ess value=0.3 style="margin: 6px; border: 2px solid red; padding: 3px; backgro)html"
      u8R"html(und: yellow; height: 40px"></progress><br><progress value=0.3 dir=rtl style="m)html"
      u8R"html(argin-left: 20.4px"></progress><br><progress value=0.3 style="appearance: none)html"
      u8R"html(; height: 21px"></progress> <progress value=0.3 style="color-scheme: dark"></p)html"
      u8R"html(rogress>)html");
  }

  TEST_CASE("FragmentPainting: meters match the render tree's", "[FragmentPainting][html-meters]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "meters", u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
                u8R"html(/style><meter value=0.6></meter> <meter min=1 max=5 value=2 low=3 high=4 optim)html"
                u8R"html(um=5></meter> <meter min=1 max=5 value=3.5 low=3 high=4 optimum=5></meter><br>)html"
                u8R"html(<meter value=0.7 style="width: 170.5px; height: 31px; border: 2px dashed red; )html"
                u8R"html(padding: 3px; background: yellow; border-radius: 9px"></meter> <meter dir=rtl )html"
                u8R"html(value=0.25></meter><br><meter value=1 style="appearance: none; border: 4px sol)html"
                u8R"html(id blue"></meter>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "bordered meters",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><meter value=0.4 style="border: 4px solid blue; height: 30px"></meter> )html"
      u8R"html(<meter value=0.4 style="appearance: auto; border: 4px solid blue; height: 30px)html"
      u8R"html("></meter><br><progress value=0.4 style="appearance: auto; border: 4px solid b)html"
      u8R"html(lue; padding: 3px; margin: 5px"></progress>)html");
    // Declaring a border turns the native appearance off, but animating one doesn't. No theme draws meters,
    // so their style does.
    auto image = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } @keyframes a { from, to { border: 5px)html"
      u8R"html( solid red } } meter { display: block; animation: a 1s paused }</style><meter>)html"
      u8R"html(</meter>)html");
    CHECK(image.first.Pixels[2u * image.first.Width + 2u] == Array<uint8, 4> {255, 0, 0, 255});
  }

  TEST_CASE("FragmentPainting: file inputs match the render tree's", "[FragmentPainting][html-file-inputs]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "file inputs",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style>text <input type=file><br><input type=file multiple style="color: green)html"
      u8R"html(; width: 250px; border: 2px solid; padding: 3px 7.5px"><br><input type=file di)html"
      u8R"html(r=rtl disabled><br><input type=file style="visibility: hidden">)html");
    auto choose = [](web::Document &document)
    {
      for (auto [id, paths] : std::initializer_list<Pair<utf8_stringview, List<utf8_string>>> {
             {u8"a", {u8"C:/drops/notes.txt"}},
             {u8"b", {u8"C:/drops/a-very-long-file-name-indeed.txt"}},
             {u8"c", {u8"C:/drops/a.txt", u8"C:/drops/b.txt"}},
             {u8"d", {u8"C:/drops/notes.txt"}},
             {u8"e", {u8"C:/drops/notes.txt"}}})
      {
        List<Ref<web::File>> files;
        for (const auto &path : paths)
        {
          files.push_back(web::File::Create(path));
        }
        Downcast<web::HTMLInputElement>(*document.GetElementById(id))
          .SetFiles(web::FileList::Create(krys::move(files)));
      }
    };
    CheckFragmentPaintingMatchesRenderTree(
      "file names",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><input id=a type=file><br><input id=b type=file style="width: 200px"><b)html"
      u8R"html(r><input id=c type=file multiple dir=rtl style="text-indent: 9px"><br><input i)html"
      u8R"html(d=d type=file style="width: 90px"><br><input id=e type=file style="unicode-bid)html"
      u8R"html(i: bidi-override; direction: rtl">)html",
      {}, choose);
    CheckFragmentPaintingMatchesRenderTree(
      "file input buttons",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(#a::file-selector-button { margin: 3px 20px 5px 7px } #b::file-selector-button)html"
      u8R"html( { display: none } #c::file-selector-button { font-size: 25px; padding: 9.4px;)html"
      u8R"html( margin-left: 1.3px; box-shadow: 0 4px blue } #d::file-selector-button { displ)html"
      u8R"html(ay: block; height: 41px; width: 90px }</style><input id=a type=file><br><input)html"
      u8R"html( id=b type=file style="padding: 3px"><br><input id=c type=file><br><input id=d)html"
      u8R"html( type=file style="border-radius: 9px; border: 3px solid; overflow: hidden">)html");
    CheckFragmentPaintingMatchesRenderTree(
      "clipped file inputs",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(#b::file-selector-button { visibility: visible }</style><input type=file style)html"
      u8R"html(="height: 14px; border: 2px solid; margin-bottom: 20px"><br><input id=b type=f)html"
      u8R"html(ile style="visibility: hidden"><br><input type=file style="height: 15.5px; pad)html"
      u8R"html(ding: 1px; margin-top: 0.3px">)html");
  }

  TEST_CASE("FragmentPainting: colour inputs match the render tree's",
            "[FragmentPainting][html-colour-inputs]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "colour inputs",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><input type=color> <input type=color value="#ff8000" style="width: 80.5)html"
      u8R"html(px; height: 40px"> <input type=color value="#00aa00" disabled><br><input type=)html"
      u8R"html(color value="#0000ff" style="border: 3px solid red; padding: 3px; border-radiu)html"
      u8R"html(s: 9px"> <input type=color value="#ff00ff" style="appearance: none"> <input ty)html"
      u8R"html(pe=color value="#ffff00" style="zoom: 1.5">)html");
  }

  TEST_CASE("FragmentPainting: date and time inputs match the render tree's",
            "[FragmentPainting][html-date-inputs]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "date and time inputs",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><input type=date> <input type=date value=2026-12-22 style="color: green)html"
      u8R"html("><br><input type=time value=13:45 disabled> <input type=month value=2026-12><)html"
      u8R"html(br><input type=datetime-local value=2026-12-22T09:30><br><input type=week valu)html"
      u8R"html(e=2026-W52 style="border: 3px solid red; padding: 3px; border-radius: 9px; wid)html"
      u8R"html(th: 90px">)html");
    CheckFragmentPaintingMatchesRenderTree(
      "focused date input",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><input id=a type=date value=2026-12-22>)html",
      {},
      [](web::Document &document) { Downcast<web::HTMLElement>(*document.GetElementById(u8"a")).Focus(); });
  }

  TEST_CASE("FragmentPainting: list boxes match the render tree's", "[FragmentPainting][html-list-boxes]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" }<)html"
      u8R"html(/style>)html";
    CheckFragmentPaintingMatchesRenderTree(
      "list boxes",
      utf8_string(style)
        + u8R"html(<select multiple><option>One<option selected>Second option<option>3<optgroup l)html"
          u8R"html(abel="A group of options"><option>In it<option disabled>Off</optgroup><option>)html"
          u8R"html(Six</select> <select size=2 disabled><option>One<option selected>Second option)html"
          u8R"html(<option>3<optgroup label="A group of options"><option>In it<option disabled>Of)html"
          u8R"html(f</optgroup><option>Six</select> <select size=8><option>One<option selected>Se)html"
          u8R"html(cond option<option>3<optgroup label="A group of options"><option>In it<option )html"
          u8R"html(disabled>Off</optgroup><option>Six</select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "styled list boxes",
      utf8_string(style)
        + u8R"html(<select multiple style="border: 5px solid #238; background: #dde4ff; border-ra)html"
          u8R"html(dius: 20px; padding: 3px 0 9px"><option>One<option selected>Second option<opti)html"
          u8R"html(on>3<optgroup label="A group of options"><option>In it<option disabled>Off</op)html"
          u8R"html(tgroup><option>Six</select> <select multiple dir=rtl style="appearance: none">)html"
          u8R"html(<option>One<option selected>Second option<option>3<optgroup label="A group of )html"
          u8R"html(options"><option>In it<option disabled>Off</optgroup><option>Six</select><br><)html"
          u8R"html(select id=s size=3 style="padding: 7px; color: #c35; text-transform: uppercase)html"
          u8R"html("><option>One<option selected>Second option<option>3<optgroup label="A group o)html"
          u8R"html(f options"><option>In it<option disabled>Off</optgroup><option>Six</select> <s)html"
          u8R"html(elect multiple style="visibility: hidden"><option>One<option selected>Second o)html"
          u8R"html(ption<option>3<optgroup label="A group of options"><option>In it<option disabl)html"
          u8R"html(ed>Off</optgroup><option>Six</select><select size=3 style="overflow: hidden"><)html"
          u8R"html(option>One<option selected>Second option<option>3<optgroup label="A group of o)html"
          u8R"html(ptions"><option>In it<option disabled>Off</optgroup><option>Six</select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "list box rows",
      utf8_string(style)
        + u8R"html(<select size=9 style="width: 190px"><option style="text-align: left">left<opti)html"
          u8R"html(on style="text-align: right">right<option style="text-align: center">center<op)html"
          u8R"html(tion style="text-align: end">end<option style="text-align: end" dir=rtl>end<op)html"
          u8R"html(tion style="text-align: justify" dir=rtl>justify<option style="text-align: sta)html"
          u8R"html(rt">start<option style="background: #fc8; color: #a00">Styled<option style="vi)html"
          u8R"html(sibility: hidden; background: red">Hidden</select> <select size=4><option sele)html"
          u8R"html(cted style="background: red; color: lime">Sel<option disabled>Off<optgroup lab)html"
          u8R"html(el=Grp style="background: #cfc"><option style="unicode-bidi: bidi-override" di)html"
          u8R"html(r=rtl>abc(1)</optgroup></select>)html");
    // Scrolled, by whole rows and part of one.
    CheckFragmentPaintingMatchesRenderTree(
      "scrolled list boxes",
      utf8_string(style)
        + u8R"html(<select id=a size=3><option>One<option selected>Second option<option>3<optgrou)html"
          u8R"html(p label="A group of options"><option>In it<option disabled>Off</optgroup><opti)html"
          u8R"html(on>Six</select> <select id=b size=3 dir=rtl style="padding: 6px"><option>One<o)html"
          u8R"html(ption selected>Second option<option>3<optgroup label="A group of options"><opt)html"
          u8R"html(ion>In it<option disabled>Off</optgroup><option>Six</select> <select id=c size)html"
          u8R"html(=2 style="height: 45px"><option>One<option selected>Second option<option>3<opt)html"
          u8R"html(group label="A group of options"><option>In it<option disabled>Off</optgroup><)html"
          u8R"html(option>Six</select>)html",
      {{u8"a", {0, 32}}, {u8"b", {0, 21}}, {u8"c", {0, 1'000}}});
    // Focused, the selected rows are active, and the ring is around it all until Ctrl and an arrow key move
    // along its rows, and then around the active one, or its first enabled option if none is.
    for (auto id : {u8"a", u8"b", u8"c"})
    {
      CheckFragmentPaintingMatchesRenderTree(
        "focused list boxes",
        utf8_string(style)
          + u8R"html(<style>select:focus { outline: auto }</style><select id=a multiple><option>One)html"
            u8R"html(<option selected>Second option<option>3<optgroup label="A group of options"><o)html"
            u8R"html(ption>In it<option disabled>Off</optgroup><option>Six</select> <select id=b mu)html"
            u8R"html(ltiple><option disabled>Off<option>First<option>Next</select> <select id=c siz)html"
            u8R"html(e=3><option>One<option selected>Second option<option>3<optgroup label="A group)html"
            u8R"html( of options"><option>In it<option disabled>Off</optgroup><option>Six</select>)html",
        {},
        [&](web::Document &document)
        {
          auto element = document.GetElementById(id);
          REQUIRE(element);
          document.Selection().SetFocused(true);
          Downcast<web::HTMLElement>(*element).Focus();
          REQUIRE(document.Selection().IsFocusedAndActive());
          auto &select = Downcast<web::HTMLSelectElement>(Downcast<web::HTMLElement>(*element));
          (void)document.Frame()->GetEventHandler().KeyEvent(web::PlatformKeyboardEvent(
            web::PlatformEvent::Type::RawKeyDown, u8"", u8"", u8"ArrowDown", u8"ArrowDown", 0x28, false,
            false, false, {web::PlatformEvent::Modifier::ControlKey}, {}));
          REQUIRE(select.AllowsNonContiguousSelection() == select.Multiple());
          if (utf8_stringview(id) == u8"b")
          {
            select.SetActiveSelectionEndIndex(-1);
            REQUIRE(select.ActiveSelectionEndListIndex() == -1);
          }
        });
    }

    CheckFragmentPaintingMatchesRenderTree(
      "list box row directions",
      utf8_string(style)
        + u8R"html(<select size=4><option dir=rtl>abc (1)<option style="unicode-bidi: bidi-overri)html"
          u8R"html(de" dir=rtl>abc (1)<option selected style="background: red; color: lime">Sel<o)html"
          u8R"html(ptgroup label=Grp style="background: #cfc"></select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "list boxes scrolled into padding",
      utf8_string(style)
        + u8R"html(<select id=a size=3 style="padding: 9px 0; background: white"><option style="b)html"
          u8R"html(ackground: #fc8">Row 0<option style="background: #cf8">Row 1<option style="bac)html"
          u8R"html(kground: #8fc">Row 2<option style="background: #8cf">Row 3<option style="backg)html"
          u8R"html(round: #c8f">Row 4<option style="background: #f8c">Row 5</select> <select id=b)html"
          u8R"html( size=3 style="overflow: auto"><option style="background: #fc8">Row 0<option s)html"
          u8R"html(tyle="background: #cf8">Row 1<option style="background: #8fc">Row 2<option sty)html"
          u8R"html(le="background: #8cf">Row 3<option style="background: #c8f">Row 4<option style)html"
          u8R"html(="background: #f8c">Row 5</select>)html",
      {{u8"a", {0, 20}}, {u8"b", {0, 20}}});
    CheckFragmentPaintingMatchesRenderTree(
      "list boxes of their own visibility",
      utf8_string(style)
        + u8R"html(<select size=3 style="visibility: hidden"><option style="visibility: visible; )html"
          u8R"html(background: red">Shown<option>Not</select> <select size=3 style="resize: both")html"
          u8R"html(><option>One<option selected>Second option<option>3<optgroup label="A group of)html"
          u8R"html( options"><option>In it<option disabled>Off</optgroup><option>Six</select>)html");
    // Overlay scrollbars go over the rows.
    web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(true);
    auto classic = MakeScopeExit([] { web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(false); });
    CheckFragmentPaintingMatchesRenderTree(
      "list boxes with overlay scrollbars",
      utf8_string(style)
        + u8R"html(<select id=a size=3><option>One<option selected>Second option<option>3<optgrou)html"
          u8R"html(p label="A group of options"><option>In it<option disabled>Off</optgroup><opti)html"
          u8R"html(on>Six</select> <select size=3 dir=rtl><option>One<option selected>Second opti)html"
          u8R"html(on<option>3<optgroup label="A group of options"><option>In it<option disabled>)html"
          u8R"html(Off</optgroup><option>Six</select>)html",
      {{u8"a", {0, 32}}});
  }

  TEST_CASE("FragmentPainting: drop-down menus match the render tree's",
            "[FragmentPainting][html-menu-lists]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" }<)html"
      u8R"html(/style>)html";
    CheckFragmentPaintingMatchesRenderTree(
      "menus",
      utf8_string(style)
        + u8R"html(<select><option>One<option selected>Second option<option>3</select> <select di)html"
          u8R"html(sabled><option>One<option selected>Second option<option>3</select> <select dir)html"
          u8R"html(=rtl><option>One<option selected>Second option<option>3</select><br><br><selec)html"
          u8R"html(t style="width: 60px"><option>One<option selected>Second option<option>3</sele)html"
          u8R"html(ct> <select style="height: 40px"><option>One<option selected>Second option<opt)html"
          u8R"html(ion>3</select> <select style="outline: auto"><option>Ring</select> <select><op)html"
          u8R"html(tion style="color: red">Option</select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "styled menus",
      utf8_string(style)
        + u8R"html(<select style="border: 3px solid #238; background: #dde4ff; border-radius: 9px)html"
          u8R"html("><option>One<option selected>Second option<option>3</select> <select style="a)html"
          u8R"html(ppearance: none"><option>One<option selected>Second option<option>3</select><b)html"
          u8R"html(r><br><select style="height: 12px; border: 2px solid #c35"><option>One<option )html"
          u8R"html(selected>Second option<option>3</select> <select style="box-shadow: 3px 3px #8)html"
          u8R"html(88; color: #c35"><option>One<option selected>Second option<option>3</select> <)html"
          u8R"html(select style="background: linear-gradient(#fff, #9cf); width: 90px"><option>On)html"
          u8R"html(e<option selected>Second option<option>3</select><br><br><select style="appear)html"
          u8R"html(ance: base-select"><option>One<option selected>Second option<option>3</select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "rounded menus",
      utf8_string(style)
        + u8R"html(<select style="appearance: none; border-radius: 30px; height: 40px; font-size:)html"
          u8R"html( 24px"><option>One<option selected>Second option<option>3</select> <select sty)html"
          u8R"html(le="appearance: none; border-radius: 50%; border-width: 4px"><option>One<optio)html"
          u8R"html(n selected>Second option<option>3</select> <select style="appearance: none; bo)html"
          u8R"html(rder-radius: 12px; padding: 6px"><option>One<option selected>Second option<opt)html"
          u8R"html(ion>3</select><br><select><option>y&#x301;&#x323;g<option selected>&Aring;g&#x)html"
          u8R"html(323;</select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "grouped menus",
      utf8_string(style)
        + u8R"html(<select><optgroup label=Group><option>In a group</optgroup></select> <select><)html"
          u8R"html(option>Short<optgroup label=G><option selected>Grouped option</optgroup></sele)html"
          u8R"html(ct><br><select><option style="direction: rtl; unicode-bidi: bidi-override" sel)html"
          u8R"html(ected>abc (1)<option>A wider option</select> <select style="text-transform: up)html"
          u8R"html(percase"><option>upper</select> <select style="align-items: start; height: 40p)html"
          u8R"html(x"><option>top</select> <select style="align-items: end; height: 40px"><option)html"
          u8R"html(>bottom</select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "low menus",
      utf8_string(style)
        + u8R"html(<select style="appearance: none; height: 14px; font-size: 24px"><option>One<op)html"
          u8R"html(tion selected>Second option<option>3</select><br><br><select style="appearance)html"
          u8R"html(: none; height: 22px; padding: 6px; font-size: 24px"><option>One<option select)html"
          u8R"html(ed>Second option<option>3</select>)html");
  }

  TEST_CASE("FragmentPainting: buttons match the render tree's", "[FragmentPainting][html-buttons]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" }<)html"
      u8R"html(/style>)html";
    CheckFragmentPaintingMatchesRenderTree(
      "buttons",
      utf8_string(style)
        + u8R"html(<button>Button</button> <input type=button value="Input"> <input type=submit> )html"
          u8R"html(<input type=reset><br><button disabled>Disabled</button> <input type=button di)html"
          u8R"html(sabled value="Disabled"> <button style="width: 90px; height: 50px">Mid</button)html"
          u8R"html(><br><button><b>Rich</b> <i>content</i></button> <button style="appearance: no)html"
          u8R"html(ne">Plain</button> <button></button> <button style="outline: auto">Ring</butto)html"
          u8R"html(n>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "styled buttons",
      utf8_string(style)
        + u8R"html(<button style="border: 3px solid #238; background: #dde4ff; border-radius: 9px)html"
          u8R"html(">Styled</button> <button style="height: 12px; border: 2px solid #c35; padding)html"
          u8R"html(: 0">Low<br>text</button> <input type=button value="Clipped text" style="width)html"
          u8R"html(: 50px; height: 14px; border: 6px solid #9cf; padding: 0"> <input type=button )html"
          u8R"html(value="Rounded clip" style="width: 60px; border: 2px solid; border-radius: 12p)html"
          u8R"html(x; padding: 0"><br><br><button style="box-shadow: 3px 3px 2px #888; background)html"
          u8R"html(: #fff">Shadow</button> <button style="overflow: hidden; width: 50px; white-sp)html"
          u8R"html(ace: nowrap">Hidden words</button> <button style="background: linear-gradient()html"
          u8R"html(#fff, #9cf)">Gradient</button>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "buttons in blocks",
      utf8_string(style)
        + u8R"html(<button style="display: block; width: 100%">Block</button><button style="float)html"
          u8R"html(: right">Float</button><div style="display: flex; gap: 4px; height: 40px"><but)html"
          u8R"html(ton>Item</button><input type=button value=Item></div><button><div style="backg)html"
          u8R"html(round: #fc9">Block in</div><div style="background: #9fc; margin: 4px">Block</d)html"
          u8R"html(iv></button> <button style="position: relative; width: 90px; height: 40px">Rel)html"
          u8R"html(<span style="position: absolute; right: 0; top: 0; background: #f9c">abs</span)html"
          u8R"html(></button> <input type=button value="Rtl" dir=rtl style="width: 70px">)html");
  }

  TEST_CASE("FragmentPainting: text fields match the render tree's", "[FragmentPainting][html-text-fields]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" }<)html"
      u8R"html(/style>)html";
    CheckFragmentPaintingMatchesRenderTree(
      "text fields",
      utf8_string(style)
        + u8R"html(<input value="Typed text"> <input placeholder="Placeholder"><br><input type=se)html"
          u8R"html(arch value="find" size=10> <input type=number value=42 style="width: 80px"><br)html"
          u8R"html(><input type=password value="secret" size=8> <input disabled value="Disabled" )html"
          u8R"html(size=10><br><textarea rows=3 cols=16>Several lines of text in an area that wra)html"
          u8R"html(ps</textarea> <textarea rows=2 cols=9 placeholder="Hold"></textarea>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "styled text fields",
      utf8_string(style)
        + u8R"html(<input value="Styled" style="border: 3px solid #238; background: #dde4ff; bord)html"
          u8R"html(er-radius: 9px; padding: 4px"> <input value="Clipped" style="height: 9px; bord)html"
          u8R"html(er: 2px solid #c35; padding: 0"><br><input type=search value="Low" style="heig)html"
          u8R"html(ht: 8px; border: 2px solid #283; padding: 0"> <input type=number value=7 style)html"
          u8R"html(="height: 10px; border-radius: 6px; border: 2px solid"><br><input value="Shado)html"
          u8R"html(w" style="appearance: none; box-shadow: 3px 3px 2px #888; background: #fff"> <)html"
          u8R"html(textarea rows=2 cols=8 style="box-shadow: 3px 3px #888; outline: 2px solid #c3)html"
          u8R"html(5">x</textarea>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "text fields in blocks",
      utf8_string(style)
        + u8R"html(<input value="Block" style="display: block"><textarea rows=2 cols=10 style="fl)html"
          u8R"html(oat: right">Float</textarea><div style="display: flex; gap: 4px"><input value=)html"
          u8R"html("item" size=6><input type=search value="item" size=6></div><input type=number )html"
          u8R"html(value=3 style="display: block; height: 12px; width: 90px; border: 1px solid"><)html"
          u8R"html(div dir=rtl><input type=search value="right"></div><input style="position: rel)html"
          u8R"html(ative; left: 9px" placeholder="Moved"><input value="dark" style="color-scheme:)html"
          u8R"html( dark; display: block">)html");
    // A low field's text shows over its borders as far as the container of its text and buttons reaches.
    CheckFragmentPaintingMatchesRenderTree(
      "low text fields",
      utf8_string(style)
        + u8R"html(<style>input { display: block; box-sizing: content-box; margin: 8px 0; padding)html"
          u8R"html(: 0; height: 8px; border: 7px solid #9cf; font-size: 16px }</style><input type)html"
          u8R"html(=number value="1234567890"><input type=search value="gj|gj|()"><input value="g)html"
          u8R"html(j|gj|()"><input type=search value="gj|()" style="border-radius: 8px">)html");
    // The theme draws their focus rings.
    CheckFragmentPaintingMatchesRenderTree(
      "focused text fields",
      utf8_string(style)
        + u8R"html(<input id=focused value="Focused" style="caret-color: transparent"><br><br><in)html"
          u8R"html(put value="Ringed" style="outline: auto"><br><br><textarea rows=2 cols=9 style)html"
          u8R"html(="outline: auto">Area</textarea> <input type=search value="x" size=6 style="ou)html"
          u8R"html(tline: auto; appearance: none">)html",
      {},
      [](web::Document &document)
      {
        Downcast<web::HTMLElement>(static_cast<web::Element &>(*document.GetElementById(u8"focused")))
          .Focus();
        // Focusing it selects its text, which the render tree shows once rendering is updated.
        document.Selection().UpdateAppearance();
      });
  }

  TEST_CASE("FragmentPainting: a text field clips its decorations by its own overflow",
            "[FragmentPainting][html-text-fields]")
  {
    // The render tree clips it to its control clip instead, which reaches over its borders as far as the
    // container of its text and spin button does (KNOWN-ISSUES.md).
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } input { display: block; width: 80px; height: 10px; )html"
      u8R"html(margin: 0; padding: 0; border: 4px solid #00f; overflow: hidden }</style><input type=number value=7>)html");
    (void)renderTree;
    auto bordersAreWhole = true;
    for (uint32 x = 0u; x < 88u; ++x)
    {
      for (auto y : {1u, 2u, 15u, 16u})
      {
        bordersAreWhole &= painted.Pixels[y * painted.Width + x] == Array<uint8, 4> {0, 0, 255, 255};
      }
    }
    CHECK(bordersAreWhole);
  }
}
