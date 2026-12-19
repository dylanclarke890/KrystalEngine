#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"

namespace krys::web
{
  class Document;
}

namespace krys::web::css
{
  class ComputedStyle;
  class StyleUpdate;

  /// @brief Gives the initial containing block and the document element the principal writing mode: the
  /// writing mode and direction set on `<body>`, or else on the document element.
  /// @param update The style update holding the document element's (and `<body>`'s) new style; it gets the
  /// initial containing block's and the document element's changes.
  /// @see https://drafts.csswg.org/css-writing-modes-4/#principal-flow
  void PropagatePrincipalWritingMode(Document &document, StyleUpdate &update) noexcept;

  /// @brief @p style, the document element's, without the principal writing mode
  /// PropagatePrincipalWritingMode gave it; null if it has none.
  KRYS_NODISCARD UniquePtr<ComputedStyle>
    StyleWithoutPropagatedWritingMode(const ComputedStyle &style) noexcept;
}
