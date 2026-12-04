#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"

namespace krys::boo
{
  class TextureMapper;

  /// @brief What a layer shows in its contents rect other than what's painted into it: an image, an engine
  /// texture, an accelerated image buffer.
  class LayerContents
  {
  public:
    virtual ~LayerContents() noexcept = default;

    /// @brief Draws it over @p rect (the layer's contents rect, in its coordinates), placed by
    /// @p transform, at @p opacity.
    virtual void Draw(TextureMapper &textureMapper, const RectF &rect, const TransformationMatrix &transform,
                      float opacity) noexcept = 0;

    /// @brief Outlines it for the layer's debug border: @p rect, unless it's drawn in parts.
    virtual void DrawDebugBorder(TextureMapper &textureMapper, const Colour &colour, float width,
                                 const RectF &rect, const TransformationMatrix &transform) noexcept;
  };
}
