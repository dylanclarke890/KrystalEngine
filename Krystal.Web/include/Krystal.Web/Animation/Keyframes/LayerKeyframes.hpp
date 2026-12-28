#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerKeyframeValueList.hpp"

namespace krys::web
{
  class BlendingKeyframes;

  /// @brief What @p keyframes have a layer animate: a list for each of the properties that one can, of a box
  /// whose transform reference box is @p referenceSize large. A filter that only painting can draw is left
  /// out.
  KRYS_NODISCARD List<GraphicsLayerKeyframeValueList> LayerKeyframesOf(const BlendingKeyframes &keyframes,
                                                                       const SizeF &referenceSize) noexcept;
}
