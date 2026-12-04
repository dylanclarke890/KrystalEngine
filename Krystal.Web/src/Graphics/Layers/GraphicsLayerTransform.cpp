#include "Krystal.Web/Graphics/Layers/GraphicsLayerTransform.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayer.hpp"

namespace krys::web
{
  GraphicsLayerTransform GraphicsLayerTransform::For(const GraphicsLayer &layer,
                                                     const TransformationMatrix &parentChildren) noexcept
  {
    return For(layer, parentChildren, layer.Transform());
  }

  GraphicsLayerTransform GraphicsLayerTransform::For(const GraphicsLayer &layer,
                                                     const TransformationMatrix &parentChildren,
                                                     const TransformationMatrix &transform) noexcept
  {
    // The anchor point, in the layer's coordinates, is the origin its transforms apply about.
    const auto &anchor = layer.AnchorPoint();
    const float originX = anchor.X() * layer.Size().Width();
    const float originY = anchor.Y() * layer.Size().Height();
    const PointF position {layer.Position() - layer.BoundsOrigin()};

    // Into the parent's children's coordinates at the anchor point, then the layer's transform.
    TransformationMatrix aboutAnchor = parentChildren;
    aboutAnchor.Translate3d(position.X() + originX, position.Y() + originY, anchor.Z()).Multiply(transform);

    GraphicsLayerTransform result {.Layer = aboutAnchor, .Children = krys::move(aboutAnchor)};
    result.Layer.Translate3d(-originX, -originY, -anchor.Z());
    if (!layer.Preserves3D())
    {
      result.Children = result.Children.To2dTransform();
    }
    result.Children.Multiply(layer.ChildrenTransform()).Translate3d(-originX, -originY, -anchor.Z());
    return result;
  }
}
