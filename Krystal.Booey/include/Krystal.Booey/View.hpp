#pragma once

#include "Krystal.Booey/Compositing/TextureMapper.hpp"
#include "Krystal.Booey/ImageBufferRender2DBackend.hpp"
#include "Krystal.Booey/ImageBufferTextures.hpp"
#include "Krystal.Booey/Overlay.hpp"
#include "Krystal.Booey/ViewAccessibility.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Time/MonotonicTime.hpp"
#include "Krystal.Core/Time/Timer.hpp"
#include "Krystal.Core/Types/Expected.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Gfx/Render2D/Renderer2D.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Region.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Net/ResourceError.hpp"
#include "Krystal.PAL/CursorShapes.hpp"
#include "Krystal.PAL/Display.hpp"
#include "Krystal.PAL/DragAndDrop.hpp"
#include "Krystal.PAL/Input/Gamepad.hpp"
#include "Krystal.PAL/Input/KeyModifiers.hpp"
#include "Krystal.PAL/Input/Keys.hpp"
#include "Krystal.PAL/Input/MouseButtons.hpp"
#include "Krystal.PAL/Input/Pointer.hpp"
#include "Krystal.PAL/Input/TextInput.hpp"
#include "Krystal.PAL/Input/TouchpadPan.hpp"
#include "Krystal.PAL/Platform.hpp"
#include "Krystal.Text/FontFaceCache.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/Editing/WritingDirection.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/HTML/CustomElements/CustomElementInterface.hpp"
#include "Krystal.Web/HTML/Forms/DOMFormData.hpp"
#include "Krystal.Web/HTML/Interaction/DragAndDrop/DragActions.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusOptions.hpp"
#include "Krystal.Web/Input/PointerLock/PointerLockController.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Platform/Choosers/FileChooser.hpp"
#include "Krystal.Web/Platform/Cursor.hpp"
#include "Krystal.Web/Platform/Events/PlatformMouseEvent.hpp"
#include "Krystal.Web/Platform/Events/PlatformTouchEvent.hpp"
#include "Krystal.Web/Platform/Pasteboard/DragImage.hpp"
#include "Krystal.Web/Platform/Pasteboard/SelectionData.hpp"
#include <chrono>
#include <filesystem>

namespace krys::boo
{
  /// @brief A navigation the page asks the host for (a link followed or a form submitted), as the host's
  /// handler receives it. The view doesn't navigate: the host loads what it wants.
  struct NavigationRequest
  {
    /// @brief The URL to navigate to: for a form, its action.
    utf8_string Url;
    /// @brief The browsing context named (the link's or the form's target, or the document's base target);
    /// empty for the view's own.
    utf8_string Target;
    /// @brief Whether the target names another browsing context (`_blank` or a name), which the host would
    /// open.
    bool OpensNewWindow {false};
    /// @brief The element that started it: the link or the form.
    RefPtr<web::Element> SourceElement;
    /// @brief The mouse button that followed the link, if a click did.
    Maybe<web::MouseButton> Button;
    /// @brief The modifier keys held as the link was followed or the form submitted.
    bool ShiftKey {false};
    bool CtrlKey {false};
    bool AltKey {false};
    bool MetaKey {false};
    /// @brief The link's `download` attribute, if it has one.
    Maybe<utf8_string> Download;

    /// @brief Whether a form was submitted.
    bool IsFormSubmission {false};
    /// @brief `GET` or `POST`.
    utf8_string Method {u8"GET"};
    /// @brief The form's encoding type, for the host to encode the entries with if it makes a request:
    /// `application/x-www-form-urlencoded`, `multipart/form-data` or `text/plain`.
    utf8_string EncodingType;
    /// @brief The form's entries (its entry list), unencoded.
    RefPtr<web::html::DOMFormData> Entries;
  };

  /// @brief What happened to a load in the view, as the host's load handler hears it.
  enum class LoadEventType : uint8
  {
    /// @brief A document started loading; the view still shows the old one.
    Started,
    /// @brief The loading document is the view's, made and about to be parsed.
    Committed,
    /// @brief The document finished loading.
    Finished,
    /// @brief The document couldn't be loaded (or the load was stopped); the view keeps the old one.
    Failed,
  };

  /// @brief An icon the page names (`<link rel=icon>`, or `/favicon.ico` on `http(s):`), loaded, as the
  /// host's handler receives it.
  struct PageIcon
  {
    utf8_string Url;
    /// @brief Its link's `type`, a hint of its MIME type; empty without one.
    utf8_string MimeType;
    /// @brief The width its link's `sizes` gives first, if any.
    Maybe<uint32> Size;
    /// @brief Its bytes as loaded (PNG, ICO, SVG and so on), for the host to decode; valid during the call.
    Span<const uint8> Data;
  };

  /// @brief A load event: its type, and why it failed.
  struct LoadEvent
  {
    LoadEventType Type {LoadEventType::Started};
    /// @brief The error, for a failure.
    net::ResourceError Error;
  };

  /// @brief Shows a Krystal.Web page: parses its document into the page's main frame, with a view of the
  /// viewport's size; runs Krystal.Web's event loop with the host's time and the page's rendering update once
  /// a frame; composites its layer tree into a `Renderer2D`; and turns the platform layer's mouse and
  /// keyboard input into DOM events.
  /// @note The first view makes Krystal.Booey's `FileLoaderStrategy` Krystal.Web's loader, unless the host
  /// set one, so pages load `file:` images.
  /// @note A menu list's popup and the date and colour pickers show as overlays above the page: while one is
  /// open, it takes the keys and the mouse, and a press outside it closes it.
  /// @note What the host passes in and gets back (the viewport's size, the input's points and the rects it's
  /// told) is in the view's pixels, which are the display's. The page lays out in CSS pixels, each the
  /// device scale factor's view pixels (`SetDeviceScaleFactor`), and is painted at that scale.
  class EditorClient;

