#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskLayer.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Rendering/Painting/BackgroundPainter.hpp"
#include "Krystal.Web/Rendering/Painting/BorderEdge.hpp"
#include "Krystal.Web/Rendering/Painting/BorderPainter.hpp"
#include "Krystal.Web/Rendering/Painting/BorderShape.hpp"
#include "Krystal.Web/Rendering/Painting/ImageQualityController.hpp"
#include "Krystal.Web/Rendering/Shapes/BoxLayoutShape.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"
#include "Krystal.Web/Rendering/Tables/CollapsedBorder.hpp"

#include <algorithm>
#include <cmath>

namespace krys::web::painting
{
  /// @brief Whether a box with @p style has a background to paint: a visible colour or an image.
  KRYS_NODISCARD bool HasFragmentBackground(const css::ComputedStyle &style) noexcept;

  /// @brief The box whose background paints the canvas: the root element's, or the body's if the root's is
  /// transparent and has no image, unless containment keeps it from being propagated.
  /// @see https://drafts.csswg.org/css-backgrounds-3/#root-background
  /// @see https://drafts.csswg.org/css-backgrounds-3/#body-background
  KRYS_NODISCARD const layout::Box *CanvasBackgroundBox(const layout::BoxFragment &root) noexcept;

  /// @brief How a box's background keeps from showing past its rounded borders' outer edges, as the render
  /// tree decides: by shrinking it a device pixel when its borders cover its edge, by painting its padding
  /// box over the borders when they hide it and it's opaque, or else by painting both into a layer clipped
  /// to the border box.
  KRYS_NODISCARD BleedAvoidance FragmentBleedAvoidance(const css::ComputedStyle &style,
                                                       float deviceScaleFactor) noexcept;

  /// @brief Where a box's background is painted, and what places its layers.
  struct FragmentBackgroundArea
  {
    /// @brief The style its colour and layers come from.
    const css::ComputedStyle *LayersStyle {nullptr};

    /// @brief The style of the box painting it, whose border radii clip it.
    const css::ComputedStyle *BoxStyle {nullptr};

    /// @brief The border box it's painted in.
    LayoutRect Rect;

    /// @brief Where its images are positioned from: the border box, or for an inline box broken across
    /// lines, the strip its fragments make end to end.
    LayoutRect ImageRect;

    /// @brief The box's borders and padding, which place its padding and content boxes in @p ImageRect.
    RectEdges<LayoutUnit> Border;
    RectEdges<LayoutUnit> Padding;

    /// @brief The sides of the box this fragment has, which an inline box's continued fragments don't.
    RectEdges<bool> ClosedEdges {true};

    /// @brief Whether its layers are clipped to and positioned from the border box whatever their clip and
    /// origin, as a table cell paints its row's, row group's, column's and column group's.
    bool AtBorderBox {false};

    BleedAvoidance Bleed {BleedAvoidance::None};

    /// @brief The border box its images are positioned in, if they tile past it, over all of @p ImageRect:
    /// the root element's for the canvas, that of a box whose mask isn't clipped, or that of a table's part
    /// whose background's painted in a cell. Its layers are only clipped to @p Rect then.
    Maybe<LayoutRect> PositioningBox;

    /// @brief For a scroll container, its border box if that were as large as what it scrolls and moved
    /// with it, which its layers with `background-attachment: local` are painted in, and what clips them.
    Maybe<LayoutRect> ScrolledRect;
    LayoutRect ScrollClip;

    /// @brief Whether its colour carries its box shadow as a drop shadow.
    bool CarriesShadow {false};

    /// @brief Whether it's painted with its box's mask layers rather than its background.
    bool IsMask {false};

    /// @brief For mask layers, what they refer to in SVG, if anything.
    const layout::SVGEffects *Effects {nullptr};

    /// @brief For a layer clipped to text: the fragment whose text it is, at @p TextOffset, and the inline
    /// box the text must be in, if it's an inline box's background.
    const layout::BoxFragment *TextFragment {nullptr};
    LayoutPoint TextOffset;
    const layout::Box *TextInlineBox {nullptr};
  };

