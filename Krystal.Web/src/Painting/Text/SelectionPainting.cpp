#include "Krystal.Web/Painting/Text/SelectionPainting.hpp"
#include "Krystal.Web/BoxLayout/FormattingContext.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementRequest.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/UI/Used/UserSelect.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Ranges/BoundaryPoint.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Text/FragmentHighlights.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"
#include "Krystal.Web/Painting/Text/TextPainting.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

#include <algorithm>
#include <ranges>

namespace krys::web::painting
{
  namespace
  {
    /// @brief What's in the `<svg>` whose box is @p box, or null if it isn't an `<svg>`'s.
    KRYS_NODISCARD const layout::ElementBox *SVGContentOf(const layout::Box &box) noexcept
    {
      const auto *element = DynamicDowncast<layout::ElementBox>(box);
      return element ? element->ReplacedContent() : nullptr;
    }

    /// @brief Whether the render tree's renderer for @p box can be a leaf of the selection: text, a line
    /// break or a replaced box (list markers among them), but not an `<svg>`'s. (A word break opportunity is
    /// one too, but it's always beside text, which leaves the selection the same.)
    KRYS_NODISCARD bool CanBeFragmentSelectionLeaf(const layout::Box &box) noexcept
    {
      return Is<layout::InlineTextBox>(box) || box.IsLineBreakBox()
             || (box.IsReplacedBox() && !SVGContentOf(box));
    }

    /// @brief The box after @p box in tree order past its descendants, or null.
    KRYS_NODISCARD const layout::Box *FragmentSelectionBoxAfterChildren(const layout::Box &box) noexcept
    {
      for (const auto *current = &box; current->HasParent(); current = &current->Parent())
      {
        if (const auto *next = current->NextSibling())
        {
          return next;
        }
      }
      return nullptr;
    }

    /// @brief The box after @p box in tree order, with what's in the `<svg>`s, or null.
    KRYS_NODISCARD const layout::Box *NextFragmentSelectionBox(const layout::Box &box) noexcept
    {
      if (const auto *content = SVGContentOf(box))
      {
        return content;
      }
      if (const auto *element = DynamicDowncast<layout::ElementBox>(box); element && element->FirstChild())
      {
        return element->FirstChild();
      }
      return FragmentSelectionBoxAfterChildren(box);
    }

    /// @brief Whether @p box is a table (or inline table), which its captions and cells are in.
    KRYS_NODISCARD bool IsFragmentTable(const layout::Box &box) noexcept
    {
      auto display = box.Style().Display();
      return display == css::computed::Display::Table || display == css::computed::Display::InlineTable;
    }

    /// @brief The containing block of @p box, or the table it's in, which the render tree has containing the
    /// cells and captions in it.
    KRYS_NODISCARD const layout::Box &FragmentSelectionContainer(const layout::Box &box) noexcept
    {
      const auto &containingBlock = layout::FormattingContext::ContainingBlock(box);
      for (const auto *ancestor = &box.Parent(); ancestor != &containingBlock; ancestor = &ancestor->Parent())
      {
        if (IsFragmentTable(*ancestor))
        {
          return *ancestor;
        }
      }
      return containingBlock;
    }

    /// @brief Gives @p box @p state, and its containing blocks with it, as the render tree's renderers set
    /// their selection states: a box that isn't text keeps its state over being inside the selection, and
    /// becomes both its start and its end if it's both.
    void SetFragmentSelectionState(FragmentSelectionStates &states, const layout::Box &box,
                                   FragmentSelectionState state) noexcept
    {
      using enum FragmentSelectionState;
      auto &current = states.States[&box];
      if (Is<layout::InlineTextBox>(box))
      {
        current = state;
      }
      else
      {
        if (state == Inside && current != None)
        {
          return;
        }
        current = (state == Start && current == End) || (state == End && current == Start) ? Both : state;
      }
      const auto *container = &FragmentSelectionContainer(box);
      if (Is<layout::InitialContainingBlock>(*container) && container->HasParent())
      {
        // What's in a foreign object is in what the `<svg>` that's in is in.
        while (!SVGContentOf(*container))
        {
          container = &container->Parent();
        }
        container = &FragmentSelectionContainer(*container);
      }
      if (!Is<layout::InitialContainingBlock>(*container))
      {
        SetFragmentSelectionState(states, *container, state);
      }
    }
  }

