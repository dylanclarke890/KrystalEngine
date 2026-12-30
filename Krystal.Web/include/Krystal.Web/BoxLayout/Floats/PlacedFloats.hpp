/*
 * Copyright (C) 2018 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/CheckedPtr.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Floats/LayoutShape.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxGeometry.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Clear.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::layout
{
  /// @brief The floats placed in a block formatting context so far, in placement order.
  ///
  /// They're placed from its root's inline start edge, or from its line-left edge if it's created left to
  /// right whatever its root's direction. Floats of nested inline formatting contexts running the other way
  /// are converted, so whether an item is start positioned is always relative to that.
  class PlacedFloats
  {
  public:
    class Item
    {
    public:
      // FIXME: This c'tor is only used by the render tree integation codepath.
      enum class Position : bool
      {
        Start,
        End,
      };

    private:
      CheckedPtr<const Box> _layoutBox;
      Position _position;
      BoxGeometry _absoluteBoxGeometry;
      LayoutPoint _localTopLeft;
      RefPtr<const LayoutShape> _shape;
      Maybe<size_t> _placedByLine;

    public:
      Item(Position position, const BoxGeometry &absoluteBoxGeometry, LayoutPoint localTopLeft,
           RefPtr<const LayoutShape> &&shape) noexcept;

      Item(const Box &layoutBox, Position position, const BoxGeometry &absoluteBoxGeometry,
           LayoutPoint localTopLeft, Maybe<size_t> line) noexcept;

      ~Item() noexcept;

      Item(const Item &) noexcept = default;

      Item(Item &&) noexcept = default;

      Item &operator=(const Item &) noexcept = default;

      Item &operator=(Item &&) noexcept = default;

      KRYS_NODISCARD bool IsStartPositioned() const noexcept
      {
        return _position == Position::Start;
      }

      KRYS_NODISCARD bool IsEndPositioned() const noexcept
      {
        return _position == Position::End;
      }

      KRYS_NODISCARD bool IsInFormattingContextOf(const ElementBox &formattingContextRoot) const noexcept;

      KRYS_NODISCARD layout::BoxGeometry GetBoxGeometry() const noexcept;

      KRYS_NODISCARD Rect AbsoluteRectWithMargin() const noexcept
      {
        return BoxGeometry::MarginBoxRect(_absoluteBoxGeometry);
      }

      KRYS_NODISCARD Rect AbsoluteBorderBoxRect() const noexcept
      {
        return BoxGeometry::BorderBoxRect(_absoluteBoxGeometry);
      }

      KRYS_NODISCARD BoxGeometry::HorizontalEdges InlineAxisMargin() const noexcept
      {
        return _absoluteBoxGeometry.HorizontalMargin();
      }

      KRYS_NODISCARD PositionInContextRoot AbsoluteBottom() const noexcept
      {
        return {AbsoluteRectWithMargin().Bottom()};
      }

      KRYS_NODISCARD const LayoutShape *Shape() const noexcept
      {
        return _shape.get();
      }

      KRYS_NODISCARD Maybe<size_t> PlacedByLine() const noexcept
      {
        return _placedByLine;
      }

      KRYS_NODISCARD const Box *LayoutBox() const noexcept
      {
        return _layoutBox.get();
      }
    };

    using List = krys::List<Item>;

  private:
    enum class PositionType : uint8
    {
      Start,
      End,
    };

    /// @brief How far down the floats on each side reach, or as far up as can be if there are none.
    struct Reach
    {
      LayoutUnit Start {LayoutUnit::Min()};
      LayoutUnit End {LayoutUnit::Min()};
    };

    CheckedRef<const ElementBox> _blockFormattingContextRoot;
    List _list;

    /// @brief How far each float and those before it reach, so that looking back through them ends where none
    /// further back can matter.
    krys::List<Reach> _reaches;

    EnumSet<PositionType> _positionTypes;
    bool _isLeftToRight;

  public:
    explicit PlacedFloats(const ElementBox &blockFormattingContextRoot) noexcept;

    PlacedFloats(const ElementBox &blockFormattingContextRoot, bool isLeftToRight) noexcept;

    /// @brief Whether its floats are placed from its root's line-left edge, rather than its line-right one.
    KRYS_NODISCARD bool IsLeftToRight() const noexcept
    {
      return _isLeftToRight;
    }

    KRYS_NODISCARD const ElementBox &BlockFormattingContextRoot() const noexcept
    {
      return *_blockFormattingContextRoot;
    }

    KRYS_NODISCARD const List &GetList() const noexcept
    {
      return _list;
    }

    KRYS_NODISCARD const Item *Last() const noexcept
    {
      return GetList().empty() ? nullptr : &_list.back();
    }

    /// @brief Adds a float. One that columns break has an item in each, the first of them last.
    void Add(Item newFloatItem) noexcept;

    /// @brief Removes a float, with all its items; whether it was there.
    bool Remove(const Box &floatBox) noexcept;

    /// @brief Removes all but the first @p count floats.
    void RemoveAfter(size_t count) noexcept;

    void Clear() noexcept;

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return GetList().empty();
    }

    KRYS_NODISCARD bool HasStartPositioned() const noexcept
    {
      return _positionTypes.contains(PositionType::Start);
    }

    KRYS_NODISCARD bool HasEndPositioned() const noexcept
    {
      return _positionTypes.contains(PositionType::End);
    }

    /// @brief How far down the first @p count floats reach on the start side, or on the end side if not
    /// @p isStart: as far up as can be if there are none.
    KRYS_NODISCARD LayoutUnit ReachOfFirst(size_t count, bool isStart) const noexcept
    {
      const auto reach = count ? _reaches[count - 1] : Reach {};
      return isStart ? reach.Start : reach.End;
    }

    /// @brief Whether any of them reaches further down than @p position.
    KRYS_NODISCARD bool ReachBelow(LayoutUnit position) const noexcept
    {
      return !_reaches.empty() && std::max(_reaches.back().Start, _reaches.back().End) > position;
    }

    KRYS_NODISCARD Maybe<LayoutUnit> HighestPositionOnBlockAxis() const noexcept;

    KRYS_NODISCARD Maybe<LayoutUnit>
      LowestPositionOnBlockAxis(css::computed::Clear type = css::computed::Clear::Both) const noexcept;

    void ShrinkToFit() noexcept;

  private:
    /// @brief Works out how far the floats from the one at @p index on reach.
    void UpdateReachesFrom(size_t index) noexcept;
  };
}
