/*
 * Copyright (C) 2012 Google Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Web/Accessibility/AXObject.hpp"
#include "Krystal.Web/Infra/TagName.hpp"

namespace krys::web
{
  class PseudoElement;
  class AXSVGObject;
  class AXObjectRareData;
  class AXPart;
  class HTMLInputElement;
  class HTMLSelectElement;
  enum class AXPartType : uint8;

  /// @brief An accessibility object for a DOM node: its role, states and name come from the node, and its
  /// children from the node's children in the composed tree. A node that isn't rendered only has one if
  /// accessibility needs it (`display: contents`, canvas fallback content, the targets of relations).
  class AXNodeObject : public AXObject
  {
  private:
    WeakPtr<Node> _node;
    UniquePtr<AXObjectRareData> _rareData;

  protected:
    AXRole _ariaRole {AXRole::Unknown};

  public:
    KRYS_NODISCARD static Ref<AXNodeObject> Create(AXId id, Node &node, AXObjectCache &cache) noexcept;

    ~AXNodeObject() noexcept override;

    void Init() noexcept override;

    KRYS_NODISCARD bool IsDetached() const noexcept override
    {
      return !_node;
    }

    KRYS_NODISCARD bool IsAccessibilityNodeObject() const noexcept override
    {
      return true;
    }

    KRYS_NODISCARD Node *GetNode() const noexcept override
    {
      return _node.get();
    }

    KRYS_NODISCARD AXObject *ParentObject() const noexcept override;

    /// @brief The object that aria-owns this one, if any: its parent instead of its DOM parent's.
    KRYS_NODISCARD AXObject *OwnerParentObject() const noexcept;

    void AddChildren() noexcept override;

    KRYS_NODISCARD bool CanHaveChildren() const noexcept override;

    void UpdateChildrenIfNecessary() noexcept override;

    void ClearChildren() noexcept override;

    void SetNeedsToUpdateChildren() noexcept override
    {
      _childrenDirty = true;
    }

    void SetNeedsToUpdateSubtree() noexcept override
    {
      _subtreeDirty = true;
    }

    KRYS_NODISCARD bool NeedsToUpdateChildren() const noexcept override
    {
      return _childrenDirty;
    }

    KRYS_NODISCARD AXRole AriaRoleAttribute() const noexcept override
    {
      return _ariaRole;
    }

    KRYS_NODISCARD bool IsFocused() const noexcept override;

    KRYS_NODISCARD bool HasClickHandler() const noexcept override;

    KRYS_NODISCARD bool IsEnabled() const noexcept override;

    KRYS_NODISCARD bool IsChecked() const noexcept override;

    KRYS_NODISCARD bool IsIndeterminate() const noexcept override;

    KRYS_NODISCARD bool IsPressed() const noexcept override;

    KRYS_NODISCARD bool IsSelected() const noexcept override;

    KRYS_NODISCARD bool IsRequired() const noexcept override;

    KRYS_NODISCARD bool IsMultiSelectable() const noexcept override;

    KRYS_NODISCARD bool SupportsExpanded() const noexcept override;

    KRYS_NODISCARD bool IsExpanded() const noexcept override;

    KRYS_NODISCARD bool CanSetFocusAttribute() const noexcept override;

    KRYS_NODISCARD bool CanSetValueAttribute() const noexcept override;

    KRYS_NODISCARD bool CanSetSelectedAttribute() const noexcept override;

    void SetSelected(bool selected) noexcept override;

    KRYS_NODISCARD bool IsMenuList() const noexcept override;

    KRYS_NODISCARD bool IsCollapsed() const noexcept override;

    bool Press() noexcept override;

    /// @brief What a menu list's options are in, or null if it isn't one.
    KRYS_NODISCARD AXPart *MenuListPopup() const noexcept;

    /// @brief Posts that the option at @p optionIndex is a menu list's active one.
    void DidUpdateActiveOption(int32 optionIndex) noexcept;

    KRYS_NODISCARD Element *ActionElement() const noexcept override;

    void SetFocused(bool focused) noexcept override;

    void Increment() noexcept override;

    void Decrement() noexcept override;

    void SetIsExpanded(bool expanded) noexcept override;

    /// @brief The nearest link at or above the object's node.
    KRYS_NODISCARD Element *AnchorElement() const noexcept;

    KRYS_NODISCARD uint32 HeadingLevel() const noexcept override;

    KRYS_NODISCARD DOMString AccessibleName() const noexcept override;

    KRYS_NODISCARD DOMString AccessibleDescription() const noexcept override;

    KRYS_NODISCARD DOMString StringValue() const noexcept override;

    KRYS_NODISCARD LayoutRect ElementRect() const noexcept override;

    /// @brief Whether its node has a box, or is drawn in an `<svg>`. An option never does: its select shows
    /// it.
    KRYS_NODISCARD bool IsRendered() const noexcept override;

    KRYS_NODISCARD bool IsOffScreen() const noexcept override;

    KRYS_NODISCARD AXObject *AccessibilityHitTest(const PointI &point) const noexcept override;

    KRYS_NODISCARD AXObject *ElementAccessibilityHitTest(const PointI &point) const noexcept override;

    /// @brief The object of the root of the SVG document this image shows, in that document's cache (made if
    /// @p create and it doesn't exist yet); null if it isn't showing an SVG image.
    KRYS_NODISCARD AXSVGObject *RemoteSVGRoot(bool create = true) const noexcept;

    using AXObject::SetValue;

    bool SetValue(DOMStringView value) noexcept override;

    /// @brief A box for an object with none of its own: at its nearest rendered ancestor's position, as wide
    /// as it and at most 10 high.
    KRYS_NODISCARD LayoutRect NonEmptyAncestorBoundingBox() const noexcept;

    /// @brief Whether the node is an `input` or `textarea` that edits text.
    KRYS_NODISCARD bool IsNativeTextControl() const noexcept;

    /// @brief Whether the element is the top of a `contenteditable` region.
    KRYS_NODISCARD bool HasContentEditableAttributeSet() const noexcept;

    KRYS_NODISCARD bool IsNonNativeTextControl() const noexcept override;

    KRYS_NODISCARD DOMString Text() const noexcept override;

    KRYS_NODISCARD VisiblePositionRange GetVisiblePositionRange() const noexcept override;

    KRYS_NODISCARD VisiblePositionRange SelectedVisiblePositionRange() const noexcept override;

    void SetSelectedVisiblePositionRange(const VisiblePositionRange &range) const noexcept override;

    KRYS_NODISCARD int32 IndexForVisiblePosition(const VisiblePosition &position) const noexcept override;

    KRYS_NODISCARD VisiblePosition VisiblePositionForIndex(int32 index) const noexcept override;

    KRYS_NODISCARD CharacterRange SelectedTextRange() const noexcept override;

    KRYS_NODISCARD DOMString SelectedText() const noexcept override;

    KRYS_NODISCARD AXObject *ObservableObject() const noexcept override;

    /// @brief Whether the element has `aria-label`, `aria-labelledby` or `title`, which give it a name.
    KRYS_NODISCARD bool HasAccNameAttribute() const noexcept;

    /// @brief Whether the element has something that makes it worth exposing even if its kind wouldn't be
    /// (an accessible name from an attribute, a `title` and so on).
    KRYS_NODISCARD bool HasAttributesRequiredForInclusion() const noexcept;

    KRYS_NODISCARD float ValueForRange() const noexcept override;

    KRYS_NODISCARD float MaxValueForRange() const noexcept override;

    KRYS_NODISCARD float MinValueForRange() const noexcept override;

    KRYS_NODISCARD DOMString ValueDescription() const noexcept override;

    KRYS_NODISCARD Maybe<AXOrientation> ExplicitOrientation() const noexcept override;

    /// @brief Whether the element is a list: `role=list` or `directory`, or a `ul`, `ol`, `dl` or `menu` with
    /// no role.
    KRYS_NODISCARD bool IsAccessibilityList() const noexcept;

    /// @brief Whether the element's children are all tree items, or groups (or presentational elements) of
    /// them, as a `tree`'s must be.
    KRYS_NODISCARD bool IsValidTree() const noexcept;

    KRYS_NODISCARD bool IsDescriptionList() const noexcept;

    KRYS_NODISCARD bool IsUnorderedList() const noexcept;

    KRYS_NODISCARD bool IsOrderedList() const noexcept;

    KRYS_NODISCARD bool IsTable() const noexcept override;

    KRYS_NODISCARD bool IsExposableTable() const noexcept override;

    KRYS_NODISCARD bool IsAriaTable() const noexcept override;

    KRYS_NODISCARD bool IsTableRow() const noexcept override;

    KRYS_NODISCARD bool IsExposedTableRow() const noexcept override;

    KRYS_NODISCARD bool IsARIAGridRow() const noexcept override;

    KRYS_NODISCARD bool IsTableCell() const noexcept override;

    KRYS_NODISCARD bool IsExposedTableCell() const noexcept override;

    KRYS_NODISCARD bool IsColumnHeader() const noexcept override;

    KRYS_NODISCARD bool IsRowHeader() const noexcept override;

    KRYS_NODISCARD AXObject *ParentTable() const noexcept override;

    KRYS_NODISCARD AXChildrenVector Rows() noexcept override;

    KRYS_NODISCARD AXChildrenVector Cells() noexcept override;

    KRYS_NODISCARD uint32 RowCount() noexcept override;

    KRYS_NODISCARD uint32 ColumnCount() noexcept override;

    KRYS_NODISCARD AXObject *CellForColumnAndRow(uint32 column, uint32 row) noexcept override;

    KRYS_NODISCARD AXChildrenVector RowHeaders() noexcept override;

    KRYS_NODISCARD int32 AxRowCount() const noexcept override;

    KRYS_NODISCARD int32 AxColumnCount() const noexcept override;

    KRYS_NODISCARD Maybe<uint32> AxRowIndex() const noexcept override;

    KRYS_NODISCARD Maybe<uint32> AxColumnIndex() const noexcept override;

    KRYS_NODISCARD DOMString AxRowIndexText() const noexcept override;

    KRYS_NODISCARD DOMString AxColumnIndexText() const noexcept override;

    KRYS_NODISCARD Pair<uint32, uint32> RowIndexRange() const noexcept override;

    KRYS_NODISCARD Pair<uint32, uint32> ColumnIndexRange() const noexcept override;

    /// @brief A cell's `colspan` (or else `aria-colspan`), clamped to 1 to 1000.
    KRYS_NODISCARD uint32 ColSpan() const noexcept;

    /// @brief A cell's `rowspan` (or else `aria-rowspan`), 0 meaning the rest of its row group.
    KRYS_NODISCARD uint32 RowSpan() const noexcept;

    /// @brief The row a cell is in, if the row is exposed.
    KRYS_NODISCARD AXNodeObject *ParentRow() const noexcept;

    /// @brief A row's table, if the table is exposed.
    KRYS_NODISCARD AXObject *ParentTableIfExposedTableRow() const noexcept;

    /// @brief Marks a table's cell slots out of date (with its children, which they're worked out with).
    void SetCellSlotsDirty() noexcept;

    /// @brief Works out again whether a table is exposed, updating its role and its cells' if it changed.
    void RecomputeIsExposableIfNecessary() noexcept;

    /// @brief Gives a row's cells their `aria-colindex`, from the row's.
    void SetAXColIndexFromRow(int32 index) noexcept;

  protected:
    AXNodeObject(AXId id, Node *node, AXObjectCache &cache) noexcept;

    /// @brief Adds the objects this one aria-owns as its last children (in aria-owns order).
    void UpdateOwnedChildrenIfNecessary() noexcept;

    KRYS_NODISCARD AXRole DetermineAccessibilityRole() noexcept override;

    void RecomputeAriaRole() noexcept override
    {
      _ariaRole = DetermineAriaRoleAttribute();
    }

    KRYS_NODISCARD bool ComputeIsIgnored() const noexcept override;

    void DetachRemoteParts(AXDetachmentType detachmentType) noexcept override;

    /// @brief Whether `pre`, `kbd` and the like map to `Inline` (in an inline box) or `TextGroup`.
    enum class TreatStyleFormatGroupAsInline : bool
    {
      No,
      Yes,
    };

    /// @brief The role the node's host language gives it (HTML-AAM's mappings), ignoring `role`.
    KRYS_NODISCARD AXRole
      DetermineAccessibilityRoleFromNode(TreatStyleFormatGroupAsInline treatStyleFormatGroupAsInline =
                                           TreatStyleFormatGroupAsInline::No) const noexcept;

    KRYS_NODISCARD AXRole RoleFromInputElement(const HTMLInputElement &input) const noexcept;

    /// @brief The role from the `role` attribute, if it names one that applies here.
    KRYS_NODISCARD virtual AXRole DetermineAriaRoleAttribute() const noexcept;

    KRYS_NODISCARD AXRole RemapAriaRoleDueToParent(AXRole role) const noexcept;

    KRYS_NODISCARD bool IsDescendantOfElementType(Span<const TagName> tagNames) const noexcept;

    KRYS_NODISCARD Maybe<AXOrientation> OrientationFromARIA() const noexcept;

    /// @brief A list's role once its children are known: WebKit's heuristic makes a list with no items, or
    /// with no visible markers outside navigation, a group.
    KRYS_NODISCARD AXRole DetermineListRoleWithCleanChildren() noexcept;

    /// @brief Whether the element is focusable but has no role of its own (`<div tabindex=0>`).
    KRYS_NODISCARD bool IsGenericFocusableElement() const noexcept;

    KRYS_NODISCARD bool IsStyleFormatGroup() const noexcept;

    /// @brief The rectangle around what its node is rendered as, from the top left of the document.
    KRYS_NODISCARD virtual RectF RenderedBounds() const noexcept;

    /// @brief Whether the element is hidden by `display: none` or `visibility: hidden`.
    KRYS_NODISCARD bool IsRenderHidden() const noexcept;

    KRYS_NODISCARD AXObjectRareData &EnsureRareData() noexcept;

    /// @brief Adds a part of that type, unless it's ignored.
    void AddPart(AXPartType type) noexcept;

    /// @brief The role of a form control that no `role` changes, or of an option.
    KRYS_NODISCARD Maybe<AXRole> NativeControlRole() const noexcept;

    /// @brief Whether it's a rendered `<input type=range>`.
    KRYS_NODISCARD bool IsNativeSlider() const noexcept;

    /// @brief Adds the parts of a form control whose user agent shadow tree isn't exposed.
    /// @return Whether it's one, and so has no other children.
    bool AddNativeControlChildren() noexcept;

    /// @brief The `<select>` whose option or option group it is.
    KRYS_NODISCARD HTMLSelectElement *SelectOfOption() const noexcept;

    /// @brief An exposed table's rows, then its columns and header container (which are ignored), working
    /// out its cell slots.
    void AddTableChildrenAndCellSlots() noexcept;

    /// @brief Whether the table is exposed: an ARIA table, or a data table rather than one for layout.
    KRYS_NODISCARD bool ComputeIsTableExposableThroughAccessibility() const noexcept
    {
      return IsAriaTable() || IsDataTable();
    }

  private:
    /// @brief Whether a `treeitem` is in a tree (one that isn't loses its role).
    bool _isValidTreeItem {false};

    KRYS_NODISCARD AXRole RoleOfRenderedNode() const noexcept;

    KRYS_NODISCARD AXRole RoleOfUnrenderedNode() const noexcept;

    KRYS_NODISCARD bool IsRenderedNodeIgnored() const noexcept;

    KRYS_NODISCARD bool IsUnrenderedNodeIgnored() const noexcept;

    /// @brief The control of the label the object is in (not the control itself), if any.
    KRYS_NODISCARD AXObject *ControlForLabelElement() const noexcept;

    /// @brief The tree the object is in, if any.
    KRYS_NODISCARD AXObject *ContainingTree() const noexcept;

    /// @brief Whether the object can be in the tree it's in: tree items, their descendants and static text.
    KRYS_NODISCARD bool IsAllowedChildOfTree() const noexcept;

    /// @brief Whether an exposed row is above the object, with no cell or table between: what's between a
    /// row and its cells is ignored.
    KRYS_NODISCARD bool IgnoredByRowAncestor() const noexcept;

    /// @brief An image's map's areas that are links.
    void AddImageMapChildren() noexcept;

    /// @brief The root of the SVG document an image shows.
    void AddRemoteSVGChildren() noexcept;

    /// @brief Updates the roles that depend on the children (a menu with no items, a list).
    void UpdateRoleAfterChildrenCreation() noexcept;

    /// @brief Adds what a `::before` or `::after` generates.
    void AddPseudoElement(PseudoElement &pseudoElement) noexcept;

    /// @brief The largest `rowspan` (https://html.spec.whatwg.org/multipage/tables.html#attr-tdth-rowspan).
    constexpr static uint32 MaxRowSpan = 65'534;

    struct NativeRange
    {
      float Value {0};
      float Minimum {0};
      float Maximum {0};
    };

    /// @brief The value and limits of a range input, `<progress>` or `<meter>`.
    KRYS_NODISCARD Maybe<NativeRange> RangeOfNativeControl() const noexcept;

    /// @brief A menu list's pop-up, or null if it hasn't been made yet.
    KRYS_NODISCARD AXPart *ExistingMenuListPopup() const noexcept;

    KRYS_NODISCARD AXObject *ParentOfOption(HTMLSelectElement &select) const noexcept;

    KRYS_NODISCARD bool IsOptionIgnored(const HTMLSelectElement &select) const noexcept;

    KRYS_NODISCARD bool IsOptionEnabled(const HTMLSelectElement &select) const noexcept;

    KRYS_NODISCARD DOMString StringValueOfOption(const HTMLSelectElement &select) const noexcept;

    KRYS_NODISCARD LayoutRect BoundsOfOption(HTMLSelectElement &select) const noexcept;

    /// @brief WebKit's heuristic for whether a table is for data (exposed) or for layout.
    KRYS_NODISCARD bool IsDataTable() const noexcept;

    KRYS_NODISCARD bool IsARIAGridCell() const noexcept;

    KRYS_NODISCARD bool IsTableHeaderCell() const noexcept;

    /// @brief The table's rare data, with its children (and so its rows, columns and cell slots) up to date.
    KRYS_NODISCARD AXObjectRareData *RareDataWithCleanTableChildren() noexcept;

    /// @brief Works out the table's cell slots and adds its caption and rows as children; returns the number
    /// of columns.
    uint32 ComputeCellSlots() noexcept;

    /// @brief Updates the roles of the table's rows and cells, which depend on whether it's exposed.
    void UpdateRowDescendantRoles() noexcept;

    void SetRowIndex(uint32 rowIndex) noexcept;

    void SetColumnIndex(uint32 columnIndex) noexcept;

    void IncrementEffectiveRowSpan() noexcept;

    void ResetEffectiveRowSpan() noexcept;

    void EnsureIndexesUpToDate() const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::AXNodeObject)
  KRYS_NODISCARD static bool IsType(const krys::web::AXObject &object) noexcept
  {
    return object.IsAccessibilityNodeObject();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
