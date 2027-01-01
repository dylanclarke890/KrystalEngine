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
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/CanMakeCheckedPtr.hpp"
#include "Krystal.Core/Memory/CheckedPtr.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/LayoutUnits.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Float.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"
#include "Krystal.Web/CSS/Position/Computed/PositionType.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web
{
  class LayoutShape;
  class RenderObject;
}

namespace krys::web::layout
{
  /// @brief What besides its containing block's width decides how a box, with what's in it, is laid out.
  enum class HeightDependence : uint8
  {
    None,
    /// @brief Only the height that it's given, or that it's left to its content.
    OnOwnHeight,
    /// @brief Only its height, or its containing block's: a fixed height of its own settles it.
    OnHeight,
    /// @brief The box around it that an absolutely positioned box in it is placed in: that's settled once
    /// it holds both.
    OnContainingBlock,
    /// @brief What else is around it.
    OnSurroundings,
  };

  consteval HeightDependence MaxEnumValue(HeightDependence) noexcept
  {
    return HeightDependence::OnSurroundings;
  }

  class BoxGeometry;
  class ElementBox;
  class LayoutState;

  /// @brief A box of the layout tree, which the formatting contexts lay out. It's built from a renderer and
  /// holds a copy of its style.
  class Box : public CanMakeCheckedPtr<Box>
  {
    friend class ElementBox;
    friend class InlineTextBox;
    friend class LayoutState;
    KRYS_NON_COPY_MOVABLE(Box);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(Box);

  public:
    enum class NodeType : uint8
    {
      Text,
      GenericElement,
      ReplacedElement,
      DocumentElement,
      Body,
      // The table generates a principal block container box called the table wrapper box that contains the
      // table box and any caption boxes.
      TableWrapperBox,
      // The table box is a block-level box that contains the table's internal table boxes.
      TableBox,
      Image,
      IFrame,
      LineBreak,
      WordBreakOpportunity,
      ListMarker,
      // An <a> or <font> element, always a decorating box for its text decorations' positions; an <a> also
      // stops the decorations its ancestors propagate from taking their colours and styles from above it.
      Anchor,
      Font,
      // These boxes are implicit flex boxes with no flex display type and they should probably turned into
      // proper flex boxes.
      ImplicitFlexBox,
    };

    enum class AnonymousBox : bool
    {
      No,
      Yes,
    };

    struct ElementAttributes
    {
      Box::NodeType NodeType;
      AnonymousBox IsAnonymous;
    };

    enum BaseTypeFlag : uint8
    {
      InlineTextBoxFlag,
      ElementBoxFlag,
      InitialContainingBlockFlag,
    };

  private:
    class BoxRareData
    {
    public:
      layout::CellSpan TableCellSpan;
      Maybe<LayoutUnit> ColumnWidth;
      UniquePtr<css::ComputedStyle> FirstLineStyle;
      RefPtr<const LayoutShape> Shape;
    };

    using RareDataMap = HashMap<const Box *, UniquePtr<BoxRareData>>;

    NodeType _nodeType : 4;
    bool _isAnonymous : 1;

    uint8 _baseTypeFlags : 4; // EnumSet<BaseTypeFlag>
    bool _hasRareData : 1 {false};
    bool _isInlineIntegrationRoot : 1 {false};
    // Either first anonymous block box child or simple anonymous block container (e.g flex item).
    bool _isAnonymousTextIndentCandidateForIntegration : 1 {false};
    bool _isFieldset : 1 {false};
    bool _isRenderedLegend : 1 {false};
    bool _isMathBox : 1 {false};

    /// @brief What of its style NoteStyle notes for what's asked of most boxes, more than once.
    bool _hasVerticalText : 1 {false};
    bool _hasSubgridTracks : 1 {false};

    bool _isReusable : 1 {false};
    /// @brief Whether it's from the last box tree, with all that's in it, until this one has noted it.
    bool _isTaken : 1 {false};
    /// @brief What `BoxLayout::ContentHeightDependence` found of what's in it, once it has.
    mutable bool _knowsHeightDependence : 1 {false};
    mutable uint8 _heightDependence : EnumBitWidth<HeightDependence> {0};
    /// @brief Whether its style groups what's in it, whatever it's in, once that's been asked.
    mutable bool _knowsStyleGroups : 1 {false};
    mutable bool _styleGroups : 1 {false};

