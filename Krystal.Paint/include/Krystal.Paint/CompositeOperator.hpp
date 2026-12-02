#pragma once

#include "Krystal.Core/Numeric.hpp"

namespace krys
{
  /// @brief How a draw or a layer combines with what's beneath it: the Porter-Duff operators on premultiplied
  /// colours, the source being what's drawn and the destination what's beneath.
  enum class CompositeOperator : uint8
  {
    SourceOver,
    Clear,
    Copy,
    SourceIn,
    SourceOut,
    SourceAtop,
    DestinationOver,
    DestinationIn,
    DestinationOut,
    DestinationAtop,
    Xor,
    PlusLighter,
  };

  consteval CompositeOperator MaxEnumValue(CompositeOperator) noexcept
  {
    return CompositeOperator::PlusLighter;
  }
}
