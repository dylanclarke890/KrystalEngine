#pragma once

#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLStyleElement.hpp"

namespace krys::web::css::tests
{
  inline const Colour Blue {Colour::blue};

  /// @brief @p string as an atom.
  KRYS_NODISCARD inline CSSOMStringAtom Atom(utf8_stringview string) noexcept
  {
    return CSSOMStringAtom(string);
  }

  /// @brief A style sheet parsed from @p text in standards mode.
  KRYS_NODISCARD inline Ref<css::StyleSheetContents> ParseSheet(utf8_stringview text)
  {
    auto sheet = css::StyleSheetContents::Create(css::ParserContext(css::ParserMode::HTMLStandard));
    sheet->ParseString(CSSOMString(text));
    return sheet;
  }

  /// @brief A document parsed from @p markup, with its style sheets collected.
  KRYS_NODISCARD inline Ref<HTMLDocument> ParseWithStyleSheets(utf8_string markup) noexcept
  {
    auto document = web::tests::ParseDocument(krys::move(markup));
    document->TreeScopeStyle().FlushPendingUpdate();
    return document;
  }

  /// @brief The style @p element was rendered with, which it must have.
  KRYS_NODISCARD inline const ComputedStyle &Rendered(const Element &element)
  {
    auto *style = element.BoxStyle();
    REQUIRE(style);
    return *style;
  }

  /// @brief Whether @p element was rendered blue.
  KRYS_NODISCARD inline bool IsBlue(const Element &element)
  {
    return Rendered(element).Color() == Blue;
  }

  /// @brief A new style element of @p document with @p text as its sheet.
  KRYS_NODISCARD inline Ref<HTMLStyleElement> CreateStyle(Document &document, DOMString text)
  {
    auto style = CreateRef<HTMLStyleElement>(document);
    REQUIRE_FALSE(style->TextContent(krys::move(text)).HasException());
    return style;
  }
}