    css::ComputedStyle _style;
    /// @brief What's asked of the style most, for every box around one too.
    css::computed::Display _display {};
    css::computed::PositionType _position {};
    css::computed::Float _usedFloat {};

    CheckedPtr<ElementBox> _parent;

    UniquePtr<Box> _nextSibling;
    CheckedPtr<Box> _previousSibling;

    // Primary LayoutState gets a direct cache.
#if KRYS_DEBUG
    mutable WeakPtr<LayoutState> _primaryLayoutState;
#endif
    mutable UniquePtr<BoxGeometry> _cachedGeometryForPrimaryLayoutState;
    /// @brief Whether that has been set since it was last cleared: it is kept for the next layout to use.
    mutable bool _hasGeometryForPrimaryLayoutState {false};

    CheckedPtr<RenderObject> _renderer;

    /// @brief The element or text that generated it, if any did.
    RefPtr<Node> _generatingNode;

  public:
    virtual ~Box() noexcept;

    KRYS_NODISCARD bool EstablishesFormattingContext() const noexcept;

    KRYS_NODISCARD bool EstablishesBlockFormattingContext() const noexcept;

    KRYS_NODISCARD bool EstablishesInlineFormattingContext() const noexcept;

    KRYS_NODISCARD bool EstablishesTableFormattingContext() const noexcept;

    KRYS_NODISCARD bool EstablishesFlexFormattingContext() const noexcept;

    KRYS_NODISCARD bool EstablishesGridFormattingContext() const noexcept;

    KRYS_NODISCARD bool EstablishesIndependentFormattingContext() const noexcept;

    KRYS_NODISCARD bool IsInFlow() const noexcept
    {
      return !IsFloatingOrOutOfFlowPositioned();
    }

    KRYS_NODISCARD bool IsPositioned() const noexcept
    {
      return IsInFlowPositioned() || IsOutOfFlowPositioned();
    }

    KRYS_NODISCARD bool IsInFlowPositioned() const noexcept
    {
      return IsRelativelyPositioned() || IsStickyPositioned();
    }

    KRYS_NODISCARD bool IsOutOfFlowPositioned() const noexcept
    {
      return IsAbsolutelyPositioned();
    }

    KRYS_NODISCARD bool IsRelativelyPositioned() const noexcept
    {
      return _position == css::computed::PositionType::Relative;
    }

    KRYS_NODISCARD bool IsStickyPositioned() const noexcept
    {
      return _position == css::computed::PositionType::Sticky;
    }

    KRYS_NODISCARD bool IsAbsolutelyPositioned() const noexcept
    {
      return _position == css::computed::PositionType::Absolute || IsFixedPositioned();
    }

    KRYS_NODISCARD bool IsFixedPositioned() const noexcept
    {
      return _position == css::computed::PositionType::Fixed;
    }

    KRYS_NODISCARD bool IsFloatingPositioned() const noexcept
    {
      // FIXME: Rendering code caches values like this. (style="position: absolute; float: left")
      return !IsOutOfFlowPositioned() && _usedFloat != css::computed::Float::None;
    }

    KRYS_NODISCARD bool HasFloatClear() const noexcept;

    KRYS_NODISCARD bool IsFloatAvoider() const noexcept;

    KRYS_NODISCARD bool IsFloatingOrOutOfFlowPositioned() const noexcept
    {
      return IsFloatingPositioned() || IsOutOfFlowPositioned();
    }

    KRYS_NODISCARD bool IsContainingBlockForInFlow() const noexcept;

    /// @brief Whether it contains the fixed boxes in it, and the absolutely positioned ones: it has a
    /// transform, a perspective, a filter, or layout or paint containment, or its `will-change` names what
    /// would make it, if they apply to it.
    /// @see https://drafts.csswg.org/css-position-3/#fixed-positioning-containing-block
    KRYS_NODISCARD bool IsContainingBlockForFixedPosition() const noexcept;

    /// @brief Whether it contains the absolutely positioned boxes in it that aren't fixed: it's positioned,
    /// or contains those that are too.
    /// @see https://drafts.csswg.org/css-position-3/#absolute-positioning-containing-block
    KRYS_NODISCARD bool IsContainingBlockForOutOfFlowPosition() const noexcept;

