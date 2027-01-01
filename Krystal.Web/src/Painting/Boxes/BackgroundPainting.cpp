#include "Krystal.Web/Painting/Boxes/BackgroundPainting.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundLayers.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/MixBlendMode.hpp"
#include "Krystal.Web/CSS/HighlightApi/Highlight.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "Krystal.Web/Painting/SVG/SVGPainter.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"
#include "Krystal.Web/Painting/Text/TextPainting.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImageForContainer.hpp"

#include <algorithm>
#include <ranges>

namespace krys::web::painting
{
  namespace
  {
    KRYS_NODISCARD Colour FragmentBackgroundColour(const css::ComputedStyle &style) noexcept
    {
      return style.ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
    }
  }

  bool HasFragmentBackground(const css::ComputedStyle &style) noexcept
  {
    return FragmentBackgroundColour(style).IsVisible() || css::HasImageInAnyLayer(style.BackgroundLayers());
  }

  const layout::Box *CanvasBackgroundBox(const layout::BoxFragment &root) noexcept
  {
    if (root.Children.empty())
    {
      return nullptr;
    }
    const auto &rootElement = root.Children.front();
    if (HasFragmentBackground(rootElement.GeneratingBox->Style()))
    {
      return rootElement.GeneratingBox.get();
    }
    // It can be positioned out of the root element's fragment, or in the anonymous boxes of a table's.
    auto find = [](auto &self, const layout::ElementBox &parent) -> const layout::Box *
    {
      for (const auto *child = parent.FirstChild(); child; child = child->NextSibling())
      {
        if (child->IsBodyBox())
        {
          return child;
        }
        const auto *childBox = child->IsAnonymous() ? DynamicDowncast<layout::ElementBox>(*child) : nullptr;
        if (const auto *body = childBox ? self(self, *childBox) : nullptr)
        {
          return body;
        }
      }
      return nullptr;
    };
    const auto *body = find(find, Downcast<layout::ElementBox>(*rootElement.GeneratingBox));
    if (body && css::used::Contain(body->Style()).IsNone()
        && css::used::Contain(rootElement.GeneratingBox->Style()).IsNone())
    {
      return body;
    }
    return rootElement.GeneratingBox.get();
  }

  BleedAvoidance FragmentBleedAvoidance(const css::ComputedStyle &style, float deviceScaleFactor) noexcept
  {
    if (!HasFragmentBackground(style) || !css::computed::HasBorder(style)
        || !css::computed::HasBorderRadius(style))
    {
      return BleedAvoidance::None;
    }
    auto edges = GetBorderEdges(style, deviceScaleFactor);
    if (std::ranges::all_of(AllBoxSides,
                            [&](BoxSide side) { return edges.At(side).ObscuresBackgroundEdge(1.f); }))
    {
      return BleedAvoidance::ShrinkBackground;
    }
    // A top layer is known to be opaque only as a single colour: images aren't decoded to tell.
    const auto &layers = style.BackgroundLayers();
    auto opaqueTopLayer = layers.UsedFirst().GetClip() == css::computed::FillBox::BorderBox
                          && layers.UsedLength() == 1 && !layers.UsedFirst().HasImage()
                          && FragmentBackgroundColour(style).IsOpaque();
    if (opaqueTopLayer && !css::computed::IsNativeAppearance(style.UsedAppearance())
        && std::ranges::all_of(AllBoxSides,
                               [&](BoxSide side) { return edges.At(side).ObscuresBackground(); }))
    {
      return BleedAvoidance::BackgroundOverBorder;
    }
    return BleedAvoidance::UseTransparencyLayer;
  }

  bool FragmentShadowGoesWithBackground(const css::ComputedStyle &style, BleedAvoidance bleed,
                                        bool isTableCell, bool isInlinePiece) noexcept
  {
    if (bleed != BleedAvoidance::None || isTableCell)
    {
      return false;
    }
    auto outerShadows = 0;
    for (const auto &shadow : style.BoxShadow())
    {
      if (css::computed::IsInset(shadow))
      {
        continue;
      }
      if (++outerShadows > 1 || !shadow.Spread.IsZero())
      {
        return false;
      }
    }
    if (!outerShadows || !FragmentBackgroundColour(style).IsOpaque())
    {
      return false;
    }
    const auto &bottom = style.BackgroundLayers().UsedLast();
    auto hasImage = bottom.GetImage().TryStyleImage() != nullptr;
    auto rounded = css::computed::HasBorderRadius(style);
    return bottom.GetClip() == css::computed::FillBox::BorderBox && !(hasImage && rounded)
           && !(isInlinePiece && (hasImage || rounded));
  }

