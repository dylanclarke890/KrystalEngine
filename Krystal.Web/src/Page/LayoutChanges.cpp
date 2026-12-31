#include "Krystal.Web/Page/LayoutChanges.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundsQueries.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormControlElement.hpp"
#include "Krystal.Web/Painting/Boxes/BackgroundPainting.hpp"
#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"

#include <algorithm>
#include <limits>

namespace krys::web
{
  namespace
  {
    constexpr auto Repeated = std::numeric_limits<size_t>::max();

    KRYS_NODISCARD bool IsWhole(const layout::BoxFragment &fragment) noexcept
    {
      return fragment.IsFirstForBox && fragment.IsLastForBox;
    }

    /// @brief Whether what's in @p box shows where it's laid out, but for what a layer does.
    KRYS_NODISCARD bool ShowsInPlace(const layout::Box &box) noexcept
    {
      const auto &style = box.Style();
      return !css::computed::HasTransformRelatedProperty(style) && !css::computed::HasMask(style)
             && style.Filter().IsNone();
    }

    /// @brief Whether @p fragment paints more itself than its background, border and shadow.
    KRYS_NODISCARD bool DrawsItself(const layout::BoxFragment &fragment) noexcept
    {
      const auto &box = *fragment.GeneratingBox;
      const auto &style = box.Style();
      return !fragment.Lines.empty() || fragment.SVG || fragment.RareData().Math || box.IsReplacedBox()
             || box.IsMathBox() || fragment.RareData().CollapsedBorder || box.IsTableBox()
             || box.IsInternalTableBox() || css::computed::SpecifiesColumns(style)
             || Is<HTMLFormControlElement>(box.GeneratingNode());
    }

    /// @brief Whether a box paints a background, border, shadow or outline: its own, rather than the
    /// canvas's.
    KRYS_NODISCARD bool IsDecorated(const layout::BoxFragment &fragment, const layout::Box *canvas) noexcept
    {
      const auto &box = *fragment.GeneratingBox;
      const auto &style = box.Style();
      return (&box != canvas && painting::HasFragmentBackground(style))
             || css::computed::HasVisibleBorderDecoration(style) || !style.BoxShadow().IsNone()
             || css::computed::HasOutline(style) || css::computed::HasBorderImageOutsets(style);
    }

    /// @brief Whether @p fragment, and all in it, is from before the last layout.
    KRYS_NODISCARD bool IsKept(const layout::BoxFragment &fragment) noexcept
    {
      const auto *box = DynamicDowncast<layout::ElementBox>(*fragment.GeneratingBox);
      const auto *kept = box ? box->ExistingCachedLayout() : nullptr;
      return kept && kept->LastBlock && kept->LastBlock->Fragment == &fragment && !kept->LastBlock->IsNew;
    }

    KRYS_NODISCARD bool HoldsHiddenLayers(const layout::BoxFragment &fragment) noexcept
    {
      return fragment.HoldsLayers
             && (fragment.SVG || std::ranges::any_of(fragment.Lines, &layout::LineFragment::HoldsLayers));
    }
  }

  /// @brief What a fragment is in.
  struct LayoutPlaces::Around
  {
    LayoutPoint Location;
    Node *Owner {nullptr};
    /// @brief Whether what's in it shows where it's laid out.
    bool ShowsInPlace {true};
    /// @brief The scroll container that it's in, which it may be anywhere in.
    Maybe<LayoutRect> Scroller {};

    /// @brief That of what's in @p fragment, which is in this.
    KRYS_NODISCARD Around In(const layout::BoxFragment &fragment) const noexcept
    {
      const auto &box = *fragment.GeneratingBox;
      auto inIt = *this;
      inIt.Location = Location + ToLayoutSize(fragment.BorderBoxRect.Location());
      if (painting::IsOwnFragmentPiece(box))
      {
        inIt.Owner = box.GeneratingNode();
        inIt.ShowsInPlace = true;
        inIt.Scroller = null;
        return inIt;
      }
      inIt.ShowsInPlace = ShowsInPlace && web::ShowsInPlace(box);
      if (!inIt.Scroller && box.IsScrollContainer())
      {
        inIt.Scroller = LayoutRect(inIt.Location, fragment.BorderBoxRect.Size());
      }
      else if (Scroller)
      {
        inIt.Scroller = ReachedBy(fragment);
      }
      return inIt;
    }