  /// @brief Whether a box with @p style, whose background keeps from bleeding by @p bleed, paints its one
  /// outer box shadow as a drop shadow of its opaque background colour, as the render tree does, rather
  /// than on its own: not if it has an inset or spread one, a background clipped inside its border box, an
  /// image with rounded corners, or for an inline box's piece, an image or rounded corners; nor for a cell.
  KRYS_NODISCARD bool FragmentShadowGoesWithBackground(const css::ComputedStyle &style, BleedAvoidance bleed,
                                                       bool isTableCell, bool isInlinePiece) noexcept;

  /// @brief Gives @p context the drop shadow of @p style's one outer box shadow.
  void ApplyFragmentBackgroundShadow(GraphicsContext &context, const css::ComputedStyle &style) noexcept;

  /// @brief How a background layer's image tiles: where tiles are drawn, how large each is (and before
  /// snapping to device pixels), where in a tile the drawing starts, and the space between tiles.
  struct BackgroundTiling
  {
    LayoutRect Destination;
    LayoutSize Tile;
    LayoutSize UnsnappedTile;
    LayoutSize Phase;
    LayoutSize Space;
  };

  KRYS_NODISCARD img::ImageOrientation FragmentImageOrientation(const css::ComputedStyle &style) noexcept;

  /// @brief The natural dimensions of a background layer's image at the zoom, which doesn't take what's a
  /// pixel or more below one.
  KRYS_NODISCARD ImageNaturalDimensions BackgroundImageNaturalDimensions(
    const StyleImage &image, const css::ComputedStyle &style, img::ImageOrientation orientation) noexcept;

  /// @brief A background layer's tile size in a positioning area @p areaSize, by its `background-size`.
  /// @see https://drafts.csswg.org/css-backgrounds-3/#background-size
  template <typename TLayer>
  KRYS_NODISCARD LayoutSize BackgroundTileSize(const TLayer &layer, const StyleImage *image,
                                               const css::ComputedStyle &style, LayoutSize areaSize,
                                               img::ImageOrientation orientation,
                                               float deviceScaleFactor) noexcept
  {
    auto natural =
      image ? BackgroundImageNaturalDimensions(*image, style, orientation) : ImageNaturalDimensions {};
    auto area = SizeF(areaSize);
    // One that isn't 0 is a device pixel at least.
    auto atLeastPixel = [&](LayoutUnit size)
    {
      return size > 0 ? std::max(size, LayoutUnit(1.f / deviceScaleFactor)) : 0_lu;
    };
    auto fitted = [&](SizeF size)
    {
      return LayoutSize(atLeastPixel(LayoutUnit(size.Width())), atLeastPixel(LayoutUnit(size.Height())));
    };
    return layer.GetSize().SwitchOn(
      [&](const css::keywords::Cover &) { return fitted(natural.Covering(area)); },
      [&](const css::keywords::Contain &) { return fitted(natural.ContainedIn(area)); },
      [&](const css::computed::BackgroundSize::LengthSize &size)
      {
        auto resolved = [&](const auto &length, LayoutUnit basis) -> Maybe<float>
        {
          return length.IsAuto()
                   ? Maybe<float> {}
                   : atLeastPixel(css::ToUsed<LayoutUnit>(length, basis, style.UsedZoomForLength()))
                       .ToFloat();
        };
        return LayoutSize(natural.SizeFor(resolved(size->Width(), areaSize.Width()),
                                          resolved(size->Height(), areaSize.Height()), area));
      });
  }