  FragmentSelectionStates CollectFragmentSelectionStates(const layout::BoxTree &tree, const Position &start,
                                                         const Position &end) noexcept
  {
    using enum FragmentSelectionState;
    FragmentSelectionStates states;
    // Each node's box; a text node's last, the rest of its text past a first letter.
    HashMap<const Node *, const layout::Box *> boxes;
    for (const layout::Box *box = &tree.Root(); box; box = NextFragmentSelectionBox(*box))
    {
      if (const auto *node = tree.GeneratingNode(*box))
      {
        if (auto [it, inserted] = boxes.try_emplace(node, box); !inserted && Is<layout::InlineTextBox>(*box))
        {
          it->second = box;
        }
      }
    }
    auto boxOf = [&](const Position &position) -> const layout::Box *
    {
      auto it = boxes.find(position.DeprecatedNode());
      return it != boxes.end() ? it->second : nullptr;
    };
    const auto *startBox = boxOf(start);
    const auto *endBox = boxOf(end);
    if (!startBox || !endBox)
    {
      return states;
    }
    states.StartOffset = static_cast<uint64>(std::max(0, start.DeprecatedEditingOffset()));
    states.EndOffset = static_cast<uint64>(std::max(0, end.DeprecatedEditingOffset()));
    states.StartEditableRoot = start.DeprecatedNode()->RootEditableElement();
    if (startBox == endBox)
    {
      SetFragmentSelectionState(states, *startBox, Both);
    }
    else
    {
      SetFragmentSelectionState(states, *startBox, Start);
      SetFragmentSelectionState(states, *endBox, End);
    }
    // The leaves between them, up to the end box's child at its offset or past it.
    const layout::Box *stop = nullptr;
    if (const auto *element = DynamicDowncast<layout::ElementBox>(*endBox))
    {
      stop = element->FirstChild();
      for (auto index = states.EndOffset; stop && index; --index)
      {
        stop = stop->NextSibling();
      }
    }
    if (!stop)
    {
      stop = FragmentSelectionBoxAfterChildren(*endBox);
    }
    for (const auto *box = startBox; box && box != stop; box = NextFragmentSelectionBox(*box))
    {
      // Generated text can't be selected.
      if (box != startBox && box != endBox && CanBeFragmentSelectionLeaf(*box)
          && (!Is<layout::InlineTextBox>(*box) || FragmentTextNode(tree, *box)))
      {
        SetFragmentSelectionState(states, *box, Inside);
      }
    }
    return states;
  }

  namespace
  {
    /// @brief The box establishing the block formatting context @p box is in.
    KRYS_NODISCARD const layout::Box &FragmentFormattingContextRoot(const layout::Box &box) noexcept
    {
      const auto *ancestor = &box.Parent();
      while (!Is<layout::InitialContainingBlock>(*ancestor) && !ancestor->EstablishesBlockFormattingContext())
      {
        ancestor = &ancestor->Parent();
      }
      return *ancestor;
    }
  }

  void CollectFragmentSelectionGeometry(FragmentSelectionStates &states, const layout::BoxFragment &fragment,
                                        LayoutPoint offset) noexcept
  {
    states.Offsets.insert_or_assign(fragment.GeneratingBox.get(), offset);
    for (const auto &child : fragment.Children)
    {
      auto childOffset = offset;
      childOffset.MoveBy(child.BorderBoxRect.Location());
      const auto &box = *child.GeneratingBox;
      if (box.IsFloatingPositioned())
      {
        auto marginBox = LayoutRect(childOffset, child.BorderBoxRect.Size());
        Expand(marginBox, child.Margin);
        states.Floats[&FragmentFormattingContextRoot(box)].emplace_back(
          marginBox, box.Style().Floating() == css::computed::Float::Left);
      }
      CollectFragmentSelectionGeometry(states, child, childOffset);
    }
  }

