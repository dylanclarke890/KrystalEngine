#include "Krystal.Web/Painting/Layers/StackingContexts.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Floats/BoxLayoutShape.hpp"
#include "Krystal.Web/BoxLayout/FormattingContext.hpp"
#include "Krystal.Web/BoxLayout/Positioned/AnchorScroll.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/MixBlendMode.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/Transforms/TransformResolver.hpp"
#include "Krystal.Web/CSS/Transforms/Used/Perspective.hpp"
#include "Krystal.Web/CSS/Transforms/Used/TransformStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Painting/Boxes/BackgroundPainting.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/Boxes/BoxDecorations.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/Effects/BoxEffects.hpp"
#include "Krystal.Web/Painting/Effects/FilterPainter.hpp"
#include "Krystal.Web/Painting/Effects/TransformOperationData.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/FlowPainting.hpp"
#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/ScrollerLayers.hpp"
#include "Krystal.Web/Painting/SVG/SVGPainter.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <ranges>

namespace krys::web::painting
{
  namespace
  {
    /// @brief What a box's own transform is, and about where in the space it's given for.
    struct PlacedTransform
    {
      PointF Location;
      TransformationMatrix Matrix;
      PointF Origin;
    };

    /// @brief The transform of @p positioned, if it has one, whose border box @p borderBox is moved to where
    /// it is in it.
    KRYS_NODISCARD Maybe<PlacedTransform> PlaceTransform(const PositionedFragment &positioned,
                                                         LayoutRect &borderBox,
                                                         const FragmentPaintScope &scope,
                                                         float deviceScaleFactor) noexcept
    {
      const auto &fragment = *positioned.Fragment;
      const auto &style = fragment.GeneratingBox->Style();
      if (positioned.InlineBox || !css::computed::AffectsTransform(style))
      {
        return null;
      }
      auto reference = TransformReferenceBoxOf(fragment, style.TransformBox());
      auto data = TransformOperationData(SnapRectToDevicePixels(reference, deviceScaleFactor));
      data.Zoom = style.UsedZoomForLength();
      if (scope.MotionPaths)
      {
        if (auto motionPath = scope.MotionPaths->find(&fragment); motionPath != scope.MotionPaths->end())
        {
          data.MotionPathData = motionPath->second;
        }
      }
      auto snappedLocation = RoundPointToDevicePixels(borderBox.Location(), deviceScaleFactor);
      borderBox.Move(-LayoutUnit(snappedLocation.X()), -LayoutUnit(snappedLocation.Y()));
      const auto origin = css::TransformResolver::ComputeTransformOrigin(
        style, RectF(SnapRectToDevicePixels(reference, deviceScaleFactor)));
      return PlacedTransform {PointF(snappedLocation), css::TransformResolver::ComputeTransform(style, data),
                              PointF(origin.X(), origin.Y())};
    }
  }

  Maybe<AffineTransform> EnterFragmentTransform(const PositionedFragment &positioned, LayoutRect &borderBox,
                                                const FragmentPaintScope &scope,
                                                float deviceScaleFactor) noexcept
  {
    const auto placed = PlaceTransform(positioned, borderBox, scope, deviceScaleFactor);
    return placed ? Maybe<AffineTransform>(AffineTransform().Translate(placed->Location)
                                           * placed->Matrix.ToAffineTransform())
                  : null;
  }

  namespace
  {
    /// @brief The perspective that the parent of @p positioned has it in.
    KRYS_NODISCARD Maybe<TransformationMatrix> PerspectiveOn(const PositionedFragment &positioned) noexcept
    {
      if (!positioned.PerspectiveOrigin)
      {
        return null;
      }
      const auto &origin = *positioned.PerspectiveOrigin;
      auto matrix = TransformationMatrix {};
      matrix.Translate(origin.X(), origin.Y());
      matrix.ApplyPerspective(
        css::used::Perspective(layout::NamedParentOf(*positioned.Fragment->GeneratingBox).Style()));
      matrix.Translate(-origin.X(), -origin.Y());
      return matrix;
    }

    /// @brief Whether what @p placed has of @p positioned's own transform, or what's in it, leaves the plane
    /// it's in, so that perspective shows.
    KRYS_NODISCARD bool LeavesPlane(const PositionedFragment &positioned,
                                    const Maybe<PlacedTransform> &placed) noexcept
    {
      return (placed && !placed->Matrix.IsAffine())
             || css::used::Preserves3D(positioned.Fragment->GeneratingBox->Style());
    }
  }

  Maybe<TransformationMatrix> EnterFragmentTransform3D(const PositionedFragment &positioned,
                                                       LayoutRect &borderBox, const FragmentPaintScope &scope,
                                                       float deviceScaleFactor) noexcept
  {
    const auto placed = PlaceTransform(positioned, borderBox, scope, deviceScaleFactor);
    const auto perspective = LeavesPlane(positioned, placed) ? PerspectiveOn(positioned) : null;
    if (!placed)
    {
      return perspective;
    }
    const auto own = TransformationMatrix(AffineTransform().Translate(placed->Location)) * placed->Matrix;
    return perspective ? *perspective * own : own;
  }

