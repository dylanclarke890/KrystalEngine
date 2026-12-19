#include "Krystal.Web/DOM/Ranges/Range.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/DOM/TestElement.hpp"
#include "Krystal.Web/DOM/Collections/NodeList.hpp"
#include "Krystal.Web/DOM/Nodes/Comment.hpp"
#include "Krystal.Web/DOM/Nodes/DocumentFragment.hpp"
#include "Krystal.Web/DOM/Nodes/DocumentType.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/ProcessingInstruction.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/HTML/Parser/DocumentParser.hpp"

namespace krys::web::dom::tests
{
  namespace
  {
    struct RangeTestData
    {
      Ref<Document> Document;
      Ref<TestElement> Node;
      Ref<Range> Range;

      RangeTestData()
          : Document(CreateRef<HTMLDocument>()), Node(CreateRef<TestElement>(*Document)),
            Range(Document->CreateRange())
      {
      }

      /// @brief Appends @p count new elements to `Node`, returning them.
      List<Ref<TestElement>> AppendChildren(size_t count)
      {
        List<Ref<TestElement>> children;
        for (size_t i = 0uz; i < count; ++i)
        {
          children.push_back(CreateRef<TestElement>(*Document));
          REQUIRE_FALSE(Node->AppendChild(*children.back()).HasException());
        }
        return children;
      }

      /// @brief Appends `Node` to the document, so that ranges in it share the document's root.
      void Connect()
      {
        REQUIRE_FALSE(Document->AppendChild(*Node).HasException());
      }
    };

    /// @brief Whether @p range is from (@p startNode, @p startOffset) to (@p endNode, @p endOffset).
    bool RangeBoundariesAre(const Range &range, const Node &startNode, uint64 startOffset,
                            const Node &endNode, uint64 endOffset)
    {
      return range.StartContainer() == &startNode && range.StartOffset() == startOffset
             && range.EndContainer() == &endNode && range.EndOffset() == endOffset;
    }
  }

  TEST_CASE(
    "Range.createContextualFragment(): the markup parsed in the context of the start node",
    "[DOM][Range][html:the-createcontextualfragment()-method][html:dom-range-createcontextualfragment]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto parser = CreateRef<html::DocumentParser>(*document);
    parser->InputStream().Append(u8"<!DOCTYPE html><table id=t></table><p id=p>text</p>", IsEOF::Yes);
    parser->PumpTokenizer();
    auto range = document->CreateRange();

    SECTION("in a table, table rows are kept, in an implied tbody")
    {
      REQUIRE_FALSE(range->SetStart(*document->GetElementById(u8"t"), 0).HasException());
      auto fragment = range->CreateContextualFragment(u8"<tr><td>cell</td></tr>");
      REQUIRE_FALSE(fragment.HasException());
      auto *tbody = DynamicDowncast<Element>(fragment.Value()->FirstChild());
      REQUIRE(tbody);
      CHECK(tbody->LocalName() == u8"tbody");
      REQUIRE(Is<Element>(tbody->FirstChild()));
      CHECK(Downcast<Element>(*tbody->FirstChild()).LocalName() == u8"tr");
    }

    SECTION("in text, the context is its parent element")
    {
      REQUIRE_FALSE(range->SetStart(*document->GetElementById(u8"p")->FirstChild(), 1).HasException());
      auto fragment = range->CreateContextualFragment(u8"<tr><td>cell</td></tr>");
      REQUIRE_FALSE(fragment.HasException());
      // Outside a table, the row's tags are ignored.
      CHECK(fragment.Value()->TextContent() == u8"cell");
      REQUIRE(Is<Text>(fragment.Value()->FirstChild()));
    }

    SECTION("in the document or the html element, the context is a body")
    {
      for (Node *start :
           {static_cast<Node *>(document.get()), static_cast<Node *>(document->DocumentElement().get())})
      {
        REQUIRE_FALSE(range->SetStart(*start, 0).HasException());
        auto fragment = range->CreateContextualFragment(u8"<b>bold</b>");
        REQUIRE_FALSE(fragment.HasException());
        REQUIRE(Is<Element>(fragment.Value()->FirstChild()));
        CHECK(Downcast<Element>(*fragment.Value()->FirstChild()).LocalName() == u8"b");
      }
    }
  }

