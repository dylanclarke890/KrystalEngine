#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Floats/PlacedFloats.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"

namespace krys::web::layout
{
  /// @brief The floats of the block formatting context @p root establishes, placed from the line-left edge
  /// as everything in it is.
  KRYS_NODISCARD UniquePtr<PlacedFloats> CreateBlockLayoutFloats(const ElementBox &root) noexcept;

  /// @brief Whether @p box floats to the line-left side of its containing block, rather than the line-right
  /// one.
  KRYS_NODISCARD bool FloatsToLineLeft(const Box &box) noexcept;

  /// @brief The floats @p box clears, those on the line-left side of its containing block being its floats'
  /// start ones.
  KRYS_NODISCARD Maybe<css::computed::Clear> ClearedFloats(const Box &box) noexcept;
}
