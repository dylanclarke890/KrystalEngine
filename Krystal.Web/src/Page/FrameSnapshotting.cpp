/*
 * Copyright (C) 2004-2022 Apple Inc. All rights reserved.
 * Copyright (C) 2006 Alexey Proskuryakov (ap@nypop.com)
 * Copyright (C) 2008 Nokia Corporation and/or its subsidiary(-ies)
 * Copyright (C) 2013 University of Washington.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Page/FrameSnapshotting.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutChildIterator.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutDescendantIterator.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/FragmentPainter.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/RenderObject.hpp"

namespace krys::web
{
  namespace
  {
    struct ScopedFramePaintingState
    {
      KRYS_NON_COPY_MOVABLE(ScopedFramePaintingState);

      const web::Frame &Frame;
      const web::Node *Node;
      const EnumSet<web::PaintBehavior> PaintBehavior;
      const Colour BackgroundColor;

      ScopedFramePaintingState(web::Frame &frame, web::Node *node) noexcept
          : Frame(frame), Node(node), PaintBehavior(frame.View()->GetPaintBehavior()),
            BackgroundColor(frame.View()->BaseBackgroundColor())
      {
        krys_debug_assert(!node || node->Renderer());
      }

      ~ScopedFramePaintingState() noexcept
      {
        Frame.View()->SetPaintBehavior(PaintBehavior);
        Frame.View()->SetBaseBackgroundColor(BackgroundColor);
        Frame.View()->SetSubtreeToPaint(nullptr);
      }
    };
  }

  namespace
  {
    /// @brief A picture of @p imageRect of @p frame, in its document's coordinates unless @p options ask for
    /// the view's, from its box layout: of @p node alone, if it's given.
    KRYS_NODISCARD RefPtr<ImageBuffer> SnapshotFragments(Frame &frame, const RectI &imageRect,
                                                         const List<RectF> &clipRects,
                                                         const SnapshotOptions &options,
                                                         const web::Node *node) noexcept
    {
      auto &view = *frame.View();
      const auto *placement = view.Placement();
      const auto deviceScaleFactor = frame.Document()->DeviceScaleFactor();
      auto buffer = placement ? ImageBuffer::Create(SizeF(imageRect.Size()), deviceScaleFactor) : nullptr;
      if (!buffer)
      {
        return nullptr;
      }
      auto &context = buffer->Context();
      context.Translate(-PointF(imageRect.Location()));
      if (!clipRects.empty())
      {
        Path clipPath;
        for (const auto &rect : clipRects)
        {
          clipPath.AddRect(EncloseRectToDevicePixels(rect, deviceScaleFactor));
        }
        context.ClipPath(clipPath);
      }
      const auto part = painting::PaintedPart {
        .Within = node ? placement->Tree().BoxOf(*node) : nullptr,
        .IsSelectionOnly = options.Flags.contains(SnapshotFlags::PaintSelectionOnly),
        .IsWithoutSelection = options.Flags.contains(SnapshotFlags::ExcludeSelectionHighlighting)};
      if (!node && !part.IsSelectionOnly)
      {
        context.FillRect(RectF(imageRect), view.BaseBackgroundColor());
      }
      if (!options.Flags.contains(SnapshotFlags::InViewCoordinates))
      {
        context.Translate(PointF(view.GetScrollPosition()));
      }
      view.PaintFragments(context, deviceScaleFactor, part);
      return buffer;
    }

    /// @brief What @p node and everything in it take up in @p view's document, or nothing if it has no box.
    KRYS_NODISCARD RectI DocumentRectOf(const web::Node &node, FrameView &view) noexcept
    {
      const auto *placement = view.Placement();
      const auto *root = placement ? placement->Tree().BoxOf(node) : nullptr;
      if (!root)
      {
        return {};
      }
      auto rect = RectF {};
      const auto add = [&](const layout::Box &box)
      {
        for (const auto &placed : placement->FragmentsOf(box))
        {
          rect.Unite(placement->ToView(placed, placed.Rect).BoundingBox());
        }
      };
      add(*root);
      if (const auto *element = DynamicDowncast<layout::ElementBox>(*root))
      {
        for (const auto &box : layout::DescendantsOfType<layout::Box>(*element))
        {
          add(box);
        }
      }
      rect.Move(SizeF(PointF(view.GetScrollPosition()).X(), PointF(view.GetScrollPosition()).Y()));
      return SnappedRectI(LayoutRect(rect));
    }
  }

  RefPtr<ImageBuffer> SnapshotFrameRect(Frame &frame, const RectI &imageRect,
                                        SnapshotOptions options) noexcept
  {
    List<RectF> clipRects;
    return SnapshotFrameRectWithClip(frame, imageRect, clipRects, krys::move(options));
  }

  // FIXME: The page's scale when it delegates scaling to the host, once pages can.
  RefPtr<ImageBuffer> SnapshotFrameRectWithClip(Frame &frame, const RectI &imageRect,
                                                const List<RectF> &clipRects,
                                                SnapshotOptions options) noexcept
  {
    Ref<web::Document> document = ShareRef(*frame.Document());
    (void)document->UpdateLayout();
    if (document->GetSettings().UsesBoxLayout)
    {
      return SnapshotFragments(frame, imageRect, clipRects, options, nullptr);
    }

    FrameView::SelectionInSnapshot shouldIncludeSelection = FrameView::IncludeSelection;
    if (options.Flags.contains(SnapshotFlags::ExcludeSelectionHighlighting))
    {
      shouldIncludeSelection = FrameView::ExcludeSelection;
    }

    FrameView::CoordinateSpaceForSnapshot coordinateSpace = FrameView::DocumentCoordinates;
    if (options.Flags.contains(SnapshotFlags::InViewCoordinates))
    {
      coordinateSpace = FrameView::ViewCoordinates;
    }

    ScopedFramePaintingState state(frame, nullptr);

    auto paintBehavior = state.PaintBehavior;
    if (options.Flags.contains(SnapshotFlags::ForceBlackText))
    {
      paintBehavior.Add(PaintBehavior::ForceBlackText);
    }
    if (options.Flags.contains(SnapshotFlags::PaintSelectionOnly))
    {
      paintBehavior.Add(PaintBehavior::SelectionOnly);
    }
    if (options.Flags.contains(SnapshotFlags::PaintSelectionAndBackgroundsOnly))
    {
      paintBehavior.Add(PaintBehavior::SelectionAndBackgroundsOnly);
    }
    if (options.Flags.contains(SnapshotFlags::PaintEverythingExcludingSelection))
    {
      paintBehavior.Add(PaintBehavior::ExcludeSelection);
    }
    if (options.Flags.contains(SnapshotFlags::ExcludeReplacedContentExceptForIFrames))
    {
      paintBehavior.Add(PaintBehavior::ExcludeReplacedContentExceptForIFrames);
    }
    if (options.Flags.contains(SnapshotFlags::ExcludeText))
    {
      paintBehavior.Add(PaintBehavior::ExcludeText);
    }
    if (options.Flags.contains(SnapshotFlags::FixedAndStickyLayersOnly))
    {
      paintBehavior.Add(PaintBehavior::FixedAndStickyLayersOnly);
    }
    if (options.Flags.contains(SnapshotFlags::DraggableElement))
    {
      paintBehavior.Add(PaintBehavior::DraggableSnapshot);
    }

    // Other paint behaviors are set by paintContentsForSnapshot.
    frame.View()->SetPaintBehavior(paintBehavior);

    float scaleFactor = document->DeviceScaleFactor();
    if (options.Flags.contains(SnapshotFlags::PaintWith3xBaseScale))
    {
      scaleFactor = 3;
    }

    if (options.Flags.contains(SnapshotFlags::PaintWithIntegralScaleFactor))
    {
      scaleFactor = std::ceil(scaleFactor);
    }

    auto buffer = ImageBuffer::Create(SizeF(imageRect.Size()), scaleFactor);
    if (!buffer)
    {
      return nullptr;
    }

    buffer->Context().Translate(-PointF(imageRect.Location()));

    if (!clipRects.empty())
    {
      Path clipPath;
      for (const auto &rect : clipRects)
      {
        clipPath.AddRect(EncloseRectToDevicePixels(rect, scaleFactor));
      }
      buffer->Context().ClipPath(clipPath);
    }

    frame.View()->PaintContentsForSnapshot(buffer->Context(), imageRect, shouldIncludeSelection,
                                           coordinateSpace);
    return buffer;
  }

  RefPtr<ImageBuffer> SnapshotSelection(Frame &frame, SnapshotOptions options) noexcept
  {
    auto &selection = frame.Document()->Selection();

    if (!selection.IsRange())
    {
      return nullptr;
    }

    RectF selectionBounds = selection.SelectionBounds();

    // It is possible for the selection bounds to be empty; see https://bugs.webkit.org/show_bug.cgi?id=56645.
    if (selectionBounds.IsEmpty())
    {
      return nullptr;
    }

    options.Flags.Add(SnapshotFlags::PaintSelectionOnly);
    return SnapshotFrameRect(frame, EnclosingRectI(selectionBounds), krys::move(options));
  }

  RefPtr<ImageBuffer> SnapshotNode(Frame &frame, web::Node &node, SnapshotOptions options) noexcept
  {
    if (frame.Document()->GetSettings().UsesBoxLayout)
    {
      (void)frame.Document()->UpdateLayout();
      const auto rect = DocumentRectOf(node, *frame.View());
      return rect.IsEmpty() ? nullptr : SnapshotFragments(frame, rect, {}, options, &node);
    }
    if (!node.Renderer())
    {
      return nullptr;
    }

    ScopedFramePaintingState state(frame, &node);

    frame.View()->SetBaseBackgroundColor(Colour::transparentBlack);
    frame.View()->SetSubtreeToPaint(&node);

    LayoutRect topLevelRect;
    return SnapshotFrameRect(frame, SnappedRectI(node.Renderer()->PaintingRootRect(topLevelRect)),
                             krys::move(options));
  }
}