  TEST_CASE("Range.commonAncestorContainer: the common ancestor of its start and end nodes",
            "[DOM][Range][dom:dom-range-commonancestorcontainer][dom:get-the-common-ancestor]")
  {
    RangeTestData data;
    auto textNode1 = data.Document->CreateTextNode(u8"test1");
    auto textNode2 = data.Document->CreateTextNode(u8"test2");
    REQUIRE_FALSE(data.Node->AppendChild(*textNode1).HasException());
    REQUIRE_FALSE(data.Node->AppendChild(*textNode2).HasException());
    REQUIRE_FALSE(data.Range->SetStart(*textNode1, 0).HasException());
    REQUIRE_FALSE(data.Range->SetEnd(*textNode2, 0).HasException());
    CHECK(data.Range->CommonAncestorContainer() == data.Node);
  }

  TEST_CASE("Range.setStart() and setEnd(): set the boundary point, and the other too if it would be out of "
            "order or in another tree",
            "[DOM][Range][dom:dom-range-setstart][dom:dom-range-setend][dom:concept-range-bp-set]")
  {
    RangeTestData data;
    auto doctype = data.Document->Implementation().CreateDocumentType(u8"html", u8"", u8"").ReleaseValue();
    auto textNode = data.Document->CreateTextNode(u8"test");
    REQUIRE_FALSE(data.Node->AppendChild(*textNode).HasException());

    CHECK(data.Range->SetStart(*doctype, 0) == ExceptionCode::InvalidNodeTypeError);
    CHECK(data.Range->SetEnd(*doctype, 0) == ExceptionCode::InvalidNodeTypeError);
    CHECK(data.Range->SetStart(*textNode, 5) == ExceptionCode::IndexSizeError);
    CHECK(data.Range->SetEnd(*textNode, 5) == ExceptionCode::IndexSizeError);

    // The range starts in the document, which `Node` isn't in, so the other boundary point follows.
    SECTION("setStart()")
    {
      REQUIRE_FALSE(data.Range->SetStart(*textNode, 2).HasException());
      CHECK(RangeBoundariesAre(*data.Range, *textNode, 2, *textNode, 2));
    }

    SECTION("setEnd()")
    {
      REQUIRE_FALSE(data.Range->SetEnd(*textNode, 2).HasException());
      CHECK(RangeBoundariesAre(*data.Range, *textNode, 2, *textNode, 2));
    }

    SECTION("into another tree")
    {
      RangeTestData otherData;
      REQUIRE_FALSE(data.Range->SetStart(*otherData.Node, 0uz).HasException());
      CHECK(RangeBoundariesAre(*data.Range, *otherData.Node, 0, *otherData.Node, 0));
      REQUIRE_FALSE(data.Range->SetEnd(*data.Node, 0uz).HasException());
      CHECK(RangeBoundariesAre(*data.Range, *data.Node, 0, *data.Node, 0));
    }
  }

  TEST_CASE(
    "Range.setStartBefore(), setStartAfter(), setEndBefore() and setEndAfter(): set the boundary "
    "point before or after the node in its parent",
    "[DOM][Range][dom:dom-range-setstartbefore][dom:dom-range-setstartafter][dom:dom-range-setendbefore]"
    "[dom:dom-range-setendafter]")
  {
    RangeTestData data;
    auto doctype = data.Document->Implementation().CreateDocumentType(u8"html", u8"", u8"").ReleaseValue();
    auto orphan = data.Document->CreateElement(u8"orphan").ReleaseValue();
    auto children = data.AppendChildren(2);

    // A doctype, or a node without a parent, has no place to set the boundary point in.
    for (Node *node : {static_cast<Node *>(doctype.get()), static_cast<Node *>(orphan.get())})
    {
      CHECK(data.Range->SetStartBefore(*node) == ExceptionCode::InvalidNodeTypeError);
      CHECK(data.Range->SetStartAfter(*node) == ExceptionCode::InvalidNodeTypeError);
      CHECK(data.Range->SetEndBefore(*node) == ExceptionCode::InvalidNodeTypeError);
      CHECK(data.Range->SetEndAfter(*node) == ExceptionCode::InvalidNodeTypeError);
    }

    // The range starts in the document, which `Node` isn't in, so the other boundary point follows.
    SECTION("setStartBefore()")
    {
      REQUIRE_FALSE(data.Range->SetStartBefore(*children[1]).HasException());
      CHECK(RangeBoundariesAre(*data.Range, *data.Node, 1, *data.Node, 1));
    }

    SECTION("setStartAfter()")
    {
      REQUIRE_FALSE(data.Range->SetStartAfter(*children[0]).HasException());
      CHECK(RangeBoundariesAre(*data.Range, *data.Node, 1, *data.Node, 1));
    }

    SECTION("setEndBefore()")
    {
      REQUIRE_FALSE(data.Range->SetEndBefore(*children[1]).HasException());
      CHECK(RangeBoundariesAre(*data.Range, *data.Node, 1, *data.Node, 1));
    }

    SECTION("setEndAfter()")
    {
      REQUIRE_FALSE(data.Range->SetEndAfter(*children[0]).HasException());
      CHECK(RangeBoundariesAre(*data.Range, *data.Node, 1, *data.Node, 1));
    }
  }

