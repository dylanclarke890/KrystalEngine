#include "Krystal.Web/Html/Parser/DocumentParser.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web.Tests/TestParserUtils.hpp"
#include "Krystal.Web/Dom/Internals/Iterators/SubtreeRanges.hpp"
#include "Krystal.Web/Dom/MutationObserver/MutationObserver.hpp"
#include "Krystal.Web/Dom/MutationObserver/MutationRecord.hpp"
#include "Krystal.Web/Dom/Nodes/Attr.hpp"
#include "Krystal.Web/Dom/Nodes/Comment.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/DocumentFragment.hpp"
#include "Krystal.Web/Dom/Nodes/DocumentType.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Dom/Nodes/ElementFactory.hpp"
#include "Krystal.Web/Dom/Nodes/ProcessingInstruction.hpp"
#include "Krystal.Web/Dom/Nodes/Text.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Html/Elements/HTMLFormElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLTemplateElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/Html/Parser/Tokenizer.hpp"
#include "Krystal.Web/Html/Parser/TreeBuilder.hpp"
#include "Krystal.Web/Svg/Elements/SVGElement.hpp"
#include "Krystal.Web/Svg/Internals/SVGElementFactory.hpp"
#include <filesystem>

namespace krys::web::html::tests
{
  namespace
  {
#pragma region Serialise

    void SerialiseNode(Node &node, DOMString &output, size_t depth) noexcept
    {
      switch (node.NodeType())
      {
        case dom::NodeType::ELEMENT_NODE:
        {
          auto &element = Downcast<Element>(node);

          krys::web::tests::Indent(output, depth);

          auto localName = element.LocalName().ToString();
          auto namespaceName = [&] -> DOMString
          {
            if (element.NamespaceURI() == infra::namespaces::SVG)
            {
              return u8"svg ";
            }
            if (element.NamespaceURI() == infra::namespaces::MathML)
            {
              return u8"math ";
            }
            else
            {
              return u8"";
            }
          }();

          output += u8"<" + namespaceName + localName + u8">\n";

          List<Pair<DOMString, DOMString>> attributes;
          for (size_t i = 0; i < element.Attributes().Length(); ++i)
          {
            auto attr = element.Attributes().Item(i);
            auto attrLocalName = attr->LocalName().ToString();
            auto attrNamespaceName = [&] -> DOMString
            {
              if (attr->NamespaceURI() == infra::namespaces::XML)
              {
                return u8"xml ";
              }
              if (attr->NamespaceURI() == infra::namespaces::XMLNS)
              {
                return u8"xmlns ";
              }
              else if (attr->NamespaceURI() == infra::namespaces::XLink)
              {
                return u8"xlink ";
              }
              else
              {
                return u8"";
              }
            }();

            auto &value = attr->Value();

            attributes.emplace_back(attrNamespaceName + attrLocalName, value);
          }

          std::sort(attributes.begin(), attributes.end(),
                    [](const auto &a, const auto &b) { return a.first < b.first; });

          for (auto &[name, value] : attributes)
          {
            krys::web::tests::Indent(output, depth + 1uz);
            output += name + u8"=\"" + value + u8"\"\n";
          }

          if (element.NamespaceURI() == infra::namespaces::HTML && element.LocalName() == u8"template")
          {
            krys::web::tests::Indent(output, depth + 1uz);
            output += u8"content\n";

            for (auto &child : dom::ChildNodeRange(*Downcast<HTMLTemplateElement>(element).Content()))
            {
              SerialiseNode(child, output, depth + 2uz);
            }
          }
          break;
        }
        case dom::NodeType::TEXT_NODE:
        {
          krys::web::tests::Indent(output, depth);
          output += u8'"' + Downcast<Text>(node).Data() + u8"\"\n";
          break;
        }
        case dom::NodeType::COMMENT_NODE:
        {
          krys::web::tests::Indent(output, depth);
          output += u8"<!-- " + Downcast<Comment>(node).Data() + u8" -->\n";
          break;
        }
        case dom::NodeType::PROCESSING_INSTRUCTION_NODE:
        {
          auto &instruction = Downcast<ProcessingInstruction>(node);
          krys::web::tests::Indent(output, depth);
          output += u8"<?" + instruction.Target() + u8" " + instruction.Data() + u8">\n";
          break;
        }
        case dom::NodeType::DOCUMENT_TYPE_NODE:
        {
          auto &documentType = Downcast<DocumentType>(node);

          krys::web::tests::Indent(output, depth);

          output += u8"<!DOCTYPE ";
          output += documentType.Name();

          if (!documentType.PublicId().empty() || !documentType.SystemId().empty())
          {
            output += u8" \"";
            output += documentType.PublicId();
            output += u8"\" \"";
            output += documentType.SystemId();
            output += u8'"';
          }

          output += u8">\n";
          break;
        }
      }

      if (auto *containerNode = DynamicDowncast<ContainerNode>(node))
      {
        for (auto &child : dom::ChildNodeRange(*containerNode))
        {
          SerialiseNode(child, output, depth + 1uz);
        }
      }
    }

