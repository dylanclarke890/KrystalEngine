#pragma once

#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"

namespace krys::web
{
  class Document;
  class Element;
  class Node;
  class SVGSvgElement;
}

namespace krys::web::layout
{
  struct BoxFragment;

  class Box;
  class ElementBox;
  class InitialContainingBlock;
  struct CachedBlock;
  class SVGBoxEffects;

  /// @brief What `BoxTree::Restyle` did.
  struct RestyledBoxes
  {
    /// @brief The boxes it styled, and those they're in.
    HashSet<const Box *> Boxes;

    /// @brief Whether any of them clips what's in it, or puts it in perspective, so that where that shows may
    /// be different.
    bool MayMoveContent {false};

    /// @brief Whether any of them is transformed, or was.
    bool AreTransformed {false};
  };

  /// @brief How many boxes each of the tables that a layout fills as it goes has in it, in the order that
  /// `BoxLayout::ForEachTable` has them.
  using LayoutTableSizes = Array<uint32, 6>;

  /// @brief The box tree a document generates, built straight from its nodes and their computed styles, with
  /// no render tree in between.
  /// @note So far it generates block boxes (`display: block`, `flow-root` or `list-item`, in flow, floated
  /// or absolutely positioned), inline boxes (`display: inline`), inline-blocks, images, list markers, line
  /// breaks and text, wrapping inline-level content next to in-flow block-level boxes in anonymous block
  /// boxes; and tables (`display: table` or `inline-table`) with their captions, column groups, columns, row
  /// groups, rows and cells, wrapping other children of a table in anonymous row groups, of a row group in
  /// anonymous rows and of a row in anonymous cells, and table parts outside tables in anonymous tables. An
  /// element with `display: contents` leaves its children's boxes in its place. `::before` and `::after`
  /// generate boxes around their host's children, holding their content's text, images, quotes and counters.
  /// Any other element is left out with its subtree, as are in-flow block-level boxes inside inline boxes.
  /// Text is transformed by `text-transform`, as the render tree's renderers transform it.
  /// @see https://drafts.csswg.org/css-display-3/#box-tree
  class BoxTree
  {
  private:
    Ref<Document> _document;
    UniquePtr<InitialContainingBlock> _root;
    HashMap<const Node *, const Box *> _boxes;
    bool _laysOutSkippedContent {false};
    /// @brief The text boxes of the text nodes with several.
    HashMap<const Node *, List<const Box *>> _textBoxes;
    /// @brief Whether an element has a `::first-letter` or `::first-line`, or had one in a tree before.
    bool _hasFirstLetters {false};
    bool _hasFirstLines {false};
    /// @brief Whether an element is in a vertical writing mode, or was in a tree before.
    bool _hasVerticalText {false};
    /// @brief Whether the viewport had both scrollbars when it was last laid out, or the last tree was.
    bool _hadBothScrollbars {false};
    bool _hadNoVerticalScrollbar {false};

    /// @brief What the effects of the boxes refer to, while that's what the next layout will find too.
    mutable Maybe<RefPtr<const SVGBoxEffects>> _cachedSVGReferences;
    HashMap<const Box *, utf8_string> _markerTexts;
    HashMap<const Box *, MissingImageContent> _missingImages;
    HashMap<const Box *, const StyleImage *> _generatedImages;
    HashMap<const Box *, size_t> _textOffsets;
    /// @brief The elements in the top layer, by their `::backdrop`s' boxes.
    HashMap<const Box *, Ref<Element>> _backdropElements;
    /// @brief The last character of the text in each reusable box, for `text-transform: capitalize` in what
    /// follows it: empty if there's none and the text before the box counts, and not listed if it's a space.
    HashMap<const Box *, utf8_string> _lastCharacters;
    /// @brief The fragments its boxes were last laid out in, for the next box tree's to take, and which
    /// layout's they are. They point to the boxes, so they go first.
    UniquePtr<BoxFragment> _fragments;
    uint64 _fragmentsId {0};
    mutable LayoutTableSizes _tableSizes {};

  public:
    BoxTree(BoxTree &&) noexcept;

    BoxTree &operator=(BoxTree &&) noexcept;

    ~BoxTree() noexcept;

    /// @brief Builds the box tree of @p document, whose styles must be up to date. It takes the boxes of the
    /// elements that nothing is marked on (`dom::LayoutMark`) from @p previous, the box tree the document had
    /// when its marks were last taken off, if it's given; nothing may refer to those boxes any more.
    KRYS_NODISCARD static BoxTree Build(Document &document, UniquePtr<BoxTree> previous = nullptr) noexcept;

    /// @brief Notes on the boxes where @p root, which they were just laid out in, has the blocks in it that
    /// the next layout may use again. It mustn't change until SetLastFragments is given it.
    void KeepFragments(BoxFragment &root) noexcept;