  TEST_CASE("Range.collapsed and collapse(): whether its start is its end, and setting one to the other",
            "[DOM][Range][dom:dom-range-collapsed][dom:dom-range-collapse]")
  {
    RangeTestData data;
    CHECK(data.Range->Collapsed());

    auto children = data.AppendChildren(2);
    REQUIRE_FALSE(data.Range->SetStart(*children[0], 0uz).HasException());
    REQUIRE_FALSE(data.Range->SetEnd(*children[1], 0uz).HasException());
    CHECK_FALSE(data.Range->Collapsed());

    SECTION("to the start")
    {
      data.Range->Collapse(true);
      CHECK(data.Range->Collapsed());
      CHECK(RangeBoundariesAre(*data.Range, *children[0], 0, *children[0], 0));
    }

    SECTION("to the end")
    {
      data.Range->Collapse(false);
      CHECK(data.Range->Collapsed());
      CHECK(RangeBoundariesAre(*data.Range, *children[1], 0, *children[1], 0));
    }
  }

  TEST_CASE(
    "Range.selectNode() and selectNodeContents(): the node within its parent, or its contents",
    "[DOM][Range][dom:dom-range-selectnode][dom:concept-range-select][dom:dom-range-selectnodecontents]")
  {
    RangeTestData data;
    auto doctype = data.Document->Implementation().CreateDocumentType(u8"html", u8"", u8"").ReleaseValue();
    CHECK(data.Range->SelectNode(*doctype) == ExceptionCode::InvalidNodeTypeError);
    CHECK(data.Range->SelectNodeContents(*doctype) == ExceptionCode::InvalidNodeTypeError);
    CHECK(data.Range->SelectNode(*data.Document->CreateElement(u8"orphan").ReleaseValue())
          == ExceptionCode::InvalidNodeTypeError);

    auto children = data.AppendChildren(2);
    REQUIRE_FALSE(data.Range->SelectNode(*children[0]).HasException());
    CHECK(RangeBoundariesAre(*data.Range, *data.Node, 0, *data.Node, 1));
    REQUIRE_FALSE(data.Range->SelectNodeContents(*children[0]).HasException());
    CHECK(RangeBoundariesAre(*data.Range, *children[0], 0, *children[0], 0));
  }

  TEST_CASE(
    "Range.deleteContents(), extractContents() and cloneContents(): remove, move or copy what it "
    "contains",
    "[DOM][Range][dom:dom-range-deletecontents][dom:dom-range-extractcontents][dom:concept-range-extract]"
    "[dom:dom-range-clonecontents][dom:concept-range-clone]")
  {
    RangeTestData data;

    SECTION("A collapsed range gives an empty fragment")
    {
      CHECK(data.Range->ExtractContents().ReleaseValue()->ChildNodes()->Length() == 0uz);
      CHECK(data.Range->CloneContents().ReleaseValue()->ChildNodes()->Length() == 0uz);
    }

    SECTION("Within one CharacterData node, its data from the start to the end offset")
    {
      auto textNode = data.Document->CreateTextNode(u8"Hello, world!");
      REQUIRE_FALSE(data.Range->SetStart(*textNode, 7uz).HasException());
      REQUIRE_FALSE(data.Range->SetEnd(*textNode, 12uz).HasException());

      auto clone = data.Range->CloneContents().ReleaseValue();
      REQUIRE(clone->ChildNodes()->Length() == 1uz);
      REQUIRE(Is<Text>(clone->FirstChild()));
      CHECK(Downcast<Text>(*clone->FirstChild()).Data() == u8"world");
      CHECK(textNode->Data() == u8"Hello, world!");
      CHECK(RangeBoundariesAre(*data.Range, *textNode, 7, *textNode, 12));

      auto extracted = data.Range->ExtractContents().ReleaseValue();
      REQUIRE(extracted->ChildNodes()->Length() == 1uz);
      REQUIRE(Is<Text>(extracted->FirstChild()));
      CHECK(Downcast<Text>(*extracted->FirstChild()).Data() == u8"world");
      CHECK(textNode->Data() == u8"Hello, !");
      CHECK(RangeBoundariesAre(*data.Range, *textNode, 7, *textNode, 7));

      REQUIRE_FALSE(data.Range->SetEnd(*textNode, 8uz).HasException());
      REQUIRE_FALSE(data.Range->DeleteContents().HasException());
      CHECK(textNode->Data() == u8"Hello, ");
      CHECK(RangeBoundariesAre(*data.Range, *textNode, 7, *textNode, 7));
    }

    SECTION("Children between the boundary points")
    {
      auto children = data.AppendChildren(3);
      REQUIRE_FALSE(data.Range->SetStart(*data.Node, 0uz).HasException());
      REQUIRE_FALSE(data.Range->SetEnd(*data.Node, 2uz).HasException());

      // Cloning copies the first two children and changes nothing.
      CHECK(data.Range->CloneContents().ReleaseValue()->ChildNodes()->Length() == 2uz);
      CHECK(data.Node->ChildNodes()->Length() == 3uz);
      CHECK(RangeBoundariesAre(*data.Range, *data.Node, 0, *data.Node, 2));

      // Extracting moves them, collapsing the range.
      auto extracted = data.Range->ExtractContents().ReleaseValue();
      REQUIRE(extracted->ChildNodes()->Length() == 2uz);
      CHECK(extracted->ChildNodes()->Item(0uz) == children[0]);
      CHECK(extracted->ChildNodes()->Item(1uz) == children[1]);
      REQUIRE(data.Node->ChildNodes()->Length() == 1uz);
      CHECK(data.Node->ChildNodes()->Item(0uz) == children[2]);
      CHECK(RangeBoundariesAre(*data.Range, *data.Node, 0, *data.Node, 0));

      // Deleting removes them.
      REQUIRE_FALSE(data.Range->SetEnd(*data.Node, 1uz).HasException());
      REQUIRE_FALSE(data.Range->DeleteContents().HasException());
      CHECK(data.Node->ChildNodes()->Length() == 0uz);
      CHECK(RangeBoundariesAre(*data.Range, *data.Node, 0, *data.Node, 0));
    }
  }

