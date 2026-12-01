#pragma once

#include "Krystal.Web.Tests/Dom/DOMTestUtils.hpp"
#include "Krystal.Web.Tests/StringTestUtils.hpp"
#include "Krystal.Web.Tests/Style/ResolverTestUtils.hpp"
#include "Krystal.Web/ClipboardApi/SystemClipboard.hpp"
#include "Krystal.Web/Dom/Events/EventListener.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Text.hpp"
#include "Krystal.Web/Dom/Ranges/SimpleRange.hpp"
#include "Krystal.Web/Editing/Commands/UndoStep.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/Editing/Markup/Markup.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Html/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Web/Input/UIEvents/KeyboardEvent.hpp"
#include "Krystal.Web/Input/UIEvents/LegacyKeyCodes.hpp"
#include "Krystal.Web/Page/Clients/EditorClient.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Platform/Events/PlatformKeyboardEvent.hpp"
#include "Krystal.Web/Platform/Pasteboard/Pasteboard.hpp"
#include "Krystal.Web/Platform/Pasteboard/PasteboardCustomData.hpp"
#include "Krystal.Web/Platform/PlatformStrategies.hpp"
#include <string>

namespace krys::web::tests
{
  /// @brief An editor client that allows selection changes and binds Shift+Right to extending the
  /// selection.
  struct TestEditorClient final : EditorClient
  {
    int32 KeyEvents {0};
    /// @brief Whether the page may paste, as its paste command and the async clipboard API ask.
    bool AllowsPaste {false};
    /// @brief Whether a script may copy and cut without a transient activation.
    bool AllowsCopyCut {false};

    KRYS_NODISCARD bool ShouldChangeSelectedRange(const Maybe<dom::SimpleRange> &,
                                                  const Maybe<dom::SimpleRange> &, Affinity,
                                                  bool) noexcept final
    {
      return true;
    }

    KRYS_NODISCARD bool CanCopyCut(web::Frame *, bool defaultValue) const noexcept final
    {
      return AllowsCopyCut || defaultValue;
    }

    KRYS_NODISCARD bool CanPaste(web::Frame *, bool defaultValue) const noexcept final
    {
      return AllowsPaste || defaultValue;
    }

    bool HandleKeyboardEvent(KeyboardEvent &event) noexcept final
    {
      ++KeyEvents;
      if (event.Type() != event_names::KeyDown || event.KeyCode() != vk::Right || !event.ShiftKey())
      {
        return false;
      }
      auto &document = Downcast<Node>(*event.Target()).NodeDocument();
      return document.GetEditor().GetCommand(u8"MoveRightAndModifySelection").Execute(&event);
    }

    void RespondToChangedContents() noexcept final
    {
    }

    int32 DiscardedCompositions {0};
    int32 CompositionUpdates {0};
    /// @brief Whether the host's input method would be on, for the focused element.
    bool InputMethodEnabled {false};

    // Abandons the composition if the selection changed for any reason but the input method's own action.
    void RespondToChangedSelection(web::Frame *frame) noexcept final
    {
      if (!frame || !frame->Document())
      {
        return;
      }
      auto &document = *frame->Document();
      auto &editor = document.GetEditor();
      if (editor.HasComposition() && !editor.IgnoreSelectionChanges() && !document.Selection().IsNone())
      {
        editor.CancelComposition();
        DiscardedComposition(document);
      }
    }

    void DiscardedComposition(const Document &) noexcept final
    {
      ++DiscardedCompositions;
    }

    void DidUpdateComposition() noexcept final
    {
      ++CompositionUpdates;
    }

    void HandleInputMethodKeydown(KeyboardEvent &event) noexcept final
    {
      auto *platformEvent = event.UnderlyingPlatformEvent();
      if (platformEvent && platformEvent->HandledByInputMethod())
      {
        event.SetDefaultHandled();
      }
    }

    void DidDispatchInputMethodKeydown(KeyboardEvent &event) noexcept final
    {
      auto *platformEvent = event.UnderlyingPlatformEvent();
      auto &editor = Downcast<Node>(*event.Target()).NodeDocument().GetEditor();
      if (const auto &underlines = platformEvent->PreeditUnderlines())
      {
        auto rangeStart = static_cast<uint32>(platformEvent->PreeditSelectionRangeStart().value_or(0));
        auto rangeLength = static_cast<uint32>(platformEvent->PreeditSelectionRangeLength().value_or(0));
        editor.SetComposition(platformEvent->Text(), *underlines, rangeStart, rangeStart + rangeLength);
      }
      else
      {
        editor.ConfirmComposition(platformEvent->Text());
      }
    }