    KRYS_NODISCARD static DOMString SerialiseDocument(web::Document &document) noexcept
    {
      DOMString output = u8"#document\n";

      for (auto &child : dom::ChildNodeRange(document))
      {
        SerialiseNode(child, output, 0uz);
      }

      krys::web::tests::NormaliseData(output);
      return output;
    }

#pragma endregion

    struct HTMLTreeBuilderTest
    {
      utf8_string Input;
      DOMString Expected;
      Maybe<DOMString> FragmentContext;
      Maybe<ParserScriptingMode> ScriptingMode;
    };

    KRYS_NODISCARD static List<HTMLTreeBuilderTest> ParseHTMLTreeBuilderTests(std::istream &stream) noexcept
    {
      List<HTMLTreeBuilderTest> tests;
      HTMLTreeBuilderTest currentTest;

      auto parse = [&](const utf8_string &sectionName, const utf8_string &data)
      {
        if (sectionName == u8"data")
        {
          if (!currentTest.Input.empty())
          {
            tests.push_back(::krys::move(currentTest));
            currentTest = {};
          }

          currentTest.Input = data;
        }
        else if (sectionName == u8"expected")
        {
          currentTest.Expected = data;
        }
        else if (sectionName == u8"document")
        {
          currentTest.Expected = u8"#document\n" + data;
          krys::web::tests::NormaliseData(currentTest.Expected);
        }
        else if (sectionName == u8"document-fragment")
        {
          currentTest.FragmentContext = data;
        }
        else if (sectionName == u8"script-on")
        {
          if (!currentTest.FragmentContext.has_value())
          {
            currentTest.ScriptingMode = ParserScriptingMode::Normal;
          }
        }
        else if (sectionName == u8"script-off")
        {
          currentTest.ScriptingMode = ParserScriptingMode::Disabled;
        }
        else if (sectionName == u8"errors" || sectionName == u8"new-errors" || sectionName == u8"errors-new")
        {
        }
      };

      krys::web::tests::ParseTestData(stream, "#", ::krys::move(parse));
      if (!currentTest.Input.empty())
      {
        tests.push_back(::krys::move(currentTest));
      }

      return tests;
    }

    static Ref<DocumentParser> CreateParser(HTMLDocument &document, utf8_string &&input) noexcept
    {
      auto parser = CreateRef<DocumentParser>(document);
      parser->InputStream().Append(krys::move(input), IsEOF::Yes);
      return parser;
    }

