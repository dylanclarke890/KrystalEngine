#include "Krystal.Web/DOM/Internals/QualifiedNameCache.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/DOM/Types/QualifiedName.hpp"

namespace krys::web::dom::tests
{
  TEST_CASE("QualifiedName: equal when the namespace, prefix and local name are",
            "[HTML][QualifiedNameCache]")
  {
    auto div = QualifiedName(u8"http://www.w3.org/1999/xhtml", null, u8"div");
    CHECK(div == QualifiedName(u8"http://www.w3.org/1999/xhtml", null, u8"div"));
    CHECK(div != QualifiedName(u8"http://www.w3.org/1999/xhtml", null, u8"span"));
    CHECK(div != QualifiedName(u8"http://www.w3.org/2000/svg", null, u8"div"));
    CHECK(div != QualifiedName(u8"http://www.w3.org/1999/xhtml", u8"xhtml", u8"div"));
    CHECK(QualifiedName(null, null, u8"localName") == QualifiedName(null, null, u8"localName"));

    // The tag and namespace enums don't make another name.
    auto known =
      QualifiedName(u8"http://www.w3.org/1999/xhtml", null, u8"div", TagName::div, Namespace::HTML);
    CHECK(known
          == QualifiedName(u8"http://www.w3.org/1999/xhtml", null, u8"div", TagName::div, Namespace::HTML));
    CHECK(known.TagName() == TagName::div);
    CHECK(known.Namespace() == Namespace::HTML);
  }

  TEST_CASE("QualifiedName: its parts and names", "[HTML][QualifiedNameCache]")
  {
    auto namespaceURI = DOMStringAtom(u8"http://www.w3.org/1999/xhtml");
    auto prefix = DOMStringAtom(u8"xhtml");
    auto localName = DOMStringAtom(u8"div");
    auto qn = QualifiedName(namespaceURI, prefix, localName);
    CHECK(qn.NamespaceURI() == namespaceURI);
    CHECK(qn.NamespacePrefix() == prefix);
    CHECK(qn.LocalName() == localName);
    CHECK(qn.LocalNameLower() == u8"div");
    CHECK(QualifiedName(namespaceURI, null, u8"DIV").LocalNameLower() == u8"div");

    CHECK(QualifiedName(namespaceURI, u8"custom", u8"element").Name() == u8"custom:element");
    CHECK(QualifiedName(namespaceURI, null, u8"element").Name() == u8"element");

    auto noNamespace = QualifiedName(null, null, u8"localName");
    CHECK(noNamespace.NamespaceURI() == null);
    CHECK(noNamespace.NamespacePrefix() == null);

    // An empty namespace is no namespace.
    auto empty = QualifiedName(DOMStringAtom::Empty(), null, u8"p");
    CHECK(empty.NamespaceURI() == null);
    CHECK(empty == QualifiedName(null, null, u8"p"));
  }

  TEST_CASE("AnyQualifiedName: no prefix, any namespace and any local name", "[HTML][QualifiedNameCache]")
  {
    auto any = AnyQualifiedName();
    CHECK(any.NamespacePrefix() == null);
    CHECK(any.NamespaceURI() == StarAtom());
    CHECK(any.LocalName() == StarAtom());
    CHECK(any == AnyQualifiedName());
  }
}
