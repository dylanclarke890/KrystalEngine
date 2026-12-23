#include "Krystal.Web/Painting/FragmentPainter.hpp"

#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundLayers.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Borders/Used/BorderImageOutset.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/MixBlendMode.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/FillStroke/Used/Stroke.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/HighlightApi/Highlight.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskLayer.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementRequest.hpp"
#include "Krystal.Web/CSS/Resolution/PendingResources.hpp"
#include "Krystal.Web/CSS/Resolution/ResolvedStyle.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/CSS/Scrollbars/Used/ScrollbarColor.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/BasicShape.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/Transforms/TransformResolver.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/CSS/UI/Used/Outline.hpp"
#include "Krystal.Web/CSS/UI/Used/UserSelect.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Ranges/BoundaryPoint.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/FileInputLayout.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/ListBoxLayout.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/MenuListLayout.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/SliderLayout.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/TextControlLayout.hpp"
#include "Krystal.Web/Layout/FormattingContexts/FormattingContext.hpp"
#include "Krystal.Web/Layout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/MathML/Elements/MathMLMencloseElement.hpp"
#include "Krystal.Web/Painting/FilterPainter.hpp"
#include "Krystal.Web/Painting/ListBoxPainter.hpp"
#include "Krystal.Web/Painting/MathPainter.hpp"
#include "Krystal.Web/Painting/SVGPainter.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include "Krystal.Web/Rendering/Painting/BackgroundPainter.hpp"
#include "Krystal.Web/Rendering/Painting/BorderEdge.hpp"
#include "Krystal.Web/Rendering/Painting/BorderPainter.hpp"
#include "Krystal.Web/Rendering/Painting/BorderShape.hpp"
#include "Krystal.Web/Rendering/Painting/ImageQualityController.hpp"
#include "Krystal.Web/Rendering/Painting/InlineTextBoxStyle.hpp"
#include "Krystal.Web/Rendering/Painting/OutlinePainter.hpp"
#include "Krystal.Web/Rendering/Painting/StyledMarkedText.hpp"
#include "Krystal.Web/Rendering/Painting/TextDecorationPainter.hpp"
#include "Krystal.Web/Rendering/Painting/TextPainter.hpp"
#include "Krystal.Web/Rendering/Painting/TextPaintStyle.hpp"
#include "Krystal.Web/Rendering/RenderCombineText.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include "Krystal.Web/Rendering/Shapes/BoxLayoutShape.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"
#include "Krystal.Web/Rendering/Tables/CollapsedBorder.hpp"
#include "Krystal.Web/Rendering/TransformOperationData.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImageForContainer.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::painting
{
  namespace
  {
    using layout::BoxFragment;

    /// @brief Whether a box with @p style paints itself: its descendants may still, if they're visible.
    KRYS_NODISCARD bool IsFragmentVisible(const css::ComputedStyle &style) noexcept
    {
      return css::used::Visibility(style) == css::computed::Visibility::Visible;
    }

    KRYS_NODISCARD Colour FragmentBackgroundColour(const css::ComputedStyle &style) noexcept
    {
      return style.ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
    }

    /// @brief Whether a box with @p style has a background to paint: a visible colour or an image.
    KRYS_NODISCARD bool HasFragmentBackground(const css::ComputedStyle &style) noexcept
    {
      return FragmentBackgroundColour(style).IsVisible() || css::HasImageInAnyLayer(style.BackgroundLayers());
    }

    /// @brief The box whose background paints the canvas: the root element's, or the body's if the root's is
    /// transparent and has no image, unless containment keeps it from being propagated.
    /// @see https://drafts.csswg.org/css-backgrounds-3/#root-background
    /// @see https://drafts.csswg.org/css-backgrounds-3/#body-background
    KRYS_NODISCARD const layout::Box *CanvasBackgroundBox(const BoxFragment &root) noexcept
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
      for (const auto &child : rootElement.Children)
      {
        if (child.GeneratingBox->IsPropagatingBodyBox())
        {
          return child.GeneratingBox.get();
        }
      }
      return rootElement.GeneratingBox.get();
    }

    /// @brief How far the selection covers a box, as the render tree's renderers keep it.
    enum class FragmentSelectionState : uint8
    {
      None,
      Start,
      Inside,
      End,
      Both,
    };

    /// @brief The selection's state for each box it covers, as the render tree's selection sets them: its
    /// start and end boxes', the leaves between them inside it, and each block containing one taking on its
    /// state.
    struct FragmentSelectionStates
    {
      HashMap<const layout::Box *, FragmentSelectionState> States;
      /// @brief Where it starts and ends, as offsets into its start and end boxes' nodes.
      uint64 StartOffset {0};
      uint64 EndOffset {0};
      /// @brief The root editable element of the node it starts in, which is a selection root.
      const Element *StartEditableRoot {nullptr};

      /// @brief Where each box's fragment's border box is, from the initial containing block's, unscrolled.
      HashMap<const layout::Box *, LayoutPoint> Offsets;

      /// @brief The floats in each block formatting context, by the box establishing it: their margin boxes,
      /// from the initial containing block's border box, unscrolled, and whether they float left.
      HashMap<const layout::Box *, List<Pair<LayoutRect, bool>>> Floats;

      KRYS_NODISCARD FragmentSelectionState Of(const layout::Box &box) const noexcept
      {
        auto it = States.find(&box);
        return it != States.end() ? it->second : FragmentSelectionState::None;
      }
    };

    /// @brief What painting a fragment tree needs throughout.
    struct FragmentPaintScope
    {
      /// @brief The box whose background the canvas paints, which doesn't paint it itself.
      const layout::Box *CanvasBackgroundBox;

      /// @brief The viewport, which fixed backgrounds are attached to.
      LayoutRect Viewport;

      /// @brief The box tree laid out, which knows the boxes' elements.
      const layout::BoxTree *Tree;

      /// @brief How far the scroll containers that have moved are scrolled.
      const FragmentScrollStates *ScrollStates;

      /// @brief Where the selection's painted highlight starts and ends, if it's a range.
      const Maybe<Pair<dom::BoundaryPoint, dom::BoundaryPoint>> *Selection;

      /// @brief The boxes the selection covers, if it's a range.
      const FragmentSelectionStates *SelectionStates;

      /// @brief Whether text and its decorations are painted black, without shadows, as a mask for a
      /// background clipped to text.
      bool ForceBlackText {false};

      /// @brief The multi-column container whose flow is being painted in one of its columns.
      const BoxFragment *ColumnFlow {nullptr};

      /// @brief Where that column shows the flow, if its lines are painted whole in the column they start in.
      Maybe<LayoutRect> Column {};

      /// @brief What the boxes' effects refer to in SVG, if anything.
      const layout::SVGBoxEffects *Effects {nullptr};

      /// @brief The view, which the canvas covers: the viewport and the scrollbars beside it.
      LayoutRect View;

      /// @brief Whether what's painted is in a transformed box, where fixed backgrounds scroll.
      bool IsTransformed {false};

      /// @brief The boxes painted as groups to keep what blends in them from what's under them.
      const HashSet<const layout::Box *> *IsolatedBoxes {nullptr};
    };

    /// @brief What the effects of @p box refer to in SVG, or null if that's nothing.
    KRYS_NODISCARD const layout::SVGEffects *FragmentEffects(const layout::Box &box,
                                                             const FragmentPaintScope &scope) noexcept
    {
      if (!scope.Effects)
      {
        return nullptr;
      }
      auto it = scope.Effects->ByBox.find(&box);
      return it != scope.Effects->ByBox.end() ? &it->second : nullptr;
    }

    /// @brief Whether something in @p box blends with what's under it there, but not with what's under @p
    /// box, which is painted as a group for that.
    /// @see https://drafts.csswg.org/compositing-1/#isolatedgroups
    KRYS_NODISCARD bool IsolatesBlending(const layout::Box &box, const FragmentPaintScope &scope) noexcept
    {
      return scope.IsolatedBoxes && scope.IsolatedBoxes->contains(&box);
    }

    /// @brief The user space that the SVG clip paths and masks of a box that isn't an SVG element's are laid
    /// out in, and that box in it.
    struct FragmentUserSpace
    {
      /// @brief What takes it to the space the box is in: to its top left, scaled by its zoom.
      AffineTransform Transform;

      RectF Box;
    };

    /// @brief The user space of the effects of a box with @p style and the border box @p borderBox.
    KRYS_NODISCARD FragmentUserSpace UserSpaceOf(const css::ComputedStyle &style, const LayoutRect &borderBox,
                                                 float deviceScaleFactor) noexcept
    {
      auto zoom = style.UsedZoom();
      auto snapped = SnapRectToDevicePixels(borderBox, deviceScaleFactor);
      return {{zoom, 0, 0, zoom, snapped.X(), snapped.Y()}, {{}, snapped.Size() / zoom}};
    }

    /// @brief Whether @p fragment is a multi-column container whose flow isn't being painted in its columns
    /// now: it paints there, as the render tree's flow thread paints as a layer of its own.
    KRYS_NODISCARD bool IsColumnFlowElsewhere(const BoxFragment &fragment,
                                              const FragmentPaintScope &scope) noexcept
    {
      return !fragment.ColumnSets.empty() && scope.ColumnFlow != &fragment;
    }

    /// @brief Whether @p child, under @p fragment, isn't painted with it now: a multi-column container's flow
    /// paints in its columns, and its spanners outside them.
    KRYS_NODISCARD bool SkipsColumnChild(const BoxFragment &fragment, const BoxFragment &child,
                                         const FragmentPaintScope &scope) noexcept
    {
      return !fragment.ColumnSets.empty() && (scope.ColumnFlow == &fragment) == child.IsColumnSpanner;
    }

    /// @brief How far @p box, a scroll container, is scrolled: as a distance its content moves back by.
    KRYS_NODISCARD LayoutSize FragmentScrollOffset(const layout::Box &box,
                                                   const FragmentPaintScope &scope) noexcept
    {
      auto it = scope.ScrollStates->find(&box);
      if (it == scope.ScrollStates->end())
      {
        return {};
      }
      return LayoutSize(LayoutUnit(it->second.Position.X()), LayoutUnit(it->second.Position.Y()));
    }

    /// @brief The used widths of the borders of a box with @p style.
    KRYS_NODISCARD RectEdges<LayoutUnit> FragmentBorderWidths(const css::ComputedStyle &style) noexcept
    {
      auto zoom = style.UsedZoomForLength();
      return {css::ToUsed<LayoutUnit>(style.BorderTopWidth(), zoom),
              css::ToUsed<LayoutUnit>(style.BorderRightWidth(), zoom),
              css::ToUsed<LayoutUnit>(style.BorderBottomWidth(), zoom),
              css::ToUsed<LayoutUnit>(style.BorderLeftWidth(), zoom)};
    }

    /// @brief The same for @p fragment's box, with what a fieldset's rendered legend adds to them.
    KRYS_NODISCARD RectEdges<LayoutUnit> FragmentBorderWidths(const BoxFragment &fragment) noexcept
    {
      return FragmentBorderWidths(fragment.GeneratingBox->Style()) + fragment.LegendSpace;
    }

    /// @brief The room @p fragment's scrollbars, and past its borders, its rendered legend take from what it
    /// clips its content to.
    KRYS_NODISCARD RectEdges<LayoutUnit> FragmentSpaceInBorders(const BoxFragment &fragment) noexcept
    {
      return fragment.ScrollbarSpace + fragment.LegendSpace;
    }

    /// @brief A box fragment's padding: from its border box @p borderBox to its content box, less its
    /// borders.
    KRYS_NODISCARD RectEdges<LayoutUnit> FragmentPadding(const BoxFragment &fragment,
                                                         const LayoutSize &borderBox,
                                                         const RectEdges<LayoutUnit> &border) noexcept
    {
      const auto &content = fragment.ContentBoxRect;
      return {std::max(0_lu, content.Y() - border.Top()),
              std::max(0_lu, borderBox.Width() - content.MaxX() - border.Right()),
              std::max(0_lu, borderBox.Height() - content.MaxY() - border.Bottom()),
              std::max(0_lu, content.X() - border.Left())};
    }

    /// @brief How a box's background keeps from showing past its rounded borders' outer edges, as the render
    /// tree decides: by shrinking it a device pixel when its borders cover its edge, by painting its padding
    /// box over the borders when they hide it and it's opaque, or else by painting both into a layer clipped
    /// to the border box.
    KRYS_NODISCARD BleedAvoidance FragmentBleedAvoidance(const css::ComputedStyle &style,
                                                         float deviceScaleFactor) noexcept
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

      /// @brief Whether its colour carries its box shadow as a drop shadow.
      bool CarriesShadow {false};

      /// @brief Whether it's painted with its box's mask layers rather than its background.
      bool IsMask {false};

      /// @brief For mask layers, what they refer to in SVG, if anything.
      const layout::SVGEffects *Effects {nullptr};

      /// @brief For a layer clipped to text: the fragment whose text it is, at @p TextOffset, and the inline
      /// box the text must be in, if it's an inline box's background.
      const BoxFragment *TextFragment {nullptr};
      LayoutPoint TextOffset;
      const layout::Box *TextInlineBox {nullptr};
    };

    /// @brief Whether a box with @p style, whose background keeps from bleeding by @p bleed, paints its one
    /// outer box shadow as a drop shadow of its opaque background colour, as the render tree does, rather
    /// than on its own: not if it has an inset or spread one, a background clipped inside its border box, an
    /// image with rounded corners, or for an inline box's piece, an image or rounded corners; nor for a cell.
    KRYS_NODISCARD bool FragmentShadowGoesWithBackground(const css::ComputedStyle &style,
                                                         BleedAvoidance bleed, bool isTableCell,
                                                         bool isInlinePiece) noexcept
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

    /// @brief Gives @p context the drop shadow of @p style's one outer box shadow.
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

    KRYS_NODISCARD img::ImageOrientation FragmentImageOrientation(const css::ComputedStyle &style) noexcept
    {
      return css::ToPlatform<css::computed::ImageOrientation> {}(style.ImageOrientation());
    }

    /// @brief An image's size before `background-size` in a positioning area @p areaSize, by CSS's default
    /// sizing algorithm: its natural size at the zoom, with a missing dimension from the other by its ratio
    /// or else the area's, or with none, the largest size at its ratio in the area, or the area.
    /// @see https://drafts.csswg.org/css-images-3/#default-sizing
    KRYS_NODISCARD LayoutSize BackgroundImageDefaultSize(const StyleImage &image,
                                                         const css::ComputedStyle &style, LayoutSize areaSize,
                                                         img::ImageOrientation orientation) noexcept
    {
      if (!image.ImageHasNaturalDimensions())
      {
        return areaSize;
      }
      auto natural = image.NaturalDimensions(nullptr, orientation);
      auto size = LayoutSize(LayoutUnit(natural.Width), LayoutUnit(natural.Height));
      auto minimum = LayoutSize(size.Width() > 0 ? 1_lu : 0_lu, size.Height() > 0 ? 1_lu : 0_lu);
      // An SVG element's user space is scaled already.
      size.Scale(style.UseSVGZoomRulesForLength() ? 1.f : style.UsedZoom());
      size.ClampToMinimumSize(minimum);
      if (!size.IsEmpty())
      {
        return size;
      }
      auto ratio = LayoutSize(natural.Ratio);
      auto heightFor = [&](LayoutUnit width)
      {
        return LayoutUnit(width.ToFloat() * ratio.Height().ToFloat() / ratio.Width().ToFloat());
      };
      auto widthFor = [&](LayoutUnit height)
      {
        return LayoutUnit(height.ToFloat() * ratio.Width().ToFloat() / ratio.Height().ToFloat());
      };
      if (size.Width() > 0 || size.Height() > 0)
      {
        if (ratio.IsEmpty())
        {
          return size.Width() ? LayoutSize(size.Width(), areaSize.Height())
                              : LayoutSize(areaSize.Width(), size.Height());
        }
        return size.Width() ? LayoutSize(size.Width(), heightFor(size.Width()))
                            : LayoutSize(widthFor(size.Height()), size.Height());
      }
      if (ratio.IsEmpty())
      {
        return areaSize;
      }
      // The larger of the two sizes at the ratio that fit.
      auto width = widthFor(areaSize.Height());
      auto height = heightFor(areaSize.Width());
      if (width <= areaSize.Width()
          && (height > areaSize.Height() || width * areaSize.Height() >= areaSize.Width() * height))
      {
        return {width, areaSize.Height()};
      }
      return {areaSize.Width(), height};
    }

    /// @brief A background layer's tile size in a positioning area @p areaSize, by its `background-size`.
    /// @see https://drafts.csswg.org/css-backgrounds-3/#background-size
    template <typename TLayer>
    KRYS_NODISCARD LayoutSize BackgroundTileSize(const TLayer &layer, const StyleImage *image,
                                                 const css::ComputedStyle &style, LayoutSize areaSize,
                                                 img::ImageOrientation orientation,
                                                 float deviceScaleFactor) noexcept
    {
      auto devicePixel = LayoutUnit(1.f / deviceScaleFactor);
      auto natural = areaSize;
      if (image)
      {
        natural = BackgroundImageDefaultSize(*image, style, areaSize, orientation);
        natural.Scale(1.f / image->ImageScaleFactor(), 1.f / image->ImageScaleFactor());
      }
      auto zoom = style.UsedZoomForLength();
      auto scaled = [&](bool contain) -> LayoutSize
      {
        auto imageSize = SizeF(natural);
        if (imageSize.IsEmpty())
        {
          return {};
        }
        auto horizontal = imageSize.Width() ? areaSize.Width().ToFloat() / imageSize.Width() : 1.f;
        auto vertical = imageSize.Height() ? areaSize.Height().ToFloat() / imageSize.Height() : 1.f;
        auto scale = contain ? std::min(horizontal, vertical) : std::max(horizontal, vertical);
        return LayoutSize(
          imageSize.Scaled(scale).ExpandedTo(SizeF(devicePixel.ToFloat(), devicePixel.ToFloat())));
      };
      return layer.GetSize().SwitchOn([&](const css::keywords::Cover &) { return scaled(false); },
                                      [&](const css::keywords::Contain &) { return scaled(true); },
                                      [&](const css::computed::BackgroundSize::LengthSize &size)
                                      {
                                        auto tile = areaSize;
                                        const auto &width = size->Width();
                                        const auto &height = size->Height();
                                        // A percentage that isn't 0 covers a device pixel at least.
                                        auto resolve = [&](const auto &length,
                                                           LayoutUnit basis) -> Maybe<LayoutUnit>
                                        {
                                          if (auto fixed = length.TryFixed())
                                          {
                                            return css::ToUsed<LayoutUnit>(*fixed, zoom);
                                          }
                                          if (length.IsPercentOrCalculated())
                                          {
                                            auto resolved = css::ToUsed<LayoutUnit>(length, basis, zoom);
                                            return resolved ? std::max(devicePixel, resolved) : resolved;
                                          }
                                          return {};
                                        };
                                        if (auto used = resolve(width, areaSize.Width()))
                                        {
                                          tile.SetWidth(*used);
                                        }
                                        if (auto used = resolve(height, areaSize.Height()))
                                        {
                                          tile.SetHeight(*used);
                                        }
                                        auto hasRatio = image && image->ImageHasNaturalDimensions();
                                        if (width.IsAuto() && height.IsAuto())
                                        {
                                          tile = natural;
                                        }
                                        else if (width.IsAuto() && hasRatio && natural.Height())
                                        {
                                          tile.SetWidth(natural.Width() * tile.Height() / natural.Height());
                                        }
                                        else if (height.IsAuto() && hasRatio && natural.Width())
                                        {
                                          tile.SetHeight(natural.Height() * tile.Width() / natural.Width());
                                        }
                                        tile.ClampNegativeToZero();
                                        return tile;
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
        auto origin = area.AtBorderBox ? css::computed::FillBox::BorderBox
                                       : css::computed::ToVisualBox(layer.GetOrigin());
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
      tiling.Tile = LayoutSize(
        SnapRectToDevicePixels(LayoutRect(destination.Location(), tile), deviceScaleFactor).Size());
      tiling.Phase = LayoutSize(
        SnapRectToDevicePixels(LayoutRect(destination.Location(), phase), deviceScaleFactor).Size());
      tiling.Space =
        LayoutSize(SnapRectToDevicePixels(LayoutRect(LayoutPoint {}, space), deviceScaleFactor).Size());
      tiling.Destination = LayoutRect(SnapRectToDevicePixels(destination, deviceScaleFactor));
      return tiling;
    }

    /// @brief Where vertical text at @p rect, in writing mode @p writingMode, is painted in a space turned a
    /// quarter (clockwise unless its line's over side is the left), and the transform turning it there, as
    /// the render tree's text box painter does.
    struct FragmentTurnedText
    {
      RectF PaintRect;
      AffineTransform Rotation;
    };

    KRYS_NODISCARD FragmentTurnedText TurnFragmentText(WritingMode writingMode, const RectF &rect,
                                                       float deviceScaleFactor) noexcept
    {
      auto origin = PointF(rect.X(), rect.Y() - rect.Width());
      if (writingMode.IsLineOverLeft())
      {
        origin.Move(rect.Width(), rect.Height());
      }
      origin.SetX(RoundToDevicePixel(LayoutUnit(origin.X()), deviceScaleFactor));
      auto paintRect = RectF(origin, SizeF(rect.Height(), rect.Width()));
      return {paintRect,
              Rotation(paintRect, writingMode.IsLineOverLeft() ? RotationDirection::Counterclockwise
                                                               : RotationDirection::Clockwise)};
    }

    void PaintDecoratedFragmentText(GraphicsContext &context, const BoxFragment &fragment,
                                    const layout::LineFragment &line, const layout::InlineFragment &item,
                                    const RectF &rect, const FragmentPaintScope &scope,
                                    float deviceScaleFactor) noexcept;

    /// @brief Whether @p box is @p inlineBox or in it.
    KRYS_NODISCARD bool IsInInlineBox(const layout::Box &box, const layout::Box &inlineBox) noexcept
    {
      for (const auto *ancestor = &box; !Is<layout::InitialContainingBlock>(*ancestor);
           ancestor = &ancestor->Parent())
      {
        if (ancestor == &inlineBox)
        {
          return true;
        }
      }
      return false;
    }

    /// @brief Paints the text under @p fragment, at @p offset, and its decorations, in black, as a mask for a
    /// background clipped to it, as the render tree's text clip phase does: only what's in @p inlineBox, if
    /// there is one.
    void PaintFragmentTextMask(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                               const layout::Box *inlineBox, const FragmentPaintScope &scope,
                               float deviceScaleFactor) noexcept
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

    /// @brief How to scale @p image where a box with @p style shows it.
    /// @see https://drafts.csswg.org/css-images-3/#the-image-rendering
    KRYS_NODISCARD InterpolationQuality FragmentImageQuality(const Image &image,
                                                             const css::ComputedStyle &style) noexcept
    {
      auto quality = ImageQualityController::AppliesTo(image)
                       ? ImageQualityController::InterpolationQualityFromStyle(style)
                       : null;
      return quality.value_or(InterpolationQuality::Default);
    }

    /// @brief Paints one of @p area's background or mask layers, @p layer, with the operator @p
    /// compositeOperator, and the background colour @p colour under it if it's the bottom one.
    template <typename TLayer>
    void PaintFragmentBackgroundLayer(
      GraphicsContext &context, const FragmentBackgroundArea &area, const TLayer &layer, bool isBottom,
      Colour colour, const FragmentPaintScope &scope, float deviceScaleFactor,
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
          && !(clip == css::computed::FillBox::BorderBox
               && area.Bleed == BleedAvoidance::UseTransparencyLayer))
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
            (void)context.DrawTiledImage(
              *drawn, RectF(destination), PointF(phase.Width().ToFloat(), phase.Height().ToFloat()), tileSize,
              SizeF(tiling.Space),
              {compositeOperator, css::ConvertToPlatform(layer.GetBlendMode()),
               FragmentImageOrientation(*area.LayersStyle), FragmentImageQuality(*drawn, boxStyle)});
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

    /// @brief Paints @p area's mask layers.
    void PaintFragmentMaskLayers(GraphicsContext &context, const FragmentBackgroundArea &area,
                                 const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      PaintMaskLayers(
        context, area.LayersStyle->MaskLayers(), area.Effects,
        [&](const css::computed::MaskLayer &layer, const layout::SVGFragment *mask,
            CompositeOperator compositeOperator)
        {
          if (mask)
          {
            auto [transform, box] = UserSpaceOf(*area.BoxStyle, area.ImageRect, deviceScaleFactor);
            if (HasSVGEffectIn(*mask, box))
            {
              GraphicsContextStateSaver stateSaver(context);
              context.ConcatTransform(transform);
              PaintSVGMask(context, *mask, box, layer.GetMaskMode(), compositeOperator, deviceScaleFactor);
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
          PaintFragmentBackgroundLayer(context, layerArea, layer, false, Colour(), scope, deviceScaleFactor,
                                       compositeOperator);
        });
    }

    /// @brief Paints @p area's background: its colour, then its layers from the bottom up, blended together
    /// in a layer of their own if any blends.
    /// @see https://drafts.csswg.org/css-backgrounds-3/#backgrounds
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
        PaintFragmentBackgroundLayer(context, area, layer, &layer == &layers.UsedLast(), colour, scope,
                                     deviceScaleFactor);
      }
      if (blends)
      {
        context.EndTransparencyLayer();
      }
    }

    /// @brief Paints the borders of @p rect in @p style as the render tree's border painter does, each side
    /// in its style, joined at the corners and following the border radii, with the left and right sides left
    /// out of an inline box fragment that doesn't start or end the box.
    void PaintFragmentBorders(GraphicsContext &context, const css::ComputedStyle &style,
                              const LayoutRect &rect, float deviceScaleFactor,
                              RectEdges<bool> closedEdges = RectEdges<bool> {true},
                              BleedAvoidance bleed = BleedAvoidance::None) noexcept
    {
      BorderPainter(context, deviceScaleFactor).PaintBorder(rect, style, bleed, closedEdges);
    }

    /// @brief The sides of @p item, a piece of an inline box, that it has: all of them if it's in one piece
    /// or its decorations are cloned, or else its box's start side on its first piece and its end side on its
    /// last, in the box's writing mode, as the render tree's inline boxes have them.
    /// @see https://drafts.csswg.org/css-break-3/#break-decoration
    KRYS_NODISCARD RectEdges<bool> InlineFragmentClosedEdges(const layout::InlineFragment &item) noexcept
    {
      const auto &style = item.Style();
      auto closedEdges = RectEdges<bool> {true};
      if (style.BoxDecorationBreak() == css::computed::BoxDecorationBreak::Clone)
      {
        return closedEdges;
      }
      closedEdges.SetStart(item.IsFirstForBox, style.GetWritingMode());
      closedEdges.SetEnd(item.IsLastForBox, style.GetWritingMode());
      return closedEdges;
    }

    /// @brief The image @p fragment shows: its generated image drawn into @p rect, or else its box's.
    KRYS_NODISCARD RefPtr<Image> FragmentImage(const GraphicsContext &context, const BoxFragment &fragment,
                                               const RectF &rect, const FragmentPaintScope &scope) noexcept
    {
      if (fragment.GeneratedImage)
      {
        return fragment.GeneratedImage->ImageForStyle(fragment.GeneratingBox->Style(), rect.Size(), context);
      }
      auto image = ShareRefPtr(Downcast<layout::ElementBox>(*fragment.GeneratingBox).GetImage());
      auto *svgImage = image ? DynamicDowncast<SVGImage>(*image) : nullptr;
      auto size = SizeF(SizeI(rect.Size()));
      if (!svgImage || size.IsEmpty())
      {
        return image;
      }
      // An SVG image is laid out at the size it's drawn at, showing the view its URL's fragment names.
      auto url = net::Url {};
      if (const auto *element = scope.Tree->GeneratingElement(*fragment.GeneratingBox))
      {
        if (const auto *imageElement = DynamicDowncast<HTMLImageElement>(*element))
        {
          url = imageElement->CurrentUrl();
        }
      }
      auto zoom = fragment.GeneratingBox->Style().UsedZoom();
      return SVGImageForContainer::Create(svgImage, size.Scaled(1.f / zoom), zoom, url);
    }

    /// @brief Paints a list marker's @p fragment, whose border box is @p borderBox: a bullet as a filled
    /// circle, a circle's outline or a filled square a third of the ascent across, or else its text, as the
    /// render tree's markers paint; and if it's selected, its border box in @p selectionColour, under its
    /// text or bullet or over its image.
    void PaintListMarker(GraphicsContext &context, const BoxFragment &fragment, const LayoutRect &borderBox,
                         const FragmentPaintScope &scope, float deviceScaleFactor,
                         const Maybe<Colour> &selectionColour) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      if (!IsFragmentVisible(style))
      {
        return;
      }
      auto paintSelection = [&]
      {
        if (selectionColour)
        {
          context.FillRect(RectF(SnappedRectI(borderBox)), *selectionColour);
        }
      };
      if (const auto &marker = Downcast<layout::ElementBox>(*fragment.GeneratingBox);
          marker.IsListMarkerImage())
      {
        if (auto image = FragmentImage(context, fragment, RectF(borderBox), scope);
            image && !image->IsNull() && !borderBox.IsEmpty())
        {
          (void)context.DrawImage(*image, RectF(borderBox),
                                  ImagePaintingOptions {FragmentImageOrientation(style)});
        }
        paintSelection();
        return;
      }
      paintSelection();
      auto colour = style.ColorResolvingCurrentColor(css::PropertyId::Color);
      const auto &metrics = style.MetricsOfPrimaryFont();
      const auto &listStyleType = style.ListStyleType();
      if (listStyleType.IsDisc() || listStyleType.IsCircle() || listStyleType.IsSquare())
      {
        auto ascent = std::round(metrics.Ascent);
        auto bulletWidth = (ascent * 2 / 3 + 1) / 2;
        auto rect =
          RectF(borderBox.X().ToFloat() + 1, borderBox.Y().ToFloat() + 3 * (ascent - ascent * 2 / 3) / 2,
                bulletWidth, bulletWidth);
        context.SetFillColor(colour);
        if (listStyleType.IsDisc())
        {
          context.FillEllipse(rect);
        }
        else if (listStyleType.IsCircle())
        {
          context.SetStrokeColor(colour);
          context.SetStrokeThickness(1.f);
          context.StrokeEllipse(rect);
        }
        else
        {
          context.FillRect(rect, colour);
        }
        return;
      }
      if (fragment.MarkerText.empty())
      {
        return;
      }
      auto origin = PointF(borderBox.X().ToFloat(), borderBox.Y().ToFloat() + std::round(metrics.Ascent));
      origin = RoundPointToDevicePixels(LayoutPoint(origin), deviceScaleFactor, true);
      context.SetFillColor(colour);
      (void)style.GetFontCascade().DrawText(context, TextRun {.Text = fragment.MarkerText}, origin);
    }

    /// @brief Paints what a missing image's @p fragment, whose border box is @p borderBox, shows, as the
    /// render tree's images do: a light grey outline in its content box, with the broken image icon centred
    /// in it if it failed and has no alternative text, and its alternative text at its top, each if it fits.
    void PaintMissingImage(GraphicsContext &context, const BoxFragment &fragment, const LayoutRect &borderBox,
                           float deviceScaleFactor) noexcept
    {
      // FIXME: Vertical writing modes.
      const auto &missingImage = *fragment.MissingImage;
      const auto &style = fragment.GeneratingBox->Style();
      auto contentBox = fragment.ContentBoxRect;
      contentBox.MoveBy(borderBox.Location());
      auto contentSize = contentBox.Size();
      if (contentSize.Width() <= 2 || contentSize.Height() <= 2)
      {
        return;
      }
      auto outlineWidth = LayoutUnit(1 / deviceScaleFactor);
      context.SetLineStyle(LineStyle::Solid);
      context.SetStrokeColor(Colour::lightGray);
      context.SetFillColor(Colour::transparentBlack);
      context.DrawRect(SnapRectToDevicePixels(contentBox, deviceScaleFactor), outlineWidth.ToFloat());

      // Inside the outline.
      auto usableSize = contentSize - LayoutSize(2 * outlineWidth, 2 * outlineWidth);
      auto iconOffset = Maybe<LayoutSize> {};
      if (missingImage.ShowsBrokenImage && missingImage.AltText.empty())
      {
        auto [brokenImage, scaleFactor] = CachedImage::BrokenImage(deviceScaleFactor);
        auto iconSize = brokenImage->Size();
        iconSize.Scale(1 / scaleFactor);
        if (usableSize.Width() >= brokenImage->Width() && usableSize.Height() >= brokenImage->Height())
        {
          auto centreX = std::max(0_lu, LayoutUnit((usableSize.Width() - iconSize.Width()) / 2));
          auto centreY = std::max(0_lu, LayoutUnit((usableSize.Height() - iconSize.Height()) / 2));
          iconOffset = LayoutSize(centreX + outlineWidth, centreY + outlineWidth);
          auto iconRect = LayoutRect(contentBox.Location() + *iconOffset, LayoutSize(iconSize));
          (void)context.DrawImage(*brokenImage, SnapRectToDevicePixels(iconRect, deviceScaleFactor));
        }
      }
      if (missingImage.AltText.empty())
      {
        return;
      }
      const auto &font = style.GetFontCascade();
      const auto &metrics = font.MetricsOfPrimaryFont();
      auto run = TextRun {.Text = missingImage.AltText,
                          .Direction = style.IsLeftToRightDirection() ? text::TextDirection::LTR
                                                                      : text::TextDirection::RTL};
      auto textWidth = LayoutUnit(font.Width(run));
      auto availableHeight = iconOffset ? iconOffset->Height() : usableSize.Height();
      if (usableSize.Width() < textWidth || availableHeight < metrics.RoundedHeight())
      {
        return;
      }
      // 2px in from the content box's start, past half the padding the image's size has.
      auto x = contentBox.X() + 2 - outlineWidth;
      if (!style.IsLeftToRightDirection())
      {
        x += contentSize.Width() - textWidth;
      }
      auto y = contentBox.Y() + metrics.RoundedAscent() + 2 - outlineWidth;
      context.SetFillColor(style.ColorResolvingCurrentColor(css::PropertyId::Color));
      context.DrawBidiText(font, run, PointF(x.ToFloat(), y.ToFloat()));
    }

    /// @brief Where a replaced box draws its image of natural size @p naturalSize in its content box
    /// @p contentBox, as its `object-fit` sizes it and its `object-position` places it.
    /// @see https://drafts.csswg.org/css-images-3/#the-object-fit
    /// @see https://drafts.csswg.org/css-images-3/#the-object-position
    KRYS_NODISCARD LayoutRect ObjectFitRect(const css::ComputedStyle &style, const LayoutRect &contentBox,
                                            const LayoutSize &naturalSize) noexcept
    {
      if (naturalSize.IsEmpty())
      {
        return contentBox;
      }
      auto rect = contentBox;
      switch (style.ObjectFit())
      {
        case css::computed::ObjectFit::Fill: break;
        case css::computed::ObjectFit::None: rect.SetSize(naturalSize); break;
        case css::computed::ObjectFit::Contain:
        case css::computed::ObjectFit::ScaleDown:
        case css::computed::ObjectFit::Cover:
        {
          auto fit = style.ObjectFit() == css::computed::ObjectFit::Cover ? AspectRatioFit::Grow
                                                                          : AspectRatioFit::Shrink;
          rect.SetSize(FitToAspectRatio(rect.Size(), naturalSize, fit));
          // Scaled down, it's never larger than its natural size.
          if (style.ObjectFit() == css::computed::ObjectFit::ScaleDown && rect.Width() > naturalSize.Width())
          {
            rect.SetSize(naturalSize);
          }
          break;
        }
      }
      const auto &position = style.ObjectPosition();
      rect.Move(
        css::ToUsed<LayoutUnit>(position.X, contentBox.Width() - rect.Width(), style.UsedZoomForLength()),
        css::ToUsed<LayoutUnit>(position.Y, contentBox.Height() - rect.Height(), style.UsedZoomForLength()));
      return rect;
    }

    /// @brief Paints the SVG or image a replaced box's @p fragment shows, whose border box is @p borderBox.
    /// An image is where its `object-fit` and `object-position` put it, clipped to its content box, in its
    /// `image-orientation` and with the interpolation its `image-rendering` asks for.
    void PaintReplacedContent(GraphicsContext &context, const BoxFragment &fragment,
                              const LayoutRect &borderBox, const FragmentPaintScope &scope,
                              float deviceScaleFactor) noexcept
    {
      if (fragment.MissingImage)
      {
        if (IsFragmentVisible(fragment.GeneratingBox->Style()))
        {
          PaintMissingImage(context, fragment, borderBox, deviceScaleFactor);
        }
        return;
      }
      auto contentBox = fragment.ContentBoxRect;
      contentBox.MoveBy(borderBox.Location());
      const auto &box = Downcast<layout::ElementBox>(*fragment.GeneratingBox);
      const auto &style = box.Style();
      auto isRounded = css::computed::HasBorderRadius(style);
      GraphicsContextStateSaver roundedStateSaver(context, isRounded);
      if (isRounded)
      {
        // Rounded as its content box is, inside its borders and padding.
        auto border = FragmentBorderWidths(style);
        auto insets = border + FragmentPadding(fragment, borderBox.Size(), border);
        BorderShape::ShapeForBorderRect(style, borderBox, insets)
          .ClipToInnerShape(context, deviceScaleFactor);
      }
      if (fragment.SVG)
      {
        // What's in it may be visible though it isn't.
        PaintSVG(context, *fragment.SVG, borderBox, contentBox, deviceScaleFactor);
        return;
      }
      // An image with no natural size, such as a gradient, fills its content box.
      auto hasNaturalSize = (!fragment.GeneratedImage || fragment.GeneratedImage->ImageHasNaturalDimensions())
                            && box.HasIntrinsicWidth() && box.HasIntrinsicHeight();
      auto naturalSize = hasNaturalSize ? box.ObjectSize() : LayoutSize {};
      auto imageRect = ObjectFitRect(style, contentBox, naturalSize);
      auto clips = !contentBox.Contains(imageRect);
      auto *element = scope.Tree->GeneratingElement(box);
      auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
      if (auto *canvas = htmlElement ? DynamicDowncast<HTMLCanvasElement>(*htmlElement) : nullptr)
      {
        if (!IsFragmentVisible(style))
        {
          return;
        }
        GraphicsContextStateSaver stateSaver(context, clips);
        if (clips)
        {
          context.Clip(RectF(SnappedRectI(contentBox)));
        }
        InterpolationQualityMaintainer quality(context,
                                               ImageQualityController::InterpolationQualityFromStyle(style));
        // Its pixels are painted, as in a snapshot, rather than shown as the contents of a layer of its own.
        canvas->SetIsSnapshotting(true);
        canvas->Paint(context, imageRect);
        canvas->SetIsSnapshotting(false);
        return;
      }
      auto rect = SnapRectToDevicePixels(imageRect, deviceScaleFactor);
      auto image = FragmentImage(context, fragment, RectF(imageRect), scope);
      if (!image || image->IsNull() || !IsFragmentVisible(style) || contentBox.IsEmpty() || rect.Width() <= 0
          || rect.Height() <= 0)
      {
        return;
      }
      GraphicsContextStateSaver stateSaver(context, clips);
      if (clips)
      {
        context.Clip(RectF(contentBox));
      }
      (void)context.DrawImage(*image, rect,
                              {FragmentImageOrientation(style), FragmentImageQuality(*image, style)});
    }

    /// @brief Paints @p fragment's scrollbars, the corner between them and its resizer, at @p borderBox, as
    /// the render tree's scrollable areas paint them: along the inside of its borders, in the room layout
    /// left them, with thumbs as long as the share of its scrollable overflow its client box shows, and as
    /// far along as its content is scrolled from its start.
    /// @see https://drafts.csswg.org/css-overflow-3/#scrollbar-layout
    void PaintFragmentScrollbars(GraphicsContext &context, const BoxFragment &fragment,
                                 const LayoutRect &borderBox, const FragmentPaintScope &scope,
                                 bool overlayPass = false) noexcept
    {
      const auto &box = *fragment.GeneratingBox;
      const auto *listBox = layout::ListBoxOf(scope.Tree->GeneratingElement(box));
      if (!listBox && !box.IsScrollContainer())
      {
        return;
      }
      const auto &style = box.Style();
      auto &theme = ScrollbarTheme::Theme();
      auto overlay = theme.UsesOverlayScrollbars();
      auto hasResizer =
        !listBox && style.Resize() != css::computed::Resize::None && !style.GetPseudoElementType();
      auto vertical = fragment.HasVerticalScrollbar;
      auto horizontal = fragment.HasHorizontalScrollbar;
      // Overlay scrollbars, and the resizer with them, are painted over everything else, in a pass of their
      // own.
      if ((overlay && (vertical || horizontal)) != overlayPass)
      {
        return;
      }
      if (!vertical && !horizontal && !hasResizer)
      {
        return;
      }
      auto widthStyle = css::ToPlatform<css::computed::ScrollbarWidth> {}(style.ScrollbarWidth());
      auto thickness = theme.ScrollbarThickness(widthStyle);
      auto border = FragmentBorderWidths(fragment);
      auto inside = borderBox;
      inside.Contract({border.Left() + border.Right(), border.Top() + border.Bottom()});
      inside.Move(border.Left(), border.Top());
      auto positioning = SnappedRectI(inside);
      auto horizontalHeight = horizontal ? thickness : 0;
      auto verticalWidth = vertical ? thickness : 0;
      // A box without room for one shows the part that fits.
      GraphicsContextStateSaver clipSaver(context, false);
      if (positioning.Width() < verticalWidth || positioning.Height() < horizontalHeight)
      {
        clipSaver.Save();
        context.Clip(RectF(positioning));
      }
      auto onLeft = css::computed::ShouldPlaceVerticalScrollbarOnLeft(style);
      auto avoidsCorner = !overlay && ((horizontal && vertical) || (hasResizer && (horizontal || vertical)))
                          && style.ScrollbarWidth() != css::computed::ScrollbarWidth::None;
      auto corner = avoidsCorner ? SizeI(verticalWidth ? verticalWidth : horizontalHeight,
                                         horizontalHeight ? horizontalHeight : verticalWidth)
                                 : SizeI {};
      auto cornerRect = [&](SizeI size)
      {
        return onLeft ? RectI(PointI(positioning.X(), positioning.MaxY() - size.Height()), size)
                      : RectI(positioning.MaxXMaxYCorner() - size, size);
      };

      // Its client box, which the scrollbars show a share of its scrollable overflow through.
      const auto &space = fragment.ScrollbarSpace;
      auto verticalSpace = std::max(space.Left(), space.Right());
      auto clientLeft =
        border.Left() + (onLeft && !style.ScrollbarGutter().IsStableBothEdges() ? verticalSpace : 0_lu);
      auto clientWidth = std::max(0_lu, borderBox.Width() - border.Left() - border.Right() - verticalSpace);
      auto clientHeight =
        std::max(0_lu, borderBox.Height() - border.Top() - border.Bottom() - space.Bottom());
      const auto &overflow = fragment.ScrollableOverflow;
      auto scrolled = FragmentScrollOffset(box, scope);
      auto state = scope.ScrollStates->find(&box);
      auto overlayOpacity = state == scope.ScrollStates->end() ? 1.f : state->second.OverlayScrollbarOpacity;
      auto colours = css::used::ScrollbarColor(style);
      auto dark = scope.Tree->GetDocument().UseDarkAppearance(&style);
      auto paintScrollbar = [&](const RectI &rect, ScrollbarOrientation orientation, int32 visibleSize,
                                int32 totalSize, float position)
      {
        auto enabled = totalSize > visibleSize;
        auto trackLength = orientation == ScrollbarOrientation::Horizontal ? rect.Width() : rect.Height();
        auto [thumbPosition, thumbLength] =
          theme.ThumbPositionAndLength(trackLength, visibleSize, totalSize, position, widthStyle, enabled);
        theme.PaintScrollbar(context,
                             {.Rect = rect,
                              .Orientation = orientation,
                              .WidthStyle = widthStyle,
                              .Enabled = enabled,
                              .Opacity = overlayOpacity,
                              .ThumbPosition = thumbPosition,
                              .ThumbLength = thumbLength,
                              .OnLeft = onLeft,
                              .DarkAppearance = dark,
                              .Colours = colours},
                             rect);
      };
      if (horizontal)
      {
        auto rect = positioning;
        rect.ShiftYEdgeTo(rect.MaxY() - horizontalHeight);
        if (avoidsCorner)
        {
          if (onLeft)
          {
            rect.ShiftXEdgeTo(rect.X() + corner.Width());
          }
          else
          {
            rect.Contract(corner.Width(), 0);
          }
        }
        // Scrolled to its start, which is on the right for right-to-left content.
        paintScrollbar(rect, ScrollbarOrientation::Horizontal, RoundToInt(clientWidth),
                       RoundToInt(overflow.Width()),
                       (clientLeft - overflow.X() + scrolled.Width()).ToFloat());
      }
      if (vertical)
      {
        auto rect = positioning;
        if (onLeft)
        {
          rect.SetWidth(verticalWidth);
        }
        else
        {
          rect.ShiftXEdgeTo(rect.MaxX() - verticalWidth);
        }
        if (avoidsCorner)
        {
          rect.Contract(0, corner.Height());
        }
        if (listBox)
        {
          // It scrolls its rows through its content box.
          auto rowsHeight = layout::ListBoxContentHeight(*listBox, style);
          auto maximum = std::max(0, (rowsHeight - fragment.ContentBoxRect.Height()).Ceil());
          paintScrollbar(rect, ScrollbarOrientation::Vertical, rowsHeight.ToInt() - maximum,
                         rowsHeight.ToInt(), scrolled.Height().ToFloat());
          return;
        }
        paintScrollbar(rect, ScrollbarOrientation::Vertical, RoundToInt(clientHeight),
                       RoundToInt(overflow.Height()),
                       (border.Top() - overflow.Y() + scrolled.Height()).ToFloat());
      }
      if (avoidsCorner)
      {
        theme.PaintScrollCornerRect(context, cornerRect(corner), colours);
      }
      if (hasResizer)
      {
        auto resizerSize = theme.ScrollbarThickness();
        auto resizer = LayoutRect(avoidsCorner ? cornerRect(corner) : cornerRect({resizerSize, resizerSize}));
        RenderTheme::Singleton().PaintPlatformResizer(style, context, resizer);
        if (!overlay && (horizontal || vertical)
            && style.ScrollbarWidth() != css::computed::ScrollbarWidth::None)
        {
          RenderTheme::Singleton().PaintPlatformResizerFrame(style, context, resizer);
        }
      }
    }

    /// @brief Paints the background and borders of @p fragment, whose border box is @p borderBox: a table
    /// cell its column group's, column's, row group's and row's backgrounds under its own, with their images
    /// positioned in the column or cell, or the row or row group; the background propagated to the canvas is
    /// the canvas's to paint.
    void PaintColumnRules(GraphicsContext &context, const BoxFragment &fragment, const LayoutRect &borderBox,
                          const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

    /// @brief Calls @p function with a painter of the rows of @p fragment, at @p offset, and its padding box,
    /// if it's a list box.
    template <typename TFunc>
    void WithListBoxPainter(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                            const FragmentPaintScope &scope, TFunc &&function) noexcept
    {
      const auto &box = *fragment.GeneratingBox;
      const auto *select = layout::ListBoxOf(scope.Tree->GeneratingElement(box));
      if (!select)
      {
        return;
      }
      auto border = FragmentBorderWidths(box.Style());
      auto paddingBox = LayoutRect(offset, fragment.BorderBoxRect.Size());
      paddingBox.Contract({border.Left() + border.Right(), border.Top() + border.Bottom()});
      paddingBox.Move(border.Left(), border.Top());
      auto contentBox = fragment.ContentBoxRect;
      contentBox.MoveBy(offset);
      function(ListBoxPainter(context, *select, box.Style(), contentBox, paddingBox,
                              FragmentScrollOffset(box, scope).Height()),
               paddingBox);
    }

    /// @brief Clips @p context to @p paddingBox, that of a control with @p style at @p borderBox.
    void ClipToControlPaddingBox(GraphicsContext &context, const css::ComputedStyle &style,
                                 const LayoutRect &borderBox, const LayoutRect &paddingBox,
                                 float deviceScaleFactor) noexcept
    {
      if (css::computed::HasBorderRadius(style))
      {
        BorderShape::ShapeForBorderRect(style, borderBox).ClipToInnerShape(context, deviceScaleFactor);
      }
      context.Clip(SnapRectToDevicePixels(paddingBox, deviceScaleFactor));
    }

    /// @brief The rect of the track of the slider @p fragment, whose border box is at @p borderBox, shows,
    /// relative to it; empty if it shows none.
    KRYS_NODISCARD RectI SliderTrackRect(const BoxFragment &fragment, const LayoutRect &borderBox,
                                         const FragmentPaintScope &scope) noexcept
    {
      const auto *slider = layout::SliderOf(scope.Tree->GeneratingElement(*fragment.GeneratingBox));
      if (!slider)
      {
        return {};
      }
      // It's in the slider's container.
      for (const auto &container : fragment.Children)
      {
        for (const auto &track : container.Children)
        {
          if (scope.Tree->GeneratingElement(*track.GeneratingBox) == slider->SliderTrackElement())
          {
            auto rect = track.BorderBoxRect;
            rect.MoveBy(container.BorderBoxRect.Location());
            rect.MoveBy(borderBox.Location());
            auto snapped = SnappedRectI(rect);
            snapped.MoveBy(-SnappedRectI(borderBox).Location());
            return snapped;
          }
        }
      }
      return {};
    }

    /// @brief Paints the rendered legend of @p fragment, which is at @p offset, if it's a fieldset with one
    /// that isn't a layer: whole, just over its border, and outside what it clips and scrolls.
    void PaintRenderedLegend(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                             const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

    /// @brief Calls @p paint with each cell in @p fragment, a table's row group or row at @p offset, and the
    /// cell's border box.
    template <typename TPaint>
    void ForEachTableCell(const BoxFragment &fragment, LayoutPoint offset, const TPaint &paint) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        if (child.CellsBackgroundRect)
        {
          ForEachTableCell(child, borderBox.Location(), paint);
        }
        else if (child.PaintsOwnBackground && IsFragmentVisible(child.GeneratingBox->Style()))
        {
          paint(child, borderBox);
        }
      }
    }

    /// @brief Paints the backgrounds that @p fragment, whose border box is @p borderBox, has in table cells:
    /// a table's columns' and column groups', or its own if it's a row group or a row.
    /// @see https://drafts.csswg.org/css-tables-3/#drawing-backgrounds-and-borders
    void PaintBackgroundsInCells(GraphicsContext &context, const BoxFragment &fragment,
                                 const LayoutRect &borderBox, const FragmentPaintScope &scope,
                                 float deviceScaleFactor) noexcept
    {
      auto paint =
        [&](const layout::Box &box, LayoutRect imagesBox, const BoxFragment &cell, const LayoutRect &cellRect)
      {
        if (!HasFragmentBackground(box.Style()))
        {
          return;
        }
        imagesBox.MoveBy(borderBox.Location());
        auto area = FragmentBackgroundArea {};
        area.LayersStyle = &box.Style();
        area.BoxStyle = &cell.GeneratingBox->Style();
        area.Rect = cellRect;
        area.ImageRect = cellRect;
        area.PositioningBox = imagesBox;
        area.AtBorderBox = true;
        area.TextFragment = &cell;
        area.TextOffset = cellRect.Location();
        PaintFragmentBackground(context, area, scope, deviceScaleFactor);
      };
      if (fragment.CellsBackgroundRect)
      {
        ForEachTableCell(fragment, borderBox.Location(),
                         [&](const BoxFragment &cell, const LayoutRect &cellRect)
                         { paint(*fragment.GeneratingBox, *fragment.CellsBackgroundRect, cell, cellRect); });
      }
      if (std::ranges::none_of(fragment.TableColumns, [](const layout::TableColumnFragment &column)
                               { return HasFragmentBackground(column.GeneratingBox->Style()); }))
      {
        return;
      }
      for (const auto &rowGroup : fragment.Children)
      {
        if (!rowGroup.CellsBackgroundRect)
        {
          continue;
        }
        ForEachTableCell(rowGroup, borderBox.Location() + ToLayoutSize(rowGroup.BorderBoxRect.Location()),
                         [&](const BoxFragment &cell, const LayoutRect &cellRect)
                         {
                           if (!cell.TableColumn)
                           {
                             return;
                           }
                           const auto &column = fragment.TableColumns[*cell.TableColumn];
                           if (column.Group)
                           {
                             const auto &group = fragment.TableColumns[*column.Group];
                             paint(*group.GeneratingBox, group.Rect, cell, cellRect);
                           }
                           paint(*column.GeneratingBox, column.Rect, cell, cellRect);
                         });
      }
    }

    void PaintBoxDecorations(GraphicsContext &context, const BoxFragment &fragment,
                             const LayoutRect &borderBox, const FragmentPaintScope &scope,
                             float deviceScaleFactor) noexcept
    {
      auto decorationRect = borderBox;
      if (fragment.DecorationRect)
      {
        decorationRect = *fragment.DecorationRect;
        decorationRect.MoveBy(borderBox.Location());
      }
      const auto &style = fragment.GeneratingBox->Style();
      if (!IsFragmentVisible(style))
      {
        PaintRenderedLegend(context, fragment, borderBox.Location(), scope, deviceScaleFactor);
        return;
      }
      auto paintBorders = [&](BleedAvoidance bleed)
      {
        GraphicsContextStateSaver stateSaver(context, fragment.LegendGap.has_value());
        if (fragment.LegendGap)
        {
          auto gap = *fragment.LegendGap;
          gap.MoveBy(borderBox.Location());
          context.ClipOut(SnapRectToDevicePixels(gap, deviceScaleFactor));
        }
        PaintFragmentBorders(context, style, decorationRect, deviceScaleFactor, RectEdges<bool> {true},
                             bleed);
      };
      auto area = FragmentBackgroundArea {};
      area.BoxStyle = &style;
      area.Rect = decorationRect;
      area.ImageRect = decorationRect;
      area.Border = FragmentBorderWidths(fragment);
      area.Padding = FragmentPadding(fragment, borderBox.Size(), area.Border);
      area.TextFragment = &fragment;
      area.TextOffset = borderBox.Location();
      // Table cells don't keep their backgrounds from bleeding past rounded borders, as other boxes do.
      const auto &box = *fragment.GeneratingBox;
      auto bleed = box.IsTableCell() || box.IsInternalTableBox()
                     ? BleedAvoidance::None
                     : FragmentBleedAvoidance(style, deviceScaleFactor);
      // The outer box shadow goes under it all.
      // The theme paints a control with a native appearance, before what of its style it leaves to it.
      const auto *control = css::computed::IsNativeAppearance(style.UsedAppearance())
                              ? scope.Tree->GeneratingElement(box)
                              : nullptr;
      const auto &theme = RenderTheme::Singleton();
      using ControlPaintPhase = RenderTheme::ControlPaintPhase;
      area.CarriesShadow = fragment.PaintsOwnBackground && !control
                           && FragmentShadowGoesWithBackground(style, bleed, box.IsTableCell(), false);
      if (!area.CarriesShadow)
      {
        BackgroundPainter::PaintBoxShadow(context, deviceScaleFactor, decorationRect, style,
                                          css::computed::ShadowStyle::Normal);
      }
      GraphicsContextStateSaver bleedStateSaver(context, false);
      if (bleed == BleedAvoidance::UseTransparencyLayer)
      {
        bleedStateSaver.Save();
        BorderShape::ShapeForBorderRect(style, decorationRect).ClipToOuterShape(context, deviceScaleFactor);
        context.BeginTransparencyLayer(1);
      }
      // A background painted over its borders comes after them.
      auto bordersFirst = bleed == BleedAvoidance::BackgroundOverBorder;
      auto paintsStyle =
        !control
        || theme.PaintControl(context, *control, style, decorationRect, ControlPaintPhase::Background,
                              SliderTrackRect(fragment, decorationRect, scope));
      if (paintsStyle && fragment.PaintsOwnBorders && bordersFirst)
      {
        paintBorders(bleed);
      }
      if (paintsStyle && fragment.PaintsOwnBackground
          && fragment.GeneratingBox.get() != scope.CanvasBackgroundBox && HasFragmentBackground(style))
      {
        area.LayersStyle = &style;
        area.Bleed = bleed;
        PaintFragmentBackground(context, area, scope, deviceScaleFactor);
      }
      if (control && paintsStyle)
      {
        theme.PaintControl(context, *control, style, decorationRect, ControlPaintPhase::Decorations);
      }
      BackgroundPainter::PaintBoxShadow(context, deviceScaleFactor, decorationRect, style,
                                        css::computed::ShadowStyle::Inset);
      if (paintsStyle && fragment.PaintsOwnBorders && !bordersFirst
          && (!control
              || theme.PaintControl(context, *control, style, decorationRect, ControlPaintPhase::Border)))
      {
        paintBorders(bleed);
      }
      if (bleed == BleedAvoidance::UseTransparencyLayer)
      {
        context.EndTransparencyLayer();
        bleedStateSaver.Restore();
      }
      PaintBackgroundsInCells(context, fragment, borderBox, scope, deviceScaleFactor);
      PaintColumnRules(context, fragment, borderBox, scope, deviceScaleFactor);
      PaintFragmentScrollbars(context, fragment, borderBox, scope);
      WithListBoxPainter(context, fragment, borderBox.Location(), scope,
                         [&](const ListBoxPainter &painter, const LayoutRect &paddingBox)
                         {
                           GraphicsContextStateSaver stateSaver(context);
                           ClipToControlPaddingBox(context, style, borderBox, paddingBox, deviceScaleFactor);
                           painter.PaintBackgrounds();
                         });
      PaintRenderedLegend(context, fragment, borderBox.Location(), scope, deviceScaleFactor);
    }

    /// @brief Paints the collapsed borders of the table whose fragment is @p fragment, at @p offset.
    void PaintCollapsedBorderLines(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                                   float deviceScaleFactor) noexcept
    {
      auto antialias = BorderPainter::ShouldAntialiasLines(context);
      for (const auto &line : fragment.CollapsedBorders)
      {
        if (!line.Colour.IsVisible())
        {
          continue;
        }
        auto rect = line.Rect;
        rect.MoveBy(offset);
        BorderPainter::DrawLineForBoxSide(context, deviceScaleFactor, RectF(rect), line.Side, line.Colour,
                                          line.Style, 0.f, 0.f, antialias);
      }
    }

    /// @brief Whether @p box establishes a stacking context, which paints what's in it as a whole in the one
    /// it's in: the root element's (whose background is the canvas's, and is painted with its borders before
    /// the boxes with negative z-indices), a positioned box with a z-index, or one with
    /// opacity, a transform, a filter, a mask, a clip path, a blend mode, isolation, paint or layout
    /// containment, or a `will-change` for one of them.
    /// @see https://drafts.csswg.org/css-position-4/#stacking-context
    KRYS_NODISCARD bool EstablishesStackingContext(const layout::Box &box) noexcept
    {
      const auto &style = box.Style();
      // A flex or grid item's z-index applies though it isn't positioned.
      return box.IsDocumentBox()
             || ((box.IsPositioned() || box.IsFlexItem() || box.IsGridItem()) && !style.UsedZIndex().IsAuto())
             || !style.Opacity().IsOpaque()
             || (!box.IsInlineBox() && css::computed::HasTransformRelatedProperty(style))
             || !style.Filter().IsNone() || !style.BackdropFilter().IsNone() || !style.ClipPath().IsNone()
             || css::computed::HasMask(style) || style.MixBlendMode() != css::computed::MixBlendMode::Normal
             || style.Isolation() != css::computed::Isolation::Auto || box.IsLayoutContainmentBox()
             || box.IsPaintContainmentBox() || style.WillChange().CanCreateStackingContext();
    }

    /// @brief Whether @p box is painted in its stacking context's z-order rather than with the flow it's in:
    /// a positioned box, or one establishing a stacking context, which sits at z-index 0 if it has none.
    /// @see https://drafts.csswg.org/css2/#painting-order
    KRYS_NODISCARD bool IsLayerBox(const layout::Box &box) noexcept
    {
      return box.IsPositioned() || EstablishesStackingContext(box);
    }

    KRYS_NODISCARD bool IsLayerFragment(const BoxFragment &fragment) noexcept
    {
      return IsLayerBox(*fragment.GeneratingBox);
    }

    /// @brief The outermost inline box painted as a layer that @p box is or is in, below @p container and
    /// @p within, if any.
    KRYS_NODISCARD const layout::Box *OutermostLayerInlineBox(const layout::Box &box,
                                                              const layout::Box &container,
                                                              const layout::Box *within) noexcept
    {
      const layout::Box *outermost = nullptr;
      for (const auto *ancestor = &box;
           ancestor != &container && ancestor != within && !Is<layout::InitialContainingBlock>(*ancestor);
           ancestor = &ancestor->Parent())
      {
        if (ancestor->IsInlineBox() && IsLayerBox(*ancestor))
        {
          outermost = ancestor;
        }
      }
      return outermost;
    }

    /// @brief Whether @p child, under @p fragment, isn't painted now: outside @p layer, if there's one (an
    /// inline box on @p fragment's lines being painted as a layer), in another one, or in columns that aren't
    /// being painted. (A spanner is out of the inline boxes it's in, as it's out of the columns.)
    KRYS_NODISCARD bool SkipsFlowChild(const BoxFragment &fragment, const BoxFragment &child,
                                       const FragmentPaintScope &scope, const layout::Box *layer) noexcept
    {
      const auto &box = *child.GeneratingBox;
      return SkipsColumnChild(fragment, child, scope) || (layer && !IsInInlineBox(box, *layer))
             || (!child.IsColumnSpanner && OutermostLayerInlineBox(box, *fragment.GeneratingBox, layer));
    }

    /// @brief Whether @p fragment clips its overflow and is painted with the flow it's in, clipping what's in
    /// it in each of its phases.
    KRYS_NODISCARD bool ClipsOverflowInFlow(const BoxFragment &fragment) noexcept
    {
      return fragment.GeneratingBox->ClipsOverflow() && !IsLayerFragment(fragment);
    }

    KRYS_NODISCARD bool IsFloatFragment(const BoxFragment &fragment) noexcept
    {
      return fragment.GeneratingBox->IsFloatingPositioned() && !IsLayerFragment(fragment);
    }

    /// @brief Whether @p fragment paints whole, as if it established a stacking context, with its
    /// container's inline content: an atomic inline-level box's, with its line, or a flex or grid item's.
    /// @see https://drafts.csswg.org/css-flexbox-1/#painting
    /// @see https://drafts.csswg.org/css-grid-2/#z-order
    KRYS_NODISCARD bool IsAtomicFragment(const BoxFragment &fragment) noexcept
    {
      return (fragment.GeneratingBox->IsAtomicInlineBox() || fragment.GeneratingBox->IsFlexItem()
              || fragment.GeneratingBox->IsGridItem())
             && !IsLayerFragment(fragment);
    }

    /// @brief Whether @p fragment is painted on its own, rather than with the block flow it's in: a float, a
    /// positioned box, an atomic inline-level box, or a fieldset's rendered legend.
    KRYS_NODISCARD bool IsPaintedSeparately(const BoxFragment &fragment) noexcept
    {
      return IsFloatFragment(fragment) || IsLayerFragment(fragment) || IsAtomicFragment(fragment)
             || fragment.GeneratingBox->IsRenderedLegend();
    }

    /// @brief A box clipping its overflow, at @p BorderBox, or with @p IsClipProperty, an absolutely
    /// positioned box clipping itself and its content by its `clip`.
    struct FragmentOverflowClip
    {
      const layout::Box *Box;
      LayoutRect BorderBox;
      bool IsClipProperty {false};

      /// @brief The room its scrollbars take inside its borders, which its content is clipped out of.
      RectEdges<LayoutUnit> ScrollbarSpace;

      /// @brief How far it's scrolled, which moves what it contains.
      LayoutSize ScrollOffset;

      /// @brief Whether it's a multi-column container's column, at @p BorderBox, which clips what's in it to
      /// the part of its flow the column shows.
      bool IsColumn {false};
    };

    /// @brief Whether @p box clips itself and its content by its `clip`: absolutely positioned, with one.
    /// @see https://drafts.csswg.org/css-masking-1/#clip-property
    KRYS_NODISCARD bool HasClipProperty(const layout::Box &box) noexcept
    {
      return box.IsOutOfFlowPositioned() && !box.Style().Clip().IsAuto();
    }

    /// @brief The rect @p style's `clip` leaves of the border box @p borderBox: its offsets from the border
    /// box's top left, an auto one at the border box's edge, as the render tree resolves them.
    KRYS_NODISCARD LayoutRect FragmentClipPropertyRect(const css::ComputedStyle &style,
                                                       const LayoutRect &borderBox) noexcept
    {
      auto clipRect = borderBox;
      return style.Clip().SwitchOn(
        [&](const css::keywords::Auto &) { return clipRect; },
        [&](const css::computed::ClipRect &rect)
        {
          auto zoom = style.UsedZoomForLength();
          if (auto left = (*rect.Value)->Left().TryLength())
          {
            auto offset = LayoutUnit {left->ResolveZoom(zoom)};
            clipRect.Move(offset, 0_lu);
            clipRect.Contract(offset, 0_lu);
          }
          if (auto right = (*rect.Value)->Right().TryLength())
          {
            clipRect.Contract(borderBox.Width() - LayoutUnit {right->ResolveZoom(zoom)}, 0_lu);
          }
          if (auto top = (*rect.Value)->Top().TryLength())
          {
            auto offset = LayoutUnit {top->ResolveZoom(zoom)};
            clipRect.Move(0_lu, offset);
            clipRect.Contract(0_lu, offset);
          }
          if (auto bottom = (*rect.Value)->Bottom().TryLength())
          {
            clipRect.Contract(0_lu, borderBox.Height() - LayoutUnit {bottom->ResolveZoom(zoom)});
          }
          // An edge past the opposite one leaves nothing.
          clipRect.SetSize(clipRect.Size().ExpandedTo(LayoutSize {}));
          return clipRect;
        });
    }

    /// @brief What @p clip leaves: its padding box, less its scrollbars, or everything along an axis whose
    /// overflow is visible while the other's is `clip`; or what a column shows, or `clip` leaves.
    KRYS_NODISCARD LayoutRect FragmentOverflowClipRect(const FragmentOverflowClip &clip) noexcept
    {
      if (clip.IsColumn)
      {
        return clip.BorderBox;
      }
      const auto &style = clip.Box->Style();
      if (clip.IsClipProperty)
      {
        return FragmentClipPropertyRect(style, clip.BorderBox);
      }
      auto border = FragmentBorderWidths(style);
      // The viewport's scrollbars are beside the initial containing block, not in it.
      auto scrollbars =
        Is<layout::InitialContainingBlock>(*clip.Box) ? RectEdges<LayoutUnit> {} : clip.ScrollbarSpace;
      auto rect = clip.BorderBox;
      rect.Contract({border.Left() + scrollbars.Left() + scrollbars.Right() + border.Right(),
                     border.Top() + scrollbars.Top() + scrollbars.Bottom() + border.Bottom()});
      rect.Move(border.Left() + scrollbars.Left(), border.Top() + scrollbars.Top());
      auto overflowX = style.OverflowX();
      auto overflowY = style.OverflowY();
      if (overflowX == css::computed::Overflow::Clip && overflowY == css::computed::Overflow::Visible)
      {
        ExpandToInfiniteY(rect);
      }
      else if (overflowY == css::computed::Overflow::Clip && overflowX == css::computed::Overflow::Visible)
      {
        ExpandToInfiniteX(rect);
      }
      return rect;
    }

    /// @brief Clips @p context to what @p clip leaves, a padding box rounded by its inner border radii.
    void ApplyFragmentOverflowClip(GraphicsContext &context, const FragmentOverflowClip &clip,
                                   float deviceScaleFactor) noexcept
    {
      auto rect = FragmentOverflowClipRect(clip);
      if (clip.IsColumn)
      {
        context.Clip(RectF(rect));
        return;
      }
      if (const auto &style = clip.Box->Style();
          !clip.IsClipProperty && css::computed::HasBorderRadius(style))
      {
        BorderShape::ShapeForBorderRect(style, clip.BorderBox).ClipToInnerShape(context, deviceScaleFactor);
      }
      context.Clip(SnapRectToDevicePixels(rect, deviceScaleFactor));
    }

    /// @brief Whether the overflow clip of @p clipping, an ancestor of @p box, clips @p box: unless @p box is
    /// absolutely positioned in a box outside it.
    KRYS_NODISCARD bool OverflowClipApplies(const FragmentOverflowClip &clip, const layout::Box &box) noexcept
    {
      // `clip` clips everything in the box, and a column what's in its flow.
      if (clip.IsClipProperty || clip.IsColumn)
      {
        return true;
      }
      const auto &clipping = *clip.Box;
      const auto *innermost = box.IsOutOfFlowPositioned() ? &box.OutOfFlowContainingBlock() : &box;
      for (const auto *ancestor = innermost; !Is<layout::InitialContainingBlock>(*ancestor);
           ancestor = &ancestor->Parent())
      {
        if (ancestor == &clipping)
        {
          return true;
        }
        // A fieldset's rendered legend is outside what it clips.
        if (ancestor->IsRenderedLegend() && &ancestor->Parent() == &clipping)
        {
          return false;
        }
      }
      return !box.IsOutOfFlowPositioned();
    }

    /// @brief What @p fragment, at @p offset, clips its flow to as a control: the padding box of a text
    /// field, reaching as far as the container of its text and decorations, or of an `input` button, or where
    /// a menu's text goes. Null if it isn't one.
    KRYS_NODISCARD Maybe<LayoutRect> FragmentControlClip(const BoxFragment &fragment, LayoutPoint offset,
                                                         const FragmentPaintScope &scope) noexcept
    {
      const auto &box = *fragment.GeneratingBox;
      const auto *element = box.IsReplacedBox() ? nullptr : scope.Tree->GeneratingElement(box);
      const auto *control =
        box.IsImplicitFlexBox() ? DynamicDowncast<HTMLElement>(*element) : layout::TextControlOf(element);
      if (layout::MenuListOf(element))
      {
        // What of its content is in the content box of the block that holds it, clear of the theme's arrow.
        const auto &content = fragment.Children.front();
        auto clipRect = fragment.ContentBoxRect;
        auto contentRect = content.ContentBoxRect;
        contentRect.MoveBy(content.BorderBoxRect.Location());
        clipRect.Intersect(contentRect);
        clipRect.MoveBy(offset);
        return clipRect;
      }
      const auto *input = control ? DynamicDowncast<HTMLInputElement>(*control) : nullptr;
      if (!input || fragment.Children.empty())
      {
        return null;
      }
      auto border = FragmentBorderWidths(box.Style());
      auto clipRect = LayoutRect(offset, fragment.BorderBoxRect.Size());
      clipRect.Contract({border.Left() + border.Right(), border.Top() + border.Bottom()});
      clipRect.Move(border.Left(), border.Top());
      const auto *container = input->ContainerElement();
      for (const auto &child : fragment.Children)
      {
        if (container && scope.Tree->GeneratingElement(*child.GeneratingBox) == container)
        {
          auto containerRect = child.BorderBoxRect;
          containerRect.MoveBy(offset);
          clipRect.Unite(containerRect);
        }
      }
      return clipRect;
    }

    /// @brief Clips @p context, once @p stateSaver saves it, to what @p fragment, at @p offset, clips the
    /// phase of its flow about to be painted to, if it does: as a control, or as a box clipping its overflow,
    /// which also moves @p offset by how far it's scrolled.
    void EnterFragmentFlow(GraphicsContext &context, GraphicsContextStateSaver &stateSaver,
                           const BoxFragment &fragment, LayoutPoint &offset, const FragmentPaintScope &scope,
                           float deviceScaleFactor) noexcept
    {
      auto controlClip = FragmentControlClip(fragment, offset, scope);
      if (controlClip)
      {
        stateSaver.Save();
        if (const auto &style = fragment.GeneratingBox->Style(); css::computed::HasBorderRadius(style))
        {
          BorderShape::ShapeForBorderRect(style, LayoutRect(offset, fragment.BorderBoxRect.Size()))
            .ClipToInnerShape(context, deviceScaleFactor);
        }
        context.Clip(SnapRectToDevicePixels(*controlClip, deviceScaleFactor));
      }
      // The columns of a multi-column container are painted in what it clips already.
      if (!ClipsOverflowInFlow(fragment) || scope.ColumnFlow == &fragment)
      {
        return;
      }
      // A control that clips its overflow too is clipped by both.
      if (!controlClip)
      {
        stateSaver.Save();
      }
      ApplyFragmentOverflowClip(context,
                                {fragment.GeneratingBox.get(),
                                 LayoutRect(offset, fragment.BorderBoxRect.Size()), false,
                                 FragmentSpaceInBorders(fragment)},
                                deviceScaleFactor);
      offset -= FragmentScrollOffset(*fragment.GeneratingBox, scope);
    }

    /// @brief The baseline of the first text in @p fragment, which is at @p top, if there's any.
    KRYS_NODISCARD Maybe<LayoutUnit> FirstFragmentTextBaseline(const BoxFragment &fragment,
                                                               LayoutUnit top) noexcept
    {
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          if (item.TextEnd > item.TextStart)
          {
            return top + item.Rect.Y() + item.Style().MetricsOfPrimaryFont().RoundedAscent();
          }
        }
      }
      for (const auto &child : fragment.Children)
      {
        if (auto baseline = FirstFragmentTextBaseline(child, top + child.BorderBoxRect.Y()))
        {
          return baseline;
        }
      }
      return null;
    }

    /// @brief Paints the text after the button of @p fragment, at @p offset, if it's a file input: on the
    /// baseline of the button's text, clipped to its padding box.
    void PaintFileInputText(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                            const FragmentPaintScope &scope) noexcept
    {
      const auto *input = layout::FileInputOf(scope.Tree->GeneratingElement(*fragment.GeneratingBox));
      if (!input)
      {
        return;
      }
      const auto &style = fragment.GeneratingBox->Style();
      auto contentBox = fragment.ContentBoxRect;
      auto baseline = contentBox.Y() + layout::FileInputLineBaseline(style);
      auto buttonWidth = 0_lu;
      for (const auto &child : fragment.Children)
      {
        if (scope.Tree->GeneratingElement(*child.GeneratingBox) == layout::FileInputButton(*input))
        {
          buttonWidth = child.BorderBoxRect.Width() + child.Margin.Left() + child.Margin.Right();
          baseline = FirstFragmentTextBaseline(child, child.BorderBoxRect.Y()).value_or(baseline);
        }
      }
      auto textStart = layout::FileInputTextStart(buttonWidth);
      auto text = layout::FileInputText(*input, style, contentBox.Width() - textStart);
      if (text.empty())
      {
        return;
      }
      textStart +=
        css::ToUsed<LayoutUnit>(style.TextIndent().Length, contentBox.Width(), style.UsedZoomForLength());
      const auto &font = style.GetFontCascade();
      auto run = TextRun {.Text = text,
                          .Direction = style.GetWritingMode().BidiDirection(),
                          .DirectionalOverride = IsOverride(style.UnicodeBidi()),
                          .ExpansionBehavior = ExpansionBehavior::AllowRightOnly()};
      auto left = style.GetWritingMode().IsBidiLTR()
                    ? contentBox.X() + textStart
                    : contentBox.MaxX() - textStart - LayoutUnit(font.Width(run));
      GraphicsContextStateSaver stateSaver(context);
      auto border = FragmentBorderWidths(style);
      auto clipRect = LayoutRect(offset, fragment.BorderBoxRect.Size());
      clipRect.Contract({border.Left() + border.Right(), border.Top() + border.Bottom()});
      clipRect.Move(border.Left(), border.Top());
      context.Clip(EnclosingRectI(clipRect));
      context.SetFillColor(style.ColorResolvingCurrentColor(css::PropertyId::Color));
      context.DrawBidiText(font, run, PointF(RoundedPointI(offset + LayoutSize(left, baseline))));
    }

    /// @brief Paints @p fragment, whose border box is @p borderBox, on its own: its background and borders,
    /// its contents, and then its outline.
    void PaintWholeFragment(GraphicsContext &context, const BoxFragment &fragment,
                            const LayoutRect &borderBox, const FragmentPaintScope &scope,
                            float deviceScaleFactor) noexcept;

    /// @brief Whether @p fragment is an outermost `<svg>` painted with the block flow it's in that isolates
    /// what blends in it, so its background and borders are painted with its content, as one group.
    KRYS_NODISCARD bool PaintsDecorationsWithContent(const BoxFragment &fragment,
                                                     const FragmentPaintScope &scope) noexcept
    {
      return fragment.SVG && !IsPaintedSeparately(fragment)
             && IsolatesBlending(*fragment.GeneratingBox, scope);
    }

    /// @brief Paints the background and borders of each in-flow block box under @p fragment, which is at
    /// @p offset, in tree order: those in @p layer, if there's one, an inline box on its lines painted as a
    /// layer.
    void PaintBlockDecorations(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                               const FragmentPaintScope &scope, float deviceScaleFactor,
                               const layout::Box *layer = nullptr) noexcept
    {
      GraphicsContextStateSaver clipSaver(context, false);
      // What clips an inline box painted as a layer has been applied, and has scrolled it.
      if (!layer)
      {
        EnterFragmentFlow(context, clipSaver, fragment, offset, scope, deviceScaleFactor);
      }
      for (const auto &child : fragment.Children)
      {
        if (IsPaintedSeparately(child) || SkipsFlowChild(fragment, child, scope, layer))
        {
          continue;
        }
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        if (!PaintsDecorationsWithContent(child, scope))
        {
          PaintBoxDecorations(context, child, borderBox, scope, deviceScaleFactor);
        }
        PaintBlockDecorations(context, child, borderBox.Location(), scope, deviceScaleFactor);
      }
      // A table's go over its cells' backgrounds.
      PaintCollapsedBorderLines(context, fragment, offset, deviceScaleFactor);
    }

    /// @brief The colours and styles of the decorations of @p requested that apply to @p box: each from the
    /// nearest box, it or an ancestor, that has it, but not past an anchor, which gives those left its own.
    /// @see https://drafts.csswg.org/css-text-decor-4/#line-decoration
    KRYS_NODISCARD TextDecorationPainter::Styles
      FragmentDecorationStyles(const layout::Box &box, css::computed::TextDecorationLine requested,
                               bool onFirstLine, bool forceBlack) noexcept
    {
      using Flag = css::computed::TextDecorationLine::Flag;
      auto result = TextDecorationPainter::Styles {};
      if (requested.IsNone())
      {
        return result;
      }
      auto remaining = requested;
      auto extract = [&](const css::ComputedStyle &style, css::computed::TextDecorationLine decorations)
      {
        if (!decorations.ContainsAny({Flag::Underline, Flag::Overline, Flag::LineThrough}))
        {
          return;
        }
        auto colour = forceBlack ? Colour(Colour::black) : TextDecorationPainter::DecorationColor(style);
        auto decorationStyle = style.TextDecorationStyle();
        if (decorations.HasUnderline())
        {
          remaining.Remove(Flag::Underline);
          result.Underline = {colour, decorationStyle};
        }
        if (decorations.HasOverline())
        {
          remaining.Remove(Flag::Overline);
          result.Overline = {colour, decorationStyle};
        }
        if (decorations.HasLineThrough())
        {
          remaining.Remove(Flag::LineThrough);
          result.Linethrough = {colour, decorationStyle};
        }
      };
      auto styleOf = [&](const layout::Box &of) -> const css::ComputedStyle &
      {
        return onFirstLine ? of.FirstLineStyle() : of.Style();
      };
      const auto *current = &box;
      do
      {
        extract(styleOf(*current), styleOf(*current).TextDecorationLine());
        if (current->Style().Display() == css::computed::Display::RubyAnnotation)
        {
          return result;
        }
        current = Is<layout::InitialContainingBlock>(*current) ? nullptr : &current->Parent();
        if (remaining.IsNone())
        {
          break;
        }
      } while (current && !current->IsAnchorBox());
      if (!remaining.IsNone() && current)
      {
        extract(styleOf(*current), remaining);
      }
      return result;
    }

    /// @brief Whether a text box's emphasis marks, which @p style gives it, go above it rather than below, or
    /// nothing if it has none.
    /// @see https://drafts.csswg.org/css-text-decor-4/#text-emphasis-position-property
    KRYS_NODISCARD Maybe<bool> FragmentEmphasisMarkIsAbove(const css::ComputedStyle &style) noexcept
    {
      if (style.TextEmphasisStyle().IsNone())
      {
        return {};
      }
      auto position = style.TextEmphasisPosition();
      if (style.GetWritingMode().IsVerticalTypographic())
      {
        return !position.Contains(css::computed::TextEmphasisPositionValue::Left);
      }
      return !position.Contains(css::computed::TextEmphasisPositionValue::Under);
    }

    /// @brief How a text box with @p style is painted: its fill and stroke, and its emphasis marks' colour.
    KRYS_NODISCARD TextPaintStyle FragmentTextPaintStyle(const css::ComputedStyle &style,
                                                         const FragmentPaintScope &scope) noexcept
    {
      auto paintStyle = TextPaintStyle {};
      auto viewport = SizeI(scope.Viewport.Width().ToInt(), scope.Viewport.Height().ToInt());
      paintStyle.StrokeWidth = css::used::StrokeWidth(style, viewport);
      paintStyle.PaintOrder = style.PaintOrder();
      paintStyle.Join = css::ConvertToPlatform(style.StrokeLinejoin());
      paintStyle.Cap = css::ConvertToPlatform(style.StrokeLinecap());
      paintStyle.MiterLimit = style.StrokeMiterLimit().Value.Value;
      paintStyle.FillColor = style.ColorResolvingCurrentColor(css::PropertyId::Color);
      paintStyle.StrokeColor = css::used::StrokeColor(style);
      paintStyle.EmphasisMarkColor = style.ColorResolvingCurrentColor(css::PropertyId::TextEmphasisColor);
      if (scope.ForceBlackText)
      {
        paintStyle.FillColor = Colour::black;
        paintStyle.StrokeColor = Colour::black;
        paintStyle.EmphasisMarkColor = Colour::black;
      }
      return paintStyle;
    }

    /// @brief The top of the content box of @p box, an inline box on @p line, or of the line's root inline
    /// box if it's @p container, the block container whose content box is @p containerWidth wide; nothing if
    /// it isn't on the line.
    KRYS_NODISCARD Maybe<float> FragmentDecoratingBoxContentTop(const layout::Box &box,
                                                                const layout::Box &container,
                                                                const layout::LineFragment &line,
                                                                LayoutUnit containerWidth) noexcept
    {
      if (&box == &container)
      {
        return line.RootInlineBoxRect.Y().ToFloat();
      }
      auto it = std::ranges::find_if(line.Items, [&](const layout::InlineFragment &item)
                                     { return item.GeneratingBox.get() == &box; });
      if (it == line.Items.end())
      {
        return {};
      }
      const auto &style = box.Style();
      auto zoom = style.UsedZoomForLength();
      return (it->Rect.Y() + css::ToUsed<LayoutUnit>(style.BorderTopWidth(), zoom)
              + css::ToUsedKeywordsAsZero<LayoutUnit>(style.PaddingTop(), containerWidth, zoom))
        .ToFloat();
    }

    /// @brief The custom highlights over a text fragment: the ranges of its text each covers, by offsets into
    /// what it shows, in paint order, and the styles their `::highlight()` pseudo-elements give them.
    struct FragmentHighlights
    {
      List<MarkedText> Texts;
      List<Pair<StringAtom, UniquePtr<css::ComputedStyle>>> Styles;
      /// @brief Whether a highlight over it decorates it.
      bool HasDecoration {false};

      KRYS_NODISCARD const css::ComputedStyle *StyleOf(const StringAtom &name) const noexcept
      {
        auto it = std::ranges::find_if(Styles, [&](const auto &entry) { return entry.first == name; });
        return it != Styles.end() ? it->second.get() : nullptr;
      }
    };

    /// @brief Where the highlight from @p start to @p end starts and ends in @p node, a text node: offsets
    /// into its text, the same if it doesn't cover any of it.
    KRYS_NODISCARD Pair<uint64, uint64> FragmentHighlightRangeInNode(const dom::BoundaryPoint &start,
                                                                     const dom::BoundaryPoint &end,
                                                                     Node &node) noexcept
    {
      constexpr auto past = std::numeric_limits<uint64>::max();
      auto nodeStart = dom::BoundaryPoint {ShareRef(node), 0};
      // A text node has no children, so a point not in it is before or after all of it.
      auto from = start.Container.get() == &node                   ? start.Offset
                  : std::is_lteq(dom::TreeOrder(start, nodeStart)) ? 0
                                                                   : past;
      auto to = end.Container.get() == &node                 ? end.Offset
                : std::is_gt(dom::TreeOrder(end, nodeStart)) ? past
                                                             : 0;
      return {from, std::max(from, to)};
    }

    /// @brief The text node @p box, a text box, shows text of: its own, or a first letter's, its letter
    /// box's.
    KRYS_NODISCARD Node *FragmentTextNode(const layout::BoxTree &tree, const layout::Box &box) noexcept
    {
      if (auto *node = tree.GeneratingNode(box))
      {
        return node;
      }
      auto *node = tree.GeneratingNode(box.Parent());
      return Is<Text>(node) ? node : nullptr;
    }

    /// @brief @p position as a boundary point: its container and its offset in it.
    KRYS_NODISCARD dom::BoundaryPoint FragmentBoundaryPoint(const Position &position) noexcept
    {
      return {ShareRef(*position.GetContainerNode()),
              static_cast<uint64>(std::max(0, position.ComputeOffsetInContainerNode()))};
    }

    /// @brief Where @p offset, into the text node of @p item, a text fragment showing @p runLength code units
    /// of which it paints those from @p visibleStart to @p visibleEnd, falls in what it shows.
    KRYS_NODISCARD uint32 FragmentTextOffset(const layout::BoxTree &tree, const layout::InlineFragment &item,
                                             uint64 offset, uint32 runLength, uint32 visibleStart,
                                             uint32 visibleEnd) noexcept
    {
      // Offsets into the node's text, and from there into what the fragment shows.
      auto boxStart = tree.TextOffset(*item.GeneratingBox);
      auto inContent = offset > boxStart ? offset - boxStart : 0;
      auto inItem = std::clamp<uint64>(inContent, item.TextStart, item.TextEnd) - item.TextStart;
      // Its end takes in a hyphen added after it.
      if (inItem == item.TextEnd - item.TextStart)
      {
        inItem = runLength;
      }
      return std::clamp(static_cast<uint32>(inItem), visibleStart, visibleEnd);
    }

    /// @brief The style of @p element's pseudo-element @p request asks for, or null if none applies to it.
    KRYS_NODISCARD UniquePtr<css::ComputedStyle>
      FragmentPseudoElementStyle(Element &element, const css::PseudoElementRequest &request) noexcept
    {
      const auto *style = element.ExistingComputedStyle();
      if (!style || !style->HasPseudoStyle(request.GetType()))
      {
        return nullptr;
      }
      auto resolution = element.StyleResolver().StyleForPseudoElement(element, request, {style});
      if (!resolution)
      {
        return nullptr;
      }
      css::LoadPendingResources(*resolution->Style, element.NodeDocument());
      return krys::move(resolution->Style);
    }

    /// @brief The selection over a text fragment: the range of its text it covers, by offsets into what it
    /// shows, and the colours and `::selection` style it's painted in there.
    struct FragmentSelection
    {
      MarkedText Text;
      Colour BackgroundColor;
      Colour ForegroundColor;
      Colour EmphasisMarkColor;
      UniquePtr<css::ComputedStyle> PseudoStyle;
    };

    /// @brief The selection over @p item, a text fragment showing @p runLength code units, of which it paints
    /// those from @p visibleStart to @p visibleEnd, styled by its parent element's `::selection`, or else
    /// in the theme's selection colours, as the
    /// render tree's renderers style it; nothing if it covers none of it.
    /// @see https://drafts.csswg.org/css-pseudo-4/#selectordef-selection
    KRYS_NODISCARD Maybe<FragmentSelection> CollectFragmentSelection(const layout::InlineFragment &item,
                                                                     uint32 runLength, uint32 visibleStart,
                                                                     uint32 visibleEnd,
                                                                     const FragmentPaintScope &scope) noexcept
    {
      const auto &tree = *scope.Tree;
      if (!*scope.Selection)
      {
        return {};
      }
      // Generated text isn't selected.
      auto *node = FragmentTextNode(tree, *item.GeneratingBox);
      auto *element = node ? node->ParentElementInComposedTree() : nullptr;
      const auto *elementStyle = element ? element->ExistingComputedStyle() : nullptr;
      if (!elementStyle)
      {
        return {};
      }
      const auto &[start, end] = **scope.Selection;
      auto [from, to] = FragmentHighlightRangeInNode(start, end, *node);
      auto selectionStart = FragmentTextOffset(tree, item, from, runLength, visibleStart, visibleEnd);
      auto selectionEnd = FragmentTextOffset(tree, item, to, runLength, visibleStart, visibleEnd);
      if (selectionStart >= selectionEnd)
      {
        return {};
      }
      FragmentSelection selection {MarkedText(selectionStart, selectionEnd, MarkedText::Type::Selection)};
      // Unselectable text keeps its colours.
      if (css::used::UserSelect(*elementStyle) == css::computed::UserSelect::None)
      {
        return selection;
      }
      // FIXME: Text in a user agent shadow tree without a `::selection` of its own takes its host's, once
      // form controls are painted.
      selection.PseudoStyle =
        FragmentPseudoElementStyle(*element, css::PseudoElementRequest(css::PseudoElementType::Selection));
      auto &document = tree.GetDocument();
      auto options = document.StyleColorOptions(elementStyle);
      const auto &theme = RenderTheme::Singleton();
      auto focused = document.Selection().IsFocusedAndActive();
      auto colour = [&](css::PropertyId property)
      {
        if (!selection.PseudoStyle)
        {
          return focused ? theme.ActiveSelectionForegroundColor(options)
                         : theme.InactiveSelectionForegroundColor(options);
        }
        return selection.PseudoStyle->ColorResolvingCurrentColor(property);
      };
      selection.ForegroundColor = colour(css::PropertyId::Color);
      selection.EmphasisMarkColor = colour(css::PropertyId::TextEmphasisColor);
      auto background =
        selection.PseudoStyle
          ? selection.PseudoStyle->ColorResolvingCurrentColor(css::PropertyId::BackgroundColor)
          : Colour {};
      selection.BackgroundColor = background.IsValid()
                                    ? theme.TransformSelectionBackgroundColor(background, options)
                                  : focused ? theme.ActiveSelectionBackgroundColor(options)
                                            : theme.InactiveSelectionBackgroundColor(options);
      return selection;
    }

    /// @brief The custom highlights over @p item, a text fragment showing @p runLength code units, of which
    /// it paints those from @p visibleStart to @p visibleEnd, as the render tree's marked text collects them.
    /// @see https://drafts.csswg.org/css-highlight-api-1/
    KRYS_NODISCARD FragmentHighlights CollectFragmentHighlights(const layout::BoxTree &tree,
                                                                const layout::InlineFragment &item,
                                                                uint32 runLength, uint32 visibleStart,
                                                                uint32 visibleEnd) noexcept
    {
      FragmentHighlights highlights;
      auto &document = tree.GetDocument();
      auto *registry = document.HighlightRegistryIfExists();
      auto *node = FragmentTextNode(tree, *item.GeneratingBox);
      // The text's highlight pseudo-elements are its parent element's.
      auto *element = node ? node->ParentElementInComposedTree() : nullptr;
      const auto *elementStyle = element ? element->ExistingComputedStyle() : nullptr;
      if (!registry || !elementStyle)
      {
        return highlights;
      }
      auto clamped = [&](uint64 offset)
      {
        return FragmentTextOffset(tree, item, offset, runLength, visibleStart, visibleEnd);
      };
      for (const auto &name : registry->HighlightNames())
      {
        auto pseudoStyle = FragmentPseudoElementStyle(
          *element, css::PseudoElementRequest(css::PseudoElementType::Highlight, name));
        if (!pseudoStyle)
        {
          continue;
        }
        auto *highlight = registry->Get(name);
        auto hasText = false;
        for (const auto &highlightRange : highlight->HighlightRanges())
        {
          // One with no rendered content, or an invalid static range, is ignored; one in another tree, or
          // collapsed, covers none of the text.
          // @see https://drafts.csswg.org/css-highlight-api-1/#range-invalidation
          const auto &startPosition = highlightRange->StartPosition();
          const auto &endPosition = highlightRange->EndPosition();
          if (startPosition.IsNull() || endPosition.IsNull())
          {
            continue;
          }
          if (auto *staticRange = DynamicDowncast<dom::StaticRange>(highlightRange->Range());
              staticRange && !staticRange->IsValid())
          {
            continue;
          }
          auto [from, to] = FragmentHighlightRangeInNode(FragmentBoundaryPoint(startPosition),
                                                         FragmentBoundaryPoint(endPosition), *node);
          auto highlightStart = clamped(from);
          auto highlightEnd = clamped(to);
          if (highlightStart < highlightEnd)
          {
            // Subdividing them puts them in paint order: by priority, then by registration, so the most
            // recently registered of equal priority is on top.
            // @see https://drafts.csswg.org/css-highlight-api-1/#priorities
            highlights.Texts.emplace_back(highlightStart, highlightEnd, MarkedText::Type::Highlight, name,
                                          highlight->Priority());
            hasText = true;
          }
        }
        if (hasText)
        {
          highlights.HasDecoration |= !pseudoStyle->TextDecorationLineInEffect().IsNone();
          highlights.Styles.emplace_back(StringAtom(name), krys::move(pseudoStyle));
        }
      }
      return highlights;
    }

    /// @brief How far along the block axis a highlight's background reaches on @p line, one of
    /// @p fragment's: from its content's top to its bottom, its line-over edge out to the line next to it on
    /// that side, as the render tree's line selection has it; but not across a column break, which the
    /// render tree's columns leave out, painting only the lines in each.
    KRYS_NODISCARD Pair<LayoutUnit, LayoutUnit>
      FragmentLineHighlightExtent(const BoxFragment &fragment, const layout::LineFragment &line) noexcept
    {
      auto top = line.ContentTop;
      auto bottom = line.ContentBottom;
      auto index = static_cast<size_t>(&line - fragment.Lines.data());
      const layout::LineFragment *neighbour = nullptr;
      if (fragment.GeneratingBox->Style().GetWritingMode().IsLineInverted())
      {
        neighbour = index + 1 < fragment.Lines.size() && !fragment.Lines[index + 1].IsFirstAfterColumnBreak
                      ? &fragment.Lines[index + 1]
                      : nullptr;
      }
      else
      {
        neighbour = index && !line.IsFirstAfterColumnBreak ? &fragment.Lines[index - 1] : nullptr;
      }
      if (neighbour && neighbour->ContentTop < line.ContentTop)
      {
        top = neighbour->ContentBottom;
      }
      else if (neighbour)
      {
        bottom = neighbour->ContentTop;
      }
      return {top, bottom};
    }

    /// @brief Paints @p item, a text fragment on @p line of @p fragment, at @p rect, in a space where its
    /// line runs from left to right: its text with its shadows, strokes and emphasis marks, the underlines
    /// and overlines of its decorating boxes under it and its line-through over it, as the render tree's text
    /// box painter does; custom highlights' backgrounds behind it, from the top to the bottom of
    /// @p highlightBand, and it in their styles.
    /// @see https://drafts.csswg.org/css-text-decor-4/
    void PaintLineOrientedFragmentText(GraphicsContext &context, const BoxFragment &fragment,
                                       const layout::LineFragment &line, const layout::InlineFragment &item,
                                       const RectF &rect, const RectF &highlightBand,
                                       const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      const auto &style = item.Style();
      if (item.RenderedText.empty() || !IsFragmentVisible(style))
      {
        return;
      }
      const auto &textBox = static_cast<const layout::InlineTextBox &>(*item.GeneratingBox);
      // Text combined upright is drawn whole, in the font and compression that fit it in its em.
      auto isCombined = textBox.IsCombined();
      auto run = TextRun {
        .Text = isCombined ? utf8_stringview {textBox.Content()} : utf8_stringview {item.RenderedText},
        .Direction = item.Direction,
        .XPos = item.TextLogicalLeft,
        .Expansion = item.Expansion,
        .ExpansionBehavior = item.ExpansionBehavior,
        .TabSize =
          css::UsedTabSize(style.TabSize(), css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()),
                           style.UsedZoomForLength()),
        .CharacterScanForCodePath = !textBox.CanUseSimpleFontCodePath()};
      // Cut short by `text-overflow`, only its start shows, or its end if it runs the other way from its
      // line.
      auto paintedLength =
        static_cast<uint32>(std::min<size_t>(run.Length(), item.VisibleTextLength.value_or(run.Length())));
      auto paintedStart = item.VisibleTextIsAtEnd ? static_cast<uint32>(run.Length()) - paintedLength : 0u;
      const auto &font = style.GetFontCascade();
      auto basePaintStyle = FragmentTextPaintStyle(style, scope);
      auto noShadow = css::computed::TextShadow {css::keywords::None {}};
      const auto &baseShadow = scope.ForceBlackText ? noShadow : style.TextShadow();

      // The baseline is the font's ascent below the top, rounded as the render tree's text painter does:
      // along the block axis, or turned, along the line.
      auto textOriginFor = [&](const RectF &box)
      {
        auto ascent = std::round(style.MetricsOfPrimaryFont().Ascent);
        if (style.GetWritingMode().IsVertical())
        {
          return PointF(RoundToDevicePixel(LayoutUnit(box.X()), deviceScaleFactor), box.Y() + ascent);
        }
        return PointF(box.X(), RoundToDevicePixel(LayoutUnit(box.Y() + ascent), deviceScaleFactor));
      };

      // The decorations its decorating boxes give it: the root inline box (its block container's, or the
      // nearest element's above an anonymous one) and the inline boxes it's in.
      const auto &container = *fragment.GeneratingBox;
      // On the first formatted line, each box decorates it with its first-line style (`::first-line`).
      auto styleOf = [&](const layout::Box &box) -> const css::ComputedStyle &
      {
        return item.IsOnFirstLine ? box.FirstLineStyle() : box.Style();
      };
      auto decorations = style.TextDecorationLineInEffect();
      auto baseOwnStyles =
        FragmentDecorationStyles(textBox, decorations, item.IsOnFirstLine, scope.ForceBlackText);
      // Custom highlights, which a text clip leaves out.
      auto highlights = scope.ForceBlackText
                          ? FragmentHighlights {}
                          : CollectFragmentHighlights(*scope.Tree, item, static_cast<uint32>(run.Length()),
                                                      paintedStart, paintedStart + paintedLength);
      // The selection, which a text clip leaves out too.
      auto selection = scope.ForceBlackText
                         ? Maybe<FragmentSelection> {}
                         : CollectFragmentSelection(item, static_cast<uint32>(run.Length()), paintedStart,
                                                    paintedStart + paintedLength, scope);
      auto hasDecoration = !decorations.IsNone() || highlights.HasDecoration;
      const auto &parentBox = textBox.Parent();
      const auto *parent =
        parentBox.IsInlineBox() ? &static_cast<const layout::Box &>(parentBox) : &container;

      // A range of it, in its own style.
      auto paintMarkedText = [&](const StyledMarkedText &markedText)
      {
        auto rangeStart = markedText.StartOffset;
        auto rangeEnd = markedText.EndOffset;
        const auto &paintStyle = markedText.MarkedStyle.TextStyles;
        const auto &shadow = markedText.MarkedStyle.TextShadow;
        const auto &ownStyles = markedText.MarkedStyle.TextDecorationStyles;
        // Decorations span the range.
        auto decoratedRect = LayoutRect(rect);
        if (rangeStart || rangeEnd != run.Length())
        {
          font.AdjustSelectionRectForText(run, decoratedRect, rangeStart, rangeEnd);
        }
        auto snapped =
          SnapRectToDevicePixelsWithWritingDirection(decoratedRect, deviceScaleFactor, run.Ltr());
        TextDecorationPainter decorationPainter {context, font, shadow, false, style.GetWritingMode()};
        if (hasDecoration)
        {
          UpdateGraphicsContext(context, paintStyle);

          struct DecoratingBox
          {
            const layout::Box *Box;
            const css::ComputedStyle *Style;
            TextDecorationPainter::Styles Styles;
            PointF Location;
          };

          auto rootStyle = [&]() -> const css::ComputedStyle &
          {
            for (const auto *box = &container; !Is<layout::InitialContainingBlock>(*box);
                 box = &box->Parent())
            {
              if (!box->IsAnonymous())
              {
                return styleOf(*box);
              }
            }
            return styleOf(container);
          };
          auto isDecorating = [&](const layout::Box &box, const css::ComputedStyle &boxStyle)
          {
            using Flag = css::computed::TextDecorationLine::Flag;
            return box.IsAnchorBox() || box.IsFontBox()
                   || boxStyle.TextDecorationLine().ContainsAny({Flag::Underline, Flag::Overline})
                   || (&box == &container
                       && boxStyle.TextDecorationLineInEffect().ContainsAny(
                         {Flag::Underline, Flag::Overline}));
          };
          auto containerWidth = fragment.ContentBoxRect.Width();
          List<DecoratingBox> decoratingBoxes;
          if (parent == &container)
          {
            decoratingBoxes.push_back({&container, &rootStyle(), ownStyles, snapped.Location()});
          }
          else
          {
            auto parentTop = FragmentDecoratingBoxContentTop(*parent, container, line, containerWidth);
            for (const auto *box = parent;;)
            {
              auto isRoot = box == &container;
              const auto &boxStyle = isRoot ? rootStyle() : styleOf(*box);
              auto isParent = box == parent;
              auto computed = [&]
              {
                return FragmentDecorationStyles(*box, boxStyle.TextDecorationLineInEffect(),
                                                item.IsOnFirstLine, scope.ForceBlackText);
              };
              // Its parent takes the text's own decorations, if they differ from its.
              if (isDecorating(*box, boxStyle) || (isParent && !(ownStyles == computed())))
              {
                auto location = snapped.Location();
                if (isParent)
                {
                  location.Move(0.f, TextBoxEdgeAdjustmentForUnderline(styleOf(*box)));
                }
                else if (auto top = FragmentDecoratingBoxContentTop(*box, container, line, containerWidth);
                         top && parentTop)
                {
                  location.Move(0.f, *top - *parentTop + TextBoxEdgeAdjustmentForUnderline(styleOf(*parent)));
                }
                decoratingBoxes.push_back({box, &boxStyle, isParent ? ownStyles : computed(), location});
              }
              if (isRoot)
              {
                break;
              }
              const auto &next = box->Parent();
              box = next.IsInlineBox() ? &static_cast<const layout::Box &>(next) : &container;
            }
          }

          // The outermost's first.
          for (const auto &decorating : decoratingBoxes | std::views::reverse)
          {
            const auto &boxStyle = *decorating.Style;
            auto type = boxStyle.TextDecorationLineInEffect();
            type.AddOrReplaceIfNotNone(
              TextDecorationPainter::TextDecorationsInEffectForStyle(decorating.Styles));
            auto thickness =
              CeilToDevicePixel(boxStyle.TextDecorationThickness().Resolve(boxStyle), deviceScaleFactor);
            auto autoThickness = CeilToDevicePixel(
              css::computed::TextDecorationThickness {css::keywords::Auto {}}.Resolve(boxStyle),
              deviceScaleFactor);
            auto isRoot = decorating.Box == &container;
            auto contentHeight = 0.f;
            auto offsetFromBottomMost = 0.f;
            if (auto top = FragmentDecoratingBoxContentTop(*decorating.Box, container, line, containerWidth))
            {
              // The box's content box, and how far below it the lowest underlined content in it on the line
              // reaches, for underlines aligned as for `under`.
              auto it = std::ranges::find_if(line.Items, [&](const layout::InlineFragment &candidate)
                                             { return candidate.GeneratingBox.get() == decorating.Box; });
              auto borderBox = isRoot ? line.RootInlineBoxRect : it->Rect;
              auto zoom = boxStyle.UsedZoomForLength();
              auto bottomEdge = isRoot ? 0_lu
                                       : css::ToUsed<LayoutUnit>(boxStyle.BorderBottomWidth(), zoom)
                                           + css::ToUsedKeywordsAsZero<LayoutUnit>(boxStyle.PaddingBottom(),
                                                                                   containerWidth, zoom);
              contentHeight = (borderBox.MaxY() - bottomEdge).ToFloat() - *top;
              auto bottom = borderBox.MaxY().ToFloat();
              for (const auto &candidate : line.Items)
              {
                const auto &candidateBox = *candidate.GeneratingBox;
                if ((candidateBox.IsInlineBox() && !Is<layout::InlineTextBox>(candidateBox))
                    || candidateBox.IsOutOfFlowPositioned()
                    || !candidate.Style().TextDecorationLineInEffect().HasUnderline()
                    || (!isRoot && !IsInInlineBox(candidateBox, *decorating.Box)))
                {
                  continue;
                }
                if (Is<layout::InlineTextBox>(candidateBox)
                    || candidate.Style().TextDecorationSkipInk()
                         == css::computed::TextDecorationSkipInk::None)
                {
                  bottom = std::max(bottom, candidate.Rect.MaxY().ToFloat());
                }
              }
              offsetFromBottomMost = bottom - borderBox.MaxY().ToFloat();
            }
            auto underlineOffset = 0.f;
            if (type.HasUnderline())
            {
              underlineOffset =
                UnderlineOffsetForDecoratingBox(boxStyle, contentHeight, offsetFromBottomMost, isRoot)
                + (decorating.Styles.Underline.DecorationStyle == css::computed::TextDecorationStyle::Wavy
                     ? WavyOffsetFromDecoration()
                     : 0.f);
            }
            auto overlineOffset = 0.f;
            if (type.HasOverline())
            {
              overlineOffset =
                OverlineOffsetForDecoratingBox(boxStyle, contentHeight) + (autoThickness - thickness)
                - (decorating.Styles.Overline.DecorationStyle == css::computed::TextDecorationStyle::Wavy
                     ? WavyOffsetFromDecoration()
                     : 0.f);
            }
            auto ascent = std::round(boxStyle.MetricsOfPrimaryFont().Ascent);
            auto center = 2 * boxStyle.MetricsOfPrimaryFont().Ascent / 3 + autoThickness / 2 - thickness / 2;
            decorationPainter.PaintBackgroundDecorations(
              style, run,
              {textOriginFor(snapped),
               RoundPointToDevicePixels(LayoutPoint(decorating.Location), deviceScaleFactor, run.Ltr()),
               snapped.Width(), thickness, underlineOffset, overlineOffset, center, ascent + 2.f,
               GetWavyStrokeParameters(boxStyle.ComputedFontSize())},
              type, decorating.Styles);
          }
        }

        // The text, with its shadows, strokes and emphasis marks.
        {
          auto emphasisIsAbove = FragmentEmphasisMarkIsAbove(style);
          auto emphasisMark = emphasisIsAbove ? style.TextEmphasisStyle().MarkString() : StringAtom {};
          auto emphasisMarkOffset = 0.f;
          if (!emphasisMark.View().empty())
          {
            emphasisMarkOffset =
              *emphasisIsAbove
                ? -std::round(font.MetricsOfPrimaryFont().Ascent) - font.EmphasisMarkDescent(emphasisMark)
                : std::round(font.MetricsOfPrimaryFont().Descent) + font.EmphasisMarkAscent(emphasisMark);
          }
          if (isCombined)
          {
            // Upright, not turned with the line, centred in its box, as the render tree's text box painter
            // draws it.
            auto combined = CombineText(style, textBox.Content());
            auto combinedFont = FontCascade(FontCascadeDescription {combined.Description}, font);
            combinedFont.Update(ShareRefPtr(font.GetFontSelector()));
            auto combinedText = TextPainterCombinedText {combined.HorizontalScale, font};
            TextPainter textPainter {context,      combinedFont,       style,        paintStyle, shadow,
                                     emphasisMark, emphasisMarkOffset, &combinedText};
            GraphicsContextStateSaver stateSaver(context);
            context.ConcatTransform(Rotation(rect, RotationDirection::Counterclockwise));
            UpdateGraphicsContext(context, paintStyle);
            auto origin = CombinedTextOrigin(combined, rect);
            origin.SetX(RoundToDevicePixel(LayoutUnit(origin.X()), deviceScaleFactor));
            textPainter.PaintRange(run, rect, origin, rangeStart, rangeEnd);
          }
          else
          {
            TextPainter textPainter {context,           font, style, paintStyle, shadow, emphasisMark,
                                     emphasisMarkOffset};
            GraphicsContextStateSaver stateSaver(context, paintStyle.StrokeWidth > 0);
            UpdateGraphicsContext(context, paintStyle);
            textPainter.PaintRange(run, rect, textOriginFor(rect), rangeStart, rangeEnd);
          }
        }

        // The line-through its parent inline box gives it, over it.
        const auto &parentStyle = styleOf(*parent);
        auto foregroundType = parentStyle.TextDecorationLineInEffect();
        foregroundType.AddOrReplaceIfNotNone(
          TextDecorationPainter::TextDecorationsInEffectForStyle(ownStyles));
        if (hasDecoration && foregroundType.HasLineThrough())
        {
          auto thickness =
            CeilToDevicePixel(parentStyle.TextDecorationThickness().Resolve(parentStyle), deviceScaleFactor);
          auto autoThickness = CeilToDevicePixel(
            css::computed::TextDecorationThickness {css::keywords::Auto {}}.Resolve(parentStyle),
            deviceScaleFactor);
          auto center = 2 * parentStyle.MetricsOfPrimaryFont().Ascent / 3 + autoThickness / 2 - thickness / 2;
          decorationPainter.PaintForegroundDecorations(
            {snapped.Location(), snapped.Width(), thickness, center,
             GetWavyStrokeParameters(parentStyle.ComputedFontSize())},
            ownStyles);
        }
      };

      StyledMarkedText::Style baseStyle {{}, basePaintStyle, baseOwnStyles, baseShadow};
      auto resolve = [&](const MarkedText &markedText, const StyledMarkedText::Style &under)
      {
        auto resolved = under;
        if (const auto *pseudoStyle = markedText.MarkedType == MarkedText::Type::Highlight
                                        ? highlights.StyleOf(markedText.HighlightName)
                                        : nullptr)
        {
          StyledMarkedText::ApplyHighlightPseudoElementStyle(resolved, *pseudoStyle, {});
        }
        if (markedText.MarkedType == MarkedText::Type::Selection)
        {
          // As the render tree's selection paint style has it.
          auto &textStyles = resolved.TextStyles;
          if (selection->ForegroundColor.IsValid())
          {
            textStyles.FillColor = selection->ForegroundColor;
          }
          if (selection->EmphasisMarkColor.IsValid())
          {
            textStyles.EmphasisMarkColor = selection->EmphasisMarkColor;
          }
          if (const auto *pseudoStyle = selection->PseudoStyle.get())
          {
            textStyles.HasExplicitlySetFillColor = pseudoStyle->HasExplicitlySetColor();
            resolved.TextShadow = pseudoStyle->TextShadow();
            textStyles.StrokeWidth = css::used::StrokeWidth(
              *pseudoStyle, SizeI(scope.Viewport.Width().ToInt(), scope.Viewport.Height().ToInt()));
            textStyles.StrokeColor = css::used::StrokeColor(*pseudoStyle);
          }
          resolved.BackgroundColor = selection->BackgroundColor;
          if (textStyles.FillColor == resolved.BackgroundColor)
          {
            resolved.BackgroundColor = resolved.BackgroundColor.InvertedColourWithAlpha(1.0);
          }
        }
        return resolved;
      };

      // The highlights' and the selection's backgrounds, across the line's content and out to the line
      // before it.
      auto backgroundTexts = highlights.Texts;
      if (selection)
      {
        backgroundTexts.push_back(selection->Text);
      }
      if (!backgroundTexts.empty())
      {
        auto backgrounds = StyledMarkedText::CoalesceAdjacentWithEqualBackground(
          StyledMarkedText::SubdivideAndResolve(backgroundTexts, baseStyle, resolve));
        for (const auto &background : backgrounds)
        {
          auto backgroundRect =
            LayoutRect(LayoutUnit(rect.X()), LayoutUnit(rect.Y()) - LayoutUnit(rect.Y() - highlightBand.Y()),
                       LayoutUnit(rect.Width()), LayoutUnit(std::max(0.f, highlightBand.Height())));
          font.AdjustSelectionRectForText(run, backgroundRect, background.StartOffset, background.EndOffset);
          context.FillRect(SnapRectToDevicePixels(backgroundRect, deviceScaleFactor),
                           background.MarkedStyle.BackgroundColor);
        }
      }

      // The text, a range at a time in the style of what's over it.
      List<MarkedText> markedTexts {
        MarkedText(paintedStart, paintedStart + paintedLength, MarkedText::Type::Unmarked)};
      markedTexts.insert(markedTexts.end(), highlights.Texts.begin(), highlights.Texts.end());
      if (selection)
      {
        markedTexts.push_back(selection->Text);
      }
      auto styledMarkedTexts = StyledMarkedText::SubdivideAndResolve(markedTexts, baseStyle, resolve);
      for (const auto &markedText :
           hasDecoration ? StyledMarkedText::CoalesceAdjacentWithEqualDecorations(styledMarkedTexts)
                         : StyledMarkedText::CoalesceAdjacentWithEqualForeground(styledMarkedTexts))
      {
        paintMarkedText(markedText);
      }
    }

    /// @brief Paints @p item, a text fragment on @p line of @p fragment (which is at @p offset), at @p rect:
    /// its text with its shadows, strokes and emphasis marks, the underlines and overlines of its decorating
    /// boxes under it and its line-through over it, as the render tree's text box painter does.
    /// @see https://drafts.csswg.org/css-text-decor-4/
    void PaintDecoratedFragmentText(GraphicsContext &context, const BoxFragment &fragment,
                                    const layout::LineFragment &line, const layout::InlineFragment &item,
                                    const RectF &rect, const FragmentPaintScope &scope,
                                    float deviceScaleFactor) noexcept
    {
      auto writingMode = item.Style().GetWritingMode();
      // The band a highlight's background fills, along the block axis, in the space the text is painted in.
      auto [highlightTop, highlightBottom] = FragmentLineHighlightExtent(fragment, line);
      auto offset = SizeF(rect.X() - item.TextLeft, rect.Y() - item.TextTop);
      auto highlightBand =
        writingMode.IsHorizontal()
          ? RectF(item.Rect.X().ToFloat(), highlightTop.ToFloat(), item.Rect.Width().ToFloat(),
                  (highlightBottom - highlightTop).ToFloat())
          : RectF(highlightTop.ToFloat(), item.Rect.Y().ToFloat(), (highlightBottom - highlightTop).ToFloat(),
                  item.Rect.Height().ToFloat());
      highlightBand.Move(offset);
      if (writingMode.IsHorizontal())
      {
        PaintLineOrientedFragmentText(context, fragment, line, item, rect, highlightBand, scope,
                                      deviceScaleFactor);
        return;
      }
      // Vertical text is painted turned a quarter, its line mapped back into the turned space to run across.
      auto [paintRect, rotation] = TurnFragmentText(writingMode, rect, deviceScaleFactor);
      auto inverse = rotation.Inverse();
      if (!inverse)
      {
        return;
      }
      auto turned = [&](const LayoutRect &fragmentRect)
      {
        auto physical = RectF(fragmentRect);
        physical.Move(offset);
        return LayoutRect(inverse->MapRect(physical));
      };
      auto turnedLine = line;
      turnedLine.RootInlineBoxRect = turned(line.RootInlineBoxRect);
      for (auto &turnedItem : turnedLine.Items)
      {
        turnedItem.Rect = turned(turnedItem.Rect);
      }
      GraphicsContextStateSaver stateSaver(context);
      context.ConcatTransform(rotation);
      PaintLineOrientedFragmentText(context, fragment, turnedLine, item, paintRect,
                                    RectF(inverse->MapRect(highlightBand)), scope, deviceScaleFactor);
    }

    /// @brief The strip that the pieces of @p item's inline box, on the lines of @p fragment, make end to
    /// end, as if it weren't broken, placed so that @p item's is @p itemRect.
    /// @see https://drafts.csswg.org/css-break-4/#break-decoration
    KRYS_NODISCARD LayoutRect FragmentInlineStrip(const BoxFragment &fragment,
                                                  const layout::InlineFragment &item,
                                                  const LayoutRect &itemRect) noexcept
    {
      auto writingMode = item.GeneratingBox->Style().GetWritingMode();
      auto lengthOf = [&](const LayoutRect &rect)
      {
        return writingMode.IsHorizontal() ? rect.Width() : rect.Height();
      };
      auto before = 0_lu;
      auto total = 0_lu;
      auto seenItem = false;
      for (const auto &line : fragment.Lines)
      {
        // It has no piece on the line of a block inside it.
        if (line.HeldBlock)
        {
          continue;
        }
        for (const auto &other : line.Items)
        {
          if (other.GeneratingBox.get() != item.GeneratingBox.get())
          {
            continue;
          }
          seenItem |= &other == &item;
          before += seenItem ? 0_lu : lengthOf(other.Rect);
          total += lengthOf(other.Rect);
        }
      }
      // Its first piece is at its start, which is its right or bottom where the inline direction starts
      // there.
      if (writingMode.IsInlineFlipped())
      {
        before = total - before - lengthOf(itemRect);
      }
      return writingMode.IsHorizontal()
               ? LayoutRect(itemRect.X() - before, itemRect.Y(), total, itemRect.Height())
               : LayoutRect(itemRect.X(), itemRect.Y() - before, itemRect.Width(), total);
    }

    /// @brief Paints @p image (a border image or mask border) of @p item, a piece of a split inline box on
    /// @p fragment's lines at @p itemRect: one image over the strip its pieces make end to end, clipped to
    /// the piece, out to the image's outsets on its closed sides.
    template <typename TImage>
    void PaintInlineNinePieceStrip(GraphicsContext &context, const BoxFragment &fragment,
                                   const layout::InlineFragment &item, const LayoutRect &itemRect,
                                   const TImage &image, float deviceScaleFactor, bool asBorder) noexcept
    {
      const auto &style = item.Style();
      auto outsets = css::used::ImageOutsets(style, image);
      auto closedEdges = InlineFragmentClosedEdges(item);
      for (auto side : AllBoxSides)
      {
        if (!closedEdges.At(side))
        {
          outsets.SetAt(side, 0_lu);
        }
      }
      auto clipRect = itemRect;
      Expand(clipRect, outsets);
      GraphicsContextStateSaver stateSaver(context);
      context.Clip(RectF(clipRect));
      auto strip = FragmentInlineStrip(fragment, item, itemRect);
      if (asBorder)
      {
        BorderPainter(context, deviceScaleFactor).PaintBorder(strip, style);
        return;
      }
      if constexpr (SameType<TImage, css::computed::MaskBorder>)
      {
        BorderPainter(context, deviceScaleFactor).PaintNinePieceImage(strip, style, image);
      }
    }

    /// @brief The size that percentages of the margins and padding of inline boxes on @p fragment's lines are
    /// of: that of its content along its lines.
    KRYS_NODISCARD LayoutUnit FragmentInlineSize(const BoxFragment &fragment) noexcept
    {
      const auto &content = fragment.ContentBoxRect;
      return fragment.GeneratingBox->Style().GetWritingMode().IsHorizontal() ? content.Width()
                                                                             : content.Height();
    }

    /// @brief The used padding of an inline box with @p style on @p fragment's lines.
    KRYS_NODISCARD RectEdges<LayoutUnit> InlineBoxPadding(const css::ComputedStyle &style,
                                                          const BoxFragment &fragment) noexcept
    {
      auto zoom = style.UsedZoomForLength();
      auto basis = FragmentInlineSize(fragment);
      return {css::ToUsedKeywordsAsZero<LayoutUnit>(style.PaddingTop(), basis, zoom),
              css::ToUsedKeywordsAsZero<LayoutUnit>(style.PaddingRight(), basis, zoom),
              css::ToUsedKeywordsAsZero<LayoutUnit>(style.PaddingBottom(), basis, zoom),
              css::ToUsedKeywordsAsZero<LayoutUnit>(style.PaddingLeft(), basis, zoom)};
    }

    /// @brief Paints the background of @p item, a fragment of an inline box on @p fragment's lines (which is
    /// at @p offset) whose rectangle there is @p itemRect. Its images run along the strip its fragments make
    /// end to end, unless it's in one piece or `box-decoration-break: clone` repeats them in each.
    /// @see https://drafts.csswg.org/css-break-4/#break-decoration
    void PaintInlineBoxBackground(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                                  const layout::InlineFragment &item, const LayoutRect &itemRect,
                                  const FragmentPaintScope &scope, float deviceScaleFactor,
                                  bool carriesShadow, bool isMask = false) noexcept
    {
      const auto &style = item.Style();
      auto area = FragmentBackgroundArea {};
      area.LayersStyle = &style;
      area.BoxStyle = &style;
      area.Rect = itemRect;
      area.ImageRect = itemRect;
      area.Border = FragmentBorderWidths(style);
      area.Padding = InlineBoxPadding(style, fragment);
      area.ClosedEdges = InlineFragmentClosedEdges(item);
      area.TextFragment = &fragment;
      area.TextOffset = offset;
      area.TextInlineBox = item.GeneratingBox.get();
      area.CarriesShadow = carriesShadow;
      area.IsMask = isMask;
      area.Effects = isMask ? FragmentEffects(*item.GeneratingBox, scope) : nullptr;
      // Only images and rounded corners care where the other fragments are.
      auto hasImage = isMask ? css::HasImageInAnyLayer(style.MaskLayers())
                             : css::HasImageInAnyLayer(style.BackgroundLayers());
      auto inOnePiece =
        (item.IsFirstForBox && item.IsLastForBox) || (!hasImage && !css::computed::HasBorderRadius(style));
      GraphicsContextStateSaver stateSaver(context, !inOnePiece);
      if (!inOnePiece)
      {
        context.Clip(RectF(itemRect));
        if (style.BoxDecorationBreak() != css::computed::BoxDecorationBreak::Clone)
        {
          area.ImageRect = FragmentInlineStrip(fragment, item, itemRect);
        }
      }
      PaintFragmentBackground(context, area, scope, deviceScaleFactor);
    }

    void PaintBoxOutline(GraphicsContext &context, const BoxFragment &fragment, const LayoutRect &borderBox,
                         const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

    /// @brief Whether the render tree's renderer for @p box can be a leaf of the selection: text, a line
    /// break or a replaced box (list markers among them). (A word break opportunity is one too, but it's
    /// always beside text, which leaves the selection the same.)
    KRYS_NODISCARD bool CanBeFragmentSelectionLeaf(const layout::Box &box) noexcept
    {
      return Is<layout::InlineTextBox>(box) || box.IsLineBreakBox() || box.IsReplacedBox();
    }

    /// @brief The box after @p box in tree order past its descendants, or null.
    KRYS_NODISCARD const layout::Box *FragmentSelectionBoxAfterChildren(const layout::Box &box) noexcept
    {
      for (const auto *current = &box; !Is<layout::InitialContainingBlock>(*current);
           current = &current->Parent())
      {
        if (const auto *next = current->NextSibling())
        {
          return next;
        }
      }
      return nullptr;
    }

    /// @brief The box after @p box in tree order, or null.
    KRYS_NODISCARD const layout::Box *NextFragmentSelectionBox(const layout::Box &box) noexcept
    {
      if (const auto *element = DynamicDowncast<layout::ElementBox>(box); element && element->FirstChild())
      {
        return element->FirstChild();
      }
      return FragmentSelectionBoxAfterChildren(box);
    }

    /// @brief Whether @p box is a table (or inline table), which its captions and cells are in.
    KRYS_NODISCARD bool IsFragmentTable(const layout::Box &box) noexcept
    {
      auto display = box.Style().Display();
      return display == css::computed::Display::Table || display == css::computed::Display::InlineTable;
    }

    /// @brief Gives @p box @p state, and its containing blocks with it, as the render tree's renderers set
    /// their selection states: a box that isn't text keeps its state over being inside the selection, and
    /// becomes both its start and its end if it's both.
    void SetFragmentSelectionState(FragmentSelectionStates &states, const layout::Box &box,
                                   FragmentSelectionState state) noexcept
    {
      using enum FragmentSelectionState;
      auto &current = states.States[&box];
      if (Is<layout::InlineTextBox>(box))
      {
        current = state;
      }
      else
      {
        if (state == Inside && current != None)
        {
          return;
        }
        current = (state == Start && current == End) || (state == End && current == Start) ? Both : state;
      }
      // The render tree's table contains the cells and captions in it.
      const auto *containingBlock = &layout::FormattingContext::ContainingBlock(box);
      for (const auto *ancestor = &box.Parent(); ancestor != containingBlock; ancestor = &ancestor->Parent())
      {
        if (IsFragmentTable(*ancestor))
        {
          containingBlock = ancestor;
          break;
        }
      }
      if (!Is<layout::InitialContainingBlock>(*containingBlock))
      {
        SetFragmentSelectionState(states, *containingBlock, state);
      }
    }

    /// @brief The boxes the selection from @p start to @p end covers in @p tree, as the render tree's
    /// selection works them out from the renderers of its start and end nodes.
    KRYS_NODISCARD FragmentSelectionStates CollectFragmentSelectionStates(const layout::BoxTree &tree,
                                                                          const Position &start,
                                                                          const Position &end) noexcept
    {
      using enum FragmentSelectionState;
      FragmentSelectionStates states;
      // Each node's box; a text node's last, the rest of its text past a first letter.
      HashMap<const Node *, const layout::Box *> boxes;
      for (const layout::Box *box = &tree.Root(); box; box = NextFragmentSelectionBox(*box))
      {
        if (const auto *node = tree.GeneratingNode(*box))
        {
          if (auto [it, inserted] = boxes.try_emplace(node, box);
              !inserted && Is<layout::InlineTextBox>(*box))
          {
            it->second = box;
          }
        }
      }
      auto boxOf = [&](const Position &position) -> const layout::Box *
      {
        auto it = boxes.find(position.DeprecatedNode());
        return it != boxes.end() ? it->second : nullptr;
      };
      const auto *startBox = boxOf(start);
      const auto *endBox = boxOf(end);
      if (!startBox || !endBox)
      {
        return states;
      }
      states.StartOffset = static_cast<uint64>(std::max(0, start.DeprecatedEditingOffset()));
      states.EndOffset = static_cast<uint64>(std::max(0, end.DeprecatedEditingOffset()));
      states.StartEditableRoot = start.DeprecatedNode()->RootEditableElement();
      if (startBox == endBox)
      {
        SetFragmentSelectionState(states, *startBox, Both);
      }
      else
      {
        SetFragmentSelectionState(states, *startBox, Start);
        SetFragmentSelectionState(states, *endBox, End);
      }
      // The leaves between them, up to the end box's child at its offset or past it.
      const layout::Box *stop = nullptr;
      if (const auto *element = DynamicDowncast<layout::ElementBox>(*endBox))
      {
        stop = element->FirstChild();
        for (auto index = states.EndOffset; stop && index; --index)
        {
          stop = stop->NextSibling();
        }
      }
      if (!stop)
      {
        stop = FragmentSelectionBoxAfterChildren(*endBox);
      }
      for (const auto *box = startBox; box && box != stop; box = NextFragmentSelectionBox(*box))
      {
        // Generated text can't be selected.
        if (box != startBox && box != endBox && CanBeFragmentSelectionLeaf(*box)
            && (!Is<layout::InlineTextBox>(*box) || FragmentTextNode(tree, *box)))
        {
          SetFragmentSelectionState(states, *box, Inside);
        }
      }
      return states;
    }

    /// @brief The box establishing the block formatting context @p box is in.
    KRYS_NODISCARD const layout::Box &FragmentFormattingContextRoot(const layout::Box &box) noexcept
    {
      const auto *ancestor = &box.Parent();
      while (!Is<layout::InitialContainingBlock>(*ancestor) && !ancestor->EstablishesBlockFormattingContext())
      {
        ancestor = &ancestor->Parent();
      }
      return *ancestor;
    }

    /// @brief Records where the fragments under @p fragment, which is at @p offset, are, and the floats in
    /// each block formatting context, for filling the selection's gaps beside them.
    void CollectFragmentSelectionGeometry(FragmentSelectionStates &states, const BoxFragment &fragment,
                                          LayoutPoint offset) noexcept
    {
      states.Offsets.insert_or_assign(fragment.GeneratingBox.get(), offset);
      for (const auto &child : fragment.Children)
      {
        auto childOffset = offset;
        childOffset.MoveBy(child.BorderBoxRect.Location());
        const auto &box = *child.GeneratingBox;
        if (box.IsFloatingPositioned())
        {
          auto marginBox = LayoutRect(childOffset, child.BorderBoxRect.Size());
          Expand(marginBox, child.Margin);
          states.Floats[&FragmentFormattingContextRoot(box)].emplace_back(
            marginBox, box.Style().Floating() == css::computed::Float::Left);
        }
        CollectFragmentSelectionGeometry(states, child, childOffset);
      }
    }

    /// @brief The selection's state for @p item, a leaf on a line: its box's, or for text how far the
    /// selection covers the part of its box's text it shows.
    KRYS_NODISCARD FragmentSelectionState FragmentItemSelectionState(const layout::InlineFragment &item,
                                                                     const FragmentPaintScope &scope) noexcept
    {
      using enum FragmentSelectionState;
      const auto &states = *scope.SelectionStates;
      const auto &box = *item.GeneratingBox;
      auto state = states.Of(box);
      if (!Is<layout::InlineTextBox>(box) || state == None || state == Inside)
      {
        return state;
      }
      auto start = item.TextStart + scope.Tree->TextOffset(box);
      auto end = item.TextEnd + scope.Tree->TextOffset(box);
      auto containsStart = state != End && states.StartOffset >= start && states.StartOffset < end;
      auto containsEnd = state != Start && states.EndOffset > start && states.EndOffset <= end;
      if (containsStart && containsEnd)
      {
        return Both;
      }
      if (containsStart)
      {
        return Start;
      }
      if (containsEnd)
      {
        return End;
      }
      if ((state == End || states.StartOffset < start) && (state == Start || states.EndOffset > end))
      {
        return Inside;
      }
      return None;
    }

    /// @brief Whether @p item is a leaf on its line: text, a line break or an atomic inline-level box.
    KRYS_NODISCARD bool IsFragmentLineLeaf(const layout::InlineFragment &item) noexcept
    {
      const auto &box = *item.GeneratingBox;
      return CanBeFragmentSelectionLeaf(box) || box.IsAtomicInlineBox();
    }

    /// @brief The selection's state for @p line of @p fragment, from its leaves', as the render tree's line
    /// selection works it out.
    KRYS_NODISCARD FragmentSelectionState FragmentLineSelectionState(const BoxFragment &fragment,
                                                                     const layout::LineFragment &line,
                                                                     const FragmentPaintScope &scope) noexcept
    {
      using enum FragmentSelectionState;
      if (scope.SelectionStates->Of(*fragment.GeneratingBox) == None)
      {
        return None;
      }
      auto lineState = None;
      for (const auto &item : line.Items)
      {
        if (!IsFragmentLineLeaf(item))
        {
          continue;
        }
        auto itemState = FragmentItemSelectionState(item, scope);
        if (lineState == None)
        {
          lineState = itemState;
        }
        else if (lineState == Start)
        {
          if (itemState == End || itemState == None)
          {
            lineState = Both;
          }
        }
        else if (lineState == Inside)
        {
          if (itemState == Start || itemState == End)
          {
            lineState = itemState;
          }
          else if (itemState == None)
          {
            lineState = End;
          }
        }
        if (lineState == Both)
        {
          break;
        }
      }
      return lineState;
    }

    /// @brief The selection's background colour for @p box, as the render tree's renderers give it: none if
    /// it can't be selected, else that of `::selection` on it (or the element it's in, if it's anonymous),
    /// or the theme's.
    KRYS_NODISCARD Colour FragmentSelectionBackgroundColour(const layout::Box &box,
                                                            const FragmentPaintScope &scope) noexcept
    {
      if (css::used::UserSelect(box.Style()) == css::computed::UserSelect::None)
      {
        return {};
      }
      auto &document = scope.Tree->GetDocument();
      auto options = document.StyleColorOptions(&box.Style());
      const auto &theme = RenderTheme::Singleton();
      Element *element = nullptr;
      for (const auto *current = &box; !element && !Is<layout::InitialContainingBlock>(*current);
           current = &current->Parent())
      {
        element = scope.Tree->GeneratingElement(*current);
      }
      if (auto pseudoStyle =
            element ? FragmentPseudoElementStyle(*element,
                                                 css::PseudoElementRequest(css::PseudoElementType::Selection))
                    : nullptr)
      {
        if (auto background = pseudoStyle->ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
            background.IsValid())
        {
          return theme.TransformSelectionBackgroundColor(background, options);
        }
      }
      return document.Selection().IsFocusedAndActive() ? theme.ActiveSelectionBackgroundColor(options)
                                                       : theme.InactiveSelectionBackgroundColor(options);
    }

    /// @brief Whether a replaced box in @p state is selected, as the render tree's replaced renderers have
    /// it: inside the selection, or where it starts before it or ends after it. (A selection ending in one
    /// always ends after it: one ending before it ends in what's before it instead.)
    KRYS_NODISCARD bool IsFragmentReplacedSelected(FragmentSelectionState state,
                                                   const FragmentPaintScope &scope) noexcept
    {
      using enum FragmentSelectionState;
      if (state == None || state == Inside || state == End)
      {
        return state != None;
      }
      return !scope.SelectionStates->StartOffset;
    }

    /// @brief Whether @p style masks its box: with an image in a mask layer, or a mask border.
    /// @see https://drafts.csswg.org/css-masking-1/#masking
    KRYS_NODISCARD bool HasFragmentMask(const css::ComputedStyle &style) noexcept
    {
      return css::HasImageInAnyLayer(style.MaskLayers()) || style.MaskBorderSource().TryStyleImage();
    }

    /// @brief Whether the selection covers the ellipsis on @p line: whether its rightmost leaf
    /// is selected text cut short where the selection covers, as the render tree's line box has it.
    KRYS_NODISCARD bool IsFragmentEllipsisSelected(const layout::LineFragment &line,
                                                   const FragmentPaintScope &scope) noexcept
    {
      if (!scope.SelectionStates)
      {
        return false;
      }
      // The items are in visual order.
      const layout::InlineFragment *rightmost = nullptr;
      for (const auto &item : line.Items)
      {
        if (IsFragmentLineLeaf(item))
        {
          rightmost = &item;
        }
      }
      if (!rightmost || !Is<layout::InlineTextBox>(*rightmost->GeneratingBox) || !rightmost->VisibleTextLength
          || FragmentItemSelectionState(*rightmost, scope) == FragmentSelectionState::None)
      {
        return false;
      }
      // Where the selection starts and ends in its text, against where it was cut short.
      const auto &item = *rightmost;
      auto boxStart = scope.Tree->TextOffset(*item.GeneratingBox);
      auto inItem = [&](uint64 offset)
      {
        auto inContent = offset > boxStart ? offset - boxStart : 0;
        return std::clamp<uint64>(inContent, item.TextStart, item.TextEnd) - item.TextStart;
      };
      // Each clamped to what shows, as the render tree clamps them to a truncated text box.
      auto length = item.TextEnd - item.TextStart;
      auto truncation = *item.VisibleTextLength;
      auto clamp = [&](uint64 offset) -> uint64
      {
        if (!truncation)
        {
          return offset;
        }
        return item.VisibleTextIsAtEnd ? std::max<uint64>(offset, length - truncation)
                                       : std::min<uint64>(offset, truncation);
      };
      const auto &states = *scope.SelectionStates;
      auto state = states.Of(*item.GeneratingBox);
      auto selectionStart =
        clamp(state == FragmentSelectionState::Start || state == FragmentSelectionState::Both
                ? inItem(states.StartOffset)
                : 0);
      auto selectionEnd = clamp(state == FragmentSelectionState::End || state == FragmentSelectionState::Both
                                  ? inItem(states.EndOffset)
                                  : length);
      return selectionStart <= truncation && selectionEnd >= truncation;
    }

    /// @brief Paints the ellipsis `text-overflow` put at the end of @p line, of @p fragment (which is at
    /// @p offset), in the line's style, with its first text shadow, over the selection's background where the
    /// selection covers it, as the render tree's ellipsis painter does.
    void PaintFragmentEllipsis(GraphicsContext &context, const BoxFragment &fragment,
                               const layout::LineFragment &line, LayoutPoint offset,
                               const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      const auto &container = *fragment.GeneratingBox;
      const auto &style = &line == &fragment.Lines.front() ? container.FirstLineStyle() : container.Style();
      auto textColour = style.ColorResolvingCurrentColor(css::PropertyId::Color);
      auto run = TextRun {.Text = utf8_stringview(line.EllipsisText)};
      // The selection's background, across the line's highlight band, in its formatting context root's
      // selection colour (inverted where it's the text's).
      if (IsFragmentEllipsisSelected(line, scope))
      {
        if (auto background = FragmentSelectionBackgroundColour(container, scope); background.IsVisible())
        {
          if (background == textColour)
          {
            background = background.InvertedColourWithAlpha(1.0);
          }
          auto [top, bottom] = FragmentLineHighlightExtent(fragment, line);
          auto selectionRect = *line.EllipsisRect;
          if (style.GetWritingMode().IsHorizontal())
          {
            selectionRect.SetY(top);
            selectionRect.SetHeight(bottom - top);
          }
          else
          {
            selectionRect.SetX(top);
            selectionRect.SetWidth(bottom - top);
          }
          selectionRect.MoveBy(offset);
          context.FillRect(
            SnapRectToDevicePixelsWithWritingDirection(selectionRect, deviceScaleFactor, run.Ltr()),
            background);
        }
      }
      GraphicsContextStateSaver stateSaver(context);
      context.SetFillColor(textColour);
      if (const auto &shadows = style.TextShadow(); !shadows.IsNone())
      {
        const auto &zoom = style.UsedZoomForLength();
        const auto &shadow = shadows[0];
        auto blur = shadow.Blur.ResolveZoom(zoom);
        context.SetDropShadow(
          {.Offset = SizeF(LayoutSize(LayoutUnit(shadow.Location->x().ResolveZoom(zoom)),
                                      LayoutUnit(shadow.Location->y().ResolveZoom(zoom)))),
           .BlurRadius = {blur, blur},
           .Colour = style.ColorResolvingCurrentColor(shadow.Color).ToColourTypeLossy<SRGBA<uint8>>()});
      }
      auto rect = *line.EllipsisRect;
      rect.MoveBy(offset);
      // From a whole ascent, its baseline snapped along the block axis.
      auto origin = PointF(rect.Location());
      origin.Move(0.f, LayoutUnit(style.MetricsOfPrimaryFont().RoundedAscent()).ToFloat());
      if (style.GetWritingMode().IsHorizontal())
      {
        origin.SetY(RoundToDevicePixel(LayoutUnit(origin.Y()), deviceScaleFactor));
      }
      else
      {
        origin.SetX(RoundToDevicePixel(LayoutUnit(origin.X()), deviceScaleFactor));
      }
      context.DrawBidiText(style.GetFontCascade(), run, origin);
    }

    /// @brief Whether @p box is a selection root, which fills the gaps in the selection inside it, as the
    /// render tree's blocks are: the root element and the body, and the boxes that clip, are positioned,
    /// float, are table cells, inline-blocks, transformed or masked, change the writing mode or span
    /// columns, or are the root editable element the selection starts in; never a pseudo-element's or a
    /// table. (The render tree's flex and grid items are too, but fill no gaps.)
    KRYS_NODISCARD bool IsFragmentSelectionRoot(const layout::Box &box,
                                                const FragmentPaintScope &scope) noexcept
    {
      const auto *element = scope.Tree->GeneratingElement(box);
      if (Is<PseudoElement>(element) || IsFragmentTable(box))
      {
        return false;
      }
      const auto &style = box.Style();
      return box.IsDocumentBox() || box.IsBodyBox() || box.ClipsOverflow() || box.IsPositioned()
             || box.IsFloatingPositioned() || box.IsTableCell()
             || (box.IsAtomicInlineBox() && !box.IsReplacedBox()) || css::computed::AffectsTransform(style)
             || HasFragmentMask(style)
             || box.Parent().Style().ComputedWritingMode() != style.ComputedWritingMode()
             || style.ColumnSpan() == css::computed::ColumnSpan::All
             || (element && element == scope.SelectionStates->StartEditableRoot);
    }

    /// @brief Whether @p box fills the gaps in the selection inside it: a visible selection root the
    /// selection is in.
    KRYS_NODISCARD bool PaintsFragmentSelectionGaps(const layout::Box &box,
                                                    const FragmentPaintScope &scope) noexcept
    {
      return scope.SelectionStates->Of(box) != FragmentSelectionState::None && IsFragmentVisible(box.Style())
             && IsFragmentSelectionRoot(box, scope);
    }

    /// @brief A block whose part of the selection's gaps is being filled: a selection root, or a block in it
    /// that isn't one, with the block containing it.
    struct FragmentSelectionGapBlock
    {
      const BoxFragment *Fragment;
      /// @brief Where its border box is, from the selection root's, in the root's logical coordinates.
      LayoutSize OffsetFromRoot;
      const FragmentSelectionGapBlock *Parent;
    };

    /// @brief Fills the gaps in the selection inside a selection root, as the render tree's blocks fill
    /// them: between its lines and blocks, and on either side of them, out to the root's content box or the
    /// floats in the way, and between selected boxes on a line; all but over the floats and positioned boxes
    /// in its blocks. It works in the root's logical coordinates, as the render tree does: x along its lines
    /// from their physical left (or top), y along its blocks from their start.
    class FragmentSelectionGapPainter
    {
    private:
      using State = FragmentSelectionState;

      GraphicsContext &_context;
      LayoutPoint _rootOffset;
      const FragmentPaintScope &_scope;
      float _deviceScaleFactor;
      WritingMode _writingMode;
      LayoutSize _rootSize;
      /// @brief The floats in the root's block formatting context: their margin boxes, from the root's border
      /// box, logically, and whether they float to the line-left.
      List<Pair<LayoutRect, bool>> _floats;
      LayoutUnit _lastTop;
      LayoutUnit _lastLeft;
      LayoutUnit _lastRight;

    public:
      FragmentSelectionGapPainter(GraphicsContext &context, LayoutPoint rootOffset,
                                  const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
          : _context(context), _rootOffset(rootOffset), _scope(scope), _deviceScaleFactor(deviceScaleFactor)
      {
      }

      void Paint(const BoxFragment &root) noexcept
      {
        _writingMode = root.GeneratingBox->Style().GetWritingMode();
        _rootSize = root.BorderBoxRect.Size();
        CollectFloats(root);
        auto block = FragmentSelectionGapBlock {&root, {}, nullptr};
        _lastTop = 0_lu;
        _lastLeft = LeftOffset(block, 0_lu);
        _lastRight = RightOffset(block, 0_lu);
        GraphicsContextStateSaver stateSaver(_context);
        Gaps(block);
      }

    private:
      /// @brief @p rect, physical in a box @p size large, in the box's logical coordinates.
      KRYS_NODISCARD LayoutRect ToLogical(const LayoutRect &rect, LayoutSize size) const noexcept
      {
        if (_writingMode.IsHorizontal())
        {
          return rect;
        }
        return {rect.Y(), _writingMode.IsBlockFlipped() ? size.Width() - rect.MaxX() : rect.X(),
                rect.Height(), rect.Width()};
      }

      /// @brief @p rect, in the root's logical coordinates, in its physical ones.
      KRYS_NODISCARD LayoutRect ToPhysical(const LayoutRect &rect) const noexcept
      {
        if (_writingMode.IsHorizontal())
        {
          return rect;
        }
        return {_writingMode.IsBlockFlipped() ? _rootSize.Width() - rect.MaxY() : rect.Y(), rect.X(),
                rect.Height(), rect.Width()};
      }

      /// @brief @p block's border box size, logically.
      KRYS_NODISCARD LayoutSize LogicalSize(const BoxFragment &fragment) const noexcept
      {
        auto size = fragment.BorderBoxRect.Size();
        return _writingMode.IsHorizontal() ? size : size.TransposedSize();
      }

      /// @brief @p child's border box, from @p parent's, logically.
      KRYS_NODISCARD LayoutRect LogicalRect(const BoxFragment &parent, const LayoutRect &child) const noexcept
      {
        return ToLogical(child, parent.BorderBoxRect.Size());
      }

      KRYS_NODISCARD LayoutRect LogicalContentBox(const BoxFragment &fragment) const noexcept
      {
        return LogicalRect(fragment, fragment.ContentBoxRect);
      }

      /// @brief Where @p line of @p fragment starts and ends its selection along the block axis, logically.
      KRYS_NODISCARD Pair<LayoutUnit, LayoutUnit> LineExtent(const BoxFragment &fragment,
                                                             const layout::LineFragment &line) const noexcept
      {
        auto [top, bottom] = FragmentLineHighlightExtent(fragment, line);
        if (!_writingMode.IsHorizontal() && _writingMode.IsBlockFlipped())
        {
          auto width = fragment.BorderBoxRect.Width();
          return {width - bottom, width - top};
        }
        return {top, bottom};
      }

      /// @brief Gathers the floats in the root's block formatting context, from the root's border box.
      void CollectFloats(const BoxFragment &root) noexcept
      {
        const auto &states = *_scope.SelectionStates;
        const auto &box = *root.GeneratingBox;
        auto it = states.Floats.find(
          box.EstablishesBlockFormattingContext() ? &box : &FragmentFormattingContextRoot(box));
        auto offset = states.Offsets.find(&box);
        if (it == states.Floats.end() || offset == states.Offsets.end())
        {
          return;
        }
        for (const auto &[marginBox, floatsLeft] : it->second)
        {
          auto rect = marginBox;
          rect.MoveBy(-offset->second);
          _floats.emplace_back(ToLogical(rect, _rootSize), floatsLeft);
        }
      }

      /// @brief The line-left end of @p block's lines at @p position, from its border box: its content box's,
      /// or the line-right edge of the floats in the way.
      KRYS_NODISCARD LayoutUnit LineLeft(const FragmentSelectionGapBlock &block,
                                         LayoutUnit position) const noexcept
      {
        auto left = LogicalContentBox(*block.Fragment).X();
        auto rootPosition = position + block.OffsetFromRoot.Height();
        for (const auto &[marginBox, floatsLeft] : _floats)
        {
          if (floatsLeft && marginBox.Y() <= rootPosition && rootPosition < marginBox.MaxY())
          {
            left = std::max(left, marginBox.MaxX() - block.OffsetFromRoot.Width());
          }
        }
        return left;
      }

      KRYS_NODISCARD LayoutUnit LineRight(const FragmentSelectionGapBlock &block,
                                          LayoutUnit position) const noexcept
      {
        auto right = LogicalContentBox(*block.Fragment).MaxX();
        auto rootPosition = position + block.OffsetFromRoot.Height();
        for (const auto &[marginBox, floatsLeft] : _floats)
        {
          if (!floatsLeft && marginBox.Y() <= rootPosition && rootPosition < marginBox.MaxY())
          {
            right = std::min(right, marginBox.X() - block.OffsetFromRoot.Width());
          }
        }
        return right;
      }

      /// @brief How far left the selection reaches at @p position in @p block, from the root's border box:
      /// past its content box out to the root's, unless a float is in the way.
      KRYS_NODISCARD LayoutUnit LeftOffset(const FragmentSelectionGapBlock &block,
                                           LayoutUnit position) const noexcept
      {
        auto left = LineLeft(block, position);
        if (left == LogicalContentBox(*block.Fragment).X() && block.Parent)
        {
          return LeftOffset(*block.Parent,
                            position + block.OffsetFromRoot.Height() - block.Parent->OffsetFromRoot.Height());
        }
        return left + block.OffsetFromRoot.Width();
      }

      KRYS_NODISCARD LayoutUnit RightOffset(const FragmentSelectionGapBlock &block,
                                            LayoutUnit position) const noexcept
      {
        auto right = LineRight(block, position);
        if (right == LogicalContentBox(*block.Fragment).MaxX() && block.Parent)
        {
          return RightOffset(*block.Parent, position + block.OffsetFromRoot.Height()
                                              - block.Parent->OffsetFromRoot.Height());
        }
        return right + block.OffsetFromRoot.Width();
      }

      void Fill(const LayoutRect &rect, const Colour &colour, bool snap = true) noexcept
      {
        auto physical = ToPhysical(rect);
        physical.MoveBy(_rootOffset);
        _context.FillRect(snap ? SnapRectToDevicePixels(physical, _deviceScaleFactor) : RectF(physical),
                          colour);
      }

      KRYS_NODISCARD Colour ColourOf(const layout::Box &box) const noexcept
      {
        return FragmentSelectionBackgroundColour(box, _scope);
      }

      void Gaps(const FragmentSelectionGapBlock &block) noexcept
      {
        const auto &fragment = *block.Fragment;
        const auto &box = *fragment.GeneratingBox;
        // The floats and positioned boxes in it aren't painted over.
        for (const auto &child : fragment.Children)
        {
          if (child.GeneratingBox->IsFloatingOrOutOfFlowPositioned())
          {
            auto logical = LogicalRect(fragment, child.BorderBoxRect);
            logical.Move(block.OffsetFromRoot);
            auto rect = ToPhysical(logical);
            rect.MoveBy(_rootOffset);
            _context.ClipOut(RectF(SnappedRectI(rect)));
          }
        }
        if (!box.IsBlockContainer() || box.IsFlexItem() || box.IsGridItem())
        {
          return;
        }
        auto height = LogicalSize(fragment).Height();
        // Nor in transformed boxes, spanners or multi-column containers, which the render tree leaves
        // whole (its flow threads are selection roots that fill none).
        if (css::computed::AffectsTransform(box.Style())
            || box.Style().ColumnSpan() == css::computed::ColumnSpan::All || !fragment.ColumnSets.empty())
        {
          _lastTop = block.OffsetFromRoot.Height() + height;
          _lastLeft = LeftOffset(block, height);
          _lastRight = RightOffset(block, height);
          return;
        }
        // A block with no block-level children has inline content, if none.
        auto hasBlocks = std::ranges::any_of(fragment.Children, [](const BoxFragment &child)
                                             { return child.GeneratingBox->IsBlockLevelBox(); });
        if (!fragment.Lines.empty() || !hasBlocks)
        {
          InlineGaps(block);
        }
        else
        {
          BlockGaps(block);
        }
        // Down to its bottom, if the selection goes on past it.
        auto state = _scope.SelectionStates->Of(box);
        if (!block.Parent && state != State::Both && state != State::End)
        {
          BlockGap(block, height);
        }
      }

      void BlockGap(const FragmentSelectionGapBlock &block, LayoutUnit bottom) noexcept
      {
        auto top = _lastTop;
        auto height = block.OffsetFromRoot.Height() + bottom - top;
        if (height <= 0)
        {
          return;
        }
        auto left = std::max(_lastLeft, LeftOffset(block, bottom));
        auto right = std::min(_lastRight, RightOffset(block, bottom));
        if (right - left <= 0)
        {
          return;
        }
        Fill(LayoutRect(left, top, right - left, height), ColourOf(*block.Fragment->GeneratingBox));
      }

      void LeftGap(const FragmentSelectionGapBlock &block, const layout::Box &selected,
                   LayoutUnit logicalLeft, LayoutUnit top, LayoutUnit height) noexcept
      {
        auto left = std::max(LeftOffset(block, top), LeftOffset(block, top + height));
        auto right = std::min(block.OffsetFromRoot.Width() + logicalLeft,
                              std::min(RightOffset(block, top), RightOffset(block, top + height)));
        if (right - left <= 0)
        {
          return;
        }
        Fill(LayoutRect(left, block.OffsetFromRoot.Height() + top, right - left, height), ColourOf(selected));
      }

      void RightGap(const FragmentSelectionGapBlock &block, const layout::Box &selected,
                    LayoutUnit logicalRight, LayoutUnit top, LayoutUnit height) noexcept
      {
        auto left = std::max(block.OffsetFromRoot.Width() + logicalRight,
                             std::max(LeftOffset(block, top), LeftOffset(block, top + height)));
        auto right = std::min(RightOffset(block, top), RightOffset(block, top + height));
        if (right - left <= 0)
        {
          return;
        }
        Fill(LayoutRect(left, block.OffsetFromRoot.Height() + top, right - left, height), ColourOf(selected));
      }

      /// @brief Which sides of something in @p state in @p block the selection fills: its left and its right.
      KRYS_NODISCARD Pair<bool, bool> GapSides(const FragmentSelectionGapBlock &block,
                                               State state) const noexcept
      {
        auto ltr = block.Fragment->GeneratingBox->Style().GetWritingMode().IsLogicalLeftInlineStart();
        return {state == State::Inside || (state == State::End && ltr) || (state == State::Start && !ltr),
                state == State::Inside || (state == State::Start && ltr) || (state == State::End && !ltr)};
      }

      void InlineGaps(const FragmentSelectionGapBlock &block) noexcept
      {
        const auto &fragment = *block.Fragment;
        auto state = _scope.SelectionStates->Of(*fragment.GeneratingBox);
        auto containsStart = state == State::Start || state == State::Both;
        // With no lines, the selection goes on from its bottom.
        if (fragment.Lines.empty())
        {
          if (containsStart)
          {
            auto height = LogicalSize(fragment).Height();
            _lastTop = block.OffsetFromRoot.Height() + height;
            _lastLeft = LeftOffset(block, height);
            _lastRight = RightOffset(block, height);
          }
          return;
        }
        const layout::LineFragment *lastSelectedLine = nullptr;
        auto line = fragment.Lines.begin();
        for (; line != fragment.Lines.end()
               && FragmentLineSelectionState(fragment, *line, _scope) == State::None;
             ++line)
        {
        }
        for (; line != fragment.Lines.end(); ++line)
        {
          auto lineState = FragmentLineSelectionState(fragment, *line, _scope);
          if (lineState == State::None)
          {
            break;
          }
          auto [top, bottom] = LineExtent(fragment, *line);
          auto height = std::max(0_lu, bottom - top);
          if (!containsStart && !lastSelectedLine && state != State::Start && state != State::Both)
          {
            BlockGap(block, top);
          }
          LineGaps(block, *line, lineState, top, height);
          lastSelectedLine = &*line;
        }
        if (containsStart && !lastSelectedLine)
        {
          lastSelectedLine = &fragment.Lines.back();
        }
        if (lastSelectedLine && state != State::End && state != State::Both)
        {
          auto bottom = LineExtent(fragment, *lastSelectedLine).second;
          _lastTop = block.OffsetFromRoot.Height() + bottom;
          _lastLeft = LeftOffset(block, bottom);
          _lastRight = RightOffset(block, bottom);
        }
      }

      void LineGaps(const FragmentSelectionGapBlock &block, const layout::LineFragment &line, State lineState,
                    LayoutUnit top, LayoutUnit height) noexcept
      {
        const layout::InlineFragment *first = nullptr;
        const layout::InlineFragment *last = nullptr;
        for (const auto &item : line.Items)
        {
          if (IsFragmentLineLeaf(item) && FragmentItemSelectionState(item, _scope) != State::None)
          {
            first = first ? first : &item;
            last = &item;
          }
        }
        auto [leftGap, rightGap] = GapSides(block, lineState);
        if (leftGap && first)
        {
          LeftGap(block, first->GeneratingBox->Parent(), LayoutUnit(first->LineLeft), top, height);
        }
        if (rightGap && last)
        {
          RightGap(block, last->GeneratingBox->Parent(), LayoutUnit(last->LineRight), top, height);
        }
        // Between the selected boxes on it, which bidi reordering can leave apart.
        if (!first || first == last)
        {
          return;
        }
        auto lastLeft = LayoutUnit(first->LineRight);
        auto previousSelected = true;
        for (const auto *item = first; item != last + 1; ++item)
        {
          if (!IsFragmentLineLeaf(*item))
          {
            continue;
          }
          auto selected = FragmentItemSelectionState(*item, _scope) != State::None;
          if (selected)
          {
            auto gap = LayoutRect(lastLeft, top, LayoutUnit(item->LineLeft - lastLeft.ToFloat()), height);
            gap.Move(block.OffsetFromRoot);
            const auto &parent = item->GeneratingBox->Parent();
            if (previousSelected && gap.Width() > 0 && gap.Height() > 0 && IsFragmentVisible(parent.Style()))
            {
              Fill(gap, ColourOf(parent), false);
            }
            lastLeft = LayoutUnit(item->LineRight);
          }
          previousSelected = selected;
        }
      }

      void BlockGaps(const FragmentSelectionGapBlock &block) noexcept
      {
        const auto &fragment = *block.Fragment;
        auto child = fragment.Children.begin();
        for (; child != fragment.Children.end()
               && _scope.SelectionStates->Of(*child->GeneratingBox) == State::None;
             ++child)
        {
        }
        for (auto sawEnd = false; child != fragment.Children.end() && !sawEnd; ++child)
        {
          const auto &box = *child->GeneratingBox;
          auto childState = _scope.SelectionStates->Of(box);
          sawEnd = childState == State::Both || childState == State::End;
          if (box.IsFloatingOrOutOfFlowPositioned())
          {
            continue;
          }
          // One moved by relative positioning is passed over, as if it were positioned out of flow.
          if (layout::BoxRelativePositionOffset(box, fragment.ContentBoxRect.Width(),
                                                fragment.ContentBoxRect.Height())
              != LayoutSize {})
          {
            continue;
          }
          auto propagates = IsFragmentTable(box) || box.IsFlexBox() || box.IsGridFormattingContext();
          auto paintsOwn = PaintsFragmentSelectionGaps(box, _scope) || propagates;
          auto rect = LogicalRect(fragment, child->BorderBoxRect);
          if (paintsOwn || (CanBeFragmentSelectionLeaf(box) && childState != State::None))
          {
            if (childState == State::End || childState == State::Inside)
            {
              BlockGap(block, rect.Y());
            }
            // Only past one that paints its own if the selection goes on past it.
            if (paintsOwn && (childState == State::Start || sawEnd))
            {
              childState = State::None;
            }
            auto [leftGap, rightGap] = GapSides(block, childState);
            if (leftGap)
            {
              LeftGap(block, *fragment.GeneratingBox, rect.X(), rect.Y(), rect.Height());
            }
            if (rightGap)
            {
              RightGap(block, *fragment.GeneratingBox, rect.MaxX(), rect.Y(), rect.Height());
            }
            _lastTop = block.OffsetFromRoot.Height() + rect.MaxY();
            _lastLeft = LeftOffset(block, rect.MaxY());
            _lastRight = RightOffset(block, rect.MaxY());
          }
          else if (childState != State::None && box.IsBlockContainer())
          {
            Gaps({&*child, block.OffsetFromRoot + ToLayoutSize(rect.Location()), &block});
          }
        }
      }
    };

    /// @brief Fills the gaps in the selection inside @p fragment, at @p offset, if it's a selection root the
    /// selection is in.
    void PaintFragmentSelectionGaps(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                                    const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      if (!scope.SelectionStates || scope.ForceBlackText
          || !PaintsFragmentSelectionGaps(*fragment.GeneratingBox, scope))
      {
        return;
      }
      FragmentSelectionGapPainter(context, offset, scope, deviceScaleFactor).Paint(fragment);
    }

    /// @brief Whether each line of @p fragment is painted in one of the columns @p scope is painting, whole.
    KRYS_NODISCARD bool PaintsLinesInColumns(const BoxFragment &fragment,
                                             const FragmentPaintScope &scope) noexcept
    {
      return scope.Column && fragment.HasLinesInColumns;
    }

    /// @brief Whether @p line of @p fragment, which is at @p offset and paints its lines in columns, is in
    /// the one @p scope is painting: its line box starts in it.
    KRYS_NODISCARD bool IsLineInColumn(const BoxFragment &fragment, const layout::LineFragment &line,
                                       LayoutPoint offset, const FragmentPaintScope &scope) noexcept
    {
      const auto &column = *scope.Column;
      auto rect = line.LineBoxRect;
      rect.MoveBy(offset);
      auto writingMode = fragment.GeneratingBox->Style().GetWritingMode();
      if (writingMode.IsHorizontal())
      {
        return rect.Y() >= column.Y() && rect.Y() < column.MaxY();
      }
      return writingMode.IsBlockFlipped() ? rect.MaxX() > column.X() && rect.MaxX() <= column.MaxX()
                                          : rect.X() >= column.X() && rect.X() < column.MaxX();
    }

    /// @brief A rectangle around what @p line of @p fragment, which is at @p offset, paints, but for the
    /// layers in it.
    KRYS_NODISCARD LayoutRect FragmentLineBounds(const BoxFragment &fragment,
                                                 const layout::LineFragment &line, LayoutPoint offset,
                                                 const FragmentPaintScope &scope) noexcept;

    /// @brief Whether a line of @p fragment, which is at @p offset, in the column @p scope is painting paints
    /// something outside it. All of its lines there are painted after the rest then, in order.
    KRYS_NODISCARD bool HasLineOutOfColumn(const BoxFragment &fragment, LayoutPoint offset,
                                           const FragmentPaintScope &scope) noexcept
    {
      return PaintsLinesInColumns(fragment, scope)
             && std::ranges::any_of(fragment.Lines,
                                    [&](const layout::LineFragment &line)
                                    {
                                      if (!IsLineInColumn(fragment, line, offset, scope))
                                      {
                                        return false;
                                      }
                                      auto bounds = FragmentLineBounds(fragment, line, offset, scope);
                                      return !bounds.IsEmpty() && !scope.Column->Contains(bounds);
                                    });
    }

    /// @brief Paints @p line of @p fragment, which is at @p offset: its inline boxes' backgrounds and
    /// borders, its text and the atomic inline-level boxes on it, in order; or only what's in @p layer, an
    /// inline box on it painted as a layer.
    void PaintLine(GraphicsContext &context, const BoxFragment &fragment, const layout::LineFragment &line,
                   LayoutPoint offset, const FragmentPaintScope &scope, float deviceScaleFactor,
                   const layout::Box *layer = nullptr) noexcept
    {
      // The boxes on it are painted whole with it.
      auto itemScope = scope;
      itemScope.Column = null;
      // The first line's root inline box paints the background its block container's `::first-line`
      // style gives it, as the render tree's does.
      if (const auto &container = *fragment.GeneratingBox;
          !layer && &line == &fragment.Lines.front() && &container.FirstLineStyle() != &container.Style()
          && IsFragmentVisible(container.Style()) && HasFragmentBackground(container.FirstLineStyle()))
      {
        auto rootRect = line.RootInlineBoxRect;
        rootRect.MoveBy(offset);
        auto area = FragmentBackgroundArea {};
        area.LayersStyle = &container.FirstLineStyle();
        area.BoxStyle = &container.FirstLineStyle();
        area.Rect = rootRect;
        area.ImageRect = rootRect;
        area.TextFragment = &fragment;
        area.TextOffset = offset;
        PaintFragmentBackground(context, area, scope, deviceScaleFactor);
      }
      for (const auto &item : line.Items)
      {
        // What `text-overflow` truncated away isn't painted.
        if (item.IsFullyTruncated)
        {
          continue;
        }
        // An inline box painted as a layer paints what's in it.
        if ((layer && !IsInInlineBox(*item.GeneratingBox, *layer))
            || OutermostLayerInlineBox(*item.GeneratingBox, *fragment.GeneratingBox, layer))
        {
          continue;
        }
        auto itemRect = item.Rect;
        itemRect.MoveBy(offset);
        if (Is<layout::InlineTextBox>(*item.GeneratingBox))
        {
          // From its exact position, as the render tree paints text from its display boxes.
          PaintDecoratedFragmentText(context, fragment, line, item,
                                     RectF(offset.X().ToFloat() + item.TextLeft,
                                           offset.Y().ToFloat() + item.TextTop, itemRect.Width().ToFloat(),
                                           itemRect.Height().ToFloat()),
                                     scope, deviceScaleFactor);
          continue;
        }
        if (item.GeneratingBox->IsAtomicInlineBox())
        {
          // Painted whole, as if it established a stacking context.
          auto it = std::ranges::find_if(fragment.Children, [&](const BoxFragment &child)
                                         { return child.GeneratingBox.get() == item.GeneratingBox.get(); });
          if (it != fragment.Children.end() && IsAtomicFragment(*it))
          {
            auto borderBox = it->BorderBoxRect;
            borderBox.MoveBy(offset);
            PaintWholeFragment(context, *it, borderBox, itemScope, deviceScaleFactor);
          }
          continue;
        }
        // An inline box isn't painted on the line of a block inside it, as the render tree's isn't.
        if (line.HeldBlock)
        {
          continue;
        }
        const auto &style = item.Style();
        if (!IsFragmentVisible(style))
        {
          continue;
        }
        // Its outer shadow, background and inset shadow, with the sides it doesn't have left out.
        auto clonesShadow = style.BoxDecorationBreak() == css::computed::BoxDecorationBreak::Clone;
        auto inOnePiece = (item.IsFirstForBox && item.IsLastForBox) || clonesShadow;
        auto shadowEdges = inOnePiece ? RectEdges<bool> {true} : InlineFragmentClosedEdges(item);
        auto carriesShadow =
          HasFragmentBackground(style)
          && FragmentShadowGoesWithBackground(style, BleedAvoidance::None, false, !inOnePiece);
        if (!carriesShadow)
        {
          BackgroundPainter::PaintBoxShadow(context, deviceScaleFactor, itemRect, style,
                                            css::computed::ShadowStyle::Normal, shadowEdges);
        }
        if (HasFragmentBackground(style))
        {
          PaintInlineBoxBackground(context, fragment, offset, item, itemRect, scope, deviceScaleFactor,
                                   carriesShadow);
        }
        BackgroundPainter::PaintBoxShadow(context, deviceScaleFactor, itemRect, style,
                                          css::computed::ShadowStyle::Inset, shadowEdges);
        // Cloned, each fragment has all its sides; a border image runs along the strip its pieces make.
        auto clones = style.BoxDecorationBreak() == css::computed::BoxDecorationBreak::Clone;
        auto borderImage = style.BorderImage().Source.TryStyleImage();
        if (borderImage && borderImage->CanRender(nullptr, style.UsedZoom())
            && !(item.IsFirstForBox && item.IsLastForBox) && !clones)
        {
          PaintInlineNinePieceStrip(context, fragment, item, itemRect, style.BorderImage(), deviceScaleFactor,
                                    true);
          continue;
        }
        PaintFragmentBorders(context, style, itemRect, deviceScaleFactor, InlineFragmentClosedEdges(item));
      }
      if (!layer && line.EllipsisRect && IsFragmentVisible(fragment.GeneratingBox->Style()))
      {
        PaintFragmentEllipsis(context, fragment, line, offset, scope, deviceScaleFactor);
      }
    }

    /// @brief Paints the inline content of @p fragment, which is at @p offset, and of each block box under
    /// it, in tree order: a replaced box's image, and on each line, its inline boxes' backgrounds and borders
    /// and its text, in order; or only what's in @p layer, an inline box on its lines painted as a layer.
    void PaintInlineContent(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                            const FragmentPaintScope &scope, float deviceScaleFactor,
                            const layout::Box *layer = nullptr) noexcept
    {
      GraphicsContextStateSaver clipSaver(context, false);
      // What clips an inline box painted as a layer has been applied, and has scrolled it.
      if (!layer)
      {
        EnterFragmentFlow(context, clipSaver, fragment, offset, scope, deviceScaleFactor);
      }
      auto paintMath = [&]
      {
        const auto &mathStyle = fragment.GeneratingBox->Style();
        if (layer || !fragment.Math || !IsFragmentVisible(mathStyle))
        {
          return;
        }
        PaintMathDrawing(context, mathStyle, fragment.Math->Drawing, offset, deviceScaleFactor);
        if (fragment.Math->Drawing.EnclosedRect)
        {
          auto enclosed = *fragment.Math->Drawing.EnclosedRect;
          enclosed.MoveBy(offset);
          PaintMencloseNotations(context,
                                 const_cast<MathMLMencloseElement &>(Downcast<MathMLMencloseElement>(
                                   *scope.Tree->GeneratingElement(*fragment.GeneratingBox))),
                                 mathStyle, enclosed);
        }
      };
      // An operator's own glyphs take its text's place.
      if (fragment.Math && fragment.Math->Drawing.HidesContent)
      {
        paintMath();
        return;
      }
      // A multi-column container's spanners paint here, and its flow in its columns.
      if (IsColumnFlowElsewhere(fragment, scope))
      {
        for (const auto &child : fragment.Children)
        {
          if (child.IsColumnSpanner && !IsPaintedSeparately(child))
          {
            PaintInlineContent(context, child, offset + ToLayoutSize(child.BorderBoxRect.Location()), scope,
                               deviceScaleFactor);
          }
        }
        return;
      }
      if (!layer && IsFragmentVisible(fragment.GeneratingBox->Style()))
      {
        WithListBoxPainter(context, fragment, offset, scope,
                           [&](const ListBoxPainter &painter, const LayoutRect &paddingBox)
                           {
                             auto borderBox = LayoutRect(offset, fragment.BorderBoxRect.Size());
                             GraphicsContextStateSaver stateSaver(context);
                             ClipToControlPaddingBox(context, fragment.GeneratingBox->Style(), borderBox,
                                                     paddingBox, deviceScaleFactor);
                             painter.PaintText();
                             PaintFragmentScrollbars(context, fragment, borderBox, scope, true);
                           });
        PaintFileInputText(context, fragment, offset, scope);
      }
      // A replaced box's content, and a list marker, paint with the inline content.
      // Selected, they're tinted in the selection's colour, as the render tree's are.
      const auto &box = *fragment.GeneratingBox;
      auto selectionState = scope.SelectionStates && !scope.ForceBlackText ? scope.SelectionStates->Of(box)
                                                                           : FragmentSelectionState::None;
      if (!layer && box.IsListMarkerBox())
      {
        PaintListMarker(context, fragment, LayoutRect(offset, fragment.BorderBoxRect.Size()), scope,
                        deviceScaleFactor,
                        selectionState != FragmentSelectionState::None
                          ? Maybe<Colour>(FragmentSelectionBackgroundColour(box.Parent(), scope))
                          : Maybe<Colour> {});
      }
      else if (!layer && box.IsReplacedBox())
      {
        auto borderBox = LayoutRect(offset, fragment.BorderBoxRect.Size());
        auto paintsDecorations = PaintsDecorationsWithContent(fragment, scope);
        if (paintsDecorations)
        {
          context.BeginTransparencyLayer(1);
          PaintBoxDecorations(context, fragment, borderBox, scope, deviceScaleFactor);
        }
        PaintReplacedContent(context, fragment, borderBox, scope, deviceScaleFactor);
        if (paintsDecorations)
        {
          context.EndTransparencyLayer();
        }
        if (IsFragmentReplacedSelected(selectionState, scope) && IsFragmentVisible(box.Style()))
        {
          context.FillRect(RectF(SnappedRectI(borderBox)), FragmentSelectionBackgroundColour(box, scope));
        }
      }
      // A flex or grid container's items, in their order.
      if (!layer
          && (fragment.GeneratingBox->IsFlexBox() || fragment.GeneratingBox->IsGridFormattingContext()))
      {
        auto itemScope = scope;
        itemScope.Column = null;
        for (const auto &child : fragment.Children)
        {
          if (IsAtomicFragment(child))
          {
            auto borderBox = child.BorderBoxRect;
            borderBox.MoveBy(offset);
            PaintWholeFragment(context, child, borderBox, itemScope, deviceScaleFactor);
          }
        }
      }
      auto paintChild = [&](const BoxFragment &child)
      {
        if (IsPaintedSeparately(child) || SkipsFlowChild(fragment, child, scope, layer))
        {
          return;
        }
        auto childOffset = offset;
        childOffset.MoveBy(child.BorderBoxRect.Location());
        PaintInlineContent(context, child, childOffset, scope, deviceScaleFactor);
      };
      auto leavesLinesOut = HasLineOutOfColumn(fragment, offset, scope);
      for (const auto &line : fragment.Lines)
      {
        // A block's on a line of its own is between those around it.
        if (line.HeldBlock)
        {
          if (auto it = std::ranges::find(fragment.Children, line.HeldBlock.get(),
                                          [](const BoxFragment &child) { return child.GeneratingBox.get(); });
              it != fragment.Children.end())
          {
            paintChild(*it);
          }
        }
        if (!leavesLinesOut
            && (!PaintsLinesInColumns(fragment, scope) || IsLineInColumn(fragment, line, offset, scope)))
        {
          PaintLine(context, fragment, line, offset, scope, deviceScaleFactor, layer);
        }
      }
      for (const auto &child : fragment.Children)
      {
        const auto &childBox = *child.GeneratingBox;
        if (!childBox.IsBlockLevelBox() || !childBox.IsInFlow() || !childBox.Parent().IsInlineBox())
        {
          paintChild(child);
        }
      }
      paintMath();
      // A selection root fills the gaps in the selection over its content.
      if (!layer)
      {
        PaintFragmentSelectionGaps(context, fragment, offset, scope, deviceScaleFactor);
      }
    }

    /// @brief The part of @p rect, on @p line of @p fragment, within the line's content along the block axis.
    KRYS_NODISCARD LayoutRect FragmentLineContentPart(const BoxFragment &fragment,
                                                      const layout::LineFragment &line,
                                                      const LayoutRect &rect) noexcept
    {
      if (fragment.GeneratingBox->Style().GetWritingMode().IsVertical())
      {
        auto left = std::max(line.ContentTop, rect.X());
        auto right = std::min(line.ContentBottom, rect.MaxX());
        return LayoutRect(left, rect.Y(), right - left, rect.Height());
      }
      auto top = std::max(line.ContentTop, rect.Y());
      auto bottom = std::min(line.ContentBottom, rect.MaxY());
      return LayoutRect(rect.X(), top, rect.Width(), bottom - top);
    }

    /// @brief Collects the rectangles a focus ring goes around for @p fragment at @p offset: its border box,
    /// its lines' root inline boxes and its children's, unless it clips its overflow; or a row of a
    /// list box.
    void CollectFragmentFocusRingRects(GraphicsContext &context, const BoxFragment &fragment,
                                       LayoutPoint offset, const FragmentPaintScope &scope,
                                       List<LayoutRect> &rects) noexcept
    {
      auto focusedRow = Maybe<LayoutRect> {};
      WithListBoxPainter(context, fragment, offset, scope,
                         [&](const ListBoxPainter &painter, const LayoutRect &)
                         { focusedRow = painter.FocusedRow(); });
      if (focusedRow)
      {
        rects.push_back(*focusedRow);
        return;
      }
      if (!fragment.BorderBoxRect.IsEmpty())
      {
        rects.emplace_back(offset, fragment.BorderBoxRect.Size());
      }
      if (!fragment.GeneratingBox->IsOverflowVisible())
      {
        return;
      }
      for (const auto &line : fragment.Lines)
      {
        if (line.HeldBlock)
        {
          continue;
        }
        auto rect = FragmentLineContentPart(fragment, line, line.RootInlineBoxRect);
        rect.MoveBy(offset);
        if (!rect.IsEmpty())
        {
          rects.push_back(rect);
        }
      }
      for (const auto &child : fragment.Children)
      {
        if (child.GeneratingBox->IsListMarkerBox() || child.GeneratingBox->IsOutOfFlowPositioned())
        {
          continue;
        }
        auto childOffset = offset;
        childOffset.MoveBy(child.BorderBoxRect.Location());
        CollectFragmentFocusRingRects(context, child, childOffset, scope, rects);
      }
    }

    /// @brief Paints the outline of @p fragment, whose border box is @p borderBox, if it's visible and has
    /// one: a focus ring around it and its content for `outline-style: auto`.
    /// @see https://drafts.csswg.org/css-ui-4/#outline-props
    void PaintBoxOutline(GraphicsContext &context, const BoxFragment &fragment, const LayoutRect &borderBox,
                         const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      if (!css::computed::HasOutline(style) || !IsFragmentVisible(style))
      {
        return;
      }
      // A theme that draws a control's focus ring draws it with the control.
      if (style.OutlineStyle() == css::computed::OutlineStyle::Auto
          && !RenderTheme::Singleton().SupportsFocusRing(style))
      {
        List<LayoutRect> rects;
        CollectFragmentFocusRingRects(context, fragment, borderBox.Location(), scope, rects);
        OutlinePainter::PaintFocusRing(context, deviceScaleFactor, style, rects);
        return;
      }
      OutlinePainter::PaintOutline(context, deviceScaleFactor, style, borderBox);
    }

    /// @brief Paints the outlines of the inline boxes on @p fragment's lines (it being at @p offset), around
    /// their pieces where their content is, or only those in @p layer if there's one: those in an inline box
    /// painted as a layer are its to paint. A line of its own for a block breaks an outline in two. An
    /// outline is in its box's style on the line of its first piece.
    void PaintInlineOutlines(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                             float deviceScaleFactor, const layout::Box *layer = nullptr) noexcept
    {
      List<Pair<const layout::Box *, const css::ComputedStyle *>> boxes;
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          const auto &box = *item.GeneratingBox;
          const auto &style = item.Style();
          if (box.IsInlineBox() && !Is<layout::InlineTextBox>(box) && css::computed::HasOutline(style)
              && IsFragmentVisible(style) && (!layer || IsInInlineBox(box, *layer))
              && !OutermostLayerInlineBox(box, *fragment.GeneratingBox, layer)
              && std::ranges::none_of(boxes, [&](const auto &outlined) { return outlined.first == &box; }))
          {
            boxes.emplace_back(&box, &style);
          }
        }
      }
      for (const auto &[box, boxStyle] : boxes)
      {
        const auto &style = *boxStyle;
        List<LayoutRect> rects;
        if (style.OutlineStyle() == css::computed::OutlineStyle::Auto)
        {
          // Around its pieces and everything in it.
          for (const auto &line : fragment.Lines)
          {
            for (const auto &item : line.Items)
            {
              if (IsInInlineBox(*item.GeneratingBox, *box) && !item.Rect.IsEmpty())
              {
                auto rect = item.Rect;
                rect.MoveBy(offset);
                rects.push_back(rect);
              }
            }
          }
          OutlinePainter::PaintFocusRing(context, deviceScaleFactor, style, rects);
          continue;
        }
        auto paint = [&]
        {
          if (!rects.empty())
          {
            OutlinePainter::PaintOutlineWithLineRects(context, deviceScaleFactor, style, rects);
            rects.clear();
          }
        };
        for (const auto &line : fragment.Lines)
        {
          if (line.HeldBlock)
          {
            paint();
            continue;
          }
          for (const auto &item : line.Items)
          {
            if (item.GeneratingBox.get() != box)
            {
              continue;
            }
            auto rect = FragmentLineContentPart(fragment, line, item.Rect);
            rect.MoveBy(offset);
            rects.push_back(rect);
          }
        }
        paint();
      }
    }

    /// @brief Paints the outlines under @p fragment, which is at @p offset, that its flow paints: its inline
    /// boxes', then each in-flow block's under it, its descendants' first; floats, atomic inline-level boxes
    /// and layers paint their own, @p layer, an inline box on its lines, among them.
    void PaintFlowOutlines(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                           const FragmentPaintScope &scope, float deviceScaleFactor,
                           const layout::Box *layer = nullptr) noexcept
    {
      GraphicsContextStateSaver clipSaver(context, false);
      if (!layer)
      {
        EnterFragmentFlow(context, clipSaver, fragment, offset, scope, deviceScaleFactor);
      }
      if (!IsColumnFlowElsewhere(fragment, scope))
      {
        PaintInlineOutlines(context, fragment, offset, deviceScaleFactor, layer);
      }
      for (const auto &child : fragment.Children)
      {
        if (IsPaintedSeparately(child) || SkipsFlowChild(fragment, child, scope, layer))
        {
          continue;
        }
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        PaintFlowOutlines(context, child, borderBox.Location(), scope, deviceScaleFactor);
        PaintBoxOutline(context, child, borderBox, scope, deviceScaleFactor);
      }
    }

    void PaintRenderedLegend(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                             const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      if (!fragment.LegendGap)
      {
        return;
      }
      for (const auto &child : fragment.Children)
      {
        if (child.GeneratingBox->IsRenderedLegend() && !IsLayerFragment(child))
        {
          auto borderBox = child.BorderBoxRect;
          borderBox.MoveBy(offset);
          PaintWholeFragment(context, child, borderBox, scope, deviceScaleFactor);
        }
      }
    }

    void PaintFloats(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                     const FragmentPaintScope &scope, float deviceScaleFactor,
                     const layout::Box *layer = nullptr) noexcept;

    /// @brief Paints what's under @p fragment, which is at @p offset: the in-flow block boxes' backgrounds
    /// and borders, then the floats, then the inline content and the outlines; or only what's in @p layer, an
    /// inline box on its lines painted as a layer.
    /// @see https://www.w3.org/TR/CSS2/zindex.html#painting-order
    void PaintBlockContents(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                            const FragmentPaintScope &scope, float deviceScaleFactor,
                            const layout::Box *layer = nullptr) noexcept
    {
      PaintBlockDecorations(context, fragment, offset, scope, deviceScaleFactor, layer);
      PaintFloats(context, fragment, offset, scope, deviceScaleFactor, layer);
      PaintInlineContent(context, fragment, offset, scope, deviceScaleFactor, layer);
      PaintFlowOutlines(context, fragment, offset, scope, deviceScaleFactor, layer);
    }

    void PaintWholeFragment(GraphicsContext &context, const BoxFragment &fragment,
                            const LayoutRect &borderBox, const FragmentPaintScope &scope,
                            float deviceScaleFactor) noexcept
    {
      auto isolates = IsolatesBlending(*fragment.GeneratingBox, scope);
      if (isolates)
      {
        context.BeginTransparencyLayer(1);
      }
      PaintBoxDecorations(context, fragment, borderBox, scope, deviceScaleFactor);
      PaintBlockContents(context, fragment, borderBox.Location(), scope, deviceScaleFactor);
      PaintBoxOutline(context, fragment, borderBox, scope, deviceScaleFactor);
      if (isolates)
      {
        context.EndTransparencyLayer();
      }
    }

    /// @brief Paints each float under @p fragment, which is at @p offset, in tree order, each as a whole: its
    /// background and borders, then its contents.
    /// @see https://www.w3.org/TR/CSS2/zindex.html#painting-order
    void PaintFloats(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                     const FragmentPaintScope &scope, float deviceScaleFactor,
                     const layout::Box *layer) noexcept
    {
      GraphicsContextStateSaver clipSaver(context, false);
      if (!layer)
      {
        EnterFragmentFlow(context, clipSaver, fragment, offset, scope, deviceScaleFactor);
      }
      for (const auto &child : fragment.Children)
      {
        if (IsLayerFragment(child) || IsAtomicFragment(child) || child.GeneratingBox->IsRenderedLegend()
            || SkipsFlowChild(fragment, child, scope, layer))
        {
          continue;
        }
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        if (!IsFloatFragment(child))
        {
          PaintFloats(context, child, borderBox.Location(), scope, deviceScaleFactor);
          continue;
        }
        PaintWholeFragment(context, child, borderBox, scope, deviceScaleFactor);
      }
    }

    void PaintColumnFlows(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                          const FragmentPaintScope &scope, float deviceScaleFactor, bool legendOnly = false,
                          const layout::Box *layer = nullptr) noexcept;

    /// @brief A column of a multi-column container: how far what's in its flow moves to show in it, and what
    /// it clips that to, at the container's border box at @p offset.
    struct FragmentColumn
    {
      LayoutSize Translation;
      LayoutRect Clip;
    };

    /// @brief The columns of the multi-column container @p fragment, at @p offset: each showing a
    /// column-height of the flow, or what's left of it before a spanner, clipped along the block axis to it
    /// but not above the first column or below the last, nor along the inline axis, so what overflows a
    /// column shows in the gap and the next.
    KRYS_NODISCARD List<FragmentColumn> FragmentColumns(const BoxFragment &fragment,
                                                        LayoutPoint offset) noexcept
    {
      List<FragmentColumn> columns;
      auto writingMode = fragment.GeneratingBox->Style().GetWritingMode();
      auto ltr = writingMode.IsLogicalLeftInlineStart();
      auto vertical = writingMode.IsVertical();
      auto flipped = writingMode.IsBlockFlipped();
      // The column sets are placed along the block axis from the border box's block-start edge.
      auto contentStart = !vertical ? fragment.ContentBoxRect.Y()
                          : flipped ? fragment.BorderBoxRect.Width() - fragment.ContentBoxRect.MaxX()
                                    : fragment.ContentBoxRect.X();
      for (size_t setIndex = 0; setIndex < fragment.ColumnSets.size(); ++setIndex)
      {
        const auto &set = fragment.ColumnSets[setIndex];
        for (uint32 index = 0; index < set.ColumnCount; ++index)
        {
          auto portionTop = set.FlowTop + set.ColumnHeight * static_cast<int32>(index);
          auto inlineOffset = (fragment.ColumnWidth + fragment.ColumnGap) * static_cast<int32>(index);
          if (!ltr)
          {
            inlineOffset = -inlineOffset;
          }
          auto blockOffset = set.Top - contentStart - portionTop;
          if (flipped)
          {
            blockOffset = -blockOffset;
          }
          auto translation =
            vertical ? LayoutSize(blockOffset, inlineOffset) : LayoutSize(inlineOffset, blockOffset);
          // Along the block axis, from the part of the flow it shows (but not above the first column or below
          // the last).
          auto blockStart = LayoutUnit::NearlyMin() / 32;
          auto blockEnd = blockStart + LayoutUnit::NearlyMax() / 16;
          if (index || setIndex)
          {
            blockStart = contentStart + portionTop;
          }
          if (index + 1 < set.ColumnCount || setIndex + 1 < fragment.ColumnSets.size())
          {
            blockEnd = contentStart + std::min(portionTop + set.ColumnHeight, set.FlowBottom);
          }
          if (flipped)
          {
            std::tie(blockStart, blockEnd) =
              Pair {fragment.BorderBoxRect.Width() - blockEnd, fragment.BorderBoxRect.Width() - blockStart};
          }
          auto clip = vertical ? LayoutRect(offset.X() + blockStart, LayoutUnit::NearlyMin() / 32,
                                            blockEnd - blockStart, LayoutUnit::NearlyMax() / 16)
                               : LayoutRect(LayoutUnit::NearlyMin() / 32, offset.Y() + blockStart,
                                            LayoutUnit::NearlyMax() / 16, blockEnd - blockStart);
          clip.Move(translation);
          columns.push_back({translation, clip});
        }
      }
      return columns;
    }

    /// @brief Paints the lines under @p fragment, which is at @p offset, that PaintInlineContent() leaves out
    /// of the column @p scope is painting, as some reach out of it.
    void PaintLinesOutOfColumn(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                               const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      if (fragment.Math && fragment.Math->Drawing.HidesContent)
      {
        return;
      }
      GraphicsContextStateSaver clipSaver(context, false);
      EnterFragmentFlow(context, clipSaver, fragment, offset, scope, deviceScaleFactor);
      if (!IsColumnFlowElsewhere(fragment, scope) && HasLineOutOfColumn(fragment, offset, scope))
      {
        for (const auto &line : fragment.Lines)
        {
          if (IsLineInColumn(fragment, line, offset, scope))
          {
            PaintLine(context, fragment, line, offset, scope, deviceScaleFactor);
          }
        }
      }
      for (const auto &child : fragment.Children)
      {
        // Atomic inline-level boxes are painted with their lines, and flex and grid items cut at the edges.
        if (!IsLayerFragment(child) && !IsAtomicFragment(child)
            && !SkipsFlowChild(fragment, child, scope, nullptr))
        {
          PaintLinesOutOfColumn(context, child, offset + ToLayoutSize(child.BorderBoxRect.Location()), scope,
                                deviceScaleFactor);
        }
      }
    }

    /// @brief Paints the flow of the multi-column container @p fragment, at @p offset, in its columns: what's
    /// in it, then the boxes clipping their overflow in it, in each column. A line isn't cut at the edges of
    /// its column, as it can't break: what of it is outside them is painted there.
    /// @see https://drafts.csswg.org/css-break-3/#monolithic
    void PaintColumnFlow(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                         const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      auto columnScope = scope;
      columnScope.ColumnFlow = &fragment;
      for (const auto &column : FragmentColumns(fragment, offset))
      {
        auto columnOffset = offset + column.Translation;
        columnScope.Column = column.Clip;
        {
          GraphicsContextStateSaver stateSaver(context);
          context.Clip(RectF(column.Clip));
          PaintBlockContents(context, fragment, columnOffset, columnScope, deviceScaleFactor);
          PaintColumnFlows(context, fragment, columnOffset, columnScope, deviceScaleFactor);
        }
        PaintLinesOutOfColumn(context, fragment, columnOffset, columnScope, deviceScaleFactor);
      }
    }

    /// @brief The rules between the columns of the multi-column container @p fragment, whose content is at @p
    /// offset, as the render tree's column sets place them: down each gap between columns that hold content,
    /// as high as the columns. None if it has none to draw.
    /// @see https://drafts.csswg.org/css-multicol-1/#column-gaps-and-rules
    KRYS_NODISCARD List<LayoutRect> FragmentColumnRules(const BoxFragment &fragment,
                                                        LayoutPoint offset) noexcept
    {
      List<LayoutRect> rules;
      const auto &style = fragment.GeneratingBox->Style();
      if (fragment.ColumnSets.empty()
          || CollapsedBorderStyle(style.ColumnRuleStyle()) <= css::computed::BorderStyle::Hidden
          || css::computed::ColumnRuleIsTransparent(style))
      {
        return rules;
      }
      auto thickness = css::ToUsed<LayoutUnit>(style.ColumnRuleWidth(), style.UsedZoomForLength());
      auto writingMode = style.GetWritingMode();
      auto ltr = writingMode.IsLogicalLeftInlineStart();
      auto vertical = writingMode.IsVertical();
      auto contentWidth = vertical ? fragment.ContentBoxRect.Height() : fragment.ContentBoxRect.Width();
      for (const auto &set : fragment.ColumnSets)
      {
        auto ruleLogicalLeft = ltr ? 0_lu : contentWidth;
        auto columnLogicalLeft = ruleLogicalLeft;
        for (uint32 index = 0; index + 1 < set.ColumnCount; ++index)
        {
          if (ltr)
          {
            ruleLogicalLeft += fragment.ColumnWidth + fragment.ColumnGap / 2;
            columnLogicalLeft += fragment.ColumnWidth + fragment.ColumnGap;
          }
          else
          {
            ruleLogicalLeft -= fragment.ColumnWidth + fragment.ColumnGap / 2;
            columnLogicalLeft -= fragment.ColumnWidth + fragment.ColumnGap;
          }
          // Across the set's block extent, which starts at its block-start edge.
          if (!vertical)
          {
            rules.emplace_back(offset.X() + fragment.ContentBoxRect.X() + ruleLogicalLeft - thickness / 2,
                               offset.Y() + set.Top, thickness, set.ColumnHeight);
          }
          else
          {
            auto blockStart = writingMode.IsBlockFlipped()
                                ? fragment.BorderBoxRect.Width() - set.Top - set.ColumnHeight
                                : set.Top;
            rules.emplace_back(offset.X() + blockStart,
                               offset.Y() + fragment.ContentBoxRect.Y() + ruleLogicalLeft - thickness / 2,
                               set.ColumnHeight, thickness);
          }
          ruleLogicalLeft = columnLogicalLeft;
        }
      }
      return rules;
    }

    /// @brief Paints the rules between the columns of the multi-column container @p fragment, at @p
    /// borderBox, with its background, as the render tree's column sets paint them: clipped with its content
    /// if it clips its overflow, and scrolled with it.
    void PaintColumnRules(GraphicsContext &context, const BoxFragment &fragment, const LayoutRect &borderBox,
                          const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      if (fragment.ColumnSets.empty())
      {
        return;
      }
      const auto &box = *fragment.GeneratingBox;
      const auto &style = box.Style();
      auto clips = box.ClipsOverflow();
      GraphicsContextStateSaver stateSaver(context, clips);
      auto offset = borderBox.Location();
      if (clips)
      {
        ApplyFragmentOverflowClip(context, {&box, borderBox, false, FragmentSpaceInBorders(fragment)},
                                  deviceScaleFactor);
        offset -= FragmentScrollOffset(box, scope);
      }
      auto writingMode = style.GetWritingMode();
      auto ltr = writingMode.IsLogicalLeftInlineStart();
      auto side = writingMode.IsVertical() ? (ltr ? BoxSide::Top : BoxSide::Bottom)
                                           : (ltr ? BoxSide::Left : BoxSide::Right);
      for (const auto &rule : FragmentColumnRules(fragment, offset))
      {
        BorderPainter::DrawLineForBoxSide(context, deviceScaleFactor, RectF(SnappedRectI(rule)), side,
                                          style.ColorResolvingCurrentColor(css::PropertyId::ColumnRuleColor),
                                          CollapsedBorderStyle(style.ColumnRuleStyle()), 0.f, 0.f,
                                          BorderPainter::ShouldAntialiasLines(context));
      }
    }

    /// @brief Paints the flows of the multi-column containers under @p fragment, which is at @p offset, and
    /// of it, if they're in its flow (floats and atomic inline-level boxes included, but not layers), in
    /// their columns, in tree order. With @p legendOnly, only those in its rendered legend, if it's a
    /// fieldset, and with @p layer, only those in that inline box on its lines painted as a layer.
    void PaintColumnFlows(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                          const FragmentPaintScope &scope, float deviceScaleFactor, bool legendOnly,
                          const layout::Box *layer) noexcept
    {
      GraphicsContextStateSaver clipSaver(context, false);
      if (!legendOnly && !layer)
      {
        if (ClipsOverflowInFlow(fragment))
        {
          PaintColumnFlows(context, fragment, offset, scope, deviceScaleFactor, true);
        }
        EnterFragmentFlow(context, clipSaver, fragment, offset, scope, deviceScaleFactor);
      }
      if (!legendOnly && IsColumnFlowElsewhere(fragment, scope))
      {
        PaintColumnFlow(context, fragment, offset, scope, deviceScaleFactor);
      }
      for (const auto &child : fragment.Children)
      {
        // The rendered legend of a fieldset that clips its overflow isn't in what it clips.
        if (IsLayerFragment(child) || SkipsFlowChild(fragment, child, scope, layer)
            || (child.GeneratingBox->IsRenderedLegend() != legendOnly
                && (legendOnly || fragment.GeneratingBox->ClipsOverflow())))
        {
          continue;
        }
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        PaintColumnFlows(context, child, borderBox.Location(), scope, deviceScaleFactor);
      }
    }

    /// @brief Paints the flow of @p inlineBox, an inline box on the lines of @p fragment (which is at
    /// @p offset) painted as a layer: what's in it, then the columns in its flow.
    void PaintInlineLayerFlow(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                              const layout::Box &inlineBox, const FragmentPaintScope &scope,
                              float deviceScaleFactor) noexcept
    {
      PaintBlockContents(context, fragment, offset, scope, deviceScaleFactor, &inlineBox);
      PaintColumnFlows(context, fragment, offset, scope, deviceScaleFactor, false, &inlineBox);
    }

    /// @brief Paints a layer's own flow under @p fragment, at @p offset (its block contents, clipped if it
    /// clips its overflow), its outline at @p borderBox, then the columns in its flow.
    void PaintLayerFlow(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                        const LayoutRect &borderBox, const FragmentPaintScope &scope,
                        float deviceScaleFactor) noexcept
    {
      // The viewport clips and scrolls the document too.
      auto clips = fragment.GeneratingBox->ClipsOverflow()
                   || Is<layout::InitialContainingBlock>(*fragment.GeneratingBox);
      auto clip = FragmentOverflowClip {fragment.GeneratingBox.get(), borderBox, false,
                                        FragmentSpaceInBorders(fragment)};
      auto contentOffset = clips ? offset - FragmentScrollOffset(*fragment.GeneratingBox, scope) : offset;
      {
        GraphicsContextStateSaver clipStateSaver(context, clips);
        if (clips)
        {
          ApplyFragmentOverflowClip(context, clip, deviceScaleFactor);
        }
        PaintBlockContents(context, fragment, contentOffset, scope, deviceScaleFactor);
      }
      PaintBoxOutline(context, fragment, borderBox, scope, deviceScaleFactor);
      if (clips)
      {
        PaintColumnFlows(context, fragment, offset, scope, deviceScaleFactor, true);
      }
      GraphicsContextStateSaver clipStateSaver(context, clips);
      if (clips)
      {
        ApplyFragmentOverflowClip(context, clip, deviceScaleFactor);
      }
      PaintColumnFlows(context, fragment, contentOffset, scope, deviceScaleFactor);
    }

    /// @brief A box painted as a layer in a stacking context: a box fragment at @p BorderBox, or an inline
    /// box @p InlineBox on the lines of the block container fragment at @p BorderBox; with the overflow
    /// clips of the boxes between it and the stacking context that clip it.
    struct PositionedFragment
    {
      const BoxFragment *Fragment;
      LayoutRect BorderBox;
      const layout::Box *InlineBox;
      int32 ZIndex;
      List<FragmentOverflowClip> Clips;
    };

    /// @brief How far @p box, a layer collected through the boxes clipping @p clips, moves back from where it
    /// was collected: by how far those it's positioned outside of are scrolled, which don't move it.
    KRYS_NODISCARD LayoutSize UnscrolledOffsetFor(const List<FragmentOverflowClip> &clips,
                                                  const layout::Box &box) noexcept;

    /// @brief Of @p clips, those that clip @p box.
    KRYS_NODISCARD List<FragmentOverflowClip> OverflowClipsFor(const List<FragmentOverflowClip> &clips,
                                                               const layout::Box &box) noexcept
    {
      List<FragmentOverflowClip> applying;
      for (const auto &clip : clips)
      {
        if (OverflowClipApplies(clip, box))
        {
          applying.push_back(clip);
        }
      }
      return applying;
    }

    LayoutSize UnscrolledOffsetFor(const List<FragmentOverflowClip> &clips, const layout::Box &box) noexcept
    {
      auto offset = LayoutSize {};
      for (const auto &clip : clips)
      {
        if (!clip.IsClipProperty && !OverflowClipApplies(clip, box))
        {
          offset += clip.ScrollOffset;
        }
      }
      return offset;
    }

    /// @brief How far @p box moves back from where it was collected for being fixed to the viewport, which
    /// clips it without moving it: by how far the document's scrolled.
    KRYS_NODISCARD LayoutSize ViewportUnscrolledOffsetFor(const layout::Box &box,
                                                          const FragmentPaintScope &scope) noexcept
    {
      if (!box.IsFixedPositioned() || !Is<layout::InitialContainingBlock>(box.OutOfFlowContainingBlock()))
      {
        return {};
      }
      return FragmentScrollOffset(scope.Tree->Root(), scope);
    }

    KRYS_NODISCARD int32 LayerZIndex(const layout::Box &box) noexcept
    {
      auto zIndex = box.Style().UsedZIndex().TryValue();
      return zIndex ? static_cast<int32>(zIndex->Value) : 0;
    }

    /// @brief Puts the layers at the end of @p positioned in tree order, which the fragments of what's on a
    /// block container's lines aren't in: each of @p groups is a box in the inline content of @p container
    /// (that box) and where the layers it makes start.
    void PutInlineLayersInTreeOrder(const layout::ElementBox &container,
                                    const List<Pair<const layout::Box *, size_t>> &groups,
                                    List<PositionedFragment> &positioned) noexcept
    {
      auto groupOf = HashMap<const layout::Box *, size_t> {};
      for (size_t index = 0; index < groups.size(); ++index)
      {
        groupOf.insert_or_assign(groups[index].first, index);
      }
      auto start = groups.front().second;
      auto ordered = List<PositionedFragment> {};
      ordered.reserve(positioned.size() - start);
      auto visit = [&](this auto &self, const layout::ElementBox &parent) -> void
      {
        for (const auto *child = parent.FirstChild(); child; child = child->NextSibling())
        {
          if (auto it = groupOf.find(child); it != groupOf.end())
          {
            auto next = it->second + 1;
            auto end = next < groups.size() ? groups[next].second : positioned.size();
            for (auto index = groups[it->second].second; index < end; ++index)
            {
              ordered.push_back(krys::move(positioned[index]));
            }
          }
          if (const auto *inlineBox = DynamicDowncast<layout::ElementBox>(*child);
              inlineBox && inlineBox->IsInlineBox())
          {
            self(*inlineBox);
          }
        }
      };
      visit(container);
      krys_debug_assert(ordered.size() == positioned.size() - start);
      std::ranges::move(ordered, positioned.begin() + static_cast<ptrdiff_t>(start));
    }

    /// @brief Collects the layers under @p fragment, which is at @p offset, in tree order, that are in
    /// @p within if there's one (an inline box on its lines): those in a layer that doesn't establish a
    /// stacking context too, and not those in one that does.
    void CollectFlowPositionedFragments(const BoxFragment &fragment, LayoutPoint offset,
                                        List<PositionedFragment> &positioned, const FragmentPaintScope &scope,
                                        const List<FragmentOverflowClip> &clips) noexcept;

    void CollectPositionedFragments(const BoxFragment &fragment, LayoutPoint offset,
                                    List<PositionedFragment> &positioned, const FragmentPaintScope &scope,
                                    const layout::Box *within = nullptr,
                                    const List<FragmentOverflowClip> &clips = {}) noexcept
    {
      const auto &container = Downcast<layout::ElementBox>(*fragment.GeneratingBox);
      // In inline content, which box each's from, to put them in tree order.
      auto isInline = container.EstablishesInlineFormattingContext();
      auto start = positioned.size();
      List<Pair<const layout::Box *, size_t>> groups;
      auto startGroup = [&](const layout::Box &box)
      {
        if (isInline)
        {
          groups.push_back({&box, positioned.size()});
        }
      };
      // The inline boxes painted as layers that what's on its lines and its children are in: each up to one
      // that keeps those in it, as it establishes a stacking context.
      HashSet<const layout::Box *> inlineBoxes;
      List<const layout::Box *> stackingInlineBoxes;
      auto addInlineBoxesOf = [&](const layout::Box &box)
      {
        if (within && !IsInInlineBox(box, *within))
        {
          return;
        }
        for (const auto *inlineBox = OutermostLayerInlineBox(box, container, within); inlineBox;
             inlineBox = OutermostLayerInlineBox(box, container, inlineBox))
        {
          auto isStackingContext = EstablishesStackingContext(*inlineBox);
          if (inlineBoxes.insert(inlineBox).second)
          {
            startGroup(*inlineBox);
            positioned.push_back(
              {&fragment,
               LayoutRect(offset + UnscrolledOffsetFor(clips, *inlineBox), fragment.BorderBoxRect.Size()),
               inlineBox, LayerZIndex(*inlineBox), OverflowClipsFor(clips, *inlineBox)});
            if (isStackingContext)
            {
              stackingInlineBoxes.push_back(inlineBox);
            }
          }
          if (isStackingContext)
          {
            return;
          }
        }
      };
      // (A multi-column container's lines are in its columns.)
      if (!IsColumnFlowElsewhere(fragment, scope))
      {
        for (const auto &line : fragment.Lines)
        {
          for (const auto &item : line.Items)
          {
            addInlineBoxesOf(*item.GeneratingBox);
          }
        }
        // One may have nothing on the lines but a float, say.
        for (const auto &child : fragment.Children)
        {
          addInlineBoxesOf(*child.GeneratingBox);
        }
      }
      for (const auto &child : fragment.Children)
      {
        const auto &box = *child.GeneratingBox;
        if (SkipsColumnChild(fragment, child, scope) || (within && !IsInInlineBox(box, *within))
            || std::ranges::any_of(stackingInlineBoxes, [&](const layout::Box *inlineBox)
                                   { return IsInInlineBox(box, *inlineBox); }))
        {
          continue;
        }
        startGroup(box);
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        if (IsLayerFragment(child))
        {
          auto layerBorderBox = borderBox;
          layerBorderBox.Move(UnscrolledOffsetFor(clips, box) + ViewportUnscrolledOffsetFor(box, scope));
          positioned.push_back(
            {&child, layerBorderBox, nullptr, LayerZIndex(box), OverflowClipsFor(clips, box)});
          if (EstablishesStackingContext(box))
          {
            continue;
          }
        }
        // What it clips, in it.
        if (box.ClipsOverflow() || HasClipProperty(box))
        {
          auto childClips = clips;
          if (HasClipProperty(box))
          {
            childClips.push_back({&box, borderBox, true});
          }
          auto contentOffset = borderBox.Location();
          if (box.ClipsOverflow())
          {
            auto scrolled = FragmentScrollOffset(box, scope);
            childClips.push_back({&box, borderBox, false, FragmentSpaceInBorders(child), scrolled});
            contentOffset -= scrolled;
          }
          CollectFlowPositionedFragments(child, contentOffset, positioned, scope, childClips);
          continue;
        }
        CollectFlowPositionedFragments(child, borderBox.Location(), positioned, scope, clips);
      }
      if (groups.size() > 1 && positioned.size() > start + 1)
      {
        PutInlineLayersInTreeOrder(container, groups, positioned);
      }
    }

    void PaintStackingContext(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                              const FragmentPaintScope &scope, float deviceScaleFactor,
                              const layout::Box *inlineBox = nullptr) noexcept;

    void CollectFlowPositionedFragments(const BoxFragment &fragment, LayoutPoint offset,
                                        List<PositionedFragment> &positioned, const FragmentPaintScope &scope,
                                        const List<FragmentOverflowClip> &clips) noexcept
    {
      if (fragment.ColumnSets.empty())
      {
        CollectPositionedFragments(fragment, offset, positioned, scope, nullptr, clips);
        return;
      }
      // A multi-column container's layers paint in each column showing them, moved there and clipped to it,
      // as the render tree's flow thread's do, the clips in it moving with them.
      List<PositionedFragment> inFlow;
      auto columnScope = scope;
      columnScope.ColumnFlow = &fragment;
      CollectPositionedFragments(fragment, offset, inFlow, columnScope);
      auto columns = FragmentColumns(fragment, offset);
      for (const auto &entry : inFlow)
      {
        const auto &box = entry.InlineBox ? *entry.InlineBox : *entry.Fragment->GeneratingBox;
        for (const auto &column : columns)
        {
          auto shown = column.Clip;
          shown.Move(-column.Translation);
          if (!shown.Intersects(entry.BorderBox))
          {
            continue;
          }
          auto copy = entry;
          copy.BorderBox.Move(column.Translation);
          for (auto &clip : copy.Clips)
          {
            clip.BorderBox.Move(column.Translation);
          }
          copy.Clips.push_back({fragment.GeneratingBox.get(), column.Clip, false, {}, {}, true});
          for (auto &clip : OverflowClipsFor(clips, box))
          {
            copy.Clips.push_back(clip);
          }
          positioned.push_back(krys::move(copy));
        }
      }
      // Its spanners' layers, after its flow's, are where they are.
      CollectPositionedFragments(fragment, offset, positioned, scope, nullptr, clips);
    }

    /// @brief The layers under @p fragment, a stacking context at @p offset, or under the inline box @p
    /// inlineBox on its lines, in tree order.
    KRYS_NODISCARD List<PositionedFragment> StackingContextLayers(const BoxFragment &fragment,
                                                                  LayoutPoint offset,
                                                                  const FragmentPaintScope &scope,
                                                                  const layout::Box *inlineBox) noexcept
    {
      List<PositionedFragment> positioned;
      if (inlineBox)
      {
        CollectPositionedFragments(fragment, offset, positioned, scope, inlineBox);
        return positioned;
      }
      const auto &box = *fragment.GeneratingBox;
      auto clips = List<FragmentOverflowClip> {};
      auto contentOffset = offset;
      if (box.ClipsOverflow() || Is<layout::InitialContainingBlock>(box))
      {
        auto scrolled = FragmentScrollOffset(box, scope);
        clips.push_back({&box, LayoutRect(offset, fragment.BorderBoxRect.Size()), false,
                         FragmentSpaceInBorders(fragment), scrolled});
        contentOffset -= scrolled;
      }
      CollectFlowPositionedFragments(fragment, contentOffset, positioned, scope, clips);
      return positioned;
    }

    /// @brief The boxes a box's clip path can be in: its border box, and the others by their distance from
    /// it.
    struct FragmentClipReference
    {
      LayoutRect BorderBox;
      RectEdges<LayoutUnit> Margin;
      RectEdges<LayoutUnit> Border;

      /// @brief From its border box to its content box.
      RectEdges<LayoutUnit> ContentInsets;
    };

    /// @brief Those of @p fragment, whose border box is @p borderBox, or of @p inlineBox on its lines: its
    /// first piece's, as in Chrome.
    /// @see https://github.com/w3c/csswg-drafts/issues/6383
    KRYS_NODISCARD FragmentClipReference FragmentClipReferenceOf(const BoxFragment &fragment,
                                                                 const LayoutRect &borderBox,
                                                                 const layout::Box *inlineBox) noexcept
    {
      if (!inlineBox)
      {
        const auto &content = fragment.ContentBoxRect;
        return {borderBox,
                fragment.Margin,
                FragmentBorderWidths(fragment.GeneratingBox->Style()),
                {content.Y(), borderBox.Width() - content.MaxX(), borderBox.Height() - content.MaxY(),
                 content.X()}};
      }
      const auto &style = inlineBox->Style();
      for (const auto &line : fragment.Lines)
      {
        auto item = std::ranges::find(line.Items, inlineBox,
                                      [](const auto &entry) { return entry.GeneratingBox.get(); });
        if (item == line.Items.end())
        {
          continue;
        }
        auto zoom = style.UsedZoomForLength();
        auto basis = FragmentInlineSize(fragment);
        auto reference =
          FragmentClipReference {item->Rect,
                                 {css::ToUsedKeywordsAsZero<LayoutUnit>(style.MarginTop(), basis, zoom),
                                  css::ToUsedKeywordsAsZero<LayoutUnit>(style.MarginRight(), basis, zoom),
                                  css::ToUsedKeywordsAsZero<LayoutUnit>(style.MarginBottom(), basis, zoom),
                                  css::ToUsedKeywordsAsZero<LayoutUnit>(style.MarginLeft(), basis, zoom)},
                                 FragmentBorderWidths(style),
                                 InlineBoxPadding(style, fragment)};
        reference.BorderBox.MoveBy(borderBox.Location());
        reference.ContentInsets += reference.Border;
        // It doesn't have the sides that later pieces have.
        auto closedEdges = InlineFragmentClosedEdges(*item);
        for (auto side : AllBoxSides)
        {
          if (!closedEdges.At(side))
          {
            reference.Margin.SetAt(side, 0_lu);
            reference.Border.SetAt(side, 0_lu);
            reference.ContentInsets.SetAt(side, 0_lu);
          }
        }
        return reference;
      }
      return {};
    }

    /// @brief Clips @p context to the clip path of @p box, whose reference boxes are @p reference's: a basic
    /// shape in one, the rounded rect of one, or an SVG `<clipPath>`.
    /// @return That `<clipPath>`, if it takes more than one path to clip to: CutToSVGClipPath() has to once
    /// what it clips is painted.
    /// @see https://drafts.csswg.org/css-masking-1/#the-clip-path
    KRYS_NODISCARD const layout::SVGFragment *ApplyFragmentClipPath(GraphicsContext &context,
                                                                    const layout::Box &box,
                                                                    const FragmentClipReference &reference,
                                                                    const FragmentPaintScope &scope,
                                                                    float deviceScaleFactor) noexcept
    {
      const auto &style = box.Style();
      const auto &clipPath = style.ClipPath();
      if (clipPath.IsReference())
      {
        const auto *effects = FragmentEffects(box, scope);
        auto [transform, userBox] = UserSpaceOf(style, reference.BorderBox, deviceScaleFactor);
        if (!effects || !effects->ClipPath || !HasSVGEffectIn(*effects->ClipPath, userBox))
        {
          return nullptr;
        }
        auto shape = SVGClipPathShape(*effects->ClipPath, userBox);
        if (!shape)
        {
          return effects->ClipPath;
        }
        shape->Path.Transform(transform);
        ClipToSVGShape(context, *shape);
        return nullptr;
      }
      if (auto basicShape = clipPath.TryBasicShape())
      {
        auto rect = reference.BorderBox;
        switch (basicShape->ReferenceBox())
        {
          case css::computed::GeometryBox::ContentBox:
          case css::computed::GeometryBox::FillBox:    Contract(rect, reference.ContentInsets); break;
          case css::computed::GeometryBox::PaddingBox: Contract(rect, reference.Border); break;
          case css::computed::GeometryBox::MarginBox:  Expand(rect, reference.Margin); break;
          default:                                     break;
        }
        auto snapped = SnapRectToDevicePixels(rect, deviceScaleFactor);
        context.ClipPath(css::ComputePath(basicShape->GetShape(), snapped, style.UsedZoomForLength()),
                         css::ComputeWindRule(basicShape->GetShape()));
        return nullptr;
      }
      if (auto clipBox = clipPath.TryBox())
      {
        auto rounded = ComputeRoundedRectForBoxShape(clipBox->ReferenceBox(), style, reference.BorderBox,
                                                     reference.Margin, reference.ContentInsets)
                         .PixelSnappedRoundedRectForPainting(deviceScaleFactor);
        Path path;
        path.AddRoundedRect(rounded);
        context.ClipPath(path, WindRule::NonZero);
      }
      return nullptr;
    }

    /// @brief A rectangle around the border box @p borderBox of a box with @p style, and the shadows, border
    /// image and outline it has around it.
    KRYS_NODISCARD LayoutRect FragmentDecorationBounds(const css::ComputedStyle &style,
                                                       const LayoutRect &borderBox) noexcept
    {
      auto bounds = borderBox;
      auto unite = [&](const RectEdges<LayoutUnit> &outsets)
      {
        auto rect = borderBox;
        Expand(rect, outsets);
        bounds.Unite(rect);
      };
      if (!style.BoxShadow().IsNone())
      {
        // By how far its edges move, so what's past the left and top is negative.
        auto extent = css::computed::ShadowOutsetExtent(style.BoxShadow(), style.UsedZoomForLength());
        extent.Top() = -extent.Top();
        extent.Left() = -extent.Left();
        unite(extent);
      }
      if (css::computed::HasBorderImageOutsets(style))
      {
        unite(css::used::BorderImageOutsets(style));
      }
      if (css::used::HasOutlineInVisualOverflow(style))
      {
        unite(RectEdges<LayoutUnit> {LayoutUnit(css::used::OutlineSize(style))});
      }
      return bounds;
    }

    /// @brief A rectangle around all of @p item, text, and its emphasis marks.
    KRYS_NODISCARD LayoutRect FragmentTextBounds(const layout::InlineFragment &item) noexcept
    {
      const auto &style = item.Style();
      auto bounds = item.InkOverflow;
      auto isAbove = FragmentEmphasisMarkIsAbove(style);
      auto mark = isAbove ? style.TextEmphasisStyle().MarkString() : StringAtom {};
      if (mark.View().empty())
      {
        return bounds;
      }
      auto height = LayoutUnit::FromFloatCeil(style.GetFontCascade().FloatEmphasisMarkHeight(mark));
      auto marks = RectEdges<LayoutUnit> {};
      if (auto writingMode = style.GetWritingMode(); writingMode.IsHorizontal())
      {
        (*isAbove ? marks.Top() : marks.Bottom()) = height;
      }
      else
      {
        (*isAbove == writingMode.IsLineOverRight() ? marks.Right() : marks.Left()) = height;
      }
      auto marked = item.Rect;
      Expand(marked, marks);
      bounds.Unite(marked);
      return bounds;
    }

    /// @brief A rectangle around what the inline boxes and text on @p line of @p fragment, which is at
    /// @p offset, paint, or those in the inline box @p layer on it, but for those in layers in it.
    KRYS_NODISCARD LayoutRect FragmentLineInlineBounds(const BoxFragment &fragment,
                                                       const layout::LineFragment &line, LayoutPoint offset,
                                                       const layout::Box *layer) noexcept
    {
      auto bounds = LayoutRect {};
      for (const auto &item : line.Items)
      {
        const auto &itemBox = *item.GeneratingBox;
        auto isText = Is<layout::InlineTextBox>(itemBox);
        if ((!isText && !itemBox.IsInlineBox()) || (layer && !IsInInlineBox(itemBox, *layer))
            || OutermostLayerInlineBox(itemBox, *fragment.GeneratingBox, layer))
        {
          continue;
        }
        bounds.Unite(isText ? FragmentTextBounds(item) : FragmentDecorationBounds(item.Style(), item.Rect));
      }
      if (line.EllipsisRect && !layer)
      {
        bounds.Unite(*line.EllipsisRect);
      }
      if (!bounds.IsEmpty())
      {
        bounds.MoveBy(offset);
      }
      return bounds;
    }

    KRYS_NODISCARD LayoutRect FragmentFlowBounds(const BoxFragment &fragment, LayoutPoint offset,
                                                 const FragmentPaintScope &scope,
                                                 const layout::Box *layer = nullptr) noexcept;

    /// @brief A rectangle around what @p fragment, whose border box is @p borderBox, and its flow paint.
    KRYS_NODISCARD LayoutRect FragmentBounds(const BoxFragment &fragment, const LayoutRect &borderBox,
                                             const FragmentPaintScope &scope) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      auto offset = borderBox.Location();
      auto fromBorderBox = [&](LayoutRect rect)
      {
        rect.MoveBy(offset);
        return rect;
      };
      auto bounds = FragmentDecorationBounds(
        style, fragment.DecorationRect ? fromBorderBox(*fragment.DecorationRect) : borderBox);
      auto flow = FragmentFlowBounds(fragment, offset, scope);
      if (style.OutlineStyle() == css::computed::OutlineStyle::Auto)
      {
        // It's around its content too.
        flow = FragmentDecorationBounds(style, flow);
      }
      bounds.Unite(flow);
      for (const auto &line : fragment.CollapsedBorders)
      {
        bounds.Unite(fromBorderBox(line.Rect));
      }
      if (fragment.SVG)
      {
        bounds.Unite(SVGPaintedBounds(*fragment.SVG, borderBox, fromBorderBox(fragment.ContentBoxRect)));
      }
      return bounds;
    }

    LayoutRect FragmentLineBounds(const BoxFragment &fragment, const layout::LineFragment &line,
                                  LayoutPoint offset, const FragmentPaintScope &scope) noexcept
    {
      auto bounds = FragmentLineInlineBounds(fragment, line, offset, nullptr);
      for (const auto &item : line.Items)
      {
        const auto &box = *item.GeneratingBox;
        if (!box.IsAtomicInlineBox() || OutermostLayerInlineBox(box, *fragment.GeneratingBox, nullptr))
        {
          continue;
        }
        auto it = std::ranges::find(fragment.Children, &box,
                                    [](const auto &child) { return child.GeneratingBox.get(); });
        if (it != fragment.Children.end() && IsAtomicFragment(*it))
        {
          auto borderBox = it->BorderBoxRect;
          borderBox.MoveBy(offset);
          bounds.Unite(FragmentBounds(*it, borderBox, scope));
        }
      }
      return bounds;
    }

    /// @brief A rectangle around the lines under @p fragment, which is at @p offset, in the column @p scope
    /// is painting, but for those in layers and in what clips its overflow.
    KRYS_NODISCARD LayoutRect FragmentColumnLineBounds(const BoxFragment &fragment, LayoutPoint offset,
                                                       const FragmentPaintScope &scope) noexcept
    {
      auto bounds = LayoutRect {};
      if (ClipsOverflowInFlow(fragment) && scope.ColumnFlow != &fragment)
      {
        return bounds;
      }
      if (!IsColumnFlowElsewhere(fragment, scope) && PaintsLinesInColumns(fragment, scope))
      {
        for (const auto &line : fragment.Lines)
        {
          if (IsLineInColumn(fragment, line, offset, scope))
          {
            bounds.Unite(FragmentLineBounds(fragment, line, offset, scope));
          }
        }
      }
      for (const auto &child : fragment.Children)
      {
        if (!IsLayerFragment(child) && !IsAtomicFragment(child)
            && !SkipsFlowChild(fragment, child, scope, nullptr))
        {
          bounds.Unite(
            FragmentColumnLineBounds(child, offset + ToLayoutSize(child.BorderBoxRect.Location()), scope));
        }
      }
      return bounds;
    }

    /// @brief A rectangle around what's painted of the flow under @p fragment, which is at @p offset, or of
    /// what's in the inline box @p layer on its lines, but for the layers in it.
    LayoutRect FragmentFlowBounds(const BoxFragment &fragment, LayoutPoint offset,
                                  const FragmentPaintScope &scope, const layout::Box *layer) noexcept
    {
      const auto &box = *fragment.GeneratingBox;
      auto bounds = LayoutRect {};
      auto clip = layer ? Maybe<LayoutRect> {} : FragmentControlClip(fragment, offset, scope);
      auto isColumnFlow = scope.ColumnFlow == &fragment;
      if (!layer && !isColumnFlow && box.ClipsOverflow())
      {
        auto overflowClip = FragmentOverflowClipRect(
          {&box, LayoutRect(offset, fragment.BorderBoxRect.Size()), false, FragmentSpaceInBorders(fragment)});
        clip = clip ? Intersection(*clip, overflowClip) : overflowClip;
        offset -= FragmentScrollOffset(box, scope);
      }
      if (IsColumnFlowElsewhere(fragment, scope))
      {
        auto columnScope = scope;
        columnScope.ColumnFlow = &fragment;
        for (const auto &[translation, shown] : FragmentColumns(fragment, offset))
        {
          bounds.Unite(Intersection(FragmentFlowBounds(fragment, offset + translation, columnScope), shown));
          columnScope.Column = shown;
          bounds.Unite(FragmentColumnLineBounds(fragment, offset + translation, columnScope));
          columnScope.Column = null;
        }
        for (const auto &rule : FragmentColumnRules(fragment, offset))
        {
          bounds.Unite(rule);
        }
      }
      else
      {
        for (const auto &line : fragment.Lines)
        {
          bounds.Unite(FragmentLineInlineBounds(fragment, line, offset, layer));
        }
      }
      auto legend = LayoutRect {};
      for (const auto &child : fragment.Children)
      {
        if (IsLayerFragment(child) || SkipsFlowChild(fragment, child, scope, layer))
        {
          continue;
        }
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        (child.GeneratingBox->IsRenderedLegend() ? legend : bounds)
          .Unite(FragmentBounds(child, borderBox, scope));
      }
      if (clip)
      {
        bounds.Intersect(*clip);
      }
      bounds.Unite(legend);
      return bounds;
    }

    /// @brief What the `filter` of a box is applied to, and what takes the space that's in to the box's.
    struct FragmentFilter
    {
      AffineTransform Transform;
      layout::FilteredBox Box;

      /// @brief What the box paints is in.
      RectF Bounds;
    };

    /// @brief What the `filter` of @p box, whose border box is @p borderBox, or its first piece's, is applied
    /// to, everything it paints being in @p bounds, from that box's top left: in its user space if any of it
    /// is a `<filter>`, whose lengths scale with its zoom, or else where it is.
    /// @see https://drafts.csswg.org/filter-effects-1/#filter-region
    KRYS_NODISCARD FragmentFilter FragmentFilterOf(const layout::Box &box, const LayoutRect &borderBox,
                                                   const LayoutRect &bounds, const FragmentPaintScope &scope,
                                                   float deviceScaleFactor) noexcept
    {
      const auto &style = box.Style();
      auto filter = FragmentFilter {.Box = {.Style = &style,
                                            .Effects = FragmentEffects(box, scope),
                                            .Zoom = style.UsedZoomForLength().Value}};
      if (style.Filter().HasReferenceFilter())
      {
        auto [transform, userBox] = UserSpaceOf(style, borderBox, deviceScaleFactor);
        filter.Transform = transform;
        filter.Bounds = RectF(EnclosingRectI(RectF(bounds)));
        filter.Bounds.Scale(1 / style.UsedZoom());
        filter.Box.Viewport = userBox.Size();
        filter.Box.Zoom = 1;
      }
      else
      {
        auto painted = bounds;
        painted.MoveBy(borderBox.Location());
        filter.Bounds = RectF(EnclosingRectI(RectF(painted)));
      }
      filter.Box.BoundingBox = filter.Bounds;
      return filter;
    }

    /// @brief What takes the space that @p positioned is painted in to the one it's in, if it has a
    /// transform: it's about its origin in its reference box, its border box or content box. Moves @p
    /// borderBox, its border box, to where it is in the former: at a whole device pixel, but for what's left
    /// of its position.
    /// @see https://drafts.csswg.org/css-transforms-1/#transform-rendering
    KRYS_NODISCARD Maybe<AffineTransform> EnterFragmentTransform(const PositionedFragment &positioned,
                                                                 LayoutRect &borderBox,
                                                                 float deviceScaleFactor) noexcept
    {
      const auto &fragment = *positioned.Fragment;
      const auto &style = fragment.GeneratingBox->Style();
      if (positioned.InlineBox || !css::computed::AffectsTransform(style))
      {
        return null;
      }
      auto reference = style.TransformBox() == css::computed::TransformBox::ContentBox
                         ? fragment.ContentBoxRect
                         : LayoutRect(LayoutPoint {}, borderBox.Size());
      auto data = TransformOperationData(SnapRectToDevicePixels(reference, deviceScaleFactor));
      data.Zoom = style.UsedZoomForLength();
      auto snappedLocation = RoundPointToDevicePixels(borderBox.Location(), deviceScaleFactor);
      borderBox.Move(-LayoutUnit(snappedLocation.X()), -LayoutUnit(snappedLocation.Y()));
      return AffineTransform().Translate(snappedLocation)
             * css::TransformResolver::ComputeTransform(style, data).ToAffineTransform();
    }

    KRYS_NODISCARD LayoutRect FragmentLayerBounds(const PositionedFragment &positioned,
                                                  const LayoutRect &borderBox,
                                                  const FragmentPaintScope &scope,
                                                  float deviceScaleFactor) noexcept;

    /// @brief A rectangle around what PaintPositionedFragment() paints of @p positioned.
    KRYS_NODISCARD LayoutRect PositionedFragmentBounds(const PositionedFragment &positioned,
                                                       const FragmentPaintScope &outerScope,
                                                       float deviceScaleFactor) noexcept
    {
      const auto &fragment = *positioned.Fragment;
      const auto &box = positioned.InlineBox ? *positioned.InlineBox : *fragment.GeneratingBox;
      auto scope = outerScope;
      if (positioned.InlineBox && !fragment.ColumnSets.empty())
      {
        scope.ColumnFlow = &fragment;
      }
      auto borderBox = positioned.BorderBox;
      auto transform = EnterFragmentTransform(positioned, borderBox, deviceScaleFactor);
      auto bounds = LayoutRect {};
      if (box.Style().Filter().IsNone())
      {
        bounds = FragmentLayerBounds(positioned, borderBox, scope, deviceScaleFactor);
      }
      else
      {
        auto reference = FragmentClipReferenceOf(fragment, borderBox, positioned.InlineBox).BorderBox;
        auto fromReference = borderBox;
        fromReference.MoveBy(-reference.Location());
        bounds = FragmentLayerBounds(positioned, fromReference, scope, deviceScaleFactor);
        auto filter = FragmentFilterOf(box, reference, bounds, scope, deviceScaleFactor);
        bounds.MoveBy(reference.Location());
        switch (FilterEffectOn(filter.Box))
        {
          case layout::FilterEffect::None: break;
          case layout::FilterEffect::Filters:
            bounds = EnclosingLayoutRect(filter.Transform.MapRect(FilteredBounds(filter.Box, filter.Bounds)));
            break;
          case layout::FilterEffect::Hides: return {};
        }
      }
      if (!positioned.InlineBox && HasClipProperty(box))
      {
        bounds.Intersect(FragmentClipPropertyRect(box.Style(), borderBox));
      }
      if (transform)
      {
        bounds = EnclosingLayoutRect(transform->MapRect(RectF(bounds)));
      }
      for (const auto &clip : positioned.Clips)
      {
        bounds.Intersect(FragmentOverflowClipRect(clip));
      }
      return bounds;
    }

    /// @brief A rectangle around what's painted of @p positioned, whose border box is @p borderBox in the
    /// space its transform takes it from, and the layers in it, before its filter.
    LayoutRect FragmentLayerBounds(const PositionedFragment &positioned, const LayoutRect &borderBox,
                                   const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      const auto &fragment = *positioned.Fragment;
      const auto *inlineBox = positioned.InlineBox;
      auto bounds = inlineBox ? FragmentFlowBounds(fragment, borderBox.Location(), scope, inlineBox)
                              : FragmentBounds(fragment, borderBox, scope);
      if (EstablishesStackingContext(inlineBox ? *inlineBox : *fragment.GeneratingBox))
      {
        for (const auto &layer : StackingContextLayers(fragment, borderBox.Location(), scope, inlineBox))
        {
          bounds.Unite(PositionedFragmentBounds(layer, scope, deviceScaleFactor));
        }
      }
      return bounds;
    }

    /// @brief Whether the mask of a box with @p style and the border box @p borderBox, if it has one, has an
    /// effect on it: whether it's more than `<mask>`s that don't, of those in @p effects.
    KRYS_NODISCARD bool IsFragmentMasked(const css::ComputedStyle &style, const layout::SVGEffects *effects,
                                         const LayoutRect &borderBox) noexcept
    {
      return HasFragmentMask(style)
             && (!effects || effects->Masks.empty() || style.MaskBorderSource().TryStyleImage()
                 || std::ranges::any_of(effects->Masks, [&](const layout::SVGFragment *mask)
                                        { return !mask || HasSVGEffectIn(*mask, RectF(borderBox)); }));
    }

    /// @brief Masks what's been painted of @p positioned, whose border box is @p borderBox, by its mask
    /// layers and mask border, drawn into a layer of their own composited onto it with destination-in; an
    /// inline box's, piece by piece, and the blocks inside it as pieces of their own.
    void PaintFragmentMask(GraphicsContext &context, const PositionedFragment &positioned,
                           const LayoutRect &borderBox, const FragmentPaintScope &scope,
                           float deviceScaleFactor) noexcept
    {
      const auto &fragment = *positioned.Fragment;
      const auto &box = positioned.InlineBox ? *positioned.InlineBox : *fragment.GeneratingBox;
      const auto &style = box.Style();
      auto area = FragmentBackgroundArea {};
      area.LayersStyle = &style;
      area.BoxStyle = &style;
      area.IsMask = true;
      area.Effects = FragmentEffects(box, scope);
      auto paintLayers = [&](const LayoutRect &rect)
      {
        area.Rect = rect;
        area.ImageRect = rect;
        PaintFragmentBackground(context, area, scope, deviceScaleFactor);
      };
      GraphicsContextStateSaver stateSaver(context);
      context.SetCompositeOperation(CompositeOperator::DestinationIn);
      context.BeginTransparencyLayer(1);
      context.SetCompositeOperation(CompositeOperator::SourceOver);
      if (positioned.InlineBox)
      {
        // A block's piece has none of its sides.
        area.ClosedEdges = RectEdges<bool> {false};
        for (const auto &line : fragment.Lines)
        {
          for (const auto &item : line.Items)
          {
            if (item.GeneratingBox.get() != positioned.InlineBox)
            {
              continue;
            }
            auto itemRect = line.HeldBlock ? line.LineBoxRect : item.Rect;
            itemRect.MoveBy(borderBox.Location());
            if (line.HeldBlock)
            {
              paintLayers(itemRect);
              continue;
            }
            PaintInlineBoxBackground(context, fragment, borderBox.Location(), item, itemRect, scope,
                                     deviceScaleFactor, false, true);
            if (item.IsFirstForBox && item.IsLastForBox)
            {
              BorderPainter(context, deviceScaleFactor)
                .PaintNinePieceImage(itemRect, style, style.MaskBorder(), CompositeOperator::SourceOver);
            }
            else if (style.MaskBorderSource().TryStyleImage())
            {
              PaintInlineNinePieceStrip(context, fragment, item, itemRect, style.MaskBorder(),
                                        deviceScaleFactor, false);
            }
          }
        }
      }
      else
      {
        area.Border = FragmentBorderWidths(style);
        area.Padding = FragmentPadding(fragment, borderBox.Size(), area.Border);
        paintLayers(borderBox);
        BorderPainter(context, deviceScaleFactor)
          .PaintNinePieceImage(borderBox, style, style.MaskBorder(), CompositeOperator::SourceOver);
      }
      context.EndTransparencyLayer();
    }

    /// @brief Paints the canvas, over all of @p canvas: with the background of the root element, or of the
    /// body, its images positioned in the root element, whose fragment is @p fragment and border box @p
    /// borderBox.
    /// @see https://drafts.csswg.org/css-backgrounds-3/#root-background
    void PaintCanvasBackground(GraphicsContext &context, const BoxFragment &fragment,
                               const LayoutRect &borderBox, const LayoutRect &canvas,
                               const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      auto area = FragmentBackgroundArea {};
      area.LayersStyle = &scope.CanvasBackgroundBox->Style();
      area.BoxStyle = &fragment.GeneratingBox->Style();
      area.Rect = canvas;
      area.ImageRect = canvas;
      area.Border = FragmentBorderWidths(*area.BoxStyle);
      area.Padding = FragmentPadding(fragment, borderBox.Size(), area.Border);
      area.PositioningBox = borderBox;
      PaintFragmentBackground(context, area, scope, deviceScaleFactor);
    }

    /// @brief Paints @p positioned, a layer: within its transform, and as a group at its opacity, blended
    /// into what's under it by its blend mode; as a stacking context if it establishes one, or else with the
    /// layers in it left to the stacking context it's in.
    /// @see https://drafts.csswg.org/css-transforms-1/#transform-rendering
    /// @see https://drafts.csswg.org/css-color-4/#transparency
    /// @see https://drafts.csswg.org/compositing-1/#mix-blend-mode
    void PaintPositionedFragment(GraphicsContext &context, const PositionedFragment &positioned,
                                 const FragmentPaintScope &outerScope, float deviceScaleFactor) noexcept
    {
      const auto &fragment = *positioned.Fragment;
      const auto &box = positioned.InlineBox ? *positioned.InlineBox : *fragment.GeneratingBox;
      const auto &style = box.Style();
      auto borderBox = positioned.BorderBox;
      auto scope = outerScope;
      if (positioned.InlineBox && !fragment.ColumnSets.empty())
      {
        // It's on the lines of a multi-column container, in one of its columns.
        scope.ColumnFlow = &fragment;
      }
      auto clip = [&](GraphicsContext &clipped)
      {
        for (const auto &overflowClip : positioned.Clips)
        {
          ApplyFragmentOverflowClip(clipped, overflowClip, deviceScaleFactor);
        }
      };
      GraphicsContextStateSaver stateSaver(context);
      // The canvas is in the root element's group, which the viewport doesn't clip then, only what's on it.
      auto isRoot = box.IsDocumentBox();
      if (!isRoot)
      {
        clip(context);
      }
      auto canvasScope = scope;
      auto fromParent = Maybe<AffineTransform> {};
      if (auto transform = EnterFragmentTransform(positioned, borderBox, deviceScaleFactor))
      {
        fromParent = transform->Inverse();
        if (!fromParent)
        {
          return;
        }
        context.ConcatTransform(*transform);
        scope.IsTransformed = true;
        // The root's fixed backgrounds are transformed with it.
        canvasScope.View = EnclosingLayoutRect(fromParent->MapRect(RectF(scope.View)));
        canvasScope.Viewport.Move(borderBox.Location() - positioned.BorderBox.Location());
      }
      if (!positioned.InlineBox && HasClipProperty(box))
      {
        ApplyFragmentOverflowClip(context, {&box, borderBox, true}, deviceScaleFactor);
      }
      auto clipReference = FragmentClipReferenceOf(fragment, borderBox, positioned.InlineBox);
      auto filter = Maybe<FragmentFilter> {};
      if (!style.Filter().IsNone())
      {
        // From its top left, so that what fraction of a pixel that's at makes no difference.
        auto origin = clipReference.BorderBox.Location();
        auto fromOrigin = borderBox;
        fromOrigin.MoveBy(-origin);
        auto bounds = FragmentLayerBounds(positioned, fromOrigin, scope, deviceScaleFactor);
        if (isRoot && HasFragmentBackground(scope.CanvasBackgroundBox->Style()))
        {
          auto view = canvasScope.View;
          view.MoveBy(-origin);
          bounds.Unite(view);
        }
        filter = FragmentFilterOf(box, clipReference.BorderBox, bounds, scope, deviceScaleFactor);
        switch (FilterEffectOn(filter->Box))
        {
          case layout::FilterEffect::None:    filter.reset(); break;
          case layout::FilterEffect::Filters: break;
          case layout::FilterEffect::Hides:   return;
        }
      }
      const auto *clipPath = ApplyFragmentClipPath(context, box, clipReference, scope, deviceScaleFactor);
      auto blendMode = style.MixBlendMode();
      auto masks = IsFragmentMasked(style, FragmentEffects(box, scope), clipReference.BorderBox);
      auto groups = !style.Opacity().IsOpaque() || blendMode != css::computed::MixBlendMode::Normal || masks
                    || clipPath || IsolatesBlending(box, scope);
      if (groups)
      {
        // It's blended as a whole, not what's in it.
        context.SetCompositeOperation(context.CompositeOperation(), css::ConvertToPlatform(blendMode));
        context.BeginTransparencyLayer(style.Opacity().Value.Value);
        context.SetCompositeOperation(context.CompositeOperation(), BlendMode::Normal);
      }
      auto paintContent = [&](GraphicsContext &contentContext)
      {
        if (isRoot)
        {
          PaintCanvasBackground(contentContext, fragment, borderBox, canvasScope.View, canvasScope,
                                deviceScaleFactor);
          // The viewport isn't transformed with it.
          if (fromParent)
          {
            contentContext.ConcatTransform(*fromParent);
          }
          clip(contentContext);
          if (fromParent)
          {
            contentContext.ConcatTransform(*fromParent->Inverse());
          }
        }
        if (positioned.InlineBox)
        {
          if (EstablishesStackingContext(box))
          {
            PaintStackingContext(contentContext, fragment, borderBox.Location(), scope, deviceScaleFactor,
                                 &box);
          }
          else
          {
            PaintInlineLayerFlow(contentContext, fragment, borderBox.Location(), box, scope,
                                 deviceScaleFactor);
          }
          return;
        }
        PaintBoxDecorations(contentContext, fragment, borderBox, scope, deviceScaleFactor);
        if (EstablishesStackingContext(box))
        {
          PaintStackingContext(contentContext, fragment, borderBox.Location(), scope, deviceScaleFactor);
        }
        else
        {
          // With the layers in it left to the stacking context it's in.
          PaintLayerFlow(contentContext, fragment, borderBox.Location(), borderBox, scope, deviceScaleFactor);
        }
      };
      {
        GraphicsContextStateSaver contentStateSaver(context, isRoot || filter);
        if (filter)
        {
          context.ConcatTransform(filter->Transform);
          PaintFiltered(context, filter->Box, filter->Bounds, deviceScaleFactor,
                        [&](GraphicsContext &filteredContext)
                        {
                          GraphicsContextStateSaver filteredStateSaver(filteredContext);
                          filteredContext.ConcatTransform(*filter->Transform.Inverse());
                          paintContent(filteredContext);
                        });
        }
        else
        {
          paintContent(context);
        }
      }
      if (masks)
      {
        PaintFragmentMask(context, positioned, borderBox, scope, deviceScaleFactor);
      }
      if (clipPath)
      {
        GraphicsContextStateSaver clipStateSaver(context);
        auto [transform, userBox] = UserSpaceOf(style, clipReference.BorderBox, deviceScaleFactor);
        context.ConcatTransform(transform);
        CutToSVGClipPath(context, *clipPath, userBox);
      }
      if (groups)
      {
        context.EndTransparencyLayer();
      }
    }

    /// @brief Paints what's under @p fragment, which is at @p offset, as a stacking context: the layers with
    /// negative z-indices, then the block flow, then the other layers, from the lowest z-index up, and in
    /// tree order for the same z-index. For an inline box @p inlineBox on its lines, only what's in that.
    /// @see https://www.w3.org/TR/CSS2/zindex.html#painting-order
    void PaintStackingContext(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                              const FragmentPaintScope &scope, float deviceScaleFactor,
                              const layout::Box *inlineBox) noexcept
    {
      auto positioned = StackingContextLayers(fragment, offset, scope, inlineBox);
      std::ranges::stable_sort(positioned, {}, &PositionedFragment::ZIndex);
      auto firstNonNegative =
        std::ranges::find_if(positioned, [](const auto &item) { return item.ZIndex >= 0; });
      for (auto it = positioned.begin(); it != firstNonNegative; ++it)
      {
        PaintPositionedFragment(context, *it, scope, deviceScaleFactor);
      }
      if (inlineBox)
      {
        PaintInlineLayerFlow(context, fragment, offset, *inlineBox, scope, deviceScaleFactor);
      }
      else
      {
        PaintLayerFlow(context, fragment, offset, LayoutRect(offset, fragment.BorderBoxRect.Size()), scope,
                       deviceScaleFactor);
      }
      for (auto it = firstNonNegative; it != positioned.end(); ++it)
      {
        PaintPositionedFragment(context, *it, scope, deviceScaleFactor);
      }
    }
  }

  namespace
  {
    /// @brief Adds the boxes that isolate what blends under @p fragment, or on its lines: for each box with
    /// a blend mode, the one whose stacking context it's in, and the outermost `<svg>`s with some in them.
    void FindIsolatedBoxes(const BoxFragment &fragment, HashSet<const layout::Box *> &isolatedBoxes) noexcept
    {
      auto find = [&](const layout::Box &box)
      {
        if (box.Style().MixBlendMode() == css::computed::MixBlendMode::Normal)
        {
          return;
        }
        const auto *ancestor = &box.Parent();
        while (!Is<layout::InitialContainingBlock>(*ancestor) && !EstablishesStackingContext(*ancestor))
        {
          ancestor = &ancestor->Parent();
        }
        isolatedBoxes.insert(ancestor);
      };
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          if (item.GeneratingBox->IsInlineBox())
          {
            find(*item.GeneratingBox);
          }
        }
      }
      for (const auto &child : fragment.Children)
      {
        find(*child.GeneratingBox);
        if (child.SVG && HasBlendedContent(child.SVG->Content))
        {
          isolatedBoxes.insert(child.GeneratingBox.get());
        }
        FindIsolatedBoxes(child, isolatedBoxes);
      }
    }
  }

  namespace
  {
    /// @brief Paints the overlay scrollbars under @p fragment, which is at @p offset, over everything else,
    /// as the render tree paints them in a pass of their own: each scroll container's within the clips of the
    /// boxes clipping it (@p clips and those under them), where they're scrolled to.
    void PaintOverlayScrollbars(GraphicsContext &context, const BoxFragment &fragment, LayoutPoint offset,
                                const FragmentPaintScope &scope, const List<FragmentOverflowClip> &clips,
                                float deviceScaleFactor) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        const auto &box = *child.GeneratingBox;
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        borderBox.Move(UnscrolledOffsetFor(clips, box) + ViewportUnscrolledOffsetFor(box, scope));
        if (box.IsScrollContainer() && IsFragmentVisible(box.Style()))
        {
          GraphicsContextStateSaver stateSaver(context);
          for (const auto &clip : OverflowClipsFor(clips, box))
          {
            ApplyFragmentOverflowClip(context, clip, deviceScaleFactor);
          }
          PaintFragmentScrollbars(context, child, borderBox, scope, true);
        }
        auto childClips = clips;
        auto contentOffset = borderBox.Location();
        if (HasClipProperty(box))
        {
          childClips.push_back({&box, borderBox, true});
        }
        if (box.ClipsOverflow())
        {
          auto scrolled = FragmentScrollOffset(box, scope);
          childClips.push_back({&box, borderBox, false, FragmentSpaceInBorders(child), scrolled});
          contentOffset -= scrolled;
        }
        PaintOverlayScrollbars(context, child, contentOffset, scope, childClips, deviceScaleFactor);
      }
    }
  }

  namespace
  {
    /// @brief Whether there's a sticky box under @p fragment, or on its lines.
    KRYS_NODISCARD bool HasStickyFragments(const BoxFragment &fragment) noexcept
    {
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          if (item.GeneratingBox->IsStickyPositioned())
          {
            return true;
          }
        }
      }
      return std::ranges::any_of(
        fragment.Children, [](const BoxFragment &child)
        { return child.GeneratingBox->IsStickyPositioned() || HasStickyFragments(child); });
    }

    /// @brief The view @p root, the initial containing block's fragment, is laid out in: it, and the
    /// viewport's scrollbars beside it.
    KRYS_NODISCARD LayoutRect ViewRect(const BoxFragment &root) noexcept
    {
      const auto &space = root.ScrollbarSpace;
      auto rect = root.BorderBoxRect;
      return LayoutRect(rect.X() - space.Left(), rect.Y() - space.Top(),
                        rect.Width() + space.Left() + space.Right(),
                        rect.Height() + space.Top() + space.Bottom());
    }

    /// @brief Paints the viewport's scrollbars, over everything else, as the render tree's frame view paints
    /// them: along the bottom and the end of the view, with the corner between them, styled by the root
    /// element, with thumbs for how much of the document shows and how far it's scrolled.
    void PaintViewportScrollbars(GraphicsContext &context, const BoxFragment &root,
                                 const FragmentPaintScope &scope) noexcept
    {
      auto vertical = root.HasVerticalScrollbar;
      auto horizontal = root.HasHorizontalScrollbar;
      if (!vertical && !horizontal)
      {
        return;
      }
      auto &theme = ScrollbarTheme::Theme();
      auto overlay = theme.UsesOverlayScrollbars();
      const auto *rootElement = root.Children.empty() ? nullptr : root.Children.front().GeneratingBox.get();
      const auto *rootStyle = rootElement && rootElement->IsDocumentBox() ? &rootElement->Style() : nullptr;
      auto widthStyle = rootStyle
                          ? css::ToPlatform<css::computed::ScrollbarWidth> {}(rootStyle->ScrollbarWidth())
                          : ScrollbarWidth::Auto;
      auto thickness = theme.ScrollbarThickness(widthStyle);
      auto occupied = overlay ? 0 : thickness;
      auto view = SnappedRectI(ViewRect(root));
      auto onLeft = rootStyle && css::computed::ShouldPlaceVerticalScrollbarOnLeft(*rootStyle);
      auto colours = rootStyle ? css::used::ScrollbarColor(*rootStyle) : Maybe<ScrollbarColor> {};
      auto &document = scope.Tree->GetDocument();
      auto dark = rootStyle && rootStyle->HasExplicitlySetColorScheme()
                    ? document.UseDarkAppearance(rootStyle)
                    : document.UseDarkAppearance(nullptr);
      auto state = scope.ScrollStates->find(root.GeneratingBox.get());
      auto opacity = state == scope.ScrollStates->end() ? 1.f : state->second.OverlayScrollbarOpacity;
      auto scrolled = FragmentScrollOffset(*root.GeneratingBox, scope);
      auto documentRect = SnappedRectI(root.ScrollableOverflow);
      auto visible = SnappedRectI(root.BorderBoxRect).Size();
      auto paintScrollbar = [&](const RectI &rect, ScrollbarOrientation orientation, int32 visibleSize,
                                int32 totalSize, float position)
      {
        auto enabled = totalSize > visibleSize;
        auto trackLength = orientation == ScrollbarOrientation::Horizontal ? rect.Width() : rect.Height();
        auto [thumbPosition, thumbLength] =
          theme.ThumbPositionAndLength(trackLength, visibleSize, totalSize, position, widthStyle, enabled);
        theme.PaintScrollbar(context,
                             {.Rect = rect,
                              .Orientation = orientation,
                              .WidthStyle = widthStyle,
                              .Enabled = enabled,
                              .Opacity = opacity,
                              .ThumbPosition = thumbPosition,
                              .ThumbLength = thumbLength,
                              .OnLeft = onLeft,
                              .DarkAppearance = dark,
                              .Colours = colours},
                             rect);
      };
      if (horizontal)
      {
        auto x = onLeft && vertical ? occupied : 0;
        paintScrollbar(
          RectI(view.X() + x, view.MaxY() - thickness, view.Width() - (vertical ? occupied : 0), thickness),
          ScrollbarOrientation::Horizontal, visible.Width(), documentRect.Width(),
          (scrolled.Width() - root.ScrollableOverflow.X() + root.BorderBoxRect.X()).ToFloat());
      }
      if (vertical)
      {
        paintScrollbar(RectI(onLeft ? view.X() : view.MaxX() - thickness, view.Y(), thickness,
                             view.Height() - (horizontal ? occupied : 0)),
                       ScrollbarOrientation::Vertical, visible.Height(), documentRect.Height(),
                       (scrolled.Height() - root.ScrollableOverflow.Y() + root.BorderBoxRect.Y()).ToFloat());
      }
      if (!overlay && vertical && horizontal)
      {
        theme.PaintScrollCornerRect(
          context,
          RectI(onLeft ? view.X() : view.MaxX() - thickness, view.MaxY() - thickness, thickness, thickness),
          colours);
      }
    }
  }

  void PaintSVGMaskLayers(GraphicsContext &context, const layout::SVGFragment &fragment,
                          float deviceScaleFactor) noexcept
  {
    const auto &style = fragment.GeneratingBox->Style();
    auto objectBoundingBox = fragment.ObjectBoundingBox.value_or(RectF {});
    auto boxFor = [&](css::computed::FillBox box)
    {
      switch (box)
      {
        case css::computed::FillBox::BorderBox:
        case css::computed::FillBox::StrokeBox: return LayoutRect(SVGStrokeBoundingBox(fragment));
        case css::computed::FillBox::ViewBox:   return LayoutRect(RectF({}, fragment.NearestViewport));
        case css::computed::FillBox::NoClip:    return LayoutRect(context.ClipBounds());
        default:                                return LayoutRect(objectBoundingBox);
      }
    };
    GraphicsContextStateSaver stateSaver(context);
    context.SetCompositeOperation(CompositeOperator::DestinationIn);
    context.BeginTransparencyLayer(1);
    context.SetCompositeOperation(CompositeOperator::SourceOver);
    PaintMaskLayers(
      context, style.MaskLayers(), fragment.References ? &fragment.References->Effects : nullptr,
      [&](const css::computed::MaskLayer &layer, const layout::SVGFragment *mask,
          CompositeOperator compositeOperator)
      {
        if (mask)
        {
          if (HasSVGEffectIn(*mask, objectBoundingBox))
          {
            PaintSVGMask(context, *mask, objectBoundingBox, layer.GetMaskMode(), compositeOperator,
                         deviceScaleFactor);
          }
          return;
        }
        // `border-box` is its stroke box to clip to, but its fill box to position images in.
        auto origin = layer.GetOrigin();
        auto area = FragmentBackgroundArea {};
        area.LayersStyle = &style;
        area.BoxStyle = &style;
        area.PositioningBox =
          boxFor(origin == css::computed::FillBox::BorderBox ? css::computed::FillBox::FillBox : origin);
        area.Rect = boxFor(layer.GetClip());
        area.ImageRect = area.Rect;
        area.ImageRect.Unite(*area.PositioningBox);
        // None of them are snapped to pixels.
        PaintFragmentBackgroundLayer(context, area, layer, false, Colour(), FragmentPaintScope {},
                                     static_cast<float>(FixedPointDenominator), compositeOperator);
      });
    context.EndTransparencyLayer();
  }

  void PaintFragmentTree(const layout::BoxTree &tree, const layout::BoxFragment &laidOut,
                         GraphicsContext &context, const FragmentScrollStates &scrollStates,
                         float deviceScaleFactor) noexcept
  {
    // Sticky boxes are where scrolling has moved them to.
    Maybe<BoxFragment> stuck;
    if (HasStickyFragments(laidOut))
    {
      stuck = laidOut;
      layout::ApplyStickyPositions(*stuck,
                                   [&](const layout::Box &box)
                                   {
                                     auto it = scrollStates.find(&box);
                                     return it == scrollStates.end()
                                              ? LayoutSize {}
                                              : LayoutSize(LayoutUnit(it->second.Position.X()),
                                                           LayoutUnit(it->second.Position.Y()));
                                   });
    }
    const auto &root = stuck ? *stuck : laidOut;
    Maybe<Pair<dom::BoundaryPoint, dom::BoundaryPoint>> selection;
    Maybe<FragmentSelectionStates> selectionStates;
    if (auto range = tree.GetDocument().Selection().PaintedRange())
    {
      selection.emplace(FragmentBoundaryPoint(range->first), FragmentBoundaryPoint(range->second));
      selectionStates = CollectFragmentSelectionStates(tree, range->first, range->second);
      CollectFragmentSelectionGeometry(*selectionStates, root, {});
    }
    auto scope = FragmentPaintScope {CanvasBackgroundBox(root),
                                     root.BorderBoxRect,
                                     &tree,
                                     &scrollStates,
                                     &selection,
                                     selectionStates ? &*selectionStates : nullptr};
    scope.Effects = root.BoxEffects.get();
    scope.View = ViewRect(root);
    HashSet<const layout::Box *> isolatedBoxes;
    FindIsolatedBoxes(root, isolatedBoxes);
    scope.IsolatedBoxes = &isolatedBoxes;
    PaintStackingContext(context, root, {}, scope, deviceScaleFactor);
    auto viewportScroll = FragmentScrollOffset(*root.GeneratingBox, scope);
    if (ScrollbarTheme::Theme().UsesOverlayScrollbars())
    {
      PaintOverlayScrollbars(context, root, root.BorderBoxRect.Location() - viewportScroll, scope,
                             {{root.GeneratingBox.get(), root.BorderBoxRect, false, {}, viewportScroll}},
                             deviceScaleFactor);
    }
    PaintViewportScrollbars(context, root, scope);
  }
}