    static void ExecuteHTMLTreeBuilderTest(const HTMLTreeBuilderTest &test, size_t number,
                                           size_t total) noexcept
    {
      DOMString output;
      if (test.FragmentContext.has_value())
      {
        auto document = CreateRef<web::Document>();
        // The context is "svg <name>", "math <name>" or an HTML element's name.
        utf8_stringview context = *test.FragmentContext;
        RefPtr<Element> element;
        if (context.starts_with(u8"svg ") || context.starts_with(u8"math "))
        {
          auto space = context.find(u8' ');
          auto namespaceURI =
            context.starts_with(u8"svg ") ? infra::namespaces::SVG : infra::namespaces::MathML;
          element =
            document->CreateElementNS(namespaceURI, DOMStringAtom(context.substr(space + 1))).ReleaseValue();
        }
        else
        {
          TagName fragmentTagName = ParseTagName(*test.FragmentContext);
          QualifiedName qName =
            QualifiedName {infra::namespaces::HTML, null, DOMStringAtom(test.FragmentContext.value()),
                           fragmentTagName, Namespace::HTML};
          element = dom::ElementFactory::Create(*document, qName, null);
        }
        auto result = DocumentParser::ParseFragment(*element, test.Input, false,
                                                    test.ScriptingMode.value_or(ParserScriptingMode::Inert));

        output = u8"#document\n";
        for (Node &child : dom::ChildNodeRange(*result))
        {
          SerialiseNode(child, output, 0uz);
        }
        krys::web::tests::NormaliseData(output);
      }
      else
      {
        auto document = CreateRef<HTMLDocument>();
        auto parser = CreateParser(*document, utf8_string(test.Input));

        if (test.ScriptingMode.has_value())
        {
          parser->ScriptingMode(*test.ScriptingMode);
        }

        parser->PumpTokenizer();

        output = SerialiseDocument(*document);
      }

      utf8_string str = u8"--- TEST " + krys::web::tests::ToUTF8(number + 1uz) + u8" OF "
                        + krys::web::tests::ToUTF8(total) + u8" ---\n" + test.Input;
      KRYS_UTF8_INFO(str);

      str = u8"--- FRAGMENT CONTEXT ---\n#document-fragment\n" + test.FragmentContext.value_or(u8"none");
      KRYS_UTF8_INFO(str);

      str = u8"--- EXPECTED OUTPUT ---\n" + test.Expected;
      KRYS_UTF8_INFO(str);

      str = u8"--- ACTUAL OUTPUT ---\n" + output;
      KRYS_UTF8_INFO(str);

      bool equal = output == test.Expected;
      CHECK(equal);
    }

    static void RunTreeConstructionTest(const string &filename) noexcept
    {
      static string basedir = KRYS_WEB_TESTS_DATA_DIR "/html-tree-builder/";

      auto file = krys::web::tests::OpenTestDataFile(basedir + filename);
      REQUIRE(file.has_value());

      auto tests = ParseHTMLTreeBuilderTests(*file);
      REQUIRE(!tests.empty());

      krys::web::tests::ExecuteTests(tests, ExecuteHTMLTreeBuilderTest);
    }
  }
}

#pragma region Test Parser Tests

namespace krys::web::html::tests
{
  namespace
  {
    Ref<Element> CreateElement(web::Document &document, DOMStringAtom tagName)
    {
      auto element = document.CreateElement(krys::move(tagName));
      REQUIRE(element.HasValue());
      return *element;
    }

    Ref<SVGElement> CreateSVGElement(web::Document &document, DOMStringAtom tagName) noexcept
    {
      auto element = document.CreateElementNS(infra::namespaces::SVG, krys::move(tagName));
      REQUIRE(element.HasValue());
      return Downcast<SVGElement>(*element);
    }

    Ref<DocumentType> CreateDocumentType(web::Document &document, const DOMString &name,
                                         const DOMString &publicId, const DOMString &systemId)
    {
      auto element = document.Implementation().CreateDocumentType(name, publicId, systemId);
      REQUIRE(element.HasValue());
      return *element;
    }

    List<HTMLTreeBuilderTest> Parse(const char *dat) noexcept
    {
      std::istringstream stream(dat);
      return ParseHTMLTreeBuilderTests(stream);
    }
  }

