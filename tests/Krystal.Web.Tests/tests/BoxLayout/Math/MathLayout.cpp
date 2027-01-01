#include "Krystal.Web/BoxLayout/Math/MathLayout.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"

namespace krys::web::layout::tests
{
  namespace
  {
    /// @brief Lays @p body out with both engines, in a font with a MATH table and in one with none, and
    /// compares them.
    void CheckMathLayoutMatchesRenderTree(utf8_stringview body) noexcept
    {
      for (const auto *font : {u8"20px math", u8"16px/20px 'Liberation Sans'"})
      {
        INFO(reinterpret_cast<const char *>(font));
        auto markup = utf8_string(u8"<!DOCTYPE html><style>body { margin: 8px; font: ");
        markup += font;
        markup += u8" } math { font-family: inherit }</style>";
        markup += body;
        css::tests::ResolverFixture fixture {krys::move(markup)};
        CheckDocumentLayoutMatchesRenderTree(*fixture.Document);
      }
    }

    /// @brief The fragments of @p body in 10px Ahem, whose characters are 10px squares.
    KRYS_NODISCARD utf8_string MathFragmentDump(utf8_stringview body) noexcept
    {
      css::tests::ResolverFixture fixture {AhemDocument(u8"math { font-family: Ahem }", body)};
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      return DumpFragmentTree(LayoutBoxTree(tree, LayoutSize(800_lu, 600_lu)), tree);
    }
  }