  /// @brief How a background layer's image tiles over @p area, in device pixels, by its origin, size,
  /// position, repeat and attachment: fixed, it tiles over the viewport, unless it's in a transformed box.
  /// @see https://drafts.csswg.org/css-backgrounds-3/#background-repeat
  /// @see https://drafts.csswg.org/css-transforms-1/#transform-rendering
  template <typename TLayer>
  KRYS_NODISCARD BackgroundTiling ComputeBackgroundTiling(const TLayer &layer, const StyleImage &image,
                                                          const FragmentBackgroundArea &area,
                                                          const FragmentPaintScope &scope,
                                                          float deviceScaleFactor) noexcept
  {
    const auto &style = *area.BoxStyle;
    const auto &viewport = scope.Viewport;
    auto fixed =
      layer.GetAttachment() == css::computed::FillAttachment::FixedBackground && !scope.IsTransformed;
    auto destination = area.ImageRect;
    auto left = 0_lu;
    auto top = 0_lu;
    auto areaSize = LayoutSize {};
    if (fixed)
    {
      destination = viewport;
      areaSize = LayoutSize(SnapRectToDevicePixels(viewport, deviceScaleFactor).Size());
    }
    else
    {
      // The positioning area is the border, padding or content box.
      auto origin =
        area.AtBorderBox ? css::computed::FillBox::BorderBox : css::computed::ToVisualBox(layer.GetOrigin());
      auto insets = RectEdges<LayoutUnit> {0_lu};
      if (origin != css::computed::FillBox::BorderBox)
      {
        insets = area.Border;
        if (origin == css::computed::FillBox::ContentBox)
        {
          insets = {insets.Top() + area.Padding.Top(), insets.Right() + area.Padding.Right(),
                    insets.Bottom() + area.Padding.Bottom(), insets.Left() + area.Padding.Left()};
        }
      }
      auto box = area.PositioningBox.value_or(area.ImageRect);
      areaSize = box.Size() - LayoutSize(insets.Left() + insets.Right(), insets.Top() + insets.Bottom());
      areaSize =
        LayoutSize(SnapRectToDevicePixels(LayoutRect(box.Location(), areaSize), deviceScaleFactor).Size());
      // Between where they're snapped to, so that a tile as large as the area doesn't start over in it.
      auto offset = SnapRectToDevicePixels(box, deviceScaleFactor).Location()
                    - SnapRectToDevicePixels(area.ImageRect, deviceScaleFactor).Location();
      left = LayoutUnit(offset.Width()) + insets.Left();
      top = LayoutUnit(offset.Height()) + insets.Top();
    }

    auto tile = BackgroundTileSize(layer, &image, style, areaSize,
                                   FragmentImageOrientation(*area.LayersStyle), deviceScaleFactor);
    auto repeatX = layer.GetRepeat().X();
    auto repeatY = layer.GetRepeat().Y();
    auto zoom = style.UsedZoomForLength();
    auto positionX = css::ToUsed<LayoutUnit>(layer.GetPositionX(), areaSize.Width() - tile.Width(), zoom);
    auto positionY = css::ToUsed<LayoutUnit>(layer.GetPositionY(), areaSize.Height() - tile.Height(), zoom);
    auto phase = LayoutSize {};
    auto space = LayoutSize {};
    // Where in its tile the image starts, for tiles that line up with one at @p position.
    auto phaseFor = [](LayoutUnit tileLength, LayoutUnit position)
    {
      return LayoutUnit(
        tileLength ? tileLength.ToFloat() - std::fmod(position.ToFloat(), tileLength.ToFloat()) : 0.f);
    };
    // Rounded, a whole number of tiles fills the area, and an auto other side keeps the ratio.
    if (repeatX == css::computed::FillRepeat::Round && areaSize.Width() > 0 && tile.Width() > 0)
    {
      auto tiles = std::max(1, RoundToInt(areaSize.Width() / tile.Width()));
      if (!layer.GetSize().SpecifiedHeight() && repeatY != css::computed::FillRepeat::Round)
      {
        tile.SetHeight(tile.Height() * areaSize.Width() / (tiles * tile.Width()));
      }
      tile.SetWidth(areaSize.Width() / tiles);
      phase.SetWidth(phaseFor(tile.Width(), positionX + left));
    }
    if (repeatY == css::computed::FillRepeat::Round && areaSize.Height() > 0 && tile.Height() > 0)
    {
      auto tiles = std::max(1, RoundToInt(areaSize.Height() / tile.Height()));
      if (!layer.GetSize().SpecifiedWidth() && repeatX != css::computed::FillRepeat::Round)
      {
        tile.SetWidth(tile.Width() * areaSize.Height() / (tiles * tile.Height()));
      }
      tile.SetHeight(areaSize.Height() / tiles);
      phase.SetHeight(phaseFor(tile.Height(), positionY + top));
    }
    // Spaced, as many whole tiles as fit spread over the area, with the first at its start.
    auto spaceFor = [](LayoutUnit areaLength, LayoutUnit tileLength) -> Maybe<LayoutUnit>
    {
      if (auto tiles = (areaLength / tileLength).ToInt(); tiles > 1)
      {
        return (areaLength - tiles * tileLength) / (tiles - 1);
      }
      return {};
    };
    auto axis = [&](css::computed::FillRepeat repeat, LayoutUnit areaLength, LayoutUnit tileLength,
                    LayoutUnit position, LayoutUnit offset, auto setPhase, auto setSpace, auto place)
    {
      if (repeat == css::computed::FillRepeat::Repeat)
      {
        setPhase(phaseFor(tileLength, position + offset));
        setSpace(0_lu);
        return;
      }
      if (repeat == css::computed::FillRepeat::Space && tileLength > 0)
      {
        if (auto gap = spaceFor(areaLength, tileLength))
        {
          setSpace(*gap);
          setPhase(phaseFor(tileLength + *gap, offset));
          return;
        }
        repeat = css::computed::FillRepeat::NoRepeat;
      }
      // Once, at its position.
      if (repeat == css::computed::FillRepeat::NoRepeat)
      {
        auto start = offset + position;
        place(std::max(start, 0_lu), tileLength + std::min(start, 0_lu));
        setPhase(-std::min(start, 0_lu));
        setSpace(0_lu);
      }
    };
    axis(
      repeatX, areaSize.Width(), tile.Width(), positionX, left,
      [&](LayoutUnit value) { phase.SetWidth(value); }, [&](LayoutUnit value) { space.SetWidth(value); },
      [&](LayoutUnit move, LayoutUnit length)
      {
        destination.Move(move, 0_lu);
        destination.SetWidth(length);
      });
    axis(
      repeatY, areaSize.Height(), tile.Height(), positionY, top,
      [&](LayoutUnit value) { phase.SetHeight(value); }, [&](LayoutUnit value) { space.SetHeight(value); },
      [&](LayoutUnit move, LayoutUnit length)
      {
        destination.Move(0_lu, move);
        destination.SetHeight(length);
      });
    if (fixed)
    {
      phase.Expand(std::max(area.ImageRect.X() - destination.X(), 0_lu),
                   std::max(area.ImageRect.Y() - destination.Y(), 0_lu));
    }
    destination.Intersect(area.ImageRect);

    auto tiling = BackgroundTiling {};
    tiling.UnsnappedTile = tile;
    tiling.Tile =
      LayoutSize(SnapRectToDevicePixels(LayoutRect(destination.Location(), tile), deviceScaleFactor).Size());
    tiling.Phase =
      LayoutSize(SnapRectToDevicePixels(LayoutRect(destination.Location(), phase), deviceScaleFactor).Size());
    tiling.Space =
      LayoutSize(SnapRectToDevicePixels(LayoutRect(LayoutPoint {}, space), deviceScaleFactor).Size());
    tiling.Destination = LayoutRect(SnapRectToDevicePixels(destination, deviceScaleFactor));
    return tiling;
  }