  class View
  {
    friend class Overlay;
    KRYS_NON_COPY_MOVABLE(View);

  public:
    class WebClient;
    class DragClient;
    class FrameLoaderClient;

  private:
    /// @brief The page's editor client, which the page owns.
    EditorClient *_editorClient {nullptr};
    /// @brief The page's Krystal.Web client, which the page owns: it hands Krystal.Web the graphics layers
    /// and keeps the root of the page's layer tree.
    WebClient *_webClient {nullptr};
    /// @brief The main frame's loader client, which the frame owns: it asks the navigation handler.
    FrameLoaderClient *_frameLoaderClient {nullptr};
    /// @brief The page's drag client, which the page owns: it starts the view's drag.
    DragClient *_dragClient {nullptr};
    /// @brief The page's accelerated image buffers (its canvases' bitmaps), whose textures go with the view.
    UniquePtr<AcceleratedImageBuffers> _acceleratedImageBuffers {
      CreateUnique<AcceleratedImageBuffers>(_fonts)};
    Ref<web::Frame> _frame;
    text::FontFaceCache _fonts;
    /// @brief Made on the first replay, with the renderer's device.
    UniquePtr<ImageBufferTextures> _imageBuffers;
    /// @brief Composites the page's layer tree: made on the first paint, with the renderer's device.
    UniquePtr<TextureMapper> _textureMapper;
    /// @brief Whether the page may look different since it was last painted.
    bool _needsPaint {true};
    /// @brief The viewport's size in view pixels, which the page lays out over the device scale factor.
    SizeI _viewportPixels;
    /// @brief The buttons held, as the DOM's `buttons` bit set.
    uint16 _buttons {0};
    /// @brief Where the last mouse event was, so moves that don't move can be dropped.
    Maybe<PointI> _lastMousePosition;
    /// @brief The last press, which the next one counts on from if it's a double click.
    int32 _clickCount {0};
    web::MouseButton _lastClickButton {web::MouseButton::None};
    MonotonicTime::duration _lastClickTime {};
    PointI _lastClickPosition;
    /// @brief Whether the window showing the page has system focus.
    bool _focused {true};
    /// @brief The `key` of each key held, which its release reports too.
    HashMap<pal::Key, utf8_string> _heldKeyValues;
    /// @brief The text direction Ctrl with a Shift key chose, applied when they're let go unless another key
    /// is pressed first.
    Maybe<web::WritingDirection> _pendingTextDirection;
    /// @brief The overlay open over the page (a menu list's popup, a picker), if any.
    RefPtr<Overlay> _overlay;
    /// @brief The cursor image last made for the page's cursor, and the frame and hot spot it was made from.
    mutable RefPtr<pal::CursorImage> _cursorImage;
    mutable RefPtr<web::NativeImage> _cursorImageFrame;
    mutable PointI _cursorImageHotSpot;
    /// @brief Whether a button was held as the overlay opened: its release goes to the page.
    bool _pageOwnsPress {false};
    /// @brief The pen's buttons held (its tip, its barrel button or its eraser), as the DOM's `buttons` bit
    /// set.
    uint16 _penButtons {0};
    /// @brief The button the pen pressed with, which its release reports.
    web::MouseButton _penButton {web::MouseButton::None};
    /// @brief The pointing devices the system has, as the host last said.
    pal::PointingDevices _pointingDevices;
    /// @brief Where the view's top-left corner is on the screen, as the host last said.
    PointI _screenOrigin;
    pal::DisplayColour _displayColour;
    /// @brief Locks the pointer (true) or unlocks it (false) for the page, returning whether it did.
    Func<bool(bool)> _pointerLockHandler;
    /// @brief Whether the host has locked the pointer for the page.
    bool _pointerLocked {false};
    /// @brief Exposes the page to assistive technology through the host's window, while attached.
    UniquePtr<ViewAccessibility> _accessibility;
    /// @brief The view whose overlay this view is the content of, while it's shown: its accessibility gets
    /// this view's notifications.
    View *_overlayOwner {nullptr};

    /// @brief A drag that started in the page, which the view runs until it's dropped or cancelled.
    struct ActiveDrag
    {
      /// @brief What's dragged.
      web::SelectionData Data;
      /// @brief What the source allows a drop to do.
      EnumSet<web::DragOperation> SourceOperationMask;
      /// @brief What a drop where the mouse is would do, if anything.
      Maybe<web::DragOperation> Operation;
      /// @brief The image drawn under the cursor, if the drag has one; its size is in device pixels.
      web::DragImage Image;
      /// @brief Where the image's top left corner is from the cursor.
      SizeI ImageOffset;
      /// @brief Whether the image is drawn translucent: the page's own images (an element or the image it
      /// set) and links' labels, which aren't faded already.
      bool FadeImage {false};
      /// @brief Whether the mouse is over the page.
      bool InView {false};
      PointI Position;
      pal::KeyModifiers Modifiers;
    };

    Maybe<ActiveDrag> _drag;

    /// @brief A drag from another application over the view.
    struct SystemDrag
    {
      /// @brief What's dragged.
      web::SelectionData Data;
      /// @brief What a drop where the cursor is would do, if anything.
      Maybe<web::DragOperation> Operation;
      /// @brief Whether the cursor is over the page.
      bool InView {false};
      PointI Position;
    };

    Maybe<SystemDrag> _systemDrag;

    /// @brief A touch on the screen.
    struct ActiveTouch
    {
      /// @brief The host's id for it.
      uint32 HostId {0};
      /// @brief Its id in the page's touch events: the lowest that no other touch has.
      uint32 Id {0};
      web::PlatformTouchPoint Point;
    };