  FragmentSelectionState FragmentItemSelectionState(const layout::InlineFragment &item,
                                                    const FragmentPaintScope &scope) noexcept
  {
    using enum FragmentSelectionState;
    const auto &states = *scope.SelectionStates;
    const auto &box = *item.GeneratingBox;
    auto state = states.Of(box);
    if (!Is<layout::InlineTextBox>(box) || state == None || state == Inside)
    {
      return state;
    }
    auto start = item.TextStart + scope.Tree->TextOffset(box);
    // A preserved line feed shows nothing, but is selected as the character it is.
    auto end = std::max(item.TextEnd, item.TextStart + 1) + scope.Tree->TextOffset(box);
    auto containsStart = state != End && states.StartOffset >= start && states.StartOffset < end;
    auto containsEnd = state != Start && states.EndOffset > start && states.EndOffset <= end;
    if (containsStart && containsEnd)
    {
      return Both;
    }
    if (containsStart)
    {
      return Start;
    }
    if (containsEnd)
    {
      return End;
    }
    if ((state == End || states.StartOffset < start) && (state == Start || states.EndOffset > end))
    {
      return Inside;
    }
    return None;
  }

  bool IsFragmentLineLeaf(const layout::InlineFragment &item) noexcept
  {
    const auto &box = *item.GeneratingBox;
    return CanBeFragmentSelectionLeaf(box) || box.IsAtomicInlineBox();
  }

  namespace
  {
    /// @brief The selection's state for @p line of @p fragment, from its leaves', as the render tree's line
    /// selection works it out.
    KRYS_NODISCARD FragmentSelectionState FragmentLineSelectionState(const layout::BoxFragment &fragment,
                                                                     const layout::LineFragment &line,
                                                                     const FragmentPaintScope &scope) noexcept
    {
      using enum FragmentSelectionState;
      if (scope.SelectionStates->Of(*fragment.GeneratingBox) == None)
      {
        return None;
      }
      auto lineState = None;
      for (const auto &item : line.Items)
      {
        if (!IsFragmentLineLeaf(item))
        {
          continue;
        }
        auto itemState = FragmentItemSelectionState(item, scope);
        if (lineState == None)
        {
          lineState = itemState;
        }
        else if (lineState == Start)
        {
          if (itemState == End || itemState == None)
          {
            lineState = Both;
          }
        }
        else if (lineState == Inside)
        {
          if (itemState == Start || itemState == End)
          {
            lineState = itemState;
          }
          else if (itemState == None)
          {
            lineState = End;
          }
        }
        if (lineState == Both)
        {
          break;
        }
      }
      return lineState;
    }
  }

  Colour FragmentSelectionBackgroundColour(const layout::Box &box, const FragmentPaintScope &scope) noexcept
  {
    if (css::used::UserSelect(box.Style()) == css::computed::UserSelect::None)
    {
      return {};
    }
    auto &document = scope.Tree->GetDocument();
    auto options = document.StyleColorOptions(&box.Style());
    const auto &theme = RenderTheme::Singleton();
    Element *element = nullptr;
    for (const auto *current = &box; !element && !Is<layout::InitialContainingBlock>(*current);
         current = &current->Parent())
    {
      element = scope.Tree->GeneratingElement(*current);
    }
    if (auto pseudoStyle = element ? FragmentSelectionStyle(*element) : nullptr)
    {
      if (auto background = pseudoStyle->ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
          background.IsValid())
      {
        return theme.TransformSelectionBackgroundColor(background, options);
      }
    }
    return document.Selection().IsFocusedAndActive() ? theme.ActiveSelectionBackgroundColor(options)
                                                     : theme.InactiveSelectionBackgroundColor(options);
  }

  bool IsFragmentReplacedSelected(FragmentSelectionState state, const FragmentPaintScope &scope) noexcept
  {
    using enum FragmentSelectionState;
    if (state == None || state == Inside || state == End)
    {
      return state != None;
    }
    return !scope.SelectionStates->StartOffset;
  }

  bool HasFragmentMask(const css::ComputedStyle &style) noexcept
  {
    return css::HasImageInAnyLayer(style.MaskLayers()) || style.MaskBorderSource().TryStyleImage();
  }

