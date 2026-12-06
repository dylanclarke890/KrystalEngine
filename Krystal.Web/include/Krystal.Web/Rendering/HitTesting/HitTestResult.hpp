/*
 * Copyright (C) 2006-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2014 Google Inc.
 * Copyright (C) 2012 Nokia Corporation and/or its subsidiary(-ies)
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/Css/Modules/Pseudo/PseudoElementIdentifier.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestLocation.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestRequest.hpp"

namespace krys::web
{
  class Element;
  class Frame;
  class Image;
  class Node;

  enum class HitTestProgress
  {
    Stop,
    Continue,
  };

  /// @brief What a hit test found: the innermost node under the point, the link element it's in, the point in
  /// its renderer's coordinates, and for list-based tests every node hit.
  /// FIXME: Widgets (isOverWidget's widgets), and the rest of the queries about what was hit (titles, media,
  /// links' targets, editability). (There's no spelling or dictation to ask about; see DIFFERENCES.md.)
  class HitTestResult
  {
  public:
    /// @brief The nodes a list-based test hit, in the order they were hit, each once.
    using NodeSet = List<Ref<web::Node>>;

  private:
    HitTestLocation _hitTestLocation;

    RefPtr<web::Node> _innerNode;
    RefPtr<web::Node> _innerNonSharedNode;
    PointD _doublePointInInnerNodeFrame; // The hit-tested point in innerNode frame coordinates.
    // A point in the local coordinate space of _innerNonSharedNode's renderer. Allows us to efficiently
    // determine where inside the renderer we hit on subsequent operations.
    LayoutPoint _localPoint;
    RefPtr<web::Element> _innerUrlElement;
    RefPtr<Scrollbar> _scrollbar;
    // Returns true if we are over a widget (and not in the border/padding area of a RenderWidget for
    // example).
    bool _isOverWidget {false};
    Maybe<style::PseudoElementIdentifier> _pseudoElementIdentifier;

    mutable UniquePtr<NodeSet> _listBasedTestResult;

  public:
    /// @brief The scrollbar hit, if any.
    KRYS_NODISCARD Scrollbar *GetScrollbar() const noexcept
    {
      return _scrollbar.get();
    }

    void SetScrollbar(RefPtr<Scrollbar> &&scrollbar) noexcept
    {
      _scrollbar = krys::move(scrollbar);
    }

    HitTestResult() noexcept;

    explicit HitTestResult(const LayoutPoint &point) noexcept;

    explicit HitTestResult(const LayoutRect &rect) noexcept;

    explicit HitTestResult(const HitTestLocation &location) noexcept;

    HitTestResult(const HitTestResult &other) noexcept;

    ~HitTestResult() noexcept;

    HitTestResult &operator=(const HitTestResult &other) noexcept;

    void SetInnerNode(web::Node *node) noexcept;

    KRYS_NODISCARD web::Node *InnerNode() const noexcept
    {
      return _innerNode.get();
    }

    void SetInnerNonSharedNode(web::Node *node) noexcept;

    KRYS_NODISCARD web::Node *InnerNonSharedNode() const noexcept
    {
      return _innerNonSharedNode.get();
    }

    KRYS_NODISCARD web::Element *InnerNonSharedElement() const noexcept;

    void SetUrlElement(web::Element *element) noexcept;

    KRYS_NODISCARD web::Element *UrlElement() const noexcept
    {
      return _innerUrlElement.get();
    }

    KRYS_NODISCARD bool IsOverWidget() const noexcept
    {
      return _isOverWidget;
    }

    void SetIsOverWidget(bool isOverWidget) noexcept
    {
      _isOverWidget = isOverWidget;
    }

    KRYS_NODISCARD Maybe<style::PseudoElementIdentifier> GetPseudoElementIdentifier() const noexcept
    {
      return _pseudoElementIdentifier;
    }

    void SetPseudoElementIdentifier(Maybe<style::PseudoElementIdentifier> pseudoElementIdentifier) noexcept
    {
      _pseudoElementIdentifier = krys::move(pseudoElementIdentifier);
    }

    // Forwarded from HitTestLocation
    KRYS_NODISCARD bool IsRectBasedTest() const noexcept
    {
      return _hitTestLocation.IsRectBasedTest();
    }

    /// @brief The hit-tested point in the coordinates of the main frame.
    KRYS_NODISCARD const LayoutPoint &PointInMainFrame() const noexcept
    {
      return _hitTestLocation.Point();
    }

    KRYS_NODISCARD PointI RoundedPointInMainFrame() const noexcept
    {
      return RoundedPointI(PointInMainFrame());
    }

    /// @brief The hit-tested point in the coordinates of the frame containing the inner node.
    KRYS_NODISCARD LayoutPoint PointInInnerNodeFrame() const noexcept
    {
      return LayoutPoint(_doublePointInInnerNodeFrame);
    }

    KRYS_NODISCARD const PointD &PointDInInnerNodeFrame() const noexcept
    {
      return _doublePointInInnerNodeFrame;
    }

    KRYS_NODISCARD web::Frame *InnerNodeFrame() const noexcept;

    /// @brief The hit-tested point in the coordinates of the inner node's renderer.
    KRYS_NODISCARD const LayoutPoint &LocalPoint() const noexcept
    {
      return _localPoint;
    }

    void SetLocalPoint(const LayoutPoint &point) noexcept;

    /// @brief Moves the inner nodes out of user agent shadow trees, to their hosts.
    void SetToNonUserAgentShadowAncestor() noexcept;

    KRYS_NODISCARD const HitTestLocation &GetHitTestLocation() const noexcept
    {
      return _hitTestLocation;
    }

    KRYS_NODISCARD web::Frame *Frame() const noexcept;

    KRYS_NODISCARD bool IsOverLink() const noexcept;

    /// @brief Whether the hit-tested point is in its frame's selection.
    KRYS_NODISCARD bool IsSelected() const noexcept;

    /// @brief The `alt` text of the image or image input hit.
    KRYS_NODISCARD utf8_string AltDisplayString() const noexcept;

    /// @brief The image hit, if it has loaded.
    KRYS_NODISCARD Image *GetImage() const noexcept;

    /// @brief The box of the image hit, in absolute coordinates.
    KRYS_NODISCARD RectI ImageRect() const noexcept;

    KRYS_NODISCARD net::Url AbsoluteImageUrl() const noexcept;

    KRYS_NODISCARD net::Url AbsoluteLinkUrl() const noexcept;

    /// @brief The text of the link hit.
    KRYS_NODISCARD utf8_string TextContent() const noexcept;

    /// @brief Adds @p node to the nodes a list-based test hit.
    /// @return Whether the test can stop: never for a test of every element under the point, else once @p
    /// rect covers the whole area tested.
    HitTestProgress AddNodeToListBasedTestResult(web::Node *node, const HitTestRequest &request,
                                                 const HitTestLocation &locationInContainer,
                                                 const LayoutRect &rect = LayoutRect()) noexcept;

    HitTestProgress AddNodeToListBasedTestResult(web::Node *node, const HitTestRequest &request,
                                                 const HitTestLocation &locationInContainer,
                                                 const RectF &rect) noexcept;

    /// @brief Takes @p other's inner node if there's none yet, and adds its list of nodes.
    void Append(const HitTestResult &other, const HitTestRequest &request) noexcept;

    KRYS_NODISCARD const NodeSet &ListBasedTestResult() const noexcept;

    KRYS_NODISCARD web::Node *TargetNode() const noexcept
    {
      return InnerNode();
    }

    /// @brief The inner node, or the nearest element above it.
    KRYS_NODISCARD web::Element *TargetElement() const noexcept;

  private:
    KRYS_NODISCARD NodeSet &MutableListBasedTestResult() noexcept;

    template <typename TRect>
    HitTestProgress AddNodeToListBasedTestResultCommon(web::Node *node, const HitTestRequest &request,
                                                       const HitTestLocation &locationInContainer,
                                                       const TRect &rect) noexcept;
  };
}
