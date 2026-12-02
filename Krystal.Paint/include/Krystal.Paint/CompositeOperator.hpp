#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Paint/BlendMode.hpp"

namespace krys
{
  /// @brief How a draw or a layer combines with what's beneath it: the Porter-Duff operators on premultiplied
  /// colours, the source being what's drawn and the destination what's beneath, plus canvas's `darker`,
  /// `lighter` and `difference`.
  enum class CompositeOperator : uint8
  {
    Clear,
    Copy,
    SourceOver,
    SourceIn,
    SourceOut,
    SourceAtop,
    DestinationOver,
    DestinationIn,
    DestinationOut,
    DestinationAtop,
    Xor,
    PlusDarker,
    PlusLighter,
    Difference,
  };

  consteval CompositeOperator MaxEnumValue(CompositeOperator) noexcept
  {
    return CompositeOperator::Difference;
  }

  /// @brief A compositing operator and a blend mode, which a draw uses together.
  struct CompositeMode
  {
    CompositeOperator Operation;
    krys::BlendMode BlendMode;

    KRYS_NODISCARD constexpr bool operator==(const CompositeMode &) const noexcept = default;
  };
}