    /// @brief The multi-column container that this spans the columns of, which is its containing block
    /// whatever is between them, or null if it doesn't.
    /// @see https://drafts.csswg.org/css-multicol-1/#column-span
    KRYS_NODISCARD const ElementBox *SpannedColumnContainer() const noexcept;

    /// @brief The box that contains it if it's absolutely positioned: the nearest that can.
    KRYS_NODISCARD const ElementBox &OutOfFlowContainingBlock() const noexcept;

    KRYS_NODISCARD bool IsAnonymous() const noexcept
    {
      return _isAnonymous;
    }

    /// @brief Whether it's a `fieldset`'s, which establishes a formatting context of its own.
    KRYS_NODISCARD bool IsFieldset() const noexcept
    {
      return _isFieldset;
    }

    void SetIsFieldset() noexcept
    {
      _isFieldset = true;
    }

    /// @brief Whether it's the rendered legend of the fieldset it's a child of: placed in its border, and not
    /// part of its content.
    /// @see https://html.spec.whatwg.org/multipage/rendering.html#rendered-legend
    KRYS_NODISCARD bool IsRenderedLegend() const noexcept
    {
      return _isRenderedLegend;
    }

    void SetIsRenderedLegend() noexcept
    {
      _isRenderedLegend = true;
    }

    /// @brief Whether it's a MathML element's laid out as math, which establishes a formatting context of its
    /// own.
    /// @see https://w3c.github.io/mathml-core/#layout-algorithms
    KRYS_NODISCARD bool IsMathBox() const noexcept
    {
      return _isMathBox;
    }

    void SetIsMathBox() noexcept
    {
      _isMathBox = true;
    }

    /// @brief The element or text that generated it, or null for an anonymous one. A list marker's is its
    /// list item.
    KRYS_NODISCARD Node *GeneratingNode() const noexcept
    {
      return _generatingNode.get();
    }

    void SetGeneratingNode(Node &node) noexcept;

    KRYS_NODISCARD bool IsTaken() const noexcept
    {
      return _isTaken;
    }

    void SetIsTaken(bool isTaken) noexcept
    {
      _isTaken = isTaken;
    }

    /// @brief Whether its own writing mode is vertical.
    KRYS_NODISCARD bool HasVerticalText() const noexcept
    {
      return _hasVerticalText;
    }

    /// @brief Whether its style has it share its rows or columns with a grid that it's in, if it may.
    KRYS_NODISCARD bool HasSubgridTracks() const noexcept
    {
      return _hasSubgridTracks;
    }

    /// @brief Whether the next box tree may take the box with all that's in it, if its element hasn't
    /// changed: nothing in it depends on what comes before it in the document.
    KRYS_NODISCARD bool IsReusable() const noexcept
    {
      return _isReusable;
    }

    void SetIsReusable(bool isReusable) noexcept
    {
      _isReusable = isReusable;
    }

    /// @brief What `BoxLayout::ContentHeightDependence` found of it, if it's been asked.
    KRYS_NODISCARD Maybe<HeightDependence> KnownHeightDependence() const noexcept
    {
      if (!_knowsHeightDependence)
      {
        return null;
      }
      return static_cast<HeightDependence>(_heightDependence);
    }

    /// @brief What painting found of whether its style alone has it establish a stacking context, if it has
    /// asked since the style was set.
    KRYS_NODISCARD Maybe<bool> KnownStackingContextFromStyle() const noexcept
    {
      if (!_knowsStyleGroups)
      {
        return null;
      }
      return static_cast<bool>(_styleGroups);
    }

    void SetKnownStackingContextFromStyle(bool establishes) const noexcept
    {
      _knowsStyleGroups = true;
      _styleGroups = establishes;
    }

    /// @brief Whether nothing in this box is known to be positioned in one around it, as what doesn't depend
    /// on those isn't. It's false where that hasn't been asked.
    KRYS_NODISCARD bool IsKnownToHoldWhatsPositionedInIt() const noexcept
    {
      return _knowsHeightDependence
             && static_cast<HeightDependence>(_heightDependence) < HeightDependence::OnContainingBlock;
    }

    void SetKnownHeightDependence(HeightDependence dependence) const noexcept
    {
      _knowsHeightDependence = true;
      _heightDependence = static_cast<uint8>(dependence);
    }