  TEST_CASE("DumpNode should serialize a complete HTML document correctly", "[HTML][TreeConstruction]")
  {
    Ref<web::Document> document = CreateRef<web::Document>();

    auto doctype = CreateDocumentType(*document, u8"html", u8"", u8"");
    REQUIRE_FALSE(document->AppendChild(*doctype).HasException());

    auto html = CreateElement(*document, u8"html");
    REQUIRE_FALSE(document->AppendChild(*html).HasException());

    auto head = CreateElement(*document, u8"head");
    REQUIRE_FALSE(html->AppendChild(*head).HasException());

    auto title = CreateElement(*document, u8"title");
    auto titleText = document->CreateTextNode(u8"Hello, World!");
    REQUIRE_FALSE(title->AppendChild(*titleText).HasException());
    REQUIRE_FALSE(head->AppendChild(*title).HasException());

    auto body = CreateElement(*document, u8"body");
    REQUIRE_FALSE(html->AppendChild(*body).HasException());

    auto div = CreateElement(*document, u8"div");
    REQUIRE_FALSE(body->AppendChild(*div).HasException());

    REQUIRE_FALSE(div->SetAttribute(u8"id", u8"main").HasException());
    REQUIRE_FALSE(div->SetAttribute(u8"class", u8"container").HasException());

    auto comment = document->CreateComment(u8" This is a comment ");
    REQUIRE_FALSE(div->AppendChild(*comment).HasException());

    auto divText = document->CreateTextNode(u8"Testing serializer");
    REQUIRE_FALSE(div->AppendChild(*divText).HasException());

    auto svg = CreateSVGElement(*document, u8"svg");
    REQUIRE_FALSE(body->AppendChild(*svg).HasException());

    DOMString output = SerialiseDocument(*document);

    DOMString expectedOutput = u8R"(#document
| <!DOCTYPE html>
| <html>
|   <head>
|     <title>
|       "Hello, World!"
|   <body>
|     <div>
|       class="container"
|       id="main"
|       <!--  This is a comment  -->
|       "Testing serializer"
|     <svg svg>)";