    void SetInputMethodState(Element *element) noexcept final
    {
      InputMethodEnabled = element && element->ShouldUseInputMethod();
    }

    KRYS_NODISCARD bool SmartInsertDeleteEnabled() noexcept final
    {
      return false;
    }

    List<Ref<UndoStep>> UndoStack;
    List<Ref<UndoStep>> RedoStack;
    bool IsInRedo {false};

    void RegisterUndoStep(UndoStep &step) noexcept final
    {
      if (!IsInRedo)
      {
        RedoStack.clear();
      }
      UndoStack.push_back(ShareRef(step));
    }

    void RegisterRedoStep(UndoStep &step) noexcept final
    {
      RedoStack.push_back(ShareRef(step));
    }

    void ClearUndoRedoOperations() noexcept final
    {
      UndoStack.clear();
      RedoStack.clear();
    }

    KRYS_NODISCARD bool CanUndo() const noexcept final
    {
      return !UndoStack.empty();
    }

    KRYS_NODISCARD bool CanRedo() const noexcept final
    {
      return !RedoStack.empty();
    }

    void Undo() noexcept final
    {
      if (!CanUndo())
      {
        return;
      }
      auto step = krys::move(UndoStack.back());
      UndoStack.pop_back();
      step->Unapply();
    }

    void Redo() noexcept final
    {
      if (!CanRedo())
      {
        return;
      }
      auto step = krys::move(RedoStack.back());
      RedoStack.pop_back();
      IsInRedo = true;
      step->Reapply();
      IsInRedo = false;
    }

    /// @brief The text control notifications, in order.
    List<std::string> TextControlNotifications;

    void TextFieldDidBeginEditing(web::Element &) noexcept final
    {
      TextControlNotifications.emplace_back("begin editing");
    }

    void TextFieldDidEndEditing(web::Element &) noexcept final
    {
      TextControlNotifications.emplace_back("end editing");
    }

    void TextDidChangeInTextField(web::Element &) noexcept final
    {
      TextControlNotifications.emplace_back("field changed");
    }

    bool DoTextFieldCommandFromEvent(web::Element &, web::KeyboardEvent *) noexcept final
    {
      return false;
    }

    void TextWillBeDeletedInTextField(web::Element &) noexcept final
    {
      TextControlNotifications.emplace_back("will delete");
    }

    void TextDidChangeInTextArea(web::Element &) noexcept final
    {
      TextControlNotifications.emplace_back("area changed");
    }
  };

  /// @brief A system clipboard in memory that follows Windows' conventions, whose one item's text, markup,
  /// files and pages' custom data a test sets and reads, and which counts what's written to it.
  struct RecordingSystemClipboard final : SystemClipboard
  {
    constexpr static utf8_stringview TextName = u8"UnicodeText";
    constexpr static utf8_stringview HTMLName = u8"HTML Format";
    constexpr static utf8_stringview FilesName = u8"FileDrop";

    int32 Writes {0};
    ClipboardChangeCount Changes {0};
    utf8_string Text;
    utf8_string Markup;
    List<utf8_string> FilePaths;
    RefPtr<SharedBuffer> CustomData;
    /// @brief The representations with other names.
    List<SystemClipboardRepresentation> Others;
    /// @brief The names `RemoveRepresentations` was given.
    List<utf8_string> RemovedNames;

    KRYS_NODISCARD static Ref<SharedBuffer> BufferFromText(utf8_stringview text) noexcept
    {
      const auto *bytes = reinterpret_cast<const uint8 *>(text.data());
      return SharedBuffer::Create(Span<const uint8>(bytes, text.size()));
    }

    KRYS_NODISCARD static utf8_string TextFromBuffer(const SharedBuffer &buffer) noexcept
    {
      auto span = buffer.GetSpan();
      return utf8_string(reinterpret_cast<const char8_t *>(span.data()), span.size());
    }

    KRYS_NODISCARD ClipboardConvention Convention() const noexcept final
    {
      return ClipboardConvention::Windows;
    }

    KRYS_NODISCARD utf8_string FilesRepresentationName() const noexcept final
    {
      return utf8_string(FilesName);
    }

    KRYS_NODISCARD ClipboardChangeCount ChangeCount() noexcept final
    {
      return Changes;
    }