  /// @brief Paints the text under @p fragment, at @p offset, and its decorations, in black, as a mask for a
  /// background clipped to it, as the render tree's text clip phase does: only what's in @p inlineBox, if
  /// there is one.
  void PaintFragmentTextMask(GraphicsContext &context, const layout::BoxFragment &fragment,
                             LayoutPoint offset, const layout::Box *inlineBox,
                             const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

  /// @brief Paints one of @p area's background or mask layers, @p layer, with the operator @p
  /// compositeOperator, and the background colour @p colour under it if it's the bottom one.
  template <typename TLayer>
  void
    PaintFragmentBackgroundLayer(GraphicsContext &context, const FragmentBackgroundArea &area,
                                 const TLayer &layer, bool isBottom, Colour colour,
                                 const FragmentPaintScope &scope, float deviceScaleFactor,
                                 CompositeOperator compositeOperator = CompositeOperator::SourceOver) noexcept
  {
    const auto &boxStyle = *area.BoxStyle;
    auto clip = area.AtBorderBox || area.PositioningBox ? css::computed::FillBox::BorderBox
                                                        : css::computed::ToVisualBox(layer.GetClip());
    auto hasRoundedBorder = (area.AtBorderBox || !area.PositioningBox)
                            && css::computed::HasBorderRadius(boxStyle)
                            && (area.ClosedEdges.Left() || area.ClosedEdges.Right());
    auto image = layer.GetImage().TryStyleImage();
    auto paintsImage = image && image->CanRender(nullptr, boxStyle.UsedZoom());
    auto snapped = SnapRectToDevicePixels(area.Rect, deviceScaleFactor);
    auto shape = [&](bool shrink)
    {
      auto rect = area.Rect;
      if (shrink && area.Bleed == BleedAvoidance::ShrinkBackground)
      {
        rect = ShrinkRectByOneDevicePixel(context, rect, deviceScaleFactor);
      }
      return BorderShape::ShapeForBorderRect(boxStyle, rect, area.ClosedEdges);
    };

    // A colour alone fills the border box.
    if (!paintsImage && clip == css::computed::FillBox::BorderBox && isBottom)
    {
      if (!colour.IsVisible())
      {
        return;
      }
      GraphicsContextStateSaver shadowStateSaver(context, area.CarriesShadow);
      if (area.CarriesShadow)
      {
        ApplyFragmentBackgroundShadow(context, boxStyle);
      }
      if (hasRoundedBorder && area.Bleed != BleedAvoidance::UseTransparencyLayer)
      {
        if (area.Bleed == BleedAvoidance::BackgroundOverBorder)
        {
          shape(true).FillInnerShape(context, colour, deviceScaleFactor);
        }
        else
        {
          shape(true).FillOuterShape(context, colour, deviceScaleFactor);
        }
        return;
      }
      context.FillRect(snapped, colour);
      return;
    }

    GraphicsContextStateSaver stateSaver(context);
    // Rounded borders clip it to the box's rounded border, padding or content box.
    auto roundedClip = Maybe<css::computed::FillBox> {};
    if (hasRoundedBorder
        && !(clip == css::computed::FillBox::BorderBox && area.Bleed == BleedAvoidance::UseTransparencyLayer))
    {
      roundedClip =
        area.Bleed == BleedAvoidance::BackgroundOverBorder ? css::computed::FillBox::PaddingBox : clip;
    }
    auto atBorderBox = clip == css::computed::FillBox::BorderBox;
    if (roundedClip)
    {
      switch (*roundedClip)
      {
        case css::computed::FillBox::PaddingBox:
          shape(atBorderBox).ClipToInnerShape(context, deviceScaleFactor);
          break;
        case css::computed::FillBox::ContentBox:
        {
          auto insets = RectEdges<LayoutUnit> {
            area.Border.Top() + area.Padding.Top(), area.Border.Right() + area.Padding.Right(),
            area.Border.Bottom() + area.Padding.Bottom(), area.Border.Left() + area.Padding.Left()};
          BorderShape::ShapeForBorderRect(boxStyle, area.Rect, insets, area.ClosedEdges)
            .ClipToInnerShape(context, deviceScaleFactor);
          break;
        }
        default: shape(atBorderBox).ClipToOuterShape(context, deviceScaleFactor); break;
      }
    }

    // Text and border-area clips draw what clips the layer into a layer of its own first, which the
    // background is then drawn into a second layer over, composited onto it with source-in.
    auto maskLayers = false;
    auto drawMask = [&](const Func<void(GraphicsContext &)> &paintMask)
    {
      auto bounds = snapped;
      bounds.Inflate(1);
      context.Clip(bounds);
      context.BeginTransparencyLayer(1);
      paintMask(context);
      context.SetCompositeOperation(CompositeOperator::SourceIn);
      context.BeginTransparencyLayer(1);
      context.SetCompositeOperation(CompositeOperator::SourceOver);
      maskLayers = true;
    };
    switch (clip)
    {
      case css::computed::FillBox::PaddingBox:
      case css::computed::FillBox::ContentBox:
      {
        if (!roundedClip)
        {
          auto insets = area.Border;
          if (clip == css::computed::FillBox::ContentBox)
          {
            insets += area.Padding;
          }
          for (auto side : AllBoxSides)
          {
            if (!area.ClosedEdges.At(side))
            {
              insets.SetAt(side, 0_lu);
            }
          }
          auto rect = area.Rect;
          Contract(rect, insets);
          context.Clip(RectF(rect));
        }
        break;
      }
      case css::computed::FillBox::Text:
      case css::computed::FillBox::BorderAreaText:
      {
        drawMask(
          [&](GraphicsContext &maskContext)
          {
            if (clip == css::computed::FillBox::BorderAreaText)
            {
              BorderPainter(maskContext, deviceScaleFactor, true).PaintBorder(area.Rect, boxStyle);
            }
            if (area.TextFragment)
            {
              PaintFragmentTextMask(maskContext, *area.TextFragment, area.TextOffset, area.TextInlineBox,
                                    scope, deviceScaleFactor);
            }
          });
        break;
      }
      case css::computed::FillBox::BorderArea:
      {
        if (auto path =
              BorderPainter::PathForBorderArea(area.Rect, boxStyle, deviceScaleFactor, area.ClosedEdges))
        {
          context.ClipPath(*path);
          break;
        }
        // Borders that make no path, such as dotted ones, are drawn as the mask.
        drawMask([&](GraphicsContext &maskContext)
                 { BorderPainter(maskContext, deviceScaleFactor, true).PaintBorder(area.Rect, boxStyle); });
        break;
      }
      case css::computed::FillBox::BorderBox:
      case css::computed::FillBox::NoClip:    break;
    }

    if (isBottom && colour.IsVisible())
    {
      GraphicsContextStateSaver shadowStateSaver(context, area.CarriesShadow);
      if (area.CarriesShadow)
      {
        ApplyFragmentBackgroundShadow(context, boxStyle);
      }
      context.FillRect(snapped, colour);
    }
    if (paintsImage)
    {
      auto tiling = ComputeBackgroundTiling(layer, *image, area, scope, deviceScaleFactor);
      auto destination = tiling.Destination;
      destination.Intersect(LayoutRect(snapped));
      if (!destination.IsEmpty())
      {
        auto tileSize = SizeF(tiling.Tile);
        auto drawn = image->ImageForStyle(*area.LayersStyle, tileSize, context);
        if (drawn && !drawn->IsNull())
        {
          auto phase = tiling.Phase + (destination.Location() - tiling.Destination.Location());
          // A mask layer masks by its image's alpha or luminance.
          GraphicsContextStateSaver maskStateSaver(context, SameType<TLayer, css::computed::MaskLayer>);
          if constexpr (SameType<TLayer, css::computed::MaskLayer>)
          {
            context.SetDrawLuminanceMask(layer.GetMaskMode() == css::computed::MaskMode::Luminance);
          }
          (void)context.DrawTiledImage(*drawn, RectF(destination),
                                       PointF(phase.Width().ToFloat(), phase.Height().ToFloat()), tileSize,
                                       SizeF(tiling.Space),
                                       {compositeOperator, css::ConvertToPlatform(layer.GetBlendMode()),
                                        FragmentImageOrientation(*area.LayersStyle),
                                        ImageQualityController::InterpolationQualityFor(*drawn, boxStyle)});
        }
      }
    }
    if (maskLayers)
    {
      context.EndTransparencyLayer();
      context.EndTransparencyLayer();
    }
  }

  /// @brief Paints @p layers, from the bottom up, each with @p paintLayer, called with the operator to draw
  /// it with, and the `<mask>` it refers to, if any, in @p effects. A layer that takes away what it isn't
  /// over from those below it is drawn in a transparency layer, which is over all of them.
  /// @see https://drafts.csswg.org/css-masking-1/#layering
  /// @see https://drafts.csswg.org/css-masking-1/#the-mask-composite
  void PaintMaskLayers(GraphicsContext &context, const css::computed::MaskLayers &layers,
                       const layout::SVGEffects *effects,
                       const Func<void(const css::computed::MaskLayer &, const layout::SVGFragment *,
                                       CompositeOperator)> &paintLayer) noexcept;

  /// @brief Paints @p area's background: its colour, then its layers from the bottom up, blended together
  /// in a layer of their own if any blends.
  /// @see https://drafts.csswg.org/css-backgrounds-3/#backgrounds
  void PaintFragmentBackground(GraphicsContext &context, const FragmentBackgroundArea &area,
                               const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

  /// @brief Paints the canvas, over all of @p canvas: with the background of the root element, or of the
  /// body, its images positioned in the root element, whose fragment is @p fragment and border box @p
  /// borderBox.
  /// @see https://drafts.csswg.org/css-backgrounds-3/#root-background
  void PaintCanvasBackground(GraphicsContext &context, const layout::BoxFragment &fragment,
                             const LayoutRect &borderBox, const LayoutRect &canvas,
                             const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;
}