  TEST_CASE("Range.cloneRange(): a new live range with its start and end",
            "[DOM][Range][dom:dom-range-clonerange]")
  {
    RangeTestData data;
    auto children = data.AppendChildren(3);
    REQUIRE_FALSE(data.Range->SetStart(*children[0], 0uz).HasException());
    REQUIRE_FALSE(data.Range->SetEnd(*children[2], 0uz).HasException());

    auto clone = data.Range->CloneRange();
    CHECK(clone.get() != data.Range.get());
    CHECK(RangeBoundariesAre(*clone, *children[0], 0, *children[2], 0));
  }

  TEST_CASE("Range.isPointInRange() and comparePoint(): whether the point is before, in or after it",
            "[DOM][Range][dom:dom-range-ispointinrange][dom:dom-range-comparepoint]")
  {
    RangeTestData data;
    data.Connect();
    auto children = data.AppendChildren(5);

    // Another tree: isPointInRange() is false before checking the node and offset; comparePoint() throws.
    auto otherDocument = CreateRef<HTMLDocument>();
    auto otherNode = CreateRef<TestElement>(*otherDocument);
    auto otherDoctype =
      otherDocument->Implementation().CreateDocumentType(u8"html", u8"", u8"").ReleaseValue();
    CHECK(data.Range->IsPointInRange(*otherNode, 0uz) == false);
    CHECK(data.Range->IsPointInRange(*otherDoctype, 0uz) == false);
    CHECK(data.Range->IsPointInRange(*otherNode, 99uz) == false);
    CHECK(data.Range->ComparePoint(*otherNode, 0uz) == ExceptionCode::WrongDocumentError);

    // A doctype, or an offset past the node's length, throws.
    auto doctype = data.Document->Implementation().CreateDocumentType(u8"html", u8"", u8"").ReleaseValue();
    REQUIRE_FALSE(data.Document->InsertBefore(*doctype, data.Node.get()).HasException());
    CHECK(data.Range->IsPointInRange(*doctype, 0uz) == ExceptionCode::InvalidNodeTypeError);
    CHECK(data.Range->ComparePoint(*doctype, 0uz) == ExceptionCode::InvalidNodeTypeError);
    CHECK(data.Range->IsPointInRange(*children[2], 1uz) == ExceptionCode::IndexSizeError);
    CHECK(data.Range->ComparePoint(*children[2], 1uz) == ExceptionCode::IndexSizeError);

    // From the second child to the fourth, inclusive.
    REQUIRE_FALSE(data.Range->SetStart(*children[1], 0uz).HasException());
    REQUIRE_FALSE(data.Range->SetEnd(*children[3], 0uz).HasException());
    CHECK(data.Range->IsPointInRange(*children[0], 0uz) == false);
    CHECK(data.Range->IsPointInRange(*children[1], 0uz) == true);
    CHECK(data.Range->IsPointInRange(*children[2], 0uz) == true);
    CHECK(data.Range->IsPointInRange(*children[3], 0uz) == true);
    CHECK(data.Range->IsPointInRange(*children[4], 0uz) == false);
    CHECK(data.Range->ComparePoint(*children[0], 0uz) == std::strong_ordering::less);
    CHECK(data.Range->ComparePoint(*children[1], 0uz) == std::strong_ordering::equal);
    CHECK(data.Range->ComparePoint(*children[2], 0uz) == std::strong_ordering::equal);
    CHECK(data.Range->ComparePoint(*children[3], 0uz) == std::strong_ordering::equal);
    CHECK(data.Range->ComparePoint(*children[4], 0uz) == std::strong_ordering::greater);
  }

