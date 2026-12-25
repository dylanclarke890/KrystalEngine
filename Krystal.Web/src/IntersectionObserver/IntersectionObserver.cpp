/*
 * Copyright (C) 2016-2022 Apple Inc. All rights reserved.
 * Copyright (C) 2020 Google Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/IntersectionObserver/IntersectionObserver.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Backgrounds/BackgroundsParsing.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Syntax/InputStream.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Syntax/Tokenizer.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/HTML/Window.hpp"
#include "Krystal.Web/IntersectionObserver/IntersectionObserverEntry.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/Placement/ElementMetrics.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderLineBreak.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/VisibleRectContext.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    template <typename T>
    bool RemoveFirstWeak(List<WeakPtr<T>> &list, const T *value) noexcept
    {
      return RemoveFirstMatching(list, [&](auto &weak) { return weak.get() == value; });
    }

    ExceptionOr<IntersectionObserverMarginBox> ParseMargin(const DOMString &margin,
                                                           const utf8_string &marginName) noexcept
    {
      using namespace css::parse_property;

      auto parserContext = css::ParserContext {css::ParserMode::HTMLStandard};
      auto parserState = css::PropertyParserState {
        .Context = parserContext,
      };

      css::InputStream input {margin};
      css::Tokenizer tokenizer {input};
      std::ignore = tokenizer.PumpTokenizer();
      auto tokenRange = tokenizer.Tokens();
      tokenRange.DiscardWhitespace();

      if (tokenRange.IsAtEnd())
      {
        return IntersectionObserverMarginBox {IntersectionObserverMarginEdge::Fixed {0}};
      }

      auto consumeEdge = [&] -> ExceptionOr<IntersectionObserverMarginEdge>
      {
        using LengthPercentage = css::specified::LengthPercentage<>;
        auto parsedValue = css::Parse<LengthPercentage>(tokenRange, parserState);
        if (auto literal = parsedValue ? parsedValue->GetLiteral() : null)
        {
          if (literal->Unit == css::LengthPercentageUnit::Percentage)
          {
            return IntersectionObserverMarginEdge {
              IntersectionObserverMarginEdge::Percentage {static_cast<float>(literal->Value)}};
          }

          // FIXME: This should support all absolute length units, not just px.
          // Spec states: "Similar to the CSS margin property, this is a string of 1-4 components, each either
          // an *absolute length* or a percentage."
          // https://w3c.github.io/IntersectionObserver/#dom-intersectionobserverinit-rootmargin
          if (literal->Unit == css::LengthPercentageUnit::Px)
          {
            return IntersectionObserverMarginEdge {
              IntersectionObserverMarginEdge::Fixed {static_cast<float>(literal->Value)}};
          }
        }

        return Exception(ExceptionCode::SyntaxError, u8"Failed to construct 'IntersectionObserver': "
                                                       + marginName
                                                       + u8" must be specified in pixels or percent.");
      };

      SmallList<IntersectionObserverMarginEdge, 4> edges;
      do
      {
        auto edge = consumeEdge();
        if (edge.HasException())
        {
          return edge.ReleaseException();
        }
        edges.push_back(edge.ReleaseValue());
      } while (!tokenRange.IsAtEnd() && edges.size() < 4uz);

      if (!tokenRange.IsAtEnd())
      {
        return Exception(ExceptionCode::SyntaxError,
                         u8"Failed to construct 'IntersectionObserver': Extra text found at the end of "
                           + marginName + u8".");
      }

      // An edge left out is the same as its opposite, or the top.
      const auto &top = edges[0];
      const auto &right = edges.size() > 1uz ? edges[1] : top;
      const auto &bottom = edges.size() > 2uz ? edges[2] : top;
      const auto &left = edges.size() > 3uz ? edges[3] : right;
      return IntersectionObserverMarginBox {top, right, bottom, left};
    }

    DOMString MarginBoxToString(const IntersectionObserverMarginBox &marginBox) noexcept
    {
      StringBuilder stringBuilder;
      for (auto side : AllBoxSides)
      {
        auto &edge = marginBox->At(side);
        auto separator = side != BoxSide::Left ? u8" " : u8"";
        if (auto percentage = edge.TryPercentage())
        {
          stringBuilder.Append(static_cast<int>(percentage->Value), u8"%", separator);
        }
        else
        {
          stringBuilder.Append(static_cast<int>(edge.TryFixed()->UnresolvedValue()), u8"px", separator);
        }
      }
      return krys::move(stringBuilder).ToString();
    }

    void ExpandRootBoundsWithRootMargin(RectF &rootBounds, const IntersectionObserverMarginBox &rootMargin,
                                        float zoomFactor) noexcept
    {
      auto zoomAdjustedLength =
        [](const IntersectionObserverMarginEdge &edge, float maximumValue, float zoomFactor)
      {
        if (auto percentage = edge.TryPercentage())
        {
          return css::ToUsed<float>(*percentage, maximumValue);
        }
        return css::ToUsed<float>(*edge.TryFixed(), css::ZoomFactor {zoomFactor, 1.0f});
      };

      auto rootMarginEdges = FloatBoxExtent {
        zoomAdjustedLength(rootMargin->Top(), rootBounds.Height(), zoomFactor),
        zoomAdjustedLength(rootMargin->Right(), rootBounds.Width(), zoomFactor),
        zoomAdjustedLength(rootMargin->Bottom(), rootBounds.Height(), zoomFactor),
        zoomAdjustedLength(rootMargin->Left(), rootBounds.Width(), zoomFactor),
      };

      Expand(rootBounds, rootMarginEdges);
    }

    /// @brief Whether @p container is @p box's containing block, or one of that's.
    KRYS_NODISCARD bool IsInContainingBlock(const layout::Box &box, const layout::Box &container) noexcept
    {
      const auto *ancestor = &box;
      while (!Is<layout::InitialContainingBlock>(*ancestor))
      {
        ancestor =
          ancestor->IsOutOfFlowPositioned() ? &ancestor->OutOfFlowContainingBlock() : &ancestor->Parent();
        if (ancestor == &container)
        {
          return true;
        }
      }
      return false;
    }

    // There's no frame tree, so the renderer is always in the main frame, which is where the rect stops: its
    // visible rect in the render view is the rect in the root's contents.
    Maybe<LayoutRect>
      ComputeClippedRectInRootContentsSpace(const LayoutRect &rect, const RenderElement &renderer,
                                            Maybe<IntersectionObserverMarginBox> scrollMargin) noexcept
    {
      auto visibleRects = renderer.ComputeVisibleRectsInContainer(
        RenderObject::RepaintRects(rect), &renderer.View(),
        {
          .HasPositionFixedDescendant = false,
          .DirtyRectIsFlipped = false,
          .DescendantNeedsEnclosingRectI = false,
          .Options = {VisibleRectContext::Option::UseEdgeInclusiveIntersection,
                      VisibleRectContext::Option::ApplyCompositedClips,
                      VisibleRectContext::Option::ApplyCompositedContainerScrolls},
          .ScrollMargin = krys::move(scrollMargin),
        });
      if (!visibleRects)
      {
        return null;
      }
      return visibleRects->ClippedOverflowRect;
    }
  }

  ExceptionOr<Ref<IntersectionObserver>>
    IntersectionObserver::Create(Document &document, IntersectionObserverCallback &&callback, Init init,
                                 IncludeObscuredInsets includeObscuredInsets) noexcept
  {
    RefPtr<ContainerNode> root;
    if (init.Root)
    {
      root = SwitchOn(*init.Root,
                      [](auto *elementOrDocument) { return ShareRefPtr<ContainerNode>(elementOrDocument); });
    }

    auto rootMarginOrException = ParseMargin(init.RootMargin, u8"rootMargin");
    if (rootMarginOrException.HasException())
    {
      return rootMarginOrException.ReleaseException();
    }

    auto scrollMarginOrException = ParseMargin(init.ScrollMargin, u8"scrollMargin");
    if (scrollMarginOrException.HasException())
    {
      return scrollMarginOrException.ReleaseException();
    }

    List<double> thresholds;
    SwitchOn(
      init.Threshold, [&thresholds](double initThreshold) { thresholds.push_back(initThreshold); },
      [&thresholds](List<double> &initThresholds) { thresholds = krys::move(initThresholds); });

    if (thresholds.empty())
    {
      thresholds.push_back(0.f);
    }

    for (auto threshold : thresholds)
    {
      if (!(threshold >= 0 && threshold <= 1))
      {
        return Exception(
          ExceptionCode::RangeError,
          u8"Failed to construct 'IntersectionObserver': all thresholds must lie in the range [0.0, 1.0].");
      }
    }

    return AdoptRef(*new IntersectionObserver(
      document, krys::move(callback), root.get(), rootMarginOrException.ReleaseValue(),
      scrollMarginOrException.ReleaseValue(), krys::move(thresholds), includeObscuredInsets));
  }

  IntersectionObserver::IntersectionObserver(Document &document, IntersectionObserverCallback &&callback,
                                             ContainerNode *root,
                                             IntersectionObserverMarginBox &&parsedRootMargin,
                                             IntersectionObserverMarginBox &&parsedScrollMargin,
                                             List<double> &&thresholds,
                                             IncludeObscuredInsets includeObscuredInsets) noexcept
      : _document(CreateWeakPtr(&document)), _root(CreateWeakPtr(root)),
        _rootMargin(krys::move(parsedRootMargin)), _scrollMargin(krys::move(parsedScrollMargin)),
        _thresholds(krys::move(thresholds)), _callback(krys::move(callback)),
        _includeObscuredInsets(includeObscuredInsets)
  {
    if (auto *rootDocument = DynamicDowncast<Document>(root))
    {
      auto &observerData = rootDocument->EnsureIntersectionObserverData();
      observerData.Observers.push_back(CreateWeakPtr(this));
    }
    else if (root)
    {
      auto &observerData = Downcast<Element>(*root).EnsureIntersectionObserverData();
      observerData.Observers.push_back(CreateWeakPtr(this));
    }
    else if (auto *frame = document.Frame())
    {
      _implicitRootDocument = CreateWeakPtr(frame->Document());
    }

    std::ranges::sort(_thresholds);
  }

  IntersectionObserver::~IntersectionObserver() noexcept
  {
    auto *root = _root.get();
    if (auto *document = DynamicDowncast<Document>(root))
    {
      RemoveFirstWeak(document->IntersectionObserverDataIfExists()->Observers, this);
    }
    else if (root)
    {
      RemoveFirstWeak(Downcast<Element>(*root).IntersectionObserverDataIfExists()->Observers, this);
    }
    Disconnect();
  }

  Document *IntersectionObserver::TrackingDocument() const noexcept
  {
    return _root ? &_root->NodeDocument() : _implicitRootDocument.get();
  }

  DOMString IntersectionObserver::RootMargin() const noexcept
  {
    return MarginBoxToString(_rootMargin);
  }

  DOMString IntersectionObserver::ScrollMargin() const noexcept
  {
    return MarginBoxToString(_scrollMargin);
  }

  bool IntersectionObserver::IsObserving(const Element &element) const noexcept
  {
    return std::ranges::any_of(_observationTargets, [&](auto &target) { return target.get() == &element; });
  }

  void IntersectionObserver::Observe(Element &target) noexcept
  {
    if (!TrackingDocument() || !_callback || IsObserving(target))
    {
      return;
    }

    target.EnsureIntersectionObserverData().Registrations.push_back({CreateWeakPtr(this), null});
    bool hadObservationTargets = HasObservationTargets();
    _observationTargets.push_back(CreateWeakPtr(&target));

    // Per the specification, we should dispatch at least one observation for the target. For this reason, we
    // make sure to keep the target alive until this first observation.
    _targetsWaitingForFirstObservation.push_back(ShareRef(target));

    RefPtr<Document> document = ShareRefPtr(TrackingDocument());
    if (!hadObservationTargets)
    {
      document->AddIntersectionObserver(*this);
    }
    document->ScheduleInitialIntersectionObservationUpdate();
  }

  void IntersectionObserver::Unobserve(Element &target) noexcept
  {
    if (!RemoveTargetRegistration(target))
    {
      return;
    }

    bool removed = RemoveFirstWeak(_observationTargets, &target);
    krys_debug_assert(removed);
    (void)removed;
    RemoveFirstMatching(_targetsWaitingForFirstObservation,
                        [&](auto &pendingTarget) { return pendingTarget.get() == &target; });

    if (!HasObservationTargets())
    {
      if (auto *document = TrackingDocument())
      {
        document->RemoveIntersectionObserver(*this);
      }
    }
  }

  void IntersectionObserver::Disconnect() noexcept
  {
    if (!HasObservationTargets())
    {
      krys_debug_assert(_targetsWaitingForFirstObservation.empty());
      return;
    }

    RemoveAllTargets();
    if (auto *document = TrackingDocument())
    {
      document->RemoveIntersectionObserver(*this);
    }
  }

  List<Ref<IntersectionObserverEntry>> IntersectionObserver::TakeRecords() noexcept
  {
    return std::exchange(_queuedEntries, {});
  }

  void IntersectionObserver::TargetDestroyed(Element &target) noexcept
  {
    RemoveFirstWeak(_observationTargets, &target);
    RemoveFirstMatching(_targetsWaitingForFirstObservation,
                        [&](auto &pendingTarget) { return pendingTarget.get() == &target; });
    if (!HasObservationTargets())
    {
      if (auto *document = TrackingDocument())
      {
        document->RemoveIntersectionObserver(*this);
      }
    }
  }

  bool IntersectionObserver::RemoveTargetRegistration(Element &target) noexcept
  {
    auto *observerData = target.IntersectionObserverDataIfExists();
    if (!observerData)
    {
      return false;
    }

    return RemoveFirstMatching(observerData->Registrations,
                               [this](auto &registration) { return registration.Observer.get() == this; });
  }

  void IntersectionObserver::RemoveAllTargets() noexcept
  {
    for (auto &target : _observationTargets)
    {
      bool removed = RemoveTargetRegistration(*target);
      krys_debug_assert(removed);
      (void)removed;
    }
    _observationTargets.clear();
    _targetsWaitingForFirstObservation.clear();
  }

  void IntersectionObserver::RootDestroyed() noexcept
  {
    krys_debug_assert(_root);
    Disconnect();
    _root = nullptr;
  }

  auto IntersectionObserver::ComputeIntersectionState(const IntersectionObserverRegistration &registration,
                                                      FrameView &hostFrameView, Element &target,
                                                      ApplyRootMargin applyRootMargin) const noexcept
    -> IntersectionObservationState
  {
    bool isFirstObservation = !registration.PreviousThresholdIndex;

    float rootUsedZoom = 1.0;
    // Only available in explicit root situation.
    RenderBlock *rootRenderer = nullptr;
    RenderElement *targetRenderer = nullptr;
    IntersectionObservationState intersectionState;

    // In box layout, where the target's fragments are, and an element root's.
    const auto *placement = painting::PlacementOf(target);
    auto targetFragments =
      placement ? placement->FragmentsOf(target) : Span<const painting::PlacedFragment> {};
    const painting::PlacedFragment *rootPlaced = nullptr;
    auto isPlaced = !targetFragments.empty();
    auto fromView = [&](RectF rect)
    {
      rect.MoveBy(PointF(hostFrameView.LayoutViewportRect().Location()));
      return rect;
    };

    auto layoutViewportRectForIntersection = [&]
    {
      // IncludeObscuredInsets::Yes is only used by ContentVisibilityDocumentState, which tracks the
      // visibility of an element wrt. its document. There are no obscured insets, so it's the layout viewport
      // either way.
      (void)_includeObscuredInsets;
      return hostFrameView.LayoutViewportRect();
    };

    auto computeRootBounds = [&]()
    {
      targetRenderer = target.Renderer();
      if (!targetRenderer)
      {
        return;
      }

      if (Root())
      {
        if (TrackingDocument() != &target.NodeDocument())
        {
          return;
        }

        if (!Root()->Renderer())
        {
          return;
        }

        if (const auto *rootElement = DynamicDowncast<Element>(Root()); rootElement && isPlaced)
        {
          auto rootFragments = placement->FragmentsOf(*rootElement);
          if (rootFragments.empty() || !rootFragments.front().IsBox()
              || !IsInContainingBlock(targetFragments.front().GeneratingBox(),
                                      rootFragments.front().GeneratingBox()))
          {
            return;
          }
          rootPlaced = &rootFragments.front();
          intersectionState.CanComputeIntersection = true;
          intersectionState.RootBounds = rootPlaced->Rect;
          const auto &rootBox = rootPlaced->GeneratingBox();
          if (rootBox.ClipsOverflow())
          {
            auto clientBox = RectF(*painting::ClientBoxOf(*placement, *rootElement));
            clientBox.MoveBy(rootPlaced->Rect.Location());
            intersectionState.RootBounds = clientBox;
          }
          rootUsedZoom = rootBox.Style().UsedZoom();
          return;
        }

        rootRenderer = DynamicDowncast<RenderBlock>(Root()->Renderer());
        if (!rootRenderer || !rootRenderer->IsContainingBlockAncestorFor(*targetRenderer))
        {
          return;
        }

        intersectionState.CanComputeIntersection = true;
        if (Root() == &target.NodeDocument())
        {
          intersectionState.RootBounds = RectF(layoutViewportRectForIntersection());
        }
        else if (rootRenderer->HasNonVisibleOverflow())
        {
          intersectionState.RootBounds = RectF(rootRenderer->PaddingBoxRect());
        }
        else
        {
          intersectionState.RootBounds = RectF(PointF(), SizeF(rootRenderer->Size()));
        }

        rootUsedZoom = rootRenderer->Style().UsedZoom();

        return;
      }

      if (targetRenderer->GetDocument().Frame() != &hostFrameView.Frame())
      {
        return;
      }

      intersectionState.CanComputeIntersection = true;
      rootUsedZoom = hostFrameView.GetRenderView()->Style().UsedZoom();
      intersectionState.RootBounds = RectF(layoutViewportRectForIntersection());
    };

    computeRootBounds();
    if (!intersectionState.CanComputeIntersection)
    {
      intersectionState.ObservationChanged = isFirstObservation || *registration.PreviousThresholdIndex != 0;
      return intersectionState;
    }

    if (applyRootMargin == ApplyRootMargin::Yes)
    {
      ExpandRootBoundsWithRootMargin(intersectionState.RootBounds, ScrollMarginBox(), rootUsedZoom);
      ExpandRootBoundsWithRootMargin(intersectionState.RootBounds, RootMarginBox(), rootUsedZoom);
    }

    auto localTargetBounds = [&]() -> RectF
    {
      if (isPlaced)
      {
        auto bounds = targetFragments.front().Rect;
        for (const auto &placed : targetFragments)
        {
          bounds.UniteEvenIfEmpty(placed.Rect);
        }
        return bounds;
      }

      if (auto *renderBox = DynamicDowncast<RenderBox>(*targetRenderer))
      {
        return RectF(renderBox->BorderBoundingBox());
      }

      if (Is<RenderInline>(targetRenderer))
      {
        List<LayoutRect> rects;
        targetRenderer->BoundingRects(rects, {});
        return RectF(UnionRect(rects));
      }

      if (auto *renderLineBreak = DynamicDowncast<RenderLineBreak>(targetRenderer))
      {
        return RectF(LayoutRect(renderLineBreak->LinesBoundingBox()));
      }

      // FIXME: Implement for SVG etc.
      return {};
    }();

    auto targetToAbsolute = [&]
    {
      return isPlaced ? fromView(placement->ToView(targetFragments.front(), localTargetBounds).BoundingBox())
                      : targetRenderer->LocalToAbsoluteQuad(QuadF(localTargetBounds)).BoundingBox();
    };
    // Without a root element, it's there already.
    auto rootToAbsolute = [&](const RectF &rect)
    {
      if (isPlaced)
      {
        return rootPlaced ? fromView(placement->ToView(*rootPlaced, rect).BoundingBox()) : rect;
      }
      return Root() ? rootRenderer->LocalToAbsoluteQuad(QuadF(rect)).BoundingBox() : rect;
    };

    auto rootRelativeTargetRect = [&]() -> Maybe<LayoutRect>
    {
      if (isPlaced)
      {
        auto clipped = placement->ClippedRectOf(targetFragments.front(), localTargetBounds, rootPlaced,
                                                [&](const painting::FragmentOverflowClip &clip)
                                                {
                                                  auto rect = RectF(painting::FragmentOverflowClipRect(clip));
                                                  if (!clip.IsClipProperty && clip.Box->IsScrollContainer())
                                                  {
                                                    ExpandRootBoundsWithRootMargin(
                                                      rect, ScrollMarginBox(), clip.Box->Style().UsedZoom());
                                                  }
                                                  return rect;
                                                });
        return clipped ? Maybe<LayoutRect>(LayoutRect(rootPlaced ? *clipped : fromView(*clipped))) : null;
      }

      if (targetRenderer->IsSkippedContent())
      {
        return null;
      }

      if (Root())
      {
        auto result = targetRenderer->ComputeVisibleRectsInContainer(
          RenderObject::RepaintRects(LayoutRect(localTargetBounds)), rootRenderer,
          {
            .HasPositionFixedDescendant = false,
            .DirtyRectIsFlipped = false,
            .DescendantNeedsEnclosingRectI = false,
            .Options = {VisibleRectContext::Option::UseEdgeInclusiveIntersection,
                        VisibleRectContext::Option::ApplyCompositedClips,
                        VisibleRectContext::Option::ApplyCompositedContainerScrolls},
            .ScrollMargin = {},
          });
        if (!result)
        {
          return null;
        }
        return result->ClippedOverflowRect;
      }

      return ComputeClippedRectInRootContentsSpace(LayoutRect(localTargetBounds), *targetRenderer,
                                                   ScrollMarginBox());
    }();

    auto rootLocalIntersectionRect = intersectionState.RootBounds;
    intersectionState.IsIntersecting =
      rootRelativeTargetRect
      && rootLocalIntersectionRect.EdgeInclusiveIntersect(RectF(*rootRelativeTargetRect));

    if (isFirstObservation || intersectionState.IsIntersecting)
    {
      intersectionState.AbsoluteTargetRect = targetToAbsolute();
    }

    if (intersectionState.IsIntersecting)
    {
      // If implicit root, rootLocalIntersectionRect is already in absolute coordinates. There's no frame
      // tree, so the target is in the root's frame, and the rect needs no mapping between frames.
      intersectionState.AbsoluteIntersectionRect = rootToAbsolute(rootLocalIntersectionRect);

      intersectionState.IsIntersecting = intersectionState.AbsoluteIntersectionRect->EdgeInclusiveIntersect(
        *intersectionState.AbsoluteTargetRect);
    }

    if (intersectionState.IsIntersecting)
    {
      float absTargetArea = intersectionState.AbsoluteTargetRect->Area();
      if (absTargetArea)
      {
        intersectionState.IntersectionRatio =
          intersectionState.AbsoluteIntersectionRect->Area() / absTargetArea;
      }
      else
      {
        intersectionState.IntersectionRatio = 1;
      }

      size_t thresholdIndex = 0;
      for (auto threshold : Thresholds())
      {
        if (!(threshold <= intersectionState.IntersectionRatio
              || AreEssentiallyEqual<float>(static_cast<float>(threshold),
                                            intersectionState.IntersectionRatio)))
        {
          break;
        }
        ++thresholdIndex;
      }

      intersectionState.ThresholdIndex = thresholdIndex;
    }

    intersectionState.ObservationChanged =
      isFirstObservation || intersectionState.ThresholdIndex != registration.PreviousThresholdIndex;
    if (intersectionState.ObservationChanged)
    {
      intersectionState.AbsoluteRootBounds = rootToAbsolute(intersectionState.RootBounds);

      if (!intersectionState.AbsoluteTargetRect)
      {
        intersectionState.AbsoluteTargetRect = targetToAbsolute();
      }
    }

    return intersectionState;
  }

  auto IntersectionObserver::UpdateObservations(const Frame &hostFrame) noexcept -> NeedNotify
  {
    RefPtr<FrameView> hostFrameView = ShareRefPtr(hostFrame.View());
    if (!hostFrameView)
    {
      return NeedNotify::No;
    }

    auto timestamp = NowTimestamp();
    if (!timestamp)
    {
      return NeedNotify::No;
    }

    auto needNotify = NeedNotify::No;

    for (auto &target : ObservationTargets())
    {
      auto &targetRegistrations = target->IntersectionObserverDataIfExists()->Registrations;
      auto registration = std::ranges::find_if(targetRegistrations, [&](auto &registration)
                                               { return registration.Observer.get() == this; });
      krys_debug_assert(registration != targetRegistrations.end());

      // There's no frame tree, so every observation is in the host frame's origin, and the root margin
      // applies.
      auto intersectionState =
        ComputeIntersectionState(*registration, *hostFrameView, *target, ApplyRootMargin::Yes);

      if (intersectionState.ObservationChanged)
      {
        RectF targetBoundingClientRect;
        RectF clientIntersectionRect;
        RectF clientRootBounds;
        if (intersectionState.CanComputeIntersection)
        {
          krys_debug_assert(intersectionState.AbsoluteTargetRect);
          krys_debug_assert(intersectionState.AbsoluteRootBounds);

          auto *targetFrameView = target->NodeDocument().View();
          targetBoundingClientRect = targetFrameView->AbsoluteToClientRect(
            *intersectionState.AbsoluteTargetRect, target->Renderer()->Style().UsedZoom());
          clientRootBounds =
            hostFrameView->AbsoluteToLayoutViewportRect(*intersectionState.AbsoluteRootBounds);

          if (intersectionState.IsIntersecting)
          {
            krys_debug_assert(intersectionState.AbsoluteIntersectionRect);
            clientIntersectionRect = targetFrameView->AbsoluteToClientRect(
              *intersectionState.AbsoluteIntersectionRect, target->Renderer()->Style().UsedZoom());
          }
        }

        AppendQueuedEntry(IntersectionObserverEntry::Create({
          .Time = *timestamp,
          .RootBounds = DOMRectInit {clientRootBounds.X(), clientRootBounds.Y(), clientRootBounds.Width(),
                                     clientRootBounds.Height()},
          .BoundingClientRect = {targetBoundingClientRect.X(), targetBoundingClientRect.Y(),
                                 targetBoundingClientRect.Width(), targetBoundingClientRect.Height()},
          .IntersectionRect = {clientIntersectionRect.X(), clientIntersectionRect.Y(),
                               clientIntersectionRect.Width(), clientIntersectionRect.Height()},
          .IntersectionRatio = intersectionState.IntersectionRatio,
          .Target = ShareRefPtr(target.get()),
          .IsIntersecting = intersectionState.ThresholdIndex > 0,
        }));

        needNotify = NeedNotify::Yes;
        registration->PreviousThresholdIndex = intersectionState.ThresholdIndex;
      }
    }

    return needNotify;
  }

  Maybe<DOMHighResTimeStamp> IntersectionObserver::NowTimestamp() const noexcept
  {
    if (!_callback || !_document)
    {
      return null;
    }

    auto *window = _document->Window();
    if (!window)
    {
      return null;
    }
    return window->FrozenNowTimestamp();
  }

  void IntersectionObserver::AppendQueuedEntry(Ref<IntersectionObserverEntry> &&entry) noexcept
  {
    krys_debug_assert(entry->Target());
    _queuedEntries.push_back(krys::move(entry));
  }

  void IntersectionObserver::Notify() noexcept
  {
    if (_queuedEntries.empty())
    {
      return;
    }

    auto records = TakeRecords();
    auto targetsWaitingForFirstObservation = std::exchange(_targetsWaitingForFirstObservation, {});

    if (!_callback || !_document)
    {
      return;
    }

    Ref<IntersectionObserver> protectedThis = ShareRef(*this);
    _callback(records, *this);
  }
}