  namespace
  {
    /// @brief Whether @p fragment is a scroll container whose content a layer scrolls or a canvas that one
    /// shows, or has one in its flow.
    KRYS_NODISCARD bool HoldsLayeredContent(const layout::BoxFragment &fragment,
                                            const FragmentPaintScope &scope) noexcept
    {
      const auto *scrollers = scope.Scrollers;
      return scrollers
             && (scrollers->Fragments.contains(&fragment) || scrollers->Canvases.contains(&fragment)
                 || scrollers->Parents.contains(&fragment));
    }

    /// @brief Whether a box in @p fragment, a stacking context at @p offset, or the content of a scroll
    /// container that's in it or is it, is to have a piece of its own.
    KRYS_NODISCARD bool HoldsOwnPieces(const layout::BoxFragment &fragment, LayoutPoint offset,
                                       const FragmentPaintScope &scope) noexcept
    {
      if (HoldsLayeredContent(fragment, scope))
      {
        return true;
      }
      List<PositionedFragment> found;
      return fragment.HoldsLayers
             && std::ranges::any_of(
               PaintedLayersOf(fragment, offset, scope, nullptr, found),
               [&](const PositionedFragment &layer)
               {
                 if (layer.InlineBox)
                 {
                   return false;
                 }
                 const auto &box = *layer.Fragment->GeneratingBox;
                 return IsOwnFragmentPiece(box) || HoldsLayeredContent(*layer.Fragment, scope)
                        || (EstablishesStackingContext(box)
                            && HoldsOwnPieces(*layer.Fragment, layer.BorderBox.Location(), scope));
               });
    }

    /// @brief Whether @p positioned does something to all of what's painted in it, which has a box with a
    /// piece of its own, that its layer can do to theirs.
    // FIXME: Filters and blending.
    KRYS_NODISCARD bool AffectsOwnPieces(const PositionedFragment &positioned,
                                         const FragmentPaintScope &scope) noexcept
    {
      const auto &box = *positioned.Fragment->GeneratingBox;
      const auto &style = box.Style();
      return !positioned.InlineBox && !box.IsDocumentBox() && EstablishesStackingContext(box)
             && (!style.Opacity().IsOpaque() || css::computed::AffectsTransform(style)
                 || css::used::Preserves3D(style) || !positioned.Clips.empty()
                 || css::computed::HasMask(style) || !style.ClipPath().IsNone())
             && style.Filter().IsNone() && style.MixBlendMode() == css::computed::MixBlendMode::Normal
             && !IsolatesBlending(box, scope)
             && HoldsOwnPieces(*positioned.Fragment, positioned.BorderBox.Location(), scope);
    }

    void PaintPositionedFragment(GraphicsContext &context, const PositionedFragment &positioned,
                                 const FragmentPaintScope &outerScope, float deviceScaleFactor,
                                 bool isInOwnLayer = false) noexcept;