    /// @brief That scroll container, and past it where @p fragment is if what's around that may place it, as
    /// then it isn't scrolled or clipped.
    KRYS_NODISCARD LayoutRect ReachedBy(const layout::BoxFragment &fragment) const noexcept
    {
      auto reached = *Scroller;
      if (fragment.GeneratingBox->IsOutOfFlowPositioned() && fragment.PaintedBounds)
      {
        auto shown = *fragment.PaintedBounds;
        shown.MoveBy(Location + ToLayoutSize(fragment.BorderBoxRect.Location()));
        reached.Unite(shown);
      }
      return reached;
    }

    /// @brief Where @p fragment, which is in this, shows, or null if it isn't known.
    KRYS_NODISCARD Maybe<LayoutRect> ShownOf(const layout::BoxFragment &fragment) const noexcept
    {
      const auto &box = *fragment.GeneratingBox;
      if (!ShowsInPlace || !web::ShowsInPlace(box) || painting::IsOwnFragmentPiece(box)
          || !fragment.PaintedBounds)
      {
        return null;
      }
      if (Scroller)
      {
        return ReachedBy(fragment);
      }
      auto shown = *fragment.PaintedBounds;
      shown.MoveBy(Location + ToLayoutSize(fragment.BorderBoxRect.Location()));
      return shown;
    }
  };

  LayoutPlaces::LayoutPlaces(const layout::BoxFragment &root) noexcept
  {
    Add(root, {});
  }

