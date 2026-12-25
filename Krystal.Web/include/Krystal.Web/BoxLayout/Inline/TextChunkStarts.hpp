#pragma once

#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"

namespace krys::web::layout
{
  class InlineTextBox;

  /// @brief Where the chunks of SVG text start: the offsets of their first characters in each text box's
  /// content, in order.
  /// @see https://svgwg.org/svg2-draft/text.html#TermTextChunk
  using TextChunkStarts = HashMap<const InlineTextBox *, List<size_t>>;
}
