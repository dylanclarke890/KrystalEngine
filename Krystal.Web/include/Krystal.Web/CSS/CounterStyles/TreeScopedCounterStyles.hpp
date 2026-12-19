#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"

namespace krys::web
{
  class Node;
}

namespace krys::web::css
{
  class CounterStyle;

  /// @brief The counter style named @p name for @p node, with its references resolved: the shadow trees
  /// @p node is in define their own, looked up from the innermost out, then the document's, then the
  /// predefined ones.
  /// @see https://drafts.csswg.org/css-scoping/#shadow-names
  KRYS_NODISCARD Ref<CounterStyle> ResolvedCounterStyleFor(const Node &node,
                                                           const CSSOMStringAtom &name) noexcept;
}