    /// @brief Paints @p positioned as a piece of its own, whose layer has its transform and effects. If it
    /// stays in the view, the page that it's in is scrolled @p staysBy.
    void PaintOwnFragment(GraphicsContext &, const PositionedFragment &positioned,
                          const FragmentPaintScope &outerScope, float deviceScaleFactor,
                          const Maybe<SizeF> &staysBy = null) noexcept
    {
      const auto &fragment = *positioned.Fragment;
      const auto &box = *fragment.GeneratingBox;
      const auto &style = box.Style();
      const auto &borderBox = positioned.BorderBox;
      auto *pieces = outerScope.Pieces;
      // What's in it may have pieces of its own, or be scrolled into it, which are found wherever they are.
      const auto holdsPieces = fragment.HoldsLayers || HoldsLayeredContent(fragment, outerScope);
      if (!holdsPieces && pieces->SkipKept(box))
      {
        return;
      }
      auto layerFilters = LayerFiltersOf(style);
      auto backdropFilters = LayerBackdropFiltersOf(style);
      const auto stayed = TransformationMatrix(
        AffineTransform().Translate(staysBy ? static_cast<double>(staysBy->Width()) : 0,
                                    staysBy ? static_cast<double>(staysBy->Height()) : 0));
      auto bounds = PositionedFragmentBounds(positioned, outerScope, deviceScaleFactor);
      constexpr auto Reach = 16_lu;
      bounds.Inflate(Reach + outerScope.HighlightReach);
      auto ownBorderBox = borderBox;
      const auto placed = PlaceTransform(positioned, ownBorderBox, outerScope, deviceScaleFactor);
      const auto perspective = PerspectiveOn(positioned);
      const auto isInParentsPerspective = perspective && LeavesPlane(positioned, placed);
      auto transform = stayed;
      if (placed)
      {
        transform =
          stayed * TransformationMatrix(AffineTransform().Translate(placed->Location)) * placed->Matrix;
      }
      if (isInParentsPerspective)
      {
        transform = *perspective * transform;
      }
      // What the layer filters is painted without that, whose room it has by itself.
      auto contents = style.Filter().IsNone()
                        ? PositionedContentBounds(positioned, ownBorderBox, outerScope, deviceScaleFactor)
                        : FragmentLayerBounds(positioned, ownBorderBox, outerScope, deviceScaleFactor);
      const auto isInPerspective = isInParentsPerspective || (placed && placed->Matrix.HasPerspective());
      contents.Inflate(Reach + outerScope.HighlightReach);
      SmallList<RoundedRect, 2> clips;
      if (pieces->IsOutermost() && outerScope.View != outerScope.Viewport)
      {
        // It isn't over the view's scrollbars.
        clips.push_back(RoundedRect(SnapRectToDevicePixels(outerScope.Viewport, deviceScaleFactor)));
      }
      for (const auto &overflowClip : positioned.Clips)
      {
        std::ranges::move(FragmentOverflowClipShapes(overflowClip, deviceScaleFactor),
                          std::back_inserter(clips));
      }
      const auto isAnimated = IsTransformAnimated(box);
      auto animated = Maybe<AnimatedPieceTransform> {};
      if (isAnimated)
      {
        const auto reference =
          SnapRectToDevicePixels(TransformReferenceBoxOf(fragment, style.TransformBox()), deviceScaleFactor);
        const auto origin = css::TransformResolver::ComputeTransformOrigin(style, RectF(reference));
        auto location = placed ? placed->Location : PointF();
        location.Move(static_cast<float>(stayed.M41()), static_cast<float>(stayed.M42()));
        const auto at =
          placed ? PointF() : PointF(RoundPointToDevicePixels(borderBox.Location(), deviceScaleFactor));
        auto data = TransformOperationData(reference);
        data.Zoom = style.UsedZoomForLength();
        animated =
          AnimatedPieceTransform {.Location = location,
                                  .Origin = {at.X() + origin.X(), at.Y() + origin.Y(), origin.Z()},
                                  .Matrix = css::TransformResolver::ComputeTransform(
                                    style, data, css::TransformResolver::IndividualTransformOperations),
                                  .ReferenceSize = RectF(reference).Size(),
                                  .Perspective = perspective};
      }
      auto *own = pieces->EnterOwnIfPainted(
        box, bounds,
        {.ToContainer = transform,
         .Opacity = static_cast<float>(style.Opacity().Value.Value),
         .Blend = css::ConvertToPlatform(style.MixBlendMode()),
         .IsolatesBlending = IsolatesBlending(box, outerScope),
         .Preserves3D = css::used::Preserves3D(style),
         .HidesBackface = style.BackfaceVisibility() == css::computed::BackfaceVisibility::Hidden,
         .Filters = krys::move(*layerFilters),
         .BackdropFilters = krys::move(*backdropFilters),
         .BackdropRect = FragmentBackdropRect(fragment, ownBorderBox, deviceScaleFactor),
         .IsBackdropRoot = IsBackdropRoot(box),
         // What's animated may be anywhere too, so it's painted whole.
         .IsInPerspective = isInPerspective || isAnimated,
         .Contents = RectF(EnclosingRectI(contents)),
         .Clips = krys::move(clips),
         .Animated = krys::move(animated)},
        holdsPieces);
      if (isAnimated)
      {
        pieces->MoveAnywhere();
      }
      if (staysBy)
      {
        if (IsFixedToViewport(box))
        {
          pieces->StayInView();
        }
        if (layout::IsMovedByScrolling(box))
        {
          pieces->Stick(*staysBy);
        }
      }
      if (own)
      {
        auto scope = outerScope;
        scope.Pieces = &pieces->OwnPieces();
        scope.PiecesAround = scope.Pieces;
        PaintPositionedFragment(*own, positioned, scope, deviceScaleFactor, true);
      }
      pieces->LeaveOwn();
    }