    /// @brief The touches on the screen, the first first.
    List<ActiveTouch> _touches;

    /// @brief What the touches that the page leaves alone are doing.
    enum class GestureState : uint8
    {
      /// @brief Nothing: no touch, or the page has the touches.
      None,
      /// @brief One touch that hasn't moved far: a tap if it lifts soon, a long press if it stays.
      MayTap,
      /// @brief A touch scrolling what's under it.
      Pan,
      /// @brief A touch held still, which asks for a context menu as it lifts.
      LongPress,
      /// @brief Two touches scaling the page.
      Pinch,
    };

    GestureState _gestureState {GestureState::None};
    /// @brief The touch the gesture follows (its id in the page's touch events), and where it began.
    uint32 _gestureTouchId {0};
    PointD _gestureStart;
    /// @brief Where the pan last scrolled to.
    PointD _gestureLast;
    /// @brief The used `touch-action` where the gesture began.
    EnumSet<web::TouchAction> _gestureTouchActions;
    /// @brief Whether the touch can still tap: not when it stopped a fling.
    bool _gestureCanTap {false};
    /// @brief The axes the pan scrolls.
    bool _panX {false};
    bool _panY {false};
    /// @brief The part of the pan not scrolled yet (scrolls are in whole pixels).
    SizeD _panRemainder;
    /// @brief The pan's recent positions, at the event loop's time, which the fling's velocity comes from.
    List<std::pair<MonotonicTime::duration, PointD>> _panSamples;
    /// @brief The page's scale when the pinch began, the distance between its touches then, and the point
    /// between them in the unscaled document, which stays between them.
    float _pinchStartScale {1};
    double _pinchStartDistance {0};
    PointD _pinchDocumentPoint;

    /// @brief The scroll that goes on, slowing, after a pan lifts.
    struct Fling
    {
      /// @brief Where the pan began, which the fling scrolls from.
      PointD Position;
      /// @brief In pixels a second.
      SizeD Velocity;
      SizeD Remainder;
      /// @brief The host's time at the fling's last step.
      MonotonicTime::duration LastTime {};
    };

    Maybe<Fling> _fling;
    /// @brief Fires when a touch has been held still long enough to be a long press.
    Timer _longPressTimer {*this, &View::LongPressed};

    /// @brief A custom element definition the view gives each document it loads.
    struct CustomElementDefinition
    {
      web::DOMStringAtom Name;
      web::html::CustomElementFactory Factory;
      web::html::CustomElementOptions Options;
    };

    List<CustomElementDefinition> _customElements;

    /// @brief Whether the pads drive the page.
    bool _gamepadNavigationEnabled {true};
    /// @brief The direction the pads hold (the D-pad or the left stick), which moves the focus again when its
    /// repeat is due.
    web::html::FocusDirection _gamepadDirection {web::html::FocusDirection::None};
    MonotonicTime::duration _gamepadNextRepeat {};
    /// @brief The host's time when the right stick last scrolled, while it's held.
    Maybe<MonotonicTime::duration> _gamepadLastScroll;
    /// @brief The part of the right stick's scroll not scrolled yet (scrolls are in whole pixels).
    SizeD _gamepadScrollRemainder;

    // FIXME: The system's double click time and distance, once the host reports them.
    constexpr static std::chrono::milliseconds DoubleClickTime {500};
    constexpr static int32 DoubleClickDistance {2};

    // FIXME: The system's touch thresholds, once the host reports them.
    /// @brief How near a tap is to the last for the two to be a double tap.
    constexpr static int32 DoubleTapDistance {20};
    /// @brief How far a touch moves before it's a pan, not a tap.
    constexpr static double PanThreshold {10};
    /// @brief How long a still touch is held before it's a long press.
    constexpr static std::chrono::milliseconds LongPressDuration {500};
    /// @brief How far back the pan's positions give the fling its velocity.
    constexpr static std::chrono::milliseconds FlingSampleWindow {100};
    /// @brief The slowest pan (in pixels a second) that flings, and the speed a fling stops at.
    constexpr static double MinimumFlingVelocity {100};
    constexpr static double StopFlingVelocity {20};
    /// @brief How quickly a fling slows: its velocity falls by a factor of e in this many seconds.
    constexpr static double FlingTimeConstant {0.325};
    /// @brief How far a pinch scales the page.
    constexpr static float MinimumPageScale {1};
    constexpr static float MaximumPageScale {5};