  void LayoutPlaces::Add(const layout::BoxFragment &fragment, const Around &around) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    const auto *node = box.GeneratingNode();
    const auto index = _places.size();
    const auto inIt = around.In(fragment);
    if (inIt.Owner && (_owners.empty() || _owners.back().get() != inIt.Owner))
    {
      _owners.push_back(CreateWeakPtr<Node>(inIt.Owner));
    }
    _places.push_back({.Of = node,
                       .Owner = inIt.Owner ? Maybe<size_t>(_owners.size() - 1) : null,
                       .Rect = LayoutRect(inIt.Location, fragment.BorderBoxRect.Size()),
                       .Shown = around.ShownOf(fragment),
                       .IsLayer = painting::IsLayerFragment(fragment)});
    if (node)
    {
      const auto [place, isFirst] = _byNode.try_emplace(node, index);
      if (!isFirst)
      {
        place->second = Repeated;
      }
    }
    if (const auto *element = DynamicDowncast<layout::ElementBox>(box))
    {
      if (auto *kept = element->ExistingCachedLayout(); kept && kept->LastBlock)
      {
        kept->LastBlock->IsNew = false;
      }
    }
    for (const auto &child : fragment.Children)
    {
      Add(child, inIt);
    }
    _places[index].End = _places.size();
  }

  struct LayoutPlaces::Finder
  {
    LayoutPlaces &Places;
    const Changes &Found;
    const layout::Box *Canvas {nullptr};

    void AddShown(const Maybe<LayoutRect> &shown, Node *owner) const noexcept
    {
      if (owner || !shown)
      {
        Found.AddLayer(owner);
        return;
      }
      Found.AddArea(*shown);
    }

    /// @brief Adds all that @p fragment paints now, with the layers in it.
    void AddAll(const layout::BoxFragment &fragment, const Around &around) const noexcept
    {
      const auto inIt = around.In(fragment);
      AddShown(around.ShownOf(fragment), inIt.Owner);
      if (HoldsHiddenLayers(fragment))
      {
        Found.AddLayer(inIt.Owner);
      }
      if (!fragment.HoldsLayers)
      {
        return;
      }
      for (const auto &child : fragment.Children)
      {
        if (child.HoldsLayers || painting::IsLayerFragment(child))
        {
          AddAll(child, inIt);
        }
      }
    }

    /// @brief Adds all that @p place painted before, which nothing else is to be found of.
    void AddLast(Place &place) const noexcept
    {
      const auto first = static_cast<size_t>(&place - Places._places.data());
      for (auto index = first; index < place.End; ++index)
      {
        auto &last = Places._places[index];
        if (index == first || last.IsLayer)
        {
          AddPlace(last);
        }
        last.IsFound = true;
      }
    }

    void AddPlace(const Place &place) const noexcept
    {
      if (!place.Owner)
      {
        AddShown(place.Shown, nullptr);
        return;
      }
      if (auto *owner = Places._owners[*place.Owner].get())
      {
        Found.AddLayer(owner);
      }
    }

    void SetFound(Place &place) const noexcept
    {
      for (auto index = static_cast<size_t>(&place - Places._places.data()); index < place.End; ++index)
      {
        Places._places[index].IsFound = true;
      }
    }

    /// @brief The place that @p fragment 's node had, if it only had one.
    KRYS_NODISCARD Place *PlaceOf(const layout::BoxFragment &fragment) const noexcept
    {
      const auto it = Places._byNode.find(fragment.GeneratingBox->GeneratingNode());
      return it == Places._byNode.end() || it->second == Repeated ? nullptr : &Places._places[it->second];
    }

    void FindIn(const layout::BoxFragment &fragment, Place &last, const Around &inIt) const noexcept
    {
      // Those without a node are found by how many there were before them in what they're in.
      auto unnamed = static_cast<size_t>(&last - Places._places.data()) + 1;
      for (const auto &child : fragment.Children)
      {
        if (child.GeneratingBox->GeneratingNode())
        {
          Find(child, PlaceOf(child), inIt);
          continue;
        }
        while (unnamed < last.End && Places._places[unnamed].Of)
        {
          unnamed = Places._places[unnamed].End;
        }
        auto *place = unnamed < last.End ? &Places._places[unnamed] : nullptr;
        Find(child, place, inIt);
        unnamed = place ? place->End : unnamed;
      }
    }

    void Find(const layout::BoxFragment &fragment, Place *last, const Around &around) const noexcept
    {
      const auto &box = *fragment.GeneratingBox;
      const auto *node = box.GeneratingNode();
      const auto inIt = around.In(fragment);
      const auto rect = LayoutRect(inIt.Location, fragment.BorderBoxRect.Size());
      const auto isMoved = !last || last->Rect != rect;
      if (last && !last->IsFound && !isMoved && IsKept(fragment))
      {
        SetFound(*last);
        return;
      }
      using enum dom::LayoutMark;
      // An element's pseudo-elements change with it.
      const auto *pseudoElement = node ? DynamicDowncast<PseudoElement>(*node) : nullptr;
      const Node *markedNode = pseudoElement ? pseudoElement->HostElement() : node;
      const auto marks = markedNode ? markedNode->LayoutMarks() : dom::LayoutMarks {};
      const auto isMarked =
        marks.contains(NeedsRepaint) || marks.contains(NeedsLayout) || marks.contains(NeedsBoxes);
      if (isMarked && (box.IsDocumentBox() || &box == Canvas))
      {
        // The canvas is all around.
        Found.AddLayer(nullptr);
      }
      // What clips what's in it, or has it in perspective, does so in its layers too.
      // A box without a node, such as a `::backdrop`'s, isn't known not to be styled otherwise.
      const auto isAllChanged =
        !last || last->IsFound || !IsWhole(fragment) || isMarked || (!node && IsDecorated(fragment, Canvas))
        || IsKept(fragment) || DrawsItself(fragment)
        || (isMoved && (box.ClipsOverflow() || !web::ShowsInPlace(box) || painting::IsOwnFragmentPiece(box)));
      if (isAllChanged)
      {
        AddAll(fragment, around);
        if (last && !last->IsFound)
        {
          AddLast(*last);
        }
        return;
      }
      last->IsFound = true;
      if (isMoved)
      {
        if (IsDecorated(fragment, Canvas))
        {
          AddShown(around.ShownOf(fragment), inIt.Owner);
          AddPlace(*last);
        }
        else if (&box == Canvas && css::computed::HasBackgroundImage(box.Style()))
        {
          Found.AddLayer(nullptr);
        }
      }
      FindIn(fragment, *last, inIt);
    }
  };

  void LayoutPlaces::FindChanges(const layout::BoxFragment &root, const Changes &changes) noexcept
  {
    auto finder = Finder {*this, changes, painting::CanvasBackgroundBox(root)};
    auto &last = _places.front();
    last.IsFound = true;
    finder.FindIn(root, last, Around {}.In(root));
    for (auto &place : _places)
    {
      if (!place.IsFound)
      {
        // It's gone, or was in something that is.
        finder.AddPlace(place);
      }
    }
  }
}