    /// @brief Forgets what laying it out left on it and on what's in it, to be laid out afresh, but for their
    /// measured text and what's kept of their layouts.
    void ForgetLayout() noexcept;

    // Block level elements generate block level boxes.
    KRYS_NODISCARD bool IsBlockLevelBox() const noexcept;

    // A block-level box that is also a block container.
    KRYS_NODISCARD bool IsBlockBox() const noexcept;

    // A block-level box is also a block container box unless it is a table box or the principal box of a
    // replaced element.
    KRYS_NODISCARD bool IsBlockContainer() const noexcept;

    KRYS_NODISCARD bool IsInlineLevelBox() const noexcept;

    KRYS_NODISCARD bool IsInlineBox() const noexcept;

    KRYS_NODISCARD bool IsAtomicInlineBox() const noexcept;

    KRYS_NODISCARD bool IsInlineBlockBox() const noexcept;

    KRYS_NODISCARD bool IsInlineTableBox() const noexcept;

    KRYS_NODISCARD bool IsInitialContainingBlock() const noexcept
    {
      return BaseTypeFlags().contains(InitialContainingBlockFlag);
    }

    KRYS_NODISCARD bool IsLayoutContainmentBox() const noexcept;

    /// @brief Whether paint containment applies to it: the same boxes as layout containment.
    KRYS_NODISCARD bool IsPaintContainmentBox() const noexcept;

    /// @brief Whether container size queries can be about it, which makes it establish an independent
    /// formatting context.
    /// @see https://drafts.csswg.org/css-conditional-5/#container-type
    KRYS_NODISCARD bool IsSizeQueryContainer() const noexcept;

    /// @brief Whether layout and paint containment can apply to it: not to internal table boxes other than
    /// cells, internal ruby boxes or non-atomic inline-level boxes.
    KRYS_NODISCARD bool SupportsContainment() const noexcept;

    KRYS_NODISCARD bool IsSizeContainmentBox() const noexcept;

    KRYS_NODISCARD bool IsInternalRubyBox() const noexcept;

    KRYS_NODISCARD bool IsRubyAnnotationBox() const noexcept;

    KRYS_NODISCARD bool IsInterlinearRubyAnnotationBox() const noexcept;

    KRYS_NODISCARD bool IsDocumentBox() const noexcept
    {
      return _nodeType == NodeType::DocumentElement;
    }

    KRYS_NODISCARD bool IsTableWrapperBox() const noexcept
    {
      return _nodeType == NodeType::TableWrapperBox;
    }

    /// @brief Whether it's a table, block-level or inline.
    KRYS_NODISCARD bool IsTableBox() const noexcept;

    KRYS_NODISCARD bool IsBodyBox() const noexcept
    {
      return _nodeType == NodeType::Body;
    }

    /// @brief Whether it's the `<body>`'s, and the canvas and the viewport may take its background and
    /// `overflow` in place of the root element's: neither of the two has containment.
    /// @see https://drafts.csswg.org/css-contain-2/#contain-property
    KRYS_NODISCARD bool IsPropagatingBodyBox() const noexcept;

    KRYS_NODISCARD bool IsAnchorBox() const noexcept
    {
      return _nodeType == NodeType::Anchor;
    }

    KRYS_NODISCARD bool IsFontBox() const noexcept
    {
      return _nodeType == NodeType::Font;
    }

    KRYS_NODISCARD bool IsLineBreakBox() const noexcept
    {
      return _nodeType == NodeType::LineBreak || _nodeType == NodeType::WordBreakOpportunity;
    }

    KRYS_NODISCARD bool IsIFrame() const noexcept
    {
      return _nodeType == NodeType::IFrame;
    }

    KRYS_NODISCARD bool IsImage() const noexcept
    {
      return _nodeType == NodeType::Image;
    }

    KRYS_NODISCARD bool IsListMarkerBox() const noexcept
    {
      return _nodeType == NodeType::ListMarker;
    }

    KRYS_NODISCARD NodeType GetNodeType() const noexcept
    {
      return _nodeType;
    }

    KRYS_NODISCARD bool IsReplacedBox() const noexcept
    {
      return _nodeType == NodeType::ReplacedElement || _nodeType == NodeType::Image
             || _nodeType == NodeType::ListMarker;
    }