  namespace
  {
    /// @brief Whether @p box is a selection root, which fills the gaps in the selection inside it, as the
    /// render tree's blocks are: the root element, the body and a foreign object's box, and the boxes that
    /// clip, are positioned, float, are table cells, inline-blocks, transformed or masked, change the writing
    /// mode or span columns, or are the root editable element the selection starts in; never a
    /// pseudo-element's or a table. (The render tree's flex and grid items are too, but fill no gaps.)
    KRYS_NODISCARD bool IsFragmentSelectionRoot(const layout::Box &box,
                                                const FragmentPaintScope &scope) noexcept
    {
      const auto *element = scope.Tree->GeneratingElement(box);
      if (Is<PseudoElement>(element) || IsFragmentTable(box))
      {
        return false;
      }
      const auto &style = box.Style();
      return Is<layout::InitialContainingBlock>(box.Parent()) || box.IsBodyBox() || box.ClipsOverflow()
             || box.IsPositioned() || box.IsFloatingPositioned() || box.IsTableCell()
             || (box.IsAtomicInlineBox() && !box.IsReplacedBox()) || css::computed::AffectsTransform(style)
             || HasFragmentMask(style)
             || box.Parent().Style().ComputedWritingMode() != style.ComputedWritingMode()
             || style.ColumnSpan() == css::computed::ColumnSpan::All
             || (element && element == scope.SelectionStates->StartEditableRoot);
    }

    /// @brief Whether @p box fills the gaps in the selection inside it: a visible selection root the
    /// selection is in.
    KRYS_NODISCARD bool PaintsFragmentSelectionGaps(const layout::Box &box,
                                                    const FragmentPaintScope &scope) noexcept
    {
      return scope.SelectionStates->Of(box) != FragmentSelectionState::None && IsFragmentVisible(box.Style())
             && IsFragmentSelectionRoot(box, scope);
    }

    /// @brief A block whose part of the selection's gaps is being filled: a selection root, or a block in it
    /// that isn't one, with the block containing it.
    struct FragmentSelectionGapBlock
    {
      const layout::BoxFragment *Fragment;
      /// @brief Where its border box is, from the selection root's, in the root's logical coordinates.
      LayoutSize OffsetFromRoot;
      const FragmentSelectionGapBlock *Parent;
    };

    /// @brief Fills the gaps in the selection inside a selection root, as the render tree's blocks fill
    /// them: between its lines and blocks, and on either side of them, out to the root's content box or the
    /// floats in the way, and between selected boxes on a line; all but over the floats and positioned boxes
    /// in its blocks. It works in the root's logical coordinates, as the render tree does: x along its lines
    /// from their physical left (or top), y along its blocks from their start.
    class FragmentSelectionGapPainter
    {
    private:
      using State = FragmentSelectionState;

      /// @brief What they're drawn in, or null to only add their bounds to @p _bounds.
      GraphicsContext *_context;
      Maybe<RectF> _bounds;
      LayoutPoint _rootOffset;
      const FragmentPaintScope &_scope;
      float _deviceScaleFactor;
      WritingMode _writingMode;
      LayoutSize _rootSize;
      /// @brief The floats in the root's block formatting context: their margin boxes, from the root's border
      /// box, logically, and whether they float to the line-left.
      List<Pair<LayoutRect, bool>> _floats;
      LayoutUnit _lastTop;
      LayoutUnit _lastLeft;
      LayoutUnit _lastRight;