    KRYS_NODISCARD List<SystemClipboardItemInfo> Items() noexcept final
    {
      SystemClipboardItemInfo item;
      if (!Text.empty())
      {
        item.RepresentationNames.emplace_back(TextName);
      }
      if (!Markup.empty())
      {
        item.RepresentationNames.emplace_back(HTMLName);
      }
      if (!FilePaths.empty())
      {
        item.RepresentationNames.emplace_back(FilesName);
      }
      if (CustomData)
      {
        item.RepresentationNames.emplace_back(PasteboardCustomData::WebType());
      }
      for (auto &representation : Others)
      {
        item.RepresentationNames.push_back(representation.Name);
      }
      if (item.RepresentationNames.empty())
      {
        return {};
      }
      return {krys::move(item)};
    }

    KRYS_NODISCARD RefPtr<SharedBuffer>
      ReadRepresentation(uint32 itemIndex, utf8_stringview name,
                         Maybe<ClipboardChangeCount> changeCount) noexcept final
    {
      if (itemIndex != 0 || (changeCount && *changeCount != Changes))
      {
        return nullptr;
      }
      if (name == TextName)
      {
        return Text.empty() ? nullptr : RefPtr<SharedBuffer>(BufferFromText(Text));
      }
      if (name == HTMLName)
      {
        return Markup.empty() ? nullptr : RefPtr<SharedBuffer>(BufferFromText(Markup));
      }
      if (name == FilesName)
      {
        utf8_string paths;
        for (auto &path : FilePaths)
        {
          paths += path;
          paths.push_back(u8'\n');
        }
        return FilePaths.empty() ? nullptr : RefPtr<SharedBuffer>(BufferFromText(paths));
      }
      if (name == PasteboardCustomData::WebType())
      {
        return CustomData;
      }
      for (auto &representation : Others)
      {
        if (representation.Name == name)
        {
          return representation.Data;
        }
      }
      return nullptr;
    }

    void Write(const SystemClipboardData &data) noexcept final
    {
      Clear();
      ++Writes;
      if (data.empty())
      {
        return;
      }
      for (auto &representation : data.front().Representations)
      {
        if (representation.Name == TextName)
        {
          Text = TextFromBuffer(*representation.Data);
        }
        else if (representation.Name == HTMLName)
        {
          Markup = TextFromBuffer(*representation.Data);
        }
        else if (representation.Name == PasteboardCustomData::WebType())
        {
          CustomData = representation.Data;
        }
        else
        {
          Others.push_back(representation);
        }
      }
    }

    void Clear() noexcept final
    {
      ++Changes;
      Text.clear();
      Markup.clear();
      FilePaths.clear();
      CustomData = nullptr;
      Others.clear();
    }

    void RemoveRepresentations(Span<const utf8_string> names) noexcept final
    {
      ++Changes;
      for (auto &name : names)
      {
        RemovedNames.push_back(name);
        if (name == TextName)
        {
          Text.clear();
        }
        else if (name == HTMLName)
        {
          Markup.clear();
        }
        else if (name == FilesName)
        {
          FilePaths.clear();
        }
        std::erase_if(Others, [&](const SystemClipboardRepresentation &other) { return other.Name == name; });
      }
    }

    void SetRepresentations(Span<const SystemClipboardRepresentation> representations) noexcept final
    {
      ++Changes;
      for (auto &representation : representations)
      {
        if (representation.Name == TextName)
        {
          Text = TextFromBuffer(*representation.Data);
        }
        else if (representation.Name == HTMLName)
        {
          Markup = TextFromBuffer(*representation.Data);
        }
        else if (representation.Name == PasteboardCustomData::WebType())
        {
          CustomData = representation.Data;
        }
        else
        {
          std::erase_if(Others, [&](const SystemClipboardRepresentation &other)
                        { return other.Name == representation.Name; });
          Others.push_back(representation);
        }
      }
    }
  };

  /// @brief Counts the events of a type, cancelling them if asked.
  struct CountingListener : public EventListenerCallback
  {
    int32 Count {0};
    bool Cancel {false};
    bool LastWasTrustedClipboardEvent {false};

    void HandleEvent(Event &event) noexcept override
    {
      ++Count;
      LastWasTrustedClipboardEvent = event.IsClipboardEvent() && event.IsTrusted() && event.Bubbles()
                                     && event.Cancelable() && event.Composed();
      if (Cancel)
      {
        event.PreventDefault();
      }
    }
  };

  /// @brief A document in a page whose editor client is a `TestEditorClient`, with a system clipboard
  /// that records writes, and the Krystal.Web client given, if any.
  struct EditorFixture : style::tests::ResolverFixture
  {
    TestEditorClient *Client {nullptr};
    RecordingSystemClipboard Pasteboard;