    KRYS_NODISCARD bool IsWordBreakOpportunity() const noexcept
    {
      return _nodeType == NodeType::WordBreakOpportunity;
    }

    KRYS_NODISCARD bool IsInternalTableBox() const noexcept;

    KRYS_NODISCARD inline bool IsRuby() const noexcept;

    KRYS_NODISCARD inline bool IsRubyBase() const noexcept;

    KRYS_NODISCARD inline bool IsRubyInlineBox() const noexcept;

    KRYS_NODISCARD inline bool IsTableCaption() const noexcept;

    KRYS_NODISCARD inline bool IsTableHeader() const noexcept;

    KRYS_NODISCARD inline bool IsTableBody() const noexcept;

    KRYS_NODISCARD inline bool IsTableFooter() const noexcept;

    KRYS_NODISCARD inline bool IsTableRow() const noexcept;

    KRYS_NODISCARD inline bool IsTableColumnGroup() const noexcept;

    KRYS_NODISCARD inline bool IsTableColumn() const noexcept;

    KRYS_NODISCARD inline bool IsTableCell() const noexcept;

    KRYS_NODISCARD inline bool IsFlexBox() const noexcept;

    /// @brief Whether the box lays its content out as a flex container whatever its display, as a button
    /// does.
    KRYS_NODISCARD inline bool IsImplicitFlexBox() const noexcept;

    KRYS_NODISCARD bool IsFlexItem() const noexcept;

    KRYS_NODISCARD inline bool IsGridFormattingContext() const noexcept;

    KRYS_NODISCARD inline bool IsGridBox() const noexcept;

    KRYS_NODISCARD inline bool IsGridLanesBox() const noexcept;

    KRYS_NODISCARD bool IsGridItem() const noexcept;

    KRYS_NODISCARD inline bool IsListItem() const noexcept;

    KRYS_NODISCARD bool IsInlineIntegrationRoot() const noexcept
    {
      return _isInlineIntegrationRoot;
    }

    KRYS_NODISCARD bool IsAnonymousTextIndentCandidateForIntegration() const noexcept
    {
      return _isAnonymousTextIndentCandidateForIntegration;
    }

    /// @brief Whether it's in another box, as all are but the document's initial containing block.
    KRYS_NODISCARD bool HasParent() const noexcept;

    KRYS_NODISCARD const ElementBox &Parent() const noexcept;

    KRYS_NODISCARD const Box *NextSibling() const noexcept
    {
      return _nextSibling.get();
    }

    KRYS_NODISCARD const Box *NextInFlowSibling() const noexcept;

    KRYS_NODISCARD const Box *NextInFlowOrFloatingSibling() const noexcept;

    KRYS_NODISCARD const Box *NextOutOfFlowSibling() const noexcept;

    KRYS_NODISCARD const Box *PreviousSibling() const noexcept
    {
      return _previousSibling.get();
    }

    KRYS_NODISCARD const Box *PreviousInFlowSibling() const noexcept;

    KRYS_NODISCARD const Box *PreviousInFlowOrFloatingSibling() const noexcept;

    KRYS_NODISCARD const Box *PreviousOutOfFlowSibling() const noexcept;

    KRYS_NODISCARD bool IsDescendantOf(const Box &box) const noexcept;

    KRYS_NODISCARD bool IsDescendantOfWithinFormattingContext(const Box &box) const noexcept;

    KRYS_NODISCARD bool
      IsInFormattingContextEstablishedBy(const ElementBox &formattingContextRoot) const noexcept;

    // FIXME: This is currently needed for style updates.
    KRYS_NODISCARD Box *NextSibling() noexcept
    {
      return _nextSibling.get();
    }

    KRYS_NODISCARD bool IsElementBox() const noexcept
    {
      return BaseTypeFlags().contains(ElementBoxFlag);
    }

    KRYS_NODISCARD bool IsInlineTextBox() const noexcept
    {
      return BaseTypeFlags().contains(InlineTextBoxFlag);
    }

    KRYS_NODISCARD bool IsOverflowVisible() const noexcept;

