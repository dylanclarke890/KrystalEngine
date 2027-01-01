#include "Krystal.Web/CSS/Images/ElementImages.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/PendingResources.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"

#include <algorithm>
#include <variant>

namespace krys::web
{
  namespace
  {
    /// @brief Whether anything that @p element's box paints is in view, as it was last laid out.
    KRYS_NODISCARD bool IsShown(Element &element) noexcept
    {
      auto &document = element.NodeDocument();
      auto *view = document.View();
      const auto *style = element.BoxStyle();
      if (!view || !view->Frame().IsVisible() || !style
          || style->Visibility() != css::computed::Visibility::Visible)
      {
        return false;
      }
      const auto *placement = view->LastPlacement();
      if (!placement)
      {
        return false;
      }
      // The canvas may show its background.
      if (&element == document.DocumentElement().get() || &element == document.Body().get())
      {
        return true;
      }
      const auto viewport = RectF(PointF(), SizeF(view->Size()));
      for (const auto &placed : placement->FragmentsOf(element))
      {
        auto rect = placed.Rect;
        if (placed.IsBox())
        {
          // Its marker and shadow, say, may be outside it.
          const auto &fragment = *placed.Fragment;
          if (fragment.PaintedBounds)
          {
            auto painted = RectF(*fragment.PaintedBounds);
            painted.Move(rect.X(), rect.Y());
            rect = UnionRect(rect, painted);
          }
        }
        const auto shown =
          placement->ClippedRectOf(placed, rect, nullptr, [](const painting::FragmentOverflowClip &clip)
                                   { return RectF(FragmentOverflowClipRect(clip)); });
        if (shown && shown->Intersects(viewport))
        {
          return true;
        }
      }
      return false;
    }
  }

  VisibleInViewportState ShowImageFrame(Element &element, CachedImage &image,
                                        ImageAnimatingState animatingState) noexcept
  {
    auto &document = element.NodeDocument();
    if (!document.GetSettings().UsesBoxLayout || !document.View())
    {
      return VisibleInViewportState::No;
    }
    if (animatingState == ImageAnimatingState::Yes && !AllowsImageAnimation(element))
    {
      // It stops at this frame until they're allowed again.
      document.View()->EnsurePausedImages().Add(element, image);
      element.MarkForLayout(dom::LayoutMark::NeedsRepaint);
      return VisibleInViewportState::No;
    }
    if (!IsShown(element))
    {
      if (animatingState == ImageAnimatingState::Yes)
      {
        document.View()->EnsurePausedImages().Add(element, image);
        return VisibleInViewportState::No;
      }
      element.MarkForLayout(dom::LayoutMark::NeedsRepaint);
      return VisibleInViewportState::No;
    }
    element.MarkForLayout(dom::LayoutMark::NeedsRepaint);
    return VisibleInViewportState::Yes;
  }

  bool AllowsImageAnimation(const Element &element) noexcept
  {
    const auto *frame = element.NodeDocument().Frame();
    return !frame || frame->ImageAnimationEnabled();
  }

#pragma region ElementImages

  ElementImages::ElementImages(Element &element) noexcept : _element {element}
  {
  }

  ElementImages::~ElementImages() noexcept
  {
    for (const auto &used : _images)
    {
      used.Image->RemoveClient(static_cast<CachedImageClient &>(*this));
    }
  }

  List<ElementImages::UsedImage> ElementImages::ImagesIn(css::ComputedStyle &style) noexcept
  {
    List<UsedImage> images;
    const auto add = [&](RefPtr<StyleImage> image, bool isLaidOut)
    {
      if (image && !image->IsPending())
      {
        images.push_back({.Image = krys::move(image), .IsLaidOut = isLaidOut});
      }
    };
    const auto addFrom = [&](const css::ComputedStyle &from, bool hasMarkerImage)
    {
      for (const auto &layer : from.BackgroundLayers().UsedValues())
      {
        add(layer.GetImage().TryStyleImage(), false);
      }
      for (const auto &layer : from.MaskLayers().UsedValues())
      {
        add(layer.GetImage().TryStyleImage(), false);
      }
      add(from.BorderImageSource().TryStyleImage(), false);
      add(from.MaskBorderSource().TryStyleImage(), false);
      add(from.ShapeOutside().GetImage(), true);
      if (const auto *content = from.Content().TryData())
      {
        for (const auto &item : content->List)
        {
          if (const auto *image = std::get_if<css::computed::Content::Image>(&item))
          {
            add(image->Value.Value, true);
          }
        }
      }
      // It's inherited by much that has no marker.
      if (hasMarkerImage)
      {
        add(from.ListStyleImage().TryStyleImage(), true);
      }
    };
    addFrom(style, style.Display() == css::computed::Display::ListItem);
    for (const auto type : {css::PseudoElementType::Marker, css::PseudoElementType::FirstLine,
                            css::PseudoElementType::FirstLetter, css::PseudoElementType::Backdrop})
    {
      if (const auto *pseudoStyle = style.GetCachedPseudoStyle({type}))
      {
        addFrom(*pseudoStyle, type == css::PseudoElementType::Marker);
      }
    }
    return images;
  }