    /// @brief Has another layout of these boxes for the same frame take what it can of @p root, which the
    /// last one gave, and isn't whole after.
    void TakeForNextPass(BoxFragment &root) const noexcept;

    /// @brief Has the next box tree take what it can of @p root, which KeepFragments was given.
    void SetLastFragments(BoxFragment root) noexcept;

    /// @brief Gives the box of @p root, an SVG image's root, the size that the image is shown at.
    void SizeImageRoot(const SVGSvgElement &root) noexcept;

    /// @brief Has the next layout of the page leave what the SVG elements refer to as it is, unless it lays
    /// one out: nothing has changed but the viewport. @p effects are the last one's, if it had any.
    void CacheSVGReferences(RefPtr<const SVGBoxEffects> effects) noexcept;

    /// @brief What CacheSVGReferences was given, or null if they have to be found again.
    KRYS_NODISCARD Maybe<RefPtr<const SVGBoxEffects>> CachedSVGReferences() const noexcept;

    /// @brief Notes that they do: an SVG element has been laid out.
    void ForgetSVGReferences() const noexcept;

    /// @brief Readies its boxes to be laid out again in another viewport, nothing being marked on what
    /// they're of. What it can is taken out of the fragments that KeepFragments was given: the rest may go.
    void StartNextLayout() noexcept;

    /// @brief How much the tables of the last layout of the whole page held, for the next's to start with
    /// room for as much.
    KRYS_NODISCARD const LayoutTableSizes &TableSizes() const noexcept
    {
      return _tableSizes;
    }

    void SetTableSizes(const LayoutTableSizes &sizes) const noexcept
    {
      _tableSizes = sizes;
    }

    /// @brief Gives the boxes of @p elements, which only need repainting, their new styles, keeping the boxes
    /// and so where they were laid out.
    /// @param restyled Set to what it did, if it's given.
    /// @return Whether it could; if not, no box is different, and they must be built and laid out again.
    KRYS_NODISCARD bool Restyle(Span<Element *const> elements, RestyledBoxes *restyled = nullptr) noexcept;

    /// @brief Boxes that are in others than they were, which go back where they were unless they're kept
    /// there.
    class MovedBoxes
    {
      KRYS_NON_COPYABLE(MovedBoxes);

    private:
      struct MovedBox
      {
        Box *Moved;
        ElementBox *Parent;
        Box *Previous;
      };

      List<MovedBox> _boxes {};

    public:
      MovedBoxes() noexcept = default;

      MovedBoxes(MovedBoxes &&other) noexcept : _boxes(std::exchange(other._boxes, {}))
      {
      }

      MovedBoxes &operator=(MovedBoxes &&) noexcept = delete;

      ~MovedBoxes() noexcept
      {
        PutBack();
      }

      /// @brief Takes @p box out of what it's in.
      KRYS_NODISCARD UniquePtr<Box> Take(Box &box) noexcept;

      /// @brief Puts them all back, in what they were in, which has to be there still.
      void PutBack() noexcept;

      /// @brief Leaves them where they are.
      void Keep() noexcept
      {
        _boxes.clear();
      }
    };

    /// @brief A box to go in place of the one its element has.
    struct Replacement
    {
      UniquePtr<Box> NewBox;
      HashMap<const Box *, MissingImageContent> MissingImages;
      HashMap<const Box *, utf8_string> LastCharacters;

      /// @brief The boxes in it that are the last one's, as nothing about them has changed. They go back
      /// before it goes.
      MovedBoxes Moved;
    };

    /// @brief Makes the box of @p element again, for what's marked in it, if nothing but that depends on it,
    /// nor it on what else is in the document but what it inherits. What isn't marked in it
    /// is moved there from the one it has, which is without that until the replacement goes.
    KRYS_NODISCARD Maybe<Replacement> CreateReplacement(Element &element) const noexcept;

    /// @brief Puts the box of @p replacement in place of @p box, to be laid out.
    /// @return @p box, which the fragments may still refer to.
    KRYS_NODISCARD UniquePtr<Box> Replace(const Box &box, Replacement &replacement) noexcept;

    /// @brief Puts @p old back in place of @p box, which Replace put there of @p replacement, and deletes
    /// that.
    void UndoReplace(const Box &box, UniquePtr<Box> old, Replacement &replacement) noexcept;

    /// @brief Has what's in @p box, which KeepFragments wasn't given all of, only have the fragments that it
    /// was, to be laid out with.
    void ForgetOtherBlocks(const ElementBox &box) const noexcept;

    /// @brief Forgets @p old, which @p box is in place of, and lists what's in that, laid out in
    /// @p fragment, one of those that KeepFragments was given. Then nothing may refer to @p old.
    void ListReplacement(const Box &old, Box &box, BoxFragment &fragment, Replacement &replacement) noexcept;