    REQUIRE(output == expectedOutput);
  }

  TEST_CASE("ParseTreeConstructionTests - single test case with errors", "[HTML][TreeConstruction]")
  {
    auto tests = Parse("#data\n"
                       "<div></div>\n"
                       "#errors\n"
                       "(1,1): expected-doctype-but-got-start-tag\n"
                       "#document\n"
                       "| <html>\n"
                       "|   <head>\n"
                       "|   <body>\n"
                       "|     <div>");

    REQUIRE(tests.size() == 1);

    CHECK(tests[0].Input == u8"<div></div>");
    CHECK(tests[0].Expected
          == u8"#document\n"
             u8"| <html>\n"
             u8"|   <head>\n"
             u8"|   <body>\n"
             u8"|     <div>");
  }

  TEST_CASE("ParseTreeConstructionTests - errors section may be empty", "[HTML][TreeConstruction]")
  {
    auto tests = Parse("#data\n"
                       "<!DOCTYPE html>\n"
                       "#errors\n"
                       "#document\n"
                       "| <!DOCTYPE html>\n"
                       "| <html>\n"
                       "|   <head>\n"
                       "|   <body>\n");

    REQUIRE(tests.size() == 1);

    CHECK(tests[0].Input == u8"<!DOCTYPE html>");
    CHECK(tests[0].Expected
          == u8"#document\n"
             u8"| <!DOCTYPE html>\n"
             u8"| <html>\n"
             u8"|   <head>\n"
             u8"|   <body>");
  }

  TEST_CASE("ParseTreeConstructionTests - #new-errors section is skipped", "[HTML][TreeConstruction]")
  {
    auto tests = Parse("#data\n"
                       "<div foo=`bar`>\n"
                       "#errors\n"
                       "(1,10): equals-in-unquoted-attribute-value\n"
                       "#new-errors\n"
                       "(1:10) unexpected-character-in-unquoted-attribute-value\n"
                       "#document\n"
                       "| <html>\n"
                       "|   <head>\n"
                       "|   <body>\n"
                       "|     <div>\n"
                       "|       foo=\"`bar`\"\n");

    REQUIRE(tests.size() == 1);

    CHECK(tests[0].Input == u8"<div foo=`bar`>");
    CHECK(tests[0].Expected
          == u8"#document\n"
             u8"| <html>\n"
             u8"|   <head>\n"
             u8"|   <body>\n"
             u8"|     <div>\n"
             u8"|       foo=\"`bar`\"");
  }

  TEST_CASE("ParseTreeConstructionTests - unknown # keyword is skipped", "[HTML][TreeConstruction]")
  {
    auto tests = Parse("#data\n"
                       "<p>hello</p>\n"
                       "#errors\n"
                       "#unknown-section\n"
                       "this line should be ignored\n"
                       "#document\n"
                       "| <html>\n"
                       "|   <head>\n"
                       "|   <body>\n"
                       "|     <p>\n"
                       "|       \"hello\"");

    REQUIRE(tests.size() == 1);

    CHECK(tests[0].Input == u8"<p>hello</p>");
    CHECK(tests[0].Expected
          == u8"#document\n"
             u8"| <html>\n"
             u8"|   <head>\n"
             u8"|   <body>\n"
             u8"|     <p>\n"
             u8"|       \"hello\"");
  }

  TEST_CASE("ParseTreeConstructionTests - multiple test cases separated by blank lines",
            "[HTML][TreeConstruction]")
  {
    auto tests = Parse("#data\n"
                       "<p>one</p>\n"
                       "#errors\n"
                       "#document\n"
                       "| <html>\n"
                       "|   <head>\n"
                       "|   <body>\n"
                       "|     <p>\n"
                       "|       \"one\""
                       "\n"
                       "#data\n"
                       "<p>two</p>\n"
                       "#errors\n"
                       "#document\n"
                       "| <html>\n"
                       "|   <head>\n"
                       "|   <body>\n"
                       "|     <p>\n"
                       "|       \"two\"");

    REQUIRE(tests.size() == 2);

    CHECK(tests[0].Input == u8"<p>one</p>");
    CHECK(tests[0].Expected
          == u8"#document\n"
             u8"| <html>\n"
             u8"|   <head>\n"
             u8"|   <body>\n"
             u8"|     <p>\n"
             u8"|       \"one\"");

    CHECK(tests[1].Input == u8"<p>two</p>");
    CHECK(tests[1].Expected
          == u8"#document\n"
             u8"| <html>\n"
             u8"|   <head>\n"
             u8"|   <body>\n"
             u8"|     <p>\n"
             u8"|       \"two\"");
  }

  TEST_CASE("ParseTreeConstructionTests - last test case without trailing blank line",
            "[HTML][TreeConstruction]")
  {
    auto tests = Parse("#data\n"
                       "<span></span>\n"
                       "#errors\n"
                       "#document\n"
                       "| <html>\n"
                       "|   <head>\n"
                       "|   <body>\n"
                       "|     <span>");

    REQUIRE(tests.size() == 1);

    CHECK(tests[0].Input == u8"<span></span>");
    CHECK(tests[0].Expected
          == u8"#document\n"
             u8"| <html>\n"
             u8"|   <head>\n"
             u8"|   <body>\n"
             u8"|     <span>");
  }

  TEST_CASE("ParseTreeConstructionTests - multi-line data is preserved", "[HTML][TreeConstruction]")
  {
    auto tests = Parse("#data\n"
                       "<div>\n"
                       "  text\n"
                       "</div>\n"
                       "#errors\n"
                       "#document\n"
                       "| <html>\n"
                       "|   <head>\n"
                       "|   <body>\n"
                       "|     <div>\n"
                       "|       \"\\n  text\\n\"\n");

    REQUIRE(tests.size() == 1);

    CHECK(tests[0].Input == u8"<div>\n  text\n</div>");
  }

  TEST_CASE("ParseTreeConstructionTests - empty stream produces no tests", "[HTML][TreeConstruction]")
  {
    auto tests = Parse("");
    REQUIRE(tests.empty());
  }

  TEST_CASE("ParseTreeConstructionTests - #script-on/off sets ScriptingEnabled", "[HTML][TreeConstruction]")
  {
    SECTION("ScriptingEnabled is true when #script-on is present")
    {
      auto tests = Parse("#data\n"
                         "<div></div>\n"
                         "#script-on\n"
                         "#errors\n"
                         "(1,1): expected-doctype-but-got-start-tag\n"
                         "#document\n"
                         "| <html>\n"
                         "|   <head>\n"
                         "|   <body>\n"
                         "|     <div>\n");

      REQUIRE(tests.size() == 1);
      CHECK(tests[0].ScriptingMode.has_value());
      CHECK(tests[0].ScriptingMode.value() == ParserScriptingMode::Normal);
    }

    SECTION("ScriptingEnabled is false when #script-off is present")
    {
      auto tests = Parse("#data\n"
                         "<div></div>\n"
                         "#script-off\n"
                         "#errors\n"
                         "(1,1): expected-doctype-but-got-start-tag\n"
                         "#document\n"
                         "| <html>\n"
                         "|   <head>\n"
                         "|   <body>\n"
                         "|     <div>\n");

      REQUIRE(tests.size() == 1);
      CHECK(tests[0].ScriptingMode.has_value());
      CHECK(tests[0].ScriptingMode.value() == ParserScriptingMode::Disabled);
    }
  }

  TEST_CASE("ParseTreeConstructionTests - element attributes are captured in expected document",
            "[HTML][TreeConstruction]")
  {
    auto tests = Parse("#data\n"
                       "<div bar=\"ZZ&gt;YY\"></div>\n"
                       "#errors\n"
                       "(1,20): expected-doctype-but-got-start-tag\n"
                       "#document\n"
                       "| <html>\n"
                       "|   <head>\n"
                       "|   <body>\n"
                       "|     <div>\n"
                       "|       bar=\"ZZ>YY\"\n");

    REQUIRE(tests.size() == 1);

    CHECK(tests[0].Input == u8"<div bar=\"ZZ&gt;YY\"></div>");
    CHECK(tests[0].Expected
          == u8"#document\n"
             u8"| <html>\n"
             u8"|   <head>\n"
             u8"|   <body>\n"
             u8"|     <div>\n"
             u8"|       bar=\"ZZ>YY\"");
  }

  TEST_CASE("ParseTreeConstructionTests - #document-fragment sets fragment context",
            "[HTML][TreeConstruction]")
  {
    auto tests = Parse("#data\n"
                       "<li>Item</li>\n"
                       "#document-fragment\n"
                       "ul\n"
                       "#errors\n"
                       "(1,1): expected-doctype-but-got-start-tag\n"
                       "#document\n"
                       "| <html>\n"
                       "|   <head>\n"
                       "|   <body>\n"
                       "|     <ul>\n"
                       "|       <li>\n"
                       "|         \"Item\"\n");

    REQUIRE(tests.size() == 1);
    CHECK(tests[0].Input == u8"<li>Item</li>");
    CHECK(tests[0].FragmentContext.has_value());
    CHECK(tests[0].FragmentContext.value() == u8"ul");
  }
}

