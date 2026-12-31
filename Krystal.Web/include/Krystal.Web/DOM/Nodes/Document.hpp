#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/ListHashSet.hpp"
#include "Krystal.Core/Containers/WeakSet.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Time/Timer.hpp"
#include "Krystal.Core/Types/BoolOr.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/CSS/Color/ColorOptions.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/ColorScheme.hpp"
#include "Krystal.Web/CSS/Contain/ContentRelevancy.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementIdentifier.hpp"
#include "Krystal.Web/DOM/Collections/LiveCollection.hpp"
#include "Krystal.Web/DOM/Mixins/DocumentOrShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/ContainerNode.hpp"
#include "Krystal.Web/DOM/Nodes/DOMImplementation.hpp"
#include "Krystal.Web/DOM/Ranges/Range.hpp"
#include "Krystal.Web/DOM/Traversal/NodeIterator.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include "Krystal.Web/DOM/Types/NodeOrString.hpp"
#include "Krystal.Web/DOM/Types/USVString.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSelector.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/HTML/Attributes/EventHandlerAttributes.hpp"
#include "Krystal.Web/HTML/Documents/DocumentReadyState.hpp"
#include "Krystal.Web/HTML/Documents/DocumentVisibilityState.hpp"
#include "Krystal.Web/HTML/EventLoop/AnimationFrameCallbacks.hpp"
#include "Krystal.Web/HTML/EventLoop/DocumentTimer.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusOptions.hpp"
#include "Krystal.Web/Layout/LayoutOptions.hpp"
#include "Krystal.Web/Page/RenderingUpdateStep.hpp"
#include "Krystal.Web/Rendering/RenderPtr.hpp"

namespace krys::web::css
{
  class ComputedStyle;
  class StyleOriginatedTimelinesController;
}

namespace krys::text
{
  class ICodec;
}

namespace krys::i18n
{
  class Locale;
}

namespace krys::web::css
{
  class CSSFontSelector;
  class ContentVisibilityDocumentState;
  class DocumentFontLoader;
  class MediaQueryMatcher;
  struct ParserContext;

  enum class DidUpdateAnyContentRelevancy : bool;
  enum class PropertyId : uint16;
}

namespace krys::web::css
{
  struct PseudoElementIdentifier;
  class StyleUpdate;
}

namespace krys::web::css::specified::calc
{
  struct RandomCachingKey;
  class RandomCachingKeyMap;
}

namespace krys::web::html
{
  class CanvasRenderingContext;
  class CustomElementAlgorithms;
  class CustomElementRegistry;
  class DocumentParser;
  class FocusAlgorithms;
  class LazyLoadImageObserver;
  class RenderBlocking;
  class TreeBuilder;
  class UserActionElementSet;

  struct ParseHTMLUnsafeOptions;
  struct SetHTMLOptions;

  enum class FireEvents : bool;
  enum class FocusPreviousElement : bool;
  enum class PopoverState : uint8;
  enum class TaskSource : uint8;
}

namespace krys::web::dom
{
  class DOMImplementation;
  class DocumentAlgorithms;
  class LiveRangeUpdater;
  class MutationAlgorithms;
  class NodeAlgorithms;
  class SelectorQuery;

  /// @brief Various flags used for optimizations in the Document class.
  enum class DocumentFlag : uint16
  {

    /// @brief Indicates the type of the document is 'xml'.
    /// @see https://dom.spec.whatwg.org/#concept-document-type
    IsXMLDocument,

    /// @brief Indicates the type of the document is 'html'.
    /// @see https://dom.spec.whatwg.org/#concept-document-type
    IsHTMLDocument,

    /// @brief Indicates the type of the document is 'svg'.
    IsSVGDocument,

    /// @brief An HTML document made to show an image (`ImageDocument`).
    IsImageDocument,
  };

  consteval DocumentFlag MaxEnumValue(DocumentFlag) noexcept
  {
    return DocumentFlag::IsImageDocument;
  }

  using DocumentFlags = EnumSet<DocumentFlag>;

  /// @see https://dom.spec.whatwg.org/#concept-document-mode
  enum class QuirksMode : uint8
  {
    NoQuirks,
    Quirks,
    LimitedQuirks,
  };

  consteval QuirksMode MaxEnumValue(QuirksMode) noexcept
  {
    return QuirksMode::LimitedQuirks;
  }

  /// @brief Why a document's tasks and active objects (its timers, its animation frame callbacks) are
  /// suspended.
  enum class ReasonForSuspension : uint8
  {
    JavaScriptDebuggerPaused,
    WillDeferLoading,
    /// @brief The host suspended the page.
    PageWillBeSuspended,
  };

  /// @see https://dom.spec.whatwg.org/#interface-document
  /// @brief The event a scroll fires at what scrolled.
  enum class ScrollEventType : bool
  {
    Scroll,
    Scrollend,
  };

  /// @brief When a document reached each point of its loading, in milliseconds since its window's time
  /// origin; 0 for those it hasn't reached.
  /// @see https://html.spec.whatwg.org/multipage/dom.html#load-timing-info
  struct DocumentLoadTimingInfo
  {
    DOMHighResTimeStamp DOMInteractiveTime {0};
    DOMHighResTimeStamp DOMContentLoadedEventStartTime {0};
    DOMHighResTimeStamp DOMContentLoadedEventEndTime {0};
    DOMHighResTimeStamp DOMCompleteTime {0};
    DOMHighResTimeStamp LoadEventStartTime {0};
    DOMHighResTimeStamp LoadEventEndTime {0};
  };

  /// @see https://dom.spec.whatwg.org/#dictdef-elementcreationoptions
  struct ElementCreationOptions
  {
    /// @note A plain pointer: the options are only read while the element is made, which takes its own
    /// reference.
    html::CustomElementRegistry *CustomElementRegistry {nullptr};
    DOMStringAtom Is {null};
  };

  using ElementCreationOptionsOrString = Variant<ElementCreationOptions, DOMString>;

  /// @see https://dom.spec.whatwg.org/#dictdef-importnodeoptions
  struct ImportNodeOptions
  {
    /// @note A plain pointer: the options are only read while the node is imported.
    html::CustomElementRegistry *CustomElementRegistry {nullptr};
    bool SelfOnly {false};
  };

  using BoolOrImportNodeOptions = BoolOr<ImportNodeOptions>;
}

namespace krys::web::svg
{
  class DocumentExtensions;
}

namespace krys::web
{
  class AXObjectCache;
  class AnimationTimelinesController;
  class Attr;
  class CDATASection;
  class CachedResourceLoader;
  class Comment;
  class DocumentTimeline;
  class DocumentType;
  class Editor;
  class Element;
  class FontLoadRequest;
  class Frame;
  class FrameSelection;
  class FrameView;
  class GraphicsClient;
  class HTMLBaseElement;
  class HTMLBodyElement;
  class HTMLCollection;
  class HTMLDialogElement;
  class HTMLElement;
  class HTMLHeadElement;
  class HTMLHtmlElement;
  class HTMLInputElement;
  class HTMLTitleElement;
  class HighlightRegistry;
  class HitTestLocation;
  class HitTestRequest;
  class HitTestResult;
  class IntersectionObserver;
  class MediaQueryList;
  class MouseEvent;
  class MouseEventWithHitTestResults;
  class NodeIterator;
  class PlatformMouseEvent;
  class PointerEvent;
  class ProcessingInstruction;
  class RenderElement;
  class RenderTreeUpdater;
  class RenderView;
  class ResizeObserver;
  class SVGElement;
  class Selection;
  class ShadowRoot;
  class StyleSheetList;
  class Text;
  class TreeWalker;
  class WebAnimation;
  class Window;

  struct IntersectionObserverData;
  struct Settings;

  /// @brief A document: the root of a node tree. It's an XML document unless it's an `HTMLDocument`.
  /// @see https://dom.spec.whatwg.org/#concept-document
  /// @see https://dom.spec.whatwg.org/#interface-document
  class Document : public ContainerNode, public DocumentOrShadowRoot, public FontSelectorClient
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(Document);
    KRYS_TYPE_CAST_TRAITS_ACCESS();

    friend class dom::DocumentAlgorithms;
    friend class dom::DOMImplementation;
    friend class HTMLCollectionAlgorithms;
    friend class dom::LiveRangeUpdater;
    friend class dom::MutationAlgorithms;
    friend class dom::NodeAlgorithms;
    friend class NodeIterator;

    friend class html::CustomElementAlgorithms;
    friend class html::FocusAlgorithms;
    friend class HTMLBaseElement;
    friend class html::DocumentParser;
    friend class html::TreeBuilder;
    friend class html::RenderBlocking;

    friend class ::krys::web::RenderTreeUpdater;

  public:
    enum class StandaloneStatus : uint8
    {
      Unspecified,
      Standalone,
      NotStandalone,
    };

  private:
    UniquePtr<dom::DOMImplementation> _implementation;
    /// @see https://dom.spec.whatwg.org/#concept-document-content-type
    DOMString _contentType {u8"application/xml"};
    /// @brief The document's encoding; null for UTF-8.
    const krys::text::ICodec *_encoding {nullptr};
    DOMString _xmlEncoding;
    DOMString _xmlVersion {u8"1.0"};
    StandaloneStatus _xmlStandalone {StandaloneStatus::Unspecified};
    List<dom::Range *> _liveRanges;
    List<NodeIterator *> _nodeIterators;
    bool _allowDeclarativeShadowRoots : 1 {false};
    bool _hasXMLDeclaration : 1 {false};
    dom::QuirksMode _quirksMode : EnumBitWidth<dom::QuirksMode> {dom::QuirksMode::NoQuirks};
    dom::DocumentFlags _documentFlags;
    html::DocumentReadyState _currentDocumentReadiness
      : EnumBitWidth<html::DocumentReadyState> {html::DocumentReadyState::Complete};

    /// @see https://html.spec.whatwg.org/multipage/parsing.html#parser-cannot-change-the-mode-flag
    bool _parserCannotChangeTheMode : 1 {false};

    List<WeakRef<Element>> _renderBlockingElements;

    /// @see https://dom.spec.whatwg.org/#concept-document-url
    net::Url _url;
    /// @see https://html.spec.whatwg.org/multipage/urls-and-fetching.html#document-base-url
    net::Url _baseUrl;
    /// @brief The frozen base URL of the first `base` element with an `href` in the document tree, or null.
    /// @see https://html.spec.whatwg.org/multipage/semantics.html#frozen-base-url
    net::Url _baseElementUrl;
    /// @brief The target of the first `base` element with a `target` in the document tree.
    DOMString _baseTarget;

    // The [SameObject] collections of the DOM tree accessors, while something holds them.
    WeakPtr<HTMLCollection> _images;
    WeakPtr<HTMLCollection> _embeds;
    WeakPtr<HTMLCollection> _links;
    WeakPtr<HTMLCollection> _forms;
    WeakPtr<HTMLCollection> _scripts;
    WeakPtr<HTMLCollection> _anchors;
    WeakPtr<HTMLCollection> _applets;

    UniquePtr<FrameSelection> _selection;
    /// @brief The document's selection, made the first time it's asked for while the document is in a frame.
    RefPtr<web::Selection> _domSelection;

    mutable UniquePtr<css::ParserContext> _cachedCSSParserContext;
    Ref<Settings> _settings;

    UniquePtr<html::UserActionElementSet> _userActionElements;
    RefPtr<Element> _hoveredElement;
    // The element the pointer was pressed on: the chain of its ancestors stays `:active` until it's released.
    RefPtr<Element> _activeElement;
    bool _isFocusedAndActive {true};
    /// @see https://w3c.github.io/clipboard-apis/#document-clipboardchange-pending-flag
    bool _clipboardChangePending {false};
    Maybe<dom::ReasonForSuspension> _reasonForSuspendingActiveDOMObjects;
    bool _isSuspended {false};
    WeakSet<Element> _documentSuspensionCallbackElements;
    bool _scheduledTasksAreSuspended {false};
    bool _activeDOMObjectsAreSuspended {false};
    bool _activeDOMObjectsAreStopped {false};
    UniquePtr<web::Editor> _editor;