  void ApplyFragmentBackgroundShadow(GraphicsContext &context, const css::ComputedStyle &style) noexcept
  {
    for (const auto &shadow : style.BoxShadow())
    {
      if (css::computed::IsInset(shadow))
      {
        continue;
      }
      const auto &zoom = style.UsedZoomForLength();
      auto blur = shadow.Blur.ResolveZoom(zoom);
      context.SetDropShadow(
        {.Offset = SizeF(shadow.Location->x().ResolveZoom(zoom), shadow.Location->y().ResolveZoom(zoom)),
         .BlurRadius = {blur, blur},
         .Colour = style.ColorResolvingCurrentColor(shadow.Color).ToColourTypeLossy<SRGBA<uint8>>()});
      return;
    }
  }

  img::ImageOrientation FragmentImageOrientation(const css::ComputedStyle &style) noexcept
  {
    return css::ToPlatform<css::computed::ImageOrientation> {}(style.ImageOrientation());
  }

  ImageNaturalDimensions BackgroundImageNaturalDimensions(const StyleImage &image,
                                                          const css::ComputedStyle &style,
                                                          img::ImageOrientation orientation) noexcept
  {
    if (!image.ImageHasNaturalDimensions())
    {
      return {};
    }
    auto natural = image.NaturalDimensions(nullptr, orientation);
    // An SVG element's user space is scaled already.
    auto zoom = style.UseSVGZoomRulesForLength() ? 1.f : style.UsedZoom();
    for (auto *dimension : {&natural.Width, &natural.Height})
    {
      if (*dimension)
      {
        **dimension = std::max(**dimension * zoom, std::min(**dimension, 1.f));
      }
    }
    return natural.ScaledBy(1.f / image.ImageScaleFactor());
  }