#pragma endregion

namespace krys::web::html::tests
{
  TEST_CASE("DocumentParser: characters are inserted together, as one text node, before the next token",
            "[HTML][DocumentParser][html:insert-a-character][html:flush-pending-text]"
            "[html:tree-construction-dispatcher]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto observer = CreateRef<dom::MutationObserver>(
      [](const List<Ref<dom::MutationRecord>> &, dom::MutationObserver &) {});
    REQUIRE_FALSE(observer->Observe(*document, {.ChildList = true, .CharacterData = true, .Subtree = true})
                    .HasException());

    // The character reference makes the tokenizer give three character tokens.
    auto parser = CreateParser(*document, utf8_string(u8"<p>x&amp;y</p><p>z"));
    parser->PumpTokenizer();

    auto first = document->Body()->FirstElementChild();
    REQUIRE(first);
    REQUIRE(first->FirstChild());
    CHECK(first->FirstChild() == first->LastChild());
    CHECK(Downcast<Text>(*first->FirstChild()).Data() == u8"x&y");

    // The text was inserted whole, not appended to, and the text at the end was inserted too.
    auto records = observer->TakeRecords();
    CHECK(
      std::ranges::none_of(records, [](const auto &record) { return record->Type() == u8"characterData"; }));
    auto last = document->Body()->LastElementChild();
    REQUIRE(last->FirstChild());
    CHECK(Downcast<Text>(*last->FirstChild()).Data() == u8"z");
  }

  TEST_CASE("DocumentParser: adjusted foreign attributes get their namespace and prefix",
            "[HTML][DocumentParser][html:adjust-foreign-attributes][html:create-an-element-for-the-token]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto parser = CreateParser(
      *document,
      utf8_string(u8"<svg xmlns='http://www.w3.org/2000/svg' xmlns:xlink='http://www.w3.org/1999/xlink' "
                  u8"xlink:href='#a'></svg>"));
    parser->PumpTokenizer();
    auto svg = document->Body()->FirstElementChild();
    REQUIRE(svg);

    // xmlns has no prefix.
    auto xmlns = svg->GetAttributeNodeNS(infra::namespaces::XMLNS, u8"xmlns");
    REQUIRE(xmlns);
    CHECK(xmlns->Prefix() == null);
    CHECK(svg->GetAttribute(u8"xmlns") == DOMString(u8"http://www.w3.org/2000/svg"));

    // xmlns:xlink and xlink:href keep their prefixes.
    auto xlink = svg->GetAttributeNodeNS(infra::namespaces::XMLNS, u8"xlink");
    REQUIRE(xlink);
    CHECK(xlink->Prefix() == infra::namespace_prefixes::XMLNS);
    auto href = svg->GetAttributeNodeNS(infra::namespaces::XLink, u8"href");
    REQUIRE(href);
    CHECK(href->Prefix() == infra::namespace_prefixes::XLink);
  }

  TEST_CASE("DocumentParser: form controls join the open form even when they aren't inside it",
            "[HTML][DocumentParser][html:create-an-element-for-the-token][html:form-element-pointer]")
  {
    auto document = CreateRef<HTMLDocument>();
    // The form start tag in a table inserts the form and pops it straight away, so the controls in the cell
    // aren't its descendants.
    auto parser = CreateParser(*document, utf8_string(u8"<table><form id=f><tr><td><input id=i>"
                                                      u8"<input id=attr form=elsewhere><template><input id=t>"
                                                      u8"</template></td></tr></form></table>"));
    parser->PumpTokenizer();

    auto &form = Downcast<HTMLFormElement>(*document->GetElementById(u8"f"));
    CHECK_FALSE(form.Contains(document->GetElementById(u8"i").get()));
    CHECK(Downcast<HTMLInputElement>(*document->GetElementById(u8"i")).Form() == &form);

    // A listed element with a form attribute goes by the attribute.
    CHECK_FALSE(Downcast<HTMLInputElement>(*document->GetElementById(u8"attr")).Form());

    // Template contents aren't associated.
    auto &templateElement =
      Downcast<HTMLTemplateElement>(*document->QuerySelector(u8"template").ReleaseValue());
    auto *templated = templateElement.Content()->FirstChild();
    REQUIRE(templated);
    CHECK_FALSE(Downcast<HTMLInputElement>(*templated).Form());
  }

  TEST_CASE("DocumentParser: form controls it creates start out reset",
            "[HTML][DocumentParser][html:create-an-element-for-the-token]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto parser = CreateParser(*document, utf8_string(u8"<input id=i type=checkbox checked value=v>"
                                                      u8"<textarea id=t>text</textarea>"
                                                      u8"<select id=s><option>a<option selected>b</select>"));
    parser->PumpTokenizer();

    auto &input = Downcast<HTMLInputElement>(*document->GetElementById(u8"i"));
    CHECK(input.Checked());
    CHECK(input.Value() == u8"v");
    CHECK(Downcast<HTMLTextAreaElement>(*document->GetElementById(u8"t")).Value() == u8"text");
    CHECK(Downcast<HTMLSelectElement>(*document->GetElementById(u8"s")).SelectedIndex() == 1);
  }
}

