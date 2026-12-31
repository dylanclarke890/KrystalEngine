#include "Krystal.Web/Painting/Layers/PositionedFragments.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/SmallHashMap.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Positioned/AnchorScroll.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Transforms/TransformResolver.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/StackingContexts.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"
#include "Krystal.Web/Painting/Text/TextPainting.hpp"

#include <algorithm>
#include <ranges>

namespace krys::web::painting
{
  List<FragmentOverflowClip> OverflowClipsFor(const List<FragmentOverflowClip> &clips,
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

  LayoutSize ViewportUnscrolledOffsetFor(const layout::Box &box, const FragmentPaintScope &scope) noexcept
  {
    if (!IsFixedToViewport(box))
    {
      return {};
    }
    return FragmentScrollOffset(scope.Tree->Root(), scope);
  }

  namespace
  {
    KRYS_NODISCARD int32 LayerZIndex(const layout::Box &box) noexcept
    {
      // The page is under the top layer whatever the root's is.
      auto isInRoot = box.IsDocumentBox() || IsInTopLayer(box);
      auto zIndex = isInRoot ? null : box.Style().UsedZIndex().TryValue();
      return zIndex ? static_cast<int32>(zIndex->Value) : 0;
    }

    /// @brief Puts the layers at the end of @p positioned in tree order, which the fragments of what's on a
    /// block container's lines aren't in: each of @p groups is a box in the inline content of @p container
    /// (that box), or one of its fragments if columns break it, and where the layers it makes start.
    void PutInlineLayersInTreeOrder(const layout::ElementBox &container,
                                    Span<const Pair<const layout::Box *, size_t>> groups,
                                    List<PositionedFragment> &positioned) noexcept
    {
      // Those of one box are in order already.
      auto filledCount = size_t {0};
      for (size_t index = 0; index < groups.size() && filledCount < 2; ++index)
      {
        const auto end = index + 1 < groups.size() ? groups[index + 1].second : positioned.size();
        filledCount += end > groups[index].second ? 1 : 0;
      }
      if (filledCount < 2)
      {
        return;
      }
      auto groupsOf = SmallHashMap<const layout::Box *, SmallList<size_t, 2>> {};
      for (size_t index = 0; index < groups.size(); ++index)
      {
        groupsOf[groups[index].first].push_back(index);
      }
      auto start = groups.front().second;
      auto ordered = List<PositionedFragment> {};
      ordered.reserve(positioned.size() - start);
      auto visit = [&](this auto &self, const layout::ElementBox &parent) -> void
      {
        for (const auto *child = parent.FirstChild(); child; child = child->NextSibling())
        {
          if (auto it = groupsOf.find(child); it != groupsOf.end())
          {
            for (auto group : it->second)
            {
              auto end = group + 1 < groups.size() ? groups[group + 1].second : positioned.size();
              for (auto index = groups[group].second; index < end; ++index)
              {
                ordered.push_back(krys::move(positioned[index]));
              }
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

    /// @brief Puts the layers at the end of @p positioned in tree order, which the fragments in a table
    /// aren't in: its header is before what's before it in the tree, and what's out of flow after it all.
    /// Each of @p groups is a box in @p table and where the layers it makes start.
    void PutTableLayersInTreeOrder(const layout::ElementBox &table,
                                   Span<const Pair<const layout::Box *, size_t>> groups,
                                   List<PositionedFragment> &positioned) noexcept
    {
      auto places = HashMap<const layout::Box *, size_t> {};
      for (const auto *child = table.FirstChild(); child; child = child->NextSibling())
      {
        places.insert_or_assign(child, places.size());
      }
      auto placeOf = [&](const layout::Box *box)
      {
        while (!Is<layout::InitialContainingBlock>(*box) && !places.contains(box))
        {
          box = &box->Parent();
        }
        auto place = places.find(box);
        return place == places.end() ? places.size() : place->second;
      };
      auto order = List<Pair<size_t, size_t>> {};
      for (size_t index = 0; index < groups.size(); ++index)
      {
        order.push_back({placeOf(groups[index].first), index});
      }
      std::ranges::sort(order);
      auto start = groups.front().second;
      auto ordered = List<PositionedFragment> {};
      ordered.reserve(positioned.size() - start);
      for (const auto &[place, group] : order)
      {
        auto end = group + 1 < groups.size() ? groups[group + 1].second : positioned.size();
        for (auto index = groups[group].second; index < end; ++index)
        {
          ordered.push_back(krys::move(positioned[index]));
        }
      }
      std::ranges::move(ordered, positioned.begin() + static_cast<ptrdiff_t>(start));
    }

    /// @brief Collects the layers under @p fragment, which is at @p offset, in tree order, that are in
    /// @p within if there's one (an inline box on its lines): those in a layer that doesn't establish a
    /// stacking context too, and not those in one that does.
    void CollectPositionedFragments(const layout::BoxFragment &fragment, LayoutPoint offset,
                                    List<PositionedFragment> &positioned, const FragmentPaintScope &scope,
                                    const layout::Box *within = nullptr,
                                    const List<FragmentOverflowClip> &clips = {}) noexcept
    {
      if (fragment.HoldsOnlyFlow)
      {
        return;
      }
      const auto &container = Downcast<layout::ElementBox>(*fragment.GeneratingBox);
      // In inline content or a table, which box each's from, to put them in tree order.
      auto isInline = container.EstablishesInlineFormattingContext();
      auto display = container.Style().Display();
      auto isTable =
        display == css::computed::Display::Table || display == css::computed::Display::InlineTable;
      auto start = positioned.size();
      SmallList<Pair<const layout::Box *, size_t>, 16> groups;
      auto startGroup = [&](const layout::Box &box)
      {
        if (isInline || isTable)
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
        if (!child.RareData().IsColumnSpanner)
        {
          addInlineBoxesOf(*child.GeneratingBox);
        }
      }
      for (const auto &child : fragment.Children)
      {
        const auto &box = *child.GeneratingBox;
        if ((within && !IsInInlineBox(box, *within))
            || (!child.RareData().IsColumnSpanner
                && std::ranges::any_of(stackingInlineBoxes, [&](const layout::Box *inlineBox)
                                       { return IsInInlineBox(box, *inlineBox); })))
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
          auto stuckBy = LayoutSize {};
          if (scope.StickyOffsets && layout::IsMovedByScrolling(box))
          {
            const auto it = scope.StickyOffsets->find(&child);
            stuckBy = it == scope.StickyOffsets->end() ? LayoutSize {} : it->second;
            layerBorderBox.Move(stuckBy);
            // Its layer keeps one that's fixed to the viewport there too.
            stuckBy += ViewportUnscrolledOffsetFor(box, scope);
          }
          positioned.push_back(
            {&child, layerBorderBox, nullptr, LayerZIndex(box), OverflowClipsFor(clips, box), stuckBy});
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
            childClips.push_back(FragmentClipPropertyOf(child, borderBox.Location()));
          }
          auto contentOffset = borderBox.Location();
          if (box.ClipsOverflow())
          {
            auto scrolled = FragmentScrollOffset(box, scope);
            childClips.push_back(FragmentOverflowClipOf(child, borderBox.Location(), scrolled));
            contentOffset -= scrolled;
          }
          CollectPositionedFragments(child, contentOffset, positioned, scope, nullptr, childClips);
          continue;
        }
        CollectPositionedFragments(child, borderBox.Location(), positioned, scope, nullptr, clips);
      }
      if (groups.size() > 1 && positioned.size() > start + 1)
      {
        if (isTable)
        {
          PutTableLayersInTreeOrder(container, groups, positioned);
        }
        else
        {
          PutInlineLayersInTreeOrder(container, groups, positioned);
        }
      }
    }

    /// @brief Where a box is in the tree: its place in each of its ancestors' children, from the root down,
    /// by `order` in a flex or grid container.
    using LayerTreePosition = List<Pair<int32, size_t>>;

    /// @brief Puts @p positioned, layers in tree order but for the columns they're in, in tree order, with
    /// the fragments of each box that columns break together.
    void PutBrokenLayersInTreeOrder(List<PositionedFragment> &positioned) noexcept
    {
      auto boxOf = [](const PositionedFragment &layer)
      {
        return layer.InlineBox ? layer.InlineBox : layer.Fragment->GeneratingBox.get();
      };
      HashSet<const layout::Box *> boxes;
      boxes.reserve(positioned.size());
      if (std::ranges::all_of(positioned, [&](const PositionedFragment &layer)
                              { return boxes.insert(boxOf(layer)).second; }))
      {
        return;
      }
      HashMap<const layout::Box *, size_t> indexInParent;
      auto placeOf = [&](const layout::Box &box) -> Pair<int32, size_t>
      {
        const auto &parent = box.Parent();
        if (!indexInParent.contains(&box))
        {
          auto index = size_t {0};
          for (const auto *child = parent.FirstChild(); child; child = child->NextSibling())
          {
            indexInParent.insert_or_assign(child, index++);
          }
        }
        auto hasOrder =
          (parent.IsFlexBox() || parent.IsGridFormattingContext()) && !box.IsOutOfFlowPositioned();
        return {hasOrder ? box.Style().Order().Value : 0, indexInParent[&box]};
      };
      HashMap<const layout::Box *, LayerTreePosition> places;
      for (const auto &layer : positioned)
      {
        auto [place, isNew] = places.try_emplace(boxOf(layer));
        if (!isNew)
        {
          continue;
        }
        for (const auto *box = place->first; !Is<layout::InitialContainingBlock>(*box); box = &box->Parent())
        {
          place->second.push_back(placeOf(*box));
        }
        std::ranges::reverse(place->second);
      }
      std::ranges::stable_sort(
        positioned, [&](const PositionedFragment &a, const PositionedFragment &b)
        { return std::ranges::lexicographical_compare(places.at(boxOf(a)), places.at(boxOf(b))); });
    }
  }

  bool HasLayersOutsideClips(const List<FragmentOverflowClip> &clips, const layout::Box &box) noexcept
  {
    const auto *element = DynamicDowncast<layout::ElementBox>(box);
    // The viewport's clip is apart, and one that contains every kind of box keeps what's in it.
    if (!element || box.IsContainingBlockForFixedPosition()
        || std::ranges::all_of(
          clips, [](const FragmentOverflowClip &clip)
          { return clip.IsClipProperty || Is<layout::InitialContainingBlock>(*clip.Box); }))
    {
      return false;
    }
    for (const auto *child = element->FirstChild(); child; child = child->NextSibling())
    {
      auto isOutside = [&](const FragmentOverflowClip &clip)
      {
        return !clip.IsClipProperty && !Is<layout::InitialContainingBlock>(*clip.Box)
               && !OverflowClipApplies(clip, *child);
      };
      if ((child->IsOutOfFlowPositioned() && std::ranges::any_of(clips, isOutside))
          || HasLayersOutsideClips(clips, *child))
      {
        return true;
      }
    }
    return false;
  }

  List<PositionedFragment> StackingContextLayers(const layout::BoxFragment &fragment, LayoutPoint offset,
                                                 const FragmentPaintScope &scope,
                                                 const layout::Box *inlineBox) noexcept
  {
    if (!fragment.HoldsLayers)
    {
      return {};
    }
    List<PositionedFragment> positioned;
    positioned.reserve(8);
    auto clips = scope.OuterClips ? *scope.OuterClips : List<FragmentOverflowClip> {};
    if (inlineBox)
    {
      CollectPositionedFragments(fragment, offset, positioned, scope, inlineBox, clips);
      return positioned;
    }
    const auto &box = *fragment.GeneratingBox;
    auto contentOffset = offset;
    if (box.ClipsOverflow() || Is<layout::InitialContainingBlock>(box))
    {
      auto scrolled = FragmentScrollOffset(box, scope);
      clips.push_back(FragmentOverflowClipOf(fragment, offset, scrolled));
      contentOffset -= scrolled;
    }
    CollectPositionedFragments(fragment, contentOffset, positioned, scope, nullptr, clips);
    PutBrokenLayersInTreeOrder(positioned);
    if (!box.Style().Perspective().IsNone())
    {
      const auto origin = css::TransformResolver::ComputePerspectiveOrigin(
        box.Style(), RectF(LayoutRect(offset, fragment.BorderBoxRect.Size())));
      for (auto &layer : positioned)
      {
        if (!layer.InlineBox && &layout::NamedParentOf(*layer.Fragment->GeneratingBox) == &box)
        {
          layer.PerspectiveOrigin = origin;
        }
      }
    }
    return positioned;
  }

  namespace
  {
    KRYS_NODISCARD List<PositionedFragment> FindPaintedLayers(const layout::BoxFragment &fragment,
                                                              LayoutPoint offset,
                                                              const FragmentPaintScope &scope,
                                                              const layout::Box *inlineBox) noexcept
    {
      auto layers = StackingContextLayers(fragment, offset, scope, inlineBox);
      if (!std::ranges::is_sorted(layers, {}, &PositionedFragment::ZIndex))
      {
        std::ranges::stable_sort(layers, {}, &PositionedFragment::ZIndex);
      }
      return layers;
    }

    /// @brief Only for assertions.
    KRYS_MAYBE_UNUSED KRYS_NODISCARD bool AreSameLayers(Span<const PositionedFragment> a,
                                                        Span<const PositionedFragment> b) noexcept
    {
      return std::ranges::equal(a, b,
                                [](const PositionedFragment &one, const PositionedFragment &other)
                                {
                                  return one.Fragment == other.Fragment && one.BorderBox == other.BorderBox
                                         && one.InlineBox == other.InlineBox && one.ZIndex == other.ZIndex
                                         && one.StuckBy == other.StuckBy
                                         && one.PerspectiveOrigin == other.PerspectiveOrigin
                                         && one.Clips.size() == other.Clips.size();
                                });
    }
  }

  void KnownStackingContexts::Forget() noexcept
  {
    _contexts.clear();
    ForgetEffects();
  }

  void KnownStackingContexts::ForgetEffects() noexcept
  {
    _effects.reset();
  }

  namespace
  {
    KRYS_NODISCARD KnownStackingContexts::Effects FindEffects(const layout::BoxFragment &root,
                                                              float deviceScaleFactor) noexcept
    {
      auto effects = KnownStackingContexts::Effects {.DeviceScaleFactor = deviceScaleFactor};
      FindIsolatedBoxes(root, effects.IsolatedBoxes);
      FragmentAncestors ancestors;
      ancestors.push_back({&root, {}});
      CollectMotionPaths(ancestors, effects.MotionPaths, deviceScaleFactor);
      return effects;
    }
  }

  const KnownStackingContexts::Effects &KnownStackingContexts::EffectsIn(const layout::BoxFragment &root,
                                                                         float deviceScaleFactor) noexcept
  {
    if (!_effects || _effects->DeviceScaleFactor != deviceScaleFactor)
    {
      _effects = FindEffects(root, deviceScaleFactor);
    }
    krys_debug_assert_msg(_effects->IsolatedBoxes == FindEffects(root, deviceScaleFactor).IsolatedBoxes,
                          "something that blends has changed without its being noted");
    return *_effects;
  }

  void KnownStackingContexts::UpdateScrolled(const FragmentScrollStates &scrollStates) noexcept
  {
    if (_scrollStates == scrollStates)
    {
      return;
    }
    const auto isPage = [](const auto &state)
    {
      return Is<layout::InitialContainingBlock>(*state.first);
    };
    const auto isIn = [&](const FragmentScrollStates &states)
    {
      return [&](const auto &state)
      {
        const auto other = states.find(state.first);
        return isPage(state) || (other != states.end() && other->second == state.second);
      };
    };
    if (!std::ranges::all_of(_scrollStates, isIn(scrollStates))
        || !std::ranges::all_of(scrollStates, isIn(_scrollStates)))
    {
      Forget();
    }
    else
    {
      // The page is scrolled as a whole, but for what stays in the view.
      std::erase_if(_contexts,
                    [](const auto &context)
                    {
                      return Is<layout::InitialContainingBlock>(*context.first.first->GeneratingBox)
                             || std::ranges::any_of(
                               context.second.Layers,
                               [](const PositionedFragment &layer)
                               {
                                 const auto &box = *layer.Fragment->GeneratingBox;
                                 return IsFixedToViewport(box) || layout::IsMovedByScrolling(box)
                                        || (layer.InlineBox && layer.InlineBox->IsStickyPositioned());
                               });
                    });
    }
    _scrollStates = scrollStates;
  }

  Span<const PositionedFragment> KnownStackingContexts::LayersOf(const layout::BoxFragment &fragment,
                                                                 LayoutPoint offset,
                                                                 const FragmentPaintScope &scope,
                                                                 const layout::Box *inlineBox,
                                                                 List<PositionedFragment> &found) noexcept
  {
    const auto [known, isNew] = _contexts.try_emplace({&fragment, inlineBox});
    if (isNew)
    {
      known->second = {offset, FindPaintedLayers(fragment, offset, scope, inlineBox)};
    }
    else if (known->second.Offset != offset)
    {
      // What's asking for the others may be going through them.
      found = FindPaintedLayers(fragment, offset, scope, inlineBox);
      return found;
    }
    else
    {
      krys_debug_assert_msg(
        AreSameLayers(known->second.Layers, FindPaintedLayers(fragment, offset, scope, inlineBox)),
        "something that decides the layers has changed without their being forgotten");
    }
    return known->second.Layers;
  }

  Span<const PositionedFragment> PaintedLayersOf(const layout::BoxFragment &fragment, LayoutPoint offset,
                                                 const FragmentPaintScope &scope,
                                                 const layout::Box *inlineBox,
                                                 List<PositionedFragment> &found) noexcept
  {
    if (!fragment.HoldsLayers)
    {
      return {};
    }
    if (scope.KnownContexts && !scope.OuterClips)
    {
      return scope.KnownContexts->LayersOf(fragment, offset, scope, inlineBox, found);
    }
    found = FindPaintedLayers(fragment, offset, scope, inlineBox);
    return found;
  }
}