    /// @brief Whether it's the `<body>`'s and its `overflow` is the viewport's, the root element's being
    /// visible.
    /// @see https://drafts.csswg.org/css-overflow-3/#overflow-propagation
    KRYS_NODISCARD bool PropagatesOverflowToViewport() const noexcept;

    /// @brief Whether it clips its content to its padding box: a block, flex or grid container with paint
    /// containment, or with `overflow` that's neither visible nor the viewport's.
    /// @see https://drafts.csswg.org/css-overflow-3/#overflow-control
    /// @see https://drafts.csswg.org/css-contain-2/#paint-containment
    KRYS_NODISCARD bool ClipsOverflow() const noexcept;

    /// @brief Whether it's a scroll container, which may have scrollbars: it clips its overflow, and it isn't
    /// `overflow: clip`.
    /// @see https://drafts.csswg.org/css-overflow-3/#scroll-container
    KRYS_NODISCARD bool IsScrollContainer() const noexcept;

    void UpdateStyle(css::ComputedStyle &&newStyle,
                     UniquePtr<css::ComputedStyle> &&newFirstLineStyle) noexcept;

    /// @brief Sets the style its content takes on its block container's first formatted line
    /// (`::first-line`), or none to take its own there.
    void SetFirstLineStyle(UniquePtr<css::ComputedStyle> &&firstLineStyle) noexcept;

    KRYS_NODISCARD const css::ComputedStyle &Style() const noexcept
    {
      return _style;
    }

    KRYS_NODISCARD const css::ComputedStyle &FirstLineStyle() const noexcept
    {
      return HasRareData() && RareData().FirstLineStyle ? *RareData().FirstLineStyle : _style;
    }

    KRYS_NODISCARD web::WritingMode GetWritingMode() const noexcept
    {
      return Style().GetWritingMode();
    }

    // FIXME: Find a better place for random DOM things.
    void SetRowSpan(size_t rowSpan) noexcept;

    KRYS_NODISCARD size_t RowSpan() const noexcept;

    void SetColumnSpan(size_t columnSpan) noexcept;

    KRYS_NODISCARD size_t ColumnSpan() const noexcept;

    void SetColumnWidth(LayoutUnit columnWidth) noexcept;

    KRYS_NODISCARD Maybe<LayoutUnit> ColumnWidth() const noexcept;

    void SetIsInlineIntegrationRoot() noexcept
    {
      _isInlineIntegrationRoot = true;
    }

    void SetIsAnonymousTextIndentCandidateForIntegration(bool value) noexcept
    {
      _isAnonymousTextIndentCandidateForIntegration = value;
    }

    KRYS_NODISCARD const LayoutShape *Shape() const noexcept;

    void SetShape(RefPtr<const LayoutShape> shape) noexcept;

    KRYS_NODISCARD const ElementBox *AssociatedRubyAnnotationBox() const noexcept;

    KRYS_NODISCARD RenderObject *RendererForIntegration() const noexcept;

    void SetRendererForIntegration(RenderObject *renderer) noexcept;

    KRYS_NODISCARD UniquePtr<Box> RemoveFromParent() noexcept;

  protected:
    Box(ElementAttributes elementAttributes, css::ComputedStyle &&style,
        UniquePtr<css::ComputedStyle> &&firstLineStyle, EnumSet<BaseTypeFlag> baseTypeFlags) noexcept;

  private:
    /// @brief Notes what's asked of the style most, whenever it's set.
    void NoteStyle() noexcept;

    KRYS_NODISCARD bool HasRareData() const noexcept
    {
      return _hasRareData;
    }

    void SetHasRareData(bool hasRareData) noexcept
    {
      _hasRareData = hasRareData;
    }

    KRYS_NODISCARD const BoxRareData &RareData() const noexcept;

    KRYS_NODISCARD BoxRareData &RareData() noexcept;

    BoxRareData &EnsureRareData() noexcept;

    void RemoveRareData() noexcept;

    KRYS_NODISCARD EnumSet<BaseTypeFlag> BaseTypeFlags() const noexcept
    {
      return EnumSet<BaseTypeFlag>::FromRaw(_baseTypeFlags);
    }

    KRYS_NODISCARD static RareDataMap &GetRareDataMap() noexcept;
  };

  inline bool Box::IsContainingBlockForInFlow() const noexcept
  {
    return IsBlockContainer() || EstablishesFormattingContext();
  }
}