  TEST_CASE("Range.intersectsNode(): whether any of the node is in it",
            "[DOM][Range][dom:dom-range-intersectsnode]")
  {
    RangeTestData data;
    auto children = data.AppendChildren(3);
    REQUIRE_FALSE(data.Range->SetStart(*children[1], 0uz).HasException());
    REQUIRE_FALSE(data.Range->SetEnd(*children[1], 0uz).HasException());
    CHECK(data.Range->IntersectsNode(*children[1]));
    CHECK_FALSE(data.Range->IntersectsNode(*children[0]));
    CHECK_FALSE(data.Range->IntersectsNode(*children[2]));
  }

  TEST_CASE("Range: its stringification is the text it contains", "[DOM][Range][dom:dom-range-stringifier]")
  {
    RangeTestData data;
    auto stringify = [&](Node &startNode, uint64 startOffset, Node &endNode, uint64 endOffset)
    {
      REQUIRE_FALSE(data.Range->SetStart(startNode, startOffset).HasException());
      REQUIRE_FALSE(data.Range->SetEnd(endNode, endOffset).HasException());
      return data.Range->ToString().ReleaseValue();
    };

    // Within one node: its data from the start to the end offset if it's a Text node, else nothing.
    auto element = data.Document->CreateElement(u8"div").ReleaseValue();
    CHECK(stringify(*element, 0, *element, 0).empty());
    auto text = data.Document->CreateTextNode(u8"Hello, world!");
    CHECK(stringify(*text, 7, *text, 12) == u8"world");
    CHECK(text->Data() == u8"Hello, world!");

    // Across nodes: the contained part of a partially contained Text node at either end, and every contained
    // Text node's data.
    auto first = data.Document->CreateTextNode(u8"Hello, ");
    auto nested = data.Document->CreateTextNode(u8"nested text");
    auto last = data.Document->CreateTextNode(u8"World!");
    REQUIRE_FALSE(data.Node->AppendChild(*first).HasException());
    REQUIRE_FALSE(data.Node->AppendChild(*element).HasException());
    REQUIRE_FALSE(element->AppendChild(*nested).HasException());
    REQUIRE_FALSE(data.Node->AppendChild(*last).HasException());
    CHECK(stringify(*first, 0, *last, 6) == u8"Hello, nested textWorld!");
    CHECK(stringify(*first, 2, *element, 0) == u8"llo, ");
    CHECK(stringify(*element, 1, *last, 5) == u8"World");
  }

  TEST_CASE(
    "Ranges: the introduction's example, and a live range follows mutations where a static one doesn't",
    "[DOM][Range][dom:ranges][dom:introduction-to-dom-ranges]")
  {
    auto context = CreateRef<HTMLDocument>();
    auto document = Document::ParseHTMLUnsafe(*context, u8"<!DOCTYPE html><p id=p><img src=insanity-wolf "
                                                        u8"alt=\"Little-endian BOM\"> CSS 2.1 syndata is "
                                                        u8"<em id=em>awesome</em>!</p>")
                      .ReleaseValue();
    auto p = document->GetElementById(u8"p");
    auto em = document->GetElementById(u8"em");
    REQUIRE(p != nullptr);
    REQUIRE(em != nullptr);

    auto &firstText = Downcast<Text>(*p->ChildNodes()->Item(1));
    auto &secondText = Downcast<Text>(*em->FirstChild());
    auto range = document->CreateRange();
    REQUIRE_FALSE(range->SetStart(firstText, 9).HasException()); // do not forget the leading space
    REQUIRE_FALSE(range->SetEnd(secondText, 4).HasException());
    CHECK(range->ToString().ReleaseValue() == u8"syndata is awes");

    auto staticRange = CreateRef<StaticRange>(
      StaticRangeInit::Create(BoundaryPoint {ShareRef(firstText), 9}, BoundaryPoint {ShareRef(secondText), 4})
        .ReleaseValue());
    CHECK(range->IsLiveRange());
    CHECK_FALSE(staticRange->IsLiveRange());

    REQUIRE_FALSE(firstText.InsertData(0, u8"<<").HasException());
    CHECK(range->StartOffset() == 11uz);
    CHECK(range->ToString().ReleaseValue() == u8"syndata is awes");
    CHECK(staticRange->StartOffset() == 9uz);
  }