    /// @brief How long a direction is held on the pad before the focus moves again, and how often it moves
    /// after that.
    constexpr static std::chrono::milliseconds GamepadRepeatDelay {500};
    constexpr static std::chrono::milliseconds GamepadRepeatInterval {100};
    /// @brief How far the left stick is pushed before it moves the focus.
    constexpr static float GamepadStickThreshold {0.5f};
    /// @brief How fast the right stick scrolls when pushed all the way, in pixels a second.
    constexpr static double GamepadScrollSpeed {1'500};
    /// @brief The longest time a frame of the right stick scrolls for, so a long frame doesn't jump.
    constexpr static std::chrono::milliseconds GamepadMaximumScrollStep {100};

  public:
    /// @brief A view of an empty document, with a viewport of @p viewportSize (at a device scale factor of
    /// 1).
    explicit View(const SizeI &viewportSize) noexcept;

    ~View() noexcept;

    /// @brief Starts loading a document parsed from @p markup, at @p url (which relative URLs resolve
    /// against); `about:blank` if it's null. The document replaces the current one on a later task: run
    /// `Update` until `IsLoading` is false (or the load handler hears it committed).
    /// @param cachePolicy How its style sheets, images and other resources use the memory cache: `Reload`
    /// loads them again, as reloading a page does.
    void LoadHTML(utf8_string markup, net::Url &&url = {},
                  web::CachePolicy cachePolicy = web::CachePolicy::Use) noexcept;

    /// @brief Starts loading the UTF-8 file at @p path, at the file's URL, through the loader strategy; as
    /// `LoadHTML`, it replaces the current document on a later task.
    /// @param cachePolicy As for `LoadHTML`.
    /// @return An error if the file doesn't exist.
    KRYS_NODISCARD Expected<void> LoadFile(const std::filesystem::path &path,
                                           web::CachePolicy cachePolicy = web::CachePolicy::Use) noexcept;

    /// @brief Starts loading @p url through the loader strategy.
    /// @param cachePolicy As for `LoadHTML`.
    void Load(net::Url &&url, web::CachePolicy cachePolicy = web::CachePolicy::Use) noexcept;

    /// @brief Whether a document is loading.
    KRYS_NODISCARD bool IsLoading() const noexcept;

    /// @brief Stops the loading document, if any: the view keeps its current one.
    void Stop() noexcept;

    /// @brief Calls @p handler as loads start, commit, finish and fail.
    void SetLoadHandler(Func<void(const LoadEvent &)> &&handler) noexcept;

    /// @brief Loads the icons the page names once it's loaded, and again as they change, calling @p handler
    /// with each that loads. Without a handler, none are loaded (a handler set later loads the next ones);
    /// `Settings::IconLoadingEnabled` turns them off for every view.
    void SetIconHandler(Func<void(const PageIcon &)> &&handler) noexcept;

    /// @brief Loads the current document again, its resources revalidated, without its form state.
    void Reload() noexcept;

    /// @brief Defines @p name as a custom element, whose behaviour @p factory creates, in every document the
    /// view loads (before it's parsed, so its parser creates the elements) and in the current one (whose
    /// elements of that name are upgraded).
    /// @return An error if @p name isn't a valid custom element name or the view already defines it.
    KRYS_NODISCARD Expected<void>
      DefineCustomElement(const web::DOMStringAtom &name, web::html::CustomElementFactory &&factory,
                          web::html::CustomElementOptions &&options = {}) noexcept;

    /// @brief Registers the font files (`.ttf`, `.otf`, `.ttc`, `.otc`) in @p directory for every page, so
    /// `font-family` finds them by name; documents already loaded pick them up at their next update.
    /// @return How many faces were registered.
    static uint32 AddFontDirectory(const std::filesystem::path &directory);

    /// @brief Resizes the viewport to @p viewportSize view pixels; the document is laid out again at its
    /// next update.
    void Resize(const SizeI &viewportSize) noexcept;

    /// @brief The viewport's size, in CSS pixels.
    KRYS_NODISCARD SizeI ViewportSize() const noexcept;

    /// @brief Sets how many view pixels make a CSS pixel (@p scale, positive and finite; the display's DPI
    /// over 96 on Windows): the page lays out the viewport's view pixels over it, and paints at it.
    /// `devicePixelRatio` and the `resolution` media feature follow it. It starts at 1.
    void SetDeviceScaleFactor(float scale) noexcept;

    KRYS_NODISCARD float DeviceScaleFactor() const noexcept;

    /// @brief Runs a frame of the page at the host's time @p now: Krystal.Web's event loop (the timers that
    /// are due, such as style and layout, then the queued tasks, each followed by a microtask checkpoint),
    /// then the page's rendering update if something scheduled one. Call it once a frame, before painting,
    /// with a time that only moves forwards (the engine may pause or scale it).
    /// @param budget How long (in real time) tasks may run this frame, if limited.
    /// @return Whether the rendering update ran: the page may look different, so a host that keeps its last
    /// frame paints again.
    bool Update(MonotonicTime::duration now, Maybe<MonotonicTime::duration> budget = null) noexcept;

    /// @brief Runs the page's rendering update now, whether or not one was scheduled.
    void UpdateRendering() noexcept;

    /// @brief How far the viewport is scrolled into the document, in CSS pixels.
    KRYS_NODISCARD PointI ScrollPosition() const noexcept;

    /// @brief Scrolls the viewport to @p position (in CSS pixels), within the document; `scroll` fires at the
    /// next rendering update.
    void ScrollTo(const PointI &position) noexcept;

    /// @brief Paints the page, up to date, into a display list, its composited layers flattened into it; the
    /// list is in CSS pixels.
    KRYS_NODISCARD Ref<const web::DisplayList> Record() noexcept;

    /// @brief Paints the page into @p renderer, between its `Begin` and `End`: the page's layer tree is
    /// flushed, the parts of its layers that changed are painted again, and the layers are composited.
    void Paint(gfx::Renderer2D &renderer) noexcept;

    /// @brief Gives the view the device it will paint with before it first paints, so that the page's
    /// canvases can be read back (`getImageData`) and drawn into each other from the start; without it, they
    /// can be once the view has painted. The view keeps the first device it's given or painted with.
    void SetDevice(gfx::Device &device) noexcept;

    /// @brief Whether the page has changed since it was last painted (or never was).
    KRYS_NODISCARD bool NeedsPaint() const noexcept;

    /// @brief Has the page painted from its box layout rather than the render tree, or not. Documents share
    /// this, as they do their other settings.
    // FIXME: Goes with the render tree, once nothing else needs it.
    void SetUsesBoxLayout(bool usesBoxLayout) noexcept;

    /// @brief Replays @p displayList into @p renderer, with this page's fonts, between its `Begin` and `End`,
    /// in the renderer's units (not scaled by the device scale factor).
    void Replay(const web::DisplayList &displayList, gfx::Renderer2D &renderer) noexcept;

    /// @brief The topmost element at @p point (in viewport coordinates), or null if there's none.
    KRYS_NODISCARD web::Element *HitTest(const PointI &point) noexcept;

    /// @brief Moves the mouse to @p point (in viewport coordinates): mouse events fire at the elements it
    /// leaves and enters, the elements under it become `:hover`, and the cursor follows.
    void MouseMoved(const PointI &point, pal::KeyModifiers modifiers = {}) noexcept;

    /// @brief Presses @p button at @p point: `mousedown` fires, and the element under the mouse and its
    /// ancestors become `:active` until the release. A press soon after the last and near it is a double
    /// click.
    void MousePressed(const PointI &point, pal::MouseButton button,
                      pal::KeyModifiers modifiers = {}) noexcept;

    /// @brief Releases @p button at @p point: `mouseup` fires, then `click` (`auxclick` for other buttons)
    /// and `dblclick` for a double click, and `:active` is cleared.
    void MouseReleased(const PointI &point, pal::MouseButton button,
                       pal::KeyModifiers modifiers = {}) noexcept;

    /// @brief The mouse left the page: it leaves the element it was over, and nothing is `:hover`.
    void MouseLeft() noexcept;

    /// @brief Turns the wheel at @p point by @p notchesX and @p notchesY (positive is away from the user, or
    /// to the right): `wheel` fires at the element under the mouse, then, unless it's cancelled, the nearest
    /// box that can scroll that way scrolls, or else the viewport. A notch is @p settings' lines (or a page),
    /// at 100 pixels per three lines; with Shift, the vertical wheel scrolls sideways.
    /// @return Whether the page cancelled the wheel or scrolled.
    bool MouseWheel(const PointI &point, float notchesX, float notchesY, pal::KeyModifiers modifiers = {},
                    const pal::WheelScrollSettings &settings = pal::GetWheelScrollSettings()) noexcept;

    /// @brief A step of a touchpad's pan at @p point: the content follows the fingers, then any momentum,
    /// as the wheel scrolls (`wheel` fires for each step that moves), and what it scrolled snaps once the pan
    /// and its momentum end. Over an overlay, the steps are its wheel's notches, at 100 pixels a notch.
    /// @return Whether the page cancelled the step or scrolled.
    bool TouchpadPan(const PointI &point, const pal::TouchpadPanInput &input) noexcept;

    /// @brief A pen's input at @p point (in viewport coordinates): the pen moves (hovering or touching),
    /// presses and releases as the mouse does, with its pressure, tilt and twist, as pointer events of type
    /// `pen` (and their compatibility mouse events). Its tip presses the left button, with the barrel button
    /// held the right, and its eraser the eraser button (5); leaving the page leaves the element it was over.
    void PenInput(const PointD &point, const pal::PointerInput &input) noexcept;

    /// @brief A touch's input at @p point (in viewport coordinates): `touchstart`, `touchmove`, `touchend` or
    /// `touchcancel` at the element it began on, with every touch on the screen, each preceded by the touch's
    /// pointer events of type `touch`. While an overlay is open, touches are ignored.
    ///
    /// Touches the page doesn't cancel make gestures, as the used `touch-action` where they began allows:
    /// a touch that moves pans (the box under it scrolls as the wheel scrolls it, after `pointercancel`), and
    /// flings on as `Update` runs if it lifts moving; one that lifts soon taps (a click, with its
    /// compatibility mouse events; two quickly, a double click); one held still is a long press
    /// (`contextmenu` as it lifts); two pinch, scaling the page about the point between them.
    /// @return Whether the page cancelled or handled the touch event.
    bool TouchInput(const PointD &point, const pal::PointerInput &input) noexcept;

    /// @brief The touches on the screen.
    KRYS_NODISCARD uint32 TouchCount() const noexcept
    {
      return static_cast<uint32>(_touches.size());
    }

    /// @brief Tells the page what pointing devices the system has (@p devices): the `pointer`, `hover`,
    /// `any-pointer` and `any-hover` media features and `navigator.maxTouchPoints` follow them. Until the
    /// host does, it's a mouse alone.
    void SetPointingDevices(const pal::PointingDevices &devices) noexcept;

    /// @brief Tells the page where the view's top-left corner is on the screen (@p origin, in the view's
    /// coordinates' units): events' screen coordinates (`screenX`, `screenY`) are relative to the screen's.
    /// Until the host does, the view is at the screen's origin.
    void SetScreenOrigin(const PointI &origin) noexcept
    {
      _screenOrigin = origin;
    }

    /// @brief Where the view's top-left corner is on the screen, as the host last said.
    KRYS_NODISCARD const PointI &ScreenOrigin() const noexcept
    {
      return _screenOrigin;
    }

    /// @brief Tells the page what colours the display it's shown on shows (`IWindow::GetDisplayColour()`),
    /// for its media features (`color-gamut`, `dynamic-range` and `color`). Until the host does, it's sRGB at
    /// 8 bits a component.
    void SetDisplayColour(const pal::DisplayColour &colour) noexcept;

    /// @brief What colours the display shows, as the host last said.
    KRYS_NODISCARD const pal::DisplayColour &GetDisplayColour() const noexcept
    {
      return _displayColour;
    }

    /// @brief The cursor the page wants over it, as of the last mouse move (none while the pointer is
    /// locked); while a drag runs, the drag and drop cursor for what a drop would do.
    KRYS_NODISCARD pal::CursorShape CurrentCursor() const noexcept;

    /// @brief The image the page wants as the cursor over it (`cursor: url()`), for the window's
    /// `SetCursorImage`, or null when it wants a system cursor, `CurrentCursor()`; it's shown at its pixel
    /// size, even for an `image-set()` image of another resolution. An animated image's cursor is the frame
    /// shown as of the last mouse move.
    KRYS_NODISCARD RefPtr<pal::CursorImage> CurrentCursorImage() const noexcept;

    /// @brief Whether a drag that started in the page is running: the mouse's moves move it, the release
    /// drops it and Escape cancels it, and Ctrl makes a drop copy rather than move.
    KRYS_NODISCARD bool IsDragging() const noexcept
    {
      return _drag.has_value();
    }

    /// @brief A drag from another application entered the view, moved over it, left it or was dropped on it,
    /// at @p point (in viewport coordinates; a point outside the viewport is off the page), as @p input
    /// says: the page gets its drag events as for a drag that started in it, and a drop it takes does what
    /// the page or the drop's default says (text inserted into editable content, files given to a file
    /// input, a URL loaded).
    /// @return What a drop at @p point would do, which the window tells the drag's source; after a drop, what
    /// it did. None after a leave, or a drop the page didn't take.
    Maybe<pal::DropOperation> SystemDragInput(const PointI &point, const pal::DragInput &input) noexcept;

    /// @brief Sets what locks the pointer for the page (`requestPointerLock()`) and unlocks it: called with
    /// true, it hides the cursor, keeps it in place and reports the mouse's movement as
    /// `LockedMouseMoved()`, and returns whether it did; called with false, it shows the cursor again.
    /// Without one, pages can't lock the pointer; a page can't lock it while the window doesn't have focus,
    /// and loses it when the window does.
    void SetPointerLockHandler(Func<bool(bool)> &&handler) noexcept;

    /// @brief Whether the pointer is locked for the page.
    KRYS_NODISCARD bool PointerLocked() const noexcept
    {
      return _pointerLocked;
    }

    /// @brief The mouse moved by @p movement view pixels (with the system's acceleration; @p
    /// unadjustedMovement, in the device's counts, without it) while the pointer is locked: `mousemove` fires
    /// at the locked element with the movement, in CSS pixels, where the mouse was when it was locked.
    void LockedMouseMoved(const PointD &movement, const PointD &unadjustedMovement,
                          pal::KeyModifiers modifiers = {}) noexcept;

    /// @brief Presses @p key (again, if @p isAutoRepeat): `keydown` fires at the focused element (or the
    /// body), then `keypress` if it isn't cancelled and the key types text; the focused element becomes focus
    /// visible.
    /// @return Whether the page cancelled the key or handled it (Tab and Shift+Tab move the focus).
    bool KeyPressed(pal::Key key, pal::KeyModifiers modifiers = {}, const pal::KeyText &text = {},
                    bool isAutoRepeat = false) noexcept;

    /// @brief Releases @p key: `keyup` fires at the focused element (or the body).
    /// @return Whether the page cancelled the key.
    bool KeyReleased(pal::Key key, pal::KeyModifiers modifiers = {}) noexcept;

    /// @brief Characters typed without a key press (@p text: the emoji panel, Alt and a keypad code):
    /// `keypress` fires with them, and they're typed unless it's cancelled.
    /// @return Whether the page cancelled or handled it.
    bool InsertText(const utf8_string &text) noexcept;

    /// @brief The input method composes @p text, with @p clauses (the one being converted thick) and the
    /// caret at @p caret (UTF-8 offsets in it): as a key press the input method handled (`keydown` with key
    /// code 229), the focused element's composition becomes it, starting one if there's none; empty text
    /// removes it.
    void SetComposition(const utf8_string &text, Span<const pal::CompositionClause> clauses,
                        uint32 caret) noexcept;

    /// @brief The input method committed @p text: as a key press it handled, the text takes the composition's
    /// place (or is typed, without one).
    void ConfirmComposition(const utf8_string &text) noexcept;

    /// @brief Whether the focused element takes text from the input method (it's editable, or a text field
    /// other than a password field), so the host turns its input method on.
    KRYS_NODISCARD bool AcceptsTextInput() const noexcept;

    /// @brief Where the composition starts (its first line), or else the caret, in viewport coordinates, for
    /// placing the input method's windows; null without either.
    KRYS_NODISCARD Maybe<RectI> TextInputRect() noexcept;

    /// @brief Calls @p handler when the page drops the composition itself (confirming it as the mouse
    /// presses or the window loses focus, or cancelling it as the selection leaves it), so the host's input
    /// method drops its own (`pal::IWindow::CancelComposition()`).
    void SetCompositionDiscardedHandler(Func<void()> &&handler) noexcept;

    /// @brief The pads' input for this frame (@p gamepads, as the input has them after
    /// `pal::Input::BeginFrame()`), at the host's time @p now: the pads drive the page as the keyboard does,
    /// without key events. The D-pad and the left stick move the focus spatially (whatever the page's
    /// settings; again after a delay while held, then repeatedly), A clicks the focused element, B is a close
    /// request (closing a dialog or a popover), the bumpers move the focus as Tab and Shift+Tab do, and the
    /// right stick scrolls the focused element's box (or else the viewport). The focused element becomes
    /// focus visible. While an overlay is open, the pads drive it as its keys do. Call it once a frame; it
    /// does nothing while the mapping is off or the window doesn't have focus.
    void GamepadInput(Span<const pal::Gamepad> gamepads, MonotonicTime::duration now) noexcept;

    /// @brief Turns the pads' mapping onto the page on or off (for pages that read the pads themselves); it
    /// starts on.
    void SetGamepadNavigationEnabled(bool enabled) noexcept;

    KRYS_NODISCARD bool GamepadNavigationEnabled() const noexcept
    {
      return _gamepadNavigationEnabled;
    }

    /// @brief The window showing the page gained (true) or lost (false) system focus: `:focus` matches only
    /// while it's focused, and the focused element gets `focus` or `blur`. A page starts focused.
    void SetFocused(bool focused) noexcept;

    /// @brief The system clipboard's contents changed, whoever changed them: the page fires
    /// `clipboardchange` (once its window has focus, if it doesn't now).
    void SystemClipboardChanged() noexcept;

    /// @brief The page is shown (true) or hidden (false): hidden while its window is minimised or another
    /// view is drawn in its place. Hidden, the page fires `visibilitychange`, suspends its animation frame
    /// callbacks and animations. A page starts shown.
    void SetVisible(bool visible) noexcept;

    /// @brief Whether the page is shown (`SetVisible`).
    KRYS_NODISCARD bool IsVisible() const noexcept;

    /// @brief The rate the host draws the page at, in frames per second: its display's refresh rate with
    /// vsync, or the rate it caps its frames to. Animations align their updates to it. A page starts at 60.
    void SetFramesPerSecond(uint32 framesPerSecond) noexcept;

    /// @brief Lets the page's animated images and SMIL animations play (true), or holds them (false), as a
    /// setting to reduce motion would. A page starts with them playing.
    void SetImageAnimationEnabled(bool enabled) noexcept;

    /// @brief Calls @p handler with each navigation the page asks for (links followed and forms submitted),
    /// other than a link to a fragment of the page, which scrolls to it. The view doesn't navigate: the
    /// handler loads what it wants (`Load`, `LoadFile`, `LoadHTML`).
    void SetNavigationHandler(Func<void(const NavigationRequest &)> &&handler) noexcept;

    /// @brief Calls @p handler when the page asks to be brought to the front (`window.focus()`); the host
    /// decides whether to raise its window. A view without a handler ignores it.
    void SetFocusRequestHandler(Func<void()> &&handler) noexcept;

    /// @brief Calls @p handler when a file input asks for files (a user's click, or `showPicker()`): the host
    /// shows its file picker with the chooser's `Settings()`, then answers it, now or later, with
    /// `ChooseFiles` or `Cancel`. A view without a handler cancels at once, so the input gets `cancel`.
    void SetFileChooserHandler(Func<void(Ref<web::FileChooser>)> &&handler) noexcept;

    /// @brief Exposes the page to assistive technology through @p window, whose client area has the view's
    /// top left at @p origin. The page's accessibility tree is built when assistive technology first asks for
    /// it.
    /// @note A shown overlay's page (a menu list's popup, a picker) is the tree's root's last child.
    void AttachAccessibility(pal::IWindow &window, const PointI &origin = {}) noexcept;

    /// @brief Stops exposing the page to assistive technology.
    void DetachAccessibility() noexcept;

    /// @brief What exposes the page to assistive technology; null if it isn't attached.
    KRYS_NODISCARD ViewAccessibility *Accessibility() const noexcept
    {
      return _accessibility.get();
    }

    /// @brief The view's document: the main frame's.
    KRYS_NODISCARD web::HTMLDocument &Document() const noexcept;

    KRYS_NODISCARD web::Frame &Frame() const noexcept
    {
      return *_frame;
    }

    KRYS_NODISCARD text::FontFaceCache &Fonts() noexcept
    {
      return _fonts;
    }

    /// @brief The overlay open over the page (a menu list's popup, a picker), if any.
    KRYS_NODISCARD Overlay *ShownOverlay() const noexcept
    {
      return _overlay.get();
    }

  private:
    /// @brief A new document is the view's, before it's parsed: it takes the view's focus state and custom
    /// elements.
    void DidClearWindowObject() noexcept;

    /// @brief Confirms the composition, if there is one, and tells the host to drop the input method's: the
    /// mouse pressed, or the window lost focus.
    void ConfirmCompositionForHost() noexcept;

    /// @brief Whether a modal overlay is open, which takes the keys and text input.
    KRYS_NODISCARD bool HasModalOverlay() const noexcept;

    /// @brief A load committed: the new document is painted with the view's focus state.
    void DidCommitLoad() noexcept;

    /// @brief Replaces the document with one parsed from @p markup at once, without a load: the overlays'
    /// content.
    void ReplaceDocument(utf8_string markup) noexcept;

    void ShowOverlay(Overlay &overlay) noexcept;

    void OverlayHidden(Overlay &overlay) noexcept;

    /// @brief Paints the open overlay over the page, at its place in the viewport.
    void PaintOverlay(gfx::Renderer2D &renderer) noexcept;

    /// @brief Paints the drag's image under the cursor, over the page and the overlay.
    void PaintDragImage(gfx::Renderer2D &renderer) noexcept;

    /// @brief Has the animations that run on layers update the page's style, for painting without those.
    void InvalidateLayerAnimations() noexcept;

    /// @brief Paints the page from its box layout, which Krystal.Web brings up to date with what changed.
    void PaintFragments(gfx::Renderer2D &renderer) noexcept;

    /// @brief Replays @p displayList, which covers @p size, into @p renderer.
    void Replay(const web::DisplayList &displayList, gfx::Renderer2D &renderer, const SizeF &size) noexcept;

    /// @brief Draws the drag's image into @p context, if the drag has one.
    void DrawDragImage(web::GraphicsContext &context) const noexcept;

    /// @param movement For a move, how far the mouse moved since the last (@p unadjustedMovement, before the
    /// system's acceleration, while the pointer is locked).
    KRYS_NODISCARD web::PlatformMouseEvent MouseEvent(web::PlatformEvent::Type type, const PointI &point,
                                                      web::MouseButton button, int32 clickCount,
                                                      EnumSet<web::PlatformEvent::Modifier> modifiers,
                                                      const PointD &movement = {},
                                                      const PointD &unadjustedMovement = {}) const noexcept;

    /// @brief The button a move carries: the one held, as Windows' do (the left, then the middle, then the
    /// right).
    KRYS_NODISCARD web::MouseButton HeldButton() const noexcept;

    /// @brief The drag @p item describes, of @p dataTransfer's data, started in the page.
    void DragStarted(web::DragItem item, web::DataTransfer &dataTransfer) noexcept;

    /// @brief The drag moved to @p point (in viewport coordinates), with @p modifiers held: over the page,
    /// it's entered or updated, and off it, it's left.
    void DragMoved(const PointI &point, pal::KeyModifiers modifiers) noexcept;

    /// @brief Ends the drag at @p point: drops it there if @p drop and the page would take it, else cancels
    /// it.
    void EndDrag(const PointI &point, bool drop) noexcept;

    /// @brief Asks the host to lock the pointer for the page.
    KRYS_NODISCARD web::PointerLockRequestResult LockPointer() noexcept;

    /// @brief Asks the host to unlock the pointer.
    bool UnlockPointer() noexcept;

    static void PerformMicrotaskCheckpoint() noexcept;

    /// @brief @p button's bit in the DOM's `buttons` bit set.
    KRYS_NODISCARD static uint16 ButtonsBit(web::MouseButton button) noexcept;

    /// @brief Where @p point, in the viewport's CSS pixels, is on the screen, in CSS pixels.
    KRYS_NODISCARD PointI ToScreen(const PointI &point) const noexcept
    {
      return point + ToSizeI(ToPage(_screenOrigin));
    }

    KRYS_NODISCARD PointD ToScreen(const PointD &point) const noexcept
    {
      auto origin = ToPage(PointD(_screenOrigin));
      return PointD(point.X() + origin.X(), point.Y() + origin.Y());
    }

    /// @brief The topmost element at @p point, in the viewport's CSS pixels.
    KRYS_NODISCARD web::Element *HitTestInPage(const PointI &point) const noexcept;

    /// @brief `MouseWheel` at @p point, in the viewport's CSS pixels.
    bool MouseWheelInPage(const PointI &point, float notchesX, float notchesY, pal::KeyModifiers modifiers,
                          const pal::WheelScrollSettings &settings) noexcept;

    /// @brief @p point, in view pixels, in CSS pixels.
    KRYS_NODISCARD PointI ToPage(const PointI &point) const noexcept;

    KRYS_NODISCARD PointD ToPage(const PointD &point) const noexcept;

    /// @brief @p input, its sizes in CSS pixels.
    KRYS_NODISCARD pal::PointerInput ToPage(const pal::PointerInput &input) const noexcept;

    KRYS_NODISCARD pal::TouchpadPanInput ToPage(const pal::TouchpadPanInput &input) const noexcept;

    /// @brief @p rect, in CSS pixels, in view pixels (the smallest rect of whole view pixels holding it).
    KRYS_NODISCARD RectI ToViewPixels(const RectI &rect) const noexcept;

    /// @brief Resizes the viewport to @p size CSS pixels: an overlay's, which lays out at its owner's
    /// scale.
    void ResizeToLayoutSize(const SizeI &size) noexcept;

    KRYS_NODISCARD web::PlatformMouseEvent PenEvent(web::PlatformEvent::Type type, const PointD &point,
                                                    web::MouseButton button, int32 clickCount,
                                                    const pal::PointerInput &input) const noexcept;

    /// @brief Counts a press of @p button at @p point on from the last, if it's soon after it and within
    /// @p distance of it.
    KRYS_NODISCARD int32 CountClick(const PointI &point, web::MouseButton button,
                                    int32 distance = DoubleClickDistance) noexcept;

    /// @brief A press on the pad, as a key press would be: an activation of the page unless it's a close
    /// request (@p activates), and the focused element becomes focus visible.
    void GamepadInteraction(bool activates) noexcept;

    /// @brief Presses @p key in the open overlay, if there is one.
    /// @return Whether an overlay was open.
    bool GamepadOverlayKey(pal::Key key, pal::KeyModifiers modifiers = {}) noexcept;

    /// @brief The pad moves the focus in @p direction (or an overlay's highlight, as its arrow key does).
    void GamepadMove(web::html::FocusDirection direction) noexcept;

    /// @brief Forgets the pads' held direction and scroll.
    void ResetGamepadState() noexcept;

    /// @brief The right stick scrolled by @p delta pixels.
    void GamepadScroll(const SizeD &delta) noexcept;

    /// @brief Follows the gestures the touches make, after the touch event for @p action of the touch @p id
    /// at @p position, which the page cancelled if @p cancelled.
    void RecogniseGesture(uint32 id, pal::PointerAction action, const PointD &position,
                          bool cancelled) noexcept;

    /// @brief The used `touch-action` of the element at @p point.
    KRYS_NODISCARD EnumSet<web::TouchAction> TouchActionsAt(const PointD &point) noexcept;

    /// @brief Ends the gesture, without its default action.
    void ResetGesture() noexcept;

    /// @brief The touch @p id's pointer events end, as the page loses the touch to a pan or a pinch
    /// (`pointercancel`).
    void CancelTouchPointer(uint32 id, const PointD &position) noexcept;

    /// @brief The pan moved to @p position: what's under its start scrolls by the movement, on the axes it
    /// scrolls.
    void PanTo(const PointD &position) noexcept;

    /// @brief Scrolls what's under @p position by @p delta (the content moving with the touch).
    /// @return Whether something scrolled.
    bool ScrollForTouch(const PointD &position, const SizeD &delta) noexcept;

    /// @brief The pan lifted: it flings on if it was moving fast enough.
    void StartFling() noexcept;

    /// @brief Moves the fling on to the host's time @p now.
    void StepFling(MonotonicTime::duration now) noexcept;

    /// @brief The two touches moved: the page scales by how far apart they are, about the point between them.
    void UpdatePinch() noexcept;

    /// @brief A touch tapped at @p position: a click there, with its compatibility mouse events.
    void Tap(uint32 id, const PointD &position) noexcept;

    /// @brief The long press timer fired: the touch is a long press.
    void LongPressed() noexcept;

    /// @brief A long press of the touch @p id lifted at @p position: the page gets `contextmenu` there.
    void RequestContextMenu(uint32 id, const PointD &position) noexcept;
  };
}