    explicit EditorFixture(utf8_stringview markup, UniquePtr<WebClient> webClient = nullptr) noexcept
        : ResolverFixture(u8"<!DOCTYPE html><style>body{margin:0;font:10px/20px sans-serif}</style>"
                            + utf8_string(markup),
                          style::tests::WithView::No)
    {
      auto client = CreateUnique<TestEditorClient>();
      Client = client.get();
      Frame = web::Frame::Create(krys::move(webClient), krys::move(client));
      Frame->CreateView({400, 300});
      Frame->SetDocument(ShareRefPtr<web::Document>(Document.get()));
      (void)Document->UpdateLayout();
      PlatformStrategies::Singleton().SetSystemClipboard(&Pasteboard);
    }

    ~EditorFixture() noexcept
    {
      PlatformStrategies::Singleton().SetSystemClipboard(nullptr);
    }

    KRYS_NODISCARD web::Text &TextIn(DOMStringView id) noexcept
    {
      return Downcast<web::Text>(*ById(id).FirstChild());
    }

    KRYS_NODISCARD Editor &GetEditor() noexcept
    {
      return Document->GetEditor();
    }

    KRYS_NODISCARD FrameSelection &Selection() noexcept
    {
      return Document->Selection();
    }

    void Select(Node &node, uint32 start, uint32 end) noexcept
    {
      Selection().MoveTo(CreateContainerOffsetPosition(ShareRefPtr(&node), start),
                         CreateContainerOffsetPosition(ShareRefPtr(&node), end), Affinity::Downstream);
    }

    KRYS_NODISCARD HTMLBodyElement &Body() noexcept
    {
      auto *body = Document->Body().get(); // The document keeps it alive.
      return *body;
    }

    /// @brief The markup of @p element's children.
    KRYS_NODISCARD static utf8_string InnerHTML(const Node &node) noexcept
    {
      return SerializeFragment(node, SerializedNodes::SubtreesOfChildren);
    }

    KRYS_NODISCARD static dom::SimpleRange CollapsedRange(Node &node, uint64 offset) noexcept
    {
      return {{ShareRef(node), offset}, {ShareRef(node), offset}};
    }

    void SetCaret(Node &node, uint32 offset) noexcept
    {
      Selection().MoveTo(CreateContainerOffsetPosition(ShareRefPtr(&node), offset), Affinity::Downstream);
    }

    /// @brief Runs the command named @p name, as if from a key binding.
    bool Run(utf8_stringview name, utf8_stringview value = {}) noexcept
    {
      return GetEditor().GetCommand(name).Execute(value);
    }

    KRYS_NODISCARD Ref<CountingListener> Listen(utf8_stringview type) noexcept
    {
      auto listener = CreateRef<CountingListener>();
      Document->AddEventListener(DOMStringAtom(type), listener, true);
      return listener;
    }
  };

  /// @brief Calls @p function for each event of @p type in @p fixture's document, in the capture phase.
  inline void ListenWith(EditorFixture &fixture, utf8_stringview type,
                         Func<void(Event &)> &&function) noexcept
  {
    fixture.Document->AddEventListener(
      DOMStringAtom(type), Ref<EventListenerCallback>(CreateRef<FunctionListener>(krys::move(function))),
      true);
  }

  /// @brief Presses @p key (a raw key down with @p keyCode and @p modifiers) in @p fixture's frame.
  /// @return Whether the page handled the key.
  inline bool PressKey(EditorFixture &fixture, const utf8_string &key, int32 keyCode,
                       EnumSet<PlatformEvent::Modifier> modifiers = {}) noexcept
  {
    return fixture.Frame->GetEventHandler().KeyEvent(PlatformKeyboardEvent(
      PlatformEvent::Type::RawKeyDown, u8"", u8"", key, key, keyCode, false, false, false, modifiers, {}));
  }

  /// @brief The `<input>` element with id @p id in @p fixture's document.
  KRYS_NODISCARD inline HTMLInputElement &InputById(EditorFixture &fixture, utf8_stringview id) noexcept
  {
    return Downcast<HTMLInputElement>(fixture.ById(id));
  }

  /// @brief The `<option>` element with id @p id in @p fixture's document.
  KRYS_NODISCARD inline HTMLOptionElement &OptionById(EditorFixture &fixture, utf8_stringview id) noexcept
  {
    return Downcast<HTMLOptionElement>(fixture.ById(id));
  }
}