  namespace
  {
    /// @brief A connected tree: body > div#d > (b#b > "bb", i#i > "ii", u#u).
    struct ConnectedTestData
    {
      Ref<web::Document> Document;
      Ref<Element> Div;
      Ref<Element> B;
      Ref<Text> BText;
      Ref<Element> I;
      Ref<Text> IText;
      Ref<Element> U;

      ConnectedTestData()
          : Document(web::Document::ParseHTMLUnsafe(*CreateRef<HTMLDocument>(),
                                                    u8"<!DOCTYPE html><body><div id=d><b id=b>bb</b>"
                                                    u8"<i id=i>ii</i><u id=u></u></div>")
                       .ReleaseValue()),
            Div(ShareRef(*Document->GetElementById(u8"d"))), B(ShareRef(*Document->GetElementById(u8"b"))),
            BText(ShareRef(Downcast<Text>(*B->FirstChild()))), I(ShareRef(*Document->GetElementById(u8"i"))),
            IText(ShareRef(Downcast<Text>(*I->FirstChild()))), U(ShareRef(*Document->GetElementById(u8"u")))
      {
      }

      Ref<dom::Range> RangeOf(Node &startNode, uint64 startOffset, Node &endNode, uint64 endOffset) const
      {
        auto range = Document->CreateRange();
        REQUIRE_FALSE(range->SetStart(startNode, startOffset).HasException());
        REQUIRE_FALSE(range->SetEnd(endNode, endOffset).HasException());
        return range;
      }
    };
  }

  TEST_CASE(
    "Range: new Range() and createRange() give a live range collapsed at the start of the document",
    "[DOM][Range][dom:interface-range][dom:dom-range-range][dom:concept-live-range][dom:concept-range-root]"
    "[dom:dom-document-createrange]")
  {
    ConnectedTestData data;
    auto range = data.Document->CreateRange();
    CHECK(range->IsLiveRange());
    CHECK(range->StartContainer() == data.Document.get());
    CHECK(range->StartOffset() == 0uz);
    CHECK(range->Collapsed());

    // Its root is its start node's root: setting its start in another tree moves its end there too.
    auto detached = data.Document->CreateElement(u8"p").ReleaseValue();
    REQUIRE_FALSE(range->SetEnd(*data.U, 0).HasException());
    REQUIRE_FALSE(range->SetStart(*detached, 0).HasException());
    CHECK(range->EndContainer() == detached.get());
  }

  TEST_CASE("Contained and partially contained: by a range's start and end",
            "[DOM][Range][dom:contained][dom:partially-contained]")
  {
    ConnectedTestData data;
    // From inside <b> to inside <i>: <b> and <i> are partially contained, nothing between them is contained.
    auto range = data.RangeOf(*data.BText, 1, *data.IText, 1);
    CHECK(range->IntersectsNode(*data.B));
    CHECK(range->ToString().ReleaseValue() == u8"bi");
    // Cloning keeps the partially contained elements, with only their contained parts.
    auto fragment = range->CloneContents().ReleaseValue();
    CHECK(fragment->ChildNodes()->Length() == 2u);
    CHECK(Downcast<Element>(*fragment->FirstChild()).OuterHTML().ReleaseValue() == u8"<b id=\"b\">b</b>");
    CHECK(Downcast<Element>(*fragment->LastChild()).OuterHTML().ReleaseValue() == u8"<i id=\"i\">i</i>");

    // (div, 1) to (div, 2) contains <i> and its text.
    auto around = data.RangeOf(*data.Div, 1, *data.Div, 2);
    CHECK(around->ToString().ReleaseValue() == u8"ii");
    CHECK(around->CloneContents().ReleaseValue()->ChildNodes()->Length() == 1u);
  }