    /// @brief Paints @p positioned, a layer: within its transform, and as a group at its opacity, blended
    /// into what's under it by its blend mode; as a stacking context if it establishes one, or else with the
    /// layers in it left to the stacking context it's in.
    /// @see https://drafts.csswg.org/css-transforms-1/#transform-rendering
    /// @see https://drafts.csswg.org/css-color-4/#transparency
    /// @see https://drafts.csswg.org/compositing-1/#mix-blend-mode
    /// If @p isInOwnLayer, only what's in that: its transform and opacity are the layer's.
    void PaintPositionedFragment(GraphicsContext &context, const PositionedFragment &positioned,
                                 const FragmentPaintScope &outerScope, float deviceScaleFactor,
                                 bool isInOwnLayer) noexcept
    {
      const auto &fragment = *positioned.Fragment;
      if (auto *stop = outerScope.BackdropStop; stop && !positioned.InlineBox && stop->Fragment == &fragment)
      {
        stop->IsReached = true;
        return;
      }
      const auto &box = positioned.InlineBox ? *positioned.InlineBox : *fragment.GeneratingBox;
      const auto &style = box.Style();
      auto borderBox = positioned.BorderBox;
      auto scope = outerScope;
      auto *pieces = !isInOwnLayer && scope.Pieces && scope.Pieces->Records(context) ? scope.Pieces : nullptr;
      auto layerFilters = LayerFiltersOf(style);
      auto backdropFilters = LayerBackdropFiltersOf(style);
      const auto canHaveEffects =
        pieces && layerFilters && backdropFilters && !scope.IsClippedOrTransformed && pieces->IsOnlyMoved()
        && !(EstablishesStackingContext(box) && HasLayersOutsideClips(positioned.Clips, box));
      auto knownBounds = Maybe<LayoutRect> {};
      const auto pieceBounds = [&]
      {
        if (!knownBounds)
        {
          knownBounds = PositionedFragmentBounds(positioned, outerScope, deviceScaleFactor);
          // Controls, selections and highlights may be drawn past them.
          constexpr auto Reach = 16_lu;
          knownBounds->Inflate(Reach + outerScope.HighlightReach);
        }
        return *knownBounds;
      };
      const auto addStaying = [&]
      {
        if (scope.PiecesAround && !scope.BackdropStop)
        {
          scope.PiecesAround->AddStaying(&box, pieces ? Maybe<LayoutRect>(pieceBounds()) : null);
        }
      };
      const auto isBlended = style.MixBlendMode() != css::computed::MixBlendMode::Normal;
      const auto isBlendedOverOwn =
        isBlended && pieces && pieces->HasOwn() && pieces->IsOverOwn(pieceBounds());
      const auto isOwnPiece = pieces && !positioned.InlineBox
                              && (IsOwnFragmentPiece(box) || (canHaveEffects && isBlendedOverOwn)
                                  || (canHaveEffects && AffectsOwnPieces(positioned, scope)));
      // Its layer can't blend it, or it can't have one.
      if (isBlended && scope.BlendsAcross && (!canHaveEffects || positioned.InlineBox)
          && (isOwnPiece || isBlendedOverOwn))
      {
        *scope.BlendsAcross = true;
      }
      if (scope.Page && IsInTopLayer(box) && !IsFixedToViewport(box))
      {
        // It's on the page, but not in its layer, so that doesn't scroll it.
        addStaying();
      }
      if (const auto *page = scope.Page;
          page && canHaveEffects && box.IsDocumentBox() && !EstablishesStackingContextByStyle(box))
      {
        auto outsideScope = scope;
        outsideScope.Pieces = nullptr;
        // The canvas goes on past the page, whose edge may be within a pixel of the device.
        auto canvas = *page;
        canvas.Expand(LayoutSize(1_lu, 1_lu));
        if (canvas.X())
        {
          // After a scrollbar on the left.
          canvas.Move(-1_lu, 0_lu);
          canvas.Expand(LayoutSize(1_lu, 0_lu));
        }
        // The page is painted from its own corner, and its layer scrolls it.
        const auto scrolled = FragmentScrollOffset(scope.Tree->Root(), scope);
        SmallList<RoundedRect, 2> clips;
        for (const auto &overflowClip : positioned.Clips)
        {
          std::ranges::move(FragmentOverflowClipShapes(overflowClip, deviceScaleFactor),
                            std::back_inserter(clips));
        }
        auto inPage = positioned;
        inPage.BorderBox.Move(scrolled);
        inPage.Clips.clear();
        const auto scrolledBy = LayerScrollOffset(scrolled, deviceScaleFactor);
        const auto toView = AffineTransform().Translate(-static_cast<double>(scrolledBy.Width()),
                                                        -static_cast<double>(scrolledBy.Height()));
        auto &own = pieces->EnterPage(box, scope.View,
                                      {.ToContainer = TransformationMatrix(toView),
                                       .IsolatesBlending = IsolatesBlending(box, scope),
                                       .Contents = RectF(EnclosingRectI(canvas)),
                                       .Clips = krys::move(clips)});
        scope.View = canvas;
        scope.Viewport.Move(LayoutSize(scrolledBy));
        scope.Page = nullptr;
        scope.PageScroll = scrolled;
        scope.LayerScroll = scrolled;
        scope.ToBackdropRoot = scope.ToBackdropRoot * toView;
        scope.Pieces = &pieces->OwnPieces();
        scope.PiecesAround = scope.Pieces;
        if (!pieces->SkipsPage())
        {
          PaintPositionedFragment(own, inPage, scope, deviceScaleFactor, true);
        }
        pieces->LeaveOwn();
        if (outsideScope.View != outsideScope.Viewport)
        {
          // The canvas is behind the view's scrollbars too, where the page isn't.
          pieces->EnterShared();
          GraphicsContextStateSaver stateSaver(context);
          context.ClipOut(SnapRectToDevicePixels(outsideScope.Viewport, deviceScaleFactor));
          PaintCanvasBackground(context, *positioned.Fragment, positioned.BorderBox, outsideScope.View,
                                outsideScope, deviceScaleFactor);
        }
        return;
      }
      if (scope.PageScroll && !isInOwnLayer && !positioned.InlineBox && IsFixedToViewport(box)
          && !layout::FollowsItsAnchor(box))
      {
        if (isOwnPiece && canHaveEffects && positioned.Clips.empty())
        {
          // It's painted where it is in the view, and its layer undoes how the page's moves it.
          auto inView = positioned;
          inView.BorderBox.Move(-*scope.PageScroll);
          const auto scrolledBy = LayerScrollOffset(*scope.PageScroll, deviceScaleFactor);
          scope.Viewport.Move(-LayoutSize(scrolledBy));
          scope.PageScroll = null;
          scope.LayerScroll = null;
          scope.ToBackdropRoot = scope.ToBackdropRoot
                                 * AffineTransform().Translate(static_cast<double>(scrolledBy.Width()),
                                                               static_cast<double>(scrolledBy.Height()));
          PaintOwnFragment(context, inView, scope, deviceScaleFactor, scrolledBy);
          return;
        }
        addStaying();
      }
      if (scope.StickyOffsets && !isInOwnLayer && !positioned.InlineBox && layout::IsMovedByScrolling(box))
      {
        if (isOwnPiece && canHaveEffects)
        {
          // It's painted where it is unless it's stuck, and its layer moves it.
          auto unstuck = positioned;
          unstuck.BorderBox.Move(-positioned.StuckBy);
          const auto stuckBy = LayerStickyOffset(
            positioned.StuckBy, scope.LayerScroll.value_or(LayoutSize {}), deviceScaleFactor);
          scope.Viewport.Move(-LayoutSize(stuckBy));
          scope.ToBackdropRoot = scope.ToBackdropRoot
                                 * AffineTransform().Translate(static_cast<double>(stuckBy.Width()),
                                                               static_cast<double>(stuckBy.Height()));
          PaintOwnFragment(context, unstuck, scope, deviceScaleFactor, stuckBy);
          return;
        }
        addStaying();
      }
      // The root element is all that's painted, whatever's in it.
      if (pieces && !box.IsDocumentBox() && (isOwnPiece || pieces->HasOwn()))
      {
        const auto bounds = pieceBounds();
        if (isOwnPiece && canHaveEffects)
        {
          PaintOwnFragment(context, positioned, scope, deviceScaleFactor);
          return;
        }
        if (isOwnPiece)
        {
          pieces->EnterOwn(box, bounds);
        }
        else
        {
          pieces->EnterShared(bounds, &box);
        }
      }
      auto leavePiece = MakeScopeExit(
        [&]
        {
          if (isOwnPiece)
          {
            pieces->LeaveOwn();
          }
        });
      if (pieces && scope.BackdropRoot && !scope.BackdropStop && !positioned.InlineBox
          && !style.BackdropFilter().IsNone())
      {
        // It shows what changes under it, though it may not be painted this time.
        pieces->AddBackdrop(box, pieceBounds());
      }
      // Which piece it's in is known now, wherever it is. What's in it may have others, or be scrolled into
      // view.
      if (!isInOwnLayer && !positioned.InlineBox && !box.IsDocumentBox() && !fragment.HoldsLayers
          && !HoldsLayeredContent(fragment, scope)
          && !pieceBounds().Intersects(LayoutRect(context.ClipBounds())))
      {
        return;
      }
      auto clip = [&](GraphicsContext &clipped)
      {
        for (const auto &overflowClip : positioned.Clips)
        {
          if (ClipsPainting(overflowClip, scope))
          {
            ApplyFragmentOverflowClip(clipped, overflowClip, deviceScaleFactor);
          }
        }
      };
      auto keepsLayersOutside =
        EstablishesStackingContext(box) && HasLayersOutsideClips(positioned.Clips, box);
      scope.OuterClips = keepsLayersOutside ? &positioned.Clips : nullptr;
      GraphicsContextStateSaver stateSaver(context);
      // The canvas is in the root element's group, which the viewport doesn't clip then, only what's on it.
      auto isRoot = box.IsDocumentBox();
      if (!isRoot && !keepsLayersOutside && !isInOwnLayer)
      {
        clip(context);
      }
      auto canvasScope = scope;
      canvasScope.Pieces = nullptr;
      auto fromParent = Maybe<AffineTransform> {};
      if (auto transform = EnterFragmentTransform(positioned, borderBox, scope, deviceScaleFactor))
      {
        fromParent = transform->Inverse();
        // It may show once its layer has another transform.
        if (!fromParent && !isInOwnLayer)
        {
          return;
        }
        if (!isInOwnLayer)
        {
          context.ConcatTransform(*transform);
        }
        scope.IsTransformed = true;
        scope.ToBackdropRoot = scope.ToBackdropRoot * *transform;
        // The root's fixed backgrounds are transformed with it.
        if (fromParent)
        {
          canvasScope.View = EnclosingLayoutRect(fromParent->MapRect(RectF(scope.View)));
        }
        canvasScope.Viewport.Move(borderBox.Location() - positioned.BorderBox.Location());
      }
      if (!positioned.InlineBox && HasClipProperty(box))
      {
        ApplyFragmentOverflowClip(context, FragmentClipPropertyOf(fragment, borderBox.Location()),
                                  deviceScaleFactor);
      }
      auto clipReference = FragmentClipReferenceOf(fragment, borderBox, positioned.InlineBox);
      auto filter = Maybe<FragmentFilter> {};
      if (!isInOwnLayer && !style.Filter().IsNone())
      {
        // From its top left, so that what fraction of a pixel that's at makes no difference.
        auto filtered = FilteredBorderBox(positioned, borderBox);
        auto origin = filtered.Location();
        auto fromOrigin = borderBox;
        fromOrigin.MoveBy(-origin);
        auto bounds = FragmentLayerBounds(positioned, fromOrigin, scope, deviceScaleFactor);
        if (isRoot && HasFragmentBackground(scope.CanvasBackgroundBox->Style()))
        {
          auto view = canvasScope.View;
          view.MoveBy(-origin);
          bounds.Unite(view);
        }
        filter = FragmentFilterOf(box, filtered, bounds, scope, deviceScaleFactor);
        switch (FilterEffectOn(filter->Box))
        {
          case layout::FilterEffect::None:    filter.reset(); break;
          case layout::FilterEffect::Filters: break;
          case layout::FilterEffect::Hides:   return;
        }
      }
      // Its layer blends it, and what's in it is blended in that.
      auto blendMode = isInOwnLayer ? css::computed::MixBlendMode::Normal : style.MixBlendMode();
      const auto isolates = IsolatesBlending(box, scope) && (!isInOwnLayer || scope.KeepsBlendedWhole);
      auto masks = IsFragmentMasked(style, FragmentEffects(box, scope), clipReference.BorderBox);
      const auto cutToClipPath = [&](GraphicsContext &cut, const layout::SVGFragment &clipPath)
      {
        GraphicsContextStateSaver clipStateSaver(cut);
        auto [transform, userBox] = UserSpaceOf(style, clipReference.BorderBox, deviceScaleFactor);
        cut.ConcatTransform(transform);
        CutToSVGClipPath(cut, clipPath, userBox);
      };
      // The layers in it are masked with it, by one that its own has.
      const auto isMaskedAsLayer = isInOwnLayer && scope.Pieces && (masks || !style.ClipPath().IsNone())
                                   && blendMode == css::computed::MixBlendMode::Normal
                                   && !IsolatesBlending(box, scope)
                                   && HoldsOwnPieces(fragment, borderBox.Location(), scope);
      if (isMaskedAsLayer)
      {
        scope.Pieces->Mask(
          [&](GraphicsContext &mask, const RectF &contents)
          {
            const auto *clipPath = ApplyFragmentClipPath(mask, box, clipReference, scope, deviceScaleFactor);
            mask.FillRect(contents, Colour(SRGBA<uint8> {0, 0, 0, 255}));
            if (masks)
            {
              PaintFragmentMask(mask, positioned, borderBox, scope, deviceScaleFactor);
            }
            if (clipPath)
            {
              cutToClipPath(mask, *clipPath);
            }
          });
        masks = false;
      }
      const auto *clipPath = isMaskedAsLayer
                               ? nullptr
                               : ApplyFragmentClipPath(context, box, clipReference, scope, deviceScaleFactor);
      const auto fades = !isInOwnLayer && !style.Opacity().IsOpaque();
      auto groups =
        fades || blendMode != css::computed::MixBlendMode::Normal || masks || clipPath || isolates;
      // Its layer does those to what's in it, if it has one.
      const auto isClippedAsLayer = !isRoot && !isInOwnLayer && !positioned.Clips.empty();
      const auto isClippedOrTransformedOtherwise =
        (scope.IsClippedOrTransformed && !scope.LayerClips) || (!isInOwnLayer && fromParent)
        || (!isMaskedAsLayer && !style.ClipPath().IsNone()) || (isClippedAsLayer && keepsLayersOutside);
      auto layerClips = scope.LayerClips ? *scope.LayerClips : List<FragmentOverflowClip> {};
      if (isClippedAsLayer)
      {
        layerClips.insert(layerClips.end(), positioned.Clips.begin(), positioned.Clips.end());
      }
      if (!positioned.InlineBox && HasClipProperty(box))
      {
        layerClips.push_back(FragmentClipPropertyOf(fragment, borderBox.Location()));
      }
      scope.LayerClips = isClippedOrTransformedOtherwise || layerClips.empty() ? nullptr : &layerClips;
      scope.IsClippedOrTransformed = isClippedOrTransformedOtherwise || scope.LayerClips;
      if (isOwnPiece || groups || filter)
      {
        scope.Pieces = nullptr;
      }
      if (groups)
      {
        // It's blended as a whole, not what's in it.
        context.SetCompositeOperation(context.CompositeOperation(), css::ConvertToPlatform(blendMode));
        context.BeginTransparencyLayer(fades ? style.Opacity().Value.Value : 1);
        context.SetCompositeOperation(context.CompositeOperation(), BlendMode::Normal);
      }
      auto paintContent = [&](GraphicsContext &contentContext, const FragmentPaintScope &contentScope)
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
            PaintStackingContext(contentContext, fragment, borderBox.Location(), contentScope,
                                 deviceScaleFactor, &box);
          }
          else
          {
            PaintBlockContents(contentContext, fragment, borderBox.Location(), contentScope,
                               deviceScaleFactor, &box);
          }
          return;
        }
        {
          GraphicsContextStateSaver decorationsStateSaver(contentContext, keepsLayersOutside);
          if (keepsLayersOutside)
          {
            clip(contentContext);
          }
          PaintBoxDecorations(contentContext, fragment, borderBox, contentScope, deviceScaleFactor);
        }
        if (EstablishesStackingContext(box))
        {
          PaintStackingContext(contentContext, fragment, borderBox.Location(), contentScope,
                               deviceScaleFactor);
        }
        else
        {
          // With the layers in it left to the stacking context it's in.
          PaintLayerFlow(contentContext, fragment, borderBox.Location(), borderBox, contentScope,
                         deviceScaleFactor);
        }
      };
      auto backdropRoot = FragmentBackdropRoot {};
      auto innerScope = scope;
      if (scope.BackdropRoot && IsBackdropRoot(box))
      {
        backdropRoot.Paint = [&](GraphicsContext &backdropContext, FragmentBackdropStop &stop)
        {
          auto backdropScope = scope;
          backdropScope.BackdropStop = &stop;
          backdropScope.Pieces = nullptr;
          paintContent(backdropContext, backdropScope);
        };
        innerScope.BackdropRoot = &backdropRoot;
        innerScope.ToBackdropRoot = {};
      }
      auto paintAll = [&](GraphicsContext &contentContext)
      {
        if (!positioned.InlineBox && !isInOwnLayer)
        {
          PaintFragmentBackdrop(contentContext, fragment, borderBox, scope, deviceScaleFactor);
        }
        paintContent(contentContext, innerScope);
      };
      {
        GraphicsContextStateSaver contentStateSaver(context, isRoot || filter);
        if (filter)
        {
          context.ConcatTransform(filter->Transform);
          PaintFiltered(context, filter->Box, filter->Bounds, scope, deviceScaleFactor,
                        [&](GraphicsContext &filteredContext)
                        {
                          GraphicsContextStateSaver filteredStateSaver(filteredContext);
                          filteredContext.ConcatTransform(*filter->Transform.Inverse());
                          paintAll(filteredContext);
                        });
        }
        else
        {
          paintAll(context);
        }
      }
      if (masks)
      {
        PaintFragmentMask(context, positioned, borderBox, scope, deviceScaleFactor);
      }
      if (clipPath)
      {
        cutToClipPath(context, *clipPath);
      }
      if (groups)
      {
        context.EndTransparencyLayer();
      }
    }
  }

  namespace
  {
    /// @brief Paints @p layers in order, up to the one that's to stop at, if there is one. Those next to each
    /// other in a scroll container whose content a layer scrolls are painted for another that does.
    void PaintLayersInOrder(GraphicsContext &context, Span<const PositionedFragment> layers,
                            const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      for (size_t index = 0; index < layers.size(); ++index)
      {
        const auto *scroller = LayeredScrollerAround(context, layers[index].Clips, scope);
        if (!scroller)
        {
          PaintPositionedFragment(context, layers[index], scope, deviceScaleFactor);
          if (scope.BackdropStop && scope.BackdropStop->IsReached)
          {
            return;
          }
          continue;
        }
        const auto indexOfClip = [&](const PositionedFragment &layer)
        {
          const auto it = std::ranges::find_if(
            layer.Clips, [&](const FragmentOverflowClip &clip)
            { return !clip.IsClipProperty && clip.Box == scroller->GeneratingBox.get(); });
          return std::distance(layer.Clips.begin(), it);
        };
        const auto clip = layers[index].Clips[static_cast<size_t>(indexOfClip(layers[index]))];
        // What clips the scroll container clips what's in it too.
        auto around = ClipsAroundLayer(Span<const FragmentOverflowClip>(layers[index].Clips)
                                         .first(static_cast<size_t>(indexOfClip(layers[index]))),
                                       scope, deviceScaleFactor);
        List<PositionedFragment> inIt;
        for (;
             index < layers.size() && LayeredScrollerAround(context, layers[index].Clips, scope) == scroller;
             ++index)
        {
          auto &layer = inIt.emplace_back(layers[index]);
          // The layer clips and scrolls them, and what's in it is where it is unscrolled.
          layer.Clips.erase(layer.Clips.begin(), layer.Clips.begin() + indexOfClip(layer) + 1);
          layer.BorderBox.Move(clip.ScrollOffset);
          for (auto &inner : layer.Clips)
          {
            inner.BorderBox.Move(clip.ScrollOffset);
            if (inner.Part)
            {
              inner.Part->Move(clip.ScrollOffset);
            }
          }
        }
        --index;
        auto content = EnterLayeredScroller(*scroller, clip.BorderBox.Location(), krys::move(around), scope,
                                            deviceScaleFactor);
        PaintLayersInOrder(content.Context, inIt, content.Scope, deviceScaleFactor);
        scope.Pieces->LeaveOwn();
      }
    }
  }

  void PaintStackingContext(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                            const FragmentPaintScope &scope, float deviceScaleFactor,
                            const layout::Box *inlineBox) noexcept
  {
    // What's over the box whose backdrop is painted isn't in it.
    auto isPastBackdrop = [&]
    {
      return scope.BackdropStop && scope.BackdropStop->IsReached;
    };
    List<PositionedFragment> found;
    const auto positioned = PaintedLayersOf(fragment, offset, scope, inlineBox, found);
    auto firstNonNegative =
      std::ranges::find_if(positioned, [](const auto &item) { return item.ZIndex >= 0; });
    PaintLayersInOrder(context, {positioned.begin(), firstNonNegative}, scope, deviceScaleFactor);
    if (isPastBackdrop())
    {
      return;
    }
    if (scope.Pieces && scope.Pieces->Records(context) && scope.Pieces->HasOwn()
        && firstNonNegative != positioned.begin())
    {
      scope.Pieces->EnterShared();
    }
    {
      GraphicsContextStateSaver clipStateSaver(context, scope.OuterClips);
      if (scope.OuterClips)
      {
        for (const auto &clip : *scope.OuterClips)
        {
          if (ClipsPainting(clip, scope))
          {
            ApplyFragmentOverflowClip(context, clip, deviceScaleFactor);
          }
        }
      }
      if (inlineBox)
      {
        PaintBlockContents(context, fragment, offset, scope, deviceScaleFactor, inlineBox);
      }
      else
      {
        PaintLayerFlow(context, fragment, offset, LayoutRect(offset, fragment.BorderBoxRect.Size()), scope,
                       deviceScaleFactor);
      }
    }
    PaintLayersInOrder(context, {firstNonNegative, positioned.end()}, scope, deviceScaleFactor);
  }

  void CollectMotionPaths(FragmentAncestors &ancestors,
                          HashMap<const layout::BoxFragment *, MotionPathData> &motionPaths,
                          float deviceScaleFactor) noexcept
  {
    auto [fragment, offset] = ancestors.back();
    if (fragment->HoldsOnlyFlow)
    {
      return;
    }
    for (const auto &child : fragment->Children)
    {
      auto childOffset = offset;
      childOffset.MoveBy(child.BorderBoxRect.Location());
      const auto &box = *child.GeneratingBox;
      const auto &style = box.Style();
      if (const auto &offsetPath = style.OffsetPath(); MotionPath::NeedsContainingBlock(offsetPath))
      {
        const auto &containingBlock = layout::FormattingContext::ContainingBlock(box);
        auto container = ancestors.end() - 1;
        while (container != ancestors.begin() && container->Fragment->GeneratingBox.get() != &containingBlock)
        {
          --container;
        }
        auto reference = FragmentClipReferenceOf(
          *container->Fragment, LayoutRect(LayoutPoint(), container->Fragment->BorderBoxRect.Size()),
          nullptr);
        auto coordBox = offsetPath.TryBox();
        auto referenceBox = offsetPath.SwitchOn([](const css::keywords::None &)
                                                { return css::computed::GeometryBox::BoxMissing; },
                                                [](const auto &path) { return path.ReferenceBox(); });
        auto rounded =
          ComputeRoundedRectForBoxShape(referenceBox, container->Fragment->GeneratingBox->Style(),
                                        reference.BorderBox, reference.Margin, reference.ContentInsets);
        auto rect = coordBox ? rounded.PixelSnappedRoundedRectForPainting(deviceScaleFactor)
                             : RoundedRect {SnapRectToDevicePixels(rounded.Rect(), deviceScaleFactor)};
        auto position = PointF(childOffset - container->Offset);
        motionPaths.insert_or_assign(&child, MotionPath::MotionPathDataInContainingBlock(
                                               style, rect, PointF(position - rect.Rect().Location())));
      }
      ancestors.push_back({&child, childOffset});
      CollectMotionPaths(ancestors, motionPaths, deviceScaleFactor);
      ancestors.pop_back();
    }
  }

  void FindIsolatedBoxes(const layout::BoxFragment &fragment,
                         HashSet<const layout::Box *> &isolatedBoxes) noexcept
  {
    if (fragment.HoldsOnlyFlow)
    {
      return;
    }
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
