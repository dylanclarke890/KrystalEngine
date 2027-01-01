/*
 * Copyright (C) 2004-2020 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Editing/Selection/VisibleSelection.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollBehavior.hpp"
#include "Krystal.Web/Platform/CaretAnimator.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollAlignment.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
  class MutableStyleProperties;
}

namespace krys::web::dom
{
  class Range;
}

namespace krys
{
  class Colour;
}

namespace krys::web
{
  class Document;
  class EditingStyle;
  class Element;
  class Frame;
  class GraphicsContext;
  class Node;
  class RenderBlock;
  class RenderView;

  enum class UserTriggered : bool
  {
    No,
    Yes,
  };

  enum class CaretVisibility : bool
  {
    Visible,
    Hidden,
  };

  enum class CaretVisibilitySuppressionReason : uint8
  {
    IsNotFocusedOrActive,
    TextPlaceholderIsShowing,
  };

  consteval CaretVisibilitySuppressionReason MaxEnumValue(CaretVisibilitySuppressionReason) noexcept
  {
    return CaretVisibilitySuppressionReason::TextPlaceholderIsShowing;
  }

  enum class RevealExtentOption : bool
  {
    RevealExtent,
    DoNotRevealExtent,
  };

  enum class ForceCenterScroll : bool
  {
    No,
    Yes,
  };

  struct RevealSelectionOptions
  {
    SelectionRevealMode RevealMode {SelectionRevealMode::Reveal};
    ScrollAlignment Alignment {ScrollAlignment::AlignCenterIfNeeded};
    RevealExtentOption RevealExtent {RevealExtentOption::DoNotRevealExtent};
    ScrollBehavior Behavior {ScrollBehavior::Instant};
    OnlyAllowForwardScrolling OnlyAllowForward {OnlyAllowForwardScrolling::No};
  };

  enum class FrameSelectionSetSelectionOption : uint8
  {
    FireSelectEvent,
    CloseTyping,
    ClearTypingStyle,
    SpellCorrectionTriggered,
    DoNotSetFocus,
    DictationTriggered,
    IsUserTriggered,
    RevealSelection,
    RevealSelectionUpToMainFrame,
    SmoothScroll,
    DelegateMainFrameScroll,
    RevealSelectionBounds,
    ForceCenterScroll,
    ForBindings,
    DoNotNotifyEditorClients,
    MaintainLiveRange,
    OnlyAllowForwardScrolling,
  };

  consteval FrameSelectionSetSelectionOption MaxEnumValue(FrameSelectionSetSelectionOption) noexcept
  {
    return FrameSelectionSetSelectionOption::OnlyAllowForwardScrolling;
  }

  /// @brief A caret's rect, local to the block that paints it, and whether it's shown.
  class CaretBase
  {
    KRYS_NON_COPY_MOVABLE(CaretBase);

  private:
    LayoutRect
      _caretLocalRect; // caret rect in coords local to the renderer responsible for painting the caret
    bool _caretRectNeedsUpdate {
      true}; // true if _caretLocalRect (and _absCaretBounds in FrameSelection) need to be calculated
    CaretVisibility _caretVisibility;

  public:
    /// @brief The colour of the caret in or beside @p node.
    KRYS_NODISCARD static Colour CaretColourIn(const Node &node) noexcept;

    KRYS_NODISCARD static Colour ComputeCaretColor(const css::ComputedStyle &elementStyle,
                                                   const Node *node) noexcept;

  protected:
    explicit CaretBase(CaretVisibility visibility = CaretVisibility::Hidden) noexcept;

    void InvalidateCaretRect(Node *node, bool caretRectChanged = false,
                             CaretAnimator *caretAnimator = nullptr) noexcept;

    void ClearCaretRect() noexcept;

    bool UpdateCaretRect(Document &document, const VisiblePosition &caretPosition) noexcept;

    KRYS_NODISCARD static bool ShouldRepaintCaret(const RenderView *view, bool isContentEditable) noexcept;

    void PaintCaret(const Node &node, GraphicsContext &context, const LayoutPoint &paintOffset,
                    CaretAnimator *caretAnimator) const noexcept;

    KRYS_NODISCARD const LayoutRect &LocalCaretRectWithoutUpdate() const noexcept
    {
      return _caretLocalRect;
    }

    KRYS_NODISCARD bool ShouldUpdateCaretRect() const noexcept
    {
      return _caretRectNeedsUpdate;
    }

    void SetCaretRectNeedsUpdate() noexcept
    {
      _caretRectNeedsUpdate = true;
    }

    void SetCaretVisibility(CaretVisibility visibility) noexcept
    {
      _caretVisibility = visibility;
    }

    KRYS_NODISCARD bool CaretIsVisible() const noexcept
    {
      return _caretVisibility == CaretVisibility::Visible;
    }

    KRYS_NODISCARD CaretVisibility GetCaretVisibility() const noexcept
    {
      return _caretVisibility;
    }
  };

  /// @brief The caret that shows where a drag over editable content would drop, painted as a caret is.
  // FIXME: The caret's and its editable element's rects in the root view
  // (caretRectInRootViewCoordinates, editableElementRectInRootViewCoordinates), which hosts' drop previews
  // use.
  class DragCaretController : private CaretBase
  {
    KRYS_NON_COPY_MOVABLE(DragCaretController);

  private:
    VisiblePosition _position;

  public:
    DragCaretController() noexcept;

    KRYS_NODISCARD RenderBlock *CaretRenderer() const noexcept;

    void PaintDragCaret(Frame *frame, GraphicsContext &context,
                        const LayoutPoint &paintOffset) const noexcept;

    /// @brief Where the caret shows in @p frame, if it does.
    KRYS_NODISCARD VisiblePosition ShownCaretIn(const Frame &frame) const noexcept;

    KRYS_NODISCARD bool IsContentEditable() const noexcept;

    KRYS_NODISCARD bool IsContentRichlyEditable() const noexcept;

    KRYS_NODISCARD bool HasCaret() const noexcept;

    KRYS_NODISCARD const VisiblePosition &CaretPosition() const noexcept
    {
      return _position;
    }

    void SetCaretPosition(const VisiblePosition &position) noexcept;

    void Clear() noexcept;

    void NodeWillBeRemoved(Node &node) noexcept;

  private:
    void ClearCaretPositionWithoutUpdatingStyle() noexcept;
  };

  /// @brief A document's selection: what's selected, whether the document is focused and active (which picks
  /// the selection's colours), and keeping the render tree's selection (`RenderSelection`) in step with it.
  // FIXME: The block cursor of overtype mode (paintBlockCursor), with editing commands.
  // FIXME: Frames: selecting the frame element in the parent (selectFrameElementInParentIfFullySelected),
  // selections in another frame's document.
  // FIXME: The editor's notifications (selectionWillChange, respondToChangedSelection, shouldChangeSelection
  // asking its client), with editing commands.
  class FrameSelection final : private CaretBase, public CaretAnimationClient
  {
    friend class TemporarySelectionChange;
    KRYS_NON_COPY_MOVABLE(FrameSelection);

  public:
    using SetSelectionOption = FrameSelectionSetSelectionOption;

    enum class CursorAlignOnScroll : bool
    {
      IfNeeded,
      Always,
    };

    enum class EndPointsAdjustmentMode : bool
    {
      DoNotAdjust,
      AdjustAtBidiBoundary,
    };

    enum class ShouldCloseTyping : bool
    {
      No,
      Yes,
    };

    enum class ClipToVisibleContent : bool
    {
      No,
      Yes,
    };

    enum class Alteration : bool
    {
      Move,
      Extend,
    };

    enum class VerticalDirection : bool
    {
      Up,
      Down,
    };

    enum class ShouldUpdateAppearance : bool
    {
      No,
      Yes,
    };

  private:
    enum class PositionType : uint8
    {
      Start,
      End,
      Extent,
    };

  private:
    Document *_document;
    VisibleSelection _selection;
    VisiblePosition _originalBase; // Used to store base before the adjustment at bidi boundary.
    TextGranularity _granularity {TextGranularity::CharacterGranularity};
    RefPtr<Node> _previousCaretNode; // The last node which painted the caret. Retained for clearing the
                                     // old caret when it moves.
    RefPtr<EditingStyle> _typingStyle;
    // The painted bounds of the caret in absolute coordinates
    RectI _absCaretBounds;
    UniquePtr<CaretAnimator> _caretAnimator;
    EnumSet<CaretVisibilitySuppressionReason> _caretVisibilitySuppressionReasons;
    Maybe<LayoutUnit> _xPosForVerticalArrowNavigation;
    SelectionRevealMode _selectionRevealMode {SelectionRevealMode::DoNotReveal};

    bool _caretInsidePositionFixed {false};
    bool _absCaretBoundsDirty {true};
    bool _focused {false};
    bool _alwaysAlignCursorOnScrollWhenRevealingSelection {false};
    /// @brief Whether a DOM mutation moved the selection since the editor client was last told it changed.
    bool _editorClientNotificationPending {false};
    bool _shouldShowBlockCursor {false};
    bool _pendingSelectionUpdate {false};

  public:
    explicit FrameSelection(Document *document = nullptr) noexcept;

    ~FrameSelection() noexcept override;

    KRYS_NODISCARD static constexpr EnumSet<SetSelectionOption>
      DefaultSetSelectionOptions(UserTriggered userTriggered = UserTriggered::No) noexcept
    {
      EnumSet<SetSelectionOption> options {SetSelectionOption::CloseTyping,
                                           SetSelectionOption::ClearTypingStyle};
      if (userTriggered == UserTriggered::Yes)
      {
        options.Add({SetSelectionOption::RevealSelection, SetSelectionOption::FireSelectEvent,
                     SetSelectionOption::IsUserTriggered});
      }
      return options;
    }

    KRYS_NODISCARD Element *RootEditableElementOrDocumentElement() const noexcept;

    void MoveTo(const VisiblePosition &position, UserTriggered userTriggered = UserTriggered::No,
                CursorAlignOnScroll align = CursorAlignOnScroll::IfNeeded) noexcept;

    void MoveTo(const VisiblePosition &base, const VisiblePosition &extent,
                UserTriggered userTriggered = UserTriggered::No) noexcept;

    void MoveTo(const Position &position, Affinity affinity,
                UserTriggered userTriggered = UserTriggered::No) noexcept;

    void MoveTo(const Position &base, const Position &extent, Affinity affinity,
                UserTriggered userTriggered = UserTriggered::No) noexcept;

    void MoveWithoutValidationTo(const Position &base, const Position &extent, bool selectionHasDirection,
                                 EnumSet<SetSelectionOption> options = DefaultSetSelectionOptions()) noexcept;

    KRYS_NODISCARD const VisibleSelection &Selection() const noexcept
    {
      return _selection;
    }

    void SetSelection(const VisibleSelection &selection,
                      EnumSet<SetSelectionOption> options = DefaultSetSelectionOptions(),
                      CursorAlignOnScroll align = CursorAlignOnScroll::IfNeeded,
                      TextGranularity granularity = TextGranularity::CharacterGranularity) noexcept;

    bool SetSelectedRange(const Maybe<dom::SimpleRange> &range, Affinity affinity,
                          ShouldCloseTyping closeTyping,
                          UserTriggered userTriggered = UserTriggered::No) noexcept;

    void SelectAll() noexcept;

    void Clear() noexcept;

    bool Modify(Alteration alter, SelectionDirection direction, TextGranularity granularity,
                UserTriggered userTriggered = UserTriggered::No) noexcept;

    bool Modify(Alteration alter, uint32 verticalDistance, VerticalDirection direction,
                UserTriggered userTriggered = UserTriggered::No,
                CursorAlignOnScroll align = CursorAlignOnScroll::IfNeeded) noexcept;

    void WillBeModified(Alteration alter, SelectionDirection direction) noexcept;

    void WillBeRemovedFromFrame() noexcept;

    /// @brief Brings the render tree's selection up to date, once the rendering is.
    void UpdateAppearanceAfterUpdatingRendering() noexcept;

    /// @brief Clears the render tree's selection, to be set again at the next rendering update.
    void SetNeedsSelectionUpdate() noexcept;

    /// @brief Whether @p point (in the document's coordinates) is over the selected range.
    KRYS_NODISCARD bool Contains(const LayoutPoint &point) const noexcept;

    KRYS_NODISCARD TextGranularity Granularity() const noexcept
    {
      return _granularity;
    }

    void SetStart(const VisiblePosition &position, UserTriggered trigger = UserTriggered::No) noexcept;

    void SetEnd(const VisiblePosition &position, UserTriggered trigger = UserTriggered::No) noexcept;

    void SetBase(const VisiblePosition &position, UserTriggered userTriggered = UserTriggered::No) noexcept;

    void SetBase(const Position &position, Affinity affinity,
                 UserTriggered userTriggered = UserTriggered::No) noexcept;

    void SetExtent(const VisiblePosition &position, UserTriggered userTriggered = UserTriggered::No) noexcept;

    void SetExtent(const Position &position, Affinity affinity,
                   UserTriggered userTriggered = UserTriggered::No) noexcept;

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return _selection.IsNone();
    }

    KRYS_NODISCARD bool IsCaret() const noexcept
    {
      return _selection.IsCaret();
    }

    KRYS_NODISCARD bool IsRange() const noexcept
    {
      return _selection.IsRange();
    }

    KRYS_NODISCARD bool IsCaretOrRange() const noexcept
    {
      return _selection.IsCaretOrRange();
    }

    KRYS_NODISCARD bool IsAll(EditingBoundaryCrossingRule rule =
                                EditingBoundaryCrossingRule::CannotCrossEditingBoundary) const noexcept
    {
      return _selection.IsAll(rule);
    }

    /// @brief Shows nothing if an end point is still in @p node as it's removed (the live range's pre-remove
    /// steps moved the range's out already), and clears the render tree's selection where it's in @p node.
    void NodeWillBeRemoved(Node &node) noexcept;

    void SetFocused(bool isFocused) noexcept;

    KRYS_NODISCARD bool IsFocused() const noexcept
    {
      return _focused;
    }

    KRYS_NODISCARD bool IsFocusedAndActive() const noexcept;

    /// @brief Sets the render tree's selection from the selection.
    void UpdateAppearance() noexcept;

    /// @brief Where the selection's painted highlight starts and ends: its start moved to the rightmost and
    /// its end to the leftmost of their candidates, so a highlight starting at the end of a line doesn't fill
    /// the gap after it; or nothing if it isn't a range.
    KRYS_NODISCARD Maybe<Pair<Position, Position>> PaintedRange() const noexcept;

    /// @brief Scrolls the selection (its caret, extent or bounds) into view.
    void RevealSelection(const RevealSelectionOptions &revealSelectionOptions = {}) noexcept;

    /// @brief The renderer that is responsible for painting the caret (in the selection start node).
    KRYS_NODISCARD RenderBlock *CaretRendererWithoutUpdatingLayout() const noexcept;

    /// @brief Bounds of possibly-transformed caret in absolute coordinates.
    KRYS_NODISCARD RectI AbsoluteCaretBounds(bool *insideFixed = nullptr) noexcept;

    /// @brief The style typing applies next, set by styling a caret.
    KRYS_NODISCARD EditingStyle *TypingStyle() const noexcept;

    KRYS_NODISCARD RefPtr<css::MutableStyleProperties> CopyTypingStyle() const noexcept;

    void SetTypingStyle(RefPtr<EditingStyle> style) noexcept;

    void ClearTypingStyle() noexcept;

    void SetCaretRectNeedsUpdate() noexcept
    {
      CaretBase::SetCaretRectNeedsUpdate();
    }

    void AddCaretVisibilitySuppressionReason(
      CaretVisibilitySuppressionReason reason,
      ShouldUpdateAppearance doAppearanceUpdate = ShouldUpdateAppearance::Yes) noexcept;

    void RemoveCaretVisibilitySuppressionReason(
      CaretVisibilitySuppressionReason reason,
      ShouldUpdateAppearance doAppearanceUpdate = ShouldUpdateAppearance::Yes) noexcept;

    KRYS_NODISCARD bool IsCaretVisible() const noexcept
    {
      return CaretBase::CaretIsVisible();
    }

    void PaintCaret(GraphicsContext &context, const LayoutPoint &paintOffset) noexcept;

    /// @brief Where the caret shows now, if it does: it's somewhere editable, and hasn't blinked off.
    KRYS_NODISCARD VisiblePosition ShownCaret() const noexcept;

    /// @brief Used to suspend caret blinking while the mouse is down.
    void SetCaretBlinkingSuspended(bool suspended) noexcept;

    KRYS_NODISCARD bool IsCaretBlinkingSuspended() const noexcept;

    KRYS_NODISCARD CaretAnimator &GetCaretAnimator() noexcept
    {
      return *_caretAnimator;
    }

    KRYS_NODISCARD const CaretAnimator &GetCaretAnimator() const noexcept
    {
      return *_caretAnimator;
    }

    KRYS_NODISCARD Document *GetDocument() noexcept override;

    KRYS_NODISCARD static bool ShouldChangeSelection(const VisibleSelection &newSelection) noexcept;

    KRYS_NODISCARD static bool ShouldDeleteSelection(const VisibleSelection &selection) noexcept;

    void SetSelectionByMouseIfDifferent(
      const VisibleSelection &passedNewSelection, TextGranularity granularity,
      EndPointsAdjustmentMode endpointsAdjustmentMode = EndPointsAdjustmentMode::DoNotAdjust) noexcept;

    KRYS_NODISCARD RectF
      SelectionBounds(ClipToVisibleContent clipToVisibleContent = ClipToVisibleContent::Yes) noexcept;

    void SetSelectionFromNone() noexcept;

    KRYS_NODISCARD bool ShouldShowBlockCursor() const noexcept
    {
      return _shouldShowBlockCursor;
    }

    /// @brief Empties the document's `Selection`, leaving this selection as it is.
    void DisassociateLiveRange() noexcept;

    /// @brief Shows the document's `Selection`'s range, after script set it or its boundary points: nothing,
    /// while it's outside the document.
    void UpdateFromAssociatedLiveRange() noexcept;

    /// @brief Shows the document's `Selection`'s range as it is, after the DOM's mutation algorithms moved
    /// it.
    void UpdateFromMovedLiveRange() noexcept;

    /// @brief Gives the document's `Selection` a new range for this selection, unless
    /// @p shouldMaintainLiveRange: a change the user agent made (not script) associates a new range.
    void UpdateOrDisassociateLiveRange(bool shouldMaintainLiveRange) noexcept;

    KRYS_NODISCARD bool IsInDocumentTree() const noexcept;

    KRYS_NODISCARD bool IsConnectedToDocument() const noexcept;

  private:
    void UpdateCaretVisibility(ShouldUpdateAppearance doAppearanceUpdate) noexcept;

    bool RecomputeCaretRect() noexcept;

    void InvalidateCaretRect() noexcept;

    void CaretAnimationDidUpdate(CaretAnimator &animator) noexcept override;

    KRYS_NODISCARD Node *CaretNode() noexcept override;

    KRYS_NODISCARD LayoutRect LocalCaretRect() const noexcept override
    {
      return LocalCaretRectWithoutUpdate();
    }

    void SetFocusedElementIfNeeded(EnumSet<SetSelectionOption> options) noexcept;

    void UpdateSelectionAppearanceNow() noexcept;

    void UpdateAndRevealSelection(
      ScrollBehavior scrollBehavior = ScrollBehavior::Instant,
      RevealExtentOption revealExtent = RevealExtentOption::RevealExtent,
      ForceCenterScroll forceCenterScroll = ForceCenterScroll::No,
      OnlyAllowForwardScrolling onlyAllowForwardScrolling = OnlyAllowForwardScrolling::No) noexcept;

    /// @brief Tells accessibility the selection changed.
    void NotifyAccessibilityForSelectionChange() noexcept;

    KRYS_NODISCARD text::TextDirection DirectionOfEnclosingBlock() noexcept;

    KRYS_NODISCARD text::TextDirection DirectionOfSelection() noexcept;

    KRYS_NODISCARD VisiblePosition PositionForPlatform(bool isGetStart) const noexcept;

    KRYS_NODISCARD VisiblePosition StartForPlatform() const noexcept;

    KRYS_NODISCARD VisiblePosition EndForPlatform() const noexcept;

    KRYS_NODISCARD VisiblePosition
      NextWordPositionForPlatform(const VisiblePosition &originalPosition) noexcept;

    KRYS_NODISCARD VisiblePosition ModifyExtendingRight(TextGranularity granularity,
                                                        UserTriggered userTriggered) noexcept;

    KRYS_NODISCARD VisiblePosition ModifyExtendingForward(TextGranularity granularity,
                                                          UserTriggered userTriggered) noexcept;

    KRYS_NODISCARD VisiblePosition ModifyMovingRight(TextGranularity granularity,
                                                     bool *reachedBoundary = nullptr) noexcept;

    KRYS_NODISCARD VisiblePosition ModifyMovingForward(TextGranularity granularity,
                                                       bool *reachedBoundary = nullptr) noexcept;

    KRYS_NODISCARD VisiblePosition ModifyExtendingLeft(TextGranularity granularity,
                                                       UserTriggered userTriggered) noexcept;

    KRYS_NODISCARD VisiblePosition ModifyExtendingBackward(TextGranularity granularity,
                                                           UserTriggered userTriggered) noexcept;

    KRYS_NODISCARD VisiblePosition ModifyMovingLeft(TextGranularity granularity,
                                                    bool *reachedBoundary = nullptr) noexcept;

    KRYS_NODISCARD VisiblePosition ModifyMovingBackward(TextGranularity granularity,
                                                        bool *reachedBoundary = nullptr) noexcept;

    static void AdjustSelectionExtentIfNeeded(VisiblePosition &extent, bool isForward,
                                              UserTriggered userTriggered) noexcept;

    KRYS_NODISCARD LayoutUnit LineDirectionPointForBlockDirectionNavigation(PositionType type) noexcept;

    bool DispatchSelectStart() noexcept;

    bool SetSelectionWithoutUpdatingAppearance(const VisibleSelection &newSelectionPossiblyWithoutDirection,
                                               EnumSet<SetSelectionOption> options, CursorAlignOnScroll align,
                                               TextGranularity granularity) noexcept;

    void SetNodeFlags(VisibleSelection &selection, bool value) noexcept;

    /// @brief Sets the selection to the document's `Selection`'s range without validating it, which can't be
    /// done mid-mutation, and clears the render tree's selection. False if the range isn't in the document.
    KRYS_NODISCARD bool SetSelectionFromLiveRangeWithoutValidation() noexcept;

    /// @brief Clears the render tree's selection, and schedules an update to set it again.
    void ClearRenderTreeSelection() noexcept;

    /// @brief Tells the editor client the selection changed, in a task: a DOM mutation moved it, and the
    /// client can edit (ending an input method's composition), which can't be done mid-mutation. The
    /// selection being set before then tells it instead.
    void ScheduleEditorClientNotification() noexcept;

    void FocusedOrActiveStateChanged() noexcept;
  };
}
