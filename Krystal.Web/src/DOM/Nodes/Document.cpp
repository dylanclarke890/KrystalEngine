#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Core/Utils/Tags.hpp"
#include "Krystal.I18n/Locale.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/Animation/KeyframeEffect.hpp"
#include "Krystal.Web/Animation/Timelines/AnimationTimelinesController.hpp"
#include "Krystal.Web/Animation/Timelines/DocumentTimeline.hpp"
#include "Krystal.Web/Animation/WebAnimationUtilities.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionFallbackSelection.hpp"
#include "Krystal.Web/CSS/Animations/CSSAnimation.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Color/Specified/Types/KeywordColor.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/ColorScheme.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Specified/ColorScheme.hpp"
#include "Krystal.Web/CSS/Contain/ContentVisibilityDocumentState.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetList.hpp"
#include "Krystal.Web/CSS/CSSOMView/MediaQueryList.hpp"
#include "Krystal.Web/CSS/CSSOMView/MediaQueryMatcher.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/Fonts/DocumentFontLoader.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/OverflowQueries.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/InitialContainingBlockStyle.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/PseudoClassChangeInvalidation.hpp"
#include "Krystal.Web/CSS/Resolution/PostResolutionCallbacks.hpp"
#include "Krystal.Web/CSS/Resolution/ResolvedStyle.hpp"
#include "Krystal.Web/CSS/Resolution/StyleChange.hpp"
#include "Krystal.Web/CSS/Resolution/StyleRelations.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Resolution/StyleTreeResolver.hpp"
#include "Krystal.Web/CSS/Resolution/StyleUpdate.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/StyleOriginatedTimelinesController.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/SizingQueries.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Values/Parsing/ParseString.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/RandomCachingKeyMap.hpp"
#include "Krystal.Web/CSS/Viewport/Used/Zoom.hpp"
#include "Krystal.Web/DOM/Collections/HTMLCollection.hpp"
#include "Krystal.Web/DOM/Collections/LiveHTMLCollection.hpp"
#include "Krystal.Web/DOM/Collections/LiveNodeList.hpp"
#include "Krystal.Web/DOM/Collections/NodeList.hpp"
#include "Krystal.Web/DOM/Events/CustomEvent.hpp"
#include "Krystal.Web/DOM/Events/Event.hpp"
#include "Krystal.Web/DOM/Events/EventDispatcher.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Events/EventTargetAlgorithms.hpp"
#include "Krystal.Web/DOM/Events/ScopedEventQueue.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/ComposedTreeIterator.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/SubtreeRanges.hpp"
#include "Krystal.Web/DOM/Internals/NameValidation.hpp"
#include "Krystal.Web/DOM/Internals/SelectorQuery.hpp"
#include "Krystal.Web/DOM/Mixins/NonElementParentNode.hpp"
#include "Krystal.Web/DOM/Mixins/ParentNode.hpp"
#include "Krystal.Web/DOM/Nodes/Algorithms/DocumentAlgorithms.hpp"
#include "Krystal.Web/DOM/Nodes/Algorithms/NodeAlgorithms.hpp"
#include "Krystal.Web/DOM/Nodes/Algorithms/TextAlgorithms.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/CDATASection.hpp"
#include "Krystal.Web/DOM/Nodes/Comment.hpp"
#include "Krystal.Web/DOM/Nodes/DocumentFragment.hpp"
#include "Krystal.Web/DOM/Nodes/DocumentType.hpp"
#include "Krystal.Web/DOM/Nodes/DOMImplementation.hpp"
#include "Krystal.Web/DOM/Nodes/ElementFactory.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/ProcessingInstruction.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Ranges/Range.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Traversal/TreeWalker.hpp"
#include "Krystal.Web/DOM/Trees/MutationAlgorithms.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Editing/Selection/VisibleSelection.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/HTML/Canvas/CanvasRenderingContext.hpp"
#include "Krystal.Web/HTML/CustomElements/CustomElementAlgorithms.hpp"
#include "Krystal.Web/HTML/CustomElements/CustomElementReactionQueue.hpp"
#include "Krystal.Web/HTML/CustomElements/CustomElementRegistry.hpp"
#include "Krystal.Web/HTML/Documents/DOMTreeAccessors.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAnchorElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAreaElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBaseElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDialogElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLEmbedElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormControlElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFrameSetElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHeadElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHtmlElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLMetaElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLScriptElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTitleElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/HTML/Events/PageTransitionEvent.hpp"
#include "Krystal.Web/HTML/Images/LazyLoadImageObserver.hpp"
#include "Krystal.Web/HTML/Interaction/CloseWatcher/CloseWatcher.hpp"
#include "Krystal.Web/HTML/Interaction/CloseWatcher/CloseWatcherManager.hpp"
#include "Krystal.Web/HTML/Interaction/DragAndDrop/DragEvent.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/HTML/Interaction/PopoverData.hpp"
#include "Krystal.Web/HTML/Interaction/UserActionElementSet.hpp"
#include "Krystal.Web/HTML/Parser/DocumentParser.hpp"
#include "Krystal.Web/HTML/Sanitizer/SanitizerAlgorithms.hpp"
#include "Krystal.Web/HTML/Sanitizer/SetHTMLOptions.hpp"
#include "Krystal.Web/HTML/Window.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Input/Internals/MouseEventWithHitTestResults.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "Krystal.Web/Input/PointerEvents/PointerCaptureController.hpp"
#include "Krystal.Web/Input/PointerEvents/PointerEvent.hpp"
#include "Krystal.Web/Input/PointerLock/PointerLockController.hpp"
#include "Krystal.Web/Input/TouchEvents/TouchEvent.hpp"
#include "Krystal.Web/Input/UIEvents/CompositionEvent.hpp"
#include "Krystal.Web/Input/UIEvents/FocusEvent.hpp"
#include "Krystal.Web/Input/UIEvents/KeyboardEvent.hpp"
#include "Krystal.Web/Input/UIEvents/TextEvent.hpp"
#include "Krystal.Web/Input/UIEvents/UIEvent.hpp"
#include "Krystal.Web/IntersectionObserver/IntersectionObserver.hpp"
#include "Krystal.Web/Loader/Cache/CachedFontLoadRequest.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceLoader.hpp"
#include "Krystal.Web/Loader/DocumentLoader.hpp"
#include "Krystal.Web/Loader/FrameLoader.hpp"
#include "Krystal.Web/Page/Clients/EditorClient.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Page/VisualViewport.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestRequest.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderDescendantIterator.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderLayoutState.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Updating/RenderTreeBuilder.hpp"
#include "Krystal.Web/Rendering/Updating/RenderTreeUpdater.hpp"
#include "Krystal.Web/ResizeObserver/ResizeObserver.hpp"
#include "Krystal.Web/ResizeObserver/ResizeObserverEntry.hpp"
#include "Krystal.Web/SelectionApi/Selection.hpp"
#include "Krystal.Web/SVG/DocumentExtensions.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGScriptElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTitleElement.hpp"
#include "Krystal.Web/Text/EncodingRegistry.hpp"
#include "Krystal.Web/XML/XMLDocumentParser.hpp"
#include <algorithm>
#include <chrono>
#include <format>
#include <random>
#include <tuple>