  void ElementImages::Update(UniquePtr<ElementImages> &images, Element &element,
                             css::ComputedStyle &style) noexcept
  {
    // LoadPendingResources() loads the first line's.
    for (const auto type : {css::PseudoElementType::Marker, css::PseudoElementType::FirstLetter,
                            css::PseudoElementType::Backdrop})
    {
      if (auto *pseudoStyle = style.GetCachedPseudoStyle({type}))
      {
        css::LoadPendingResources(*pseudoStyle, element.NodeDocument());
      }
    }
    auto used = ImagesIn(style);
    if (used.empty())
    {
      images = nullptr;
      return;
    }
    if (!images)
    {
      images = CreateUnique<ElementImages>(element);
    }
    images->Use(krys::move(used));
  }

  void ElementImages::Use(List<UsedImage> images) noexcept
  {
    if (std::ranges::equal(images, _images,
                           [](const UsedImage &a, const UsedImage &b) { return a.IsSameUse(b); }))
    {
      return;
    }
    _isUpdating = true;
    // Added before the last are removed, so that one that's in both keeps loading and animating.
    for (auto &used : images)
    {
      used.Image->AddClient(static_cast<CachedImageClient &>(*this));
      for (const auto &before : _images)
      {
        if (before.Image == used.Image && before.LoadedSize)
        {
          used.LoadedSize = before.LoadedSize;
        }
      }
    }
    std::swap(images, _images);
    for (const auto &used : images)
    {
      used.Image->RemoveClient(static_cast<CachedImageClient &>(*this));
    }
    _isUpdating = false;
  }

  void ElementImages::ImageChanged(CachedImage *image, const RectI *) noexcept
  {
    if (_isUpdating || !_element.BoxStyle())
    {
      return;
    }
    auto mark = dom::LayoutMark::NeedsRepaint;
    for (auto &used : _images)
    {
      // Generated images don't say which one of theirs it was.
      auto *cachedImage = used.Image->GetCachedImage();
      if (!used.IsLaidOut || (image && cachedImage && cachedImage != image))
      {
        continue;
      }
      const auto isLoaded = cachedImage && !cachedImage->IsLoading() && !cachedImage->ErrorOccurred();
      const auto size =
        isLoaded ? Maybe<SizeF>(SizeF(cachedImage->ImageSizeForRenderer(nullptr, 1.f))) : null;
      if (!size || size != used.LoadedSize)
      {
        mark = dom::LayoutMark::NeedsBoxes;
      }
      used.LoadedSize = size;
    }
    _element.MarkForLayout(mark);
  }

  VisibleInViewportState ElementImages::ImageFrameAvailable(CachedImage &image,
                                                            ImageAnimatingState animatingState,
                                                            const RectI *) noexcept
  {
    return ShowImageFrame(_element, image, animatingState);
  }

  void ElementImages::DidRemoveCachedImageClient(CachedImage &image) noexcept
  {
    if (auto *view = _element.NodeDocument().View(); view && view->ExistingPausedImages())
    {
      view->ExistingPausedImages()->Remove(_element, image);
    }
  }

  void ElementImages::ScheduleRenderingUpdateForImage(CachedImage &) noexcept
  {
    if (auto *frame = _element.NodeDocument().Frame())
    {
      frame->ScheduleRenderingUpdate({RenderingUpdateStep::Images});
    }
  }

  bool ElementImages::AllowsAnimation() const noexcept
  {
    return AllowsImageAnimation(_element);
  }

  bool ElementImages::UseSystemDarkAppearance() const noexcept
  {
    const auto *frame = _element.NodeDocument().Frame();
    return frame && frame->UseDarkAppearance();
  }

#pragma endregion

#pragma region PausedImages

  void PausedImages::Add(Element &element, CachedImage &image) noexcept
  {
    std::erase_if(_images, [](const PausedImage &paused) { return !paused.In; });
    if (std::ranges::none_of(_images, [&](const PausedImage &paused)
                             { return paused.In.get() == &element && paused.Image.get() == &image; }))
    {
      _images.push_back({CreateWeakPtr<Element>(&element), CachedResourceHandle<CachedImage>(&image)});
    }
  }

  void PausedImages::Remove(const Element &element, const CachedImage &image) noexcept
  {
    std::erase_if(_images, [&](const PausedImage &paused)
                  { return !paused.In || (paused.In.get() == &element && paused.Image.get() == &image); });
  }

  bool PausedImages::Contains(const Element &element) const noexcept
  {
    return std::ranges::any_of(_images,
                               [&](const PausedImage &paused) { return paused.In.get() == &element; });
  }

  void PausedImages::ResumeVisible() noexcept
  {
    List<PausedImage> resumed;
    for (auto &paused : std::exchange(_images, {}))
    {
      if (paused.In)
      {
        (AllowsImageAnimation(*paused.In) && IsShown(*paused.In) ? resumed : _images)
          .push_back(krys::move(paused));
      }
    }
    for (const auto &paused : resumed)
    {
      paused.In->MarkForLayout(dom::LayoutMark::NeedsRepaint);
      if (RefPtr<Image> image = ShareRefPtr(paused.Image->GetImage()))
      {
        if (auto *svgImage = DynamicDowncast<SVGImage>(*image))
        {
          svgImage->ScheduleStartAnimation();
        }
        else
        {
          image->StartAnimation();
        }
      }
    }
  }

#pragma endregion
}