    // The focused area of the document: an element, or the viewport if null.
    RefPtr<Element> _focusedElement;
    html::FocusTrigger _latestFocusTrigger {html::FocusTrigger::Other};
    // The scroll events to fire at the next scroll steps, in the order they were queued.
    List<std::pair<Ref<ContainerNode>, dom::ScrollEventType>> _pendingScrollEventTargets;
    // Where sequential focus navigation starts from when it's inside the focused area: unset if null.
    RefPtr<Node> _sequentialFocusNavigationStartingPoint;
    // The element the URL's fragment indicates, which `:target` matches.
    WeakPtr<Element> _cssTarget;
    // The top layer, bottom to top, and the elements in it waiting to be removed.
    ListHashSet<Ref<Element>> _topLayerElements;
    ListHashSet<Ref<Element>> _topLayerPendingRemovals;
    // The open dialogs, in the order they opened, and the dialog the last press was in (light dismiss).
    ListHashSet<Ref<HTMLDialogElement>> _openDialogs;
    WeakPtr<HTMLDialogElement> _dialogPointerDownTarget;
    // The popover the last press was in (light dismiss), and the showing auto popover the first showing hint
    // popover opened from.
    WeakPtr<HTMLElement> _popoverPointerDownTarget;
    WeakPtr<HTMLElement> _hintStackParent;
    // How many popovers are being hidden, and whether one is being shown: no popover shows meanwhile.
    uint32 _hidingPopoverNestingCount {0};
    bool _isShowingPopover {false};
    // The resize observers observing the document's elements, and the document's own, which keeps the last
    // remembered sizes.
    List<WeakPtr<ResizeObserver>> _resizeObservers;
    RefPtr<ResizeObserver> _resizeObserverForContainIntrinsicSize;
    // The intersection observers with targets whose tracking document this is, and the data of those whose
    // root the document is.
    List<WeakPtr<IntersectionObserver>> _intersectionObservers;
    UniquePtr<IntersectionObserverData> _intersectionObserverData;
    // The canvas contexts with work to do in the rendering update's canvas preparation step.
    List<WeakPtr<html::CanvasRenderingContext>> _canvasContextsToPrepare;
    UniquePtr<svg::DocumentExtensions> _svgExtensions;
    // The intersection observer that loads the lazily loaded images, made on first use.
    UniquePtr<html::LazyLoadImageObserver> _lazyLoadImageObserver;
    // The relevancy of the elements with `content-visibility: auto`, made on first use, and the reasons to
    // check again in the next rendering update.
    UniquePtr<css::ContentVisibilityDocumentState> _contentVisibilityDocumentState;
    EnumSet<css::ContentRelevancy> _contentRelevancyUpdate;
    // Whether the fragment is scrolled to once the pending style sheets have loaded.
    bool _gotoAnchorNeededAfterStylesheetsLoad {false};
    // The custom highlights (`CSS.highlights`), and the text fragments' highlights.
    RefPtr<HighlightRegistry> _highlightRegistry;
    RefPtr<HighlightRegistry> _fragmentHighlightRegistry;
    html::SequentialFocusNavigationStartingPointPosition _sequentialFocusNavigationStartingPointPosition {
      html::SequentialFocusNavigationStartingPointPosition::At};

    List<WeakPtr<ShadowRoot>> _inDocumentShadowRoots;
    RefPtr<StyleSheetList> _styleSheetList;
    RefPtr<css::MediaQueryMatcher> _mediaQueryMatcher;
    mutable RefPtr<FontSelector> _fontSelector;
    mutable RefPtr<CachedResourceLoader> _cachedResourceLoader;
    mutable UniquePtr<css::DocumentFontLoader> _fontLoader;
    UniquePtr<AnimationTimelinesController> _timelinesController;
    UniquePtr<css::StyleOriginatedTimelinesController> _styleOriginatedTimelinesController;
    RefPtr<DocumentTimeline> _timeline;

    WeakPtr<web::Frame> _frame;
    // The document's window, made as the document becomes a frame's.
    RefPtr<web::Window> _domWindow;
    bool _needsDOMWindowResizeEvent {false};
    bool _needsVisualViewportResizeEvent {false};
    bool _needsVisualViewportScrollEvent {false};
    /// @brief Whether the resize events wait for the document to be shown again.
    bool _deferResizeEventForVisibilityChange {false};
    // Set as the document is unloaded: it's hidden from then on, whatever its page's visibility.
    bool _visibilityHiddenDueToDismissal {false};
    /// @brief Whether the document's parser is running (a document a frame loads).
    bool _parsing {false};
    /// @see https://html.spec.whatwg.org/multipage/document-lifecycle.html#page-showing
    bool _pageShowing {false};
    bool _loadEventFinished {false};
    /// @brief Set once an element with a `dir` attribute or a `<bdi>` is made, after which changes to
    /// children may change an ancestor's auto directionality.
    bool _isDirAttributeDirty {false};
    /// @brief Things other than loads that delay the document's load event.
    uint32 _loadEventDelayCount {0};
    // Whether an `animationiteration` listener was ever added to the document's nodes or window.
    bool _hasAnimationIterationListener {false};
    bool _hasPointerMoveListener {false};
    bool _hasPointerRawUpdateListener {false};
    bool _hasTouchRelatedListener {false};
    /// @see https://html.spec.whatwg.org/multipage/document-lifecycle.html#unload-counter
    uint32 _unloadCounter {0};
    /// @see https://html.spec.whatwg.org/multipage/semantics.html#pragma-set-default-language
    DOMString _contentLanguage;
    /// @brief When its source was last modified, as its response said; none if it's unknown.
    Maybe<std::chrono::sys_seconds> _lastModified;
    /// @brief The document's active timers.
    List<Ref<html::DocumentTimer>> _timers;
    UniquePtr<html::AnimationFrameCallbacks> _animationFrameCallbacks;
    dom::DocumentLoadTimingInfo _loadTiming;

    // The root of the render tree: a document has one while it's shown in a frame with a view.
    RenderPtr<web::RenderView> _renderView;
    bool _renderTreeBeingDestroyed {false};
    // The accessibility tree, once accessibility is enabled and something asks for it.
    UniquePtr<AXObjectCache> _axObjectCache;
    // Renderer updates (of text) that the next style resolution applies.
    UniquePtr<css::StyleUpdate> _pendingRenderTreeUpdate;

    mutable UniquePtr<css::ComputedStyle> _initialContainingBlockStyle;
    // The style the render view would have, for a document without one; `RenderTreeUpdater` keeps it here.
    UniquePtr<css::ComputedStyle> _renderViewStyle;
    mutable RefPtr<css::specified::calc::RandomCachingKeyMap> _randomCachingKeyMap;
    bool _hasStyleWithViewportUnits {false};
    mutable DOMString _uniqueIdentifier;

    Timer _styleRecalcTimer;
    Timer _intersectionObserversInitialUpdateTimer;
    List<WeakPtr<Element>> _autofocusCandidates;
    mutable HashMap<utf8_string, UniquePtr<i18n::Locale>> _localeCache;
    // The inputs inserted without their user agent shadow tree, which the next style resolution creates.
    WeakSet<Element> _elementsWithPendingUserAgentShadowTreeUpdates;

    // The elements whose boxes are query containers.
    WeakSet<Element> _queryContainers;

    // Those with an `anchor-name`, and those with `position-try-fallbacks`.
    WeakSet<Element> _namedAnchors;
    WeakSet<Element> _positionTryElements;
    bool _autofocusProcessed {false};
    bool _designModeEnabled {false};
    bool _isRunningExecCommand {false};
    // FIXME: Documents create their render trees on their first style resolution, which is a rebuild.
    bool _needsFullStyleRebuild {true};
    bool _inStyleRecalc {false};
    bool _inRenderTreeUpdate {false};
    bool _isInStyleInterleavedLayout {false};
    bool _isResolvingTreeStyle {false};
    bool _ignorePendingStylesheets {false};
    bool _hasNodesWithMissingStyle {false};
    Maybe<FixedList<css::PropertyId>> _exposedComputedCSSPropertyIds;

    Colour _textColor {Colour::black};
    Colour _linkColor;
    Colour _activeLinkColor;
    // The colour schemes from the document's `<meta name="color-scheme">`.
    EnumSet<css::computed::ColorSchemeValue> _colorScheme;
    /// @brief The nodes that refer to this document (all of them but the document itself): it lives while any
    /// do, even with no references left.
    uint32 _referencingNodeCount {0};

    /// @brief How many live collections in the document have cached their items, by what invalidates them.
    Array<uint32, ToUnderlying(MaxEnumValue(dom::LiveCollectionInvalidation {})) + 1uz>
      _liveCollectionCacheCounts {};

    /// @brief Those with a cache that a change anywhere in the document could affect.
    List<dom::LiveCollection *> _ownerTreeLiveCollectionCaches;

  protected:
    Document(dom::DocumentFlags flags) noexcept;

  public:
    ~Document() noexcept override;

    /// @see https://dom.spec.whatwg.org/#dom-document-document
    /// @see https://dom.spec.whatwg.org/#create-a-document
    Document() noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createevent
    KRYS_NODISCARD static ExceptionOr<Ref<Event>> CreateEvent(DOMStringView interface) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createnodeiterator
    KRYS_NODISCARD static Ref<NodeIterator>
      CreateNodeIterator(Node &root, WhatToShow whatToShow = ShowAll,
                         RefPtr<NodeFilter> &&filter = nullptr) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createtreewalker
    KRYS_NODISCARD static Ref<TreeWalker> CreateTreeWalker(Node &root, WhatToShow whatToShow = ShowAll,
                                                           RefPtr<NodeFilter> &&filter = nullptr) noexcept;

#pragma region Document - https://dom.spec.whatwg.org/#document

    /// @see https://dom.spec.whatwg.org/#dom-document-implementation
    KRYS_NODISCARD dom::DOMImplementation &Implementation() noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-url
    KRYS_NODISCARD DOMString Url() const noexcept;

    /// @brief The document's URL; `about:blank` until the host sets one.
    /// @see https://dom.spec.whatwg.org/#concept-document-url
    KRYS_NODISCARD const net::Url &GetUrl() const noexcept
    {
      return _url;
    }

    /// @brief Sets the document's URL. An empty URL becomes `about:blank`, and its fragment directive is
    /// consumed.
    /// @see https://html.spec.whatwg.org/multipage/urls-and-fetching.html#set-the-url
    void SetUrl(net::Url url) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/urls-and-fetching.html#fallback-base-url
    KRYS_NODISCARD const net::Url &FallbackBaseUrl() const noexcept;

    /// @brief The document base URL, which getting the base URL returns: there's no base URL override.
    /// @see https://html.spec.whatwg.org/multipage/urls-and-fetching.html#document-base-url
    /// @see https://dom.spec.whatwg.org/#get-the-base-url
    KRYS_NODISCARD const net::Url &BaseUrl() const noexcept
    {
      return _baseUrl;
    }

    /// @brief Parses @p url relative to the document base URL. As documents are always UTF-8, this is
    /// both parsing and encoding-parsing a URL.
    /// @see https://html.spec.whatwg.org/multipage/urls-and-fetching.html#encoding-parsing-a-url
    /// @see https://html.spec.whatwg.org/multipage/urls-and-fetching.html#parse-a-url
    KRYS_NODISCARD net::Url CompleteUrl(utf8_stringview url) const noexcept;

    /// @brief Parses @p url relative to @p baseURL.
    /// @see https://html.spec.whatwg.org/multipage/urls-and-fetching.html#encoding-parsing-a-url
    KRYS_NODISCARD static net::Url CompleteUrl(utf8_stringview url, const net::Url &baseUrl) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-documenturi
    KRYS_NODISCARD DOMString DocumentURI() const noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-compatmode
    KRYS_NODISCARD DOMString CompatMode() const noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-characterset
    KRYS_NODISCARD DOMString CharacterSet() const noexcept;

    /// @note legacy alias of .characterSet
    /// @see https://dom.spec.whatwg.org/#dom-document-charset
    KRYS_NODISCARD DOMString Charset() const noexcept;

    /// @note legacy alias of .characterSet
    /// @see https://dom.spec.whatwg.org/#dom-document-inputencoding
    KRYS_NODISCARD DOMString InputEncoding() const noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-contenttype
    KRYS_NODISCARD DOMString ContentType() const noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-doctype
    KRYS_NODISCARD RefPtr<DocumentType> DocType() noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-doctype
    KRYS_NODISCARD RefPtr<const DocumentType> DocType() const noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-documentelement
    KRYS_NODISCARD RefPtr<Element> DocumentElement() noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-documentelement
    KRYS_NODISCARD RefPtr<const Element> DocumentElement() const noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-getelementsbytagname
    KRYS_NODISCARD Ref<HTMLCollection> GetElementsByTagName(DOMStringAtom qualifiedName) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-getelementsbytagnamens
    KRYS_NODISCARD Ref<HTMLCollection> GetElementsByTagNameNS(DOMStringAtom namespaceUri,
                                                              DOMStringAtom localName) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-getelementsbyclassname
    KRYS_NODISCARD Ref<HTMLCollection> GetElementsByClassName(DOMStringAtom classNames) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createelement
    KRYS_NODISCARD ExceptionOr<Ref<Element>>
      CreateElement(DOMStringAtom localName,
                    const dom::ElementCreationOptionsOrString &options = {}) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createelementns
    KRYS_NODISCARD ExceptionOr<Ref<Element>>
      CreateElementNS(DOMStringAtom namespaceUri, DOMStringAtom qualifiedName,
                      const dom::ElementCreationOptionsOrString &options = {}) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createdocumentfragment
    KRYS_NODISCARD Ref<DocumentFragment> CreateDocumentFragment() noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createtextnode
    KRYS_NODISCARD Ref<Text> CreateTextNode(DOMString data) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createcdatasection
    KRYS_NODISCARD ExceptionOr<Ref<CDATASection>> CreateCDATASection(DOMString data) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createcomment
    KRYS_NODISCARD Ref<Comment> CreateComment(DOMString data) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createprocessinginstruction
    KRYS_NODISCARD ExceptionOr<Ref<ProcessingInstruction>>
      CreateProcessingInstruction(DOMString target, DOMString data) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-importnode
    KRYS_NODISCARD ExceptionOr<Ref<Node>>
      ImportNode(Node &node, const dom::BoolOrImportNodeOptions &options = false) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-adoptnode
    KRYS_NODISCARD ExceptionOr<Ref<Node>> AdoptNode(Node &node) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createattribute
    KRYS_NODISCARD ExceptionOr<Ref<Attr>> CreateAttribute(DOMStringAtom localName) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createattributens
    KRYS_NODISCARD ExceptionOr<Ref<Attr>> CreateAttributeNS(DOMStringAtom namespaceUri,
                                                            DOMStringAtom qualifiedName) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-document-createrange
    KRYS_NODISCARD Ref<dom::Range> CreateRange() noexcept;

#pragma endregion

#pragma region Document (CSSOM View extensions) - https://drafts.csswg.org/cssom-view/#extensions-to-the-document-interface

