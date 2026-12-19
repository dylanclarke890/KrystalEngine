#pragma once

namespace krys::web
{
  class Document;
}

namespace krys::web::css
{
  class ComputedStyle;

  /// @brief The style of the initial containing block, which the document element inherits from: initial
  /// values, with the zoom, editability and default font the document's settings give.
  ComputedStyle InitialContainingBlockStyleFor(const Document &document) noexcept;
}