#define KRYS_EXECUTE_HTML_PARSER_TEST_CASE(FileName, Tags)                                                   \
  TEST_CASE("DocumentParser(" FileName ")", "[HTML][DocumentParser]" Tags)                                   \
  {                                                                                                          \
    krys::web::html::tests::RunTreeConstructionTest(FileName);                                               \
  }

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("adoption-01.dat", "[html:adoption-agency-algorithm]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("adoption-02.dat", "[html:adoption-agency-algorithm]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("appropriate-end-tag-01.dat",
                                   "[html:appropriate-end-tag-token][html:rcdata-end-tag-name-state]"
                                   "[html:rawtext-end-tag-name-state][html:script-data-end-tag-name-state]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("blocks-01.dat", "[html:parsing-main-inbody]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("comments-01.dat", "[html:insert-a-comment]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("doctype-01.dat", "[html:the-initial-insertion-mode]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("entities-01.dat",
                                   "[html:character-reference-state][html:named-character-reference-state]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("entities-02.dat",
                                   "[html:character-reference-state][html:named-character-reference-state]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("foreign-fragment-01.dat",
                                   "[html:parsing-main-inforeign][html:html-fragment-parsing-algorithm]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE(
  "formatting-elements-01.dat",
  "[html:reconstruct-the-active-formatting-elements][html:push-onto-the-list-of-active-formatting-elements]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("foster-parenting-01.dat", "[html:foster-parent]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("frameset-ok-01.dat", "[html:frameset-ok-flag]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("html5test-com.dat", "");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("inbody-01.dat", "[html:parsing-main-inbody]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE(
  "inner-html-01.dat", "[html:html-fragment-parsing-algorithm][html:reset-the-insertion-mode-appropriately]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("isindex-01.dat", "");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("main-element-01.dat", "");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("math-01.dat", "[html:parsing-main-inforeign]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("menuitem-element-01.dat", "");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("namespace-sensitivity-01.dat", "");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("noscript-01.dat", "[html:parsing-main-inheadnoscript]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("plain-text-unsafe-01.dat", "");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("quirks-01.dat", "[html:the-initial-insertion-mode]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("ruby-01.dat", "");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("script-data-01.dat", "[html:script-data-state]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("search-element-01.dat", "");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("select-fragment-01.dat",
                                   "[html:html-fragment-parsing-algorithm][html:parsing-main-inbody]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("svg-01.dat", "[html:parsing-main-inforeign]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tables-01.dat", "[html:parsing-main-intable]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("template-01.dat", "[html:parsing-main-intemplate]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("template-02.dat",
                                   "[html:parsing-main-intemplate][html:parsing-main-intable]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-01.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-02.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-03.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-04.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-05.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-06.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-07.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-08.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-09.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-10.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-11.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-12.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-14.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-15.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-16.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-17.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-18.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-19.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-20.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-21.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-22.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-23.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-24.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-25.dat", "[html:tree-construction]");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tests-26.dat", "[html:tree-construction]");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("tricky-01.dat", "");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("void-in-phrasing-01.dat", "");

KRYS_EXECUTE_HTML_PARSER_TEST_CASE("webkit-01.dat", "");
KRYS_EXECUTE_HTML_PARSER_TEST_CASE("webkit-02.dat", "");

#undef KRYS_EXECUTE_HTML_PARSER_TEST_CASE