    public:
      FragmentSelectionGapPainter(GraphicsContext *context, LayoutPoint rootOffset,
                                  const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
          : _context(context), _rootOffset(rootOffset), _scope(scope), _deviceScaleFactor(deviceScaleFactor)
      {
      }

      /// @brief The rectangle around what it has filled, from the root's border box, if anything.
      KRYS_NODISCARD const Maybe<RectF> &Bounds() const noexcept
      {
        return _bounds;
      }

      void Paint(const layout::BoxFragment &root) noexcept
      {
        _writingMode = root.GeneratingBox->Style().GetWritingMode();
        _rootSize = root.BorderBoxRect.Size();
        CollectFloats(root);
        auto block = FragmentSelectionGapBlock {&root, {}, nullptr};
        _lastTop = 0_lu;
        _lastLeft = LeftOffset(block, 0_lu);
        _lastRight = RightOffset(block, 0_lu);
        auto stateSaver = Maybe<GraphicsContextStateSaver> {};
        if (_context)
        {
          stateSaver.emplace(*_context);
        }
        Gaps(block);
      }

    private:
      /// @brief @p rect, physical in a box @p size large, in the box's logical coordinates.
      KRYS_NODISCARD LayoutRect ToLogical(const LayoutRect &rect, LayoutSize size) const noexcept
      {
        if (_writingMode.IsHorizontal())
        {
          return rect;
        }
        return {rect.Y(), _writingMode.IsBlockFlipped() ? size.Width() - rect.MaxX() : rect.X(),
                rect.Height(), rect.Width()};
      }

      /// @brief @p rect, in the root's logical coordinates, in its physical ones.
      KRYS_NODISCARD LayoutRect ToPhysical(const LayoutRect &rect) const noexcept
      {
        if (_writingMode.IsHorizontal())
        {
          return rect;
        }
        return {_writingMode.IsBlockFlipped() ? _rootSize.Width() - rect.MaxY() : rect.Y(), rect.X(),
                rect.Height(), rect.Width()};
      }

      /// @brief @p block's border box size, logically.
      KRYS_NODISCARD LayoutSize LogicalSize(const layout::BoxFragment &fragment) const noexcept
      {
        auto size = fragment.BorderBoxRect.Size();
        return _writingMode.IsHorizontal() ? size : size.TransposedSize();
      }

      /// @brief @p child's border box, from @p parent's, logically.
      KRYS_NODISCARD LayoutRect LogicalRect(const layout::BoxFragment &parent,
                                            const LayoutRect &child) const noexcept
      {
        return ToLogical(child, parent.BorderBoxRect.Size());
      }

      KRYS_NODISCARD LayoutRect LogicalContentBox(const layout::BoxFragment &fragment) const noexcept
      {
        return LogicalRect(fragment, fragment.ContentBoxRect);
      }

      /// @brief Where @p line of @p fragment starts and ends its selection along the block axis, logically.
      KRYS_NODISCARD Pair<LayoutUnit, LayoutUnit> LineExtent(const layout::BoxFragment &fragment,
                                                             const layout::LineFragment &line) const noexcept
      {
        auto [top, bottom] = FragmentLineHighlightExtent(fragment, line);
        if (!_writingMode.IsHorizontal() && _writingMode.IsBlockFlipped())
        {
          auto width = fragment.BorderBoxRect.Width();
          return {width - bottom, width - top};
        }
        return {top, bottom};
      }

      /// @brief Gathers the floats in the root's block formatting context, from the root's border box.
      void CollectFloats(const layout::BoxFragment &root) noexcept
      {
        const auto &states = *_scope.SelectionStates;
        const auto &box = *root.GeneratingBox;
        auto it = states.Floats.find(
          box.EstablishesBlockFormattingContext() ? &box : &FragmentFormattingContextRoot(box));
        auto offset = states.Offsets.find(&box);
        if (it == states.Floats.end() || offset == states.Offsets.end())
        {
          return;
        }
        for (const auto &[marginBox, floatsLeft] : it->second)
        {
          auto rect = marginBox;
          rect.MoveBy(-offset->second);
          _floats.emplace_back(ToLogical(rect, _rootSize), floatsLeft);
        }
      }

      /// @brief The line-left end of @p block's lines at @p position, from its border box: its content box's,
      /// or the line-right edge of the floats in the way.
      KRYS_NODISCARD LayoutUnit LineLeft(const FragmentSelectionGapBlock &block,
                                         LayoutUnit position) const noexcept
      {
        auto left = LogicalContentBox(*block.Fragment).X();
        auto rootPosition = position + block.OffsetFromRoot.Height();
        for (const auto &[marginBox, floatsLeft] : _floats)
        {
          if (floatsLeft && marginBox.Y() <= rootPosition && rootPosition < marginBox.MaxY())
          {
            left = std::max(left, marginBox.MaxX() - block.OffsetFromRoot.Width());
          }
        }
        return left;
      }

      KRYS_NODISCARD LayoutUnit LineRight(const FragmentSelectionGapBlock &block,
                                          LayoutUnit position) const noexcept
      {
        auto right = LogicalContentBox(*block.Fragment).MaxX();
        auto rootPosition = position + block.OffsetFromRoot.Height();
        for (const auto &[marginBox, floatsLeft] : _floats)
        {
          if (!floatsLeft && marginBox.Y() <= rootPosition && rootPosition < marginBox.MaxY())
          {
            right = std::min(right, marginBox.X() - block.OffsetFromRoot.Width());
          }
        }
        return right;
      }

      /// @brief How far left the selection reaches at @p position in @p block, from the root's border box:
      /// past its content box out to the root's, unless a float is in the way.
      KRYS_NODISCARD LayoutUnit LeftOffset(const FragmentSelectionGapBlock &block,
                                           LayoutUnit position) const noexcept
      {
        auto left = LineLeft(block, position);
        if (left == LogicalContentBox(*block.Fragment).X() && block.Parent)
        {
          return LeftOffset(*block.Parent,
                            position + block.OffsetFromRoot.Height() - block.Parent->OffsetFromRoot.Height());
        }
        return left + block.OffsetFromRoot.Width();
      }

      KRYS_NODISCARD LayoutUnit RightOffset(const FragmentSelectionGapBlock &block,
                                            LayoutUnit position) const noexcept
      {
        auto right = LineRight(block, position);
        if (right == LogicalContentBox(*block.Fragment).MaxX() && block.Parent)
        {
          return RightOffset(*block.Parent, position + block.OffsetFromRoot.Height()
                                              - block.Parent->OffsetFromRoot.Height());
        }
        return right + block.OffsetFromRoot.Width();
      }

      void Fill(const LayoutRect &rect, const Colour &colour, bool snap = true) noexcept
      {
        auto physical = ToPhysical(rect);
        physical.MoveBy(_rootOffset);
        if (!_context)
        {
          _bounds = _bounds ? UnionRect(*_bounds, RectF(physical)) : RectF(physical);
          return;
        }
        _context->FillRect(snap ? SnapRectToDevicePixels(physical, _deviceScaleFactor) : RectF(physical),
                           colour);
      }

      KRYS_NODISCARD Colour ColourOf(const layout::Box &box) const noexcept
      {
        return FragmentSelectionBackgroundColour(box, _scope);
      }

      void Gaps(const FragmentSelectionGapBlock &block) noexcept
      {
        const auto &fragment = *block.Fragment;
        const auto &box = *fragment.GeneratingBox;
        // The floats and positioned boxes in it aren't painted over.
        for (const auto &child : fragment.Children)
        {
          if (_context && child.GeneratingBox->IsFloatingOrOutOfFlowPositioned())
          {
            auto logical = LogicalRect(fragment, child.BorderBoxRect);
            logical.Move(block.OffsetFromRoot);
            auto rect = ToPhysical(logical);
            rect.MoveBy(_rootOffset);
            _context->ClipOut(RectF(SnappedRectI(rect)));
          }
        }
        // A button is laid out as a flexbox, though it's a block container.
        if (!box.IsBlockContainer() || box.IsFlexBox() || box.IsImplicitFlexBox() || box.IsFlexItem()
            || box.IsGridItem())
        {
          return;
        }
        auto height = LogicalSize(fragment).Height();
        // Nor in transformed boxes, spanners or multi-column containers, which the render tree leaves
        // whole (its flow threads are selection roots that fill none).
        if (css::computed::AffectsTransform(box.Style())
            || box.Style().ColumnSpan() == css::computed::ColumnSpan::All
            || !fragment.RareData().ColumnSets.empty())
        {
          _lastTop = block.OffsetFromRoot.Height() + height;
          _lastLeft = LeftOffset(block, height);
          _lastRight = RightOffset(block, height);
          return;
        }
        // A block with no block-level children has inline content, if none.
        auto hasBlocks = std::ranges::any_of(fragment.Children, [](const layout::BoxFragment &child)
                                             { return child.GeneratingBox->IsBlockLevelBox(); });
        if (!fragment.Lines.empty() || !hasBlocks)
        {
          InlineGaps(block);
        }
        else
        {
          BlockGaps(block);
        }
        // Down to its bottom, if the selection goes on past it.
        auto state = _scope.SelectionStates->Of(box);
        if (!block.Parent && state != State::Both && state != State::End)
        {
          BlockGap(block, height);
        }
      }

      void BlockGap(const FragmentSelectionGapBlock &block, LayoutUnit bottom) noexcept
      {
        auto top = _lastTop;
        auto height = block.OffsetFromRoot.Height() + bottom - top;
        if (height <= 0)
        {
          return;
        }
        auto left = std::max(_lastLeft, LeftOffset(block, bottom));
        auto right = std::min(_lastRight, RightOffset(block, bottom));
        if (right - left <= 0)
        {
          return;
        }
        Fill(LayoutRect(left, top, right - left, height), ColourOf(*block.Fragment->GeneratingBox));
      }

      void LeftGap(const FragmentSelectionGapBlock &block, const layout::Box &selected,
                   LayoutUnit logicalLeft, LayoutUnit top, LayoutUnit height) noexcept
      {
        auto left = std::max(LeftOffset(block, top), LeftOffset(block, top + height));
        auto right = std::min(block.OffsetFromRoot.Width() + logicalLeft,
                              std::min(RightOffset(block, top), RightOffset(block, top + height)));
        if (right - left <= 0)
        {
          return;
        }
        Fill(LayoutRect(left, block.OffsetFromRoot.Height() + top, right - left, height), ColourOf(selected));
      }

      void RightGap(const FragmentSelectionGapBlock &block, const layout::Box &selected,
                    LayoutUnit logicalRight, LayoutUnit top, LayoutUnit height) noexcept
      {
        auto left = std::max(block.OffsetFromRoot.Width() + logicalRight,
                             std::max(LeftOffset(block, top), LeftOffset(block, top + height)));
        auto right = std::min(RightOffset(block, top), RightOffset(block, top + height));
        if (right - left <= 0)
        {
          return;
        }
        Fill(LayoutRect(left, block.OffsetFromRoot.Height() + top, right - left, height), ColourOf(selected));
      }

      /// @brief Which sides of something in @p state in @p block the selection fills: its left and its right.
      KRYS_NODISCARD Pair<bool, bool> GapSides(const FragmentSelectionGapBlock &block,
                                               State state) const noexcept
      {
        auto ltr = block.Fragment->GeneratingBox->Style().GetWritingMode().IsLogicalLeftInlineStart();
        return {state == State::Inside || (state == State::End && ltr) || (state == State::Start && !ltr),
                state == State::Inside || (state == State::Start && ltr) || (state == State::End && !ltr)};
      }

      void InlineGaps(const FragmentSelectionGapBlock &block) noexcept
      {
        const auto &fragment = *block.Fragment;
        auto state = _scope.SelectionStates->Of(*fragment.GeneratingBox);
        auto containsStart = state == State::Start || state == State::Both;
        // With no lines, the selection goes on from its bottom.
        if (fragment.Lines.empty())
        {
          if (containsStart)
          {
            auto height = LogicalSize(fragment).Height();
            _lastTop = block.OffsetFromRoot.Height() + height;
            _lastLeft = LeftOffset(block, height);
            _lastRight = RightOffset(block, height);
          }
          return;
        }
        const layout::LineFragment *lastSelectedLine = nullptr;
        auto line = fragment.Lines.begin();
        for (; line != fragment.Lines.end()
               && FragmentLineSelectionState(fragment, *line, _scope) == State::None;
             ++line)
        {
        }
        for (; line != fragment.Lines.end(); ++line)
        {
          auto lineState = FragmentLineSelectionState(fragment, *line, _scope);
          if (lineState == State::None)
          {
            break;
          }
          auto [top, bottom] = LineExtent(fragment, *line);
          auto height = std::max(0_lu, bottom - top);
          if (!containsStart && !lastSelectedLine && state != State::Start && state != State::Both)
          {
            BlockGap(block, top);
          }
          LineGaps(block, *line, lineState, top, height);
          lastSelectedLine = &*line;
        }
        if (containsStart && !lastSelectedLine)
        {
          lastSelectedLine = &fragment.Lines.back();
        }
        if (lastSelectedLine && state != State::End && state != State::Both)
        {
          auto bottom = LineExtent(fragment, *lastSelectedLine).second;
          _lastTop = block.OffsetFromRoot.Height() + bottom;
          _lastLeft = LeftOffset(block, bottom);
          _lastRight = RightOffset(block, bottom);
        }
      }

      void LineGaps(const FragmentSelectionGapBlock &block, const layout::LineFragment &line, State lineState,
                    LayoutUnit top, LayoutUnit height) noexcept
      {
        const layout::InlineFragment *first = nullptr;
        const layout::InlineFragment *last = nullptr;
        for (const auto &item : line.Items)
        {
          if (IsFragmentLineLeaf(item) && FragmentItemSelectionState(item, _scope) != State::None)
          {
            first = first ? first : &item;
            last = &item;
          }
        }
        auto [leftGap, rightGap] = GapSides(block, lineState);
        if (leftGap && first)
        {
          LeftGap(block, first->GeneratingBox->Parent(), LayoutUnit(first->LineLeft), top, height);
        }
        if (rightGap && last)
        {
          RightGap(block, last->GeneratingBox->Parent(), LayoutUnit(last->LineRight), top, height);
        }
        // Between the selected boxes on it, which bidi reordering can leave apart.
        if (!first || first == last)
        {
          return;
        }
        auto lastLeft = LayoutUnit(first->LineRight);
        auto previousSelected = true;
        for (const auto *item = first; item != last + 1; ++item)
        {
          if (!IsFragmentLineLeaf(*item))
          {
            continue;
          }
          auto selected = FragmentItemSelectionState(*item, _scope) != State::None;
          if (selected)
          {
            auto gap = LayoutRect(lastLeft, top, LayoutUnit(item->LineLeft - lastLeft.ToFloat()), height);
            gap.Move(block.OffsetFromRoot);
            const auto &parent = item->GeneratingBox->Parent();
            if (previousSelected && gap.Width() > 0 && gap.Height() > 0 && IsFragmentVisible(parent.Style()))
            {
              Fill(gap, ColourOf(parent), false);
            }
            lastLeft = LayoutUnit(item->LineRight);
          }
          previousSelected = selected;
        }
      }

      void BlockGaps(const FragmentSelectionGapBlock &block) noexcept
      {
        const auto &fragment = *block.Fragment;
        auto child = fragment.Children.begin();
        for (; child != fragment.Children.end()
               && _scope.SelectionStates->Of(*child->GeneratingBox) == State::None;
             ++child)
        {
        }
        for (auto sawEnd = false; child != fragment.Children.end() && !sawEnd; ++child)
        {
          const auto &box = *child->GeneratingBox;
          auto childState = _scope.SelectionStates->Of(box);
          sawEnd = childState == State::Both || childState == State::End;
          if (box.IsFloatingOrOutOfFlowPositioned())
          {
            continue;
          }
          // One moved by relative positioning is passed over, as if it were positioned out of flow.
          if (layout::BoxRelativePositionOffset(box, fragment.ContentBoxRect.Width(),
                                                fragment.ContentBoxRect.Height())
              != LayoutSize {})
          {
            continue;
          }
          auto propagates = IsFragmentTable(box) || box.IsFlexBox() || box.IsGridFormattingContext();
          auto paintsOwn = PaintsFragmentSelectionGaps(box, _scope) || propagates;
          auto rect = LogicalRect(fragment, child->BorderBoxRect);
          if (paintsOwn || (CanBeFragmentSelectionLeaf(box) && childState != State::None))
          {
            if (childState == State::End || childState == State::Inside)
            {
              BlockGap(block, rect.Y());
            }
            // Only past one that paints its own if the selection goes on past it.
            if (paintsOwn && (childState == State::Start || sawEnd))
            {
              childState = State::None;
            }
            auto [leftGap, rightGap] = GapSides(block, childState);
            if (leftGap)
            {
              LeftGap(block, *fragment.GeneratingBox, rect.X(), rect.Y(), rect.Height());
            }
            if (rightGap)
            {
              RightGap(block, *fragment.GeneratingBox, rect.MaxX(), rect.Y(), rect.Height());
            }
            _lastTop = block.OffsetFromRoot.Height() + rect.MaxY();
            _lastLeft = LeftOffset(block, rect.MaxY());
            _lastRight = RightOffset(block, rect.MaxY());
          }
          else if (childState != State::None && box.IsBlockContainer())
          {
            Gaps({&*child, block.OffsetFromRoot + ToLayoutSize(rect.Location()), &block});
          }
        }
      }
    };
  }

  void PaintFragmentSelectionGaps(GraphicsContext &context, const layout::BoxFragment &fragment,
                                  LayoutPoint offset, const FragmentPaintScope &scope,
                                  float deviceScaleFactor) noexcept
  {
    if (!scope.SelectionStates || scope.ForceBlackText
        || !PaintsFragmentSelectionGaps(*fragment.GeneratingBox, scope))
    {
      return;
    }
    FragmentSelectionGapPainter(&context, offset, scope, deviceScaleFactor).Paint(fragment);
  }

  Maybe<RectF> FragmentSelectionGapBounds(const layout::BoxFragment &fragment,
                                          const FragmentPaintScope &scope) noexcept
  {
    if (!scope.SelectionStates || !PaintsFragmentSelectionGaps(*fragment.GeneratingBox, scope))
    {
      return null;
    }
    auto painter = FragmentSelectionGapPainter(nullptr, {}, scope, 1.f);
    painter.Paint(fragment);
    return painter.Bounds();
  }
}