  TEST_CASE("Range.compareBoundaryPoints(): one of its boundary points against one of another range's",
            "[DOM][Range][dom:dom-range-compareboundarypoints]")
  {
    ConnectedTestData data;
    auto first = data.RangeOf(*data.Div, 0, *data.Div, 1);  // <b>
    auto second = data.RangeOf(*data.Div, 1, *data.Div, 2); // <i>
    auto third = data.RangeOf(*data.Div, 2, *data.Div, 3);  // <u>

    auto compare = [](dom::Range &a, BoundaryPointComparator how, dom::Range &b)
    {
      return a.CompareBoundaryPoints(how, b).ReleaseValue();
    };
    // START_TO_END: this's end against sourceRange's start.
    CHECK(compare(*first, BoundaryPointComparator::StartToEnd, *second) == std::strong_ordering::equal);
    CHECK(compare(*first, BoundaryPointComparator::StartToEnd, *third) == std::strong_ordering::less);
    CHECK(compare(*third, BoundaryPointComparator::StartToEnd, *first) == std::strong_ordering::greater);
    // END_TO_START: this's start against sourceRange's end.
    CHECK(compare(*second, BoundaryPointComparator::EndToStart, *first) == std::strong_ordering::equal);
    CHECK(compare(*first, BoundaryPointComparator::EndToStart, *third) == std::strong_ordering::less);
    CHECK(compare(*third, BoundaryPointComparator::EndToStart, *first) == std::strong_ordering::greater);
    CHECK(compare(*first, BoundaryPointComparator::StartToStart, *second) == std::strong_ordering::less);
    CHECK(compare(*first, BoundaryPointComparator::StartToStart, *first) == std::strong_ordering::equal);
    CHECK(compare(*second, BoundaryPointComparator::StartToStart, *first) == std::strong_ordering::greater);
    CHECK(compare(*first, BoundaryPointComparator::EndToEnd, *second) == std::strong_ordering::less);
    CHECK(compare(*first, BoundaryPointComparator::EndToEnd, *first) == std::strong_ordering::equal);
    CHECK(compare(*second, BoundaryPointComparator::EndToEnd, *first) == std::strong_ordering::greater);

    SECTION("An invalid how throws a NotSupportedError, even for a range in another tree")
    {
      auto other = CreateRef<HTMLDocument>()->CreateRange();
      auto result = first->CompareBoundaryPoints(static_cast<BoundaryPointComparator>(4), *other);
      REQUIRE(result.HasException());
      CHECK(result.GetException().Code() == ExceptionCode::NotSupportedError);
      result = first->CompareBoundaryPoints(BoundaryPointComparator::StartToStart, *other);
      REQUIRE(result.HasException());
      CHECK(result.GetException().Code() == ExceptionCode::WrongDocumentError);
    }
  }

  TEST_CASE("Range.deleteContents() and extractContents(): collapse to after the start's highest partially "
            "contained ancestor",
            "[DOM][Range][dom:dom-range-deletecontents][dom:concept-range-extract]")
  {
    ConnectedTestData data;

    SECTION("deleteContents()")
    {
      auto range = data.RangeOf(*data.BText, 1, *data.IText, 1);
      REQUIRE_FALSE(range->DeleteContents().HasException());
      CHECK(data.Div->InnerHTML().ReleaseValue() == u8"<b id=\"b\">b</b><i id=\"i\">i</i><u id=\"u\"></u>");
      // After <b> in the common ancestor <div>, not after the <div> in <body>.
      CHECK(range->StartContainer() == data.Div.get());
      CHECK(range->StartOffset() == 1uz);
      CHECK(range->Collapsed());
    }

    SECTION("extractContents()")
    {
      auto range = data.RangeOf(*data.BText, 1, *data.IText, 1);
      auto fragment = range->ExtractContents().ReleaseValue();
      CHECK(data.Div->InnerHTML().ReleaseValue() == u8"<b id=\"b\">b</b><i id=\"i\">i</i><u id=\"u\"></u>");
      CHECK(fragment->ChildNodes()->Length() == 2u);
      CHECK(range->StartContainer() == data.Div.get());
      CHECK(range->StartOffset() == 1uz);
      CHECK(range->Collapsed());
    }

    SECTION("A start that's an inclusive ancestor of the end keeps its start")
    {
      auto range = data.RangeOf(*data.Div, 0, *data.IText, 1);
      REQUIRE_FALSE(range->DeleteContents().HasException());
      CHECK(data.Div->InnerHTML().ReleaseValue() == u8"<i id=\"i\">i</i><u id=\"u\"></u>");
      CHECK(range->StartContainer() == data.Div.get());
      CHECK(range->StartOffset() == 0uz);
    }

    SECTION("A doctype among the contained children throws a HierarchyRequestError, changing nothing")
    {
      auto range = data.RangeOf(*data.Document, 0, *data.Document, 1);
      auto fragment = range->ExtractContents();
      REQUIRE(fragment.HasException());
      CHECK(fragment.GetException().Code() == ExceptionCode::HierarchyRequestError);
      CHECK(data.Document->DocType() != nullptr);
    }
  }

