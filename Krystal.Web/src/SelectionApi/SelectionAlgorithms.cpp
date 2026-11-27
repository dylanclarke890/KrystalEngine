#include "Krystal.Web/SelectionApi/SelectionAlgorithms.hpp"
#include "Krystal.Web/Dom/Events/Event.hpp"
#include "Krystal.Web/Dom/Events/EventDispatcher.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Html/Elements/HTMLTextFormControlElement.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/SelectionApi/Selection.hpp"

namespace krys::web
{
  void SelectionAlgorithms::ScheduleSelectionChangeEvent(Document &document) noexcept
  {
    // Only a document shown in a frame has a selection, and so a has scheduled selectionchange event.
    auto *selection = document.GetSelection();
    // 1. If target's has scheduled selectionchange event is true, abort these steps.
    if (!selection || selection->_hasScheduledSelectionChangeEvent)
    {
      return;
    }

    // 2. Set target's has scheduled selectionchange event to true.
    selection->_hasScheduledSelectionChangeEvent = true;
    // 3. Queue a task on the user interaction task source to fire a selectionchange event on target.
    html::EventLoop::Current().QueueTask(
      html::TaskSource::UserInteraction, document,
      [weakDocument = CreateWeakPtr(&document), selection = ShareRef(*selection)]
      {
        // https://w3c.github.io/selection-api/#dfn-fire-a-selectionchange-event
        // 1. Set target's has scheduled selectionchange event to false.
        selection->_hasScheduledSelectionChangeEvent = false;
        if (RefPtr<Document> document = ShareRefPtr(weakDocument.get()))
        {
          // 3. Otherwise, if target is a document, fire an event named selectionchange, which does not bubble
          // and not cancelable, at target.
          (void)dom::EventDispatcher::FireEvent(event_names::SelectionChange, *document);
        }
      });
  }

  void SelectionAlgorithms::ScheduleSelectionChangeEvent(HTMLTextFormControlElement &textControl) noexcept
  {
    // 1. If target's has scheduled selectionchange event is true, abort these steps.
    if (textControl._hasScheduledSelectionChangeEvent)
    {
      return;
    }

    // 2. Set target's has scheduled selectionchange event to true.
    textControl._hasScheduledSelectionChangeEvent = true;
    // 3. Queue a task on the user interaction task source to fire a selectionchange event on target.
    html::EventLoop::Current().QueueTask(
      html::TaskSource::UserInteraction, textControl.NodeDocument(),
      [textControl = ShareRef(textControl)]
      {
        // https://w3c.github.io/selection-api/#dfn-fire-a-selectionchange-event
        // 1. Set target's has scheduled selectionchange event to false.
        textControl->_hasScheduledSelectionChangeEvent = false;
        // 2. If target is an element, fire an event named selectionchange, which bubbles and not cancelable,
        // at target.
        auto event = Event::Create(event_names::SelectionChange, true, false);
        (void)dom::EventDispatcher::DispatchToTarget(*event, textControl.get());
      });
  }
}