    /// @brief The element that scrolls the viewport: the root element, or in quirks mode the body unless it's
    /// potentially scrollable.
    /// @see https://drafts.csswg.org/cssom-view/#dom-document-scrollingelement
    KRYS_NODISCARD RefPtr<Element> ScrollingElement() noexcept;

#pragma endregion

#pragma region Document (HTML extensions) - https://html.spec.whatwg.org/multipage/obsolete.html#Document-partial

    /// @brief A new HTML document parsed from @p markup, with declarative shadow roots and the settings of
    /// @p context, the document of the caller; sanitized only if @p options gives a sanitizer.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-parsehtmlunsafe
    KRYS_NODISCARD static ExceptionOr<Ref<Document>>
      ParseHTMLUnsafe(Document &context, DOMStringView markup, html::ParseHTMLUnsafeOptions options) noexcept;

    /// @brief The same, with default options.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-parsehtmlunsafe
    KRYS_NODISCARD static ExceptionOr<Ref<Document>> ParseHTMLUnsafe(Document &context,
                                                                     DOMStringView markup) noexcept;

    /// @brief A new HTML document parsed from @p html, with declarative shadow roots and the settings of
    /// @p context, sanitized by @p options (the default configuration if it gives none) with unsafe content
    /// removed.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-parsehtml
    KRYS_NODISCARD static ExceptionOr<Ref<Document>> ParseHTML(Document &context, DOMStringView html,
                                                               const html::SetHTMLOptions &options) noexcept;

    /// @brief The same, with default options.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-parsehtml
    KRYS_NODISCARD static ExceptionOr<Ref<Document>> ParseHTML(Document &context,
                                                               DOMStringView html) noexcept;

    /// @brief When the document's source was last modified, in the user's local time zone, as
    /// `MM/DD/YYYY hh:mm:ss`.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-lastmodified
    KRYS_NODISCARD DOMString LastModified() const noexcept;

    /// @brief When the document's source was last modified (its response's `Last-Modified`); unknown, the
    /// document's `lastModified` is the current time.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-lastmodified
    void SetLastModified(Maybe<std::chrono::sys_seconds> lastModified) noexcept
    {
      _lastModified = lastModified;
    }

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-readystate
    KRYS_NODISCARD html::DocumentReadyState ReadyState() const noexcept
    {
      return _currentDocumentReadiness;
    }

