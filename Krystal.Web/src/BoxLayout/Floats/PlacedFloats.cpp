/*
 * Copyright (C) 2018-2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/BoxLayout/Floats/PlacedFloats.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutContainingBlockChainIterator.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include <algorithm>

namespace krys::web::layout
{
  PlacedFloats::Item::Item(const Box &layoutBox, Position position, const BoxGeometry &absoluteBoxGeometry,
                           LayoutPoint localTopLeft, Maybe<size_t> line) noexcept
      : _layoutBox(ShareCheckedPtr(&layoutBox)), _position(position),
        _absoluteBoxGeometry(absoluteBoxGeometry), _localTopLeft(localTopLeft),
        _shape(ShareRefPtr(layoutBox.Shape())), _placedByLine(line)
  {
  }

  PlacedFloats::Item::Item(Position position, const BoxGeometry &absoluteBoxGeometry,
                           LayoutPoint localTopLeft, RefPtr<const LayoutShape> &&shape) noexcept
      : _position(position), _absoluteBoxGeometry(absoluteBoxGeometry), _localTopLeft(localTopLeft),
        _shape(krys::move(shape))
  {
  }

  BoxGeometry PlacedFloats::Item::GetBoxGeometry() const noexcept
  {
    auto boxGeometry = BoxGeometry {_absoluteBoxGeometry};
    boxGeometry.SetTopLeft(_localTopLeft);
    return boxGeometry;
  }

  PlacedFloats::Item::~Item() noexcept = default;

  PlacedFloats::PlacedFloats(const ElementBox &blockFormattingContextRoot) noexcept
      : PlacedFloats(blockFormattingContextRoot, blockFormattingContextRoot.GetWritingMode().IsBidiLTR())
  {
  }

  PlacedFloats::PlacedFloats(const ElementBox &blockFormattingContextRoot, bool isLeftToRight) noexcept
      : _blockFormattingContextRoot(ShareCheckedRef(blockFormattingContextRoot)),
        _isLeftToRight(isLeftToRight)
  {
    // Or a box whose inline content is measured by itself.
    krys_debug_assert(blockFormattingContextRoot.EstablishesBlockFormattingContext()
                      || blockFormattingContextRoot.EstablishesInlineFormattingContext());
  }

  void PlacedFloats::Add(Item newFloatItem) noexcept
  {
    auto isStartPositioned = newFloatItem.IsStartPositioned();
    _positionTypes.Add(isStartPositioned ? PositionType::Start : PositionType::End);

    if (_list.empty())
    {
      _list.push_back(krys::move(newFloatItem));
      UpdateReachesFrom(0);
      return;
    }

    // The integration codepath does not construct a layout box for the float item.
    krys_debug_assert(!newFloatItem.LayoutBox()
                      || std::ranges::none_of(_list,
                                              [&](auto &entry)
                                              {
                                                return entry.LayoutBox() == newFloatItem.LayoutBox()
                                                       && entry.AbsoluteRectWithMargin().Top()
                                                            == newFloatItem.AbsoluteRectWithMargin().Top();
                                              }));

    // When adding a new float item to the list, we have to ensure that it is definitely the left(right)-most
    // item. Normally it is, but negative inline-axis margins can push the float box beyond another float box.
    // Float items in _list list should stay in inline-axis position order (left/right edge) on the same
    // block-axis position.
    auto inlineAxisMargin = newFloatItem.InlineAxisMargin();
    auto hasNegativeInlineAxisMargin =
      (isStartPositioned && inlineAxisMargin.Start < 0) || (!isStartPositioned && inlineAxisMargin.End < 0);
    if (!hasNegativeInlineAxisMargin)
    {
      _list.push_back(krys::move(newFloatItem));
      UpdateReachesFrom(_list.size() - 1);
      return;
    }

    for (size_t i = _list.size(); i--;)
    {
      auto &floatItem = _list[i];
      if (isStartPositioned != floatItem.IsStartPositioned())
      {
        continue;
      }

      auto isInlineAxisOrdered = [&]
      {
        if (newFloatItem.AbsoluteRectWithMargin().Top() > floatItem.AbsoluteRectWithMargin().Top())
        {
          // There's no more floats on this block axis position.
          return true;
        }
        return (isStartPositioned
                && newFloatItem.AbsoluteRectWithMargin().Right()
                     >= floatItem.AbsoluteRectWithMargin().Right())
               || (!isStartPositioned
                   && newFloatItem.AbsoluteRectWithMargin().Left()
                        <= floatItem.AbsoluteRectWithMargin().Left());
      };
      if (isInlineAxisOrdered())
      {
        _list.insert(_list.begin() + static_cast<ptrdiff_t>(i + 1), krys::move(newFloatItem));
        UpdateReachesFrom(i + 1);
        return;
      }
    }
    _list.insert(_list.begin(), krys::move(newFloatItem));
    UpdateReachesFrom(0);
  }

  bool PlacedFloats::Remove(const Box &floatBox) noexcept
  {
    if (!std::erase_if(_list, [&](const Item &item) { return item.LayoutBox() == &floatBox; }))
    {
      return false;
    }
    UpdateReachesFrom(0);
    return true;
  }

  void PlacedFloats::UpdateReachesFrom(size_t index) noexcept
  {
    _reaches.resize(_list.size());
    for (; index < _list.size(); ++index)
    {
      const auto &item = _list[index];
      auto reach = index ? _reaches[index - 1] : Reach {};
      auto &side = item.IsStartPositioned() ? reach.Start : reach.End;
      side = std::max(side, item.AbsoluteRectWithMargin().Bottom());
      _reaches[index] = reach;
    }
  }

  bool PlacedFloats::Item::IsInFormattingContextOf(const ElementBox &formattingContextRoot) const noexcept
  {
    krys_debug_assert(formattingContextRoot.EstablishesFormattingContext());
    krys_debug_assert(!Is<InitialContainingBlock>(*_layoutBox));
    for (auto &containingBlock : ContainingBlockChain(*_layoutBox))
    {
      if (&containingBlock == &formattingContextRoot)
      {
        return true;
      }
    }
    krys_debug_assert(false);
    return false;
  }

  void PlacedFloats::RemoveAfter(size_t count) noexcept
  {
    if (count < _list.size())
    {
      _list.erase(_list.begin() + static_cast<ptrdiff_t>(count), _list.end());
      _reaches.resize(count);
    }
  }

  void PlacedFloats::Clear() noexcept
  {
    _list.clear();
    _reaches.clear();
    _positionTypes = {};
  }

  Maybe<LayoutUnit> PlacedFloats::HighestPositionOnBlockAxis() const noexcept
  {
    auto highestBlockAxisPosition = Maybe<LayoutUnit> {};
    for (auto &floatItem : _list)
    {
      highestBlockAxisPosition =
        !highestBlockAxisPosition
          ? floatItem.AbsoluteRectWithMargin().Top()
          : std::min(*highestBlockAxisPosition, floatItem.AbsoluteRectWithMargin().Top());
    }
    return highestBlockAxisPosition;
  }

  Maybe<LayoutUnit> PlacedFloats::LowestPositionOnBlockAxis(css::computed::Clear type) const noexcept
  {
    const auto start =
      type == css::computed::Clear::InlineEnd ? LayoutUnit::Min() : ReachOfFirst(_list.size(), true);
    const auto end =
      type == css::computed::Clear::InlineStart ? LayoutUnit::Min() : ReachOfFirst(_list.size(), false);
    const auto lowest = std::max(start, end);
    return lowest == LayoutUnit::Min() ? null : Maybe<LayoutUnit>(lowest);
  }

  void PlacedFloats::ShrinkToFit() noexcept
  {
    _list.shrink_to_fit();
  }
}
