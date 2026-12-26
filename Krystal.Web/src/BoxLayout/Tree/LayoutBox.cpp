/*
 * Copyright (C) 2018-2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/BoxLayout/Block/KeptLayout.hpp"
#include "Krystal.Web/BoxLayout/Floats/LayoutShape.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineContentCache.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxGeometry.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/Rendering/RenderObject.hpp"
#include <utility>

namespace krys::web::layout
{
  Box::Box(ElementAttributes elementAttributes, css::ComputedStyle &&style,
           UniquePtr<css::ComputedStyle> &&firstLineStyle, EnumSet<BaseTypeFlag> baseTypeFlags) noexcept
      : _nodeType(elementAttributes.NodeType), _isAnonymous(static_cast<bool>(elementAttributes.IsAnonymous)),
        _baseTypeFlags(static_cast<uint8>(baseTypeFlags.ToRaw())), _style(krys::move(style))
  {
    if (firstLineStyle)
    {
      EnsureRareData().FirstLineStyle = krys::move(firstLineStyle);
    }
  }

  Box::~Box() noexcept
  {
    if (_hasRareData) KRYS_UNLIKELY
    {
      RemoveRareData();
    }
    if (_renderer)
    {
      _renderer->ClearLayoutBox();
    }
  }

  bool Box::HasParent() const noexcept
  {
    return _parent != nullptr;
  }

  const ElementBox &Box::Parent() const noexcept
  {
    return *_parent;
  }

  RenderObject *Box::RendererForIntegration() const noexcept
  {
    return _renderer.get();
  }

  void Box::SetRendererForIntegration(RenderObject *renderer) noexcept
  {
    _renderer = ShareCheckedPtr(renderer);
  }

  UniquePtr<Box> Box::RemoveFromParent() noexcept
  {
    auto &nextOrFirst = _previousSibling ? _previousSibling->_nextSibling : _parent->_firstChild;
    auto &previousOrLast = _nextSibling ? _nextSibling->_previousSibling : _parent->_lastChild;

    krys_debug_assert(nextOrFirst.get() == this);
    krys_debug_assert(previousOrLast.get() == this);

    auto ownedSelf = std::exchange(nextOrFirst, std::exchange(_nextSibling, nullptr));

    previousOrLast = std::exchange(_previousSibling, nullptr);
    _parent = nullptr;

    krys_debug_assert(ownedSelf);
    return ownedSelf;
  }

  void Box::SetGeneratingNode(Node &node) noexcept
  {
    _generatingNode = ShareRefPtr(&node);
  }

  void Box::ForgetLayout() noexcept
  {
#if KRYS_DEBUG
    _primaryLayoutState = nullptr;
#endif
    _cachedGeometryForPrimaryLayoutState = nullptr;
    if (HasRareData())
    {
      RareData().Shape = nullptr;
    }
    auto *element = DynamicDowncast<ElementBox>(*this);
    if (!element)
    {
      return;
    }
    element->_baselineForIntegration = null;
    if (element->_keptLayout)
    {
      element->_keptLayout->ThisBlock = null;
      element->_keptLayout->IsTaken = false;
      element->_keptLayout->IsItemTaken = true;
    }
    if (element->_inlineContent)
    {
      // Its text is as wide as it was, but how wide all of it is can depend on what's around it.
      element->_inlineContent->ResetMinimumMaximumContentSizes();
    }
    if (element->_replacedData && element->_replacedData->Content)
    {
      element->_replacedData->Content->ForgetLayout();
    }
    for (auto *child = element->_firstChild.get(); child; child = child->_nextSibling.get())
    {
      child->ForgetLayout();
    }
  }

  void Box::UpdateStyle(css::ComputedStyle &&newStyle,
                        UniquePtr<css::ComputedStyle> &&newFirstLineStyle) noexcept
  {
    _style = krys::move(newStyle);
    _knowsStyleGroups = false;
    if (newFirstLineStyle)
    {
      EnsureRareData().FirstLineStyle = krys::move(newFirstLineStyle);
    }
    else if (HasRareData())
    {
      RareData().FirstLineStyle = {};
    }
  }

  void Box::SetFirstLineStyle(UniquePtr<css::ComputedStyle> &&firstLineStyle) noexcept
  {
    if (firstLineStyle)
    {
      EnsureRareData().FirstLineStyle = krys::move(firstLineStyle);
    }
    else if (HasRareData())
    {
      RareData().FirstLineStyle = {};
    }
  }

  bool Box::EstablishesFormattingContext() const noexcept
  {
    return EstablishesInlineFormattingContext() || EstablishesBlockFormattingContext()
           || EstablishesTableFormattingContext() || EstablishesFlexFormattingContext()
           || EstablishesGridFormattingContext() || EstablishesIndependentFormattingContext();
  }

  bool Box::EstablishesBlockFormattingContext() const noexcept
  {
    if (IsInlineIntegrationRoot() || IsMathBox())
    {
      return true;
    }

    // ICB always creates a new (inital) block formatting context.
    if (Is<InitialContainingBlock>(*this))
    {
      return true;
    }

    if (IsTableWrapperBox())
    {
      return true;
    }

    // The root element and `display: flow-root` establish one.
    // @see https://www.w3.org/TR/CSS2/visuren.html#block-formatting
    // @see https://drafts.csswg.org/css-display-3/#valdef-display-flow-root
    if (IsDocumentBox() || _style.Display() == css::computed::Display::FlowRoot)
    {
      return true;
    }

    // So does a block container whose content is aligned in it.
    // @see https://drafts.csswg.org/css-align-3/#distribution-block
    if (IsBlockContainer() && !_style.AlignContent().IsNormal())
    {
      return true;
    }

    // And one whose height goes in steps.
    // @see https://drafts.csswg.org/css-rhythm-1/#block-step-size
    if (IsBlockContainer() && !_style.BlockStepSize().IsNone())
    {
      return true;
    }

    // A block box that establishes an independent formatting context establishes a new block formatting
    // context for its contents.
    if (IsBlockBox() && EstablishesIndependentFormattingContext())
    {
      return true;
    }

    // 9.4.1 Block formatting contexts
    // Floats, absolutely positioned elements, block containers (such as inline-blocks, table-cells, and
    // table-captions) that are not block boxes, and block boxes with 'overflow' other than 'visible' (except
    // when that value has been propagated to the viewport) establish new block formatting contexts for their
    // contents.
    if (IsFloatingPositioned())
    {
      // Not all floating or out-of-positioned block level boxes establish BFC.
      // See [9.7 Relationships between 'display', 'position', and 'float'] for details.
      return IsBlockContainer();
    }

    if (IsBlockContainer() && !IsBlockBox())
    {
      return true;
    }

    // `overflow: clip` doesn't, and an axis is only clipped if the other is too, or is visible.
    // @see https://drafts.csswg.org/css-overflow-3/#valdef-overflow-clip
    if (IsBlockBox() && !IsOverflowVisible() && _style.OverflowX() != css::computed::Overflow::Clip)
    {
      return true;
    }

    // A multi-column container, and a box spanning a multi-column container's columns, establish one.
    // @see https://drafts.csswg.org/css-multicol-1/#the-multi-column-model
    if (IsBlockContainer()
        && (css::computed::SpecifiesColumns(_style) || _style.ColumnSpan() == css::computed::ColumnSpan::All))
    {
      return true;
    }

    // A block container whose writing mode differs from its parent's establishes one.
    // @see https://drafts.csswg.org/css-writing-modes-4/#block-flow
    if (IsBlockContainer() && !Is<InitialContainingBlock>(Parent())
        && _style.GetWritingMode().ComputedWritingMode()
             != Parent().Style().GetWritingMode().ComputedWritingMode())
    {
      return true;
    }

    return false;
  }

  bool Box::EstablishesInlineFormattingContext() const noexcept
  {
    if (IsInlineIntegrationRoot())
    {
      return true;
    }

    // 9.4.2 Inline formatting contexts
    // An inline formatting context is established by a block container box that contains no block-level
    // boxes.
    if (!IsBlockContainer())
    {
      return false;
    }

    auto *elementBox = DynamicDowncast<ElementBox>(*this);
    if (!elementBox)
    {
      return false;
    }

    // FIXME ???
    if (!elementBox->FirstInFlowChild())
    {
      return false;
    }

    // It's enough to check the first in-flow child since we can't have both block and inline level sibling
    // boxes.
    return elementBox->FirstInFlowChild()->IsInlineLevelBox();
  }

  bool Box::EstablishesTableFormattingContext() const noexcept
  {
    return IsTableBox();
  }

  bool Box::EstablishesFlexFormattingContext() const noexcept
  {
    return IsFlexBox();
  }

  bool Box::EstablishesGridFormattingContext() const noexcept
  {
    return IsGridFormattingContext();
  }

  bool Box::EstablishesIndependentFormattingContext() const noexcept
  {
    return IsLayoutContainmentBox() || IsPaintContainmentBox() || IsSizeQueryContainer()
           || IsAbsolutelyPositioned() || IsFlexItem() || IsGridItem() || IsFieldset() || IsRenderedLegend();
  }

  bool Box::IsRelativelyPositioned() const noexcept
  {
    return _style.Position() == css::computed::PositionType::Relative;
  }

  bool Box::IsStickyPositioned() const noexcept
  {
    return _style.Position() == css::computed::PositionType::Sticky;
  }

  bool Box::IsAbsolutelyPositioned() const noexcept
  {
    return _style.Position() == css::computed::PositionType::Absolute || IsFixedPositioned();
  }

  bool Box::IsFixedPositioned() const noexcept
  {
    return _style.Position() == css::computed::PositionType::Fixed;
  }

  bool Box::IsFloatingPositioned() const noexcept
  {
    // FIXME: Rendering code caches values like this. (style="position: absolute; float: left")
    if (IsOutOfFlowPositioned())
    {
      return false;
    }
    return _style.UsedFloat() != css::computed::Float::None;
  }

  bool Box::HasFloatClear() const noexcept
  {
    return _style.Clear() != css::computed::Clear::None && (IsBlockLevelBox() || IsLineBreakBox());
  }

  bool Box::IsFloatAvoider() const noexcept
  {
    if (IsFloatingPositioned() || HasFloatClear())
    {
      return true;
    }

    return EstablishesTableFormattingContext() || EstablishesIndependentFormattingContext()
           || EstablishesBlockFormattingContext();
  }

  bool Box::IsInlineBlockBox() const noexcept
  {
    return _style.Display() == css::computed::Display::InlineBlock;
  }

  bool Box::IsInlineTableBox() const noexcept
  {
    return _style.Display() == css::computed::Display::InlineTable;
  }

  bool Box::IsBlockLevelBox() const noexcept
  {
    // Block level elements generate block level boxes.
    auto display = _style.Display();
    return display == css::computed::Display::Block || display == css::computed::Display::ListItem
           || display == css::computed::Display::Table || display == css::computed::Display::Flex
           || display == css::computed::Display::Grid || display == css::computed::Display::GridLanes
           || display == css::computed::Display::FlowRoot || display == css::computed::Display::RubyBlock;
  }

  bool Box::IsBlockBox() const noexcept
  {
    // A block-level box that is also a block container.
    return IsBlockLevelBox() && IsBlockContainer();
  }

  bool Box::IsInlineLevelBox() const noexcept
  {
    // Inline level elements generate inline level boxes.
    auto display = _style.Display();
    return display == css::computed::Display::Inline || display == css::computed::Display::InlineFlex
           || display == css::computed::Display::InlineGrid
           || display == css::computed::Display::InlineGridLanes || display == css::computed::Display::Ruby
           || display == css::computed::Display::RubyBase || display == css::computed::Display::RubyAnnotation
           || IsInlineBlockBox() || IsInlineTableBox();
  }

  bool Box::IsInlineBox() const noexcept
  {
    // An inline box is one that is both inline-level and whose contents participate in its containing inline
    // formatting context. A non-replaced element with a 'display' value of 'inline' generates an inline box.
    auto display = _style.Display();
    return (display == css::computed::Display::Inline || display == css::computed::Display::Ruby
            || display == css::computed::Display::RubyBase)
           && !IsReplacedBox();
  }

  bool Box::IsAtomicInlineBox() const noexcept
  {
    // Inline-level boxes that are not inline boxes (such as replaced inline-level elements, inline-block
    // elements, and inline-table elements) are called atomic inline-level boxes because they participate in
    // their inline formatting context as a single opaque box.
    return IsInlineLevelBox() && !IsInlineBox();
  }

  bool Box::IsFlexItem() const noexcept
  {
    // Each in-flow child of a flex container becomes a flex item
    // (https://www.w3.org/TR/css-flexbox-1/#flex-items).
    return IsInFlow() && Parent().IsFlexBox() && !IsRenderedLegend();
  }

  bool Box::IsGridItem() const noexcept
  {
    return IsInFlow() && Parent().IsGridFormattingContext() && !IsRenderedLegend();
  }

  bool Box::IsBlockContainer() const noexcept
  {
    auto display = _style.Display();
    return display == css::computed::Display::Block || display == css::computed::Display::FlowRoot
           || display == css::computed::Display::ListItem || display == css::computed::Display::RubyBlock
           || display == css::computed::Display::RubyAnnotation || IsInlineBlockBox() || IsTableCell()
           || IsTableCaption(); // FIXME: And not a replaced element.
  }

  bool Box::IsLayoutContainmentBox() const noexcept
  {
    return css::used::Contain(_style).Contains(css::computed::ContainValue::Layout) && SupportsContainment();
  }

  bool Box::IsPaintContainmentBox() const noexcept
  {
    return css::used::Contain(_style).Contains(css::computed::ContainValue::Paint) && SupportsContainment();
  }

  bool Box::IsSizeQueryContainer() const noexcept
  {
    return _style.ContainerType() != css::computed::ContainerType::Normal && SupportsContainment();
  }

  bool Box::IsContainingBlockForFixedPosition() const noexcept
  {
    if (IsInitialContainingBlock() || IsLayoutContainmentBox() || IsPaintContainmentBox())
    {
      return true;
    }
    // Filters apply to every box, but don't make the root element one.
    const auto &willChange = _style.WillChange();
    if (!IsDocumentBox()
        && (!_style.Filter().IsNone() || !_style.BackdropFilter().IsNone()
            || willChange.ContainsProperty(css::PropertyId::Filter)
            || willChange.ContainsProperty(css::PropertyId::BackdropFilter)))
    {
      return true;
    }
    // @see https://drafts.csswg.org/css-transforms-1/#transformable-element
    auto isTransformable = !IsInlineBox() && !IsTableColumn() && !IsTableColumnGroup();
    return isTransformable
           && (css::computed::HasTransformRelatedProperty(_style)
               || willChange.CreatesContainingBlockForOutOfFlowPositioned(IsDocumentBox()));
  }

  bool Box::IsContainingBlockForOutOfFlowPosition() const noexcept
  {
    return IsPositioned() || _style.WillChange().ContainsProperty(css::PropertyId::Position)
           || IsContainingBlockForFixedPosition();
  }

  const ElementBox *Box::SpannedColumnContainer() const noexcept
  {
    if (Style().ColumnSpan() != css::computed::ColumnSpan::All || !IsBlockLevelBox()
        || IsFloatingOrOutOfFlowPositioned())
    {
      return nullptr;
    }
    for (const auto *ancestor = &Parent(); !Is<InitialContainingBlock>(*ancestor);
         ancestor = &ancestor->Parent())
    {
      if (ancestor->IsInlineBox())
      {
        continue;
      }
      if (!ancestor->IsBlockContainer())
      {
        return nullptr;
      }
      if (css::computed::SpecifiesColumns(ancestor->Style()))
      {
        return ancestor;
      }
      if (ancestor->EstablishesBlockFormattingContext() || ancestor->IsContainingBlockForFixedPosition()
          || ancestor->IsSizeContainmentBox())
      {
        return nullptr;
      }
    }
    return nullptr;
  }

  const ElementBox &Box::OutOfFlowContainingBlock() const noexcept
  {
    krys_debug_assert(IsOutOfFlowPositioned());
    const auto *ancestor = &Parent();
    while (!(IsFixedPositioned() ? ancestor->IsContainingBlockForFixedPosition()
                                 : ancestor->IsContainingBlockForOutOfFlowPosition()))
    {
      // A spanner's containing block is the multi-column container, whatever is between them.
      // @see https://drafts.csswg.org/css-multicol-1/#column-span
      const auto *container = ancestor->SpannedColumnContainer();
      ancestor = container ? container : &ancestor->Parent();
    }
    return *ancestor;
  }

  bool Box::SupportsContainment() const noexcept
  {
    // If the element does not generate a principal box (as is the case with display values of contents or
    // none), or its principal box is an internal table box other than table-cell, or an internal ruby box,
    // or a non-atomic inline-level box, layout containment has no effect.
    if (IsInternalTableBox())
    {
      return IsTableCell();
    }
    if (IsInternalRubyBox())
    {
      return false;
    }
    if (IsInlineLevelBox())
    {
      return IsAtomicInlineBox();
    }
    return true;
  }

  bool Box::IsRubyAnnotationBox() const noexcept
  {
    return _style.Display() == css::computed::Display::RubyAnnotation;
  }

  bool Box::IsInterlinearRubyAnnotationBox() const noexcept
  {
    return IsRubyAnnotationBox() && _style.RubyPosition() != css::computed::RubyPosition::InterCharacter;
  }

  bool Box::IsInternalRubyBox() const noexcept
  {
    return _style.Display() == css::computed::Display::RubyBase
           || _style.Display() == css::computed::Display::RubyAnnotation;
  }

  bool Box::IsSizeContainmentBox() const noexcept
  {
    auto supportsSizeContainment = [&]
    {
      // If the element does not generate a principal box (as is the case with display: contents or display:
      // none), or its inner display type is table, or its principal box is an internal table box, or an
      // internal ruby box, or a non-atomic inline-level box, size containment has no effect.
      if (IsInternalTableBox() || IsTableBox())
      {
        return false;
      }
      if (IsInternalRubyBox())
      {
        return false;
      }
      if (IsInlineLevelBox())
      {
        return IsAtomicInlineBox();
      }
      return true;
    };
    return css::used::Contain(_style).Contains(css::computed::ContainValue::Size)
           && supportsSizeContainment();
  }

  bool Box::IsInternalTableBox() const noexcept
  {
    // table-row-group, table-header-group, table-footer-group, table-row, table-cell, table-column-group,
    // table-column generates the appropriate internal table box which participates in a table formatting
    // context.
    return IsTableBody() || IsTableHeader() || IsTableFooter() || IsTableRow() || IsTableCell()
           || IsTableColumnGroup() || IsTableColumn();
  }

  const Box *Box::NextInFlowSibling() const noexcept
  {
    auto *nextSibling = NextSibling();
    while (nextSibling && !nextSibling->IsInFlow())
    {
      nextSibling = nextSibling->NextSibling();
    }
    return nextSibling;
  }

  const Box *Box::NextInFlowOrFloatingSibling() const noexcept
  {
    auto *nextSibling = NextSibling();
    while (nextSibling && !(nextSibling->IsInFlow() || nextSibling->IsFloatingPositioned()))
    {
      nextSibling = nextSibling->NextSibling();
    }
    return nextSibling;
  }

  const Box *Box::NextOutOfFlowSibling() const noexcept
  {
    auto *nextSibling = NextSibling();
    while (nextSibling && !nextSibling->IsOutOfFlowPositioned())
    {
      nextSibling = nextSibling->NextSibling();
    }
    return nextSibling;
  }

  const Box *Box::PreviousInFlowSibling() const noexcept
  {
    auto *previousSibling = PreviousSibling();
    while (previousSibling && !previousSibling->IsInFlow())
    {
      previousSibling = previousSibling->PreviousSibling();
    }
    return previousSibling;
  }

  const Box *Box::PreviousInFlowOrFloatingSibling() const noexcept
  {
    auto *previousSibling = PreviousSibling();
    while (previousSibling && !(previousSibling->IsInFlow() || previousSibling->IsFloatingPositioned()))
    {
      previousSibling = previousSibling->PreviousSibling();
    }
    return previousSibling;
  }

  const Box *Box::PreviousOutOfFlowSibling() const noexcept
  {
    auto *previousSibling = PreviousSibling();
    while (previousSibling && !previousSibling->IsOutOfFlowPositioned())
    {
      previousSibling = previousSibling->PreviousSibling();
    }
    return previousSibling;
  }

  bool Box::IsDescendantOf(const Box &box) const noexcept
  {
    for (auto *ancestor = &Parent(); !ancestor->IsInitialContainingBlock(); ancestor = &ancestor->Parent())
    {
      if (ancestor == &box)
      {
        return true;
      }
    }
    return false;
  }

  bool Box::IsDescendantOfWithinFormattingContext(const Box &box) const noexcept
  {
    for (auto *ancestor = &Parent(); !ancestor->EstablishesFormattingContext();
         ancestor = &ancestor->Parent())
    {
      if (ancestor == &box)
      {
        return true;
      }
    }
    return false;
  }

  bool Box::IsInFormattingContextEstablishedBy(const ElementBox &formattingContextRoot) const noexcept
  {
    krys_debug_assert(formattingContextRoot.EstablishesFormattingContext());

    auto *ancestor = &Parent();
    while (true)
    {
      if (ancestor->EstablishesFormattingContext())
      {
        break;
      }
      ancestor = &ancestor->Parent();
    }
    return ancestor == &formattingContextRoot;
  }

  bool Box::IsOverflowVisible() const noexcept
  {
    auto isOverflowVisible = _style.OverflowX() == css::computed::Overflow::Visible
                             || _style.OverflowY() == css::computed::Overflow::Visible;
    if (PropagatesOverflowToViewport())
    {
      // "The element from which the value is propagated must then have a used overflow value of visible."
      return true;
    }
    if (Is<InitialContainingBlock>(*this))
    {
      auto *documentBox = Downcast<ElementBox>(*this).FirstChild();
      if (!documentBox || !documentBox->IsDocumentBox())
      {
        return isOverflowVisible;
      }
      auto *elementBox = DynamicDowncast<ElementBox>(*documentBox);
      if (!elementBox)
      {
        return isOverflowVisible;
      }
      auto *bodyBox = elementBox->FirstChild();
      if (!bodyBox || !bodyBox->IsPropagatingBodyBox())
      {
        return isOverflowVisible;
      }
      auto &bodyBoxStyle = bodyBox->Style();
      return bodyBoxStyle.OverflowX() == css::computed::Overflow::Visible
             || bodyBoxStyle.OverflowY() == css::computed::Overflow::Visible;
    }
    return isOverflowVisible;
  }

  bool Box::IsPropagatingBodyBox() const noexcept
  {
    return IsBodyBox() && Parent().IsDocumentBox() && css::used::Contain(_style).IsNone()
           && css::used::Contain(Parent().Style()).IsNone();
  }

  namespace
  {
    /// @brief Whether the `overflow` of a box with @p style is visible on both axes.
    KRYS_NODISCARD bool HasVisibleOverflowOnBothAxes(const css::ComputedStyle &style) noexcept
    {
      return style.OverflowX() == css::computed::Overflow::Visible
             && style.OverflowY() == css::computed::Overflow::Visible;
    }
  }

  bool Box::PropagatesOverflowToViewport() const noexcept
  {
    return IsPropagatingBodyBox() && HasVisibleOverflowOnBothAxes(Parent().Style());
  }

  bool Box::ClipsOverflow() const noexcept
  {
    if ((!IsBlockContainer() && !IsFlexBox() && !IsGridFormattingContext()) || IsDocumentBox()
        || Is<InitialContainingBlock>(*this))
    {
      return false;
    }
    return IsPaintContainmentBox()
           || (!HasVisibleOverflowOnBothAxes(_style) && !PropagatesOverflowToViewport());
  }

  bool Box::IsScrollContainer() const noexcept
  {
    auto overflow = _style.OverflowX();
    return ClipsOverflow() && overflow != css::computed::Overflow::Visible
           && overflow != css::computed::Overflow::Clip;
  }

  bool Box::IsPaddingApplicable() const noexcept
  {
    if (IsAnonymous())
    {
      return false;
    }

    if (IsTableBox() && Style().BorderCollapse() == css::computed::BorderCollapse::Collapse)
    {
      // When the table collapses its borders with inner table elements, there's no room for padding.
      return false;
    }

    // 8.4 Padding properties:
    // Applies to: all elements except table-row-group, table-header-group, table-footer-group, table-row,
    // table-column-group and table-column
    return !IsTableHeader() && !IsTableBody() && !IsTableFooter() && !IsTableRow() && !IsTableColumnGroup()
           && !IsTableColumn();
  }

  void Box::SetRowSpan(size_t rowSpan) noexcept
  {
    EnsureRareData().TableCellSpan.Row = rowSpan;
  }

  void Box::SetColumnSpan(size_t columnSpan) noexcept
  {
    EnsureRareData().TableCellSpan.Column = columnSpan;
  }

  size_t Box::RowSpan() const noexcept
  {
    if (!HasRareData())
    {
      return 1;
    }
    return RareData().TableCellSpan.Row;
  }

  size_t Box::ColumnSpan() const noexcept
  {
    if (!HasRareData())
    {
      return 1;
    }
    return RareData().TableCellSpan.Column;
  }

  void Box::SetColumnWidth(LayoutUnit columnWidth) noexcept
  {
    EnsureRareData().ColumnWidth = columnWidth;
  }

  Maybe<LayoutUnit> Box::ColumnWidth() const noexcept
  {
    if (!HasRareData())
    {
      return null;
    }
    return RareData().ColumnWidth;
  }

  const LayoutShape *Box::Shape() const noexcept
  {
    if (!HasRareData())
    {
      return nullptr;
    }
    return RareData().Shape.get();
  }

  void Box::SetShape(RefPtr<const LayoutShape> shape) noexcept
  {
    EnsureRareData().Shape = krys::move(shape);
  }

  const ElementBox *Box::AssociatedRubyAnnotationBox() const noexcept
  {
    if (Style().Display() != css::computed::Display::RubyBase)
    {
      return nullptr;
    }

    auto *next = NextSibling();
    if (!next || next->Style().Display() != css::computed::Display::RubyAnnotation)
    {
      return nullptr;
    }

    return DynamicDowncast<ElementBox>(next);
  }

  Box::RareDataMap &Box::GetRareDataMap() noexcept
  {
    static NeverDestroyed<RareDataMap> map;
    return map;
  }

  const Box::BoxRareData &Box::RareData() const noexcept
  {
    krys_debug_assert(HasRareData());
    return *GetRareDataMap().at(this);
  }

  Box::BoxRareData &Box::RareData() noexcept
  {
    krys_debug_assert(HasRareData());
    return *GetRareDataMap().at(this);
  }

  Box::BoxRareData &Box::EnsureRareData() noexcept
  {
    SetHasRareData(true);
    auto &rareData = GetRareDataMap()[this];
    if (!rareData)
    {
      rareData = CreateUnique<BoxRareData>();
    }
    return *rareData;
  }

  void Box::RemoveRareData() noexcept
  {
    GetRareDataMap().erase(this);
    SetHasRareData(false);
  }
}