  TEST_CASE(
    "Range.insertNode(): inserts the node at its start, splitting a Text node; a collapsed range grows "
    "to include it",
    "[DOM][Range][dom:dom-range-insertnode][dom:concept-range-insert]")
  {
    ConnectedTestData data;
    auto range = data.RangeOf(*data.BText, 1, *data.BText, 1);
    auto em = data.Document->CreateElement(u8"em").ReleaseValue();
    REQUIRE_FALSE(range->InsertNode(*em).HasException());
    CHECK(data.B->InnerHTML().ReleaseValue() == u8"b<em></em>b");
    CHECK(range->StartContainer() == data.BText.get());
    CHECK(range->StartOffset() == 1uz);
    CHECK(range->EndContainer() == data.B.get());
    CHECK(range->EndOffset() == 2uz);

    SECTION("A comment, processing instruction, orphan Text node, or the node itself, as the start throws a "
            "HierarchyRequestError")
    {
      auto pi = data.Document->CreateProcessingInstruction(u8"target", u8"data").ReleaseValue();
      CHECK(data.RangeOf(*pi, 0, *pi, 0)->InsertNode(*data.Document->CreateElement(u8"s").ReleaseValue())
            == ExceptionCode::HierarchyRequestError);
      auto orphanText = data.Document->CreateTextNode(u8"data");
      CHECK(data.RangeOf(*orphanText, 0, *orphanText, 0)->InsertNode(*orphanText)
            == ExceptionCode::HierarchyRequestError);

      auto comment = data.Document->CreateComment(u8"c");
      REQUIRE_FALSE(data.U->AppendChild(*comment).HasException());
      auto inComment = data.RangeOf(*comment, 0, *comment, 0);
      auto result = inComment->InsertNode(*data.Document->CreateElement(u8"s").ReleaseValue());
      REQUIRE(result.HasException());
      CHECK(result.GetException().Code() == ExceptionCode::HierarchyRequestError);

      auto inU = data.RangeOf(*data.U, 0, *data.U, 0);
      result = inU->InsertNode(*data.U);
      REQUIRE(result.HasException());
      CHECK(result.GetException().Code() == ExceptionCode::HierarchyRequestError);
    }
  }

  TEST_CASE("Range.surroundContents(): moves what it contains into the new parent, which it then selects",
            "[DOM][Range][dom:dom-range-surroundcontents]")
  {
    ConnectedTestData data;
    auto range = data.RangeOf(*data.BText, 1, *data.IText, 1);
    auto result = range->SurroundContents(*data.Document->CreateElement(u8"s").ReleaseValue());
    REQUIRE(result.HasException());
    CHECK(result.GetException().Code() == ExceptionCode::InvalidStateError);

    // Partially contained Text nodes are fine.
    auto inText = data.RangeOf(*data.BText, 0, *data.BText, 1);
    auto s = data.Document->CreateElement(u8"s").ReleaseValue();
    REQUIRE_FALSE(s->AppendChild(*data.Document->CreateTextNode(u8"old")).HasException());
    REQUIRE_FALSE(inText->SurroundContents(*s).HasException());
    // Inserting <s> split the text at the start, leaving an empty Text node before it.
    CHECK(data.B->InnerHTML().ReleaseValue() == u8"<s>b</s>b");
    CHECK(data.B->ChildNodes()->Length() == 3u);
    CHECK(inText->StartContainer() == data.B.get());
    CHECK(inText->StartOffset() == 1uz);
    CHECK(inText->EndOffset() == 2uz);

    // The new parent's children are replaced with what the range contains: here, <i> and <u>.
    auto around = data.RangeOf(*data.Div, 1, *data.Div, 3);
    auto wrapper = data.Document->CreateElement(u8"span").ReleaseValue();
    REQUIRE_FALSE(wrapper->AppendChild(*data.Document->CreateElement(u8"old").ReleaseValue()).HasException());
    REQUIRE_FALSE(around->SurroundContents(*wrapper).HasException());
    CHECK(wrapper->InnerHTML().ReleaseValue() == u8"<i id=\"i\">ii</i><u id=\"u\"></u>");
    CHECK(wrapper->ParentNode() == data.Div.get());
    CHECK(around->StartContainer() == data.Div.get());
    CHECK(around->StartOffset() == 1uz);
    CHECK(around->EndOffset() == 2uz);

    // A document, doctype or fragment can't be the new parent.
    CHECK(around->SurroundContents(*CreateRef<HTMLDocument>()) == ExceptionCode::InvalidNodeTypeError);
    CHECK(around->SurroundContents(*data.Document->CreateDocumentFragment())
          == ExceptionCode::InvalidNodeTypeError);
  }
}
