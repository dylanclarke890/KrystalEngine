/*
 * Copyright (C) 2011 Google Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following disclaimer
 * in the documentation and/or other materials provided with the
 * distribution.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Editing/Selection/RenderedPosition.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Editing/Selection/InlineRunAndOffset.hpp"
#include "Krystal.Web/Editing/Selection/VisiblePosition.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web
{
  namespace
  {
    /// @brief The node that @p position, on no line, is rendered in.
    KRYS_NODISCARD Node *RenderedNodeAt(const Position &position) noexcept
    {
      krys_debug_assert(position.IsNotNull());
      Node *node = nullptr;
      switch (position.GetAnchorType())
      {
        case Position::AnchorType::PositionIsOffsetInAnchor:
          node = position.ComputeNodeAfterPosition();
          if (!node || !RenderedStyleOf(*node))
          {
            node = position.AnchorNode()->LastChild();
          }
          break;

        case Position::AnchorType::PositionIsBeforeAnchor:
        case Position::AnchorType::PositionIsAfterAnchor:  break;

        case Position::AnchorType::PositionIsBeforeChildren:
          node = position.AnchorNode()->FirstChild();
          break;
        case Position::AnchorType::PositionIsAfterChildren: node = position.AnchorNode()->LastChild(); break;
      }
      if (!node || !RenderedStyleOf(*node))
      {
        node = position.AnchorNode();
      }
      return node && RenderedStyleOf(*node) ? node : nullptr;
    }

    KRYS_NODISCARD const RenderObject *RendererFromPosition(const Position &position) noexcept
    {
      auto *node = RenderedNodeAt(position);
      return node ? node->Renderer() : nullptr;
    }
  }

  RenderedPosition::RenderedPosition() noexcept = default;

  RenderedPosition::RenderedPosition(RenderedLeaf leaf, uint32 offset) noexcept
      : _node(ShareRefPtr(leaf.GetNode())), _leaf(krys::move(leaf)), _offset(offset)
  {
  }

  RenderedPosition::RenderedPosition(const VisiblePosition &position) noexcept
      : RenderedPosition(position.DeepEquivalent(), position.GetAffinity())
  {
  }

  RenderedPosition::RenderedPosition(const Position &position, Affinity affinity) noexcept
      : _position(position), _affinity(affinity)
  {
    if (position.IsNull())
    {
      return;
    }
    auto [leaf, offset] = RenderedLeafAt(position, affinity);
    _node = ShareRefPtr(leaf ? leaf.GetNode() : RenderedNodeAt(position));
    _leaf = krys::move(leaf);
    _offset = offset;
  }

  RenderedLeaf RenderedPosition::PreviousLeafOnLine() const noexcept
  {
    return _leaf.LeftwardIgnoringLineBreaks();
  }

  RenderedLeaf RenderedPosition::NextLeafOnLine() const noexcept
  {
    return _leaf.RightwardIgnoringLineBreaks();
  }

  bool RenderedPosition::IsEquivalent(const RenderedPosition &other) const noexcept
  {
    return (_node == other._node && _leaf == other._leaf && _offset == other._offset)
           || (AtLeftmostOffsetInBox() && other.AtRightmostOffsetInBox()
               && PreviousLeafOnLine() == other._leaf)
           || (AtRightmostOffsetInBox() && other.AtLeftmostOffsetInBox() && NextLeafOnLine() == other._leaf);
  }

  uint8 RenderedPosition::BidiLevelOnLeft() const noexcept
  {
    auto box = AtLeftmostOffsetInBox() ? PreviousLeafOnLine() : _leaf;
    return box ? box.BidiLevel() : 0;
  }

  uint8 RenderedPosition::BidiLevelOnRight() const noexcept
  {
    auto box = AtRightmostOffsetInBox() ? NextLeafOnLine() : _leaf;
    return box ? box.BidiLevel() : 0;
  }

  RenderedPosition RenderedPosition::LeftBoundaryOfBidiRun(uint8 bidiLevelOfRun) const noexcept
  {
    if (!_leaf || bidiLevelOfRun > _leaf.BidiLevel())
    {
      return RenderedPosition();
    }

    auto box = _leaf;
    do
    {
      auto prev = box.LeftwardIgnoringLineBreaks();
      if (!prev || prev.BidiLevel() < bidiLevelOfRun)
      {
        return RenderedPosition(box, box.LeftmostOffset());
      }
      box = prev;
    } while (box);

    krys_unreachable();
  }

  RenderedPosition RenderedPosition::RightBoundaryOfBidiRun(uint8 bidiLevelOfRun) const noexcept
  {
    if (!_leaf || bidiLevelOfRun > _leaf.BidiLevel())
    {
      return RenderedPosition();
    }

    auto box = _leaf;
    do
    {
      auto next = box.RightwardIgnoringLineBreaks();
      if (!next || next.BidiLevel() < bidiLevelOfRun)
      {
        return RenderedPosition(box, box.RightmostOffset());
      }
      box = next;
    } while (box);

    krys_unreachable();
  }

  bool RenderedPosition::AtLeftBoundaryOfBidiRun(ShouldMatchBidiLevel shouldMatchBidiLevel,
                                                 uint8 bidiLevelOfRun) const noexcept
  {
    if (!_leaf)
    {
      return false;
    }

    if (AtLeftmostOffsetInBox())
    {
      if (shouldMatchBidiLevel == ShouldMatchBidiLevel::IgnoreBidiLevel)
      {
        return !PreviousLeafOnLine() || PreviousLeafOnLine().BidiLevel() < _leaf.BidiLevel();
      }
      return _leaf.BidiLevel() >= bidiLevelOfRun
             && (!PreviousLeafOnLine() || PreviousLeafOnLine().BidiLevel() < bidiLevelOfRun);
    }

    if (AtRightmostOffsetInBox())
    {
      if (shouldMatchBidiLevel == ShouldMatchBidiLevel::IgnoreBidiLevel)
      {
        return NextLeafOnLine() && _leaf.BidiLevel() < NextLeafOnLine().BidiLevel();
      }
      return NextLeafOnLine() && _leaf.BidiLevel() < bidiLevelOfRun
             && NextLeafOnLine().BidiLevel() >= bidiLevelOfRun;
    }

    return false;
  }

  bool RenderedPosition::AtRightBoundaryOfBidiRun(ShouldMatchBidiLevel shouldMatchBidiLevel,
                                                  uint8 bidiLevelOfRun) const noexcept
  {
    if (!_leaf)
    {
      return false;
    }

    if (AtRightmostOffsetInBox())
    {
      if (shouldMatchBidiLevel == ShouldMatchBidiLevel::IgnoreBidiLevel)
      {
        return !NextLeafOnLine() || NextLeafOnLine().BidiLevel() < _leaf.BidiLevel();
      }
      return _leaf.BidiLevel() >= bidiLevelOfRun
             && (!NextLeafOnLine() || NextLeafOnLine().BidiLevel() < bidiLevelOfRun);
    }

    if (AtLeftmostOffsetInBox())
    {
      if (shouldMatchBidiLevel == ShouldMatchBidiLevel::IgnoreBidiLevel)
      {
        return PreviousLeafOnLine() && _leaf.BidiLevel() < PreviousLeafOnLine().BidiLevel();
      }
      return PreviousLeafOnLine() && _leaf.BidiLevel() < bidiLevelOfRun
             && PreviousLeafOnLine().BidiLevel() >= bidiLevelOfRun;
    }

    return false;
  }

  Position RenderedPosition::PositionAtLeftBoundaryOfBiDiRun() const noexcept
  {
    krys_debug_assert(AtLeftBoundaryOfBidiRun());

    if (AtLeftmostOffsetInBox())
    {
      return CreateDeprecatedLegacyPosition(RefPtr<Node>(_node), _offset);
    }

    return CreateDeprecatedLegacyPosition(ShareRefPtr(NextLeafOnLine().GetNode()),
                                          NextLeafOnLine().LeftmostOffset());
  }

  Position RenderedPosition::PositionAtRightBoundaryOfBiDiRun() const noexcept
  {
    krys_debug_assert(AtRightBoundaryOfBidiRun());

    if (AtRightmostOffsetInBox())
    {
      return CreateDeprecatedLegacyPosition(RefPtr<Node>(_node), _offset);
    }

    return CreateDeprecatedLegacyPosition(ShareRefPtr(PreviousLeafOnLine().GetNode()),
                                          PreviousLeafOnLine().RightmostOffset());
  }

  RectI RenderedPosition::AbsoluteRect(CaretRectMode caretRectMode) const noexcept
  {
    // FIXME: This is from the render tree whatever lays the page out.
    if (_position.IsNull())
    {
      return RectI();
    }
    auto boxAndOffset = _position.GetInlineBoxAndOffset(_affinity);
    const auto *renderer = boxAndOffset.Box ? &boxAndOffset.Box->Renderer() : RendererFromPosition(_position);
    if (!renderer)
    {
      return RectI();
    }
    auto localRect = SnappedRectI(ComputeLocalCaretRect(*renderer, boxAndOffset, caretRectMode));
    return localRect == RectI()
             ? RectI()
             : renderer->LocalToAbsoluteQuad(QuadF(RectF(localRect))).EnclosingBoundingBox();
  }

  Maybe<dom::BoundaryPoint> RenderedPosition::BoundaryPoint() const noexcept
  {
    if (!_leaf)
    {
      return null;
    }

    auto *node = _leaf.GetNode();
    if (!node)
    {
      return null;
    }

    return dom::BoundaryPoint {ShareRef(*node), Offset()};
  }

  bool RenderObjectContainsPosition(const RenderObject *target, const Position &position) noexcept
  {
    for (auto *renderer = RendererFromPosition(position); renderer && renderer->GetNode();
         renderer = renderer->Parent())
    {
      if (renderer == target)
      {
        return true;
      }
    }
    return false;
  }
}
