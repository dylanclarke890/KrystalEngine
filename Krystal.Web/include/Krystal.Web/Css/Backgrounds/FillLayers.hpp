#pragma once

#include "Krystal.Web/Css/Backgrounds/Computed/BackgroundSize.hpp"
#include "Krystal.Web/Css/Backgrounds/Computed/FillAttachment.hpp"
#include "Krystal.Web/Css/Backgrounds/Computed/FillBox.hpp"
#include "Krystal.Web/Css/Images/Computed/ImageOrNone.hpp"
#include "Krystal.Web/Css/Values/Computed/CoordinatedValueList.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"
#include <algorithm>

namespace krys::web
{
  class RenderElement;
}

namespace krys::web::css
{
  /// @brief A background or mask layer: an image placed in the element's box, which painting and repainting
  /// treat alike.
  /// FIXME: Whether a layer's image has HDR content, once there's HDR.
  template <typename T>
  concept FillLayer = CoordinatedValueListValue<T> && requires(const T &layer) {
    { layer.GetImage() } -> SameType<const computed::ImageOrNone &>;
    { layer.HasImage() } -> SameType<bool>;
    { layer.GetSize() } -> SameType<const computed::BackgroundSize &>;
    { layer.GetAttachment() } -> SameType<computed::FillAttachment>;
    { layer.GetClip() } -> SameType<computed::FillBox>;
  };

  /// @brief Whether every layer of @p layers that draws an image has loaded it for @p renderer.
  template <FillLayer T>
  KRYS_NODISCARD bool ImagesAreLoaded(const computed::CoordinatedValueList<T> &layers,
                                      const RenderElement &renderer) noexcept
  {
    return std::ranges::all_of(layers.UsedValues(),
                               [&renderer](const T &layer)
                               {
                                 auto image = layer.GetImage().TryStyleImage();
                                 return !image || image->IsLoaded(&renderer);
                               });
  }

  /// @brief Whether a layer of @p layers draws an image.
  template <FillLayer T>
  KRYS_NODISCARD bool HasImageInAnyLayer(const computed::CoordinatedValueList<T> &layers) noexcept
  {
    return std::ranges::any_of(layers.UsedValues(), [](const T &layer) { return layer.HasImage(); });
  }

  /// @brief Whether a layer of @p layers draws an image attached as @p attachment.
  template <FillLayer T>
  KRYS_NODISCARD bool HasImageWithAttachment(const computed::CoordinatedValueList<T> &layers,
                                             computed::FillAttachment attachment) noexcept
  {
    return std::ranges::any_of(layers.UsedValues(), [attachment](const T &layer)
                               { return layer.HasImage() && layer.GetAttachment() == attachment; });
  }

  /// @brief Whether every layer of @p layers draws an image fixed to the viewport, so none moves with the
  /// element's scrolling.
  template <FillLayer T>
  KRYS_NODISCARD bool HasEntirelyFixedBackground(const computed::CoordinatedValueList<T> &layers) noexcept
  {
    return std::ranges::all_of(
      layers.UsedValues(), [](const T &layer)
      { return layer.HasImage() && layer.GetAttachment() == computed::FillAttachment::FixedBackground; });
  }

  /// @brief Whether a layer of @p layers is clipped to the element's text (`background-clip: text`).
  template <FillLayer T>
  KRYS_NODISCARD bool HasAnyBackgroundClipText(const computed::CoordinatedValueList<T> &layers) noexcept
  {
    return std::ranges::any_of(layers.UsedValues(),
                               [](const T &layer) { return layer.GetClip() == computed::FillBox::Text; });
  }

  /// @brief The style image of the first layer of @p layers that draws @p image; null if none does.
  template <FillLayer T>
  KRYS_NODISCARD RefPtr<StyleImage> FindLayerImage(const computed::CoordinatedValueList<T> &layers,
                                                   WrappedImagePtr image) noexcept
  {
    for (const auto &layer : layers.UsedValues())
    {
      if (auto layerImage = layer.GetImage().TryStyleImage(); layerImage && layerImage->Data() == image)
      {
        return layerImage;
      }
    }
    return nullptr;
  }
}