  void PaintFragmentTextMask(GraphicsContext &context, const layout::BoxFragment &fragment,
                             LayoutPoint offset, const layout::Box *inlineBox,
                             const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
  {
    auto maskScope = scope;
    maskScope.ForceBlackText = true;
    for (const auto &line : fragment.Lines)
    {
      for (const auto &item : line.Items)
      {
        if (Is<layout::InlineTextBox>(*item.GeneratingBox)
            && (!inlineBox || IsInInlineBox(*item.GeneratingBox, *inlineBox)))
        {
          PaintDecoratedFragmentText(context, fragment, line, item,
                                     RectF(offset.X().ToFloat() + item.TextLeft,
                                           offset.Y().ToFloat() + item.TextTop, item.Rect.Width().ToFloat(),
                                           item.Rect.Height().ToFloat()),
                                     maskScope, deviceScaleFactor);
        }
      }
    }
    for (const auto &child : fragment.Children)
    {
      if (!inlineBox || IsInInlineBox(*child.GeneratingBox, *inlineBox))
      {
        auto childOffset = offset;
        childOffset.MoveBy(child.BorderBoxRect.Location());
        PaintFragmentTextMask(context, child, childOffset, nullptr, scope, deviceScaleFactor);
      }
    }
  }

  namespace
  {
    /// @brief The operator a mask layer is drawn onto the layers below it with: none for the bottom one.
    /// @see https://drafts.csswg.org/css-masking-1/#the-mask-composite
    KRYS_NODISCARD CompositeOperator FragmentMaskCompositeOperator(css::computed::MaskComposite composite,
                                                                   bool isBottomLayer) noexcept
    {
      if (isBottomLayer)
      {
        return CompositeOperator::SourceOver;
      }
      switch (composite)
      {
        case css::computed::MaskComposite::Add:       return CompositeOperator::SourceOver;
        case css::computed::MaskComposite::Subtract:  return CompositeOperator::SourceOut;
        case css::computed::MaskComposite::Intersect: return CompositeOperator::SourceIn;
        case css::computed::MaskComposite::Exclude:   return CompositeOperator::Xor;
      }
      krys_unreachable();
    }
  }

  void PaintMaskLayers(GraphicsContext &context, const css::computed::MaskLayers &layers,
                       const layout::SVGEffects *effects,
                       const Func<void(const css::computed::MaskLayer &, const layout::SVGFragment *,
                                       CompositeOperator)> &paintLayer) noexcept
  {
    auto index = layers.UsedValues().size();
    for (const auto &layer : layers.UsedValues() | std::views::reverse)
    {
      --index;
      const auto *mask = effects && !effects->Masks.empty() ? effects->Masks[index] : nullptr;
      auto compositeOperator =
        FragmentMaskCompositeOperator(layer.GetComposite(), &layer == &layers.UsedLast());
      if (compositeOperator != CompositeOperator::SourceIn
          && compositeOperator != CompositeOperator::SourceOut)
      {
        paintLayer(layer, mask, compositeOperator);
        continue;
      }
      GraphicsContextStateSaver stateSaver(context);
      context.SetCompositeOperation(compositeOperator);
      context.BeginTransparencyLayer(1);
      context.SetCompositeOperation(CompositeOperator::SourceOver);
      paintLayer(layer, mask, CompositeOperator::SourceOver);
      context.EndTransparencyLayer();
    }
  }

  namespace
  {
    /// @brief Paints @p area's mask layers.
    void PaintFragmentMaskLayers(GraphicsContext &context, const FragmentBackgroundArea &area,
                                 const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      PaintMaskLayers(context, area.LayersStyle->MaskLayers(), area.Effects,
                      [&](const css::computed::MaskLayer &layer, const layout::SVGFragment *mask,
                          CompositeOperator compositeOperator)
                      {
                        if (mask)
                        {
                          auto [transform, box] =
                            UserSpaceOf(*area.BoxStyle, area.ImageRect, deviceScaleFactor);
                          if (HasSVGEffectIn(*mask, box))
                          {
                            GraphicsContextStateSaver stateSaver(context);
                            context.ConcatTransform(transform);
                            PaintSVGMask(context, *mask, box, layer.GetMaskMode(), compositeOperator, scope,
                                         deviceScaleFactor);
                          }
                          return;
                        }
                        auto layerArea = area;
                        if (layer.GetClip() == css::computed::FillBox::NoClip)
                        {
                          layerArea.PositioningBox = area.ImageRect;
                          layerArea.Rect = LayoutRect(context.ClipBounds());
                          layerArea.ImageRect.Unite(layerArea.Rect);
                        }
                        PaintFragmentBackgroundLayer(context, layerArea, layer, false, Colour(), scope,
                                                     deviceScaleFactor, compositeOperator);
                      });
    }
  }

  void PaintFragmentBackground(GraphicsContext &context, const FragmentBackgroundArea &area,
                               const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
  {
    if (area.IsMask)
    {
      PaintFragmentMaskLayers(context, area, scope, deviceScaleFactor);
      return;
    }
    if (area.Rect.IsEmpty())
    {
      return;
    }
    const auto &layers = area.LayersStyle->BackgroundLayers();
    if (scope.PiecesAround && scope.LayerScroll && !scope.IsTransformed && !scope.BackdropStop
        && css::HasImageWithAttachment(layers, css::computed::FillAttachment::FixedBackground))
    {
      // The layer that it's in scrolls, but this stays.
      const auto isInPiece = scope.Pieces && scope.Pieces->Records(context);
      scope.PiecesAround->AddStaying(nullptr, isInPiece ? Maybe<LayoutRect>(area.Rect) : null);
    }
    auto colour = FragmentBackgroundColour(*area.LayersStyle);
    auto blends =
      std::ranges::any_of(layers.UsedValues(), [](const css::computed::BackgroundLayer &layer)
                          { return layer.GetBlendMode() != css::computed::MixBlendMode::Normal; });
    if (blends)
    {
      context.BeginTransparencyLayer(1);
    }
    for (const auto &layer : layers.UsedValues() | std::views::reverse)
    {
      auto isBottom = &layer == &layers.UsedLast();
      if (area.ScrolledRect && layer.GetAttachment() == css::computed::FillAttachment::LocalBackground)
      {
        GraphicsContextStateSaver stateSaver(context);
        context.Clip(SnapRectToDevicePixels(area.ScrollClip, deviceScaleFactor));
        auto scrolled = area;
        scrolled.Rect = scrolled.ImageRect = *area.ScrolledRect;
        scrolled.CarriesShadow = false;
        PaintFragmentBackgroundLayer(context, scrolled, layer, isBottom, colour, scope, deviceScaleFactor);
        continue;
      }
      PaintFragmentBackgroundLayer(context, area, layer, isBottom, colour, scope, deviceScaleFactor);
    }
    if (blends)
    {
      context.EndTransparencyLayer();
    }
  }

  void PaintCanvasBackground(GraphicsContext &context, const layout::BoxFragment &fragment,
                             const LayoutRect &borderBox, const LayoutRect &canvas,
                             const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
  {
    if (!scope.Paints(*scope.CanvasBackgroundBox))
    {
      return;
    }
    auto area = FragmentBackgroundArea {};
    area.LayersStyle = &scope.CanvasBackgroundBox->Style();
    area.BoxStyle = &fragment.GeneratingBox->Style();
    area.Rect = canvas;
    area.ImageRect = canvas;
    area.Border = FragmentBorderWidths(*area.BoxStyle);
    area.Padding = FragmentPadding(fragment, area.Border);
    area.PositioningBox = borderBox;
    PaintFragmentBackground(context, area, scope, deviceScaleFactor);
  }
}
