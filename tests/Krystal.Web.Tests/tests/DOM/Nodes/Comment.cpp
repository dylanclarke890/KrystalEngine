#include "Krystal.Web/DOM/Nodes/Comment.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Node.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"

namespace krys::web::dom::tests
{
  TEST_CASE("Comment: constructed, or created as a comment node, with the data in the document",
            "[DOM][Comment][dom:interface-comment][dom:dom-comment-comment][dom:create-a-comment-node]")
  {
    auto document = CreateRef<Document>();

    auto constructed = CreateRef<Comment>(*document, u8"data");
    CHECK(constructed->Data() == u8"data");
    CHECK(&constructed->NodeDocument() == document.get());
    CHECK(constructed->ParentNode() == nullptr);
    CHECK(CreateRef<Comment>(*document)->Data().empty());

    auto created = document->CreateComment(u8"created");
    CHECK(created->Data() == u8"created");
    CHECK(&created->NodeDocument() == document.get());
    // Any data is allowed, even what would end the comment in markup.
    CHECK(document->CreateComment(u8"a --> b")->Data() == u8"a --> b");
  }
}
