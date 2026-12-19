#include "Krystal.Web/DOM/Internals/NameValidation.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::dom::tests
{
  namespace
  {
    constexpr const char8 *XHTML_NS = u8"http://www.w3.org/1999/xhtml";
    constexpr const char8 *XML_NS = u8"http://www.w3.org/XML/1998/namespace";
    constexpr const char8 *XMLNS_NS = u8"http://www.w3.org/2000/xmlns/";

    /// @brief "foo\0bar".
    DOMString NameWithNull()
    {
      DOMString name = u8"foobar";
      name.insert(name.begin() + 3uz, '\0');
      return name;
    }

    /// @brief Whether validating and extracting @p qualifiedName throws @p code.
    bool ExtractThrows(const char8 *namespaceURI, const char8 *qualifiedName,
                       ValidateAndExtractContext context, ExceptionCode code)
    {
      auto result = NameValidation::ValidateAndExtract(namespaceURI, qualifiedName, context);
      return result.HasException() && result.GetException().Code() == code;
    }

    /// @brief Whether validating and extracting @p qualifiedName gives @p prefix and @p localName in
    /// @p namespaceURI.
    bool ExtractGives(const char8 *namespaceURI, const char8 *qualifiedName,
                      ValidateAndExtractContext context, Maybe<DOMStringView> prefix, DOMStringView localName)
    {
      auto result = NameValidation::ValidateAndExtract(namespaceURI, qualifiedName, context);
      if (result.HasException())
      {
        return false;
      }
      const auto &name = result.Value();
      const bool samePrefix = prefix
                                ? name.NamespacePrefix() != null && name.NamespacePrefix().View() == *prefix
                                : name.NamespacePrefix() == null;
      return name.NamespaceURI().View() == DOMStringView(namespaceURI) && samePrefix
             && name.LocalName().View() == localName;
    }
  }

  TEST_CASE("Valid namespace prefix: non-empty, without ASCII whitespace, NULL, '/' or '>'",
            "[HTML][NameValidation][dom:valid-namespace-prefix]")
  {
    CHECK(NameValidation::IsValidNamespacePrefix(u8"foo"));
    CHECK_FALSE(NameValidation::IsValidNamespacePrefix(u8""));
    CHECK_FALSE(NameValidation::IsValidNamespacePrefix(u8"foo bar"));
    CHECK_FALSE(NameValidation::IsValidNamespacePrefix(NameWithNull()));
    CHECK_FALSE(NameValidation::IsValidNamespacePrefix(u8"foo/bar"));
    CHECK_FALSE(NameValidation::IsValidNamespacePrefix(u8"foo>bar"));
  }

  TEST_CASE("Valid attribute local name: non-empty, without ASCII whitespace, NULL, '/', '=' or '>'",
            "[HTML][NameValidation][dom:valid-attribute-local-name]")
  {
    CHECK(NameValidation::IsValidAttributeLocalName(u8"foo"));
    CHECK_FALSE(NameValidation::IsValidAttributeLocalName(u8""));
    CHECK_FALSE(NameValidation::IsValidAttributeLocalName(u8"foo bar"));
    CHECK_FALSE(NameValidation::IsValidAttributeLocalName(NameWithNull()));
    CHECK_FALSE(NameValidation::IsValidAttributeLocalName(u8"foo/bar"));
    CHECK_FALSE(NameValidation::IsValidAttributeLocalName(u8"foo=bar"));
    CHECK_FALSE(NameValidation::IsValidAttributeLocalName(u8"foo>bar"));
  }

  TEST_CASE("Valid element local name: an ASCII alpha start is lenient, others follow the name production",
            "[HTML][NameValidation][dom:valid-element-local-name]")
  {
    CHECK_FALSE(NameValidation::IsValidElementLocalName(u8""));

    // An ASCII alpha start: anything but ASCII whitespace, NULL, '/' and '>' follows.
    CHECK(NameValidation::IsValidElementLocalName(u8"foo"));
    CHECK(NameValidation::IsValidElementLocalName(u8"foo!bar"));
    CHECK_FALSE(NameValidation::IsValidElementLocalName(u8"foo bar"));
    CHECK_FALSE(NameValidation::IsValidElementLocalName(NameWithNull()));
    CHECK_FALSE(NameValidation::IsValidElementLocalName(u8"foo/bar"));
    CHECK_FALSE(NameValidation::IsValidElementLocalName(u8"foo>bar"));

    // Otherwise it starts with ':', '_' or a non-ASCII code point (up to U+10FFFF)...
    CHECK(NameValidation::IsValidElementLocalName(u8":"));
    CHECK(NameValidation::IsValidElementLocalName(u8"_"));
    CHECK(NameValidation::IsValidElementLocalName(u8"é"));
    CHECK(NameValidation::IsValidElementLocalName(u8"\U0001F600"));
    CHECK(NameValidation::IsValidElementLocalName(u8"\U0010FFFFx"));
    CHECK_FALSE(NameValidation::IsValidElementLocalName(u8"1foo"));
    CHECK_FALSE(NameValidation::IsValidElementLocalName(u8"-foo"));

    // ... and goes on with ASCII alphanumerics, '-', '.', ':', '_' and non-ASCII code points.
    CHECK(NameValidation::IsValidElementLocalName(u8"foo-bar"));
    CHECK(NameValidation::IsValidElementLocalName(u8"foo.bar"));
    CHECK(NameValidation::IsValidElementLocalName(u8"foo:bar"));
    CHECK(NameValidation::IsValidElementLocalName(u8"foo_bar"));
    CHECK(NameValidation::IsValidElementLocalName(u8"fooébar"));
    CHECK(NameValidation::IsValidElementLocalName(u8"_\U0001F600"));
    CHECK_FALSE(NameValidation::IsValidElementLocalName(u8"_foo!"));

    // Invalid UTF-8 isn't a name.
    auto bytes = [](const char *text)
    {
      return DOMString(reinterpret_cast<const char8 *>(text));
    };
    CHECK_FALSE(NameValidation::IsValidElementLocalName(bytes("_\xFF")));
    CHECK_FALSE(NameValidation::IsValidElementLocalName(bytes("\xC3")));
    CHECK_FALSE(NameValidation::IsValidXMLName(bytes("a\xFF"
                                                     "b")));
    CHECK(NameValidation::IsValidXMLName(u8"a\u00E9b"));
  }

  TEST_CASE("Valid doctype name: without ASCII whitespace, NULL or '>', and possibly empty",
            "[HTML][NameValidation][dom:valid-doctype-name]")
  {
    CHECK(NameValidation::IsValidDocTypeName(u8"foobar"));
    CHECK(NameValidation::IsValidDocTypeName(u8""));
    CHECK_FALSE(NameValidation::IsValidDocTypeName(u8"foo bar"));
    CHECK_FALSE(NameValidation::IsValidDocTypeName(NameWithNull()));
    CHECK_FALSE(NameValidation::IsValidDocTypeName(u8"foo>bar"));
  }

  TEST_CASE("Validate and extract: splits a qualified name and checks it against its namespace",
            "[HTML][NameValidation][dom:validate-and-extract]")
  {
    using enum ValidateAndExtractContext;
    constexpr auto InvalidCharacter = ExceptionCode::InvalidCharacterError;
    constexpr auto NamespaceError = ExceptionCode::NamespaceError;

    for (auto context : {Attribute, Element})
    {
      CHECK(ExtractGives(XHTML_NS, u8"foo:bar", context, u8"foo", u8"bar"));
      // Only the first ':' separates the prefix.
      CHECK(ExtractGives(XHTML_NS, u8"a:b:c", context, u8"a", u8"b:c"));
      CHECK(ExtractThrows(XHTML_NS, u8"foo:", context, InvalidCharacter));
    }
    CHECK(ExtractThrows(XHTML_NS, u8":foo", Element, InvalidCharacter));
    CHECK(ExtractThrows(XHTML_NS, u8"foo:bar=", Attribute, InvalidCharacter));
    CHECK(ExtractThrows(XHTML_NS, u8"foo:bar>", Element, InvalidCharacter));

    // An empty namespace is null, and a prefix needs a namespace.
    auto unprefixed = NameValidation::ValidateAndExtract(u8"", u8"foo", Element);
    REQUIRE_FALSE(unprefixed.HasException());
    CHECK(unprefixed.Value().NamespaceURI() == null);
    CHECK(unprefixed.Value().NamespacePrefix() == null);
    CHECK(unprefixed.Value().LocalName().View() == u8"foo");
    CHECK(ExtractThrows(u8"", u8"foo:bar", Element, NamespaceError));

    // The xml prefix needs the XML namespace.
    CHECK(ExtractGives(XML_NS, u8"xml:foo", Element, u8"xml", u8"foo"));
    CHECK(ExtractThrows(XHTML_NS, u8"xml:foo", Element, NamespaceError));

    // xmlns, as the qualified name or the prefix, needs the XMLNS namespace, and the other way round.
    CHECK(ExtractGives(XMLNS_NS, u8"xmlns:foo", Element, u8"xmlns", u8"foo"));
    CHECK(ExtractGives(XMLNS_NS, u8"xmlns", Attribute, null, u8"xmlns"));
    CHECK(ExtractThrows(XHTML_NS, u8"xmlns:foo", Element, NamespaceError));
    CHECK(ExtractThrows(u8"", u8"xmlns", Attribute, NamespaceError));
    CHECK(ExtractThrows(XHTML_NS, u8"xmlns", Element, NamespaceError));
    CHECK(ExtractThrows(XMLNS_NS, u8"foo", Attribute, NamespaceError));
    CHECK(ExtractThrows(XMLNS_NS, u8"bar:xmlns", Element, NamespaceError));
  }

  TEST_CASE("NameValidation::IsValidCustomElementName", "[HTML][NameValidation]")
  {
    CHECK(NameValidation::IsValidCustomElementName(u8"x-widget"));
    CHECK(NameValidation::IsValidCustomElementName(u8"my-element-2"));
    CHECK_FALSE(NameValidation::IsValidCustomElementName(u8"div"));
    CHECK_FALSE(NameValidation::IsValidCustomElementName(u8"a"));
    CHECK_FALSE(NameValidation::IsValidCustomElementName(u8"X-widget"));
    CHECK_FALSE(NameValidation::IsValidCustomElementName(u8"x-Widget"));
    CHECK_FALSE(NameValidation::IsValidCustomElementName(u8"font-face"));
  }
}