    /// @see https://html.spec.whatwg.org/multipage/dom.html#document.title
    KRYS_NODISCARD DOMString Title() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dom.html#document.title
    ExceptionOr<void> Title(DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-dir
    KRYS_NODISCARD DOMString Dir() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-dir
    void Dir(DOMString value) noexcept;

    /// @brief The first body element child of the html element. The body element, which can also be a
    /// frameset element, is `BodyOrFrameset()`.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-body
    KRYS_NODISCARD RefPtr<HTMLBodyElement> Body() noexcept;

    /// @brief The first body element child of the html element. The body element, which can also be a
    /// frameset element, is `BodyOrFrameset()`.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-body
    KRYS_NODISCARD RefPtr<const HTMLBodyElement> Body() const noexcept;

    /// @brief Sets the body element to @p body; `HierarchyRequestError` if it isn't a body or frameset
    /// element, or if there's no body element and no document element to append it to.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-body
    ExceptionOr<void> SetBodyOrFrameset(HTMLElement &body) noexcept;

    /// @brief The body element: the first body or frameset child of the html element.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#the-body-element-2
    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-body
    KRYS_NODISCARD HTMLElement *BodyOrFrameset() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-head
    KRYS_NODISCARD RefPtr<HTMLHeadElement> Head() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-head
    KRYS_NODISCARD RefPtr<const HTMLHeadElement> Head() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-images
    KRYS_NODISCARD Ref<HTMLCollection> Images() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-embeds
    KRYS_NODISCARD Ref<HTMLCollection> Embeds() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-plugins
    KRYS_NODISCARD Ref<HTMLCollection> Plugins() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-links
    KRYS_NODISCARD Ref<HTMLCollection> Links() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-forms
    KRYS_NODISCARD Ref<HTMLCollection> Forms() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-scripts
    KRYS_NODISCARD Ref<HTMLCollection> Scripts() noexcept;

    /// @brief The HTML elements whose `name` attribute is @p elementName, live, in tree order.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-document-getelementsbyname
    KRYS_NODISCARD Ref<NodeList> GetElementsByName(DOMStringView elementName) noexcept;

    /// @brief The document's window while it's in a frame (its browsing context's `WindowProxy`); null
    /// otherwise.
    /// @see https://html.spec.whatwg.org/multipage/nav-history-apis.html#dom-document-defaultview
    KRYS_NODISCARD web::Window *DefaultView() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-document-hasfocus
    KRYS_NODISCARD bool HasFocus() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#designMode
    KRYS_NODISCARD DOMString DesignMode() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#designMode
    void DesignMode(DOMStringView value) noexcept;

    /// @brief Runs the editing command @p commandId (ASCII case-insensitive) with @p value, as script does.
    /// @return Whether it ran; false for an unknown, unsupported or disabled command, or, as in Chrome, when
    /// called from within another `execCommand()`.
    /// @note Only HTML documents have commands: in others it throws an `InvalidStateError`. @p showUI is
    /// ignored, as no command shows a user interface.
    /// @see https://w3c.github.io/editing/docs/execCommand/#execcommand()
    KRYS_NODISCARD ExceptionOr<bool> ExecCommand(DOMStringView commandId, bool showUI = false,
                                                 DOMStringView value = {}) noexcept;

    /// @brief Whether the editing command @p commandId can run on the current selection.
    /// @see https://w3c.github.io/editing/docs/execCommand/#querycommandenabled()
    KRYS_NODISCARD ExceptionOr<bool> QueryCommandEnabled(DOMStringView commandId) noexcept;

    /// @brief Whether the editing command @p commandId's state is indeterminate (some of the selection has
    /// it, some doesn't).
    /// @see https://w3c.github.io/editing/docs/execCommand/#querycommandindeterm()
    KRYS_NODISCARD ExceptionOr<bool> QueryCommandIndeterm(DOMStringView commandId) noexcept;

    /// @brief Whether the editing command @p commandId's state is true for the current selection.
    /// @see https://w3c.github.io/editing/docs/execCommand/#querycommandstate()
    KRYS_NODISCARD ExceptionOr<bool> QueryCommandState(DOMStringView commandId) noexcept;

    /// @brief Whether @p commandId names an editing command script can run.
    /// @see https://w3c.github.io/editing/docs/execCommand/#querycommandsupported()
    KRYS_NODISCARD ExceptionOr<bool> QueryCommandSupported(DOMStringView commandId) noexcept;

    /// @brief The editing command @p commandId's value for the current selection: "true" or "false" for a
    /// command with a state and no value, and empty for one with neither.
    /// @see https://w3c.github.io/editing/docs/execCommand/#querycommandvalue()
    KRYS_NODISCARD ExceptionOr<DOMString> QueryCommandValue(DOMStringView commandId) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-document-hidden
    KRYS_NODISCARD bool Hidden() const noexcept
    {
      return VisibilityState() != html::DocumentVisibilityState::Visible;
    }

    /// @brief The page's visibility: hidden if the document isn't in a page's frame or has been unloaded.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-document-visibilitystate
    KRYS_NODISCARD html::DocumentVisibilityState VisibilityState() const noexcept;

    // special event handler IDL attributes that only apply to Document objects
    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#handler-onreadystatechange
    KRYS_DECLARE_EVENT_HANDLER(ReadyStateChange, u8"readystatechange")

    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#handler-onvisibilitychange
    KRYS_DECLARE_EVENT_HANDLER(VisibilityChange, u8"visibilitychange")

    /// @brief The body element's `text` attribute, or empty if the body element isn't a body.
    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-fgcolor
    KRYS_NODISCARD DOMString FgColor() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-fgcolor
    void FgColor(DOMString value) noexcept;

    /// @brief The body element's `link` attribute, or empty if the body element isn't a body.
    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-linkcolor
    KRYS_NODISCARD DOMString LinkColor() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-linkcolor
    void LinkColor(DOMString value) noexcept;

    /// @brief The colour of `-webkit-link`: the `<body link>` colour, or the keyword's.
    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-linkcolor
    KRYS_NODISCARD Colour LinkColor(const css::ComputedStyle &style) const noexcept;

    /// @brief Sets the colours of `<body link>` and `<body alink>`; the `Reset` forms go back to the
    /// keywords'.
    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-linkcolor
    void SetLinkColor(const Colour &color) noexcept
    {
      _linkColor = color;
    }

    /// @brief The body element's `vlink` attribute, or empty if the body element isn't a body.
    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-vlinkcolor
    KRYS_NODISCARD DOMString VlinkColor() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-vlinkcolor
    void VlinkColor(DOMString value) noexcept;

    /// @brief The body element's `alink` attribute, or empty if the body element isn't a body.
    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-alinkcolor
    KRYS_NODISCARD DOMString AlinkColor() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-alinkcolor
    void AlinkColor(DOMString value) noexcept;

    /// @brief The body element's `bgcolor` attribute, or empty if the body element isn't a body.
    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-bgcolor
    KRYS_NODISCARD DOMString BgColor() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-bgcolor
    void BgColor(DOMString value) noexcept;

    /// @brief The `a` elements with `name` attributes.
    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-anchors
    KRYS_NODISCARD Ref<HTMLCollection> Anchors() noexcept;

    /// @brief An empty collection, for historical reasons.
    /// @see https://html.spec.whatwg.org/multipage/obsolete.html#dom-document-applets
    KRYS_NODISCARD Ref<HTMLCollection> Applets() noexcept;

#pragma endregion

#pragma region Document (Pointer Lock extensions) - https://w3c.github.io/pointerlock/#extensions-to-the-document-interface

    /// @see https://w3c.github.io/pointerlock/#dom-document-onpointerlockchange
    KRYS_DECLARE_EVENT_HANDLER(PointerLockChange, u8"pointerlockchange")

    /// @see https://w3c.github.io/pointerlock/#dom-document-onpointerlockerror
    KRYS_DECLARE_EVENT_HANDLER(PointerLockError, u8"pointerlockerror")

    /// @brief Unlocks the pointer, if an element of this document has it.
    /// @see https://w3c.github.io/pointerlock/#dom-document-exitpointerlock
    void ExitPointerLock() noexcept;

#pragma endregion

#pragma region Document (Selection API extensions) - https://w3c.github.io/selection-api/#extensions-to-document-interface

    /// @brief The document's selection; null unless the document is fully active (shown in a frame).
    /// @see https://w3c.github.io/selection-api/#dom-document-getselection
    KRYS_NODISCARD web::Selection *GetSelection() noexcept;

#pragma endregion

#pragma region Document (Web Animations extensions) - https://drafts.csswg.org/web-animations/#extensions-to-the-document-interface

    /// @brief The document's default timeline, made on first use.
    /// @see https://drafts.csswg.org/web-animations-1/#dom-document-timeline
    KRYS_NODISCARD DocumentTimeline &Timeline() noexcept;

#pragma endregion

#pragma region Node - https://dom.spec.whatwg.org/#node

    /// @see https://dom.spec.whatwg.org/#dom-node-nodename
    KRYS_NODISCARD DOMString NodeName() const noexcept final
    {
      return u8"#document";
    }

#pragma endregion

#pragma region NonElementParentNode Mixin - https://dom.spec.whatwg.org/#nonelementparentnode

    /// @brief Returns the first element within node’s descendants whose ID is `elementId`.
    /// @see https://dom.spec.whatwg.org/#dom-nonelementparentnode-getelementbyid
    RefPtr<Element> GetElementById(DOMStringView elementId) noexcept;

    /// @brief Returns the first element within node’s descendants whose ID is `elementId`.
    /// @see https://dom.spec.whatwg.org/#dom-nonelementparentnode-getelementbyid
    RefPtr<const Element> GetElementById(DOMStringView elementId) const noexcept;

#pragma endregion

#pragma region DocumentOrShadowRoot Mixin (CSSOM extensions) - https://drafts.csswg.org/cssom/#extensions-to-the-document-or-shadow-root-interface

    /// @brief The style sheets of the document, in order.
    /// @see https://drafts.csswg.org/cssom/#dom-documentorshadowroot-stylesheets
    KRYS_NODISCARD StyleSheetList &StyleSheets() noexcept;

#pragma endregion

#pragma region DocumentOrShadowRoot Mixin (Web Animations extensions) - https://drafts.csswg.org/web-animations/#extensions-to-the-documentorshadowroot-interface-mixin

    /// @brief The relevant animations whose effects target elements in the document (outside shadow trees),
    /// in composite order.
    /// @see https://drafts.csswg.org/web-animations-1/#dom-documentorshadowroot-getanimations
    KRYS_NODISCARD List<RefPtr<WebAnimation>> GetAnimations() noexcept;

#pragma endregion

#pragma region ParentNode Mixin - https://dom.spec.whatwg.org/#parentnode

    /// @brief Returns the child elements.
    /// @see https://dom.spec.whatwg.org/#dom-parentnode-children
    KRYS_NODISCARD Ref<HTMLCollection> Children() noexcept;

    /// @brief Returns the first child that is an element; otherwise null.
    /// @see https://dom.spec.whatwg.org/#dom-parentnode-firstelementchild
    KRYS_NODISCARD RefPtr<const Element> FirstElementChild() const noexcept;

    /// @brief Returns the first child that is an element; otherwise null.
    /// @see https://dom.spec.whatwg.org/#dom-parentnode-firstelementchild
    KRYS_NODISCARD RefPtr<Element> FirstElementChild() noexcept;

    /// @brief Returns the last child that is an element; otherwise null.
    /// @see https://dom.spec.whatwg.org/#dom-parentnode-lastelementchild
    KRYS_NODISCARD RefPtr<const Element> LastElementChild() const noexcept;

    /// @brief Returns the last child that is an element; otherwise null.
    /// @see https://dom.spec.whatwg.org/#dom-parentnode-lastelementchild
    KRYS_NODISCARD RefPtr<Element> LastElementChild() noexcept;

    /// @brief Returns the number of child elements.
    /// @see https://dom.spec.whatwg.org/#dom-parentnode-childelementcount
    KRYS_NODISCARD size_t ChildElementCount() const noexcept;

    /// @brief Inserts `nodes` before the first child of `this`, while replacing strings in `nodes` with
    /// equivalent Text nodes.
    /// @see https://dom.spec.whatwg.org/#dom-parentnode-prepend
    /// @throws HierarchyRequestError if the constraints of the node tree are violated.
    ExceptionOr<void> Prepend(const List<dom::NodeOrString> &nodes) noexcept;

    /// @brief Inserts `nodes` after the last child of `this`, while replacing strings in `nodes` with
    /// equivalent Text nodes.
    /// @see https://dom.spec.whatwg.org/#dom-parentnode-append
    /// @throws HierarchyRequestError if the constraints of the node tree are violated.
    ExceptionOr<void> Append(const List<dom::NodeOrString> &nodes) noexcept;

    /// @brief Replace all children of `this` with `nodes`, while replacing strings in `nodes` with equivalent
    /// Text nodes.
    /// @see https://dom.spec.whatwg.org/#dom-parentnode-replacechildren
    /// @throws HierarchyRequestError if the constraints of the node tree are violated.
    ExceptionOr<void> ReplaceChildren(const List<dom::NodeOrString> &nodes) noexcept;

    /// @brief Moves, without first removing, `movedNode` into `this` after `child` if `child` is non-null;
    /// otherwise after the last child of node. This method preserves state associated with `movedNode`.
    /// @see https://dom.spec.whatwg.org/#dom-parentnode-movebefore
    /// @throws HierarchyRequestError if the constraints of the node tree are violated, or the state
    /// associated with the moved node cannot be preserved.
    ExceptionOr<void> MoveBefore(Node &node, Node *child) noexcept;

    /// @brief Returns the first element that is a descendant of `this` that matches `selectors`.
    /// @see https://dom.spec.whatwg.org/#dom-parentnode-queryselector
    KRYS_NODISCARD ExceptionOr<RefPtr<Element>> QuerySelector(DOMStringView selectors) noexcept;

    /// @brief Returns all element descendants of `this` that match `selectors`.
    /// @see https://dom.spec.whatwg.org/#dom-parentnode-queryselectorall
    KRYS_NODISCARD ExceptionOr<Ref<NodeList>> QuerySelectorAll(DOMStringView selectors) noexcept;

#pragma endregion

#pragma region GlobalEventHandlers Mixin - https://html.spec.whatwg.org/multipage/webappapis.html#globaleventhandlers

    KRYS_GLOBAL_EVENT_HANDLERS(KRYS_DECLARE_EVENT_HANDLER)

    KRYS_DOCUMENT_AND_ELEMENT_EVENT_HANDLERS(KRYS_DECLARE_EVENT_HANDLER)

#pragma endregion

#pragma region AnimationFrameProvider Mixin - https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#animationframeprovider

    /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#dom-animationframeprovider-requestanimationframe
    int32 RequestAnimationFrame(FrameRequestCallback &&callback) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#animationframeprovider-cancelanimationframe
    void CancelAnimationFrame(int32 id) noexcept;

#pragma endregion

#pragma region CSS (CSS Custom Highlight API extensions) - https://drafts.csswg.org/css-highlight-api/#registration

    /// @brief The document's custom highlights, which `::highlight()` styles.
    /// @see https://drafts.csswg.org/css-highlight-api-1/#dom-css-highlights
    KRYS_NODISCARD HighlightRegistry &GetHighlightRegistry() noexcept;

#pragma endregion

    // resource metadata management -
    // https://html.spec.whatwg.org/multipage/dom.html#resource-metadata-management (No domain, referrer or
    // cookie: origins and HTTP semantics aren't planned; see OVERVIEW.md.)

    // DOM tree accessors - https://html.spec.whatwg.org/multipage/dom.html#dom-tree-accessors

    // dynamic markup insertion
    // [CEReactions] Document open(optional DOMString unused1, optional DOMString unused2);
    // WindowProxy? open(USVString url, DOMString name, DOMString features);
    // [CEReactions] undefined close();
    // [CEReactions] undefined write((TrustedHTML or DOMString)... text);
    // [CEReactions] undefined writeln((TrustedHTML or DOMString)... text);

    // user interaction
    // readonly attribute WindowProxy? defaultView;
    // boolean hasFocus();

#pragma region Urls - https://html.spec.whatwg.org/multipage/urls-and-fetching.html#document-base-url

    /// @brief The target of the first `base` element with a `target` attribute, or the empty string.
    /// @see https://html.spec.whatwg.org/#get-an-element's-target
    KRYS_NODISCARD const DOMString &BaseTarget() const noexcept
    {
      return _baseTarget;
    }

#pragma endregion

#pragma region User Action State

    /// @brief The elements of the document with user action state: hovered, active or focused.
    KRYS_NODISCARD html::UserActionElementSet &UserActionElements() const noexcept
    {
      return *_userActionElements;
    }

    /// @brief The document's selection.
    KRYS_NODISCARD FrameSelection &Selection() const noexcept
    {
      return *_selection;
    }

    /// @brief The document's editor, which runs the editing commands.
    KRYS_NODISCARD web::Editor &GetEditor() const noexcept
    {
      return *_editor;
    }

    /// @brief The identifier of the document's origin on pasteboards: a unique identifier, as documents have
    /// opaque origins.
    KRYS_NODISCARD const DOMString &OriginIdentifierForPasteboard() const noexcept;

    /// @brief The innermost element under the pointer that has a renderer, if any.
    KRYS_NODISCARD Element *HoveredElement() const noexcept
    {
      return _hoveredElement.get();
    }

    enum class CaptureChange : bool
    {
      No,
      Yes,
    };

    /// @brief Updates the hover and active state for a pointer over @p innerElement (or outside the document,
    /// if it's null), as hit testing finds it: hover follows the pointer, and a press makes the element and
    /// its ancestors `:active` until the release.
    void UpdateHoverActiveState(const HitTestRequest &request, Element *innerElement,
                                CaptureChange captureElementChanged = CaptureChange::No) noexcept;

    /// @brief Hit tests @p documentPoint for @p event and, unless the request is read-only, updates the hover
    /// and active state to match.
    KRYS_NODISCARD MouseEventWithHitTestResults PrepareMouseEvent(const HitTestRequest &request,
                                                                  const PointD &documentPoint,
                                                                  const PlatformMouseEvent &event) noexcept;

    /// @brief Moves the hovered element to its nearest rendered ancestor as its renderer goes, and has the
    /// hover state updated soon after.
    void HoveredElementDidDetach(Element &element) noexcept;

    /// @brief Moves the hovered element and the active chain out of @p node's subtree before it's removed.
    void NodeWillBeRemoved(Node &node) noexcept;

    /// @brief Moves the active element to its nearest rendered ancestor as its renderer goes.
    void ElementInActiveChainDidDetach(Element &element) noexcept;

    /// @brief Whether the document's window has system focus: `:focus` and its relatives only match then.
    /// Hosts set it as their window gains and loses focus; it's true by default.
    KRYS_NODISCARD bool IsFocusedAndActive() const noexcept
    {
      return _isFocusedAndActive;
    }

    /// @brief Sets whether the window has system focus, restyling what the focus pseudo-classes match.
    void SetFocusedAndActive(bool flag) noexcept;

    /// @brief Whether the system clipboard changed while the window didn't have system focus, so it fires
    /// `clipboardchange` once it does.
    /// @see https://w3c.github.io/clipboard-apis/#document-clipboardchange-pending-flag
    KRYS_NODISCARD bool IsClipboardChangePending() const noexcept
    {
      return _clipboardChangePending;
    }

    void SetClipboardChangePending(bool flag) noexcept
    {
      _clipboardChangePending = flag;
    }

#pragma endregion

#pragma region Scrolling

    /// @brief Queues a `scroll` or `scrollend` event at @p originalTarget (an element, or the document for
    /// the viewport) for the next scroll steps, once per target and type. A text control's inner text
    /// element's events go to the text control.
    void AddPendingScrollEventTarget(ContainerNode &originalTarget, dom::ScrollEventType eventType) noexcept;

    /// @brief Fires the pending scroll events, in the order they were queued: at elements without bubbling,
    /// and at the document bubbling.
    /// @see https://drafts.csswg.org/cssom-view/#run-the-scroll-steps
    void RunScrollSteps() noexcept;

    /// @brief The rendering update's resize observations step: records the last successful position options,
    /// then gathers and delivers the resize observations, deeper each round, laying out the page between
    /// them. Observations that were skipped (no deeper than the last round's) are reported as an error at the
    /// window, and left for the next update.
    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#update-the-rendering
    void UpdateResizeObservations(web::Frame &page) noexcept;

    /// @brief Tracks a resize observer that observes something in the document, or stops tracking it; and
    /// whether any are tracked.
    void AddResizeObserver(ResizeObserver &observer) noexcept;

    void RemoveResizeObserver(ResizeObserver &observer) noexcept;

    KRYS_NODISCARD bool HasResizeObservers() const noexcept;

    /// @brief Gathers the observations of the document's resize observers deeper than @p deeperThan.
    /// @return The depth of the shallowest one, or `ResizeObserver::MaxElementDepth()` if there's none.
    KRYS_NODISCARD size_t GatherResizeObservations(size_t deeperThan) noexcept;

    /// @brief Calls the resize observers back with the observations gathered.
    void DeliverResizeObservations() noexcept;

    /// @brief Whether observations deeper than the last delivered were skipped, so another rendering update
    /// is needed for them.
    KRYS_NODISCARD bool HasSkippedResizeObservations() const noexcept;

    void SetHasSkippedResizeObservations(bool skipped) noexcept;

    /// @brief Gathers the observations of the elements whose last remembered sizes are kept.
    KRYS_NODISCARD size_t GatherResizeObservationsForContainIntrinsicSize() noexcept;

    /// @brief Keeps @p element's last remembered size (`contain-intrinsic-size: auto`) up to date.
    void ObserveForContainIntrinsicSize(Element &element) noexcept;

    /// @brief Stops keeping it up to date.
    void UnobserveForContainIntrinsicSize(Element &element) noexcept;

    /// @brief Has @p element's size reported again, so its last remembered size is updated (or cleared, if it
    /// was disconnected).
    void ResetObservationSizeForContainIntrinsicSize(Element &element) noexcept;

    /// @brief Tracks an intersection observer that observes something in the document, or stops tracking it;
    /// and how many are tracked.
    void AddIntersectionObserver(IntersectionObserver &observer) noexcept;

    void RemoveIntersectionObserver(IntersectionObserver &observer) noexcept;

    KRYS_NODISCARD size_t NumberOfIntersectionObservers() const noexcept
    {
      return _intersectionObservers.size();
    }

    /// @brief The rendering update's intersection observations step: updates the observations of the
    /// intersection observers the document tracks, and notifies those with new entries.
    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#update-the-rendering
    void UpdateIntersectionObservations() noexcept;

    /// @brief The same, for @p intersectionObservers.
    void UpdateIntersectionObservations(
      const List<WeakPtr<IntersectionObserver>> &intersectionObservers) noexcept;

    /// @brief The rendering update's canvas step: flushes the deferred drawing of the canvases that have any,
    /// and prepares those whose pixels the compositor shows, before it composites them.
    void PrepareCanvasesForDisplayOrFlushIfNeeded() noexcept;

    /// @brief Adds @p context to the canvases the next rendering update prepares, if it needs preparing;
    /// schedules the update.
    void AddCanvasNeedingPreparationForDisplayOrFlush(html::CanvasRenderingContext &context) noexcept;

    /// @brief Removes @p context from them.
    void RemoveCanvasNeedingPreparationForDisplayOrFlush(html::CanvasRenderingContext &context) noexcept;

    /// @brief Schedules the first observations of a newly observed target: in the next rendering update once
    /// the document has loaded, or after a delay while it's loading.
    void ScheduleInitialIntersectionObservationUpdate() noexcept;

    /// @brief The intersection observers whose root the document is.
    IntersectionObserverData &EnsureIntersectionObserverData() noexcept;

    /// @brief The same, if the document is any observer's root.
    KRYS_NODISCARD IntersectionObserverData *IntersectionObserverDataIfExists() const noexcept
    {
      return _intersectionObserverData.get();
    }

    /// @brief What the document keeps for its SVG content, made on first use.
    KRYS_NODISCARD svg::DocumentExtensions *SVGExtensionsIfExists() const noexcept
    {
      return _svgExtensions.get();
    }

    /// @brief The same, made if there's none.
    KRYS_NODISCARD svg::DocumentExtensions &SVGExtensions() noexcept;

    /// @brief The observer that loads the document's lazily loaded images, made on first use.
    KRYS_NODISCARD html::LazyLoadImageObserver &GetLazyLoadImageObserver() noexcept;

    /// @brief The relevancy of the elements with `content-visibility: auto`, made on first use.
    KRYS_NODISCARD css::ContentVisibilityDocumentState &GetContentVisibilityDocumentState() noexcept;

    enum class UpdateLayoutIfContentVisibilityChanged : bool
    {
      No,
      Yes,
    };

    /// @brief The rendering update's content relevancy step: checks the relevancy of the elements with
    /// `content-visibility: auto` for the reasons scheduled, laying out if any changed (unless
    /// @p updateLayout is `No`).
    css::DidUpdateAnyContentRelevancy
      UpdateRelevancyOfContentVisibilityElements(UpdateLayoutIfContentVisibilityChanged updateLayout =
                                                   UpdateLayoutIfContentVisibilityChanged::Yes) noexcept;

    /// @brief Has the next rendering update check the relevancy of the elements with
    /// `content-visibility: auto` for @p contentRelevancy.
    void ScheduleContentRelevancyUpdate(css::ContentRelevancy contentRelevancy) noexcept;

    /// @brief Makes the `content-visibility: auto` ancestor whose contents hide @p scrollAnchor relevant, so
    /// it can be scrolled to.
    void UpdateContentRelevancyForScrollIfNeeded(const Element &scrollAnchor) noexcept;

    /// @brief Whether any element has `content-visibility: auto`, so its relevancy is checked.
    KRYS_NODISCARD bool IsObservingContentVisibilityTargets() const noexcept;

    /// @brief The view's size or zoom changed: the next resize steps fire `resize` at the window.
    void SetNeedsDOMWindowResizeEvent() noexcept;

    /// @brief The visual viewport's size changed: the next resize steps fire `resize` at it.
    void SetNeedsVisualViewportResize() noexcept;

    /// @brief The visual viewport moved within the layout viewport: the next scroll steps fire `scroll` at
    /// it.
    void SetNeedsVisualViewportScrollEvent() noexcept;

    /// @brief Fires `resize` at the window if the view's size or zoom changed since the last time.
    /// @see https://drafts.csswg.org/cssom-view/#run-the-resize-steps
    void RunResizeSteps() noexcept;

#pragma endregion

#pragma region Focus - https://html.spec.whatwg.org/multipage/interaction.html#focus

    /// @brief The focused area of the document if it's an element; null if it's the viewport.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#focused-area-of-the-document
    KRYS_NODISCARD Element *FocusedElement() const noexcept
    {
      return _focusedElement.get();
    }

    /// @brief Sets the sequential focus navigation starting point to @p node (as when the user clicks it), or
    /// unsets it if @p node is null, the document or its document element (navigation then starts from the
    /// start of the document).
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#sequential-focus-navigation-starting-point
    void SetSequentialFocusNavigationStartingPoint(Node *node) noexcept;

    /// @brief The sequential focus navigation starting point, if it's set.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#sequential-focus-navigation-starting-point
    KRYS_NODISCARD Node *SequentialFocusNavigationStartingPoint() const noexcept
    {
      return _sequentialFocusNavigationStartingPoint.get();
    }

#pragma endregion

    enum class ResolveStyleType : bool
    {
      Normal,
      Rebuild,
    };

#pragma region Frame and layout

    /// @brief The frame the document is shown in, if any.
    KRYS_NODISCARD web::Frame *Frame() const noexcept;

    /// @brief The host's graphics, which make the document's accelerated image buffers; null without a page.
    KRYS_NODISCARD GraphicsClient *GetGraphicsClient() const noexcept;

    /// @brief The document's window (its relevant global object), if it has been in a frame; it keeps it
    /// after leaving the frame.
    KRYS_NODISCARD web::Window *Window() const noexcept;

    /// @brief Fires @p event at the document's window, if it has one.
    void DispatchWindowEvent(Event &event) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dom.html#load-timing-info
    KRYS_NODISCARD const dom::DocumentLoadTimingInfo &LoadTiming() const noexcept
    {
      return _loadTiming;
    }

    /// @brief Whether the document's parser is running: it's being loaded into a frame.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#active-parser
    KRYS_NODISCARD bool Parsing() const noexcept
    {
      return _parsing;
    }

    /// @brief Sets it, as the parser starts and stops.
    void SetParsing(bool parsing) noexcept
    {
      _parsing = parsing;
    }

    /// @brief Whether something other than a load delays the document's load event: nothing does yet; media
    /// elements will while they fetch (their delaying-the-load-event flag).
    KRYS_NODISCARD bool IsDelayingLoadEvent() const noexcept
    {
      return _loadEventDelayCount != 0;
    }

    /// @brief Starts a delay of the load event.
    void IncrementLoadEventDelayCount() noexcept
    {
      ++_loadEventDelayCount;
    }

    /// @brief Ends a delay of the load event; the last one has the frame check whether the document loaded.
    void DecrementLoadEventDelayCount() noexcept;

    /// @brief Whether the window's load event has fired.
    KRYS_NODISCARD bool LoadEventFinished() const noexcept
    {
      return _loadEventFinished;
    }

    /// @brief An icon link (`<link rel=icon>`) was added, removed or changed: once the document has loaded,
    /// its frame's loader collects its icons again.
    void IconLinksMayHaveChanged() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/document-lifecycle.html#page-showing
    KRYS_NODISCARD bool PageShowing() const noexcept
    {
      return _pageShowing;
    }

    /// @brief The document finished loading: fires `load` at the window, then `pageshow`.
    void ImplicitClose() noexcept;

    /// @brief Fires `load` at the window, with the document as its target.
    void DispatchWindowLoadEvent() noexcept;

    /// @brief Fires `pageshow` at the window if the document isn't showing yet.
    /// @see https://html.spec.whatwg.org/multipage/nav-history-apis.html#fire-a-page-transition-event
    void DispatchPageshowEvent(bool persisted) noexcept;

    /// @brief Runs the pragma directive @p equiv (a `<meta http-equiv>`'s) with @p content: `refresh`,
    /// `content-language` and `default-style`; the others are ignored.
    /// @see https://html.spec.whatwg.org/multipage/semantics.html#pragma-directives
    void ProcessMetaHttpEquiv(DOMStringView equiv, DOMStringView content) noexcept;

    /// @brief The document's language, for elements without a language of their own: its `content-language`
    /// pragma's, or else its response's `Content-Language` header's first language; empty if it has none.
    /// @see https://html.spec.whatwg.org/multipage/semantics.html#pragma-set-default-language
    KRYS_NODISCARD const DOMString &ContentLanguage() const noexcept
    {
      return _contentLanguage;
    }

    /// @brief Sets the document's language, restyling it.
    void SetContentLanguage(DOMString language) noexcept;

    /// @brief Whether an element with a `dir` attribute or a `<bdi>` has been made in the document.
    KRYS_NODISCARD bool IsDirAttributeDirty() const noexcept
    {
      return _isDirAttributeDirty;
    }

    /// @brief Records it.
    void SetIsDirAttributeDirty() noexcept
    {
      _isDirAttributeDirty = true;
    }

    /// @brief Fires `pagehide` at the window if the document is showing.
    /// @see https://html.spec.whatwg.org/multipage/document-lifecycle.html#unload-a-document
    void DispatchPagehideEvent(bool persisted) noexcept;

    /// @brief How many `beforeunload`, `pagehide` and `unload` events of the document are being dispatched:
    /// while there's one, it can't show dialogs.
    /// @see https://html.spec.whatwg.org/multipage/document-lifecycle.html#unload-counter
    KRYS_NODISCARD uint32 UnloadCounter() const noexcept
    {
      return _unloadCounter;
    }

    /// @brief Counts an unload event's dispatch.
    void IncrementUnloadCounter() noexcept
    {
      ++_unloadCounter;
    }

    void DecrementUnloadCounter() noexcept
    {
      krys_debug_assert(_unloadCounter);
      --_unloadCounter;
    }

    /// @brief Starts a timer that runs @p action once, after @p delay, as a task on the timer task source.
    /// @return The timer's handle, which stops it when it's destroyed.
    html::DocumentTimerHandle StartTimer(MonotonicTime::duration delay, Func<void()> action) noexcept;

    /// @brief Starts a timer that runs @p action every @p interval, as a task on the timer task source.
    /// @return The timer's handle, which stops it when it's destroyed.
    html::DocumentTimerHandle StartRepeatingTimer(MonotonicTime::duration interval,
                                                  Func<void()> action) noexcept;

    /// @brief Drops @p timer, which stopped.
    void RemoveTimer(html::DocumentTimer &timer) noexcept;

    /// @brief Suspends the document's animation frame callbacks, as its page is hidden.
    void SuspendAnimationFrameCallbacks() noexcept;

    /// @brief Resumes them.
    void ResumeAnimationFrameCallbacks() noexcept;

    /// @brief Runs the animation frame callbacks with the window's frozen timestamp.
    /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#run-the-animation-frame-callbacks
    void RunAnimationFrameCallbacks() noexcept;

    /// @brief Stops the document's timers and drops its animation frame callbacks and its tasks:
    /// it's leaving its frame.
    void StopActiveDOMObjects() noexcept;

    /// @brief Whether they've been stopped.
    KRYS_NODISCARD bool ActiveDOMObjectsAreStopped() const noexcept
    {
      return _activeDOMObjectsAreStopped;
    }

    /// @brief Suspends the document (as the host hides it): its tasks wait, and its timers,
    /// animation frame callbacks, animations and layout stop, until it's resumed for the same @p reason.
    void Suspend(dom::ReasonForSuspension reason) noexcept;

    /// @brief Resumes the document; and whether it's suspended.
    void Resume(dom::ReasonForSuspension reason) noexcept;

    /// @brief Calls @p element's `PrepareForDocumentSuspension` and `ResumeFromDocumentSuspension` when the
    /// document is suspended and resumed.
    void RegisterForDocumentSuspensionCallbacks(Element &element) noexcept;

    /// @brief Stops calling them.
    void UnregisterForDocumentSuspensionCallbacks(Element &element) noexcept;

    KRYS_NODISCARD bool IsSuspended() const noexcept
    {
      return _isSuspended;
    }

    /// @brief Suspends the document's tasks, timers and animation frame callbacks.
    void SuspendScheduledTasks(dom::ReasonForSuspension reason) noexcept;

    /// @brief Resumes them; and whether they're suspended.
    void ResumeScheduledTasks(dom::ReasonForSuspension reason) noexcept;

    KRYS_NODISCARD bool ScheduledTasksAreSuspended() const noexcept
    {
      return _scheduledTasksAreSuspended;
    }

    /// @brief Suspends the document's timers.
    void SuspendActiveDOMObjects(dom::ReasonForSuspension reason) noexcept;

    /// @brief Resumes them; and whether they're suspended, and why.
    void ResumeActiveDOMObjects(dom::ReasonForSuspension reason) noexcept;

    KRYS_NODISCARD bool ActiveDOMObjectsAreSuspended() const noexcept
    {
      return _activeDOMObjectsAreSuspended;
    }

    KRYS_NODISCARD Maybe<dom::ReasonForSuspension> ReasonForSuspendingActiveDOMObjects() const noexcept
    {
      return _reasonForSuspendingActiveDOMObjects;
    }

    /// @brief Queues a task on @p source that fires @p event at the document's window, if it has one then.
    void QueueTaskToDispatchEventOnWindow(html::TaskSource source, Ref<Event> &&event) noexcept;

    /// @brief Queues a task on @p source that fires @p event at the document.
    void QueueTaskToDispatchEvent(html::TaskSource source, Ref<Event> &&event) noexcept;

    /// @brief The loader of the document's subresources (images), made on first use.
    KRYS_NODISCARD CachedResourceLoader &GetCachedResourceLoader() const noexcept;

    /// @brief Asks the page for a rendering update that runs @p requestedSteps, if the document is in one.
    void ScheduleRenderingUpdate(EnumSet<RenderingUpdateStep> requestedSteps) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#autofocus-candidates
    KRYS_NODISCARD List<WeakPtr<Element>> &AutofocusCandidates() noexcept
    {
      return _autofocusCandidates;
    }

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#autofocus-processed-flag
    KRYS_NODISCARD bool AutofocusProcessed() const noexcept
    {
      return _autofocusProcessed;
    }

    /// @brief Sets it.
    void SetAutofocusProcessed() noexcept
    {
      _autofocusProcessed = true;
    }

    /// @brief The view the document is laid out in: its frame's, if any.
    KRYS_NODISCARD FrameView *View() const noexcept;

    /// @brief The root of the document's render tree, if it has one.
    KRYS_NODISCARD const web::RenderView *GetRenderView() const noexcept
    {
      return _renderView.get();
    }

    /// @brief The same.
    KRYS_NODISCARD web::RenderView *GetRenderView() noexcept
    {
      return _renderView.get();
    }

    /// @brief The document's accessibility cache, created if accessibility is enabled and the document is in
    /// a frame; null otherwise.
    KRYS_NODISCARD AXObjectCache *AxObjectCache() noexcept;

    /// @brief The document's accessibility cache, if it has created one.
    KRYS_NODISCARD AXObjectCache *ExistingAXObjectCache() const noexcept
    {
      return _axObjectCache.get();
    }

    /// @brief Destroys the accessibility cache (with the render tree it describes).
    void ClearAXObjectCache() noexcept;

    /// @brief Whether the render tree is being destroyed; and whether there's one that isn't.
    KRYS_NODISCARD bool RenderTreeBeingDestroyed() const noexcept
    {
      return _renderTreeBeingDestroyed;
    }

    KRYS_NODISCARD bool HasLivingRenderTree() const noexcept
    {
      return _renderView && !_renderTreeBeingDestroyed;
    }

    /// @brief Creates the document's render tree, for the view of its frame.
    void CreateRenderTree() noexcept;

    /// @brief Destroys the document's render tree.
    void DestroyRenderTree() noexcept;

    /// @brief Schedules an update of @p text's renderer after @p lengthOfReplacedText bytes from
    /// @p offsetOfReplacedText were replaced.
    void UpdateTextRenderer(Text &text, uint32 offsetOfReplacedText, uint32 lengthOfReplacedText) noexcept;

    /// @brief Schedules laying out @p element's renderer again after a change to the element.
    void UpdateSVGRenderer(SVGElement &element) noexcept;

    /// @brief Makes the document's window: the document must be in a frame, and not have one yet.
    void CreateDOMWindow() noexcept;

    /// @brief Called when @p frame starts showing the document.
    void DidBecomeCurrentDocumentInFrame(web::Frame &frame) noexcept;

    /// @brief Called when the document's frame stops showing it.
    void WillBeRemovedFromFrame() noexcept;

    /// @brief Whether the document is being printed.
    // Always false: there's no printing.
    KRYS_NODISCARD static bool Printing() noexcept
    {
      return false;
    }

    /// @brief Device pixels per CSS pixel: the frame's media environment's, or 1.
    KRYS_NODISCARD float DeviceScaleFactor() const noexcept;

    /// @brief How a background colour is composited: over what's beneath it.
    KRYS_NODISCARD static CompositeOperator
      CompositeOperatorForBackgroundColor(const Colour &, const RenderElement &) noexcept
    {
      return CompositeOperator::SourceOver;
    }

    /// @brief Whether layout can be scheduled yet: there's a document element and, for an HTML root, a body
    /// with the style sheets before it loaded.
    KRYS_NODISCARD bool ShouldScheduleLayout() const noexcept;

    /// @brief Whether the view has a layout scheduled.
    KRYS_NODISCARD bool IsLayoutPending() const noexcept;

    /// @brief Updates the styles that use viewport units after the view's size changed.
    void UpdateViewportUnitsOnResize() noexcept;

    enum class UpdateLayoutResult : bool
    {
      NoChange,
      ChangesDone,
    };

    /// @brief Lays the document out, then hit tests its layers at the result's location.
    /// @return Whether a layer was hit.
    bool HitTest(const HitTestRequest &request, HitTestResult &result) noexcept;

    bool HitTest(const HitTestRequest &request, const HitTestLocation &location,
                 HitTestResult &result) noexcept;

    /// @brief Updates style, then lays the document out if it needs it; with the options that treat skipped
    /// content as visible, lays out the skipped subtree holding @p context (or every skipped subtree).
    UpdateLayoutResult UpdateLayout(EnumSet<layout::LayoutOptions> layoutOptions = {},
                                    const Element *context = nullptr) noexcept;

    /// @brief The same, without waiting for the pending style sheets.
    UpdateLayoutResult UpdateLayoutIgnorePendingStylesheets(EnumSet<layout::LayoutOptions> layoutOptions = {},
                                                            const Element *context = nullptr) noexcept;

    /// @brief The scrolling element, after updating layout in quirks mode.
    KRYS_NODISCARD RefPtr<Element> ScrollingElementForAPI() noexcept;

    /// @brief Converts absolute quads (or rects) to the client coordinates of the CSSOM View APIs.
    void ConvertAbsoluteToClientQuads(List<QuadF> &quads, const css::ComputedStyle &style) const noexcept;

    void ConvertAbsoluteToClientRects(List<RectF> &rects, const css::ComputedStyle &style) const noexcept;

    void ConvertAbsoluteToClientRect(RectF &rect, const css::ComputedStyle &style) const noexcept;

#pragma endregion

#pragma region Media queries - https://drafts.csswg.org/cssom-view/#the-mediaquerylist-interface

    /// @brief Evaluates the document's `MediaQueryList`s and dispatches their `change` events.
    KRYS_NODISCARD css::MediaQueryMatcher &GetMediaQueryMatcher() noexcept;

    /// @brief Re-evaluates the document's `MediaQueryList`s and fires `change` at each one whose result
    /// changed. The host calls this after changing the media environment.
    /// @see https://drafts.csswg.org/cssom-view/#evaluate-media-queries-and-report-changes
    void EvaluateMediaQueriesAndReportChanges() noexcept;

#pragma endregion

#pragma region Mode - https://dom.spec.whatwg.org/#concept-document-mode

    /// @see https://dom.spec.whatwg.org/#concept-document-quirks
    KRYS_NODISCARD bool InQuirksMode() const noexcept
    {
      return _quirksMode == dom::QuirksMode::Quirks;
    }

    /// @see https://dom.spec.whatwg.org/#concept-document-limited-quirks
    KRYS_NODISCARD bool InLimitedQuirksMode() const noexcept
    {
      return _quirksMode == dom::QuirksMode::LimitedQuirks;
    }

    /// @see https://dom.spec.whatwg.org/#concept-document-no-quirks
    KRYS_NODISCARD bool InNoQuirksMode() const noexcept
    {
      return _quirksMode == dom::QuirksMode::NoQuirks;
    }

#pragma endregion

#pragma region XML Declaration

    /// @brief The XML declaration's encoding, version and standalone value (and whether it gave one), and
    /// whether there was a declaration.
    KRYS_NODISCARD const DOMString &XMLEncoding() const noexcept
    {
      return _xmlEncoding;
    }

    KRYS_NODISCARD const DOMString &XMLVersion() const noexcept
    {
      return _xmlVersion;
    }

    KRYS_NODISCARD bool XMLStandalone() const noexcept
    {
      return _xmlStandalone == StandaloneStatus::Standalone;
    }

    KRYS_NODISCARD StandaloneStatus XMLStandaloneStatus() const noexcept
    {
      return _xmlStandalone;
    }

    KRYS_NODISCARD bool HasXMLDeclaration() const noexcept
    {
      return _hasXMLDeclaration;
    }

    /// @brief Only to be set from the XML parser.
    void SetXMLEncoding(DOMString encoding) noexcept
    {
      _xmlEncoding = krys::move(encoding);
    }

    ExceptionOr<void> SetXMLVersion(DOMString version) noexcept;

    void SetXMLStandalone(bool standalone) noexcept
    {
      _xmlStandalone = standalone ? StandaloneStatus::Standalone : StandaloneStatus::NotStandalone;
    }

    void SetHasXMLDeclaration(bool hasXMLDeclaration) noexcept
    {
      _hasXMLDeclaration = hasXMLDeclaration;
    }

#pragma endregion

    KRYS_NODISCARD bool CanContainRangeEndPoint() const noexcept final
    {
      return true;
    }

    /// @brief A node started referring to the document, which keeps it alive.
    void IncrementReferencingNodeCount() noexcept
    {
      ++_referencingNodeCount;
    }

    /// @brief A node stopped referring to the document: the last one, once the document has no references,
    /// deletes it.
    void DecrementReferencingNodeCount() noexcept;

    /// @brief The encoding the document's bytes were decoded with: UTF-8 unless its loader decoded it with
    /// another.
    /// @see https://dom.spec.whatwg.org/#concept-document-encoding
    KRYS_NODISCARD const krys::text::ICodec &Encoding() const noexcept;

    /// @brief Records the encoding the document's loader decodes it with.
    void SetEncoding(const krys::text::ICodec &encoding) noexcept;

    /// @brief Sets whether parsing into the document attaches declarative shadow roots.
    /// @see https://dom.spec.whatwg.org/#document-allow-declarative-shadow-roots
    void SetAllowDeclarativeShadowRoots(bool allow) noexcept
    {
      _allowDeclarativeShadowRoots = allow;
    }

    /// @brief The element whose assigned access key is @p key, ignoring ASCII case, in the composed tree. The
    /// last in tree order wins, as in Chrome.
    KRYS_NODISCARD RefPtr<Element> ElementForAccessKey(DOMStringView key) noexcept;

    /// @brief Whether the document's design mode is enabled, which makes its document tree editable.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#design-mode-enabled
    KRYS_NODISCARD bool InDesignMode() const noexcept
    {
      return _designModeEnabled;
    }

    /// @brief Hides the document as it's unloaded, firing `visibilitychange` straight away if it was visible.
    /// It stays hidden.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#update-the-visibility-state
    void SetVisibilityHiddenDueToDismissal() noexcept;

    /// @brief Fires `visibilitychange` in a task, as the page is shown or hidden.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#update-the-visibility-state
    void VisibilityStateChanged() noexcept;

    /// @brief The context the document's style sheets are parsed with: its base URL, mode and settings.
    /// Cached until one of them changes.
    KRYS_NODISCARD const css::ParserContext &CssParserContext() const noexcept;

    /// @brief The document's settings: the defaults (`Settings::Default()`) unless the host gave it its own,
    /// or those of the document that created it.
    KRYS_NODISCARD Settings &GetSettings() const noexcept
    {
      return *_settings;
    }

    /// @brief Gives the document @p settings, and resolves its style again with them. Style sheets that were
    /// already parsed aren't parsed again.
    void SetSettings(Ref<Settings> settings) noexcept;

    /// @brief The locale form controls in @p locale (a language tag, from a `lang` attribute) use: the user
    /// interface's, unless @p locale is given and `Settings::LangAttributeAwareFormControlUIEnabled` is on.
    KRYS_NODISCARD i18n::Locale &GetCachedLocale(utf8_stringview locale) const noexcept;

    /// @brief Drops the cached CSS parser context, as something it was made from (the mode, the view)
    /// changed.
    void InvalidateCachedCSSParserContext() noexcept;

    /// @brief The connected shadow roots among the document's shadow-including descendants.
    KRYS_NODISCARD const List<WeakPtr<ShadowRoot>> &InDocumentShadowRoots() const noexcept
    {
      return _inDocumentShadowRoots;
    }

    /// @brief Adds a shadow root to `InDocumentShadowRoots()` as it's connected, or removes it as it's
    /// disconnected.
    void DidInsertInDocumentShadowRoot(ShadowRoot &shadowRoot) noexcept;

    void DidRemoveInDocumentShadowRoot(ShadowRoot &shadowRoot) noexcept;

    /// @brief The document's target element, which `:target` matches; null if there's none.
    /// @see https://html.spec.whatwg.org/multipage/browsing-the-web.html#target-element
    KRYS_NODISCARD Element *CSSTarget() const noexcept;

    /// @brief Makes @p newTarget (or nothing, if it's null) the document's target element, invalidating the
    /// style of the old and new targets.
    void SetCSSTarget(Element *newTarget) noexcept;

    /// @brief The element the fragment @p name indicates: the element with the ID @p name, or else the first
    /// `<a>` whose `name` is @p name (ASCII case-insensitively in quirks mode); null for an empty name.
    /// @see https://html.spec.whatwg.org/multipage/browsing-the-web.html#find-a-potential-indicated-element
    KRYS_NODISCARD Element *FindAnchor(DOMStringView name) const noexcept;

    /// @brief Adds @p element, which mustn't be in it, to the top of the document's top layer. Use
    /// `Element::AddToTopLayer`, which calls this.
    /// @see https://drafts.csswg.org/css-position-4/#add-an-element-to-the-top-layer
    void AddTopLayerElement(Element &element) noexcept;

    /// @brief Removes @p element, which must be in it, from the document's top layer. Use
    /// `Element::RemoveFromTopLayer`, which calls this.
    /// @see https://drafts.csswg.org/css-position-4/#remove-an-element-from-the-top-layer-immediately
    void RemoveTopLayerElement(Element &element) noexcept;

    /// @brief The document's top layer, bottom to top.
    /// @see https://drafts.csswg.org/css-position-4/#document-top-layer
    KRYS_NODISCARD const ListHashSet<Ref<Element>> &TopLayerElements() const noexcept
    {
      return _topLayerElements;
    }

    /// @brief Whether the document's top layer has any elements.
    KRYS_NODISCARD bool HasTopLayerElement() const noexcept
    {
      return !_topLayerElements.empty();
    }

    /// @brief Whether @p element is in the top layer's pending removals: it leaves the top layer once its
    /// `overlay` is `none` (after any transition of it) or it isn't rendered.
    /// @see https://drafts.csswg.org/css-position-4/#document-pending-top-layer-removals
    KRYS_NODISCARD bool IsPendingTopLayerRemoval(const Element &element) const noexcept;

    /// @brief Adds @p element, which must be in the top layer, to its pending removals. Use
    /// `Element::RequestRemoveFromTopLayer`, which calls this.
    void AddPendingTopLayerRemoval(Element &element) noexcept;

    /// @brief Removes the elements pending removal whose `overlay` is `none` or that aren't rendered from the
    /// top layer, in the rendering update.
    /// @see https://drafts.csswg.org/css-position-4/#process-top-layer-removals
    void ProcessTopLayerRemovals() noexcept;

    /// @brief The topmost modal dialog in the top layer, which blocks the document: everything else is inert.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#blocked-by-a-modal-dialog
    KRYS_NODISCARD HTMLDialogElement *ActiveModalDialog() const noexcept;

    /// @brief The open dialogs, in the order they opened.
    /// @see https://html.spec.whatwg.org/multipage/dom.html#open-dialogs-list
    KRYS_NODISCARD const ListHashSet<Ref<HTMLDialogElement>> &OpenDialogs() const noexcept
    {
      return _openDialogs;
    }

    /// @brief Adds a dialog to the open dialogs as it opens, or removes it as it closes.
    void AddOpenDialog(HTMLDialogElement &dialog) noexcept;

    void RemoveOpenDialog(HTMLDialogElement &dialog) noexcept;

    /// @brief Closes what a press and release outside it light dismisses: the auto and hint popovers it
    /// wasn't in or on an invoker of, and the topmost open dialog if its `closedby` is `any`. Run as @p event
    /// (a trusted `pointerdown` or `pointerup`) is about to be dispatched at @p target.
    /// @see https://html.spec.whatwg.org/#light-dismiss-activities
    void HandleLightDismiss(const PointerEvent &event, Node &target) noexcept;

    /// @brief The showing popovers opened as auto popovers, in top layer order.
    /// @see https://html.spec.whatwg.org/#showing-auto-popover-list
    KRYS_NODISCARD List<Ref<HTMLElement>> ShowingAutoPopoverList() const noexcept;

    /// @brief The showing popovers opened as hint popovers, in top layer order.
    /// @see https://html.spec.whatwg.org/multipage/popover.html#showing-hint-popover-list
    KRYS_NODISCARD List<Ref<HTMLElement>> ShowingHintPopoverList() const noexcept;

    /// @brief The last showing hint popover, else the last showing auto popover, if any.
    /// @see https://html.spec.whatwg.org/#topmost-auto-popover
    KRYS_NODISCARD HTMLElement *TopmostAutoOrHintPopover() const noexcept;

    /// @brief Hides the showing hint popovers above @p endpoint (all of them if it isn't one), then the
    /// showing auto popovers above it (or above the hint stack parent if it's a hint popover).
    /// @see https://html.spec.whatwg.org/#hide-all-popovers-until
    void HideAllPopoversUntil(HTMLElement *endpoint, html::FocusPreviousElement focusPreviousElement,
                              html::FireEvents fireEvents) noexcept;

    /// @brief Hides the showing popovers of @p stackType (`Auto` or `Hint`) above @p endpoint, newest first,
    /// or all of them if it isn't one.
    /// @see https://html.spec.whatwg.org/multipage/popover.html#hide-popover-stack-until
    void HidePopoverStackUntil(HTMLElement *endpoint, html::PopoverState stackType,
                               html::FocusPreviousElement focusPreviousElement,
                               html::FireEvents fireEvents) noexcept;

    /// @brief The popover a press on @p node is in, or on an invoker of, if it's a showing auto or hint
    /// popover; the higher in the stacks of the two.
    /// @see https://html.spec.whatwg.org/multipage/popover.html#topmost-clicked-popover
    KRYS_NODISCARD RefPtr<HTMLElement> TopmostClickedPopover(Node &node) const noexcept;

    /// @brief The showing auto popover the first showing hint popover opened from, if any.
    /// @see https://html.spec.whatwg.org/multipage/popover.html#hint-stack-parent
    KRYS_NODISCARD HTMLElement *HintStackParent() const noexcept;

    /// @brief Sets it.
    void SetHintStackParent(HTMLElement *element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/popover.html#hiding-popover-nesting-count
    KRYS_NODISCARD uint32 HidingPopoverNestingCount() const noexcept
    {
      return _hidingPopoverNestingCount;
    }

    /// @brief Counts the popovers being hidden.
    void IncrementHidingPopoverNestingCount() noexcept
    {
      ++_hidingPopoverNestingCount;
    }

    void DecrementHidingPopoverNestingCount() noexcept
    {
      krys_debug_assert(_hidingPopoverNestingCount);
      --_hidingPopoverNestingCount;
    }

    /// @see https://html.spec.whatwg.org/multipage/popover.html#showing-popover
    KRYS_NODISCARD bool IsShowingPopover() const noexcept
    {
      return _isShowingPopover;
    }

    /// @brief Sets it.
    void SetIsShowingPopover(bool value) noexcept
    {
      _isShowingPopover = value;
    }

    /// @brief Whether the style sheets that block rendering have loaded (or are being ignored).
    KRYS_NODISCARD bool HaveStylesheetsLoaded() const noexcept;

    /// @brief Sets whether the fragment is scrolled to once the pending style sheets have loaded.
    void SetGotoAnchorNeededAfterStylesheetsLoad(bool value) noexcept
    {
      _gotoAnchorNeededAfterStylesheetsLoad = value;
    }

    /// @brief Run when the last pending style sheet has loaded: scrolls to the fragment if that waited for
    /// it.
    void DidRemoveAllPendingStylesheet() noexcept;

    /// @brief Whether the document is its frame's (its navigable's active document).
    /// @see https://html.spec.whatwg.org/multipage/document-sequences.html#fully-active
    KRYS_NODISCARD bool IsFullyActive() const noexcept;

    /// @brief The same, if it's been made.
    KRYS_NODISCARD HighlightRegistry *HighlightRegistryIfExists() const noexcept;

    /// @brief The highlights of the target text, which `::target-text` styles: the host marks it, as there
    /// are no text directives.
    KRYS_NODISCARD HighlightRegistry &FragmentHighlightRegistry() noexcept;

    /// @brief The same, if it's been made.
    KRYS_NODISCARD HighlightRegistry *FragmentHighlightRegistryIfExists() const noexcept;

    /// @brief Whether any highlight is registered, so text may need painting with highlights.
    KRYS_NODISCARD bool HasHighlight() const noexcept;

    /// @brief Works out where each highlight range's painting starts and ends, repainting what moved; run at
    /// each rendering update.
    void UpdateHighlightPositions() noexcept;

    /// @brief Run when the parser stops parsing the document: its frame's loader scrolls to the fragment.
    void FinishedParsing() noexcept;

    /// @brief Whether the latest focus change the user made was by clicking.
    KRYS_NODISCARD bool WasLastFocusByClick() const noexcept
    {
      return _latestFocusTrigger == html::FocusTrigger::Click;
    }

    /// @brief The style of the initial containing block, which the document element inherits from.
    /// @note This may end up differing from the used style of the initial containing block due to
    /// adjustments.
    // FIXME: Created on first use if the document hasn't resolved its style (style resolution keeps it up to
    // date), as resolvers are used outside style resolution.
    KRYS_NODISCARD const css::ComputedStyle *InitialContainingBlockStyle() const noexcept;

    /// @brief The used style of the initial containing block: its computed style, with the writing mode and
    /// direction propagated from the document element or `<body>`.
    // FIXME: The style of the render view.
    KRYS_NODISCARD const css::ComputedStyle &RenderViewStyle() const noexcept;

    /// @brief Resolves the styles of the elements that need resolving and applies them.
    void ResolveStyle(ResolveStyleType type = ResolveStyleType::Normal) noexcept;

    /// @brief Resolves style if anything needs resolving.
    /// @return Whether style was resolved.
    bool UpdateStyleIfNeeded() noexcept;

    /// @brief Whether an element's style, or the style sheets, need updating.
    KRYS_NODISCARD bool NeedsStyleRecalc() const noexcept;

    /// @brief Whether style needs updating, and isn't being updated now.
    KRYS_NODISCARD bool HasPendingStyleRecalc() const noexcept;

    /// @brief Whether a full style rebuild is scheduled.
    KRYS_NODISCARD bool HasPendingFullStyleRebuild() const noexcept;

    /// @brief Schedules a style update that resolves every element's style again.
    void ScheduleFullStyleRebuild() noexcept;

    /// @brief Schedules a style update (on a timer with no delay), and a rendering update to paint it.
    void ScheduleStyleRecalc() noexcept;

    /// @brief Cancels the scheduled style update, once nothing needs restyling.
    void UnscheduleStyleRecalc() noexcept;

    /// @brief Whether style is being resolved.
    KRYS_NODISCARD bool InStyleRecalc() const noexcept
    {
      return _inStyleRecalc;
    }

    /// @brief Records an element whose user agent shadow tree is to be updated before style is next resolved;
    /// forgets it; or checks for it.
    void AddElementWithPendingUserAgentShadowTreeUpdate(Element &element) noexcept;

    void RemoveElementWithPendingUserAgentShadowTreeUpdate(Element &element) noexcept;

    KRYS_NODISCARD bool HasElementWithPendingUserAgentShadowTreeUpdate(Element &element) const noexcept;

    /// @brief Whether the document is laid out in the middle of a style update, for container queries.
    /// @brief The elements with boxes whose `container-type` isn't `normal`.
    KRYS_NODISCARD List<Ref<Element>> QueryContainers() const noexcept;

    KRYS_NODISCARD bool HasQueryContainers() const noexcept
    {
      return !_queryContainers.IsEmpty();
    }

    /// @brief Notes whether @p element 's box is a query container.
    void SetIsQueryContainer(Element &element, bool isContainer) noexcept;

    /// @brief The elements with boxes that have an `anchor-name`.
    KRYS_NODISCARD List<Ref<Element>> NamedAnchors() const noexcept;

    void SetIsNamedAnchor(Element &element, bool isAnchor) noexcept;

    /// @brief The elements with absolutely positioned boxes that have `position-try-fallbacks`.
    KRYS_NODISCARD List<Ref<Element>> PositionTryElements() const noexcept;

    void SetHasPositionTryFallbacks(Element &element, bool hasFallbacks) noexcept;

    KRYS_NODISCARD bool IsInStyleInterleavedLayout() const noexcept
    {
      return _isInStyleInterleavedLayout;
    }

    /// @brief Whether a style update is being applied to the render tree.
    KRYS_NODISCARD bool InRenderTreeUpdate() const noexcept
    {
      return _inRenderTreeUpdate;
    }

    /// @brief Whether the style tree resolver is running; it sets this.
    KRYS_NODISCARD bool IsResolvingTreeStyle() const noexcept
    {
      return _isResolvingTreeStyle;
    }

    void SetIsResolvingTreeStyle(bool value) noexcept
    {
      _isResolvingTreeStyle = value;
    }

    /// @brief Whether style is resolved without waiting for the pending style sheets.
    KRYS_NODISCARD bool IsIgnoringPendingStylesheets() const noexcept
    {
      return _ignorePendingStylesheets;
    }

    /// @brief Records that elements were left unstyled while a sheet was pending, so that ignoring the
    /// pending sheets restyles the document.
    void SetHasNodesWithMissingStyle() noexcept
    {
      _hasNodesWithMissingStyle = true;
    }

    KRYS_NODISCARD bool HasNodesWithMissingStyle() const noexcept
    {
      return _hasNodesWithMissingStyle;
    }

    /// @brief The style of @p element (or of one of its pseudo-elements) inheriting from @p parentStyle,
    /// resolved outside style resolution.
    KRYS_NODISCARD UniquePtr<css::ComputedStyle> StyleForElementIgnoringPendingStylesheets(
      Element &element, const css::ComputedStyle *parentStyle,
      const Maybe<css::PseudoElementIdentifier> &pseudoElementIdentifier = null) noexcept;

    /// @brief The document's font selector, which resolves the families its styles name.
    KRYS_NODISCARD css::CSSFontSelector &GetFontSelector() const noexcept;

    /// @brief The same, if it's been made.
    KRYS_NODISCARD css::CSSFontSelector *FontSelectorIfExists() const noexcept;

    /// @brief The loader of the document's web fonts, made on first use.
    KRYS_NODISCARD css::DocumentFontLoader &GetFontLoader() const noexcept;

    /// @brief A request for the web font file at @p url (resolved against the document), or null if it can't
    /// be requested. The file doesn't load until `BeginLoadingFontSoon`.
    KRYS_NODISCARD RefPtr<FontLoadRequest>
      GetFontLoadRequest(utf8_stringview url, bool isInitiatingElementInUserAgentShadowTree) noexcept;

    /// @brief Has @p request's font file start loading soon.
    void BeginLoadingFontSoon(FontLoadRequest &request) noexcept;

    /// @brief Suspends the document's font loads.
    void SuspendFontLoading() noexcept;

    /// @brief Restyles the document after the fonts its font selector provides changed.
    void FontsNeedUpdate(FontSelector &selector) noexcept override;

    /// @brief Drops the matched declarations cache and resolves every style again.
    void InvalidateMatchedPropertiesCacheAndForceStyleRecalc() noexcept;

    /// @brief The same, if it's been made.
    KRYS_NODISCARD DocumentTimeline *ExistingTimeline() const noexcept;

    /// @brief Notes a listener for @p type added to one of the document's nodes or to its window. A type the
    /// document has had a listener for stays noted.
    void AddListenerTypeIfNeeded(const DOMStringAtom &type) noexcept;

    /// @brief Whether an `animationiteration` listener was ever added to the document's nodes or window, so
    /// CSS animations wake for each iteration to fire the event.
    KRYS_NODISCARD bool HasAnimationIterationListener() const noexcept
    {
      return _hasAnimationIterationListener;
    }

    /// @brief Whether a `pointermove` listener was ever added to the document's nodes or window; without one,
    /// moves don't create the event.
    KRYS_NODISCARD bool HasPointerMoveListener() const noexcept
    {
      return _hasPointerMoveListener;
    }

    /// @brief Counts the document's live collections with cached items, by what invalidates them.
    void LiveCollectionCacheAdded(dom::LiveCollectionInvalidation invalidation) noexcept
    {
      ++_liveCollectionCacheCounts[static_cast<size_t>(invalidation)];
    }

    void LiveCollectionCacheRemoved(dom::LiveCollectionInvalidation invalidation) noexcept
    {
      --_liveCollectionCacheCounts[static_cast<size_t>(invalidation)];
    }

    /// @brief Tracks a live collection rooted at its owner's tree, or stops tracking it.
    void AddOwnerTreeLiveCollectionCache(dom::LiveCollection &collection) noexcept;

    void RemoveOwnerTreeLiveCollectionCache(dom::LiveCollection &collection) noexcept;

    /// @brief Clears the caches of the live collections rooted at the trees of their owners.
    void InvalidateOwnerTreeLiveCollectionCaches() noexcept;

    /// @brief Clears what those collections cached that depends on the attribute called @p localName.
    void InvalidateOwnerTreeLiveCollectionCachesForAttribute(DOMStringView localName) noexcept;

    /// @brief Whether a live collection in the document has cached its items, which a change to the tree
    /// could affect.
    KRYS_NODISCARD bool HasLiveCollectionCaches() const noexcept;

    /// @brief Whether a live collection in the document has cached something that depends on the attribute
    /// called @p localName.
    KRYS_NODISCARD bool HasLiveCollectionCachesForAttribute(DOMStringView localName) const noexcept;

    /// @brief Whether a touch or pointer listener was ever added to the document's nodes or window. Without
    /// one, touches aren't dispatched in the document.
    KRYS_NODISCARD bool HasTouchRelatedListener() const noexcept
    {
      return _hasTouchRelatedListener;
    }

    /// @brief Whether a `pointerrawupdate` listener was ever added to the document's nodes or window; without
    /// one, moves don't create the event.
    KRYS_NODISCARD bool HasPointerRawUpdateListener() const noexcept
    {
      return _hasPointerRawUpdateListener;
    }

    /// @brief The relevant animations whose effects target connected elements of the document for which
    /// @p function is true, in composite order.
    KRYS_NODISCARD List<RefPtr<WebAnimation>>
      MatchingAnimations(KRYS_NOESCAPE const Func<bool(Element &)> &function) noexcept;

    /// @brief The document's animation timelines, and those its styles define (scroll and view timelines),
    /// if made; the `Ensure` forms make them.
    KRYS_NODISCARD AnimationTimelinesController *TimelinesController() const noexcept
    {
      return _timelinesController.get();
    }

    KRYS_NODISCARD AnimationTimelinesController &EnsureTimelinesController() noexcept;

    KRYS_NODISCARD css::StyleOriginatedTimelinesController *
      GetStyleOriginatedTimelinesController() const noexcept
    {
      return _styleOriginatedTimelinesController.get();
    }

    KRYS_NODISCARD css::StyleOriginatedTimelinesController &
      EnsureStyleOriginatedTimelinesController() noexcept;

    /// @see https://drafts.csswg.org/web-animations-1/#update-animations-and-send-events
    void UpdateAnimationsAndSendEvents() noexcept;

    /// @brief Updates the scroll timelines that went stale during the rendering update.
    /// @see https://drafts.csswg.org/scroll-animations-1/#event-loop
    void RunPostRenderingUpdateAnimationTasks() noexcept;

    /// @brief Moves the selection's caret on through its blinking.
    void ServiceCaretAnimation() noexcept;

    /// @brief Recomputes the keyframes of the document's CSS animations of the `@keyframes` rule @p name.
    void KeyframesRuleDidChange(const CSSOMString &name) noexcept;

    /// @brief Records that a style uses viewport units, so a change to the viewport restyles.
    void SetHasStyleWithViewportUnits() noexcept
    {
      _hasStyleWithViewportUnits = true;
    }

    KRYS_NODISCARD bool HasStyleWithViewportUnits() const noexcept
    {
      return _hasStyleWithViewportUnits;
    }

    /// @brief The properties a computed style declaration lists, in order.
    KRYS_NODISCARD const FixedList<css::PropertyId> &ExposedComputedCSSPropertyIds() noexcept;

    /// @brief The colour of `-internal-document-text-color`: the `<body>` element's colour, as of its last
    /// style resolution, or black.
    KRYS_NODISCARD const Colour &TextColor() const noexcept
    {
      return _textColor;
    }

    /// @brief Sets it.
    void SetTextColor(const Colour &color) noexcept
    {
      _textColor = color;
    }

    /// @brief The colour of `-webkit-activelink`: the `<body alink>` colour, or the keyword's.
    KRYS_NODISCARD Colour ActiveLinkColor(const css::ComputedStyle &style) const noexcept;

    void SetActiveLinkColor(const Colour &color) noexcept
    {
      _activeLinkColor = color;
    }

    void ResetLinkColor() noexcept;

    void ResetActiveLinkColor() noexcept;

    /// @brief The colour schemes @p style uses: its `color-scheme`, or the document's (from
    /// `<meta name="color-scheme">`) when that's `normal`.
    KRYS_NODISCARD EnumSet<css::computed::ColorSchemeValue>
      ResolvedColorScheme(const css::ComputedStyle *style) const noexcept;

    /// @brief Whether @p style is drawn with the dark appearance: when its colour schemes are dark only, or
    /// include dark and the page is dark.
    KRYS_NODISCARD bool UseDarkAppearance(const css::ComputedStyle *style) const noexcept;

    /// @brief The options system and keyword colours are resolved with for @p style.
    KRYS_NODISCARD css::ColorOptions StyleColorOptions(const css::ComputedStyle *style) const noexcept;

    /// @brief Sets the document's colour schemes from a `<meta name="color-scheme">`'s content.
    void ProcessColorScheme(DOMStringView colorScheme) noexcept;

    /// @brief Takes the document's colour schemes from its first `<meta name="color-scheme">` with a valid
    /// content.
    void MetaElementColorSchemeChanged() noexcept;

    /// @brief The base value of a `random()` shared between the elements of the document (`element-shared`).
    KRYS_NODISCARD double
      LookupCSSRandomBaseValue(const css::specified::calc::RandomCachingKey &key) const noexcept;

    /// @brief The (cached) query for @p selectorString, as used by `querySelector()`, `matches()` and
    /// `closest()`.
    /// @return A `SyntaxError` if @p selectorString isn't a valid selector list.
    /// @see https://dom.spec.whatwg.org/#scope-match-a-selectors-string (steps 1 and 2)
    KRYS_NODISCARD ExceptionOr<dom::SelectorQuery &>
      SelectorQueryForString(DOMStringView selectorString) const noexcept;

  protected:
    /// @brief With nodes still referring to it, the document stops retaining its nodes (the elements it
    /// tracks, its children) and waits for them to go; without, it's deleted.
    void RemovedLastRef() noexcept override;

    /// @brief The teardown shared by the last reference going and leaving the frame: the observers
    /// disconnect.
    void CommonTeardown() noexcept;

    /// @brief Removes the event listeners of the document, its window and its shadow-including descendants.
    void RemoveAllEventListeners() noexcept;

    /// @brief Sets the document's mode, updating what depends on it.
    void SetQuirksMode(dom::QuirksMode mode) noexcept;

    /// @brief Applies a style update to the render tree.
    void UpdateRenderTree(UniquePtr<css::StyleUpdate> styleUpdate) noexcept;

    /// @brief The render tree update the next rendering update applies, made if there's none; schedules that
    /// update.
    KRYS_NODISCARD css::StyleUpdate &EnsurePendingRenderTreeUpdate() noexcept;

    /// @brief Finds the first `base` elements with an `href` and with a `target` in the document tree, and
    /// updates the document base URL and base target from them. Called whenever a `base` element is inserted,
    /// removed or moved, or its `href` or `target` changes.
    void ProcessBaseElement() noexcept;

    /// @brief Recomputes the document base URL and responds to base URL changes.
    /// @see https://html.spec.whatwg.org/multipage/urls-and-fetching.html#document-base-url
    /// @see https://html.spec.whatwg.org/multipage/urls-and-fetching.html#respond-to-base-url-changes
    void UpdateBaseUrl() noexcept;

    /// @see https://html.spec.whatwg.org/#the-document-object:get-the-parent
    KRYS_NODISCARD EventTarget *GetParent(Event &event) const noexcept override;

    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#concept-n-noscript
    KRYS_NODISCARD static bool IsScriptingDisabled() noexcept
    {
      // Scripting is disabled for a node if it's disabled for the node's relevant settings object, or the
      // node document's browsing context is null. It's only enabled for a settings object when the user agent
      // supports scripting, which Krystal.Web doesn't, so it's disabled for every node.
      return true;
    }

#pragma region Type Checks

    /// @brief Whether the document is of each kind `dom::DocumentFlag` describes.
    KRYS_NODISCARD bool IsHTMLDocument() const noexcept
    {
      return _documentFlags.contains(dom::DocumentFlag::IsHTMLDocument);
    }

    KRYS_NODISCARD bool IsXMLDocument() const noexcept
    {
      return _documentFlags.contains(dom::DocumentFlag::IsXMLDocument);
    }

    /// @brief Whether the document is an XML document with the XHTML content type.
    KRYS_NODISCARD bool IsXHTMLDocument() const noexcept
    {
      return _contentType == u8"application/xhtml+xml";
    }

    KRYS_NODISCARD bool IsSVGDocument() const noexcept
    {
      return _documentFlags.contains(dom::DocumentFlag::IsSVGDocument);
    }

    KRYS_NODISCARD bool IsImageDocument() const noexcept
    {
      return _documentFlags.contains(dom::DocumentFlag::IsImageDocument);
    }

#pragma endregion

    /// @brief The live ranges in the document, which mutations update.
    KRYS_NODISCARD List<dom::Range *> &LiveRanges() noexcept
    {
      return _liveRanges;
    }

    /// @brief The node iterators over the document, which removals update.
    KRYS_NODISCARD List<NodeIterator *> &NodeIterators() noexcept
    {
      return _nodeIterators;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::Document)
  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    return node.IsDocumentNode();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
