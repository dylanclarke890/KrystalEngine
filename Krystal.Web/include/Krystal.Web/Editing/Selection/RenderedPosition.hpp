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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/DOM/Ranges/BoundaryPoint.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/RenderedLine.hpp"
#include "Krystal.Web/Editing/Selection/TextAffinity.hpp"
#include "Krystal.Web/Rendering/Selection/CaretRectComputation.hpp"

namespace krys::web
{
  class RenderObject;
  class VisiblePosition;

  /// @brief Where a position renders: the leaf box on its line and the caret offset in it.
  class RenderedPosition
  {
  private:
    Position _position;
    Affinity _affinity {Affinity::Downstream};
    RefPtr<Node> _node;
    RenderedLeaf _leaf;
    uint32 _offset {0};

  public:
    RenderedPosition() noexcept;

    explicit RenderedPosition(const VisiblePosition &position) noexcept;

    explicit RenderedPosition(const Position &position, Affinity affinity) noexcept;

    KRYS_NODISCARD bool IsEquivalent(const RenderedPosition &other) const noexcept;

    KRYS_NODISCARD bool IsNull() const noexcept
    {
      return !_node;
    }

    KRYS_NODISCARD const RenderedLine *Line() const noexcept
    {
      return _leaf ? &_leaf.Line() : nullptr;
    }

    KRYS_NODISCARD RenderedLeaf Leaf() const noexcept
    {
      return _leaf;
    }

    KRYS_NODISCARD uint32 Offset() const noexcept
    {
      return _offset;
    }

    KRYS_NODISCARD uint8 BidiLevelOnLeft() const noexcept;

    KRYS_NODISCARD uint8 BidiLevelOnRight() const noexcept;

    KRYS_NODISCARD RenderedPosition LeftBoundaryOfBidiRun(uint8 bidiLevelOfRun) const noexcept;

    KRYS_NODISCARD RenderedPosition RightBoundaryOfBidiRun(uint8 bidiLevelOfRun) const noexcept;

    enum class ShouldMatchBidiLevel : bool
    {
      MatchBidiLevel,
      IgnoreBidiLevel,
    };

    KRYS_NODISCARD bool AtLeftBoundaryOfBidiRun() const noexcept
    {
      return AtLeftBoundaryOfBidiRun(ShouldMatchBidiLevel::IgnoreBidiLevel, 0);
    }

    KRYS_NODISCARD bool AtRightBoundaryOfBidiRun() const noexcept
    {
      return AtRightBoundaryOfBidiRun(ShouldMatchBidiLevel::IgnoreBidiLevel, 0);
    }

    // The following two functions return true only if the current position is at the end of the bidi run
    // of the specified bidi embedding level.
    KRYS_NODISCARD bool AtLeftBoundaryOfBidiRun(uint8 bidiLevelOfRun) const noexcept
    {
      return AtLeftBoundaryOfBidiRun(ShouldMatchBidiLevel::MatchBidiLevel, bidiLevelOfRun);
    }

    KRYS_NODISCARD bool AtRightBoundaryOfBidiRun(uint8 bidiLevelOfRun) const noexcept
    {
      return AtRightBoundaryOfBidiRun(ShouldMatchBidiLevel::MatchBidiLevel, bidiLevelOfRun);
    }

    KRYS_NODISCARD Position PositionAtLeftBoundaryOfBiDiRun() const noexcept;

    KRYS_NODISCARD Position PositionAtRightBoundaryOfBiDiRun() const noexcept;

    KRYS_NODISCARD bool AtLeftmostOffsetInBox() const noexcept
    {
      return _leaf && _offset == _leaf.LeftmostOffset();
    }

    KRYS_NODISCARD bool AtRightmostOffsetInBox() const noexcept
    {
      return _leaf && _offset == _leaf.RightmostOffset();
    }

    KRYS_NODISCARD RectI AbsoluteRect(CaretRectMode caretRectMode = CaretRectMode::Normal) const noexcept;

    KRYS_NODISCARD Maybe<dom::BoundaryPoint> BoundaryPoint() const noexcept;

  private:
    explicit RenderedPosition(RenderedLeaf leaf, uint32 offset) noexcept;

    KRYS_NODISCARD RenderedLeaf PreviousLeafOnLine() const noexcept;

    KRYS_NODISCARD RenderedLeaf NextLeafOnLine() const noexcept;

    KRYS_NODISCARD bool AtLeftBoundaryOfBidiRun(ShouldMatchBidiLevel shouldMatchBidiLevel,
                                                uint8 bidiLevelOfRun) const noexcept;

    KRYS_NODISCARD bool AtRightBoundaryOfBidiRun(ShouldMatchBidiLevel shouldMatchBidiLevel,
                                                 uint8 bidiLevelOfRun) const noexcept;
  };

  KRYS_NODISCARD bool RenderObjectContainsPosition(const RenderObject *target,
                                                   const Position &position) noexcept;
}