    /// @brief Whether the viewport had both scrollbars after the last layout.
    KRYS_NODISCARD bool HadBothScrollbars() const noexcept
    {
      return _hadBothScrollbars;
    }

    /// @brief Whether there was a last layout, after which the viewport had no vertical scrollbar.
    KRYS_NODISCARD bool HadNoVerticalScrollbar() const noexcept
    {
      return _hadNoVerticalScrollbar;
    }

    /// @brief Gives the boxes of what's in @p svg, an outermost `<svg>`, the styles their elements have now,
    /// which mustn't take other boxes.
    /// @return Whether it could; if not, they're as they were. Those with text, or CSS boxes, in them can't.
    KRYS_NODISCARD bool RestyleSVGContent(SVGSvgElement &svg) noexcept;

    /// @brief Makes the boxes of what's in @p svg, an outermost `<svg>` whose own box is the same, again.
    /// @return The ones it had, which are to outlast the fragments they were laid out in, or null if they're
    /// still there: they can't be made by themselves.
    KRYS_NODISCARD UniquePtr<ElementBox> ReplaceSVGContent(SVGSvgElement &svg) noexcept;

    /// @brief Notes that @p fragment, one of those that KeepFragments was given, was laid out again.
    void KeepUpdatedFragment(BoxFragment &fragment) const noexcept;

    /// @brief How the block that @p box makes came out in the layout whose fragments the tree has, if one was
    /// kept: what's in it may have been updated since.
    KRYS_NODISCARD const CachedBlock *LastBlockOf(const ElementBox &box) const noexcept;

    /// @brief Has what `content-visibility` skips laid out all the same, as measuring it needs.
    /// @see https://drafts.csswg.org/css-contain-2/#skips-its-contents
    void LayOutSkippedContent() noexcept
    {
      _laysOutSkippedContent = true;
    }

    KRYS_NODISCARD bool LaysOutSkippedContent() const noexcept
    {
      return _laysOutSkippedContent;
    }

    KRYS_NODISCARD Document &GetDocument() const noexcept;

    /// @brief The initial containing block, the box tree's root.
    /// @see https://drafts.csswg.org/css-display-3/#initial-containing-block
    KRYS_NODISCARD const InitialContainingBlock &Root() const noexcept
    {
      return *_root;
    }

    /// @brief The node that generated @p box: an element or a text node, or null for an anonymous box or
    /// the initial containing block.
    KRYS_NODISCARD Node *GeneratingNode(const Box &box) const noexcept;

    /// @brief How many nodes generate boxes.
    KRYS_NODISCARD size_t NodeCount() const noexcept
    {
      return _boxes.size();
    }

    /// @brief The box @p node generates, the outermost if there are several (but not a list marker), or for a
    /// text node, one of its text boxes. It's null if it generates none.
    KRYS_NODISCARD const Box *BoxOf(const Node &node) const noexcept;

    /// @brief The text boxes @p text generates, in order: a first letter's is apart from the rest's.
    KRYS_NODISCARD Span<const Box *const> TextBoxesOf(const web::Text &text) const noexcept;

    /// @brief The element that generated @p box, or null if no element did. A list marker's is its list
    /// item.
    KRYS_NODISCARD Element *GeneratingElement(const Box &box) const noexcept;

    /// @brief The element whose `::backdrop` @p box is, or null if it isn't one.
    /// @see https://drafts.csswg.org/css-position-4/#backdrop
    KRYS_NODISCARD Element *BackdropElement(const Box &box) const noexcept;

    /// @brief The list marker of @p item, or null if it has none.
    KRYS_NODISCARD const Box *ListMarkerOf(const Element &item) const noexcept;

    /// @brief The text the list marker @p box shows, with its suffix. A bullet (`disc`, `circle` or
    /// `square`) is drawn in place of its text.
    KRYS_NODISCARD utf8_stringview MarkerText(const Box &box) const noexcept;

    /// @brief What the image @p box shows while it's missing, or null if it isn't (or @p box isn't an
    /// image's).
    KRYS_NODISCARD const MissingImageContent *MissingImage(const Box &box) const noexcept;

    /// @brief The image with no natural size, such as a gradient, the image or list marker @p box shows, or
    /// null if it shows none.
    KRYS_NODISCARD const StyleImage *GeneratedImage(const Box &box) const noexcept;

    /// @brief Where the text box @p box's content starts in its text node: after the first letter, for the
    /// rest of the text a first letter was split off.
    KRYS_NODISCARD size_t TextOffset(const Box &box) const noexcept;

  private:
    BoxTree(Document &document, UniquePtr<InitialContainingBlock> root) noexcept;

    /// @brief Lists @p box and what's in it by their nodes, but for what was taken from the last tree, which
    /// is.
    void ListBoxes(Box &box) noexcept;

    /// @brief Takes @p box and what's in it, which are being deleted, off those lists.
    void UnlistBoxes(const Box &box) noexcept;
  };
}
