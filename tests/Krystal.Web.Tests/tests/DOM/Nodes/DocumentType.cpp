#include "Krystal.Web/DOM/Nodes/DocumentType.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"

namespace krys::web::dom::tests
{
  namespace
  {
    struct DocumentTypeTestData
    {
      Ref<web::Document> Document;
      Ref<DocumentType> DocType;

      DocumentTypeTestData(const DOMString &name, const DOMString &publicId, const DOMString &systemId)
          : Document(CreateRef<web::Document>()),
            DocType(*Document->Implementation().CreateDocumentType(name, publicId, systemId))
      {
      }
    };
  }

  TEST_CASE("Create a doctype: a doctype in the document, with the name and IDs, which default to empty",
            "[DOM][DocumentType][dom:interface-documenttype][dom:create-a-doctype][dom:concept-doctype]"
            "[dom:concept-doctype-name][dom:concept-doctype-publicid][dom:concept-doctype-systemid]"
            "[dom:dom-documenttype-name][dom:dom-documenttype-publicid][dom:dom-documenttype-systemid]")
  {
    DocumentTypeTestData data(u8"html", u8"-//W3C//DTD HTML 4.01//EN",
                              u8"http://www.w3.org/TR/html4/strict.dtd");
    CHECK(&data.DocType->NodeDocument() == data.Document.get());
    CHECK(data.DocType->ParentNode() == nullptr);
    CHECK(data.DocType->Name() == u8"html");
    CHECK(data.DocType->PublicId() == u8"-//W3C//DTD HTML 4.01//EN");
    CHECK(data.DocType->SystemId() == u8"http://www.w3.org/TR/html4/strict.dtd");

    // The parser's doctype, without IDs.
    auto context = CreateRef<HTMLDocument>();
    auto parsed = Document::ParseHTMLUnsafe(*context, u8"<!DOCTYPE html><p>").ReleaseValue();
    auto doctype = parsed->DocType();
    REQUIRE(doctype != nullptr);
    CHECK(doctype->Name() == u8"html");
    CHECK(doctype->PublicId().empty());
    CHECK(doctype->SystemId().empty());
    CHECK(&doctype->NodeDocument() == parsed.get());
  }
}