namespace krys::web
{
  namespace
  {
    constexpr auto IntersectionObserversInitialUpdateDelay = std::chrono::milliseconds(2'000);

    /// @brief A random (version 4) UUID, in its string form.
    KRYS_NODISCARD DOMString CreateVersion4UUIDString() noexcept
    {
      static std::mt19937_64 generator {std::random_device {}()};
      uint64 high = generator();
      uint64 low = generator();
      // The version (4) and the variant (10xx).
      high = (high & 0xFF'FF'FF'FF'FF'FF'0F'FFull) | 0x00'00'00'00'00'00'40'00ull;
      low = (low & 0x3F'FF'FF'FF'FF'FF'FF'FFull) | 0x80'00'00'00'00'00'00'00ull;
      auto string = std::format("{:08x}-{:04x}-{:04x}-{:04x}-{:012x}", high >> 32, (high >> 16) & 0xFFFF,
                                high & 0xFFFF, low >> 48, low & 0xFF'FF'FF'FF'FF'FFull);
      return DOMString(string.begin(), string.end());
    }

    void CallbackForContainIntrinsicSize(const List<Ref<ResizeObserverEntry>> &entries,
                                         ResizeObserver &observer) noexcept
    {
      for (auto &entry : entries)
      {
        Ref<Element> target = ShareRef(entry->Target());
        if (!target->IsConnected())
        {
          observer.Unobserve(*target);
          target->ClearLastRememberedLogicalWidth();
          target->ClearLastRememberedLogicalHeight();
          continue;
        }

        auto *box = target->GetRenderBox();
        if (!box)
        {
          observer.Unobserve(*target);
          continue;
        }
        krys_debug_assert(!IsSkippedContentRoot(*box));
        krys_debug_assert(css::computed::HasAutoLengthContainIntrinsicSize(box->Style()));

        auto &contentBoxSize = entry->ContentBoxSize().front();
        if (box->Style().LogicalContainIntrinsicWidth().HasAuto())
        {
          auto adjustedWidth =
            LayoutUnit {css::used::ApplyZoom(static_cast<float>(contentBoxSize->InlineSize()), box->Style())};
          target->SetLastRememberedLogicalWidth(adjustedWidth);
        }

        if (box->Style().LogicalContainIntrinsicHeight().HasAuto())
        {
          auto adjustedHeight =
            LayoutUnit {css::used::ApplyZoom(static_cast<float>(contentBoxSize->BlockSize()), box->Style())};
          target->SetLastRememberedLogicalHeight(adjustedHeight);
        }
      }
    }
  }

  namespace
  {
    /// @brief A new event of the interface that createEvent's table gives @p interface; null if none does.
    KRYS_NODISCARD RefPtr<Event> CreateEventOfInterface(DOMStringView interface) noexcept
    {
      auto matches = [interface](DOMStringView name)
      {
        return infra::StringAlgorithms::ASCIICaseInsensitiveMatch(interface, name);
      };
      DOMStringAtom empty(u8"");

      if (matches(u8"compositionevent"))
      {
        return CreateRef<CompositionEvent>(empty);
      }
      if (matches(u8"customevent"))
      {
        // (Without script, there's no detail type to give it.)
        return CreateRef<CustomEvent<EmptyTag>>(empty);
      }
      if (matches(u8"dragevent"))
      {
        return CreateRef<DragEvent>(empty);
      }
      if (matches(u8"event") || matches(u8"events") || matches(u8"htmlevents") || matches(u8"svgevents"))
      {
        return CreateRef<Event>(empty);
      }
      if (matches(u8"focusevent"))
      {
        return CreateRef<FocusEvent>(empty);
      }
      if (matches(u8"keyboardevent"))
      {
        return CreateRef<KeyboardEvent>(empty);
      }
      if (matches(u8"mouseevent") || matches(u8"mouseevents"))
      {
        return CreateRef<MouseEvent>(empty);
      }
      if (matches(u8"textevent"))
      {
        return CreateRef<TextEvent>();
      }
      if (matches(u8"uievent") || matches(u8"uievents"))
      {
        return CreateRef<UIEvent>(empty);
      }
      if (matches(u8"touchevent"))
      {
        return CreateRef<TouchEvent>(empty);
      }
      // `devicemotionevent` and `deviceorientationevent` name interfaces that aren't exposed.
      return nullptr;
    }
  }

  namespace
  {
    // The steps parseHTML() and parseHTMLUnsafe() share: a new document with declarative shadow roots and
    // @p context's settings, into which @p html is parsed.
    KRYS_NODISCARD Ref<Document>
      ParseHTMLIntoNewDocument(Document &context, DOMStringView html,
                               Maybe<html::SanitizerConfig> &&configuration) noexcept
    {
      // Let document be a new Document, whose content type is "text/html" and origin is this's relevant
      // global object's associated Document's origin.
      // (There are no origins; the document takes the context's settings.)
      auto document = CreateRef<HTMLDocument>();
      document->SetSettings(ShareRef(context.GetSettings()));

      // Set document's allow declarative shadow roots to true.
      document->SetAllowDeclarativeShadowRoots(true);

      // Parse HTML from a string given document, html, and sanitizerConfig.
      // https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#parse-html-from-a-string
      // 1. Set document's type to "html".
      // 2. Let parser be a new HTML parser whose allow declarative shadow roots is document's allow
      //    declarative shadow roots and parser sanitizer configuration is configuration, associated with
      //    document.
      auto parser = CreateRef<html::DocumentParser>(*document);
      parser->SanitizerConfiguration(krys::move(configuration));
      // 3. Place html into the input stream for parser.
      parser->InputStream().Append(DOMString(html), IsEOF::Yes);
      // 4. Start parser and let it run until it has consumed all the characters just inserted into the input
      //    stream.
      parser->PumpTokenizer();
      return document;
    }
  }

  namespace
  {
    // The first SVG title element that is a child of the document element.
    template <typename TElement>
    KRYS_NODISCARD auto *FirstSVGTitleChild(TElement &documentElement) noexcept
    {
      using Title = match_constness_t<TElement, SVGTitleElement>;
      for (auto *child = dom::TreeTraversal::FirstElementChild(documentElement); child;
           child = dom::TreeTraversal::NextElementSibling(*child))
      {
        if (auto *svgChild = DynamicDowncast<SVGElement>(*child))
        {
          if (auto *title = DynamicDowncast<SVGTitleElement>(*svgChild))
          {
            return static_cast<Title *>(title);
          }
        }
      }
      return static_cast<Title *>(nullptr);
    }

    KRYS_NODISCARD bool IsSVGSvgElement(const Element *element) noexcept
    {
      auto *svgElement = element ? DynamicDowncast<SVGElement>(*element) : nullptr;
      return svgElement && Is<SVGSvgElement>(*svgElement);
    }
  }

  namespace
  {
    KRYS_NODISCARD HTMLBodyElement *FirstBodyElementChild(const Document &document) noexcept
    {
      auto *html = html::DOMTreeAccessors::GetHtmlElement(document);
      if (html == nullptr)
      {
        return nullptr;
      }

      auto children = dom::ChildNodeRange(*html);
      auto body = dom::FirstOfType<HTMLBodyElement>(children);
      return body == std::ranges::end(children) ? nullptr : &Downcast<HTMLBodyElement>(*body);
    }

    template <DerivedFrom<HTMLElement> T>
    KRYS_NODISCARD bool IsHTMLElementOfType(const Element &element) noexcept
    {
      auto *htmlElement = DynamicDowncast<HTMLElement>(element);
      return htmlElement && Is<T>(*htmlElement);
    }

    /// @brief The document's collection that @p cache holds, or a new one that it holds from now on.
    KRYS_NODISCARD Ref<HTMLCollection> CachedDocumentCollection(
      WeakPtr<HTMLCollection> &cache, Document &document, LiveHTMLCollectionFilterFunc &&filter,
      dom::LiveCollectionInvalidation invalidation = dom::LiveCollectionInvalidation::TreeOnly) noexcept
    {
      if (auto collection = cache.lock())
      {
        return ShareRef(*collection.get());
      }

      auto collection = CreateRef<LiveHTMLCollection>(document, krys::move(filter), invalidation);
      cache = CreateWeakPtr(collection.get());
      return collection;
    }
  }

  namespace
  {
    // The obsolete colour attributes reflect the body element's attributes when it's a body, and are empty
    // and can't be set when there's no body element or it's a frameset.
    KRYS_NODISCARD DOMString BodyColorAttribute(const Document &document, DOMStringView name) noexcept
    {
      auto *body = DynamicDowncast<HTMLBodyElement>(document.BodyOrFrameset());
      if (!body)
      {
        return {};
      }
      return body->GetAttribute(DOMStringAtom(name)).value_or(DOMString());
    }

    void SetBodyColorAttribute(Document &document, DOMStringView name, DOMString value) noexcept
    {
      if (auto *body = DynamicDowncast<HTMLBodyElement>(document.BodyOrFrameset()))
      {
        (void)body->SetAttribute(DOMStringAtom(name), krys::move(value));
      }
    }
  }

  namespace
  {
    KRYS_NODISCARD Element *FindNearestCommonComposedAncestor(Element *elementA, Element *elementB) noexcept
    {
      if (!elementA || !elementB)
      {
        return nullptr;
      }

      if (elementA == elementB)
      {
        return elementA;
      }

      HashSet<Element *> ancestorChain;
      for (auto *element = elementA; element; element = element->ParentElementInComposedTree())
      {
        ancestorChain.insert(element);
      }

      for (auto *element = elementB; element; element = element->ParentElementInComposedTree())
      {
        if (ancestorChain.contains(element))
        {
          return element;
        }
      }
      return nullptr;
    }

    KRYS_NODISCARD bool HasShadowRootParent(const Element &element) noexcept
    {
      return Is<ShadowRoot>(element.ParentNode());
    }

    KRYS_NODISCARD bool HasRenderer(const Element &element) noexcept
    {
      return element.Renderer();
    }
  }

  namespace
  {
    /// @see https://html.spec.whatwg.org/multipage/popover.html#target-popover
    KRYS_NODISCARD RefPtr<HTMLElement> TargetPopover(HTMLElement &element) noexcept
    {
      auto *control = DynamicDowncast<HTMLFormControlElement>(element);
      // 1. If node is not a button element, then return node's popover target element.
      auto *button = DynamicDowncast<HTMLButtonElement>(element);
      if (!button)
      {
        return control ? control->PopoverTargetElement() : nullptr;
      }
      // 2. If node is disabled, then return null.
      if (button->IsDisabledFormControl())
      {
        return nullptr;
      }
      // 3. Let target be the result of running node's get the commandfor-associated element.
      // 4. If target is null, then return node's popover target element.
      RefPtr<Element> target = button->CommandForElement();
      if (!target)
      {
        return button->PopoverTargetElement();
      }
      // 5. If node has a form owner:
      if (button->Form())
      {
        // 5a. If element is a submit button, then return null.
        // 5b. If element's type attribute is in the Reset Button state, then return null.
        // 5c. If element's type attribute is in the Auto state, then return null.
        // (A button with a command or commandfor attribute and no valid type is in the Auto state, which
        // behaves as the Button state.)
        if (button->IsSubmitButton() || button->Type() == u8"reset"
            || !text::IsASCIICaselessEqual(
              DOMStringView(button->GetAttribute(u8"type").value_or(DOMString())), u8"button"))
        {
          return nullptr;
        }
      }
      // 6. Let command be node's command attribute.
      // 7. If command is not in the Toggle Popover, Hide Popover, or Show Popover states, then return null.
      auto command = button->GetCommandType();
      if (command != dom::CommandType::TogglePopover && command != dom::CommandType::HidePopover
          && command != dom::CommandType::ShowPopover)
      {
        return nullptr;
      }
      // 8. If target's popover attribute is in the No Popover state, then return null.
      auto *popover = DynamicDowncast<HTMLElement>(*target);
      if (!popover || popover->GetPopoverState() == html::PopoverState::None)
      {
        return nullptr;
      }
      // 9. Return target.
      return ShareRefPtr(popover);
    }
  }

  namespace
  {
    void CollectHighlightRangesFromRegister(List<WeakPtr<css::HighlightRange>> &highlightRanges,
                                            const HighlightRegistry &highlightRegistry) noexcept
    {
      for (auto &[name, highlight] : highlightRegistry.Map())
      {
        for (auto &highlightRange : highlight->HighlightRanges())
        {
          // FIXME: Only the live ranges that changed (Range::didChangeForHighlight), once ranges track it.
          if (!highlightRange->StartPosition().IsNull() && !highlightRange->EndPosition().IsNull()
              && !highlightRange->Range().IsLiveRange())
          {
            continue;
          }

          auto simpleRange = dom::CreateSimpleRange(highlightRange->Range());
          if (&simpleRange.StartContainer().TreeScope() != &simpleRange.EndContainer().TreeScope())
          {
            continue;
          }
          highlightRanges.push_back(CreateWeakPtr(highlightRange.get()));
        }
      }
    }
  }

  namespace
  {
    KRYS_NODISCARD RenderElement *RootForSkippedLayout(RenderElement &rootCandidate) noexcept
    {
      auto skippedSubtreeRoot = [&](auto &skippedRootOrSkippedContent) -> RenderElement *
      {
        if (auto *renderBox = DynamicDowncast<RenderBox>(skippedRootOrSkippedContent);
            renderBox && IsSkippedContentRoot(*renderBox))
        {
          return renderBox;
        }
        for (auto *ancestor = skippedRootOrSkippedContent.ContainingBlock(); ancestor;
             ancestor = ancestor->ContainingBlock())
        {
          if (IsSkippedContentRoot(*ancestor))
          {
            return ancestor;
          }
        }
        return &skippedRootOrSkippedContent.View();
      };
      return skippedSubtreeRoot(rootCandidate);
    }
  }

  namespace
  {
    /// @brief The editing command @p commandName names for script in @p document; none when the document
    /// isn't its frame's.
    KRYS_NODISCARD Editor::Command DOMCommand(Document &document, DOMStringView commandName,
                                              bool userInterface = false) noexcept
    {
      (void)document.UpdateStyleIfNeeded();
      auto *frame = document.Frame();
      if (!frame || frame->Document() != &document)
      {
        return {};
      }
      return document.GetEditor().GetCommand(
        commandName, userInterface ? EditorCommandSource::DOMWithUserInterface : EditorCommandSource::DOM);
    }

    KRYS_NODISCARD Exception NotHTMLDocument(utf8_stringview method) noexcept
    {
      return Exception {ExceptionCode::InvalidStateError,
                        utf8_string(method) + u8" is only supported on HTML documents."};
    }
  }

  static void ProcessColorSchemeString(DOMStringView colorScheme,
                                       const Func<void(DOMStringView key)> &callback) noexcept
  {
    size_t length = colorScheme.size();
    for (size_t i = 0; i < length;)
    {
      // The next keyword's start, after whitespace.
      while (i < length && text::IsASCIIWhitespace(colorScheme[i]))
      {
        ++i;
      }
      size_t keyBegin = i;

      // Its end, at whitespace.
      while (i < length && !text::IsASCIIWhitespace(colorScheme[i]))
      {
        ++i;
      }
      size_t keyEnd = i;

      if (keyBegin == keyEnd)
      {
        continue;
      }

      callback(colorScheme.substr(keyBegin, keyEnd - keyBegin));
    }
  }

  namespace
  {
    // https://drafts.csswg.org/cssom-view/#potentially-scrollable
    KRYS_NODISCARD bool IsBodyPotentiallyScrollable(Document &document, HTMLBodyElement &body) noexcept
    {
      // An element is potentially scrollable if all of the following conditions are true:
      // - The element has an associated CSS layout box.
      // - The element is not the HTML body element, or it is and the root element's used value of the
      //   overflow-x or overflow-y properties is not visible.
      // - The element's used value of the overflow-x or overflow-y properties is not visible.
      //
      // The computed values serve: once the root's overflow isn't visible, the body's doesn't propagate to
      // the viewport, so its computed value is its used one.
      auto documentElement = document.DocumentElement();
      if (!body.BoxStyle() || !documentElement)
      {
        return false;
      }
      auto *documentElementStyle = documentElement->ComputedStyle(null);
      if (!documentElementStyle || css::computed::IsOverflowVisible(*documentElementStyle))
      {
        return false;
      }
      auto *bodyStyle = body.ComputedStyle(null);
      return bodyStyle && !css::computed::IsOverflowVisible(*bodyStyle);
    }

    KRYS_NODISCARD float ZoomForClient(const css::ComputedStyle &style) noexcept
    {
      return style.UsedZoom();
    }
  }

  Document::Document(dom::DocumentFlags flags) noexcept : Document()
  {
    _documentFlags.Add(flags);

    // An HTML document is a text/html one, however it's made.
    if (_documentFlags.contains(dom::DocumentFlag::IsHTMLDocument))
    {
      _contentType = u8"text/html";
    }
  }

  Document::~Document() noexcept
  {
    ClearAXObjectCache();

    if (_intersectionObserverData)
    {
      for (const auto &observer : _intersectionObserverData->Observers)
      {
        if (observer)
        {
          observer->RootDestroyed();
        }
      }
      _intersectionObserverData->Observers.clear();
      // A document can be an observer's root, but is never observed.
      krys_debug_assert(_intersectionObserverData->Registrations.empty());
    }

    if (_styleSheetList)
    {
      _styleSheetList->Detach();
    }
    if (_mediaQueryMatcher)
    {
      _mediaQueryMatcher->DocumentDestroyed();
    }
    if (_fontLoader)
    {
      _fontLoader->StopLoadingAndClearFonts();
    }
    if (_fontSelector)
    {
      _fontSelector->UnregisterForInvalidationCallbacks(*this);
      static_cast<css::CSSFontSelector &>(*_fontSelector).ClearFonts();
    }
    if (_timelinesController)
    {
      _timelinesController->DetachFromDocument();
    }
  }

  Document::Document() noexcept
      : ContainerNode(*this, dom::NodeType::DOCUMENT_NODE, dom::NodeFlag::IsContainerNode),
        DocumentOrShadowRoot(static_cast<ContainerNode &>(*this)), _url(net::AboutBlankUrl()), _baseUrl(_url),
        _settings(ShareRef(Settings::Default())),
        _userActionElements(CreateUnique<html::UserActionElementSet>()),
        _styleRecalcTimer([this] { std::ignore = ShareRef(*this)->UpdateStyleIfNeeded(); }),
        _intersectionObserversInitialUpdateTimer(
          [this] { ScheduleRenderingUpdate({RenderingUpdateStep::IntersectionObservations}); })
  {
    // Set this's origin to the origin of current global object's associated Document. (Skipped: documents
    // have no origin.)
    _nodeFlags.Add(dom::NodeFlag::IsConnected);
    _treeScopeStyle = CreateUnique<css::TreeScopeStyle>(*this);
    _selection = CreateUnique<FrameSelection>(this);
    _editor = CreateUnique<web::Editor>(*this);
  }

  ExceptionOr<Ref<Event>> Document::CreateEvent(DOMStringView interface) noexcept
  {
    // 1. Let constructor be null.
    // 2. If interface is an ASCII case-insensitive match for any of the strings in the first column in the
    //    following table, then set constructor to the interface in the second column on the same row as the
    //    matching string.
    // 4. If the interface indicated by constructor is not exposed on the relevant global object of this, then
    //    throw a "NotSupportedError" DOMException. (The table leaves out the interfaces that aren't.)
    // 5. Let event be the result of creating an event given constructor.
    RefPtr<Event> event = CreateEventOfInterface(interface);

    // 3. If constructor is null, then throw a "NotSupportedError" DOMException.
    if (!event)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    // 6. Initialize event's type attribute to the empty string.
    event->_type = u8"";
    event->_bubbles = false;
    event->_cancellable = false;
    event->_composed = false;

    // 7. Initialize event's timeStamp attribute to the result of calling current high resolution time with
    //    this's relevant global object. (The event's constructor records its creation time.)

    // 8. Initialize event's isTrusted attribute to false.
    event->_isTrusted = false;

    // 9. Unset event's initialized flag.
    event->_initialized = false;

    // 10. Return event.
    return ShareRef(*event);
  }

  Ref<NodeIterator> Document::CreateNodeIterator(Node &root, WhatToShow whatToShow,
                                                 RefPtr<NodeFilter> &&filter) noexcept
  {
    // 1. Let iterator be a new NodeIterator object.
    // 2. Set iterator's root to root.
    // 3. Set iterator's reference to (root, true).
    // 4. Set iterator's whatToShow to whatToShow.
    // 5. Set iterator's filter to filter.
    // 6. Return iterator.
    return AdoptRef(*new NodeIterator(root, whatToShow, krys::move(filter)));
  }

  Ref<TreeWalker> Document::CreateTreeWalker(Node &root, WhatToShow whatToShow,
                                             RefPtr<NodeFilter> &&filter) noexcept
  {
    // 1. Let walker be a new TreeWalker object.
    // 2. Set walker's root and walker's current to root.
    // 3. Set walker's whatToShow to whatToShow.
    // 4. Set walker's filter to filter.
    // 5. Return walker.
    return AdoptRef(*new TreeWalker(root, whatToShow, krys::move(filter)));
  }

#pragma region Document

  dom::DOMImplementation &Document::Implementation() noexcept
  {
    if (_implementation == nullptr)
    {
      _implementation = UniquePtr<dom::DOMImplementation>(new dom::DOMImplementation(*this));
    }

    return *_implementation;
  }

  DOMString Document::Url() const noexcept
  {
    return _url.String();
  }

  void Document::SetUrl(net::Url url) noexcept
  {
    net::Url newUrl = url.IsEmpty() ? net::AboutBlankUrl() : krys::move(url);

    if (newUrl == _url)
    {
      return;
    }

    // 1. Set document's URL to url.
    _url = krys::move(newUrl);

    // 2. Respond to base URL changes given document.
    UpdateBaseUrl();
  }

  const net::Url &Document::FallbackBaseUrl() const noexcept
  {
    // 1. If document's URL matches about:blank or matches about:srcdoc, and document's about base URL is
    //    non-null, then return document's about base URL. (Skipped: documents have no about base URL.)
    // 2. Return document's URL.
    return _url;
  }

  net::Url Document::CompleteUrl(utf8_stringview url) const noexcept
  {
    // 1. Let encoding be UTF-8.
    // 2. If environment is a Document object, then set encoding to environment's character encoding.
    // 3. Otherwise, if environment's relevant global object is a Window object, set encoding to environment's
    //    relevant global object's associated Document's character encoding.
    // Documents are always UTF-8, which the URL parser always uses.
    // 4. Let baseURL be environment's base URL, if environment is a Document object; otherwise environment's
    //    API base URL.
    // 5. Return the result of applying the URL parser to url, with baseURL and encoding.
    return CompleteUrl(url, _baseUrl);
  }

  net::Url Document::CompleteUrl(utf8_stringview url, const net::Url &baseUrl) noexcept
  {
    return net::Url(baseUrl, url);
  }

  DOMString Document::DocumentURI() const noexcept
  {
    return Url();
  }

  DOMString Document::CompatMode() const noexcept
  {
    return _quirksMode == dom::QuirksMode::Quirks ? u8"BackCompat" : u8"CSS1Compat";
  }

  DOMString Document::CharacterSet() const noexcept
  {
    return DOMString(Encoding().Name());
  }

  DOMString Document::Charset() const noexcept
  {
    return CharacterSet();
  }

  DOMString Document::InputEncoding() const noexcept
  {
    return CharacterSet();
  }

  DOMString Document::ContentType() const noexcept
  {
    return _contentType;
  }

  RefPtr<DocumentType> Document::DocType() noexcept
  {
    auto children = dom::ChildNodeRange(*this);
    auto it = dom::FirstOfType<DocumentType>(children);
    return it == std::ranges::end(children) ? nullptr : ShareRefPtr(Downcast<DocumentType>(&*it));
  }

  RefPtr<const DocumentType> Document::DocType() const noexcept
  {
    auto children = dom::ConstChildNodeRange(*this);
    auto it = dom::FirstOfType<DocumentType>(children);
    return it == std::ranges::end(children) ? nullptr : ShareRefPtr(Downcast<DocumentType>(&*it));
  }

  RefPtr<Element> Document::DocumentElement() noexcept
  {
    return FirstElementChild();
  }

  RefPtr<const Element> Document::DocumentElement() const noexcept
  {
    return FirstElementChild();
  }

  Ref<HTMLCollection> Document::GetElementsByTagName(DOMStringAtom qualifiedName) noexcept
  {
    return dom::NodeAlgorithms::GetElementsByTagName(*this, krys::move(qualifiedName));
  }

  Ref<HTMLCollection> Document::GetElementsByTagNameNS(DOMStringAtom namespaceUri,
                                                       DOMStringAtom localName) noexcept
  {
    return dom::NodeAlgorithms::GetElementsByTagNameNS(*this, krys::move(namespaceUri),
                                                       krys::move(localName));
  }

  Ref<HTMLCollection> Document::GetElementsByClassName(DOMStringAtom classNames) noexcept
  {
    return dom::NodeAlgorithms::GetElementsByClassName(*this, krys::move(classNames));
  }

  ExceptionOr<Ref<Element>>
    Document::CreateElement(DOMStringAtom localName,
                            const dom::ElementCreationOptionsOrString &options) noexcept
  {
    // 1. If localName is not a valid element local name, then throw an "InvalidCharacterError" DOMException.
    if (!dom::NameValidation::IsValidElementLocalName(localName.View()))
    {
      return Exception {ExceptionCode::InvalidCharacterError};
    }

    // 2. If this is an HTML document, then set localName to localName in ASCII lowercase.
    if (Is<HTMLDocument>(*this))
    {
      localName = localName.ToASCIILower();
    }

    // 3. Let registry and is be the result of flattening element creation options given options and this.
    auto creationOptions = dom::DocumentAlgorithms::FlattenElementCreationOptions(options, *this);
    if (creationOptions.HasException())
    {
      return creationOptions.ReleaseException();
    }

    // 4. Let namespace be the HTML namespace, if this is an HTML document or this's content type is
    //    "application/xhtml+xml"; otherwise null.
    DOMStringAtom namespaceURI = null;
    if (Is<HTMLDocument>(*this) || IsXHTMLDocument())
    {
      namespaceURI = infra::namespaces::HTML;
    }

    // 5. Return the result of creating an element given this, localName, namespace, null, is, true, and
    // registry.
    return dom::ElementFactory::Create(*this, {namespaceURI, null, localName}, creationOptions.Value().Is,
                                       true, creationOptions.Value().CustomElementRegistry);
  }

  ExceptionOr<Ref<Element>>
    Document::CreateElementNS(DOMStringAtom namespaceUri, DOMStringAtom qualifiedName,
                              const dom::ElementCreationOptionsOrString &options) noexcept
  {
    return dom::DocumentAlgorithms::InternalCreateElementNS(*this, krys::move(namespaceUri),
                                                            krys::move(qualifiedName), options);
  }

  Ref<DocumentFragment> Document::CreateDocumentFragment() noexcept
  {
    return CreateRef<DocumentFragment>(*this);
  }

  Ref<Text> Document::CreateTextNode(DOMString data) noexcept
  {
    return CreateRef<Text>(*this, krys::move(data));
  }

  ExceptionOr<Ref<CDATASection>> Document::CreateCDATASection(DOMString data) noexcept
  {
    // 1. If this is an HTML document, then throw a "NotSupportedError" DOMException.
    if (Is<HTMLDocument>(*this))
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    // 2. If data contains the string "]]>", then throw an "InvalidCharacterError" DOMException.
    if (data.contains(u8"]]>"))
    {
      return Exception {ExceptionCode::InvalidCharacterError};
    }

    // 3. Return the result of creating a CDATA section node given this and data.
    return CreateRef<CDATASection>(*this, krys::move(data));
  }

  Ref<Comment> Document::CreateComment(DOMString data) noexcept
  {
    return CreateRef<Comment>(*this, krys::move(data));
  }

  ExceptionOr<Ref<ProcessingInstruction>> Document::CreateProcessingInstruction(DOMString target,
                                                                                DOMString data) noexcept
  {
    return ProcessingInstruction::Create(*this, krys::move(target), krys::move(data));
  }

  ExceptionOr<Ref<Node>> Document::ImportNode(Node &node,
                                              const dom::BoolOrImportNodeOptions &options) noexcept
  {
    html::CEReactionsScope ceReactions;
    // 1. If node is a document or shadow root, then throw a "NotSupportedError" DOMException.
    if (Is<Document>(node) || Is<ShadowRoot>(node))
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    // 2. Let subtree be false.
    bool subtree = false;

    // 3. Let registry be null.
    html::CustomElementRegistry *registry = nullptr;

    // 4. If options is a boolean, then set subtree to options.
    if (std::holds_alternative<bool>(options))
    {
      subtree = std::get<bool>(options);
    }
    // 5. Otherwise:
    else
    {
      // 5a. Set subtree to the negation of options["selfOnly"].
      auto &dict = std::get<dom::ImportNodeOptions>(options);
      subtree = !dict.SelfOnly;

      // 5b. If options["customElementRegistry"] exists, then set registry to it.
      registry = dict.CustomElementRegistry;

      // 5c. If registry's is scoped is false and registry is not this's custom element registry, then throw a
      //     "NotSupportedError" DOMException.
      if (registry != nullptr && !registry->IsScoped() && registry != CustomElementRegistry())
      {
        return Exception {ExceptionCode::NotSupportedError};
      }
    }

    // 6. If registry is null, then set registry to the result of looking up a custom element registry given
    // this.
    if (registry == nullptr)
    {
      registry = CustomElementRegistry();
    }

    // 7. Return the result of cloning a node given node with document set to this, subtree set to subtree,
    //    and fallbackRegistry set to registry.
    return dom::NodeAlgorithms::CloneNode(node, this, subtree, nullptr, registry);
  }

  ExceptionOr<Ref<Node>> Document::AdoptNode(Node &node) noexcept
  {
    html::CEReactionsScope ceReactions;
    // 1. If node is a document, then throw a "NotSupportedError" DOMException.
    if (Is<Document>(node))
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    // 2. If node is a shadow root, then throw a "HierarchyRequestError" DOMException.
    if (Is<ShadowRoot>(node))
    {
      return Exception {ExceptionCode::HierarchyRequestError};
    }

    // 3. Adopt node into this.
    // (Removing node from its parent may drop its last reference.)
    Ref protectedNode = ShareRef(node);
    if (auto adoptResult = dom::DocumentAlgorithms::AdoptNode(node, *this); adoptResult.HasException())
    {
      return adoptResult.ReleaseException();
    }

    // 4. Return node.
    return protectedNode;
  }

  // NOTE: VS says this method can be made const but it's lying, Attr constructor needs a non-const Document
  // reference and we can't make it const without breaking that.
  ExceptionOr<Ref<Attr>> Document::CreateAttribute(DOMStringAtom localName) noexcept
  {
    // 1. If localName is not a valid attribute local name, then throw an "InvalidCharacterError"
    // DOMException.
    if (!dom::NameValidation::IsValidAttributeLocalName(localName.View()))
    {
      return Exception {ExceptionCode::InvalidCharacterError};
    }

    // 2. If this is an HTML document, then set localName to localName in ASCII lowercase.
    if (Is<HTMLDocument>(*this))
    {
      localName = localName.ToASCIILower();
    }

    // 3. Return the result of creating an attribute given this and localName.
    QualifiedName qualifiedName {null, null, localName};
    return AdoptRef<Attr>(*new Attr(*this, qualifiedName));
  }

  ExceptionOr<Ref<Attr>> Document::CreateAttributeNS(DOMStringAtom namespaceUri,
                                                     DOMStringAtom qualifiedName) noexcept
  {
    // 1. Let (namespace, prefix, localName) be the result of validating and extracting namespace and
    //    qualifiedName given "attribute".
    auto nameResult = dom::NameValidation::ValidateAndExtract(
      krys::move(namespaceUri), krys::move(qualifiedName), dom::ValidateAndExtractContext::Attribute);
    if (nameResult.HasException())
    {
      return nameResult.ReleaseException();
    }

    // 2. Return the result of creating an attribute given this, localName, namespace, and prefix.
    return AdoptRef<Attr>(*new Attr(*this, *nameResult));
  }

  Ref<dom::Range> Document::CreateRange() noexcept
  {
    // Return a new Range object with (this, 0) as its start and end.
    return CreateRef<dom::Range>(dom::BoundaryPoint {ShareRef(*this), 0uz},
                                 dom::BoundaryPoint {ShareRef(*this), 0uz});
  }

#pragma endregion

#pragma region Document (CSSOM View extensions)

  RefPtr<Element> Document::ScrollingElement() noexcept
  {
    // https://drafts.csswg.org/cssom-view/#dom-document-scrollingelement
    // The scrollingElement attribute, on getting, must run these steps:
    // 1. If the Document is in quirks mode, follow these substeps:
    if (InQuirksMode())
    {
      // 1. If the HTML body element exists, and it is not potentially scrollable, return the
      // HTML body element and abort these steps.
      if (auto firstBody = Body(); firstBody && !IsBodyPotentiallyScrollable(*this, *firstBody))
      {
        return firstBody;
      }

      // 2. Return null and abort these steps.
      return nullptr;
    }

    // 2. If there is a root element, return the root element and abort these steps.
    // 3. Return null.
    return DocumentElement();
  }

#pragma endregion

#pragma region Document (HTML extensions)

  ExceptionOr<Ref<Document>> Document::ParseHTMLUnsafe(Document &context, DOMStringView markup,
                                                       html::ParseHTMLUnsafeOptions options) noexcept
  {
    // 1. Let (compliantHTML, compliantOptions) be the result of invoking the get trusted type compliant input
    //    algorithm with the current global object, html, options, and "Document parseHTMLUnsafe".
    // (There are no Trusted Types.)
    // 2. Let document be a new Document, whose content type is "text/html" and origin is this's relevant
    //    global object's associated Document's origin.
    // 3. Set document's allow declarative shadow roots to true.
    // (ParseHTMLIntoNewDocument, below.)
    // 4. Let sanitizerConfig be the result of getting a sanitizer config from options given compliantOptions
    //    and false.
    auto sanitizerConfig = html::SanitizerAlgorithms::GetSanitizerConfigFromOptions(
      options.Sanitizer ? &*options.Sanitizer : nullptr, false);
    if (sanitizerConfig.HasException())
    {
      return sanitizerConfig.ReleaseException();
    }

    // 5. Parse HTML from a string given document, compliantHTML, and sanitizerConfig.
    // 6. Return document.
    return ParseHTMLIntoNewDocument(context, markup, sanitizerConfig.ReleaseValue());
  }

  // https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-parsehtmlunsafe
  ExceptionOr<Ref<Document>> Document::ParseHTMLUnsafe(Document &context, DOMStringView markup) noexcept
  {
    return ParseHTMLUnsafe(context, markup, {});
  }

  ExceptionOr<Ref<Document>> Document::ParseHTML(Document &context, DOMStringView html,
                                                 const html::SetHTMLOptions &options) noexcept
  {
    // 1. Let document be a new Document, whose content type is "text/html" and origin is this's relevant
    //    global object's associated Document's origin.
    // 2. Set document's allow declarative shadow roots to true.
    // (ParseHTMLIntoNewDocument, below.)
    // 3. Let sanitizerConfig be the result of getting a sanitizer config from options given options and true.
    auto sanitizerConfig = html::SanitizerAlgorithms::GetSanitizerConfigFromOptions(&options.Sanitizer, true);
    if (sanitizerConfig.HasException())
    {
      return sanitizerConfig.ReleaseException();
    }

    // 4. Assert: sanitizerConfig is non-null.
    krys_debug_assert(sanitizerConfig.Value().has_value());

    // 5. Parse HTML from a string given document, html, and sanitizerConfig.
    // 6. Return document.
    return ParseHTMLIntoNewDocument(context, html, sanitizerConfig.ReleaseValue());
  }

  // https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-parsehtml
  ExceptionOr<Ref<Document>> Document::ParseHTML(Document &context, DOMStringView html) noexcept
  {
    return ParseHTML(context, html, {});
  }

  DOMString Document::LastModified() const noexcept
  {
    // The response's Last-Modified header (for a file, the host gives its modification time) is the source's
    // last modification. When the last modification date and time aren't known, the attribute returns the
    // current date and time.
    auto lastModified =
      _lastModified.value_or(std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()));
    auto text = std::format("{:%m/%d/%Y %H:%M:%S}", std::chrono::current_zone()->to_local(lastModified));
    return DOMString(DOMStringView(reinterpret_cast<const char8 *>(text.data()), text.size()));
  }

  DOMString Document::Title() const noexcept
  {
    auto documentElement = DocumentElement();
    if (IsSVGSvgElement(documentElement.get()))
    {
      // If the document element is an SVG svg element, then let value be the child text content of the first
      // SVG title element that is a child of the document element.
      auto *title = FirstSVGTitleChild(*documentElement);
      if (!title)
      {
        return {};
      }

      return infra::StringAlgorithms::StripAndCollapseASCIIWhitespace(
        dom::TextAlgorithms::ChildTextContent(*title));
    }

    auto title = html::DOMTreeAccessors::GetTitleElement(*this);
    if (title == nullptr)
    {
      return {};
    }

    return infra::StringAlgorithms::StripAndCollapseASCIIWhitespace(
      dom::TextAlgorithms::ChildTextContent(*title));
  }

  ExceptionOr<void> Document::Title(DOMString value) noexcept
  {
    html::CEReactionsScope ceReactions;
    auto documentElement = DocumentElement();
    if (IsSVGSvgElement(documentElement.get()))
    {
      // If there is an SVG title element that is a child of the document element, let element be the first
      // such element. Otherwise:
      RefPtr<Element> title = ShareRefPtr(FirstSVGTitleChild(*documentElement));
      if (!title)
      {
        // Let element be the result of creating an element given the document element's node document,
        // "title", and the SVG namespace. Insert element as the first child of the document element.
        title = dom::ElementFactory::Create(*this, {infra::namespaces::SVG, null, u8"title"});

        if (auto insert =
              dom::MutationAlgorithms::PreInsert(*title, *documentElement, documentElement->FirstChild());
            insert.HasException())
        {
          return insert.ReleaseException();
        }
      }

      // String replace all with the given value within element.
      if (auto replace = dom::NodeAlgorithms::StringReplaceAll(krys::move(value), *title);
          replace.HasException())
      {
        return replace.ReleaseException();
      }
    }
    // If the document element is in the HTML namespace:
    else if (documentElement && documentElement->NamespaceURI() == infra::namespaces::HTML)
    {
      RefPtr<HTMLHeadElement> head = Head();
      RefPtr<Element> element = ShareRefPtr(html::DOMTreeAccessors::GetTitleElement(*this));

      // 1. If the title element is null and the head element is null, then return.
      if (head == nullptr && element == nullptr)
      {
        return {};
      }

      // 2. If the title element is non-null, let element be the title element.
      // 3. Otherwise:
      if (element == nullptr)
      {
        // 3a. Let element be the result of creating an element given the document element's node document,
        //     "title", and the HTML namespace.
        element = dom::ElementFactory::Create(*this, {infra::namespaces::HTML, null, u8"title"});

        // 3b. Append element to the head element.
        if (auto append = dom::MutationAlgorithms::Append(*element, *head); append.HasException())
        {
          return append.ReleaseException();
        }
      }

      // 4. String replace all with the given value within element.
      if (auto replace = dom::NodeAlgorithms::StringReplaceAll(krys::move(value), *element);
          replace.HasException())
      {
        return replace.ReleaseException();
      }
    }
    // Otherwise: Do nothing.

    return {};
  }

  DOMString Document::Dir() const noexcept
  {
    auto html = html::DOMTreeAccessors::GetHtmlElement(*this);
    if (html == nullptr)
    {
      return {};
    }

    return html->Dir();
  }

  void Document::Dir(DOMString value) noexcept
  {
    html::CEReactionsScope ceReactions;
    auto html = html::DOMTreeAccessors::GetHtmlElement(*this);
    if (html == nullptr)
    {
      return;
    }

    html->Dir(krys::move(value));
  }

  RefPtr<HTMLBodyElement> Document::Body() noexcept
  {
    return ShareRefPtr(FirstBodyElementChild(*this));
  }

  RefPtr<const HTMLBodyElement> Document::Body() const noexcept
  {
    return ShareRefPtr(FirstBodyElementChild(*this));
  }

  ExceptionOr<void> Document::SetBodyOrFrameset(HTMLElement &body) noexcept
  {
    html::CEReactionsScope ceReactions;

    // 1. If the new value is not a body or frameset element, then throw a "HierarchyRequestError"
    //    DOMException.
    if (!Is<HTMLBodyElement>(body) && !Is<HTMLFrameSetElement>(body))
    {
      return ExceptionCode::HierarchyRequestError;
    }

    // 2. Otherwise, if the new value is the same as the body element, return.
    RefPtr<HTMLElement> currentBody = ShareRefPtr(BodyOrFrameset());
    if (currentBody == &body)
    {
      return {};
    }

    // 3. Otherwise, if the body element is not null, then replace the body element with the new value within
    //    the body element's parent and return.
    if (currentBody != nullptr)
    {
      if (auto replace = dom::MutationAlgorithms::Replace(*currentBody, body, *currentBody->ParentNode());
          replace.HasException())
      {
        return replace.ReleaseException();
      }
      return {};
    }

    // 4. Otherwise, if there is no document element, throw a "HierarchyRequestError" DOMException.
    auto documentElement = DocumentElement();
    if (documentElement == nullptr)
    {
      return ExceptionCode::HierarchyRequestError;
    }

    // 5. Otherwise, the body element is null, but there's a document element. Append the new value to the
    //    document element.
    if (auto append = dom::MutationAlgorithms::Append(body, *documentElement); append.HasException())
    {
      return append.ReleaseException();
    }
    return {};
  }

  HTMLElement *Document::BodyOrFrameset() const noexcept
  {
    return html::DOMTreeAccessors::GetBodyElement(*this);
  }

  RefPtr<HTMLHeadElement> Document::Head() noexcept
  {
    return ShareRefPtr(html::DOMTreeAccessors::GetHeadElement(*this));
  }

  RefPtr<const HTMLHeadElement> Document::Head() const noexcept
  {
    return ShareRefPtr(html::DOMTreeAccessors::GetHeadElement(*this));
  }

  Ref<HTMLCollection> Document::Images() noexcept
  {
    return CachedDocumentCollection(_images, *this, [](const Element &element)
                                    { return IsHTMLElementOfType<HTMLImageElement>(element); });
  }

  Ref<HTMLCollection> Document::Embeds() noexcept
  {
    return CachedDocumentCollection(_embeds, *this, [](const Element &element)
                                    { return IsHTMLElementOfType<HTMLEmbedElement>(element); });
  }

  Ref<HTMLCollection> Document::Plugins() noexcept
  {
    return Embeds();
  }

  Ref<HTMLCollection> Document::Links() noexcept
  {
    return CachedDocumentCollection(
      _links, *this,
      [](const Element &element)
      {
        return (IsHTMLElementOfType<HTMLAnchorElement>(element)
                || IsHTMLElementOfType<HTMLAreaElement>(element))
               && element.HasAttribute(u8"href");
      },
      dom::LiveCollectionInvalidation::Href);
  }

  Ref<HTMLCollection> Document::Forms() noexcept
  {
    return CachedDocumentCollection(_forms, *this, [](const Element &element)
                                    { return IsHTMLElementOfType<HTMLFormElement>(element); });
  }

  Ref<HTMLCollection> Document::Scripts() noexcept
  {
    return CachedDocumentCollection(_scripts, *this, [](const Element &element)
                                    { return IsHTMLElementOfType<HTMLScriptElement>(element); });
  }

  Ref<NodeList> Document::GetElementsByName(DOMStringView elementName) noexcept
  {
    return CreateRef<LiveNodeList>(
      *this,
      [name = DOMString(elementName)](const Node &node)
      {
        auto *element = DynamicDowncast<HTMLElement>(node);
        return element && element->GetAttribute(u8"name") == name;
      },
      dom::LiveCollectionInvalidation::Name);
  }

  web::Window *Document::DefaultView() const noexcept
  {
    // If this's browsing context is null, then return null; otherwise its WindowProxy.
    return Frame() ? _domWindow.get() : nullptr;
  }

  bool Document::HasFocus() const noexcept
  {
    return html::FocusAlgorithms::HasFocusSteps(*this);
  }

  DOMString Document::DesignMode() const noexcept
  {
    return InDesignMode() ? u8"on" : u8"off";
  }

  void Document::DesignMode(DOMStringView value) noexcept
  {
    html::CEReactionsScope ceReactions;

    // 1. Let value be the given value, converted to ASCII lowercase.
    auto lowered = text::ToASCIILower(value);

    // 2. If value is "on" and this's design mode enabled is false:
    if (lowered == u8"on" && !_designModeEnabled)
    {
      // 2.1. Set this's design mode enabled to true.
      _designModeEnabled = true;
      ScheduleFullStyleRebuild();
      if (auto *cache = ExistingAXObjectCache())
      {
        cache->HandlePageEditabilityChanged();
      }

      // NOTE: only a document in a frame has a selection and a focused area.
      if (Frame())
      {
        // 2.2. Reset this's active range's start and end boundary points to be at the start of this.
        // NOTE: that's a caret at the first place one can go, which needs the document's boxes.
        (void)UpdateLayout();
        Selection().SetSelection(
          VisibleSelection(FirstPositionInOrBeforeNode(this), VisibleSelection::DefaultAffinity));

        // 2.3. Run the focusing steps for this's document element, if non-null.
        if (auto documentElement = DocumentElement())
        {
          html::FocusAlgorithms::FocusingSteps(*documentElement);
        }
      }
    }

    // 3. If value is "off", then set this's design mode enabled to false.
    if (lowered == u8"off" && _designModeEnabled)
    {
      _designModeEnabled = false;
      ScheduleFullStyleRebuild();
      if (auto *cache = ExistingAXObjectCache())
      {
        cache->HandlePageEditabilityChanged();
      }
    }
  }

  ExceptionOr<bool> Document::ExecCommand(DOMStringView commandId, bool showUI, DOMStringView value) noexcept
  {
    html::CEReactionsScope ceReactions;

    if (!IsHTMLDocument() && !IsXHTMLDocument()) KRYS_UNLIKELY
    {
      return NotHTMLDocument(u8"execCommand");
    }

    // As in Chrome, a command doesn't run from within another (a listener for the events the first fires):
    // that is how attack code nests them.
    if (_isRunningExecCommand)
    {
      return false;
    }
    _isRunningExecCommand = true;

    struct ResetRunning
    {
      bool &Running;

      ~ResetRunning() noexcept
      {
        Running = false;
      }
    } resetRunning {_isRunningExecCommand};

    // The events the command fires (mutation and input events) are dispatched once it's done, as script they
    // run could change the tree under it.
    dom::EventQueueScope eventQueueScope;
    Ref protectedThis = ShareRef(*this);
    return DOMCommand(*this, commandId, showUI).Execute(value);
  }

  ExceptionOr<bool> Document::QueryCommandEnabled(DOMStringView commandId) noexcept
  {
    if (!IsHTMLDocument() && !IsXHTMLDocument()) KRYS_UNLIKELY
    {
      return NotHTMLDocument(u8"queryCommandEnabled");
    }
    return DOMCommand(*this, commandId).IsEnabled();
  }

  ExceptionOr<bool> Document::QueryCommandIndeterm(DOMStringView commandId) noexcept
  {
    if (!IsHTMLDocument() && !IsXHTMLDocument()) KRYS_UNLIKELY
    {
      return NotHTMLDocument(u8"queryCommandIndeterm");
    }
    return DOMCommand(*this, commandId).State() == TriState::Indeterminate;
  }

  ExceptionOr<bool> Document::QueryCommandState(DOMStringView commandId) noexcept
  {
    if (!IsHTMLDocument() && !IsXHTMLDocument()) KRYS_UNLIKELY
    {
      return NotHTMLDocument(u8"queryCommandState");
    }
    return DOMCommand(*this, commandId).State() == TriState::True;
  }

  ExceptionOr<bool> Document::QueryCommandSupported(DOMStringView commandId) noexcept
  {
    if (!IsHTMLDocument() && !IsXHTMLDocument()) KRYS_UNLIKELY
    {
      return NotHTMLDocument(u8"queryCommandSupported");
    }
    return DOMCommand(*this, commandId).IsSupported();
  }

  ExceptionOr<DOMString> Document::QueryCommandValue(DOMStringView commandId) noexcept
  {
    if (!IsHTMLDocument() && !IsXHTMLDocument()) KRYS_UNLIKELY
    {
      return NotHTMLDocument(u8"queryCommandValue");
    }
    return DOMCommand(*this, commandId).Value();
  }

  html::DocumentVisibilityState Document::VisibilityState() const noexcept
  {
    // The visibility of the document is inherited from the visibility of the page. If there is no page
    // associated with the document, we will assume that the page is hidden, as specified by the spec.
    auto *frame = Frame();
    if (!frame || _visibilityHiddenDueToDismissal)
    {
      return html::DocumentVisibilityState::Hidden;
    }
    return frame->VisibilityState();
  }

  DOMString Document::FgColor() const noexcept
  {
    return BodyColorAttribute(*this, u8"text");
  }

  void Document::FgColor(DOMString value) noexcept
  {
    SetBodyColorAttribute(*this, u8"text", krys::move(value));
  }

  DOMString Document::LinkColor() const noexcept
  {
    return BodyColorAttribute(*this, u8"link");
  }

  void Document::LinkColor(DOMString value) noexcept
  {
    SetBodyColorAttribute(*this, u8"link", krys::move(value));
  }

  Colour Document::LinkColor(const css::ComputedStyle &style) const noexcept
  {
    if (_linkColor.IsValid())
    {
      return _linkColor;
    }
    return css::specified::ColorFromKeyword(css::KeywordId::WebkitLink, StyleColorOptions(&style));
  }

  DOMString Document::VlinkColor() const noexcept
  {
    return BodyColorAttribute(*this, u8"vlink");
  }

  void Document::VlinkColor(DOMString value) noexcept
  {
    SetBodyColorAttribute(*this, u8"vlink", krys::move(value));
  }

  DOMString Document::AlinkColor() const noexcept
  {
    return BodyColorAttribute(*this, u8"alink");
  }

  void Document::AlinkColor(DOMString value) noexcept
  {
    SetBodyColorAttribute(*this, u8"alink", krys::move(value));
  }

  DOMString Document::BgColor() const noexcept
  {
    return BodyColorAttribute(*this, u8"bgcolor");
  }

  void Document::BgColor(DOMString value) noexcept
  {
    SetBodyColorAttribute(*this, u8"bgcolor", krys::move(value));
  }

  Ref<HTMLCollection> Document::Anchors() noexcept
  {
    return CachedDocumentCollection(
      _anchors, *this, [](const Element &element)
      { return IsHTMLElementOfType<HTMLAnchorElement>(element) && element.HasAttribute(u8"name"); },
      dom::LiveCollectionInvalidation::Name);
  }

  Ref<HTMLCollection> Document::Applets() noexcept
  {
    return CachedDocumentCollection(_applets, *this, [](const Element &) { return false; });
  }

#pragma endregion

#pragma region Document (Pointer Lock extensions)

  void Document::ExitPointerLock() noexcept
  {
    RefPtr<web::Frame> frame = ShareRefPtr(Frame());
    if (!frame)
    {
      return;
    }
    if (auto *target = frame->GetPointerLockController().GetElement())
    {
      if (&target->NodeDocument() != this)
      {
        return;
      }
    }
    frame->GetPointerLockController().RequestPointerUnlock();
  }

#pragma endregion

#pragma region Document (Selection API extensions)

  web::Selection *Document::GetSelection() noexcept
  {
    if (!Frame())
    {
      return nullptr;
    }

    if (!_domSelection)
    {
      _domSelection = CreateRef<web::Selection>(*this);
    }

    return _domSelection.get();
  }

#pragma endregion

#pragma region Document (Web Animations extensions)

  DocumentTimeline &Document::Timeline() noexcept
  {
    if (!_timeline)
    {
      _timeline = DocumentTimeline::Create(*this);
    }
    return *_timeline;
  }

#pragma endregion

#pragma region NonElementParentNode Mixin

  RefPtr<Element> Document::GetElementById(DOMStringView elementId) noexcept
  {
    return dom::mixins::NonElementParentNode::GetElementById(*this, elementId);
  }

  RefPtr<const Element> Document::GetElementById(DOMStringView elementId) const noexcept
  {
    return dom::mixins::NonElementParentNode::GetElementById(*this, elementId);
  }

#pragma endregion

#pragma region DocumentOrShadowRoot Mixin (CSSOM extensions)

  StyleSheetList &Document::StyleSheets() noexcept
  {
    if (!_styleSheetList)
    {
      _styleSheetList = StyleSheetList::Create(*this);
    }
    return *_styleSheetList;
  }

#pragma endregion

#pragma region DocumentOrShadowRoot Mixin (Web Animations extensions)

  List<RefPtr<WebAnimation>> Document::GetAnimations() noexcept
  {
    return MatchingAnimations([](Element &target) -> bool
                              { return !dom::TreeTraversal::ContainingShadowRoot(target); });
  }

#pragma endregion

#pragma region ParentNode Mixin

  Ref<HTMLCollection> Document::Children() noexcept
  {
    return EnsureNodeRareData().Children(*this);
  }

  RefPtr<const Element> Document::FirstElementChild() const noexcept
  {
    return dom::mixins::ParentNode::FirstElementChild(*this);
  }

  RefPtr<Element> Document::FirstElementChild() noexcept
  {
    return dom::mixins::ParentNode::FirstElementChild(*this);
  }

  RefPtr<const Element> Document::LastElementChild() const noexcept
  {
    return dom::mixins::ParentNode::LastElementChild(*this);
  }

  RefPtr<Element> Document::LastElementChild() noexcept
  {
    return dom::mixins::ParentNode::LastElementChild(*this);
  }

  size_t Document::ChildElementCount() const noexcept
  {
    return dom::mixins::ParentNode::ChildElementCount(*this);
  }

  ExceptionOr<void> Document::Prepend(const List<dom::NodeOrString> &nodes) noexcept
  {
    html::CEReactionsScope ceReactions;
    return dom::mixins::ParentNode::Prepend(*this, nodes);
  }

  ExceptionOr<void> Document::Append(const List<dom::NodeOrString> &nodes) noexcept
  {
    html::CEReactionsScope ceReactions;
    return dom::mixins::ParentNode::Append(*this, nodes);
  }

  ExceptionOr<void> Document::ReplaceChildren(const List<dom::NodeOrString> &nodes) noexcept
  {
    html::CEReactionsScope ceReactions;
    return dom::mixins::ParentNode::ReplaceChildren(*this, nodes);
  }

  ExceptionOr<void> Document::MoveBefore(Node &node, Node *refChild) noexcept
  {
    html::CEReactionsScope ceReactions;
    return dom::mixins::ParentNode::MoveBefore(*this, node, refChild);
  }

  ExceptionOr<RefPtr<Element>> Document::QuerySelector(DOMStringView selectors) noexcept
  {
    return dom::mixins::ParentNode::QuerySelector(*this, selectors);
  }

  ExceptionOr<Ref<NodeList>> Document::QuerySelectorAll(DOMStringView selectors) noexcept
  {
    return dom::mixins::ParentNode::QuerySelectorAll(*this, selectors);
  }

#pragma endregion

#pragma region AnimationFrameProvider Mixin

  int32 Document::RequestAnimationFrame(FrameRequestCallback &&callback) noexcept
  {
    if (!_animationFrameCallbacks)
    {
      _animationFrameCallbacks = CreateUnique<html::AnimationFrameCallbacks>(*this);

      // The page may have suspended its animation frame callbacks before the controller was made.
      if (!Frame() || Frame()->ScriptedAnimationsSuspended())
      {
        _animationFrameCallbacks->Suspend();
      }
    }
    return _animationFrameCallbacks->RegisterCallback(krys::move(callback));
  }

  void Document::CancelAnimationFrame(int32 id) noexcept
  {
    if (_animationFrameCallbacks)
    {
      _animationFrameCallbacks->CancelCallback(id);
    }
  }

#pragma endregion

#pragma region CSS (CSS Custom Highlight API extensions)

  HighlightRegistry &Document::GetHighlightRegistry() noexcept
  {
    if (!_highlightRegistry)
    {
      _highlightRegistry = HighlightRegistry::Create(*this);
    }
    return *_highlightRegistry;
  }

#pragma endregion

#pragma region User Action State

  const DOMString &Document::OriginIdentifierForPasteboard() const noexcept
  {
    if (_uniqueIdentifier.empty())
    {
      _uniqueIdentifier = u8"null:" + CreateVersion4UUIDString();
    }
    return _uniqueIdentifier;
  }

  void Document::UpdateHoverActiveState(const HitTestRequest &request, Element *innerElement,
                                        CaptureChange captureElementChanged) noexcept
  {
    krys_debug_assert(!request.ReadOnly());

    List<RefPtr<Element>> elementsToClearActive;
    List<RefPtr<Element>> elementsToSetActive;
    List<RefPtr<Element>> elementsToClearHover;
    List<RefPtr<Element>> elementsToSetHover;

    RefPtr<Element> innerElementInDocument = ShareRefPtr(innerElement);
    if (innerElementInDocument && &innerElementInDocument->NodeDocument() != this)
    {
      innerElementInDocument = nullptr;
    }

    RefPtr<Element> oldActiveElement = _activeElement;
    if (oldActiveElement && !request.Active())
    {
      // The button was released: the active chain is cleared.
      for (RefPtr<Element> currentElement = oldActiveElement; currentElement;
           currentElement = ShareRefPtr(currentElement->ParentElementInComposedTree()))
      {
        elementsToClearActive.push_back(currentElement);
        _userActionElements->SetInActiveChain(*currentElement, false);
      }
      _activeElement = nullptr;
    }
    else
    {
      RefPtr<Element> newActiveElement = innerElementInDocument;
      if (!oldActiveElement && newActiveElement && request.Active() && !request.TouchMove())
      {
        // The button went down: the chain above the element becomes active, and stays fixed while it's held.
        for (auto *element = newActiveElement->BoxStyle() ? newActiveElement.get() : nullptr; element;
             element = element->ParentElementInComposedTree())
        {
          // What's `display: contents` has no box to press.
          if (element->BoxStyle())
          {
            _userActionElements->SetInActiveChain(*element, true);
          }
        }

        _activeElement = newActiveElement;
      }
    }
    // Only the press that made the chain sets :active; it holds until the release.
    bool allowActiveChanges = !oldActiveElement && _activeElement;

    // A move with the button held only changes :hover and :active within the active chain, unless the capture
    // changed.
    bool mustBeInActiveChain =
      request.Active() && request.Move() && captureElementChanged == CaptureChange::No;

    RefPtr<Element> oldHoveredElement = krys::move(_hoveredElement);

    // A lifted touch hovers nothing, so the whole hover chain is cleared.
    if (request.TouchRelease())
    {
      innerElementInDocument = nullptr;
    }

    // The hovered element is the nearest rendered one, from the target up.
    RefPtr<Element> newHoveredElement = innerElementInDocument;
    while (newHoveredElement && !newHoveredElement->BoxStyle())
    {
      newHoveredElement = ShareRefPtr(newHoveredElement->ParentElementInComposedTree());
    }

    _hoveredElement = newHoveredElement;

    auto *commonAncestor =
      FindNearestCommonComposedAncestor(oldHoveredElement.get(), newHoveredElement.get());

    if (oldHoveredElement != newHoveredElement)
    {
      for (auto *element = oldHoveredElement.get(); element; element = element->ParentElementInComposedTree())
      {
        if (element == commonAncestor)
        {
          break;
        }
        if (mustBeInActiveChain && !element->IsInActiveChain())
        {
          continue;
        }
        elementsToClearHover.push_back(ShareRefPtr(element));
      }
    }

    bool sawCommonAncestor = false;
    for (auto *element = newHoveredElement.get(); element; element = element->ParentElementInComposedTree())
    {
      if (mustBeInActiveChain && !element->IsInActiveChain())
      {
        continue;
      }
      if (allowActiveChanges)
      {
        elementsToSetActive.push_back(ShareRefPtr(element));
      }
      if (element == commonAncestor)
      {
        sawCommonAncestor = true;
      }
      if (!sawCommonAncestor)
      {
        elementsToSetHover.push_back(ShareRefPtr(element));
      }
    }

    auto changeState =
      [](List<RefPtr<Element>> &elements, css::SelectorPseudoClass pseudoClass, bool value, auto &&setter)
    {
      if (elements.empty())
      {
        return;
      }

      css::PseudoClassChangeInvalidation styleInvalidation {*elements.back(), pseudoClass, value,
                                                            css::InvalidationScope::Descendants};

      // Style is resolved per tree scope, so each shadow tree's descendants are invalidated separately.
      List<UniquePtr<css::PseudoClassChangeInvalidation>> shadowDescendantStyleInvalidations;
      for (auto &element : elements)
      {
        if (HasShadowRootParent(*element))
        {
          shadowDescendantStyleInvalidations.push_back(CreateUnique<css::PseudoClassChangeInvalidation>(
            *element, pseudoClass, value, css::InvalidationScope::Descendants));
        }
      }

      for (auto &element : elements)
      {
        setter(*element);
      }
    };

    changeState(elementsToClearActive, css::SelectorPseudoClass::Active, false, [](Element &element)
                { element.SetActive(false, css::InvalidationScope::SelfChildrenAndSiblings); });
    changeState(elementsToSetActive, css::SelectorPseudoClass::Active, true, [](Element &element)
                { element.SetActive(true, css::InvalidationScope::SelfChildrenAndSiblings); });
    changeState(elementsToClearHover, css::SelectorPseudoClass::Hover, false, [&request](Element &element)
                { element.SetHovered(false, css::InvalidationScope::SelfChildrenAndSiblings, request); });
    changeState(elementsToSetHover, css::SelectorPseudoClass::Hover, true, [&request](Element &element)
                { element.SetHovered(true, css::InvalidationScope::SelfChildrenAndSiblings, request); });
  }

  MouseEventWithHitTestResults Document::PrepareMouseEvent(const HitTestRequest &request,
                                                           const PointD &documentPoint,
                                                           const PlatformMouseEvent &event) noexcept
  {
    if (!HasLivingRenderTree())
    {
      return MouseEventWithHitTestResults(event, HitTestResult(LayoutPoint()));
    }

    HitTestResult result {LayoutPoint(documentPoint)};
    HitTest(request, result);

    auto captureElementChanged = CaptureChange::No;
    if (!request.ReadOnly())
    {
      RefPtr<Element> targetElement = ShareRefPtr(result.TargetElement());
      if (auto *frame = Frame())
      {
        // Pending pointer capture is processed before the event is dispatched.
        // https://w3c.github.io/pointerevents/#process-pending-pointer-capture
        auto &pointerCaptureController = frame->GetPointerCaptureController();
        RefPtr<Element> previousCaptureElement =
          ShareRefPtr(pointerCaptureController.PointerCaptureElement(this, event.PointerId()));
        pointerCaptureController.ProcessPendingPointerCapture(event.PointerId());
        RefPtr<Element> captureElement =
          ShareRefPtr(pointerCaptureController.PointerCaptureElement(this, event.PointerId()));
        // A change of capture lets hover and active move off the chain frozen when the button went down.
        if (previousCaptureElement != captureElement)
        {
          captureElementChanged = CaptureChange::Yes;
        }
        // A captured pointer's events target the capture element, not what's under the pointer.
        if (captureElement)
        {
          targetElement = krys::move(captureElement);
        }
      }
      UpdateHoverActiveState(request, targetElement.get(), captureElementChanged);
    }

    return MouseEventWithHitTestResults(event, result);
  }

  void Document::HoveredElementDidDetach(Element &element) noexcept
  {
    if (!_hoveredElement || &element != _hoveredElement.get())
    {
      return;
    }

    _hoveredElement = ShareRefPtr(element.ParentElement());
    while (_hoveredElement && !HasRenderer(*_hoveredElement))
    {
      _hoveredElement = ShareRefPtr(_hoveredElement->ParentElement());
    }
    if (auto *frame = Frame())
    {
      frame->GetEventHandler().ScheduleHoverStateUpdate();
    }
  }

  void Document::NodeWillBeRemoved(Node &node) noexcept
  {
    if (auto *view = View())
    {
      // While it can be one.
      view->ChooseScrollAnchors();
    }

    // If the focused area of the document is removed, the viewport becomes the focused area. This doesn't run
    // the focusing or focus update steps, so no events are fired.
    // https://html.spec.whatwg.org/multipage/infrastructure.html#html-element-removing-steps
    if (_focusedElement && dom::TreeQueries::IsShadowIncludingInclusiveAncestor(node, *_focusedElement))
    {
      // Clearing the focus while the element is still in the tree also clears its ancestors' focus within.
      RefPtr<Element> focusedElement = std::exchange(_focusedElement, nullptr);
      focusedElement->SetFocus(false);

      ScheduleContentRelevancyUpdate(css::ContentRelevancy::Focused);

      if (auto *editorClient = GetEditor().Client())
      {
        editorClient->SetInputMethodState(nullptr);
      }
    }

    // A removed sequential focus navigation starting point moves to where the node was, so navigation
    // continues from there: after its previous sibling, or at the start of its parent.
    // The specification doesn't say what happens; this follows other engines.
    if (_sequentialFocusNavigationStartingPoint
        && dom::TreeQueries::IsShadowIncludingInclusiveAncestor(node,
                                                                *_sequentialFocusNavigationStartingPoint))
    {
      if (auto *previousSibling = node.PreviousSibling())
      {
        _sequentialFocusNavigationStartingPoint = ShareRefPtr(previousSibling);
        _sequentialFocusNavigationStartingPointPosition =
          html::SequentialFocusNavigationStartingPointPosition::After;
      }
      else if (auto *parent = node.ParentNode(); parent && parent != this)
      {
        _sequentialFocusNavigationStartingPoint = ShareRefPtr<Node>(parent);
        _sequentialFocusNavigationStartingPointPosition =
          html::SequentialFocusNavigationStartingPointPosition::Inside;
      }
      else
      {
        _sequentialFocusNavigationStartingPoint = nullptr;
      }
    }

    // The removed subtree's renderers go after it's removed, so the hovered element and the active chain move
    // to the nearest ancestor outside it with a renderer now (upstream: as its renderers are torn down,
    // before the removal).
    auto moveOutOfRemovedSubtree = [&](RefPtr<Element> &element)
    {
      if (!element || !dom::TreeQueries::IsShadowIncludingInclusiveAncestor(node, *element))
      {
        return;
      }
      element = ShareRefPtr(node.ParentElement());
      while (element && !HasRenderer(*element))
      {
        element = ShareRefPtr(element->ParentElement());
      }
    };
    const auto *hoveredElement = _hoveredElement.get();
    moveOutOfRemovedSubtree(_hoveredElement);
    moveOutOfRemovedSubtree(_activeElement);

    if (auto *frame = Frame())
    {
      if (_hoveredElement.get() != hoveredElement)
      {
        frame->GetEventHandler().ScheduleHoverStateUpdate();
      }
      frame->GetEventHandler().NodeWillBeRemoved(node);
      _selection->NodeWillBeRemoved(node);
      frame->GetDragCaretController().NodeWillBeRemoved(node);
    }
  }

  void Document::ElementInActiveChainDidDetach(Element &element) noexcept
  {
    if (!_activeElement || &element != _activeElement.get())
    {
      return;
    }

    _activeElement = ShareRefPtr(element.ParentElement());
    while (_activeElement && !HasRenderer(*_activeElement))
    {
      _activeElement = ShareRefPtr(_activeElement->ParentElement());
    }
  }

  void Document::SetFocusedAndActive(bool flag) noexcept
  {
    if (_isFocusedAndActive == flag)
    {
      return;
    }
    _isFocusedAndActive = flag;

    _selection->SetFocused(flag);

    // `:focus`, `:focus-visible` and `:focus-within` check whether the document is focused and active, so the
    // elements they may match restyle.
    _userActionElements->ForEachFocusedOrFocusWithinElement([](Element &element)
                                                            { element.InvalidateStyleForSubtree(); });
  }

#pragma endregion

#pragma region Scrolling

  void Document::AddPendingScrollEventTarget(ContainerNode &originalTarget,
                                             dom::ScrollEventType eventType) noexcept
  {
    Ref<ContainerNode> target = [&]() -> Ref<ContainerNode>
    {
      if (auto *element = DynamicDowncast<HTMLElement>(originalTarget);
          element && element->IsTextControlInnerTextElement())
      {
        if (auto *shadowHost = dom::TreeTraversal::ShadowHost(*element))
        {
          return ShareRef<ContainerNode>(*shadowHost);
        }
      }
      return ShareRef(originalTarget);
    }();

    auto found =
      std::ranges::find_if(_pendingScrollEventTargets, [&](const auto &pair)
                           { return pair.first.get() == target.get() && pair.second == eventType; });
    if (found != _pendingScrollEventTargets.end())
    {
      return;
    }

    if (_pendingScrollEventTargets.empty())
    {
      ScheduleRenderingUpdate({RenderingUpdateStep::Scroll});
    }

    _pendingScrollEventTargets.emplace_back(krys::move(target), eventType);
  }

  void Document::RunScrollSteps() noexcept
  {
    // Service the smooth scrolls before dispatching the events for them.
    if (RefPtr<FrameView> frameView = ShareRefPtr(View()))
    {
      frameView->ServiceScrollAnimations(html::EventLoop::Current().Now());
    }

    // The order of the elements' and the visual viewport's events isn't specified
    // (https://github.com/WICG/visual-viewport/issues/66).
    auto currentTargets = std::exchange(_pendingScrollEventTargets, {});
    for (auto &[target, type] : currentTargets)
    {
      auto eventName = type == dom::ScrollEventType::Scroll ? event_names::Scroll : event_names::ScrollEnd;
      (void)dom::EventDispatcher::FireEvent<Event>(DOMStringAtom(eventName), *target,
                                                   EventInit {.Bubbles = Is<Document>(*target)});
    }

    if (_needsVisualViewportScrollEvent)
    {
      _needsVisualViewportScrollEvent = false;
      if (RefPtr<web::Window> window = _domWindow)
      {
        (void)dom::EventDispatcher::FireEvent(event_names::Scroll, window->GetVisualViewport());
      }
    }
  }

  void Document::UpdateResizeObservations(web::Frame &frame) noexcept
  {
    if (_renderView)
    {
      // Recorded where the resize observations are gathered, as the specification says.
      // https://drafts.csswg.org/css-anchor-position-1/#last-successful-position-option
      auto lastSuccessfulPositionOptionMap = css::RecordLastSuccessfulPositionOptions(PositionTryElements());
      TreeScopeStyle().AnchorPositioning().SetLastSuccessfulPositionOptionIndexes(
        krys::move(lastSuccessfulPositionOptionMap));
    }

    if (!HasResizeObservers() && !_resizeObserverForContainIntrinsicSize && !_contentVisibilityDocumentState)
    {
      return;
    }

    size_t resizeObserverDepth = 0;
    while (true)
    {
      frame.LayoutIfNeeded();
      // A first content-visibility determination that changed something needs layout again before sizes are
      // observed.
      if (_contentVisibilityDocumentState
          && _contentVisibilityDocumentState->DetermineInitialVisibleContentVisibility()
               == css::HadInitialVisibleContentVisibilityDetermination::Yes)
      {
        continue;
      }

      // On the first round, the observations behind contain-intrinsic-size: auto's remembered sizes.
      if (!resizeObserverDepth
          && GatherResizeObservationsForContainIntrinsicSize() != ResizeObserver::MaxElementDepth())
      {
        DeliverResizeObservations();
      }

      resizeObserverDepth = GatherResizeObservations(resizeObserverDepth);
      if (resizeObserverDepth == ResizeObserver::MaxElementDepth())
      {
        break;
      }
      DeliverResizeObservations();
    }

    if (HasSkippedResizeObservations())
    {
      SetHasSkippedResizeObservations(false);
      // (The loop error isn't reported, as there's no script error reporting.)
      // The skipped observations get another rendering update.
      ScheduleRenderingUpdate({RenderingUpdateStep::ResizeObservations});
    }
  }

  void Document::AddResizeObserver(ResizeObserver &observer) noexcept
  {
    if (std::ranges::find(_resizeObservers, &observer, [](auto &weak) { return weak.get(); })
        == _resizeObservers.end())
    {
      _resizeObservers.push_back(CreateWeakPtr(&observer));
    }
  }

  void Document::RemoveResizeObserver(ResizeObserver &observer) noexcept
  {
    auto it = std::ranges::find(_resizeObservers, &observer, [](auto &weak) { return weak.get(); });
    if (it != _resizeObservers.end())
    {
      _resizeObservers.erase(it);
    }
  }

  bool Document::HasResizeObservers() const noexcept
  {
    return !_resizeObservers.empty();
  }

  size_t Document::GatherResizeObservations(size_t deeperThan) noexcept
  {
    size_t minDepth = ResizeObserver::MaxElementDepth();
    for (auto &weakObserver : _resizeObservers)
    {
      RefPtr<ResizeObserver> observer = ShareRefPtr(weakObserver.get());
      if (!observer || !observer->HasObservations())
      {
        continue;
      }

      auto depth = observer->GatherObservations(deeperThan);
      minDepth = std::min(minDepth, depth);
    }
    return minDepth;
  }

  void Document::DeliverResizeObservations() noexcept
  {
    if (_resizeObserverForContainIntrinsicSize)
    {
      Ref<ResizeObserver> observer = _resizeObserverForContainIntrinsicSize;
      observer->DeliverObservations();
    }

    List<RefPtr<ResizeObserver>> observersToNotify;
    for (auto &weakObserver : _resizeObservers)
    {
      RefPtr<ResizeObserver> observer = ShareRefPtr(weakObserver.get());
      if (observer && observer->HasActiveObservations())
      {
        observersToNotify.push_back(krys::move(observer));
      }
    }
    for (auto &observer : observersToNotify)
    {
      observer->DeliverObservations();
    }
  }

  bool Document::HasSkippedResizeObservations() const noexcept
  {
    return std::ranges::any_of(_resizeObservers,
                               [](auto &observer) { return observer && observer->HasSkippedObservations(); });
  }

  void Document::SetHasSkippedResizeObservations(bool skipped) noexcept
  {
    for (auto &observer : _resizeObservers)
    {
      if (observer)
      {
        observer->SetHasSkippedObservations(skipped);
      }
    }
  }

  size_t Document::GatherResizeObservationsForContainIntrinsicSize() noexcept
  {
    if (!_resizeObserverForContainIntrinsicSize)
    {
      return ResizeObserver::MaxElementDepth();
    }

    return _resizeObserverForContainIntrinsicSize->GatherObservations(0);
  }

  void Document::ObserveForContainIntrinsicSize(Element &element) noexcept
  {
    if (!_resizeObserverForContainIntrinsicSize)
    {
      _resizeObserverForContainIntrinsicSize =
        ResizeObserver::CreateNativeObserver(*this, CallbackForContainIntrinsicSize);
    }
    _resizeObserverForContainIntrinsicSize->Observe(element, {ResizeObserverBoxOptions::ContentBox});
  }

  void Document::UnobserveForContainIntrinsicSize(Element &element) noexcept
  {
    if (RefPtr<ResizeObserver> observer = _resizeObserverForContainIntrinsicSize)
    {
      observer->Unobserve(element);
    }
  }

  void Document::ResetObservationSizeForContainIntrinsicSize(Element &element) noexcept
  {
    if (RefPtr<ResizeObserver> observer = _resizeObserverForContainIntrinsicSize)
    {
      observer->ResetObservationSize(element);
    }
  }

  void Document::AddIntersectionObserver(IntersectionObserver &observer) noexcept
  {
    krys_debug_assert(
      std::ranges::find(_intersectionObservers, &observer, [](auto &weak) { return weak.get(); })
      == _intersectionObservers.end());
    _intersectionObservers.push_back(CreateWeakPtr(&observer));
  }

  void Document::RemoveIntersectionObserver(IntersectionObserver &observer) noexcept
  {
    auto it = std::ranges::find(_intersectionObservers, &observer, [](auto &weak) { return weak.get(); });
    if (it != _intersectionObservers.end())
    {
      _intersectionObservers.erase(it);
    }
  }

  void Document::UpdateIntersectionObservations() noexcept
  {
    UpdateIntersectionObservations(_intersectionObservers);
  }

  void Document::UpdateIntersectionObservations(
    const List<WeakPtr<IntersectionObserver>> &intersectionObservers) noexcept
  {
    RefPtr<web::Frame> frame = ShareRefPtr(Frame());
    if (!frame)
    {
      return;
    }

    RefPtr<FrameView> frameView = ShareRefPtr(View());
    if (!frameView)
    {
      return;
    }

    // FIXME: The page deferring intersection observations (shouldDeferIntersectionObservations), once it can.
    if (!Frame())
    {
      return;
    }

    if (frameView->LayoutContext().NeedsLayout() || HasPendingStyleRecalc())
    {
      if (!intersectionObservers.empty())
      {
        ScheduleRenderingUpdate({RenderingUpdateStep::IntersectionObservations});
      }
      return;
    }

    List<WeakPtr<IntersectionObserver>> intersectionObserversWithPendingNotifications;

    // Copied, as observing and unobserving change the list.
    for (auto &weakObserver : List<WeakPtr<IntersectionObserver>>(intersectionObservers))
    {
      RefPtr<IntersectionObserver> observer = ShareRefPtr(weakObserver.get());
      if (!observer)
      {
        continue;
      }

      auto needNotify = observer->UpdateObservations(*frame);
      if (needNotify == IntersectionObserver::NeedNotify::Yes)
      {
        intersectionObserversWithPendingNotifications.push_back(CreateWeakPtr(observer.get()));
      }
    }

    for (auto &weakObserver : intersectionObserversWithPendingNotifications)
    {
      if (RefPtr<IntersectionObserver> observer = ShareRefPtr(weakObserver.get()))
      {
        observer->Notify();
      }
    }
  }

  void Document::PrepareCanvasesForDisplayOrFlushIfNeeded() noexcept
  {
    auto contexts = std::exchange(_canvasContextsToPrepare, {});
    for (auto &weakContext : contexts)
    {
      auto *context = weakContext.get();
      if (!context)
      {
        continue;
      }
      Ref<html::CanvasBase> canvas = ShareRef(context->GetCanvasBase());

      context->SetIsInPreparationForDisplayOrFlush(false);

      // Contexts with deferred drawing flush it, which frees what it held.
      if (context->HasDeferredOperations())
      {
        context->FlushDeferredOperations();
      }

      // Canvases that ask for it are prepared after rendering and before their content is composited.
      if (auto *htmlCanvas = DynamicDowncast<HTMLCanvasElement>(*canvas))
      {
        if (htmlCanvas->NeedsPreparationForDisplay())
        {
          htmlCanvas->PrepareForDisplay();
        }
      }
    }
  }

  void Document::AddCanvasNeedingPreparationForDisplayOrFlush(html::CanvasRenderingContext &context) noexcept
  {
    if (context.HasDeferredOperations() || context.NeedsPreparationForDisplay())
    {
      const bool shouldSchedule = std::ranges::none_of(_canvasContextsToPrepare, [](const auto &weakContext)
                                                       { return weakContext.get() != nullptr; });
      _canvasContextsToPrepare.push_back(CreateWeakPtr(&context));
      context.SetIsInPreparationForDisplayOrFlush(true);
      if (shouldSchedule)
      {
        ScheduleRenderingUpdate({RenderingUpdateStep::PrepareCanvasesForDisplayOrFlush});
      }
    }
  }

  void
    Document::RemoveCanvasNeedingPreparationForDisplayOrFlush(html::CanvasRenderingContext &context) noexcept
  {
    std::erase_if(_canvasContextsToPrepare,
                  [&](const auto &weakContext) { return weakContext.get() == &context; });
    context.SetIsInPreparationForDisplayOrFlush(false);
  }

  void Document::ScheduleInitialIntersectionObservationUpdate() noexcept
  {
    if (ReadyState() == html::DocumentReadyState::Complete)
    {
      ScheduleRenderingUpdate({RenderingUpdateStep::IntersectionObservations});
    }
    else if (!_intersectionObserversInitialUpdateTimer.IsActive())
    {
      _intersectionObserversInitialUpdateTimer.StartOneShot(IntersectionObserversInitialUpdateDelay);
    }
  }

  IntersectionObserverData &Document::EnsureIntersectionObserverData() noexcept
  {
    if (!_intersectionObserverData)
    {
      _intersectionObserverData = CreateUnique<IntersectionObserverData>();
    }
    return *_intersectionObserverData;
  }

  svg::DocumentExtensions &Document::SVGExtensions() noexcept
  {
    if (!_svgExtensions)
    {
      _svgExtensions = CreateUnique<svg::DocumentExtensions>(*this);
    }
    return *_svgExtensions;
  }

  html::LazyLoadImageObserver &Document::GetLazyLoadImageObserver() noexcept
  {
    if (!_lazyLoadImageObserver)
    {
      _lazyLoadImageObserver = CreateUnique<html::LazyLoadImageObserver>();
    }
    return *_lazyLoadImageObserver;
  }

  css::ContentVisibilityDocumentState &Document::GetContentVisibilityDocumentState() noexcept
  {
    if (!_contentVisibilityDocumentState)
    {
      _contentVisibilityDocumentState = CreateUnique<css::ContentVisibilityDocumentState>();
    }
    return *_contentVisibilityDocumentState;
  }

  css::DidUpdateAnyContentRelevancy Document::UpdateRelevancyOfContentVisibilityElements(
    UpdateLayoutIfContentVisibilityChanged updateLayout) noexcept
  {
    if (_contentRelevancyUpdate.empty() || !IsObservingContentVisibilityTargets())
    {
      return css::DidUpdateAnyContentRelevancy::No;
    }
    const css::DidUpdateAnyContentRelevancy result =
      _contentVisibilityDocumentState->UpdateRelevancyOfContentVisibilityElements(_contentRelevancyUpdate);
    if (result == css::DidUpdateAnyContentRelevancy::Yes
        && updateLayout == UpdateLayoutIfContentVisibilityChanged::Yes)
    {
      (void)UpdateLayoutIgnorePendingStylesheets();
    }
    _contentRelevancyUpdate = {};
    return result;
  }

  void Document::ScheduleContentRelevancyUpdate(css::ContentRelevancy contentRelevancy) noexcept
  {
    if (!IsObservingContentVisibilityTargets())
    {
      return;
    }
    _contentRelevancyUpdate.Add(contentRelevancy);
    ScheduleRenderingUpdate({RenderingUpdateStep::UpdateContentRelevancy});
  }

  void Document::UpdateContentRelevancyForScrollIfNeeded(const Element &scrollAnchor) noexcept
  {
    if (!_contentVisibilityDocumentState)
    {
      return;
    }
    _contentVisibilityDocumentState->UpdateContentRelevancyForScrollIfNeeded(scrollAnchor);
  }

  bool Document::IsObservingContentVisibilityTargets() const noexcept
  {
    return _contentVisibilityDocumentState && _contentVisibilityDocumentState->HasObservationTargets();
  }

  void Document::SetNeedsDOMWindowResizeEvent() noexcept
  {
    _needsDOMWindowResizeEvent = true;
    ScheduleRenderingUpdate(RenderingUpdateStep::Resize);
  }

  void Document::SetNeedsVisualViewportResize() noexcept
  {
    _needsVisualViewportResizeEvent = true;
    ScheduleRenderingUpdate(RenderingUpdateStep::Resize);
  }

  void Document::SetNeedsVisualViewportScrollEvent() noexcept
  {
    if (!_needsVisualViewportScrollEvent)
    {
      ScheduleRenderingUpdate(RenderingUpdateStep::Scroll);
    }
    _needsVisualViewportScrollEvent = true;
  }

  void Document::RunResizeSteps() noexcept
  {
    // FIXME: Deferring the resize events while the page asks (shouldDeferResizeEvents), once it can.
    if (_deferResizeEventForVisibilityChange)
    {
      return;
    }

    // The order of the window's and the visual viewport's events isn't specified
    // (https://github.com/WICG/visual-viewport/issues/65).
    if (_needsDOMWindowResizeEvent)
    {
      _needsDOMWindowResizeEvent = false;
      if (RefPtr<web::Window> window = _domWindow)
      {
        (void)dom::EventDispatcher::FireEvent(event_names::Resize, *window);
      }
    }
    if (_needsVisualViewportResizeEvent)
    {
      _needsVisualViewportResizeEvent = false;
      if (RefPtr<web::Window> window = _domWindow)
      {
        (void)dom::EventDispatcher::FireEvent(event_names::Resize, window->GetVisualViewport());
      }
    }
  }

#pragma endregion

#pragma region Focus

  void Document::SetSequentialFocusNavigationStartingPoint(Node *node) noexcept
  {
    _sequentialFocusNavigationStartingPointPosition =
      html::SequentialFocusNavigationStartingPointPosition::At;
    // Setting the starting point to the document or its document element means navigation starts from the
    // start of the document.
    if (!node || node == this || node == dom::TreeQueries::DocumentElement(*this))
    {
      _sequentialFocusNavigationStartingPoint = nullptr;
      return;
    }
    _sequentialFocusNavigationStartingPoint = ShareRefPtr(node);
  }

#pragma endregion

#pragma region Frame and layout

  web::Frame *Document::Frame() const noexcept
  {
    return _frame.get();
  }

  GraphicsClient *Document::GetGraphicsClient() const noexcept
  {
    auto *frame = Frame();
    return frame ? &frame->GetWebClient() : nullptr;
  }

  web::Window *Document::Window() const noexcept
  {
    return _domWindow.get();
  }

  void Document::DispatchWindowEvent(Event &event) noexcept
  {
    if (RefPtr<web::Window> window = _domWindow)
    {
      (void)dom::EventDispatcher::DispatchToTarget(event, window.get());
    }
  }

  void Document::DecrementLoadEventDelayCount() noexcept
  {
    krys_debug_assert(_loadEventDelayCount);
    if (--_loadEventDelayCount)
    {
      return;
    }
    // The frame checks whether the document has loaded on a later task.
    html::EventLoop::Current().QueueTask(html::TaskSource::DOMManipulation, *this,
                                         [protectedThis = ShareRef(*this)]
                                         {
                                           if (auto *frame = protectedThis->Frame())
                                           {
                                             frame->Loader().CheckCompleted();
                                           }
                                         });
  }

  void Document::IconLinksMayHaveChanged() noexcept
  {
    if (!_loadEventFinished || !Frame())
    {
      return;
    }
    if (RefPtr<DocumentLoader> documentLoader = ShareRefPtr(Frame()->Loader().GetDocumentLoader()))
    {
      documentLoader->StartIconLoading();
    }
  }

  void Document::ImplicitClose() noexcept
  {
    Ref<Document> protectedThis = ShareRef(*this);
    if (Frame())
    {
      if (auto *svgExtensions = SVGExtensionsIfExists())
      {
        svgExtensions->DispatchLoadEventToOutermostSVGElements();
      }
    }

    DispatchWindowLoadEvent();
    DispatchPageshowEvent(false);

    // A load or pageshow listener may have removed the frame.
    if (!Frame())
    {
      return;
    }

    // The icons, as the load event's handlers left them.
    if (auto *documentLoader = Frame()->Loader().GetDocumentLoader())
    {
      documentLoader->StartIconLoading();
    }
    if (!Frame())
    {
      return;
    }

    UpdateStyleIfNeeded();

    // The view is laid out after loading if it's empty or out of date.
    RefPtr<FrameView> view = ShareRefPtr(View());
    if (view && GetRenderView() && (!GetRenderView()->FirstChild() || view->LayoutContext().NeedsLayout()))
    {
      view->LayoutContext().Layout();
      (void)view->LayoutContext().UpdateCompositingLayersAfterLayoutIfNeeded();
    }

    if (auto *svgExtensions = SVGExtensionsIfExists())
    {
      svgExtensions->StartAnimations();
    }

    if (Frame() && HasLivingRenderTree() && AXObjectCache::AccessibilityEnabled())
    {
      if (auto *cache = AxObjectCache())
      {
        cache->OnDocumentLoaded();
      }
    }
  }

  void Document::DispatchWindowLoadEvent() noexcept
  {
    RefPtr<web::Window> window = _domWindow;
    if (!window)
    {
      return;
    }

    // Fire an event named load at window, with legacy target override flag set.
    if (_loadTiming.LoadEventStartTime == 0ms)
    {
      _loadTiming.LoadEventStartTime = window->NowTimestamp();
    }
    (void)dom::EventDispatcher::FireEvent<Event>(event_names::Load, *window, {}, true);
    if (_loadTiming.LoadEventEndTime == 0ms)
    {
      _loadTiming.LoadEventEndTime = window->NowTimestamp();
    }
    _loadEventFinished = true;
    GetCachedResourceLoader().DocumentDidFinishLoadEvent();
  }

  void Document::DispatchPageshowEvent(bool persisted) noexcept
  {
    // If the Document's page showing is false, then set it to true and fire a page transition event named
    // pageshow at the window with false.
    if (_pageShowing)
    {
      return;
    }
    _pageShowing = true;
    if (RefPtr<web::Window> window = _domWindow)
    {
      auto event = PageTransitionEvent::Create(event_names::PageShow, persisted);
      (void)dom::EventDispatcher::DispatchToTarget(*event, window.get(), true);
    }
  }

  void Document::ProcessMetaHttpEquiv(DOMStringView equiv, DOMStringView content) noexcept
  {
    if (text::IsASCIICaselessEqual(equiv, u8"content-language"))
    {
      // https://html.spec.whatwg.org/multipage/semantics.html#pragma-set-default-language
      // 1. If the meta element has no content attribute, then return.
      // 2. If the element's content attribute contains a U+002C COMMA character (,), then return.
      if (content.contains(u8','))
      {
        return;
      }

      // 3. Let input be the value of the element's content attribute.
      // 4. Let position point at the first character of input.
      // 5. Skip ASCII whitespace within input given position.
      size_t start = 0;
      while (start < content.size() && text::IsASCIIWhitespace(content[start]))
      {
        ++start;
      }

      // 6. Collect a sequence of code points that are not ASCII whitespace from input given position.
      // 7. Let candidate be the string that resulted from the previous step.
      size_t end = start;
      while (end < content.size() && !text::IsASCIIWhitespace(content[end]))
      {
        ++end;
      }

      // 8. If candidate is the empty string, return.
      // 9. Set the pragma-set default language to candidate.
      if (end > start)
      {
        SetContentLanguage(DOMString(content.substr(start, end - start)));
      }
      return;
    }

    if (text::IsASCIICaselessEqual(equiv, u8"default-style"))
    {
      // https://html.spec.whatwg.org/multipage/semantics.html#attr-meta-http-equiv-default-style
      // 1. If the meta element has no content attribute, or if that attribute's value is the empty string,
      //    then return.
      // 2. Change the preferred CSS style sheet set name with the name being the value of the element's
      //    content attribute.
      if (!content.empty())
      {
        TreeScopeStyle().ChangePreferredStyleSheetSetName(DOMString(content));
      }
      return;
    }

    // Refresh is ignored, as Krystal.Web doesn't navigate by itself; so are Content-Security-Policy (there's
    // no security policy), Set-Cookie (obsolete), X-UA-Compatible and Content-Type (the parser reads the
    // charset).
  }

  void Document::SetContentLanguage(DOMString language) noexcept
  {
    if (_contentLanguage == language)
    {
      return;
    }
    _contentLanguage = krys::move(language);

    // Recalculate style so language is used when selecting the initial font, and :lang() matches.
    TreeScopeStyle().DidChangeStyleSheetEnvironment();
  }

  void Document::DispatchPagehideEvent(bool persisted) noexcept
  {
    // If the document's page showing is true: set it to false, and fire a page transition event named
    // pagehide at its relevant global object with persisted.
    if (!_pageShowing)
    {
      return;
    }
    _pageShowing = false;
    if (RefPtr<web::Window> window = _domWindow)
    {
      auto event = PageTransitionEvent::Create(event_names::PageHide, persisted);
      (void)dom::EventDispatcher::DispatchToTarget(*event, window.get(), true);
    }
  }

  html::DocumentTimerHandle Document::StartTimer(MonotonicTime::duration delay, Func<void()> action) noexcept
  {
    auto &timer =
      _timers.emplace_back(AdoptRef(*new html::DocumentTimer(*this, krys::move(action), delay, false)));
    return html::DocumentTimerHandle(*timer);
  }

  html::DocumentTimerHandle Document::StartRepeatingTimer(MonotonicTime::duration interval,
                                                          Func<void()> action) noexcept
  {
    auto &timer =
      _timers.emplace_back(AdoptRef(*new html::DocumentTimer(*this, krys::move(action), interval, true)));
    return html::DocumentTimerHandle(*timer);
  }

  void Document::RemoveTimer(html::DocumentTimer &timer) noexcept
  {
    std::erase_if(_timers, [&](const Ref<html::DocumentTimer> &each) { return each.get() == &timer; });
  }

  void Document::SuspendAnimationFrameCallbacks() noexcept
  {
    if (_animationFrameCallbacks)
    {
      _animationFrameCallbacks->Suspend();
    }
  }

  void Document::ResumeAnimationFrameCallbacks() noexcept
  {
    if (_animationFrameCallbacks)
    {
      _animationFrameCallbacks->Resume();
    }
  }

  void Document::RunAnimationFrameCallbacks() noexcept
  {
    if (_animationFrameCallbacks && _domWindow)
    {
      _animationFrameCallbacks->Run(_domWindow->FrozenNowTimestamp());
    }
  }

  void Document::StopActiveDOMObjects() noexcept
  {
    _activeDOMObjectsAreStopped = true;

    // Stopping a timer releases its action, which may hold the document's nodes.
    auto timers = std::exchange(_timers, {});
    for (auto &timer : timers)
    {
      timer->Stop();
    }
    _animationFrameCallbacks = nullptr;

    WebAnimation::StopAnimationsOfDocument(*this);

    // Its close watchers are destroyed.
    if (auto *closeWatcherManager = _domWindow ? _domWindow->CloseWatcherManagerIfExists() : nullptr)
    {
      closeWatcherManager->DestroyAll();
    }
  }

  void Document::Suspend(dom::ReasonForSuspension reason) noexcept
  {
    if (_isSuspended)
    {
      return;
    }

    for (auto &weakElement : _documentSuspensionCallbackElements.WeakItems())
    {
      if (RefPtr element = ShareRefPtr(weakElement.get()))
      {
        element->PrepareForDocumentSuspension();
      }
    }

    // The overlay scrollbars stay hidden while the document is suspended.
    if (RefPtr<FrameView> view = ShareRefPtr(View()))
    {
      view->ForEachScrollableArea([](ScrollableArea &area) { area.LockOverlayScrollbarStateToHidden(true); });
    }

    // FIXME: The composited layers' pending update, once there is one, and media elements' playback, with
    // media.
    SuspendScheduledTasks(reason);

    // The frame's timers: the layout, the animations and autoscrolling stop.
    if (RefPtr<FrameView> view = ShareRefPtr(View()))
    {
      view->LayoutContext().UnscheduleLayout();
      if (_timelinesController)
      {
        _timelinesController->SuspendAnimations();
      }
      Frame()->GetEventHandler().StopAutoscrollTimer();
    }

    // Web fonts start no more loads until the document resumes.
    SuspendFontLoading();

    _isSuspended = true;
  }

  void Document::Resume(dom::ReasonForSuspension reason) noexcept
  {
    if (!_isSuspended)
    {
      return;
    }

    for (auto &weakElement : _documentSuspensionCallbackElements.WeakItems())
    {
      if (RefPtr element = ShareRefPtr(weakElement.get()))
      {
        element->ResumeFromDocumentSuspension();
      }
    }

    ResumeScheduledTasks(reason);

    if (RefPtr<FrameView> view = ShareRefPtr(View()))
    {
      view->ForEachScrollableArea([](ScrollableArea &area)
                                  { area.LockOverlayScrollbarStateToHidden(false); });
    }

    if (_fontLoader)
    {
      _fontLoader->ResumeFontLoading();
    }

    _isSuspended = false;
  }

  void Document::RegisterForDocumentSuspensionCallbacks(Element &element) noexcept
  {
    _documentSuspensionCallbackElements.Add(element);
  }

  void Document::UnregisterForDocumentSuspensionCallbacks(Element &element) noexcept
  {
    _documentSuspensionCallbackElements.Remove(element);
  }

  void Document::SuspendScheduledTasks(dom::ReasonForSuspension reason) noexcept
  {
    if (_scheduledTasksAreSuspended)
    {
      return;
    }

    if (_animationFrameCallbacks)
    {
      _animationFrameCallbacks->Suspend();
    }
    SuspendActiveDOMObjects(reason);

    _scheduledTasksAreSuspended = true;
  }

  void Document::ResumeScheduledTasks(dom::ReasonForSuspension reason) noexcept
  {
    if (!_scheduledTasksAreSuspended || _reasonForSuspendingActiveDOMObjects != reason)
    {
      return;
    }

    ResumeActiveDOMObjects(reason);
    if (_animationFrameCallbacks)
    {
      _animationFrameCallbacks->Resume();
    }

    _scheduledTasksAreSuspended = false;
  }

  void Document::SuspendActiveDOMObjects(dom::ReasonForSuspension reason) noexcept
  {
    if (_activeDOMObjectsAreSuspended)
    {
      return;
    }

    _activeDOMObjectsAreSuspended = true;
    _reasonForSuspendingActiveDOMObjects = reason;
    for (auto &timer : _timers)
    {
      timer->Suspend();
    }
    if (_timelinesController)
    {
      _timelinesController->SuspendAnimations();
    }
  }

  void Document::ResumeActiveDOMObjects(dom::ReasonForSuspension reason) noexcept
  {
    if (_reasonForSuspendingActiveDOMObjects != reason)
    {
      return;
    }

    _activeDOMObjectsAreSuspended = false;
    for (auto &timer : _timers)
    {
      timer->Resume();
    }
    // A hidden page's animations stay suspended until it's shown.
    auto *frame = Frame();
    if (_timelinesController
        && !(frame && !frame->IsVisible() && GetSettings().HiddenPageCSSAnimationSuspensionEnabled))
    {
      _timelinesController->ResumeAnimations();
    }
  }

  void Document::QueueTaskToDispatchEventOnWindow(html::TaskSource source, Ref<Event> &&event) noexcept
  {
    html::EventLoop::Current().QueueTask(source, *this,
                                         [protectedThis = ShareRef(*this), event = krys::move(event)]
                                         { protectedThis->DispatchWindowEvent(*event); });
  }

  void Document::QueueTaskToDispatchEvent(html::TaskSource source, Ref<Event> &&event) noexcept
  {
    html::EventLoop::Current().QueueTask(
      source, *this, [protectedThis = ShareRef(*this), event = krys::move(event)]
      { (void)dom::EventDispatcher::DispatchToTarget(*event, protectedThis.get()); });
  }

  CachedResourceLoader &Document::GetCachedResourceLoader() const noexcept
  {
    if (!_cachedResourceLoader)
    {
      _cachedResourceLoader = CachedResourceLoader::Create(const_cast<Document *>(this));
    }
    return *_cachedResourceLoader;
  }

  void Document::ScheduleRenderingUpdate(EnumSet<RenderingUpdateStep> requestedSteps) noexcept
  {
    if (_intersectionObserversInitialUpdateTimer.IsActive())
    {
      _intersectionObserversInitialUpdateTimer.Stop();
      requestedSteps.Add(RenderingUpdateStep::IntersectionObservations);
    }
    if (auto *frame = Frame())
    {
      frame->ScheduleRenderingUpdate(requestedSteps);
    }
  }

  FrameView *Document::View() const noexcept
  {
    return _frame ? _frame->View() : nullptr;
  }

  AXObjectCache *Document::AxObjectCache() noexcept
  {
    if (!AXObjectCache::AccessibilityEnabled())
    {
      return nullptr;
    }
    if (!_axObjectCache)
    {
      if (!Frame())
      {
        return nullptr;
      }
      _axObjectCache = CreateUnique<AXObjectCache>(*this);
    }
    return _axObjectCache.get();
  }

  void Document::ClearAXObjectCache() noexcept
  {
    // The member is cleared before the cache is destroyed, since destroying it can ask for it.
    auto cache = krys::move(_axObjectCache);
  }

  void Document::CreateRenderTree() noexcept
  {
    krys_debug_assert(!GetRenderView());
    krys_debug_assert(View());

    // The document may have been styled without a render view; the rebuild gives the new one its style.
    _initialContainingBlockStyle = nullptr;

    // The view gets a blank style here; the rebuild below gives it the document's.
    _renderViewStyle = css::ComputedStyle::CreatePtr();
    _renderView = CreateRenderer<web::RenderView>(*this, css::ComputedStyle::Create());
    Node::SetRenderer(_renderView.get());

    _renderView->SetIsInWindow(true);

    ResolveStyle(ResolveStyleType::Rebuild);
  }

  void Document::DestroyRenderTree() noexcept
  {
    krys_debug_assert(HasLivingRenderTree());

    SetForScope change(_renderTreeBeingDestroyed, true);

    ClearAXObjectCache();

    // documentWillBecomeInactive
    if (auto *frameView = View())
    {
      frameView->DropFragments();
      frameView->SetIsInWindow(false);
    }

    _pendingRenderTreeUpdate = nullptr;
    _initialContainingBlockStyle = nullptr;
    _renderViewStyle = nullptr;

    if (auto documentElement = DocumentElement())
    {
      RenderTreeUpdater::TearDownRenderers(*documentElement);
    }

    // The view stays set while it's destroyed, as renderers find it through the document.
    {
      RenderTreeBuilder builder(*_renderView);
      // Anything the teardown missed goes with the view (none does in the tests).
      while (_renderView->FirstChild())
      {
        builder.Destroy(*_renderView->FirstChild());
      }

      if (auto *view = View())
      {
        view->LayoutContext().DeleteDetachedRenderersNow();
      }

      _renderView->Destroy();
    }
    std::ignore = _renderView.release(); // Destroy() deleted it.

    Node::SetRenderer(nullptr);

    // Styles resolved against the view (viewport units, the page zoom) are stale.
    ScheduleFullStyleRebuild();
  }

  void Document::UpdateTextRenderer(Text &text, uint32 offsetOfReplacedText,
                                    uint32 lengthOfReplacedText) noexcept
  {
    if (!HasLivingRenderTree())
    {
      return;
    }

    EnsurePendingRenderTreeUpdate().AddText(text, {offsetOfReplacedText, lengthOfReplacedText, null});
    if (auto *cache = ExistingAXObjectCache())
    {
      cache->OnTextDataChange(text);
    }
  }

  void Document::UpdateSVGRenderer(SVGElement &element) noexcept
  {
    if (!HasLivingRenderTree())
    {
      return;
    }

    if (element.BoxStyle())
    {
      element.MarkForLayout(dom::LayoutMark::NeedsLayout);
    }
    EnsurePendingRenderTreeUpdate().AddSVGRendererUpdate(element);
  }

  void Document::CreateDOMWindow() noexcept
  {
    krys_assert(Frame());
    krys_assert(!_domWindow);

    _domWindow = web::Window::Create(*this);
    // A document in a browsing context has its window's custom element registry, which is created with it.
    (void)_domWindow->EnsureCustomElementRegistry();
  }

  void Document::DidBecomeCurrentDocumentInFrame(web::Frame &frame) noexcept
  {
    _frame = CreateWeakPtr(&frame);

    // FIXME: The document loader's writer makes the window as it makes the document, reusing the initial
    // empty document's (takeDOMWindowFrom).
    if (!_domWindow)
    {
      CreateDOMWindow();
    }

    if (!HasLivingRenderTree() && View())
    {
      CreateRenderTree();
    }

    // FIXME: Viewport arguments, scheduled task and animation suspension, and quirks, once there are any.
  }

  void Document::WillBeRemovedFromFrame() noexcept
  {
    // FIXME: Unload, page hide and the other steps of unloading the document.
    StopActiveDOMObjects();
    // The document gets no more events, and its listeners would keep alive whatever they hold.
    RemoveAllEventListeners();
    _selection->WillBeRemovedFromFrame();

    if (HasLivingRenderTree())
    {
      DestroyRenderTree();
    }

    if (auto *frame = Frame())
    {
      frame->GetPointerLockController().DocumentDetached(*this);
    }

    _styleRecalcTimer.Stop();

    if (_timelinesController)
    {
      _timelinesController->DetachFromDocument();
    }
    _timeline = nullptr;

    CommonTeardown();

    _frame = nullptr;
  }

  float Document::DeviceScaleFactor() const noexcept
  {
    auto *frame = Frame();
    return frame ? frame->DeviceScaleFactor() : 1.f;
  }

  bool Document::ShouldScheduleLayout() const noexcept
  {
    if (!DocumentElement())
    {
      return false;
    }
    if (!Is<HTMLHtmlElement>(*DocumentElement()))
    {
      return true;
    }
    if (!Body())
    {
      return false;
    }
    if (TreeScopeStyle().PendingSheets().AnyBeforeBody())
    {
      return false;
    }
    // (Browsers also wait until the view is visually non-empty; see DIFFERENCES.md.)
    return true;
  }

  bool Document::IsLayoutPending() const noexcept
  {
    return View() && View()->LayoutContext().IsLayoutPending();
  }

  void Document::UpdateViewportUnitsOnResize() noexcept
  {
    TreeScopeStyle().DidChangeViewportSize();
  }

  bool Document::HitTest(const HitTestRequest &request, HitTestResult &result) noexcept
  {
    return HitTest(request, result.GetHitTestLocation(), result);
  }

  bool Document::HitTest(const HitTestRequest &request, const HitTestLocation &location,
                         HitTestResult &result) noexcept
  {
    Ref protectedThis = ShareRef(*this);

    if (!GetRenderView())
    {
      return false;
    }

    (void)UpdateLayout();
    if (!GetRenderView())
    {
      return false;
    }

    auto fragmentHit = View()->HitTestFragments(request, location, result);
    bool resultLayer =
      fragmentHit ? *fragmentHit : GetRenderView()->Layer()->HitTest(request, location, result);

    // The frame view's scrollbars are not the layer scrollbars tested by
    // RenderLayerScrollableArea::HitTestOverflowControls, so we need to test them separately here. In case of
    // using overlay scrollbars, the layer hit test will always work so we need to check the frame view's
    // scrollbars in that case too.
    if (!resultLayer || ScrollbarTheme::Theme().UsesOverlayScrollbars())
    {
      if (request.AllowsFrameScrollbars())
      {
        RefPtr<FrameView> frameView = ShareRefPtr(View());
        PointI windowPoint = frameView->ContentsToWindow(location.RoundedPoint());
        if (RefPtr<Scrollbar> frameScrollbar = ShareRefPtr(frameView->ScrollbarAtPoint(windowPoint)))
        {
          result.SetScrollbar(krys::move(frameScrollbar));
          return true;
        }
      }
    }
    return resultLayer;
  }

  Document::UpdateLayoutResult Document::UpdateLayout(EnumSet<layout::LayoutOptions> layoutOptions,
                                                      const Element *context) noexcept
  {
    bool oldIgnore = _ignorePendingStylesheets;
    auto restoreIgnorePendingStylesheets = MakeScopeExit([&] { _ignorePendingStylesheets = oldIgnore; });

    if (layoutOptions.contains(layout::LayoutOptions::IgnorePendingStylesheets))
    {
      if (!HaveStylesheetsLoaded())
      {
        _ignorePendingStylesheets = true;
        // Elements left unstyled while a sheet was pending need styles now. Which ones isn't recorded, so
        // the whole document is rebuilt.
        if (_hasNodesWithMissingStyle)
        {
          ScheduleFullStyleRebuild();
        }
      }
      if (UpdateRelevancyOfContentVisibilityElements(UpdateLayoutIfContentVisibilityChanged::No)
          == css::DidUpdateAnyContentRelevancy::Yes)
      {
        _ignorePendingStylesheets = oldIgnore;
        return UpdateLayout(layoutOptions, context);
      }
    }

    RefPtr<FrameView> frameView = ShareRefPtr(View());
    if (frameView && frameView->LayoutContext().IsInRenderTreeLayout())
    {
      // Layout doesn't nest.
      krys_debug_assert_msg(false, "layout isn't re-entrant");
      return UpdateLayoutResult::NoChange;
    }

    UpdateLayoutResult result = UpdateLayoutResult::NoChange;

    // FIXME: Update the owner document's layout first, once documents can be nested in frames.

    if (UpdateStyleIfNeeded())
    {
      result = UpdateLayoutResult::ChangesDone;
    }

    if (frameView && GetRenderView())
    {
      auto &layoutContext = frameView->LayoutContext();
      auto runForcedLayoutOnSkippedContentIfNeeded = [&]
      {
        if (!layoutOptions.ContainsAny({layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible,
                                        layout::LayoutOptions::TreatContentVisibilityAutoAsVisible,
                                        layout::LayoutOptions::TreatRevealedWhenFoundAsVisible}))
        {
          return false;
        }

        if (context
            && (!context->Renderer()
                || !(context->Renderer()->Style().UsedContentVisibility()
                     != css::computed::ContentVisibility::Visible)))
        {
          return false;
        }

        auto *rootForLayout = RootForSkippedLayout(context ? *context->Renderer() : *GetRenderView());
        if (!rootForLayout)
        {
          krys_debug_assert_msg(false, "a skipped subtree always has a root");
          return false;
        }

        auto markRendererDirtyIfNeeded = [&](auto &renderer)
        {
          auto everhadLayoutAndWasSkippedDuringLast =
            renderer.WasSkippedDuringLastLayoutDueToContentVisibility();
          // Never had layout or was skipped at the last one (or marked dirty since the last layout, but not
          // self needs layout which is required to "refresh" stale content).
          if (!everhadLayoutAndWasSkippedDuringLast || *everhadLayoutAndWasSkippedDuringLast
              || (renderer.NeedsLayout() && !renderer.SelfNeedsLayout()))
          {
            renderer.SetNeedsLayout();
          }
          return renderer.NeedsLayout();
        };

        auto isSkippedContentStale = markRendererDirtyIfNeeded(*rootForLayout);
        if (layoutOptions.contains(layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible))
        {
          for (auto &descendant : DescendantsOfType<RenderObject>(*rootForLayout))
          {
            isSkippedContentStale |= markRendererDirtyIfNeeded(descendant);
          }
        }
        else if (layoutOptions.contains(layout::LayoutOptions::TreatContentVisibilityAutoAsVisible)
                 || layoutOptions.contains(layout::LayoutOptions::TreatRevealedWhenFoundAsVisible))
        {
          for (auto &descendant : DescendantsOfType<RenderObject>(*rootForLayout))
          {
            auto shouldLayoutSkippedContent =
              (layoutOptions.contains(layout::LayoutOptions::TreatContentVisibilityAutoAsVisible)
               && descendant.Style().UsedContentVisibility() == css::computed::ContentVisibility::Auto)
              || (layoutOptions.contains(layout::LayoutOptions::TreatRevealedWhenFoundAsVisible)
                  && descendant.Style().AutoRevealsWhenFound());

            if (shouldLayoutSkippedContent)
            {
              isSkippedContentStale |= markRendererDirtyIfNeeded(descendant);
            }
          }
        }

        if (!isSkippedContentStale)
        {
          return false;
        }

        auto overrideTypes = [&]
        {
          auto types = EnumSet<ContentVisibilityOverrideScope::OverrideType> {};

          if (layoutOptions.contains(layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible))
          {
            types.Add(ContentVisibilityOverrideScope::OverrideType::Hidden);
          }
          if (layoutOptions.contains(layout::LayoutOptions::TreatContentVisibilityAutoAsVisible))
          {
            types.Add(ContentVisibilityOverrideScope::OverrideType::Auto);
          }
          if (layoutOptions.contains(layout::LayoutOptions::TreatRevealedWhenFoundAsVisible))
          {
            types.Add(ContentVisibilityOverrideScope::OverrideType::RevealedWhenFound);
          }
          return types;
        };
        auto contentVisibilityOverrideScope = ContentVisibilityOverrideScope {layoutContext, overrideTypes()};
        layoutContext.Layout();
        return true;
      };

      auto didRunLayout = runForcedLayoutOnSkippedContentIfNeeded();
      if (!didRunLayout && layoutContext.NeedsLayout())
      {
        layoutContext.Layout();
        didRunLayout = true;
      }

      result = didRunLayout ? UpdateLayoutResult::ChangesDone : result;
      if (GetSettings().UsesBoxLayout
          && layoutOptions.ContainsAny({layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible,
                                        layout::LayoutOptions::TreatContentVisibilityAutoAsVisible})
          && (!context || IsInSkippedContent(*context)))
      {
        frameView->MeasureSkippedContent();
      }

      if (layoutOptions.contains(layout::LayoutOptions::UpdateCompositingLayers)
          && layoutContext.UpdateCompositingLayersAfterLayoutIfNeeded())
      {
        result = UpdateLayoutResult::ChangesDone;
      }
    }

    return result;
  }

  Document::UpdateLayoutResult
    Document::UpdateLayoutIgnorePendingStylesheets(EnumSet<layout::LayoutOptions> layoutOptions,
                                                   const Element *context) noexcept
  {
    layoutOptions.Add(layout::LayoutOptions::IgnorePendingStylesheets);
    return UpdateLayout(layoutOptions, context);
  }

  RefPtr<Element> Document::ScrollingElementForAPI() noexcept
  {
    if (InQuirksMode())
    {
      UpdateLayoutIgnorePendingStylesheets();
    }
    return ScrollingElement();
  }

  void Document::ConvertAbsoluteToClientQuads(List<QuadF> &quads,
                                              const css::ComputedStyle &style) const noexcept
  {
    auto *frameView = View();
    if (!frameView)
    {
      return;
    }

    float inverseFrameScale = frameView->AbsoluteToDocumentScaleFactor(ZoomForClient(style));
    auto documentToClientOffset = frameView->DocumentToClientOffset();

    for (auto &quad : quads)
    {
      if (inverseFrameScale != 1)
      {
        quad.Scale(inverseFrameScale);
      }

      quad.Move(documentToClientOffset);
    }
  }

  void Document::ConvertAbsoluteToClientRects(List<RectF> &rects,
                                              const css::ComputedStyle &style) const noexcept
  {
    auto *frameView = View();
    if (!frameView)
    {
      return;
    }

    float inverseFrameScale = frameView->AbsoluteToDocumentScaleFactor(ZoomForClient(style));
    auto documentToClientOffset = frameView->DocumentToClientOffset();

    for (auto &rect : rects)
    {
      if (inverseFrameScale != 1)
      {
        rect.Scale(inverseFrameScale);
      }

      rect.Move(documentToClientOffset);
    }
  }

  void Document::ConvertAbsoluteToClientRect(RectF &rect, const css::ComputedStyle &style) const noexcept
  {
    auto *frameView = View();
    if (!frameView)
    {
      return;
    }

    rect = frameView->AbsoluteToDocumentRect(rect, ZoomForClient(style));
    rect = frameView->DocumentToClientRect(rect);
  }

#pragma endregion

#pragma region Media queries

  css::MediaQueryMatcher &Document::GetMediaQueryMatcher() noexcept
  {
    if (!_mediaQueryMatcher)
    {
      _mediaQueryMatcher = css::MediaQueryMatcher::Create(*this);
    }
    return *_mediaQueryMatcher;
  }

  void Document::EvaluateMediaQueriesAndReportChanges() noexcept
  {
    if (!_mediaQueryMatcher)
    {
      return;
    }

    _mediaQueryMatcher->EvaluateAll();
  }

#pragma endregion

#pragma region XML Declaration

  ExceptionOr<void> Document::SetXMLVersion(DOMString version) noexcept
  {
    if (!xml::XMLDocumentParser::SupportsXMLVersion(version))
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    _xmlVersion = krys::move(version);
    return {};
  }

#pragma endregion

  void Document::DecrementReferencingNodeCount() noexcept
  {
    krys_debug_assert(_referencingNodeCount > 0);
    --_referencingNodeCount;
    if (!_referencingNodeCount && !GetRefCount())
    {
      PrepareToDeleteWithNoRefs();
      delete this;
    }
  }

  const krys::text::ICodec &Document::Encoding() const noexcept
  {
    if (_encoding)
    {
      return *_encoding;
    }
    static const krys::text::ICodec *utf8 = EncodingRegistry().Find(u8"utf-8");
    krys_debug_assert(utf8);
    return *utf8;
  }

  void Document::SetEncoding(const krys::text::ICodec &encoding) noexcept
  {
    _encoding = &encoding;
  }

  RefPtr<Element> Document::ElementForAccessKey(DOMStringView key) noexcept
  {
    RefPtr<Element> found;
    if (key.empty())
    {
      return found;
    }
    auto lowered = text::ToASCIILower(key);
    for (auto &node : dom::ComposedTreeDescendants(*this))
    {
      auto *element = DynamicDowncast<Element>(node);
      if (!element)
      {
        continue;
      }
      auto assigned = element->AssignedAccessKey();
      if (!assigned.empty() && text::ToASCIILower(DOMStringView(assigned)) == lowered)
      {
        found = ShareRefPtr(element);
      }
    }
    return found;
  }

  void Document::SetVisibilityHiddenDueToDismissal() noexcept
  {
    // 1. If document's visibility state equals visibilityState, then return.
    if (_visibilityHiddenDueToDismissal)
    {
      return;
    }
    bool wasVisible = VisibilityState() == html::DocumentVisibilityState::Visible;

    // 2. Set document's visibility state to visibilityState.
    _visibilityHiddenDueToDismissal = true;
    if (!wasVisible)
    {
      return;
    }

    // 3. (Skipped: there's no performance timeline for a VisibilityStateEntry.)
    // 4. (Skipped: there's no screen orientation.)
    // 5. (Skipped: there are no view transitions.)
    // 6. Run any page visibility change steps which may be defined in other specifications, with visibility
    //    state and document.
    //    (None of the specifications Krystal.Web implements defines any.)

    // 7. Fire an event named visibilitychange at document, with its bubbles attribute initialized to true.
    (void)dom::EventDispatcher::DispatchToTarget(*Event::Create(event_names::VisibilityChange, true, false),
                                                 this);
  }

  void Document::VisibilityStateChanged() noexcept
  {
    bool pageIsVisible = Frame() && Frame()->IsVisible();

    // https://w3c.github.io/page-visibility/#reacting-to-visibilitychange-changes
    if (!pageIsVisible)
    {
      _deferResizeEventForVisibilityChange = true;
    }

    html::EventLoop::Current().QueueTask(
      html::TaskSource::UserInteraction, *this,
      [protectedThis = ShareRef(*this)]
      {
        (void)dom::EventDispatcher::DispatchToTarget(
          *Event::Create(event_names::VisibilityChange, true, false), protectedThis.get());

        bool pageIsVisible = protectedThis->Frame() && protectedThis->Frame()->IsVisible();
        if (!pageIsVisible)
        {
          return;
        }

        protectedThis->_deferResizeEventForVisibilityChange = false;
        if (protectedThis->_needsDOMWindowResizeEvent || protectedThis->_needsVisualViewportResizeEvent)
        {
          protectedThis->ScheduleRenderingUpdate(RenderingUpdateStep::Resize);
        }
      });
  }

  const css::ParserContext &Document::CssParserContext() const noexcept
  {
    if (_cachedCSSParserContext == nullptr)
    {
      _cachedCSSParserContext = CreateUnique<css::ParserContext>(*this, net::Url {}, utf8_stringview {});
    }

    return *_cachedCSSParserContext;
  }

  void Document::SetSettings(Ref<Settings> settings) noexcept
  {
    _settings = krys::move(settings);
    InvalidateCachedCSSParserContext();
    _exposedComputedCSSPropertyIds = null;
    if (_fontSelector)
    {
      static_cast<css::CSSFontSelector &>(*_fontSelector).SettingsChanged();
    }
    ScheduleFullStyleRebuild();
  }

  i18n::Locale &Document::GetCachedLocale(utf8_stringview locale) const noexcept
  {
    utf8_string localeKey(locale);
    if (locale.empty() || !GetSettings().LangAttributeAwareFormControlUIEnabled)
    {
      localeKey = i18n::DefaultLanguage();
    }
    auto [it, isNewEntry] = _localeCache.try_emplace(localeKey);
    if (isNewEntry)
    {
      it->second = i18n::Locale::Create(localeKey);
    }
    return *it->second;
  }

  void Document::InvalidateCachedCSSParserContext() noexcept
  {
    _cachedCSSParserContext = nullptr;
  }

  void Document::DidInsertInDocumentShadowRoot(ShadowRoot &shadowRoot) noexcept
  {
    krys_debug_assert(shadowRoot.IsConnected());
    krys_debug_assert(std::ranges::none_of(_inDocumentShadowRoots, [&](const WeakPtr<ShadowRoot> &root)
                                           { return root.get() == &shadowRoot; }));
    _inDocumentShadowRoots.push_back(CreateWeakPtr(&shadowRoot));
  }

  void Document::DidRemoveInDocumentShadowRoot(ShadowRoot &shadowRoot) noexcept
  {
    std::erase_if(_inDocumentShadowRoots,
                  [&](const WeakPtr<ShadowRoot> &root) { return !root || root.get() == &shadowRoot; });
  }

  Element *Document::CSSTarget() const noexcept
  {
    return _cssTarget.get();
  }

  void Document::SetCSSTarget(Element *newTarget) noexcept
  {
    if (_cssTarget.get() == newTarget)
    {
      return;
    }

    Maybe<css::PseudoClassChangeInvalidation> oldInvalidation;
    if (auto *oldTarget = _cssTarget.get())
    {
      oldInvalidation.emplace(*oldTarget, css::SelectorPseudoClass::Target, false);
    }

    Maybe<css::PseudoClassChangeInvalidation> newInvalidation;
    if (newTarget)
    {
      newInvalidation.emplace(*newTarget, css::SelectorPseudoClass::Target, true);
    }
    _cssTarget = CreateWeakPtr(newTarget);
  }

  Element *Document::FindAnchor(DOMStringView name) const noexcept
  {
    if (name.empty())
    {
      return nullptr;
    }
    if (auto element = const_cast<Document *>(this)->GetElementById(name))
    {
      return element.get();
    }
    for (auto &node : dom::DescendantRange(const_cast<Document &>(*this)))
    {
      auto *anchor = DynamicDowncast<HTMLAnchorElement>(node);
      if (!anchor)
      {
        continue;
      }
      auto anchorName = anchor->GetAttribute(u8"name");
      if (!anchorName)
      {
        continue;
      }
      // Not in the specification: in quirks mode, names match ASCII case-insensitively, as in Chrome (see
      // DIFFERENCES.md).
      if (InQuirksMode() ? text::IsASCIICaselessEqual(DOMStringView(*anchorName), name) : *anchorName == name)
      {
        return anchor;
      }
    }
    return nullptr;
  }

  void Document::AddTopLayerElement(Element &element) noexcept
  {
    krys_assert(&element.NodeDocument() == this && !element.IsInTopLayer());
    KRYS_MAYBE_UNUSED auto result = _topLayerElements.insert(ShareRef(element));
    krys_assert(result.second);
  }

  void Document::RemoveTopLayerElement(Element &element) noexcept
  {
    krys_assert(&element.NodeDocument() == this && element.IsInTopLayer());
    Ref<Element> protectedElement = ShareRef(element);
    _topLayerPendingRemovals.erase(protectedElement);
    KRYS_MAYBE_UNUSED bool didRemove = _topLayerElements.erase(protectedElement);
    krys_assert(didRemove);
  }

  bool Document::IsPendingTopLayerRemoval(const Element &element) const noexcept
  {
    return element.IsInTopLayer()
           && _topLayerPendingRemovals.contains(ShareRef(const_cast<Element &>(element)));
  }

  void Document::AddPendingTopLayerRemoval(Element &element) noexcept
  {
    krys_assert(&element.NodeDocument() == this && element.IsInTopLayer());
    (void)_topLayerPendingRemovals.insert(ShareRef(element));
  }

  void Document::ProcessTopLayerRemovals() noexcept
  {
    List<Ref<Element>> pendingRemovals {_topLayerPendingRemovals.begin(), _topLayerPendingRemovals.end()};
    for (auto &element : pendingRemovals)
    {
      if (!element->IsInTopLayer() || !IsPendingTopLayerRemoval(*element))
      {
        continue;
      }

      const auto *style = element->BoxStyle();
      if (!style || style->Overlay() == css::computed::Overlay::None)
      {
        element->RemoveFromTopLayer();
      }
    }
  }

  HTMLDialogElement *Document::ActiveModalDialog() const noexcept
  {
    for (auto element = _topLayerElements.rbegin(); element != _topLayerElements.rend(); ++element)
    {
      if (auto *dialog = DynamicDowncast<HTMLDialogElement>(element->get()); dialog && dialog->IsModal())
      {
        return dialog;
      }
    }
    return nullptr;
  }

  void Document::AddOpenDialog(HTMLDialogElement &dialog) noexcept
  {
    krys_debug_assert(!_openDialogs.contains(ShareRef(dialog)));
    _openDialogs.insert(ShareRef(dialog));
  }

  void Document::RemoveOpenDialog(HTMLDialogElement &dialog) noexcept
  {
    _openDialogs.erase(ShareRef(dialog));
  }

  // https://html.spec.whatwg.org/multipage/interactive-elements.html#run-light-dismiss-activities
  void Document::HandleLightDismiss(const PointerEvent &event, Node &target) noexcept
  {
    krys_debug_assert(event.IsTrusted());

    // 1. Run light dismiss open popovers with event.
    // https://html.spec.whatwg.org/multipage/popover.html#light-dismiss-open-popovers
    // 1. Assert: event's isTrusted attribute is true.
    // 2. Let target be event's target.
    // 3. Let document be target's node document.
    // 4. If the result of running topmost auto or hint popover given document is null, then return.
    if (TopmostAutoOrHintPopover())
    {
      RefPtr<HTMLElement> ancestor = TopmostClickedPopover(target);
      // 5. If event's type is "pointerdown": set document's popover pointerdown target to the result of
      //    running topmost clicked popover given target.
      if (event.Type() == event_names::PointerDown)
      {
        _popoverPointerDownTarget = CreateWeakPtr(ancestor.get());
      }
      // 6. If event's type is "pointerup":
      else if (event.Type() == event_names::PointerUp)
      {
        // 6a. Let ancestor be the result of running topmost clicked popover given target.
        // 6b. Let sameTarget be true if ancestor is document's popover pointerdown target.
        bool sameTarget = ancestor.get() == _popoverPointerDownTarget.get();
        // 6c. Set document's popover pointerdown target to null.
        _popoverPointerDownTarget = nullptr;
        // 6d. If sameTarget is false, then return.
        // 6e. Run hide popovers until given document, ancestor, false, and true.
        if (sameTarget)
        {
          HideAllPopoversUntil(ancestor.get(), html::FocusPreviousElement::No, html::FireEvents::Yes);
        }
      }
    }

    // 2. Run light dismiss open dialogs with event.
    // https://html.spec.whatwg.org/multipage/interactive-elements.html#light-dismiss-open-dialogs
    // 1. Assert: event's isTrusted attribute is true.
    // 2. Let document be event's target's node document.
    // 3. If document's open dialogs list is empty, then return.
    if (_openDialogs.empty())
    {
      return;
    }

    // https://html.spec.whatwg.org/multipage/interactive-elements.html#nearest-clicked-dialog
    auto nearestClickedDialog = [&]() -> HTMLDialogElement *
    {
      // 1. Let target be event's target.
      // 2. If target is a dialog element, target has an open attribute, target's is modal is true, and
      //    event's clientX and clientY are outside the bounds of target, then return null.
      if (auto *dialog = DynamicDowncast<HTMLDialogElement>(target);
          dialog && dialog->Open() && dialog->IsModal())
      {
        auto bounds = dialog->BoundingClientRect();
        auto x = static_cast<float>(event.ClientX());
        auto y = static_cast<float>(event.ClientY());
        if (x < bounds.X() || x > bounds.MaxX() || y < bounds.Y() || y > bounds.MaxY())
        {
          return nullptr;
        }
      }
      // 3. Let currentNode be target.
      // 4. While currentNode is not null:
      // 4a. If currentNode is a dialog element and currentNode has an open attribute, then return
      // currentNode. 4b. Set currentNode to currentNode's parent in the flat tree. (Only elements can be
      // dialogs, so a non-element target starts from its parent.)
      auto *element = DynamicDowncast<Element>(target);
      for (element = element ? element : target.ParentElementInComposedTree(); element;
           element = element->ParentElementInComposedTree())
      {
        if (auto *dialog = DynamicDowncast<HTMLDialogElement>(*element); dialog && dialog->Open())
        {
          return dialog;
        }
      }

      // 5. Return null.
      return nullptr;
    };

    // 4. Let ancestor be the result of running nearest clicked dialog given event.
    RefPtr<HTMLDialogElement> ancestor = ShareRefPtr(nearestClickedDialog());

    // 5. If event's type is "pointerdown", then set document's dialog pointerdown target to ancestor.
    if (event.Type() == event_names::PointerDown)
    {
      _dialogPointerDownTarget = CreateWeakPtr(ancestor.get());
      return;
    }

    // 6. If event's type is "pointerup":
    if (event.Type() == event_names::PointerUp)
    {
      // 6a. Let sameTarget be true if ancestor is document's dialog pointerdown target.
      bool sameTarget = ancestor.get() == _dialogPointerDownTarget.get();

      // 6b. Set document's dialog pointerdown target to null.
      _dialogPointerDownTarget = nullptr;

      // 6c. If sameTarget is false, then return.
      if (!sameTarget)
      {
        return;
      }

      // 6d. Let topmostDialog be the last element of document's open dialogs list.
      Ref<HTMLDialogElement> topmostDialog = _openDialogs.back();

      // 6e. If ancestor is topmostDialog, then return.
      if (ancestor.get() == topmostDialog.get())
      {
        return;
      }

      // 6f. If topmostDialog's computed closed-by state is not Any, then return.
      if (topmostDialog->ComputedClosedByState() != HTMLDialogElement::ClosedByState::Any)
      {
        return;
      }

      // 6g. Assert: topmostDialog's close watcher is not null.
      // (Null in a document without a window.)
      // 6h. Request to close topmostDialog's close watcher with false.
      if (auto *closeWatcher = topmostDialog->GetCloseWatcher())
      {
        (void)closeWatcher->RequestToClose(false);
      }
    }
  }

  List<Ref<HTMLElement>> Document::ShowingAutoPopoverList() const noexcept
  {
    List<Ref<HTMLElement>> popovers;
    for (auto &element : _topLayerElements)
    {
      if (auto *popover = DynamicDowncast<HTMLElement>(element.get());
          popover && popover->IsPopoverShowing()
          && popover->GetPopoverData()->OpenedInPopoverMode() == html::PopoverState::Auto)
      {
        popovers.push_back(ShareRef(*popover));
      }
    }
    return popovers;
  }

  List<Ref<HTMLElement>> Document::ShowingHintPopoverList() const noexcept
  {
    List<Ref<HTMLElement>> popovers;
    for (auto &element : _topLayerElements)
    {
      if (auto *popover = DynamicDowncast<HTMLElement>(element.get());
          popover && popover->IsPopoverShowing()
          && popover->GetPopoverData()->OpenedInPopoverMode() == html::PopoverState::Hint)
      {
        popovers.push_back(ShareRef(*popover));
      }
    }
    return popovers;
  }

  // https://html.spec.whatwg.org/multipage/popover.html#topmost-auto-or-hint-popover
  HTMLElement *Document::TopmostAutoOrHintPopover() const noexcept
  {
    // 1. If document's showing hint popover list is not empty, then return document's showing hint popover
    //    list's last element.
    // 2. If document's showing auto popover list is not empty, then return document's showing auto popover
    //    list's last element.
    // 3. Return null.
    for (auto element = _topLayerElements.rbegin(); element != _topLayerElements.rend(); ++element)
    {
      if (auto *popover = DynamicDowncast<HTMLElement>(element->get());
          popover && popover->IsPopoverShowing()
          && popover->GetPopoverData()->OpenedInPopoverMode() == html::PopoverState::Hint)
      {
        return popover;
      }
    }
    auto autoPopovers = ShowingAutoPopoverList();
    return autoPopovers.empty() ? nullptr : autoPopovers.back().get();
  }

  // https://html.spec.whatwg.org/multipage/popover.html#hide-popovers-until
  void Document::HideAllPopoversUntil(HTMLElement *endpoint, html::FocusPreviousElement focusPreviousElement,
                                      html::FireEvents fireEvents) noexcept
  {
    // 1. Let endpointIsHint be true if document's showing hint popover list contains endpoint; otherwise
    //    false.
    auto hintPopovers = ShowingHintPopoverList();
    bool endpointIsHint =
      endpoint
      && std::ranges::find(hintPopovers, endpoint, [](auto &popover) { return popover.get(); })
           != hintPopovers.end();

    // 2. Run hide popover stack until given document, endpoint, Hint, focusPreviousElement, and fireEvents.
    HidePopoverStackUntil(endpoint, html::PopoverState::Hint, focusPreviousElement, fireEvents);

    // 3. Let autoEndpoint be endpoint.
    RefPtr<HTMLElement> autoEndpoint = ShareRefPtr(endpoint);
    // 4. If endpointIsHint is true, then set autoEndpoint to document's hint stack parent.
    if (endpointIsHint)
    {
      autoEndpoint = ShareRefPtr(HintStackParent());
    }
    // 5. Run hide popover stack until given document, autoEndpoint, Auto, focusPreviousElement, and
    //    fireEvents.
    HidePopoverStackUntil(autoEndpoint.get(), html::PopoverState::Auto, focusPreviousElement, fireEvents);
  }

  // https://html.spec.whatwg.org/multipage/popover.html#hide-popover-stack-until
  void Document::HidePopoverStackUntil(HTMLElement *endpoint, html::PopoverState stackType,
                                       html::FocusPreviousElement focusPreviousElement,
                                       html::FireEvents fireEvents) noexcept
  {
    krys_debug_assert(stackType == html::PopoverState::Auto || stackType == html::PopoverState::Hint);
    // 1. Let popoverList be document's showing auto popover list if stackType is Auto; otherwise document's
    //    showing hint popover list.
    auto popoverList =
      stackType == html::PopoverState::Auto ? ShowingAutoPopoverList() : ShowingHintPopoverList();

    // 2. Let lastHideIndex be 0 if popoverList does not contain endpoint; otherwise the index of endpoint in
    //    popoverList plus 1.
    // 3. Let toHide be a slice of popoverList from lastHideIndex, in reverse order.
    // 4. Let toRemain be a slice of popoverList from 0 to lastHideIndex.
    auto endpointIt = std::ranges::find(popoverList, endpoint, [](auto &popover) { return popover.get(); });
    auto lastHideIndex =
      endpointIt == popoverList.end() ? 0uz : static_cast<size_t>(endpointIt - popoverList.begin()) + 1;
    List<Ref<HTMLElement>> toHide {popoverList.rbegin(), popoverList.rend() - lastHideIndex};
    List<Ref<HTMLElement>> toRemain {popoverList.begin(), popoverList.begin() + lastHideIndex};

    // 5. For each popover of toHide: run the hide popover algorithm given popover, focusPreviousElement,
    //    fireEvents, false, and null.
    for (auto &popover : toHide)
    {
      (void)popover->HidePopoverInternal(focusPreviousElement, fireEvents, false, nullptr);
    }

    // 6. Let newPopoverList be document's showing auto popover list if stackType is Auto; otherwise
    //    document's showing hint popover list.
    // 7. Let toCheck be newPopoverList in reverse order.
    auto newPopoverList =
      stackType == html::PopoverState::Auto ? ShowingAutoPopoverList() : ShowingHintPopoverList();
    // 8. For each popover of toCheck:
    for (auto popover = newPopoverList.rbegin(); popover != newPopoverList.rend(); ++popover)
    {
      // 8a. If toRemain contains popover, then continue.
      if (std::ranges::find(toRemain, *popover) != toRemain.end())
      {
        continue;
      }
      // 8b. Run the hide popover algorithm given popover, focusPreviousElement, false, false, and null.
      (void)(*popover)->HidePopoverInternal(focusPreviousElement, html::FireEvents::No, false, nullptr);
    }
  }

  // https://html.spec.whatwg.org/multipage/popover.html#topmost-clicked-popover
  RefPtr<HTMLElement> Document::TopmostClickedPopover(Node &node) const noexcept
  {
    auto *startElement = DynamicDowncast<Element>(node);
    if (!startElement)
    {
      startElement = node.ParentElementInComposedTree();
    }

    // 1. Let clickedPopover be the result of running nearest inclusive open popover given node.
    // 2. Let targetPopover be the result of running nearest inclusive target popover given node.
    // https://html.spec.whatwg.org/multipage/popover.html#nearest-inclusive-open-popover
    // https://html.spec.whatwg.org/multipage/popover.html#nearest-inclusive-target-popover
    // (Both walk the flat tree up from node, so they're found together.)
    HTMLElement *clickedPopover = nullptr;
    RefPtr<HTMLElement> targetPopover;
    for (auto *element = startElement; element && (!clickedPopover || !targetPopover);
         element = element->ParentElementInComposedTree())
    {
      auto *htmlElement = DynamicDowncast<HTMLElement>(*element);
      if (!htmlElement)
      {
        continue;
      }
      // If currentNode's opened in popover mode is "auto" or "hint", and currentNode's popover visibility
      // state is showing, then return currentNode.
      if (!clickedPopover && htmlElement->IsPopoverShowing()
          && htmlElement->GetPopoverData()->OpenedInPopoverMode() != html::PopoverState::None)
      {
        clickedPopover = htmlElement;
      }
      // A select's picker is as much its target as a button's popover is.
      if (auto *select = DynamicDowncast<HTMLSelectElement>(*htmlElement);
          select && select->IsPickerOpen() && !targetPopover)
      {
        targetPopover = ShareRefPtr(select->SelectPopover());
      }
      // Let targetPopover be currentNode's target popover. If targetPopover is not null and targetPopover's
      // popover attribute is in the Auto state or the Hint state, and targetPopover's popover visibility
      // state is showing, then return targetPopover.
      if (!targetPopover)
      {
        auto popover = TargetPopover(*htmlElement);
        if (popover && popover->IsPopoverShowing()
            && (popover->GetPopoverState() == html::PopoverState::Auto
                || popover->GetPopoverState() == html::PopoverState::Hint))
        {
          targetPopover = krys::move(popover);
        }
      }
    }

    // https://html.spec.whatwg.org/multipage/popover.html#get-the-popover-stack-position
    auto autoPopovers = ShowingAutoPopoverList();
    auto hintPopovers = ShowingHintPopoverList();
    auto stackPosition = [&](HTMLElement *popover) -> size_t
    {
      // 1. Let hintList be popover's node document's showing hint popover list.
      // 2. Let autoList be popover's node document's showing auto popover list.
      if (!popover)
      {
        return 0;
      }
      auto byPointer = [](auto &element)
      {
        return element.get();
      };
      // 3. If popover is in hintList, then return the index of popover in hintList + the size of autoList +
      //    1.
      if (auto it = std::ranges::find(hintPopovers, popover, byPointer); it != hintPopovers.end())
      {
        return static_cast<size_t>(it - hintPopovers.begin()) + autoPopovers.size() + 1;
      }
      // 4. If popover is in autoList, then return the index of popover in autoList + 1.
      if (auto it = std::ranges::find(autoPopovers, popover, byPointer); it != autoPopovers.end())
      {
        return static_cast<size_t>(it - autoPopovers.begin()) + 1;
      }
      // 5. Return 0.
      return 0;
    };
    // 3. If the result of getting the popover stack position given clickedPopover is greater than the result
    //    of getting the popover stack position given targetPopover, then return clickedPopover.
    if (stackPosition(clickedPopover) > stackPosition(targetPopover.get()))
    {
      return ShareRefPtr(clickedPopover);
    }
    // 4. Return targetPopover.
    return targetPopover;
  }

  HTMLElement *Document::HintStackParent() const noexcept
  {
    return _hintStackParent.get();
  }

  void Document::SetHintStackParent(HTMLElement *element) noexcept
  {
    _hintStackParent = CreateWeakPtr(element);
  }

  bool Document::HaveStylesheetsLoaded() const noexcept
  {
    return !const_cast<Document *>(this)->TreeScopeStyle().PendingSheets().Any() || _ignorePendingStylesheets;
  }

  void Document::DidRemoveAllPendingStylesheet() noexcept
  {
    // (No scripts wait for style sheets, as scripting isn't planned; see OVERVIEW.md.)
    if (!_gotoAnchorNeededAfterStylesheetsLoad || !View())
    {
      return;
    }

    // https://html.spec.whatwg.org/multipage/browsing-the-web.html#try-to-scroll-to-the-fragment
    html::EventLoop::Current().QueueTask(html::TaskSource::Networking, *this,
                                         [protectedThis = ShareRef(*this), this]
                                         {
                                           auto *frameView = View();
                                           if (!frameView)
                                           {
                                             return;
                                           }
                                           if (!HaveStylesheetsLoaded())
                                           {
                                             _gotoAnchorNeededAfterStylesheetsLoad = true;
                                             return;
                                           }
                                           _gotoAnchorNeededAfterStylesheetsLoad = false;
                                           (void)frameView->ScrollToFragment(_url);
                                         });
  }

  bool Document::IsFullyActive() const noexcept
  {
    // A Document d is fully active if d is the active document of a navigable navigable, and either navigable
    // is a top-level traversable or navigable's container document is fully active.
    return _frame && _frame->Document() == this;
  }

  HighlightRegistry *Document::HighlightRegistryIfExists() const noexcept
  {
    return _highlightRegistry.get();
  }

  HighlightRegistry &Document::FragmentHighlightRegistry() noexcept
  {
    if (!_fragmentHighlightRegistry)
    {
      _fragmentHighlightRegistry = HighlightRegistry::Create(*this);
    }
    return *_fragmentHighlightRegistry;
  }

  HighlightRegistry *Document::FragmentHighlightRegistryIfExists() const noexcept
  {
    return _fragmentHighlightRegistry.get();
  }

  bool Document::HasHighlight() const noexcept
  {
    return (_highlightRegistry && !_highlightRegistry->IsEmpty())
           || (_fragmentHighlightRegistry && !_fragmentHighlightRegistry->IsEmpty());
  }

  void Document::UpdateHighlightPositions() noexcept
  {
    List<WeakPtr<css::HighlightRange>> highlightRanges;
    if (_highlightRegistry)
    {
      CollectHighlightRangesFromRegister(highlightRanges, *_highlightRegistry);
    }
    if (_fragmentHighlightRegistry)
    {
      CollectHighlightRangesFromRegister(highlightRanges, *_fragmentHighlightRegistry);
    }

    for (auto &weakRangeData : highlightRanges)
    {
      RefPtr<css::HighlightRange> highlightRange = ShareRefPtr(weakRangeData.get());
      if (!highlightRange)
      {
        continue;
      }

      VisibleSelection visibleSelection(dom::CreateSimpleRange(highlightRange->Range()));
      auto startPosition = visibleSelection.VisibleStart().DeepEquivalent();
      auto endPosition = visibleSelection.VisibleEnd().DeepEquivalent();
      if (!weakRangeData.get())
      {
        continue;
      }

      if (auto simpleRange =
            dom::CreateSimpleRange(highlightRange->StartPosition(), highlightRange->EndPosition()))
      {
        if (auto init = dom::StaticRangeInit::Create(simpleRange->Start, simpleRange->End);
            !init.HasException())
        {
          Highlight::RepaintRange(*CreateRef<dom::StaticRange>(init.ReleaseValue()));
        }
      }

      if (!startPosition.IsNull())
      {
        highlightRange->SetStartPosition(krys::move(startPosition));
      }
      if (!endPosition.IsNull())
      {
        highlightRange->SetEndPosition(krys::move(endPosition));
      }

      Highlight::RepaintRange(highlightRange->Range());
    }
  }

  void Document::FinishedParsing() noexcept
  {
    // https://html.spec.whatwg.org/multipage/parsing.html#the-end
    Ref<Document> protectedThis = ShareRef(*this);
    bool wasLoading = _parsing || _currentDocumentReadiness == html::DocumentReadyState::Loading;
    SetParsing(false);

    if (wasLoading)
    {
      // Update the current document readiness to "interactive", then fire DOMContentLoaded at the Document,
      // with its bubbles attribute initialized to true.
      dom::DocumentAlgorithms::UpdateCurrentDocumentReadiness(*this, html::DocumentReadyState::Interactive);
      if (_loadTiming.DOMContentLoadedEventStartTime == 0ms)
      {
        _loadTiming.DOMContentLoadedEventStartTime =
          _domWindow ? _domWindow->NowTimestamp() : DOMHighResTimeStamp {};
        auto event = Event::Create(event_names::DOMContentLoaded, true, false);
        (void)dom::EventDispatcher::DispatchToTarget(*event, this);
        _loadTiming.DOMContentLoadedEventEndTime =
          _domWindow ? _domWindow->NowTimestamp() : DOMHighResTimeStamp {};
      }
    }

    if (auto *frame = Frame())
    {
      frame->Loader().FinishedParsing();
    }
  }

  const css::ComputedStyle *Document::InitialContainingBlockStyle() const noexcept
  {
    if (!_initialContainingBlockStyle)
    {
      _initialContainingBlockStyle = css::ComputedStyle::ClonePtr(css::InitialContainingBlockStyleFor(*this));
    }
    return _initialContainingBlockStyle.get();
  }

  List<Ref<Element>> Document::QueryContainers() const noexcept
  {
    return _queryContainers.Items();
  }

  static void SetIsIn(WeakSet<Element> &elements, Element &element, bool isIn) noexcept
  {
    if (isIn)
    {
      elements.Add(element);
    }
    else
    {
      elements.Remove(element);
    }
  }

  void Document::SetIsQueryContainer(Element &element, bool isContainer) noexcept
  {
    SetIsIn(_queryContainers, element, isContainer);
  }

  List<Ref<Element>> Document::NamedAnchors() const noexcept
  {
    return _namedAnchors.Items();
  }

  void Document::SetIsNamedAnchor(Element &element, bool isAnchor) noexcept
  {
    SetIsIn(_namedAnchors, element, isAnchor);
  }

  List<Ref<Element>> Document::PositionTryElements() const noexcept
  {
    return _positionTryElements.Items();
  }

  void Document::SetHasPositionTryFallbacks(Element &element, bool hasFallbacks) noexcept
  {
    SetIsIn(_positionTryElements, element, hasFallbacks);
  }

  const css::ComputedStyle &Document::RenderViewStyle() const noexcept
  {
    if (_renderViewStyle)
    {
      return *_renderViewStyle;
    }
    return *InitialContainingBlockStyle();
  }

  void Document::ResolveStyle(ResolveStyleType type) noexcept
  {
    if (_inStyleRecalc)
    {
      return;
    }

    auto pendingUserAgentShadowTreeUpdates = _elementsWithPendingUserAgentShadowTreeUpdates.WeakItems();
    for (auto &weakElement : pendingUserAgentShadowTreeUpdates)
    {
      if (RefPtr<Element> element = ShareRefPtr(weakElement.get()))
      {
        element->UpdateUserAgentShadowTree();
      }
    }

    TreeScopeStyle().FlushPendingUpdate();
    if (auto *frameView = View())
    {
      frameView->WillRecalcStyle();
    }

    {
      css::PostResolutionCallbackDisabler disabler(*this);

      _inStyleRecalc = true;

      if (_needsFullStyleRebuild)
      {
        type = ResolveStyleType::Rebuild;
      }

      if (type == ResolveStyleType::Rebuild)
      {
        // Style resolution sets it again if it leaves elements unstyled.
        _hasNodesWithMissingStyle = false;

        auto newStyle = css::InitialContainingBlockStyleFor(*this);

        auto documentChanges = _initialContainingBlockStyle
                                 ? css::DetermineChanges(newStyle, *_initialContainingBlockStyle)
                                 : EnumSet<css::StyleChange> {css::StyleChange::Renderer};
        if (!documentChanges.empty())
        {
          _initialContainingBlockStyle = css::ComputedStyle::ClonePtr(newStyle);
          // The used style may end up differing from the computed style due to propagation of properties from
          // elements.
          _renderViewStyle = css::ComputedStyle::ClonePtr(newStyle);
          if (_renderView)
          {
            _renderView->SetStyle(krys::move(newStyle));
          }
        }

        if (auto documentElement = DocumentElement())
        {
          documentElement->InvalidateStyleForSubtree();
        }
      }

      {
        css::StyleTreeResolver resolver(*this, krys::move(_pendingRenderTreeUpdate));
        auto styleUpdate = resolver.Resolve();

        while (resolver.NeedsInterleavedLayout())
        {
          if (styleUpdate)
          {
            SetForScope interleavedLayoutScope(_isInStyleInterleavedLayout, true);

            UpdateRenderTree(krys::move(styleUpdate));

            if (auto *frameView = View(); frameView && frameView->LayoutContext().NeedsLayout())
            {
              frameView->LayoutContext().InterleavedLayout();
            }
          }

          styleUpdate = resolver.Resolve();
        }

        SetHasValidStyle();
        ClearChildNeedsStyleRecalc();
        UnscheduleStyleRecalc();

        _inStyleRecalc = false;

        if (_fontLoader)
        {
          _fontLoader->LoadPendingFonts();
        }

        if (styleUpdate)
        {
          UpdateRenderTree(krys::move(styleUpdate));
        }
      }

      if (auto *frameView = View())
      {
        (void)frameView->LayoutContext().UpdateCompositingLayersAfterStyleChange();

        if (frameView->LayoutContext().NeedsLayout())
        {
          frameView->LayoutContext().ScheduleLayout();
        }
      }
    }

    if (auto *styleOriginatedTimelinesController = GetStyleOriginatedTimelinesController())
    {
      styleOriginatedTimelinesController->DocumentDidResolveStyle();
    }
  }

  bool Document::UpdateStyleIfNeeded() noexcept
  {
    TreeScopeStyle().FlushPendingUpdate();

    if (!NeedsStyleRecalc())
    {
      return false;
    }

    ResolveStyle();
    if (auto *view = View())
    {
      view->OutdateFragmentStyles();
    }
    return true;
  }

  bool Document::NeedsStyleRecalc() const noexcept
  {
    if (_needsFullStyleRebuild)
    {
      return true;
    }

    if (ChildNeedsStyleRecalc())
    {
      return true;
    }

    if (_pendingRenderTreeUpdate)
    {
      return true;
    }

    if (TreeScopeStyle().HasPendingUpdate())
    {
      return true;
    }

    return false;
  }

  bool Document::HasPendingStyleRecalc() const noexcept
  {
    return NeedsStyleRecalc() && !_inStyleRecalc;
  }

  bool Document::HasPendingFullStyleRebuild() const noexcept
  {
    return HasPendingStyleRecalc() && _needsFullStyleRebuild;
  }

  void Document::ScheduleFullStyleRebuild() noexcept
  {
    _needsFullStyleRebuild = true;
    ScheduleStyleRecalc();
  }

  void Document::ScheduleStyleRecalc() noexcept
  {
    if (_styleRecalcTimer.IsActive())
    {
      return;
    }

    krys_debug_assert(ChildNeedsStyleRecalc() || _needsFullStyleRebuild);

    _styleRecalcTimer.StartOneShot({});

    // Any change repaints the whole page, so a style change needs a rendering update to paint it.
    // FIXME: Scheduled by the repaints instead (the layer flush), once there's repaint tracking.
    ScheduleRenderingUpdate({});
  }

  void Document::UnscheduleStyleRecalc() noexcept
  {
    krys_debug_assert(!ChildNeedsStyleRecalc());

    _styleRecalcTimer.Stop();
    _needsFullStyleRebuild = false;
  }

  void Document::AddElementWithPendingUserAgentShadowTreeUpdate(Element &element) noexcept
  {
    krys_debug_assert(&element.NodeDocument() == this);
    krys_debug_assert(!HasElementWithPendingUserAgentShadowTreeUpdate(element));
    _elementsWithPendingUserAgentShadowTreeUpdates.Add(element);
  }

  void Document::RemoveElementWithPendingUserAgentShadowTreeUpdate(Element &element) noexcept
  {
    krys_debug_assert(&element.NodeDocument() == this);
    _elementsWithPendingUserAgentShadowTreeUpdates.Remove(element);
  }

  bool Document::HasElementWithPendingUserAgentShadowTreeUpdate(Element &element) const noexcept
  {
    return _elementsWithPendingUserAgentShadowTreeUpdates.Contains(element);
  }

  UniquePtr<css::ComputedStyle> Document::StyleForElementIgnoringPendingStylesheets(
    Element &element, const css::ComputedStyle *parentStyle,
    const Maybe<css::PseudoElementIdentifier> &pseudoElementIdentifier) noexcept
  {
    krys_debug_assert(&element.NodeDocument() == this);
    krys_debug_assert(!pseudoElementIdentifier || parentStyle);
    krys_debug_assert(css::PostResolutionCallbacksAreSuspended());

    Maybe<css::ComputedStyle> updatedDocumentStyle;
    if (!parentStyle && _needsFullStyleRebuild)
    {
      updatedDocumentStyle.emplace(css::InitialContainingBlockStyleFor(*this));
      parentStyle = &*updatedDocumentStyle;
    }

    SetForScope change(_ignorePendingStylesheets, true);
    auto resolver = ShareRef(css::TreeScopeStyle::ForNode(element).GetResolver());

    auto elementStyle = resolver->StyleForElement(element, {parentStyle});
    if (pseudoElementIdentifier)
    {
      auto type = pseudoElementIdentifier->Type;
      if ((type == css::PseudoElementType::FirstLetter || type == css::PseudoElementType::FirstLine)
          && elementStyle.Style && !css::SupportsFirstLineAndLetterPseudoElement(*elementStyle.Style))
      {
        return {};
      }

      auto style = resolver->StyleForPseudoElement(
        element, css::PseudoElementRequest(*pseudoElementIdentifier), {parentStyle});
      if (!style)
      {
        return nullptr;
      }
      return krys::move(style->Style);
    }

    if (elementStyle.Relations)
    {
      auto emptyUpdate = CreateUnique<css::StyleUpdate>(*this);
      css::CommitRelations(krys::move(elementStyle.Relations), *emptyUpdate);
    }

    return krys::move(elementStyle.Style);
  }

  css::CSSFontSelector &Document::GetFontSelector() const noexcept
  {
    if (!_fontSelector)
    {
      auto &document = const_cast<Document &>(*this);
      _fontSelector = css::CSSFontSelector::Create(document);
      _fontSelector->RegisterForInvalidationCallbacks(document);
    }
    return static_cast<css::CSSFontSelector &>(*_fontSelector);
  }

  css::CSSFontSelector *Document::FontSelectorIfExists() const noexcept
  {
    return static_cast<css::CSSFontSelector *>(_fontSelector.get());
  }

  css::DocumentFontLoader &Document::GetFontLoader() const noexcept
  {
    if (!_fontLoader)
    {
      _fontLoader =
        UniquePtr<css::DocumentFontLoader>(new css::DocumentFontLoader(const_cast<Document &>(*this)));
      // A loader made while the document is suspended waits for it to resume too.
      if (_isSuspended)
      {
        _fontLoader->SuspendFontLoading();
      }
    }
    return *_fontLoader;
  }

  RefPtr<FontLoadRequest> Document::GetFontLoadRequest(utf8_stringview url,
                                                       bool isInitiatingElementInUserAgentShadowTree) noexcept
  {
    CachedResourceHandle<CachedFont> cachedFont =
      GetFontLoader().GetCachedFont(CompleteUrl(url), isInitiatingElementInUserAgentShadowTree);
    if (!cachedFont)
    {
      return nullptr;
    }
    return CachedFontLoadRequest::Create(*cachedFont);
  }

  void Document::BeginLoadingFontSoon(FontLoadRequest &request) noexcept
  {
    CachedResourceHandle<CachedFont> font = &Downcast<CachedFontLoadRequest>(request).GetCachedFont();
    GetFontLoader().BeginLoadingFontSoon(*font);
  }

  void Document::SuspendFontLoading() noexcept
  {
    if (_fontLoader)
    {
      _fontLoader->SuspendFontLoading();
    }
  }

  void Document::FontsNeedUpdate(FontSelector &) noexcept
  {
    InvalidateMatchedPropertiesCacheAndForceStyleRecalc();
  }

  void Document::InvalidateMatchedPropertiesCacheAndForceStyleRecalc() noexcept
  {
    TreeScopeStyle().InvalidateMatchedDeclarationsCache();

    ScheduleFullStyleRebuild();
  }

  DocumentTimeline *Document::ExistingTimeline() const noexcept
  {
    return _timeline.get();
  }

  void Document::AddListenerTypeIfNeeded(const DOMStringAtom &type) noexcept
  {
    if (type == event_names::AnimationIteration)
    {
      _hasAnimationIterationListener = true;
    }
    else if (type == event_names::PointerMove)
    {
      _hasPointerMoveListener = true;
    }
    else if (type == event_names::PointerRawUpdate)
    {
      _hasPointerRawUpdateListener = true;
    }

    // Touches dispatch pointer events as well as touch events.
    if (type == event_names::TouchStart || type == event_names::TouchMove || type == event_names::TouchEnd
        || type == event_names::TouchCancel || type == event_names::PointerDown
        || type == event_names::PointerUp || type == event_names::PointerMove
        || type == event_names::PointerRawUpdate || type == event_names::PointerCancel
        || type == event_names::PointerOver || type == event_names::PointerOut
        || type == event_names::PointerEnter || type == event_names::PointerLeave
        || type == event_names::GotPointerCapture || type == event_names::LostPointerCapture)
    {
      _hasTouchRelatedListener = true;
    }
  }

  void Document::AddOwnerTreeLiveCollectionCache(dom::LiveCollection &collection) noexcept
  {
    _ownerTreeLiveCollectionCaches.push_back(&collection);
  }

  void Document::RemoveOwnerTreeLiveCollectionCache(dom::LiveCollection &collection) noexcept
  {
    auto it = std::ranges::find(_ownerTreeLiveCollectionCaches, &collection);
    krys_debug_assert(it != _ownerTreeLiveCollectionCaches.end());
    *it = _ownerTreeLiveCollectionCaches.back();
    _ownerTreeLiveCollectionCaches.pop_back();
  }

  void Document::InvalidateOwnerTreeLiveCollectionCaches() noexcept
  {
    // Last first: each removes itself, which moves the last into its place.
    for (auto i = _ownerTreeLiveCollectionCaches.size(); i-- > 0;)
    {
      _ownerTreeLiveCollectionCaches[i]->InvalidateCache();
    }
  }

  void Document::InvalidateOwnerTreeLiveCollectionCachesForAttribute(DOMStringView localName) noexcept
  {
    // Last first: each that forgets its items removes itself, which moves the last into its place.
    for (auto i = _ownerTreeLiveCollectionCaches.size(); i-- > 0;)
    {
      _ownerTreeLiveCollectionCaches[i]->InvalidateCacheForAttribute(localName);
    }
  }

  bool Document::HasLiveCollectionCaches() const noexcept
  {
    return std::ranges::any_of(_liveCollectionCacheCounts, [](uint32 count) { return count != 0; });
  }

  bool Document::HasLiveCollectionCachesForAttribute(DOMStringView localName) const noexcept
  {
    for (size_t i = 0; i < _liveCollectionCacheCounts.size(); ++i)
    {
      if (_liveCollectionCacheCounts[i]
          && dom::LiveCollectionDependsOnAttribute(static_cast<dom::LiveCollectionInvalidation>(i),
                                                   localName))
      {
        return true;
      }
    }
    return false;
  }

  List<RefPtr<WebAnimation>>
    Document::MatchingAnimations(KRYS_NOESCAPE const Func<bool(Element &)> &function) noexcept
  {
    // For the list of animations to be current, we need to account for any pending CSS changes, such as
    // updates to CSS Animations and CSS Transitions. This requires updating layout as well since resolving
    // layout-dependent media queries could yield animations.
    (void)UpdateStyleIfNeeded();

    List<RefPtr<WebAnimation>> animations;

    auto effectCanBeListed = [&](AnimationEffect *effect)
    {
      if (auto *keyframeEffect = DynamicDowncast<KeyframeEffect>(effect))
      {
        RefPtr target = ShareRefPtr(keyframeEffect->Target());
        return target && target->IsConnected() && &target->NodeDocument() == this && function(*target);
      }

      return false;
    };

    for (auto *animation : WebAnimation::Instances())
    {
      if (animation->IsRelevant() && effectCanBeListed(animation->Effect()))
      {
        animations.push_back(ShareRefPtr(animation));
      }
    }

    std::ranges::stable_sort(animations, [](const auto &lhs, const auto &rhs)
                             { return CompareAnimationsByCompositeOrder(*lhs, *rhs); });

    return animations;
  }

  AnimationTimelinesController &Document::EnsureTimelinesController() noexcept
  {
    if (!_timelinesController)
    {
      _timelinesController = CreateUnique<AnimationTimelinesController>(*this);
    }
    return *_timelinesController;
  }

  css::StyleOriginatedTimelinesController &Document::EnsureStyleOriginatedTimelinesController() noexcept
  {
    if (!_styleOriginatedTimelinesController)
    {
      _styleOriginatedTimelinesController = CreateUnique<css::StyleOriginatedTimelinesController>();
    }
    return *_styleOriginatedTimelinesController;
  }

  void Document::UpdateAnimationsAndSendEvents() noexcept
  {
    if (auto *svgExtensions = SVGExtensionsIfExists())
    {
      svgExtensions->ServiceAnimations();
    }

    auto *window = Window();
    if (!window)
    {
      return;
    }

    if (auto *timelinesController = TimelinesController())
    {
      timelinesController->UpdateAnimationsAndSendEvents(Seconds {window->FrozenNowTimestamp()});
    }
  }

  void Document::RunPostRenderingUpdateAnimationTasks() noexcept
  {
    if (auto *timelinesController = TimelinesController())
    {
      timelinesController->RunPostRenderingUpdateTasks();
    }
  }

  void Document::ServiceCaretAnimation() noexcept
  {
    _selection->GetCaretAnimator().ServiceCaretAnimation();
  }

  void Document::KeyframesRuleDidChange(const CSSOMString &name) noexcept
  {
    for (auto *animation : WebAnimation::Instances())
    {
      auto *cssAnimation = DynamicDowncast<css::CSSAnimation>(animation);
      if (!cssAnimation || !cssAnimation->IsRelevant())
      {
        continue;
      }

      if (cssAnimation->AnimationName().View() != name)
      {
        continue;
      }

      auto owningElement = cssAnimation->OwningElement();
      if (!owningElement || !owningElement->Element.IsConnected()
          || &owningElement->Element.NodeDocument() != this)
      {
        continue;
      }

      cssAnimation->KeyframesRuleDidChange();
    }
  }

  const FixedList<css::PropertyId> &Document::ExposedComputedCSSPropertyIds() noexcept
  {
    if (!_exposedComputedCSSPropertyIds.has_value())
    {
      List<css::PropertyId> exposed;
      for (auto property : css::ComputedPropertyIds)
      {
        if (css::IsExposed(property))
        {
          exposed.push_back(property);
        }
      }
      auto &ids = _exposedComputedCSSPropertyIds.emplace(exposed.size());
      std::ranges::copy(exposed, ids.begin());
    }
    return *_exposedComputedCSSPropertyIds;
  }

  Colour Document::ActiveLinkColor(const css::ComputedStyle &style) const noexcept
  {
    if (_activeLinkColor.IsValid())
    {
      return _activeLinkColor;
    }
    return css::specified::ColorFromKeyword(css::KeywordId::WebkitActivelink, StyleColorOptions(&style));
  }

  void Document::ResetLinkColor() noexcept
  {
    _linkColor = {};
  }

  void Document::ResetActiveLinkColor() noexcept
  {
    _activeLinkColor = {};
  }

  EnumSet<css::computed::ColorSchemeValue>
    Document::ResolvedColorScheme(const css::ComputedStyle *style) const noexcept
  {
    bool isNormal = !style || style->ColorScheme().IsNormal();
    return isNormal ? _colorScheme : style->ColorScheme().GetColorScheme();
  }

  bool Document::UseDarkAppearance(const css::ComputedStyle *style) const noexcept
  {
    auto colorScheme = ResolvedColorScheme(style);

    if (colorScheme.contains(css::computed::ColorSchemeValue::Dark)
        && !colorScheme.contains(css::computed::ColorSchemeValue::Light))
    {
      return true;
    }

    bool pageUsesDarkAppearance = false;
    if (auto *documentFrame = Frame())
    {
      pageUsesDarkAppearance = documentFrame->UseDarkAppearance();
    }

    if (GetSettings().UseSystemAppearance)
    {
      return pageUsesDarkAppearance;
    }

    if (colorScheme.contains(css::computed::ColorSchemeValue::Dark))
    {
      return pageUsesDarkAppearance;
    }

    return false;
  }

  css::ColorOptions Document::StyleColorOptions(const css::ComputedStyle *style) const noexcept
  {
    auto options = css::ColorOptions {};
    if (GetSettings().UseSystemAppearance)
    {
      options |= css::ColorOption::UseSystemAppearance;
    }
    if (UseDarkAppearance(style))
    {
      options |= css::ColorOption::UseDarkAppearance;
    }
    return options;
  }

  void Document::ProcessColorScheme(DOMStringView colorSchemeString) noexcept
  {
    EnumSet<css::computed::ColorSchemeValue> colorScheme;
    bool allowsTransformations = true;
    bool autoEncountered = false;

    ProcessColorSchemeString(colorSchemeString,
                             [&](DOMStringView key)
                             {
                               if (text::IsASCIICaselessEqual(key, u8"auto"))
                               {
                                 colorScheme = {};
                                 allowsTransformations = true;
                                 autoEncountered = true;
                                 return;
                               }

                               if (autoEncountered)
                               {
                                 return;
                               }

                               if (text::IsASCIICaselessEqual(key, u8"light"))
                               {
                                 colorScheme.Add(css::computed::ColorSchemeValue::Light);
                               }
                               else if (text::IsASCIICaselessEqual(key, u8"dark"))
                               {
                                 colorScheme.Add(css::computed::ColorSchemeValue::Dark);
                               }
                               else if (text::IsASCIICaselessEqual(key, u8"only"))
                               {
                                 allowsTransformations = false;
                               }
                             });

    // A lone `only` is taken as `only light`.
    if (colorScheme.empty() && !allowsTransformations)
    {
      colorScheme.Add(css::computed::ColorSchemeValue::Light);
    }

    _colorScheme = colorScheme;

    if (auto *frame = Frame())
    {
      frame->UpdateStyleAfterChangeInEnvironment();
    }
  }

  void Document::MetaElementColorSchemeChanged() noexcept
  {
    // To obtain a page's supported color-schemes:
    // https://html.spec.whatwg.org/multipage/semantics.html#meta-color-scheme
    auto &context = CssParserContext();

    // 1. Let candidate elements be the list of all meta elements that meet the following criteria, in tree
    //    order: the element is in a document tree; the element has a name attribute, whose value is an ASCII
    //    case-insensitive match for color-scheme; and the element has a content attribute.
    // 2. For each element in candidate elements:
    // 2a. Let parsed be the result of parsing a list of component values given the value of element's
    //     content attribute.
    // 2b. If parsed is a valid CSS 'color-scheme' property value, then return parsed.
    auto parseColorScheme = [&](const HTMLMetaElement &metaElement) -> Maybe<css::specified::ColorScheme>
    {
      auto nameValue = metaElement.GetAttribute(u8"name");
      auto content = metaElement.GetAttribute(u8"content");
      if (!nameValue || !content || !text::IsASCIICaselessEqual(*nameValue, u8"color-scheme"))
      {
        return null;
      }
      return css::ParseString<css::specified::ColorScheme>(*content, context);
    };

    // 3. Return null.
    // (The empty string, which leaves the page's color scheme unset.)
    DOMString colorSchemeString;
    for (auto &node : dom::DescendantRange(*this))
    {
      auto *htmlElement = DynamicDowncast<HTMLElement>(node);
      auto *metaElement = htmlElement ? DynamicDowncast<HTMLMetaElement>(*htmlElement) : nullptr;
      if (!metaElement)
      {
        continue;
      }
      if (auto colorScheme = parseColorScheme(*metaElement))
      {
        StringBuilder builder;
        css::Serialise(builder, *colorScheme);
        colorSchemeString = krys::move(builder).ToString();
        break;
      }
    }
    ProcessColorScheme(colorSchemeString);
  }

  double Document::LookupCSSRandomBaseValue(const css::specified::calc::RandomCachingKey &key) const noexcept
  {
    if (!_randomCachingKeyMap)
    {
      _randomCachingKeyMap = css::specified::calc::RandomCachingKeyMap::Create();
    }
    return _randomCachingKeyMap->LookupCSSRandomBaseValue(key);
  }

  ExceptionOr<dom::SelectorQuery &>
    Document::SelectorQueryForString(DOMStringView selectorString) const noexcept
  {
    auto invalid = [&]
    {
      return Exception(ExceptionCode::SyntaxError,
                       u8"'" + DOMString(selectorString) + u8"' is not a valid selector.");
    };
    if (selectorString.empty())
    {
      return invalid();
    }

    // 1. Let selector be the result of parse a selector selectors.
    auto *query = dom::SelectorQueryCache::Singleton().Add(selectorString, *this);

    // 2. If selector is failure, then throw a "SyntaxError" DOMException.
    if (!query)
    {
      return invalid();
    }

    return *query;
  }

  void Document::RemovedLastRef() noexcept
  {
    if (!_referencingNodeCount)
    {
      delete this;
      return;
    }

    // The nodes keep the document from here; its count resumes from zero.
    ResumeFromNoRefs();

    // If removing a child removes the last node reference, we don't want the document to be destroyed until
    // RemoveDetachedChildren returns, so we protect ourselves.
    IncrementReferencingNodeCount();

    krys_assert_msg(!HasLivingRenderTree(), "a document's render tree goes before its last reference");

    // We must make sure not to be retaining any of our children through these extra pointers or we will
    // create a reference cycle.
    _focusedElement = nullptr;
    _hoveredElement = nullptr;
    _activeElement = nullptr;
    _sequentialFocusNavigationStartingPoint = nullptr;
    _pendingScrollEventTargets.clear();
    _userActionElements->Clear();
    _pendingRenderTreeUpdate = nullptr;
    if (_fontLoader)
    {
      _fontLoader->StopLoadingAndClearFonts();
    }
    // FIXME: The title element, the parser, the selection, form controller, markers and CSS canvas elements,
    // once there are any.

    // The children are detached without their removing steps, so the elements in the top layer leave it
    // first.
    while (!_topLayerElements.empty())
    {
      Ref<Element> element = _topLayerElements.back();
      element->RemoveFromTopLayer();
    }
    _openDialogs.clear();
    _hintStackParent = nullptr;

    RemoveDetachedChildren();

    CommonTeardown();

    // Last, since it may delete the document.
    DecrementReferencingNodeCount();
  }

  void Document::CommonTeardown() noexcept
  {
    if (auto *svgExtensions = SVGExtensionsIfExists())
    {
      svgExtensions->PauseAnimations();
    }

    // FIXME: The rest of the teardown shared by destruction and the last reference going, once there's any.
    auto intersectionObservers = _intersectionObservers;
    for (auto &weakIntersectionObserver : intersectionObservers)
    {
      if (RefPtr<IntersectionObserver> intersectionObserver = ShareRefPtr(weakIntersectionObserver.get()))
      {
        intersectionObserver->Disconnect();
      }
    }

    auto resizeObservers = _resizeObservers;
    for (auto &weakResizeObserver : resizeObservers)
    {
      if (RefPtr<ResizeObserver> resizeObserver = ShareRefPtr(weakResizeObserver.get()))
      {
        resizeObserver->Disconnect();
      }
    }
  }

  void Document::RemoveAllEventListeners() noexcept
  {
    if (auto *window = Window())
    {
      dom::EventTargetAlgorithms::RemoveAllEventListeners(*window);
    }
    for (Node *node = this; node; node = dom::TreeQueries::NextShadowIncluding(*node))
    {
      dom::EventTargetAlgorithms::RemoveAllEventListeners(*node);
    }
  }

  void Document::SetQuirksMode(dom::QuirksMode mode) noexcept
  {
    if (_quirksMode == mode)
    {
      return;
    }

    _quirksMode = mode;

    if (auto *view = GetRenderView())
    {
      view->UpdateQuirksMode();
    }

    InvalidateCachedCSSParserContext();
  }

  void Document::UpdateRenderTree(UniquePtr<css::StyleUpdate> styleUpdate) noexcept
  {
    krys_debug_assert(!InRenderTreeUpdate());

    // Before the renderers take their new styles.
    styleUpdate->MarkForLayout();

    css::PostResolutionCallbackDisabler callbackDisabler(*this);
    {
      SetForScope inRenderTreeUpdate(_inRenderTreeUpdate, true);
      {
        RenderTreeUpdater updater(*this, callbackDisabler);
        updater.Commit(krys::move(styleUpdate));
      }
    }
  }

  css::StyleUpdate &Document::EnsurePendingRenderTreeUpdate() noexcept
  {
    krys_debug_assert(HasLivingRenderTree());

    if (!_pendingRenderTreeUpdate)
    {
      _pendingRenderTreeUpdate = CreateUnique<css::StyleUpdate>(*this);
    }

    ScheduleRenderingUpdate({});

    return *_pendingRenderTreeUpdate;
  }

  void Document::ProcessBaseElement() noexcept
  {
    Maybe<DOMString> href;
    Maybe<DOMString> target;
    for (auto &node : dom::DescendantRange(*this))
    {
      auto *element = DynamicDowncast<HTMLElement>(&node);
      if (element == nullptr || !Is<HTMLBaseElement>(*element))
      {
        continue;
      }

      if (!href)
      {
        href = element->GetAttribute(u8"href");
        if (href && target)
        {
          break;
        }
      }
      if (!target)
      {
        target = element->GetAttribute(u8"target");
        if (target && href)
        {
          break;
        }
      }
    }

    _baseTarget = target.value_or(DOMString());

    // The frozen base URL of the first base element with an href; only that one's matters.
    net::Url baseElementUrl;
    if (href.has_value())
    {
      // To set the frozen base URL for an element element:
      // https://html.spec.whatwg.org/multipage/semantics.html#set-the-frozen-base-url
      // 1. Let document be element's node document.
      // 2. Let urlRecord be the result of parsing the value of element's href content attribute with
      //    document's fallback base URL, and document's character encoding. (Thus, the base element isn't
      //    affected by itself.)
      baseElementUrl = CompleteUrl(*href, FallbackBaseUrl());

      // 3. If any of the following are true: urlRecord is failure; urlRecord's scheme is "data" or
      //    "javascript"; or running Is base allowed for Document? on urlRecord and document returns
      //    "Blocked", then set element's frozen base URL to document's fallback base URL and return.
      // SPEC-VIOLATION(CSP): there's no content security policy, so every base is allowed.
      // 4. Set element's frozen base URL to urlRecord.
      if (!baseElementUrl.IsValid() || baseElementUrl.ProtocolIsData()
          || baseElementUrl.ProtocolIsJavaScript())
      {
        baseElementUrl = FallbackBaseUrl();
      }
    }

    if (baseElementUrl == _baseElementUrl && baseElementUrl.IsNull() == _baseElementUrl.IsNull())
    {
      return;
    }

    // 5. Respond to base URL changes given document.
    // (Also when step 3 returns, which only matters while the fallback base URL is the base URL already.)
    _baseElementUrl = krys::move(baseElementUrl);
    UpdateBaseUrl();
  }

  void Document::UpdateBaseUrl() noexcept
  {
    // The document base URL, kept up to date:
    // https://html.spec.whatwg.org/multipage/urls-and-fetching.html#document-base-url
    // 1. If document has a descendant base element that has an href attribute, then return the frozen base
    //    URL of the first such base element in tree order.
    // 2. If document's base URL override is non-null, then return document's base URL override. (Skipped:
    //    documents have no base URL override.)
    // 3. Return document's fallback base URL.
    _baseUrl = _baseElementUrl.IsNull() ? FallbackBaseUrl() : _baseElementUrl;

    // Then respond to base URL changes given document:
    // https://html.spec.whatwg.org/multipage/urls-and-fetching.html#respond-to-base-url-changes
    // 1. The user agent should update any user interface elements which are displaying affected URLs, or data
    //    derived from such URLs, to the user. (Skipped: Krystal.Web has no such user interface.)
    // 2. Ensure that the CSS :link/:visited/etc. pseudo-classes are updated appropriately. (Nothing to do:
    //    without a visited link store, whether a link is visited doesn't depend on its URL.)
    // 3. For each descendant of document's shadow-including descendants: (Skipped: no speculation rules.)
    // 4. Consider speculative loads given document. (Skipped: no speculative loading.)
    // Style sheets parsed from now on resolve against the new base URL.
    InvalidateCachedCSSParserContext();
  }

  EventTarget *Document::GetParent(Event &event) const noexcept
  {
    // A Document's get the parent algorithm, given an event, returns null if event's type attribute value is
    // "load" or the Document does not have a browsing context; otherwise the Document's relevant global
    // object.
    if (event.Type() == event_names::Load || !Frame())
    {
      return nullptr;
    }
    return _domWindow.get();
  }
}