  TEST_CASE("RecordPaintedBounds: formulas and what's around them have bounds, with room for what they draw",
            "[Painting][MathLayout][RecordPaintedBounds]")
  {
    css::tests::ResolverFixture fixture {
      utf8_string(u8"<!DOCTYPE html><style>math { font: 20px math }</style><div><math><mfrac><mi>a</mi>")
      + u8"<mi>b</mi></mfrac><msqrt><mi>x</mi></msqrt><mrow><mo>(</mo><mfrac><mi>a</mi><mi>b</mi></mfrac>"
      + u8"<mo>)</mo></mrow><menclose notation='circle longdiv'><mi>x</mi></menclose></math></div>"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto root = LayoutBoxTree(tree, LayoutSize(800_lu, 600_lu));
    painting::RecordPaintedBounds(root);

    auto rules = 0;
    auto operators = 0;
    auto enclosed = 0;
    const auto check = [&](const auto &self, const BoxFragment &fragment) -> void
    {
      REQUIRE(fragment.PaintedBounds);
      if (const auto &math = fragment.RareData().Math)
      {
        const auto &drawing = math->Drawing;
        if (drawing.Rule)
        {
          ++rules;
          CHECK(fragment.PaintedBounds->Contains(
            LayoutRect(drawing.Rule->Start, LayoutSize(drawing.Rule->Length, drawing.Rule->Thickness))));
        }
        if (drawing.Operator)
        {
          ++operators;
          CHECK(fragment.PaintedBounds->Contains(LayoutRect(
            drawing.OperatorOffset, LayoutSize(drawing.Operator->Width(),
                                               drawing.Operator->Ascent() + drawing.Operator->Descent()))));
        }
        if (drawing.EnclosedRect)
        {
          ++enclosed;
          // The curve on its left is ten rules wide.
          auto drawn = *drawing.EnclosedRect;
          drawn.InflateX(MathLongDivisionSpace * MencloseRuleThickness(fragment.GeneratingBox->Style()));
          CHECK(fragment.PaintedBounds->Contains(drawn));
        }
      }
      for (const auto &child : fragment.Children.Items())
      {
        self(self, child);
      }
    };
    check(check, root);
    CHECK(rules >= 2);
    CHECK(operators >= 1);
    CHECK(enclosed == 1);
  }

  TEST_CASE("MathLayout: rows, tokens and spaces match the render tree",
            "[Layout][MathLayout][mathml-core:layout-algorithms]")
  {
    SECTION("tokens")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mi>x</mi><mo>+</mo><mn>12</mn><mi> </mi><mi></mi><mtext>a b  c</mtext><)html"
        u8R"html(ms>s</ms></math>)html");
    }

    SECTION("html in tokens")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mi>x</mi>text<mrow>text</mrow><span>html</span><mi><b>b</b> c <span>d</)html"
        u8R"html(span></mi></math>)html");
    }

    SECTION("spaces")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mspace width=10px height=20px></mspace><mspace width=10px height=5px de)html"
        u8R"html(pth=5px style="padding:1px 2px 3px 4px;border:2px solid;margin:5px 6px 7px 8px)html"
        u8R"html("></mspace><mspace width=-5px height=-5px></mspace><mi>x</mi></math>)html");
    }

    SECTION("no content")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math></math><math display=block></math><math><mrow></mrow><msqrt></msqrt></ma)html"
        u8R"html(th>)html");
    }

    SECTION("row edges")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mrow style="padding:1px 2px 3px 4px;border:2px solid;margin:5px 6px 7px)html"
        u8R"html( 8px"><mi>x</mi><mo>(</mo></mrow></math><math dir=rtl><mrow style="padding:1px)html"
        u8R"html( 2px 3px 4px;border:2px solid;margin:5px 6px 7px 8px"><mi>x</mi><mo>(</mo></mr)html"
        u8R"html(ow></math>)html");
    }

    SECTION("padded")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mpadded height=30px lspace=4px voffset=3px style="padding:1px 2px 3px 4)html"
        u8R"html(px;border:2px solid;margin:5px 6px 7px 8px"><mi style="margin:3px 5px 7px 9px")html"
        u8R"html(>x</mi></mpadded><mpadded height=0px depth=0px><mspace width=10px height=20px>)html"
        u8R"html(</mspace></mpadded><mpadded voffset=-50px></mpadded></math>)html");
    }

    SECTION("padded right to left")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math dir=rtl><mpadded width=60px height=30px lspace=4px voffset=3px style="pa)html"
        u8R"html(dding:1px 2px 3px 4px;border:2px solid;margin:5px 6px 7px 8px"><mi style="marg)html"
        u8R"html(in:3px 5px 7px 9px">x</mi></mpadded></math>)html");
    }

    SECTION("elements that act as rows")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><semantics><mi>x</mi><annotation>foo</annotation></semantics><maction><m)html"
        u8R"html(i>a</mi><mi>b</mi></maction><mphantom><mi>q</mi></mphantom><merror><mi>q</mi><)html"
        u8R"html(/merror><foo><mi>q</mi></foo></math>)html");
    }

    SECTION("generated content")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<style>mi::before { content: "c" } mrow::before, math::after, mtd::before { co)html"
        u8R"html(ntent: "d" }</style><math><mrow><mi>x</mi></mrow><mtable><mtr><mtd><mi>a</mi><)html"
        u8R"html(/mtd></mtr></mtable></math>)html");
    }

    SECTION("displays")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mrow><mi style="display:inline-block">x</mi><mi style="display:inline">)html"
        u8R"html(y</mi><mrow style="display:contents"><mi>z</mi><mi style="float:left">z</mi></)html"
        u8R"html(mrow></mrow><mrow style="display:none"><mi>x</mi></mrow><mi style="display:blo)html"
        u8R"html(ck">a</mi></math>)html");
    }

    SECTION("floats")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mrow><mi style="float:left">x</mi><mi style="float:right">y</mi></mrow>)html"
        u8R"html(</math>)html");
    }

    SECTION("positioned children")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mrow><mi style="position:absolute">x</mi><mi>y</mi></mrow></math><math )html"
        u8R"html(style="position:relative;padding:4px"><mi>y</mi><mi style="position:absolute;t)html"
        u8R"html(op:1px;left:3px">x</mi><mi style="position:relative;top:2px;left:3px">y</mi></)html"
        u8R"html(math>)html");
    }

    SECTION("static positions")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math dir=rtl><mi>y</mi><mi style="position:absolute">x</mi></math><math displ)html"
        u8R"html(ay=block><mi>y</mi><mi style="position:absolute">x</mi></math>)html");
    }

    SECTION("sizes")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math style="width:200px"><mi>x</mi></math><math><mrow style="width:100px;heig)html"
        u8R"html(ht:50px"><mi>x</mi></mrow><mfrac style="width:100px;height:80px"><mi>x</mi><mi)html"
        u8R"html(>y</mi></mfrac><msqrt style="width:100px"><mi>x</mi></msqrt><msup style="width)html"
        u8R"html(:100px"><mi>x</mi><mi>y</mi></msup><mover style="width:100px"><mi>x</mi><mi>y<)html"
        u8R"html(/mi></mover><mi style="width:50px">z</mi></math>)html");
    }

    SECTION("columns")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math style="columns:2"><mi>xyz</mi></math><math><mi style="columns:2;width:10)html"
        u8R"html(0px">xyz zyx</mi></math>)html");
    }

    SECTION("rows with no baseline")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mrow style="height:20px"></mrow><mi>x</mi></math>)html");
    }

    SECTION("baselines between pixels")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mrow><mi style="margin-top:3.4px">x</mi></mrow><mi>y</mi></math>)html");
    }
  }

  TEST_CASE("MathLayout: formulas in other layouts match the render tree",
            "[Layout][MathLayout][mathml-core:layout-algorithms]")
  {
    SECTION("block")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math display=block style="padding:1px 2px 3px 4px;border:2px solid;margin:5px)html"
        u8R"html( 6px 7px 8px"><mi style="margin:3px 5px 7px 9px">x</mi><mo>=</mo><mi>y</mi></m)html"
        u8R"html(ath><math display=block style="width:200px;margin:auto"><mi>x</mi></math>)html");
    }

    SECTION("block right to left")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math display=block dir=rtl style="padding:1px 20px 3px 40px"><mspace width=50)html"
        u8R"html(px height=10px style="margin:3px 5px 7px 9px"></mspace><mspace width=20px heig)html"
        u8R"html(ht=20px></mspace></math>)html");
    }

    SECTION("block wider than its container")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<div style="width:20px"><math display=block style="padding:1px 2px 3px 4px;bor)html"
        u8R"html(der:2px solid;margin:5px 6px 7px 8px"><mi>x</mi><mo>=</mo><mi>y</mi></math></d)html"
        u8R"html(iv>)html");
    }

    SECTION("text around")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<div style="text-align:center">a <math><mi>x</mi></math> b<math display=block>)html"
        u8R"html(<mtext>x y</mtext></math></div><p style="line-height:40px">a <math style="vert)html"
        u8R"html(ical-align:top"><mfrac><mi>x</mi><mi>y</mi></mfrac></math> b)html");
    }

    SECTION("flex and grid items")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<div style="display:flex"><math><mi>x</mi><mo>=</mo></math><math display=block)html"
        u8R"html(><mi>x</mi></math></div><div style="display:grid;grid-template-columns:auto au)html"
        u8R"html(to"><math><mi>x</mi></math><math display=block><mi>x</mi></math></div>)html");
    }

    SECTION("shrinking to fit")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<div style="float:left"><math display=block><mroot><mi>x</mi><mn>12</mn></mroo)html"
        u8R"html(t><msqrt><mfrac><mi>x</mi><mi>y</mi></mfrac></msqrt><mo>(</mo><munderover><mi>)html"
        u8R"html(x</mi><mi>xyz</mi><mi>y</mi></munderover><msubsup><mi>x</mi><mi>xyz</mi><mi>y<)html"
        u8R"html(/mi></msubsup></math>a</div><div style="clear:both;width:min-content"><math><m)html"
        u8R"html(frac><mi>x</mi><mi>yzyzyz</mi></mfrac><mo>&#x2062;</mo><mpadded width=30px></m)html"
        u8R"html(padded></math></div>)html");
    }

    SECTION("beside a float")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<div style="float:left;width:50px;height:60px"></div><math display=block><mi>x)html"
        u8R"html(</mi></math>)html");
    }

    SECTION("table cells")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<table><tr><td><math><mi>x</mi></math><td>z<math display=block><mfrac><mi>x</m)html"
        u8R"html(i><mi>y</mi></mfrac></math></table>)html");
    }

    SECTION("clipped")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math style="overflow:hidden;width:5px"><mi>xyz</mi></math><math style="contai)html"
        u8R"html(n:size;width:50px;height:50px"><mi>x</mi></math>)html");
    }

    SECTION("shrinking to fit margins")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<div style="float:left"><math display=block><mi style="margin:1px 5px 7px 9px")html"
        u8R"html(>x</mi></math></div>)html");
    }
  }

  TEST_CASE("MathLayout: operators match the render tree",
            "[Layout][MathLayout][mathml-core:layout-algorithms]")
  {
    SECTION("spacing")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mo style="padding:1px 2px 3px 4px;border:2px solid;margin:5px 6px 7px 8)html"
        u8R"html(px">=</mo><mo style="padding:1px 2px 3px 4px;border:2px solid;margin:5px 6px 7)html"
        u8R"html(px 8px">−</mo><mo style="padding:1px 2px 3px 4px;border:2px solid;margin:5px 6)html"
        u8R"html(px 7px 8px">(</mo><mo lspace=20px rspace=1px>*</mo></math>)html");
    }

    SECTION("spacing right to left")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math dir=rtl><mo style="padding:1px 2px 3px 4px;border:2px solid;margin:5px 6)html"
        u8R"html(px 7px 8px">=</mo><mo style="padding:1px 2px 3px 4px;border:2px solid;margin:5)html"
        u8R"html(px 6px 7px 8px">−</mo><mo style="padding:1px 2px 3px 4px;border:2px solid;marg)html"
        u8R"html(in:5px 6px 7px 8px">(</mo><mo lspace=20px rspace=1px>*</mo></math>)html");
    }

    SECTION("invisible")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mi>x</mi><mo>&#x2062;</mo><mi>y</mi><mo>&#x2061;</mo></math>)html");
    }

    SECTION("stretched in a row")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mo stretchy=false>(</mo><mo minsize=60px>(</mo><mo maxsize=10px>(</mo><)html"
        u8R"html(mfrac><mi>x</mi><mi>y</mi></mfrac><mo symmetric=false>(</mo><mo>|</mo></math>)html");
    }

    SECTION("alone in a row")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mo>(</mo></math><math><mo>(</mo><mo>)</mo></math>)html");
    }

    SECTION("embellished")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mrow><msup><mo>)</mo><mn>2</mn></msup><mfrac><mi>x</mi><mi>y</mi></mfra)html"
        u8R"html(c><mfrac><mo>(</mo><mn>2</mn></mfrac></mrow></math>)html");
    }

    SECTION("large")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mstyle displaystyle=true><mo>∑</mo><mo>∫</mo></mstyle><mo>∑</mo></math>)html");
    }

    SECTION("stretched across")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mover><mi>xyzxyz</mi><mo>→</mo></mover><munder><mo>→</mo><mi>xyzxyz</mi)html"
        u8R"html(></munder><mover><mo>→</mo><mo>⏞</mo></mover></math>)html");
    }

    SECTION("stretched across twice")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mover><munder><mo>→</mo><mi>a</mi></munder><mi>xyzxyzxyzxyz</mi></mover)html"
        u8R"html(></math>)html");
    }
  }

  TEST_CASE("MathLayout: fractions and roots match the render tree",
            "[Layout][MathLayout][mathml-core:layout-algorithms]")
  {
    SECTION("fractions")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mfrac style="padding:1px 2px 3px 4px;border:2px solid;margin:5px 6px 7p)html"
        u8R"html(x 8px"><mi style="margin:3px 5px 7px 9px">x</mi><mn>123</mn></mfrac><mfrac lin)html"
        u8R"html(ethickness=0><mi>x</mi><mi>y</mi></mfrac><mfrac linethickness=5px><mi>x</mi><m)html"
        u8R"html(i>y</mi></mfrac></math>)html");
    }

    SECTION("display fractions")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math display=block><mfrac><mi>x</mi><mfrac><mi>x</mi><mi>y</mi></mfrac></mfra)html"
        u8R"html(c><mfrac linethickness=0><mi>x</mi><mi>y</mi></mfrac></math>)html");
    }

    SECTION("square roots")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><msqrt style="padding:1px 2px 3px 4px;border:2px solid;margin:5px 6px 7p)html"
        u8R"html(x 8px"><mi style="margin:3px 5px 7px 9px">x</mi><mn>123</mn></msqrt></math><ma)html"
        u8R"html(th display=block><msqrt><mfrac><mi>x</mi><mi>y</mi></mfrac></msqrt></math>)html");
    }

    SECTION("roots with indices")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mroot style="padding:1px 2px 3px 4px;border:2px solid;margin:5px 6px 7p)html"
        u8R"html(x 8px"><mi style="margin:3px 5px 7px 9px">x</mi><mn style="margin:3px 5px 7px )html"
        u8R"html(9px">123</mn></mroot></math><math display=block><mroot><mfrac><mi>x</mi><mi>y<)html"
        u8R"html(/mi></mfrac><mn>3</mn></mroot></math>)html");
    }

    SECTION("roots right to left")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math dir=rtl><mroot style="padding:1px 2px 3px 4px;border:2px solid;margin:5p)html"
        u8R"html(x 6px 7px 8px"><mi style="margin:3px 5px 7px 9px">x</mi><mn style="margin:3px )html"
        u8R"html(5px 7px 9px">123</mn></mroot><msqrt><mi>x</mi><mi>y</mi></msqrt></math>)html");
    }

    SECTION("too few children")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mfrac><mi>x</mi></mfrac><mroot><mi>x</mi></mroot><msub><mi>x</mi></msub)html"
        u8R"html(><munder><mi>x</mi></munder><mmultiscripts><mi>x</mi><mi>x</mi></mmultiscripts)html"
        u8R"html(></math>)html");
    }

    SECTION("a numerator above its bar's top")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mfrac><mi style="margin-top:-50px">x</mi><mi>y</mi></mfrac><mi>z</mi></)html"
        u8R"html(math>)html");
    }

    SECTION("margins on both")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mfrac><mi style="margin:3px 5px 7px 9px">x</mi><mi style="margin:3px 5p)html"
        u8R"html(x 7px 19px">x</mi></mfrac></math>)html");
    }
  }

  TEST_CASE("MathLayout: scripts and limits match the render tree",
            "[Layout][MathLayout][mathml-core:layout-algorithms]")
  {
    SECTION("scripts")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><msubsup style="padding:1px 2px 3px 4px;border:2px solid;margin:5px 6px )html"
        u8R"html(7px 8px"><mi style="margin:3px 5px 7px 9px">x</mi><mn style="margin:3px 5px 7p)html"
        u8R"html(x 9px">1</mn><mi style="margin:3px 5px 7px 9px">y</mi></msubsup><msub><mi>x</m)html"
        u8R"html(i><mi>i</mi></msub><msup><mi>x</mi><mi>i</mi></msup></math>)html");
    }

    SECTION("scripts right to left")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math dir=rtl><msubsup style="padding:1px 2px 3px 4px;border:2px solid;margin:)html"
        u8R"html(5px 6px 7px 8px"><mi style="margin:3px 5px 7px 9px">x</mi><mn style="margin:3p)html"
        u8R"html(x 5px 7px 9px">1</mn><mi style="margin:3px 5px 7px 9px">y</mi></msubsup></math)html"
        u8R"html(>)html");
    }

    SECTION("multiscripts")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mmultiscripts><mi>x</mi><mi>a</mi><mi>b</mi><mi>a</mi><mi>b</mi><mpresc)html"
        u8R"html(ripts/><mi>c</mi><none/><none/><mi>dd</mi></mmultiscripts></math>)html");
    }

    SECTION("multiscripts right to left")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math dir=rtl><mmultiscripts><mi>x</mi><mi>a</mi><mi>bb</mi><mprescripts/><mi>)html"
        u8R"html(c</mi><none/></mmultiscripts></math>)html");
    }

    SECTION("invalid multiscripts")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mmultiscripts><mi>x</mi><mprescripts/><mi>c</mi><none/><mprescripts/></)html"
        u8R"html(mmultiscripts><mmultiscripts><mprescripts/></mmultiscripts></math>)html");
    }

    SECTION("slanted bases")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math display=block><msub><mo>∫</mo><mn>0</mn></msub><msubsup><mo>∫</mo><mn>0<)html"
        u8R"html(/mn><mn>1</mn></msubsup></math>)html");
    }

    SECTION("limits")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math display=block><munderover style="padding:1px 2px 3px 4px;border:2px soli)html"
        u8R"html(d;margin:5px 6px 7px 8px"><mo style="margin:3px 5px 7px 9px">∑</mo><mn style=")html"
        u8R"html(margin:3px 5px 7px 9px">1</mn><mi style="margin:3px 5px 7px 9px">y</mi></munde)html"
        u8R"html(rover><munderover><mi style="margin:3px 5px 7px 9px">x</mi><mn style="margin:3)html"
        u8R"html(px 5px 7px 9px">1</mn><mi style="margin:3px 5px 7px 9px">y</mi></munderover><m)html"
        u8R"html(under><mo>→</mo><mi>y</mi></munder></math>)html");
    }

    SECTION("moved limits")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><munderover><mo>∑</mo><mi>i</mi><mn>10</mn></munderover><munder><mo>∑</m)html"
        u8R"html(o><mi>i</mi></munder><mover><mo>∑</mo><mi>i</mi></mover></math>)html");
    }

    SECTION("accents")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mover accent=true><mi>x</mi><mo>^</mo></mover><mover accent=false><mi>x)html"
        u8R"html(</mi><mo>^</mo></mover><mover><mi>x</mi><mo>^</mo></mover><munder accentunder=)html"
        u8R"html(true><mi>x</mi><mo>_</mo></munder><munder><mi>x</mi><mo>_</mo></munder></math>)html");
    }

    SECTION("cramped superscripts")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><msqrt><msup><mspace width=10px height=0px></mspace><mi>y</mi></msup></m)html"
        u8R"html(sqrt><msup><mspace width=10px height=0px></mspace><mi>y</mi></msup></math>)html");
    }

    SECTION("a base narrower than its slant")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math display=block><msubsup><mo style="margin-right:-15px">∫</mo><mn>0</mn><m)html"
        u8R"html(n>1</mn></msubsup></math>)html");
    }

    SECTION("prescript delimiters as scripts and base")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><msub><mi>x</mi><mprescripts/></msub><msubsup><mi>x</mi><mi>x</mi><mpres)html"
        u8R"html(cripts/></msubsup><mmultiscripts><mprescripts/><mi>a</mi><mi>b</mi></mmultiscr)html"
        u8R"html(ipts></math>)html");
    }
  }

  TEST_CASE("MathLayout: tables and enclosures match the render tree",
            "[Layout][MathLayout][mathml-core:layout-algorithms]")
  {
    SECTION("tables")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mtable style="border:1px solid;margin:3px"><mtr><mtd>a<mtd><mi>b</mi></)html"
        u8R"html(mtr><mtr><mtd><mi>b</mi></mtable><mi>z</mi></math>)html");
    }

    SECTION("stretched beside a table")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><mo>(</mo><mtable><mtr><mtd><mi>a</mi></mtd></mtr><mtr><mtd><mi>b</mi></)html"
        u8R"html(mtd></mtr></mtable><mo>)</mo></math>)html");
    }

    SECTION("boxes and circles")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><menclose notation="box circle" style="padding:1px 2px 3px 4px;border:2p)html"
        u8R"html(x solid;margin:5px 6px 7px 8px"><mi style="margin:3px 5px 7px 9px">x</mi></men)html"
        u8R"html(close><menclose notation="roundedbox"><mi>x</mi></menclose></math>)html");
    }

    SECTION("long division and strikes")
    {
      CheckMathLayoutMatchesRenderTree(
        u8R"html(<math><menclose><mi>x</mi></menclose><menclose notation="longdiv left"><mi>x</)html"
        u8R"html(mi></menclose><menclose notation="updiagonalstrike"><mi>x</mi></menclose><menc)html"
        u8R"html(lose notation="right bottom"><mi>x</mi></menclose><menclose notation=""><mi>x<)html"
        u8R"html(/mi></menclose></math>)html");
    }
  }

  TEST_CASE("MathLayout: where the render tree is wrong", "[Layout][MathLayout]")
  {
    SECTION("sizes limit formulas")
    {
      CHECK(MathFragmentDump(
              u8R"html(<math id=a style="min-width: 100px"><mspace width=10px height=5px></mspace></m)html"
              u8R"html(ath><math id=b style="max-width: 10px"><mspace width=30px height=5px></mspace>)html"
              u8R"html(</math>)html")
            == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x10
    body at (0,0) size 800x10
      line at (0,0) size 800x10
        math#a at (0,3) size 100x5
        math#b at (100,3) size 10x5
      math#a at (0,3) size 100x5
        mspace at (0,0) size 10x5
      math#b at (100,3) size 10x5
        mspace at (0,0) size 30x5
)");
    }

    SECTION("size containment ignores the content")
    {
      CHECK(MathFragmentDump(
              u8R"html(<math style="contain: size"><mspace width=10px height=5px></mspace></math>)html")
            == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x10
    body at (0,0) size 800x10
      line at (0,0) size 800x10
        math at (0,3) size 0x0
      math at (0,3) size 0x0
        mspace at (0,0) size 10x5
)");
    }

    SECTION("percentages size spaces, stretching what's over them, again once a scrollbar narrows them")
    {
      CHECK(MathFragmentDump(
              u8R"html(<div style="overflow: auto; width: 200px; height: 20px"><math display=block st)html"
              u8R"html(yle="width: 100%; font-family: math"><mover style="width: 100%"><mspace style=)html"
              u8R"html("width: 100%" height=50px></mspace><mo lspace=0 rspace=0>→</mo></mover></math>)html"
              u8R"html(</div>)html")
            == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x20
    body at (0,0) size 800x20
      div at (0,0) size 200x20
        math at (0,0) size 179x54
          mover at (0,0) size 179x53.9375
            mspace at (0,3.9375) size 179x50
            mo at (0,0.671875) size 179x3.265625
              (anonymous) at (0,0) size 6.71875x4
                line at (0,0) size 6.71875x4
                  "→" at (0,-1) size 6.71875x7
)");
    }

    SECTION("pairs of scripts after a slanted base take their whole width")
    {
      auto dump = MathFragmentDump(
        u8R"html(<div style="float: left; font: 20px math"><math display=block style="font-fami)html"
        u8R"html(ly: math"><mmultiscripts><mo>∫</mo><mspace width=40px height=5px></mspace)html"
        u8R"html(><none/><mspace width=30px height=5px></mspace><none/></mmultiscripts>)html"
        u8R"html(</math></div>)html");
      CHECK(dump == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x50.09375
    body at (0,0) size 800x0
      div at (0,0) size 82.53125x50.09375
        math at (0,0) size 82.53125x50.09375
          mmultiscripts at (0,0) size 82.53125x50.09375
            mo at (0,0) size 21.734375x46.90625
              (anonymous) at (0,0) size 20.625x20
                line at (0,0) size 20.625x20
                  "∫" at (0,0) size 13.671875x20
            mspace at (10.9375,45.09375) size 40x5
            none at (21.734375,4.59375) size 0x0
            mspace at (51.734375,45.09375) size 30x5
            none at (62.53125,4.59375) size 0x0
)");
    }

    SECTION("sizes apply as they do to any box")
    {
      CHECK(MathFragmentDump(
              u8"<math><mrow style=\"box-sizing: border-box; width: 50px; height: 20px; padding: 5px\">"
              u8"<mspace width=10px height=5px></mspace></mrow><mo style=\"width: 40px; height: 30px\">"
              u8"&#x2212;</mo></math>")
            == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x32
    body at (0,0) size 800x32
      line at (0,0) size 800x32
        math at (0,0) size 90x32
      math at (0,0) size 90x32
        mrow at (0,0) size 50x20
          mspace at (5,5) size 10x5
        mo at (50,2) size 40x30
          (anonymous) at (2.21875,0) size 35.5625x10
            line at (0,0) size 35.5625x10
              "−" at (0,0) size 10x10
)");
    }

    SECTION("layout containment hides the baseline")
    {
      CHECK(MathFragmentDump(
              u8R"html(<math style="contain: layout"><mspace width=10px height=5px depth=5px></mspace)html"
              u8R"html(></math>x)html")
            == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x12
    body at (0,0) size 800x12
      line at (0,0) size 800x12
        math at (0,0) size 10x10
        "x" at (10,2) size 10x10
      math at (0,0) size 10x10
        mspace at (0,0) size 10x10
)");
    }

    SECTION("an inline block sits on its last formula's baseline")
    {
      CHECK(MathFragmentDump(
              u8R"html(<div style="display: inline-block"><math display=block><mspace width=10px heig)html"
              u8R"html(ht=20px depth=10px></mspace></math></div>x)html")
            == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x30
    body at (0,0) size 800x30
      line at (0,0) size 800x30
        div at (0,0) size 10x30
        "x" at (10,12) size 10x10
      div at (0,0) size 10x30
        math at (0,0) size 10x30
          mspace at (0,0) size 10x30
)");
    }

    SECTION("a formula in vertical text is as high as its content")
    {
      CHECK(MathFragmentDump(
              u8R"html(<div style="writing-mode: vertical-lr"><math><mspace width=30px height=20px></)html"
              u8R"html(mspace></math></div>)html")
            == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x20
    body at (0,0) size 800x20
      div at (0,0) size 30x20
        line at (0,0) size 30x20
          math at (0,0) size 30x20
        math at (0,0) size 30x20
          mspace at (0,0) size 30x20
)");
    }
  }

  TEST_CASE("MathLayout: invisible operators take no room and hide their text", "[Layout][MathLayout]")
  {
    css::tests::ResolverFixture fixture {
      AhemDocument(u8"math { font-family: Ahem }",
                   u8"<div style=\"float: left\"><math><mn>1</mn><mo>&#x2062;</mo><mn>2</mn></math></div>")};
    CheckDocumentLayoutMatchesRenderTree(*fixture.Document);
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, LayoutSize(800_lu, 600_lu));
    const auto &div = fragments.Children.front().Children.front().Children.front();
    CHECK(div.BorderBoxRect.Width() == 20_lu);
    const auto &math = div.Children.front();
    REQUIRE(math.Children.size() == 3);
    CHECK_FALSE(math.Children[0].RareData().Math);
    REQUIRE(math.Children[1].RareData().Math);
    CHECK(math.Children[1].RareData().Math->Drawing.HidesContent);
    CHECK_FALSE(math.Children[1].RareData().Math->Drawing.Operator);
  }
}
