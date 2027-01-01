#include "Krystal.Booey/View.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Booey/ColorChooserOverlay.hpp"
#include "Krystal.Booey/DataListSuggestionsOverlay.hpp"
#include "Krystal.Booey/DateTimeChooserOverlay.hpp"
#include "Krystal.Booey/FileLoaderStrategy.hpp"
#include "Krystal.Booey/Input.hpp"
#include "Krystal.Booey/PopupMenuOverlay.hpp"
#include "Krystal.Booey/ValidationMessageOverlay.hpp"
#include "Krystal.Core/Threading/ManualWorkQueue.hpp"
#include "Krystal.Core/Time/Timer.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Gfx.Tests/Golden.hpp"
#include "Krystal.Web/Animation/WebAnimation.hpp"
#include "Krystal.Web/ClipboardApi/SystemClipboard.hpp"
#include "Krystal.Web/CSS/CSSOMView/MediaQueryList.hpp"
#include "Krystal.Web/DOM/Collections/NodeList.hpp"
#include "Krystal.Web/DOM/Events/EventListener.hpp"
#include "Krystal.Web/DOM/Events/EventListenerHandle.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/Editing/Markup/Markup.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/Geometry/DOMRect.hpp"
#include "Krystal.Web/HTML/CustomElements/CustomElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDetailsElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDialogElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/HTML/Events/CommandEvent.hpp"
#include "Krystal.Web/HTML/Forms/DOMFormData.hpp"
#include "Krystal.Web/HTML/Window.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "Krystal.Web/Input/PointerEvents/PointerEvent.hpp"
#include "Krystal.Web/Input/TouchEvents/Touch.hpp"
#include "Krystal.Web/Input/TouchEvents/TouchEvent.hpp"
#include "Krystal.Web/Input/TouchEvents/TouchList.hpp"
#include "Krystal.Web/Input/UIEvents/KeyboardEvent.hpp"
#include "Krystal.Web/Input/UIEvents/LegacyKeyCodes.hpp"
#include "Krystal.Web/Loader/Cache/MemoryCache.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Platform/DateComponents.hpp"
#include "Krystal.Web/Platform/PlatformStrategies.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include <filesystem>
#include <format>
#include <fstream>
#include <string>

namespace krys::boo::tests
{
  namespace
  {
    /// @brief Clicks @p element as a user does, with the window's transient activation that opening a picker
    /// needs.
    void UserClick(web::HTMLElement &element) noexcept
    {
      element.NodeDocument().Window()->NotifyActivated();
      element.Click();
    }

    /// @brief A clipboard in memory, in place of the system's: text and markup, named as on Windows, counting
    /// the writes.
    struct MemoryClipboard final : web::SystemClipboard
    {
      constexpr static utf8_stringview TextName = u8"UnicodeText";
      constexpr static utf8_stringview HTMLName = u8"HTML Format";

      int32 Writes {0};
      utf8_string Text;
      utf8_string Markup;

      KRYS_NODISCARD web::ClipboardConvention Convention() const noexcept override
      {
        return web::ClipboardConvention::Windows;
      }

      KRYS_NODISCARD utf8_string FilesRepresentationName() const noexcept override
      {
        return u8"FileDrop";
      }

      KRYS_NODISCARD web::ClipboardChangeCount ChangeCount() noexcept override
      {
        return static_cast<web::ClipboardChangeCount>(Writes);
      }

      KRYS_NODISCARD List<web::SystemClipboardItemInfo> Items() noexcept override
      {
        web::SystemClipboardItemInfo item;
        if (!Text.empty())
        {
          item.RepresentationNames.emplace_back(TextName);
        }
        if (!Markup.empty())
        {
          item.RepresentationNames.emplace_back(HTMLName);
        }
        if (item.RepresentationNames.empty())
        {
          return {};
        }
        return {krys::move(item)};
      }

      KRYS_NODISCARD RefPtr<SharedBuffer>
        ReadRepresentation(uint32 itemIndex, utf8_stringview name,
                           Maybe<web::ClipboardChangeCount>) noexcept override
      {
        const utf8_string *text = name == TextName ? &Text : name == HTMLName ? &Markup : nullptr;
        if (itemIndex != 0 || !text || text->empty())
        {
          return nullptr;
        }
        const auto *bytes = reinterpret_cast<const uint8 *>(text->data());
        return SharedBuffer::Create(Span<const uint8>(bytes, text->size()));
      }

      void Write(const web::SystemClipboardData &data) noexcept override
      {
        ++Writes;
        Clear();
        if (data.empty())
        {
          return;
        }
        for (auto &representation : data.front().Representations)
        {
          auto span = representation.Data->GetSpan();
          utf8_string text(reinterpret_cast<const char8_t *>(span.data()), span.size());
          if (representation.Name == TextName)
          {
            Text = krys::move(text);
          }
          else if (representation.Name == HTMLName)
          {
            Markup = krys::move(text);
          }
        }
      }

      void Clear() noexcept override
      {
        Text.clear();
        Markup.clear();
      }

      void RemoveRepresentations(Span<const utf8_string>) noexcept override
      {
      }

      void SetRepresentations(Span<const web::SystemClipboardRepresentation>) noexcept override
      {
      }
    };

    KRYS_NODISCARD int32 WidthOf(View &view, web::DOMStringView id)
    {
      auto element = view.Document().GetElementById(id);
      REQUIRE(element);
      return element->OffsetWidth();
    }

    /// @brief Records the keyboard events it handles as `type:key/code/keyCode/charCode/location`, with
    /// `+shift` and `+ctrl` for the modifiers.
    struct KeyRecorder : public web::EventListenerCallback
    {
      List<std::string> &Records;

      explicit KeyRecorder(List<std::string> &records) noexcept : Records(records)
      {
      }

      void HandleEvent(web::Event &event) noexcept override
      {
        auto &key = static_cast<web::KeyboardEvent &>(event);
        auto type = key.Type().View();
        auto record =
          std::string(type.begin(), type.end()) + ":" + std::string(key.Key().begin(), key.Key().end()) + "/"
          + std::string(key.Code().begin(), key.Code().end()) + "/" + std::to_string(key.KeyCode()) + "/"
          + std::to_string(key.CharCode()) + "/" + std::to_string(key.Location());
        if (key.ShiftKey())
        {
          record += "+shift";
        }
        if (key.CtrlKey())
        {
          record += "+ctrl";
        }
        Records.push_back(record);
      }
    };

    /// @brief Records the presses, releases and clicks it handles as `type:id/detail`.
    struct ClickRecorder : public web::EventListenerCallback
    {
      List<std::string> &Records;

      explicit ClickRecorder(List<std::string> &records) noexcept : Records(records)
      {
      }

      void HandleEvent(web::Event &event) noexcept override
      {
        auto &mouse = static_cast<web::MouseEvent &>(event);
        auto type = mouse.Type().View();
        auto *node = DynamicDowncast<web::Node>(event.Target().get());
        auto *element = node ? DynamicDowncast<web::Element>(*node) : nullptr;
        auto id = element ? element->GetAttribute(u8"id").value_or(web::DOMString()) : web::DOMString();
        Records.push_back(std::string(type.begin(), type.end()) + ":" + std::string(id.begin(), id.end())
                          + "/" + std::to_string(mouse.Detail()) + "/" + std::to_string(mouse.Buttons()));
      }
    };
  }

  TEST_CASE("View: lays out at the viewport's size", "[UI]")
  {
    View view({400, 300});
    CHECK(view.ViewportSize() == SizeI(400, 300));
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } #half { width: 50% }</style>"
                  u8"<div id=full>a</div><div id=half>b</div>");
    WaitForLoad(view);
    view.UpdateRendering();
    CHECK(WidthOf(view, u8"full") == 400);
    CHECK(WidthOf(view, u8"half") == 200);

    SECTION("A resize lays it out again")
    {
      view.Resize({600, 300});
      view.UpdateRendering();
      CHECK(view.ViewportSize() == SizeI(600, 300));
      CHECK(WidthOf(view, u8"full") == 600);
      CHECK(WidthOf(view, u8"half") == 300);
    }

    SECTION("Loading another document replaces it")
    {
      view.LoadHTML(
        u8"<!DOCTYPE html><style>body { margin: 0 }</style><p id=other style='width: 120px'>c</p>");
      WaitForLoad(view);
      view.UpdateRendering();
      CHECK_FALSE(view.Document().GetElementById(u8"full"));
      CHECK(WidthOf(view, u8"other") == 120);
    }
  }

  TEST_CASE("View: lays out the viewport's pixels at its device scale factor", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } div { height: 50px }</style>"
                  u8"<div id=a style='width: 50%'></div><div id=b></div><input id=field>");
    WaitForLoad(view);
    CHECK(view.DeviceScaleFactor() == 1);
    view.SetDeviceScaleFactor(2);
    view.UpdateRendering();
    CHECK(view.DeviceScaleFactor() == 2);
    CHECK(view.ViewportSize() == SizeI(200, 150));
    CHECK(WidthOf(view, u8"a") == 100);
    CHECK(view.Document().Window()->DevicePixelRatio() == 2);

    SECTION("A resize is in its pixels")
    {
      view.Resize({600, 300});
      view.UpdateRendering();
      CHECK(view.ViewportSize() == SizeI(300, 150));
      CHECK(WidthOf(view, u8"a") == 150);
    }

    SECTION("A fraction lays out as many CSS pixels as fit, to the nearest")
    {
      view.SetDeviceScaleFactor(1.5f);
      CHECK(view.ViewportSize() == SizeI(267, 200));
      // Scales that aren't positive and finite are ignored.
      view.SetDeviceScaleFactor(0);
      view.SetDeviceScaleFactor(std::numeric_limits<float>::infinity());
      CHECK(view.DeviceScaleFactor() == 1.5f);
    }

    SECTION("Points are in its pixels")
    {
      auto a = view.Document().GetElementById(u8"a");
      auto b = view.Document().GetElementById(u8"b");
      CHECK(view.HitTest({20, 90}) == a.get());
      CHECK(view.HitTest({20, 110}) == b.get());
      view.MouseMoved({20, 110});
      CHECK(b->Hovered());

      // The screen is in CSS pixels too.
      view.SetScreenOrigin({100, 200});
      double screenX = 0;
      double screenY = 0;
      auto handle = view.Document().AddEventListener(u8"mousedown", Func<void(web::Event &)>(
                                                                      [&](web::Event &event)
                                                                      {
                                                                        auto &mouse =
                                                                          Downcast<web::MouseEvent>(event);
                                                                        screenX = mouse.ScreenX();
                                                                        screenY = mouse.ScreenY();
                                                                      }));
      view.MousePressed({20, 40}, pal::MouseButton::Left);
      view.MouseReleased({20, 40}, pal::MouseButton::Left);
      CHECK(screenX == 60);
      CHECK(screenY == 120);
    }

    SECTION("The input method's rect is in its pixels")
    {
      auto &field = Downcast<web::HTMLElement>(*view.Document().GetElementById(u8"field"));
      field.Focus();
      view.UpdateRendering();
      auto rect = view.TextInputRect();
      REQUIRE(rect);
      auto box = field.GetBoundingClientRect();
      CHECK(rect->Y() >= static_cast<int32>(box->Y()) * 2);
      CHECK(rect->MaxY() <= static_cast<int32>(box->Bottom()) * 2);
    }
  }

  TEST_CASE("View: every input's points are in its pixels at a device scale factor", "[UI]")
  {
    View view({400, 300});
    view.SetDeviceScaleFactor(2);
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } #a { height: 1000px; touch-action: none }"
                  u8"</style><div id=a contenteditable></div>");
    WaitForLoad(view);
    view.UpdateRendering();

    // Each event as `type:clientX,clientY`, a pointer event's with its type and width.
    List<std::string> records;
    auto record = [&](web::Event &event)
    {
      auto type = event.Type().View();
      auto &mouse = Downcast<web::MouseEvent>(event);
      std::string text = std::string(type.begin(), type.end()) + ":"
                         + std::to_string(static_cast<int>(mouse.ClientX())) + ","
                         + std::to_string(static_cast<int>(mouse.ClientY()));
      if (auto *pointer = DynamicDowncast<web::PointerEvent>(event))
      {
        auto pointerType = utf8_stringview(pointer->PointerType());
        text += "/" + std::string(pointerType.begin(), pointerType.end()) + "/"
                + std::to_string(static_cast<int>(pointer->Width()));
      }
      records.push_back(text);
    };
    List<web::EventListenerHandle> handles;
    for (auto type : {u8"wheel", u8"pointerdown", u8"dragenter"})
    {
      handles.push_back(
        view.Document().AddEventListener(web::DOMStringAtom(type), Func<void(web::Event &)>(record)));
    }

    SECTION("The wheel and a touchpad's pan, whose pixels are the view's")
    {
      (void)view.MouseWheel({40, 60}, 0, 0.03f);
      CHECK(records == List<std::string> {"wheel:20,30"});
      records.clear();
      CHECK(view.TouchpadPan({40, 60}, {.Phase = pal::TouchpadPanPhase::Began}) == false);
      auto scrolled = view.ScrollPosition().Y();
      CHECK(
        view.TouchpadPan({40, 60}, {.Phase = pal::TouchpadPanPhase::Changed, .DeltaX = 0, .DeltaY = -14}));
      CHECK(view.ScrollPosition().Y() == scrolled + 7);
      CHECK(records == List<std::string> {"wheel:20,30"});
    }

    SECTION("A pen and a touch, whose contact is in the view's pixels")
    {
      pal::PointerInput pen;
      pen.Id = 1;
      pen.Type = pal::PointerType::Pen;
      pen.Action = pal::PointerAction::Pressed;
      pen.InContact = true;
      view.PenInput({40, 60}, pen);
      pen.Action = pal::PointerAction::Released;
      pen.InContact = false;
      view.PenInput({40, 60}, pen);

      pal::PointerInput touch;
      touch.Id = 2;
      touch.Type = pal::PointerType::Touch;
      touch.Action = pal::PointerAction::Pressed;
      touch.InContact = true;
      touch.Width = 20;
      touch.Height = 20;
      (void)view.TouchInput({40, 60}, touch);
      touch.Action = pal::PointerAction::Released;
      touch.InContact = false;
      (void)view.TouchInput({40, 60}, touch);
      CHECK(records.size() >= 2);
      CHECK(records[0] == "pointerdown:20,30/pen/1");
      CHECK(records[1] == "pointerdown:20,30/touch/10");
    }

    SECTION("A drag from another application")
    {
      pal::DragInput input;
      input.Action = pal::DragAction::Entered;
      input.ClientX = 40;
      input.ClientY = 60;
      input.AllowedOperations = {pal::DropOperation::Copy};
      input.Content.Text = u8"dropped";
      (void)view.SystemDragInput({40, 60}, input);
      input.Action = pal::DragAction::Left;
      input.Content = {};
      (void)view.SystemDragInput({40, 60}, input);
      CHECK(records == List<std::string> {"dragenter:20,30"});
    }
  }

  TEST_CASE("View: frees a page's document when it loads another, or goes", "[UI]")
  {
    // A page with style, layout, composited layers, a running animation, a transition and a hovered element:
    // all of it goes with the document.
    const utf8_string page =
      u8"<!DOCTYPE html><style>body { margin: 0 } #box { width: 40px; height: 40px; background: teal;"
      u8" transition: background 1s } #box:hover { background: red }"
      u8"#blurred { width: 40px; height: 20px; filter: blur(2px); background: navy;"
      u8" animation: spin 1s infinite } @keyframes spin { to { transform: rotate(90deg) } }</style>"
      u8"<div id=box></div><div id=blurred></div><p>Some <b>text</b></p>";
    auto time = web::html::EventLoop::Current().Now();
    auto run = [&](View &view)
    {
      for (int32 i = 0; i < 3; ++i)
      {
        time += 16ms;
        (void)view.Update(time);
      }
    };

    const auto animationsBefore = web::WebAnimation::Instances().size();
    View view({200, 100});
    view.LoadHTML(utf8_string(page));
    WaitForLoad(view);
    run(view);
    view.MouseMoved({10, 10});
    run(view);
    auto first = CreateWeakPtr<web::Document>(&view.Document());
    auto box = CreateWeakPtr<web::Node>(view.Document().GetElementById(u8"box").get());
    REQUIRE(first);

    view.LoadHTML(u8"<!DOCTYPE html><p>Another page</p>");
    WaitForLoad(view);
    run(view);
    CHECK_FALSE(first);
    CHECK_FALSE(box);
    // Its animations and transitions went with it.
    CHECK(web::WebAnimation::Instances().size() == animationsBefore);

    // A page loaded from files: its style sheets, fonts and images go too.
    const auto directory = std::filesystem::temp_directory_path() / "krystal-ui-freed-page";
    std::filesystem::create_directories(directory);
    const auto scenes = gfx::tests::GoldenDirectory() / "scenes";
    const auto overwrite = std::filesystem::copy_options::overwrite_existing;
    std::filesystem::copy_file(scenes / "fonts" / "Ahem.woff2", directory / "Ahem.woff2", overwrite);
    std::filesystem::copy_file(scenes / "images" / "checker.png", directory / "checker.png", overwrite);
    {
      std::ofstream file(directory / "style.css", std::ios::binary);
      file << "@font-face { font-family: Boxes; src: url(Ahem.woff2) } "
           << "#text { display: inline-block; font: 20px Boxes }";
    }
    {
      std::ofstream file(directory / "page.html", std::ios::binary);
      file << "<!DOCTYPE html><link rel=stylesheet href=style.css><span id=text>XX</span>"
           << "<img id=image src=checker.png>";
    }
    auto loadFromFiles = [&]
    {
      REQUIRE(view.LoadFile(directory / "page.html").has_value());
      WaitForLoad(view);
      for (int32 i = 0; i < 10; ++i)
      {
        run(view);
        web::html::EventLoop::Current().RunUntilIdle();
      }
      auto picture = view.Document().GetElementById(u8"image");
      REQUIRE(picture);
      CHECK(Downcast<web::HTMLImageElement>(*picture).NaturalWidth() > 0);
      auto text = view.Document().GetElementById(u8"text");
      REQUIRE(text);
      CHECK(text->OffsetWidth() == 40);
    };
    loadFromFiles();
    auto fromFiles = CreateWeakPtr<web::Document>(&view.Document());
    view.LoadHTML(u8"<!DOCTYPE html><p>Another page</p>");
    WaitForLoad(view);
    run(view);
    CHECK_FALSE(fromFiles);

    // Loading it again reuses the cached resources the freed document's elements were clients of.
    loadFromFiles();
    std::filesystem::remove_all(directory);

    WeakPtr<web::Document> second;
    {
      View other({200, 100});
      other.LoadHTML(utf8_string(page));
      WaitForLoad(other);
      run(other);
      second = CreateWeakPtr<web::Document>(&other.Document());
      REQUIRE(second);
    }
    CHECK_FALSE(second);
  }

  TEST_CASE("View: a file's lastModified is its modification time", "[UI]")
  {
    using namespace std::chrono;
    const auto path = std::filesystem::temp_directory_path() / "krystal-ui-dated-page.html";
    {
      std::ofstream file(path, std::ios::binary);
      file << "<!DOCTYPE html>";
    }
    const sys_seconds modified = sys_days(2'001y / March / 4) + 5h + 6min + 7s;
    std::filesystem::last_write_time(path, clock_cast<file_clock>(modified));

    View view({200, 100});
    REQUIRE(view.LoadFile(path).has_value());
    WaitForLoad(view);
    auto expected = std::format("{:%m/%d/%Y %H:%M:%S}", current_zone()->to_local(modified));
    CHECK(view.Document().LastModified() == utf8_string(expected.begin(), expected.end()));
    std::filesystem::remove(path);
  }

  TEST_CASE("View: loads files", "[UI]")
  {
    const auto path = std::filesystem::temp_directory_path() / "krystal-ui-page-test.html";
    {
      std::ofstream file(path, std::ios::binary);
      // A byte order mark is decoded away rather than becoming text above the box.
      file << "\xEF\xBB\xBF<!DOCTYPE html><style>body { margin: 0 }</style><div id=box style='width: "
              "75px'>x</div>";
    }

    View view({200, 100});
    REQUIRE(view.LoadFile(path).has_value());
    WaitForLoad(view);
    view.UpdateRendering();
    CHECK(WidthOf(view, u8"box") == 75);
    auto box = view.Document().GetElementById(u8"box");
    REQUIRE(box);
    CHECK(box->OffsetTop() == 0);
    std::filesystem::remove(path);

    CHECK_FALSE(view.LoadFile(path).has_value());
    WaitForLoad(view);
  }

  TEST_CASE(
    "FileLoaderStrategy: reads files on its read queue, and gives them to Krystal.Web on its event loop",
    "[UI]")
  {
    const auto path = std::filesystem::temp_directory_path() / "krystal-ui-queued-read.txt";
    {
      std::ofstream file(path, std::ios::binary);
      file << "queued";
    }

    View view({200, 100});
    ManualWorkQueue queue;
    FileLoaderStrategy loader(&queue);
    Maybe<web::LoadResult> result;
    auto load = [&](const std::filesystem::path &file)
    {
      loader.LoadResource(view.Frame(),
                          net::ResourceRequest(net::Url::FileUrlWithFileSystemPath(file.generic_u8string())),
                          {}, [&](web::LoadResult &&loaded) { result = krys::move(loaded); });
    };

    load(path);
    CHECK_FALSE(result.has_value());
    CHECK(queue.PendingCount() == 1);
    CHECK(queue.RunAll() == 1);
    // Read, the file waits in the event loop's inbox.
    CHECK_FALSE(result.has_value());
    web::html::EventLoop::Current().RunUntilIdle();
    REQUIRE(result.has_value());
    REQUIRE(result->has_value());
    CHECK((*result)->Response.MimeType() == u8"text/plain");
    auto data = (*result)->Data->GetSpan();
    CHECK(utf8_string(data.begin(), data.end()) == u8"queued");

    std::filesystem::remove(path);
    result = null;
    load(path);
    CHECK(queue.RunAll() == 1);
    web::html::EventLoop::Current().RunUntilIdle();
    REQUIRE(result.has_value());
    CHECK_FALSE(result->has_value());
  }

  TEST_CASE("View: defines custom elements in the pages it loads", "[UI]")
  {
    struct Counted : web::html::CustomElement
    {
      int32 &Constructed;

      Counted(web::HTMLElement &element, int32 &constructed) noexcept
          : CustomElement(element), Constructed(constructed)
      {
        ++Constructed;
      }
    };

    int32 constructed = 0;
    View view({200, 100});
    view.LoadHTML(u8"<!DOCTYPE html><x-counter id=old></x-counter>");
    WaitForLoad(view);
    REQUIRE(view
              .DefineCustomElement(u8"x-counter", [&](web::HTMLElement &element)
                                   { return CreateUnique<Counted>(element, constructed); })
              .has_value());
    CHECK(view
            .DefineCustomElement(u8"x-counter",
                                 [](web::HTMLElement &) { return UniquePtr<web::html::CustomElement> {}; })
            .error()
          == "x-counter is already defined");
    CHECK_FALSE(view
                  .DefineCustomElement(u8"counter", [](web::HTMLElement &)
                                       { return UniquePtr<web::html::CustomElement> {}; })
                  .has_value());

    // The current page's elements are upgraded.
    CHECK(constructed == 1);
    CHECK(view.Document().GetElementById(u8"old")->IsDefinedCustomElement());

    // Pages loaded later create them as they're parsed.
    view.LoadHTML(u8"<!DOCTYPE html><x-counter id=a></x-counter><x-counter id=b></x-counter>");
    WaitForLoad(view);
    CHECK(constructed == 3);
    CHECK(view.Document().GetElementById(u8"a")->IsDefinedCustomElement());
    CHECK(view.Document().GetElementById(u8"b")->GetCustomElement() != nullptr);
  }

  TEST_CASE("View: records its painting", "[UI]")
  {
    View view({200, 100});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 }</style>"
                  u8"<div style='width: 40px; height: 20px; background: red'></div>");
    WaitForLoad(view);
    const auto displayList = view.Record();
    // The view's base colour, the root's background over the canvas and the box's background, clipped to the
    // visible contents.
    if (view.Document().GetSettings().UsesBoxLayout)
    {
      // It paints no background the root doesn't have, and clips each part of the page.
      CHECK(displayList->AsText({}).starts_with(u8R"(
(fill-rect-with-color
  (rect at (0,0) size 200x100)
  (color #FFFFFF)))"));
      CHECK(displayList->AsText({}).contains(u8R"((clip
  (rect at (0,0) size 200x100))
(fill-rect-with-color
  (rect at (0,0) size 40x20)
  (color #FF0000))
(restore))"));
      return;
    }
    REQUIRE(displayList->Items().size() == 8u);
    CHECK(displayList->AsText({}).starts_with(u8R"(
(save)
(clip
  (rect at (0,0) size 200x100)))"));
    CHECK(displayList->AsText({}).ends_with(u8R"((fill-composited-rect
  (rect at (0,0) size 40x20)
  (color #FF0000)
  (composite-operation source-over)
  (blend-mode normal))
(restore))"));
  }

  TEST_CASE("View: hit tests, hovers and activates", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } div { height: 50px }"
      u8"#a:hover { width: 100px } #a:active { width: 50px }</style><div id=a></div><div id=b></div>");
    WaitForLoad(view);
    auto a = view.Document().GetElementById(u8"a");
    auto b = view.Document().GetElementById(u8"b");
    CHECK(view.HitTest({10, 10}) == a.get());
    CHECK(view.HitTest({10, 60}) == b.get());

    view.MouseMoved({10, 10});
    view.UpdateRendering();
    CHECK(a->Hovered());
    CHECK(WidthOf(view, u8"a") == 100);

    view.MousePressed({10, 10}, pal::MouseButton::Left);
    view.UpdateRendering();
    CHECK(a->Active());
    CHECK(WidthOf(view, u8"a") == 50);

    // While the button is down, only the active chain stays hovered.
    view.MouseMoved({10, 60});
    CHECK_FALSE(b->Hovered());
    view.MouseReleased({10, 60}, pal::MouseButton::Left);
    CHECK_FALSE(a->Active());
    view.MouseMoved({10, 10});
    CHECK(a->Hovered());
    view.MouseMoved({10, 60});
    CHECK(b->Hovered());
    CHECK_FALSE(a->Hovered());

    view.MouseLeft();
    CHECK_FALSE(b->Hovered());
  }

  TEST_CASE("View: a click that doesn't move doesn't select", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } div { height: 50px }</style><div></div>");
    WaitForLoad(view);
    view.UpdateRendering();

    view.MouseMoved({10, 10});
    CHECK(view.CurrentCursor() == pal::CursorShape::Arrow);

    // Windows reports a move with each press and release, at the same place.
    view.MousePressed({10, 10}, pal::MouseButton::Left);
    view.MouseMoved({10, 10});
    view.UpdateRendering();
    CHECK(view.CurrentCursor() == pal::CursorShape::Arrow);
    view.MouseReleased({10, 10}, pal::MouseButton::Left);
    view.MouseMoved({10, 10});
    CHECK(view.CurrentCursor() == pal::CursorShape::Arrow);
    CHECK_FALSE(view.Document().Selection().IsRange());
  }

  TEST_CASE("View: cursor images", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } div { height: 50px }</style>"
      u8"<div style='cursor: "
      u8"url(data:image/"
      u8"png;base64,iVBORw0KGgoAAAANSUhEUgAAAAYAAAAFCAYAAABmWJ3mAAAAEklEQVR4nGP4z8DQgA0z0EECAAyiLOPFmS/"
      u8"VAAAAAElFTkSuQmCC) 2 3, crosshair'></div>"
      u8"<div style='cursor: "
      u8"image-set(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAYAAADED76LAAAAEUlEQVR4nGNgYPj/"
      u8"Hz8eEQoAQ1d/gZtbdTsAAAAASUVORK5CYII=) 2x) 1 2, auto'></div><div></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    web::html::EventLoop::Current().RunUntilIdle();
    view.UpdateRendering();

    // Over the first box, its image with its hot spot, in straight alpha; the system cursor is the arrow.
    view.MouseMoved({10, 10});
    auto image = view.CurrentCursorImage();
    REQUIRE(image);
    CHECK(image->Width() == 6);
    CHECK(image->Height() == 5);
    CHECK(image->HotSpotX() == 2);
    CHECK(image->HotSpotY() == 3);
    REQUIRE(image->Pixels().size() == 30uz);
    auto pixel = image->Pixels()[0];
    CHECK(pixel >> 24 == 128);
    CHECK(((pixel >> 16) & 0xFF) >= 254);
    CHECK((pixel & 0xFFFF) == 0);
    CHECK(view.CurrentCursor() == pal::CursorShape::Arrow);

    // The same image while the cursor doesn't change.
    view.MouseMoved({20, 20});
    CHECK(view.CurrentCursorImage() == image);

    // An image-set() image's hot spot is in its natural size: in its pixels, twice as far.
    view.MouseMoved({10, 60});
    image = view.CurrentCursorImage();
    REQUIRE(image);
    CHECK(image->Width() == 8);
    CHECK(image->HotSpotX() == 2);
    CHECK(image->HotSpotY() == 4);

    // Elsewhere, a system cursor.
    view.MouseMoved({10, 110});
    CHECK_FALSE(view.CurrentCursorImage());
    CHECK(view.CurrentCursor() == pal::CursorShape::Arrow);
  }

  TEST_CASE("View: dragging a selection shows the I-beam only over text", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; font: 16px sans-serif } div { height: 50px }"
                  u8"</style><div></div><div>text</div><div></div>");
    WaitForLoad(view);
    view.UpdateRendering();

    view.MouseMoved({10, 10});
    view.MousePressed({10, 10}, pal::MouseButton::Left);
    view.MouseMoved({10, 120});
    CHECK(view.CurrentCursor() == pal::CursorShape::Arrow);
    view.MouseMoved({3, 60});
    CHECK(view.CurrentCursor() == pal::CursorShape::IBeam);
    view.MouseMoved({300, 60});
    CHECK(view.CurrentCursor() == pal::CursorShape::Arrow);
    view.MouseReleased({300, 60}, pal::MouseButton::Left);
    CHECK(view.Document().Selection().IsRange());
  }

  TEST_CASE("View: dispatches mouse events and chooses the cursor", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; font: 16px sans-serif } div { height: 50px }"
                  u8"#b { cursor: pointer }</style><div id=a>text</div><div id=b></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    List<std::string> records;
    Ref<web::EventListenerCallback> recorder = CreateRef<ClickRecorder>(records);
    for (auto type : {u8"mousedown", u8"mouseup", u8"click", u8"auxclick", u8"dblclick"})
    {
      view.Document().AddEventListener(web::DOMStringAtom(type), Ref {recorder}, false);
    }

    // The cursor follows the mouse: the arrow over a box, the I-beam over text and the style's cursor.
    view.MouseMoved({300, 10});
    CHECK(view.CurrentCursor() == pal::CursorShape::Arrow);
    view.MouseMoved({3, 10});
    CHECK(view.CurrentCursor() == pal::CursorShape::IBeam);
    view.MouseMoved({10, 60});
    CHECK(view.CurrentCursor() == pal::CursorShape::Hand);

    // Two quick presses in the same place are a double click; the buttons held are reported.
    view.MousePressed({10, 60}, pal::MouseButton::Left);
    view.MouseReleased({10, 60}, pal::MouseButton::Left);
    view.MousePressed({11, 61}, pal::MouseButton::Left);
    view.MouseReleased({11, 61}, pal::MouseButton::Left);
    CHECK(records
          == List<std::string> {"mousedown:b/1/1", "mouseup:b/1/0", "click:b/1/0", "mousedown:b/2/1",
                                "mouseup:b/2/0", "click:b/2/0", "dblclick:b/2/0"});
    records.clear();

    // A press far from the last starts counting again, as does another button.
    view.MousePressed({10, 10}, pal::MouseButton::Left);
    view.MouseReleased({10, 10}, pal::MouseButton::Left);
    view.MousePressed({10, 10}, pal::MouseButton::Right);
    view.MouseReleased({10, 10}, pal::MouseButton::Right);
    CHECK(records
          == List<std::string> {"mousedown:a/1/1", "mouseup:a/1/0", "click:a/1/0", "mousedown:a/1/2",
                                "mouseup:a/1/0", "auxclick:a/1/0"});
  }

  TEST_CASE("View: events' screen coordinates are offset by the view's screen origin", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } div { height: 50px; touch-action: none }"
                  u8"</style><div id=a></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    CHECK(view.ScreenOrigin() == PointI());
    view.SetScreenOrigin({100, 200});

    // Each event as `type:screenX,screenY`.
    List<std::string> records;
    auto record = [&](web::Event &event)
    {
      auto type = event.Type().View();
      std::string text = std::string(type.begin(), type.end()) + ":";
      if (auto *touch = DynamicDowncast<web::TouchEvent>(event))
      {
        auto *first = touch->ChangedTouches()->Item(0);
        text += std::to_string(static_cast<int>(first->ScreenX())) + ","
                + std::to_string(static_cast<int>(first->ScreenY()));
      }
      else
      {
        auto &mouse = Downcast<web::MouseEvent>(event);
        text += std::to_string(static_cast<int>(mouse.ScreenX())) + ","
                + std::to_string(static_cast<int>(mouse.ScreenY()));
      }
      records.push_back(text);
    };
    List<web::EventListenerHandle> handles;
    for (auto type : {u8"mousedown", u8"wheel", u8"touchstart"})
    {
      handles.push_back(
        view.Document().AddEventListener(web::DOMStringAtom(type), Func<void(web::Event &)>(record)));
    }

    view.MousePressed({10, 20}, pal::MouseButton::Left);
    view.MouseReleased({10, 20}, pal::MouseButton::Left);
    (void)view.MouseWheel({30, 40}, 0, 1);
    pal::PointerInput touch;
    touch.Id = 3;
    touch.Type = pal::PointerType::Touch;
    touch.Action = pal::PointerAction::Pressed;
    touch.InContact = true;
    (void)view.TouchInput({5, 6}, touch);
    touch.Action = pal::PointerAction::Released;
    touch.InContact = false;
    (void)view.TouchInput({5, 6}, touch);
    // The tap's compatibility mouse events are where the touch was.
    CHECK(
      records
      == List<std::string> {"mousedown:110,220", "wheel:130,240", "touchstart:105,206", "mousedown:105,206"});
  }

  TEST_CASE("View: pointer lock", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } div { height: 50px }</style>"
                  u8"<div id=a></div><div id=b></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    auto &a = *view.Document().GetElementById(u8"a");

    // Each event as `type:id`, a mouse move's with its movement, and the handler's calls as `lock` and
    // `unlock`.
    List<std::string> records;
    auto record = [&](web::Event &event)
    {
      auto type = event.Type().View();
      auto *node = DynamicDowncast<web::Node>(event.Target().get());
      auto *element = node ? DynamicDowncast<web::Element>(*node) : nullptr;
      auto id =
        element ? element->GetAttribute(u8"id").value_or(web::DOMString()) : web::DOMString(u8"document");
      std::string text = std::string(type.begin(), type.end()) + ":" + std::string(id.begin(), id.end());
      if (event.Type() == web::event_names::MouseMove)
      {
        auto &mouse = static_cast<web::MouseEvent &>(event);
        text += "/" + std::to_string(static_cast<int>(mouse.MovementX())) + ","
                + std::to_string(static_cast<int>(mouse.MovementY()));
      }
      records.push_back(text);
    };
    List<web::EventListenerHandle> handles;
    for (auto type : {u8"pointerlockchange", u8"pointerlockerror", u8"mousemove"})
    {
      handles.push_back(
        view.Document().AddEventListener(web::DOMStringAtom(type), Func<void(web::Event &)>(record)));
    }

    // A press on `a` asks to lock the pointer to it (a press is a user gesture).
    web::PointerLockOptions options;
    handles.push_back(a.AddEventListener(
      u8"mousedown", Func<void(web::Event &)>([&](web::Event &) { a.RequestPointerLock(options); })));
    auto click = [&]
    {
      view.MousePressed({10, 10}, pal::MouseButton::Left);
      view.MouseReleased({10, 10}, pal::MouseButton::Left);
      web::html::EventLoop::Current().RunUntilIdle();
    };

    view.MouseMoved({10, 10});
    records.clear();

    // Without a handler, there's no pointer lock.
    click();
    CHECK(records == List<std::string> {"pointerlockerror:document"});
    CHECK_FALSE(view.PointerLocked());
    records.clear();

    bool hostLocks = true;
    view.SetPointerLockHandler(
      [&](bool locked)
      {
        records.emplace_back(locked ? "lock" : "unlock");
        return hostLocks;
      });

    SECTION("locking, the movement, and Escape unlocking")
    {
      click();
      CHECK(records == List<std::string> {"lock", "pointerlockchange:document"});
      CHECK(view.PointerLocked());
      CHECK(view.CurrentCursor() == pal::CursorShape::Hidden);
      CHECK(view.Document().PointerLockElement().get() == &a);
      records.clear();

      // The movement goes to `a`, with the system's acceleration unless the page asked for the device's own.
      view.LockedMouseMoved({4, -2}, {2, -1});
      CHECK(records == List<std::string> {"mousemove:a/4,-2"});
      records.clear();
      options.UnadjustedMovement = true;
      click();
      view.LockedMouseMoved({4, -2}, {2, -1});
      CHECK(records == List<std::string> {"pointerlockchange:document", "mousemove:a/2,-1"});
      records.clear();

      (void)view.KeyPressed(pal::Key::Escape);
      web::html::EventLoop::Current().RunUntilIdle();
      CHECK(records == List<std::string> {"unlock", "pointerlockchange:document"});
      CHECK_FALSE(view.PointerLocked());
      CHECK(view.CurrentCursor() != pal::CursorShape::Hidden);
      records.clear();

      // Unlocked, moves are the mouse's and carry how far it went.
      view.LockedMouseMoved({4, -2}, {2, -1});
      view.MouseMoved({15, 12});
      CHECK(records == List<std::string> {"mousemove:a/5,2"});
    }

    SECTION("at a device scale factor, the movement is in CSS pixels, but the device's is its own")
    {
      view.SetDeviceScaleFactor(2);
      view.UpdateRendering();
      click();
      REQUIRE(view.PointerLocked());
      records.clear();
      view.LockedMouseMoved({4, -2}, {2, -1});
      options.UnadjustedMovement = true;
      click();
      view.LockedMouseMoved({4, -2}, {2, -1});
      CHECK(records
            == List<std::string> {"mousemove:a/2,-1", "pointerlockchange:document", "mousemove:a/2,-1"});
    }

    SECTION("the window losing focus unlocks it, and a window without focus can't lock it")
    {
      click();
      records.clear();
      view.SetFocused(false);
      web::html::EventLoop::Current().RunUntilIdle();
      CHECK(records == List<std::string> {"unlock", "pointerlockchange:document"});
      CHECK_FALSE(view.PointerLocked());
      records.clear();

      click();
      CHECK(records == List<std::string> {"pointerlockerror:document"});
    }

    SECTION("a host that doesn't lock it")
    {
      hostLocks = false;
      click();
      CHECK(records == List<std::string> {"lock", "pointerlockerror:document"});
      CHECK_FALSE(view.PointerLocked());
    }
  }

  TEST_CASE("View: pens and touches", "[UI]")
  {
    View view({400, 300});
    // The page takes its touches, so they make no gestures.
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } div { height: 50px; touch-action: none }</style>"
      u8"<div id=a></div><div id=b></div>");
    WaitForLoad(view);
    view.UpdateRendering();

    // Each event as `type:id/buttons`, a pointer event's with its type, id and pressure, and a touch event's
    // with its touches.
    List<std::string> records;
    auto record = [&](web::Event &event)
    {
      auto type = event.Type().View();
      auto *node = DynamicDowncast<web::Node>(event.Target().get());
      auto *element = node ? DynamicDowncast<web::Element>(*node) : nullptr;
      auto id = element ? element->GetAttribute(u8"id").value_or(web::DOMString()) : web::DOMString();
      std::string text = std::string(type.begin(), type.end()) + ":" + std::string(id.begin(), id.end());
      if (auto *pointer = DynamicDowncast<web::PointerEvent>(event))
      {
        auto pointerType = pointer->PointerType();
        text += "/" + std::string(pointerType.begin(), pointerType.end())
                + std::to_string(pointer->PointerId()) + "/" + std::to_string(pointer->Buttons()) + "/"
                + std::to_string(static_cast<int>(pointer->Pressure() * 100));
      }
      else if (auto *touch = DynamicDowncast<web::TouchEvent>(event))
      {
        text += "/" + std::to_string(touch->Touches()->Length()) + ","
                + std::to_string(touch->ChangedTouches()->Length());
      }
      else if (auto *mouse = DynamicDowncast<web::MouseEvent>(event))
      {
        text += "/" + std::to_string(mouse->Buttons());
      }
      records.push_back(text);
    };
    List<web::EventListenerHandle> handles;
    for (auto type : {u8"pointerdown", u8"pointermove", u8"pointerup", u8"pointercancel", u8"mousedown",
                      u8"mouseup", u8"click", u8"touchstart", u8"touchmove", u8"touchend", u8"touchcancel"})
    {
      handles.push_back(
        view.Document().AddEventListener(web::DOMStringAtom(type), Func<void(web::Event &)>(record)));
    }

    auto input = [](pal::PointerType type, pal::PointerAction action, uint32 id = 7)
    {
      pal::PointerInput input;
      input.Id = id;
      input.Type = type;
      input.Action = action;
      input.InContact = action == pal::PointerAction::Pressed || action == pal::PointerAction::Moved;
      return input;
    };

    SECTION("a pen hovers, presses and releases as the mouse does, with its pressure and tilt")
    {
      RefPtr<web::PointerEvent> down;
      handles.push_back(view.Document().AddEventListener(
        u8"pointerdown",
        Func<void(web::Event &)>([&](web::Event &event)
                                 { down = ShareRefPtr(&Downcast<web::PointerEvent>(event)); })));

      auto hover = input(pal::PointerType::Pen, pal::PointerAction::Moved);
      hover.InContact = false;
      view.PenInput({10, 10}, hover);
      auto press = input(pal::PointerType::Pen, pal::PointerAction::Pressed);
      press.Pressure = 0.75f;
      press.TiltX = 20;
      press.Twist = 90;
      view.PenInput({10, 10}, press);
      view.PenInput({10, 10}, input(pal::PointerType::Pen, pal::PointerAction::Released));
      CHECK(records
            == List<std::string> {"pointermove:a/pen2/0/0", "pointerdown:a/pen2/1/75", "mousedown:a/1",
                                  "pointerup:a/pen2/0/0", "mouseup:a/0", "click:a/pen2/0/0"});
      REQUIRE(down);
      CHECK(down->TiltX() == 20);
      CHECK(down->Twist() == 90);
      records.clear();

      // The barrel button presses the right button, the eraser the eraser button; a pen without pressure
      // presses at half pressure.
      auto barrel = input(pal::PointerType::Pen, pal::PointerAction::Pressed);
      barrel.BarrelButton = true;
      view.PenInput({10, 60}, barrel);
      view.PenInput({10, 60}, input(pal::PointerType::Pen, pal::PointerAction::Released));
      auto eraser = input(pal::PointerType::Pen, pal::PointerAction::Pressed);
      eraser.Eraser = true;
      view.PenInput({10, 60}, eraser);
      CHECK(down->Button() == 5);
      view.PenInput({10, 60}, input(pal::PointerType::Pen, pal::PointerAction::Released));
      CHECK(records
            == List<std::string> {"pointerdown:b/pen2/2/50", "mousedown:b/2", "pointerup:b/pen2/0/0",
                                  "mouseup:b/0", "pointerdown:b/pen2/32/50", "mousedown:b/32",
                                  "pointerup:b/pen2/0/0", "mouseup:b/0"});
    }

    SECTION("a cancelled pen ends its press without releasing it")
    {
      view.PenInput({10, 10}, input(pal::PointerType::Pen, pal::PointerAction::Pressed));
      REQUIRE(view.Frame().GetEventHandler().MousePressed());
      view.PenInput({10, 10}, input(pal::PointerType::Pen, pal::PointerAction::Cancelled));
      CHECK_FALSE(view.Frame().GetEventHandler().MousePressed());

      // The next press and release click on their own, with no click left from the cancelled press.
      view.PenInput({10, 60}, input(pal::PointerType::Pen, pal::PointerAction::Pressed));
      view.PenInput({10, 60}, input(pal::PointerType::Pen, pal::PointerAction::Released));
      CHECK(records
            == List<std::string> {"pointerdown:a/pen2/1/50", "mousedown:a/1", "pointercancel:a/pen2/0/0",
                                  "pointerdown:b/pen2/1/50", "mousedown:b/1", "pointerup:b/pen2/0/0",
                                  "mouseup:b/0", "click:b/pen2/0/0"});
    }

    SECTION("touches: ids from the lowest free, every touch in the events, and no mouse events")
    {
      auto first = input(pal::PointerType::Touch, pal::PointerAction::Pressed, 100);
      first.Width = 10;
      first.Height = 8;
      first.Pressure = 0.5f;
      (void)view.TouchInput({10, 10}, first);
      (void)view.TouchInput({10, 60}, input(pal::PointerType::Touch, pal::PointerAction::Pressed, 200));
      CHECK(view.TouchCount() == 2);
      (void)view.TouchInput({20, 60}, input(pal::PointerType::Touch, pal::PointerAction::Moved, 200));
      (void)view.TouchInput({10, 10}, input(pal::PointerType::Touch, pal::PointerAction::Released, 100));
      // The first touch's id is free again.
      (void)view.TouchInput({10, 10}, input(pal::PointerType::Touch, pal::PointerAction::Pressed, 300));
      (void)view.TouchInput({}, input(pal::PointerType::Touch, pal::PointerAction::Cancelled, 200));
      (void)view.TouchInput({}, input(pal::PointerType::Touch, pal::PointerAction::Cancelled, 300));
      CHECK(view.TouchCount() == 0);
      CHECK(records
            == List<std::string> {"pointerdown:a/touch3/1/50", "touchstart:a/1,1",
                                  "pointermove:a/touch3/1/50", "pointerdown:b/touch4/1/50",
                                  "touchstart:b/2,1", "pointermove:a/touch3/1/50",
                                  "pointermove:b/touch4/1/50", "touchmove:b/2,1", "pointerup:a/touch3/0/0",
                                  "pointermove:b/touch4/1/50", "touchend:a/1,1", "pointermove:b/touch4/1/50",
                                  "pointerdown:a/touch3/1/50", "touchstart:a/2,1",
                                  "pointercancel:b/touch4/0/0", "pointermove:a/touch3/1/50",
                                  "touchcancel:b/0,1", "pointercancel:a/touch3/0/0", "touchcancel:a/0,1"});
    }

    SECTION("the pointing devices: media features")
    {
      auto &window = *view.Document().Window();
      CHECK(window.MatchMedia(u8"(pointer: fine) and (hover: hover)")->Matches());

      view.SetPointingDevices({.Mouse = false, .Pen = false, .Touch = true, .MaxTouchPoints = 10});
      CHECK(window.MatchMedia(u8"(pointer: coarse) and (hover: none)")->Matches());
      CHECK(window.MatchMedia(u8"(any-pointer: coarse) and (any-hover: none)")->Matches());
      CHECK_FALSE(window.MatchMedia(u8"(any-pointer: fine)")->Matches());

      view.SetPointingDevices({.Mouse = true, .Pen = true, .Touch = true, .MaxTouchPoints = 5});
      CHECK(
        window.MatchMedia(u8"(pointer: fine) and (any-pointer: coarse) and (any-pointer: fine)")->Matches());
      CHECK(window.MatchMedia(u8"(any-hover: hover)")->Matches());
    }
  }

  TEST_CASE("View: a tap puts the caret under the finger, as a click does", "[UI]")
  {
    // In the middle of "wonderful", which runs from 6 to 15.
    const PointI point(120, 10);

    // Each in its own view, as a click and a tap at the same place would count as a double click.
    auto caretOffsetAfter = [&](auto press)
    {
      View view({400, 100});
      view.LoadHTML(u8"<!DOCTYPE html><div id=e contenteditable style='margin: 0; font: 20px monospace'>"
                    u8"hello wonderful world</div>");
      WaitForLoad(view);
      view.UpdateRendering();
      press(view);
      auto &selection = view.Document().Selection();
      REQUIRE(selection.IsCaret());
      return selection.Selection().Start().DeprecatedEditingOffset();
    };

    const auto clicked = caretOffsetAfter(
      [&](View &view)
      {
        view.MousePressed(point, pal::MouseButton::Left);
        view.MouseReleased(point, pal::MouseButton::Left);
      });
    CHECK(clicked > 6);
    CHECK(clicked < 15);

    const auto tapped = caretOffsetAfter(
      [&](View &view)
      {
        pal::PointerInput touch;
        touch.Id = 1;
        touch.Type = pal::PointerType::Touch;
        touch.Action = pal::PointerAction::Pressed;
        touch.InContact = true;
        (void)view.TouchInput(PointD(point), touch);
        touch.Action = pal::PointerAction::Released;
        touch.InContact = false;
        (void)view.TouchInput(PointD(point), touch);
      });
    CHECK(tapped == clicked);
  }

  TEST_CASE("View: gestures", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } div { height: 50px }"
      u8"#none { touch-action: none } #panx { touch-action: pan-x } #tall { width: 2000px; height: 2000px }"
      u8"</style><div id=a></div><div id=none></div><div id=panx></div><div id=tall></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    auto &loop = web::html::EventLoop::Current();
    auto now = loop.Now();
    auto frame = [&](std::chrono::milliseconds delta = std::chrono::milliseconds(16))
    {
      now += delta;
      (void)view.Update(now);
    };

    // Each event as `type:id`, a pointer event's with its type and id.
    List<std::string> records;
    auto record = [&](web::Event &event)
    {
      auto type = event.Type().View();
      auto *node = DynamicDowncast<web::Node>(event.Target().get());
      auto *element = node ? DynamicDowncast<web::Element>(*node) : nullptr;
      auto id = element ? element->GetAttribute(u8"id").value_or(web::DOMString()) : web::DOMString();
      std::string text = std::string(type.begin(), type.end()) + ":" + std::string(id.begin(), id.end());
      if (auto *pointer = DynamicDowncast<web::PointerEvent>(event))
      {
        auto pointerType = pointer->PointerType();
        text +=
          "/" + std::string(pointerType.begin(), pointerType.end()) + std::to_string(pointer->PointerId());
      }
      records.push_back(text);
    };
    List<web::EventListenerHandle> handles;
    for (auto type : {u8"pointerdown", u8"pointerup", u8"pointercancel", u8"mousedown", u8"mouseup",
                      u8"click", u8"dblclick", u8"contextmenu"})
    {
      handles.push_back(
        view.Document().AddEventListener(web::DOMStringAtom(type), Func<void(web::Event &)>(record)));
    }
    // On the document, touchmove's listeners are passive unless they say otherwise; on `tall` they aren't.
    auto cancel = [&](utf8_stringview type, bool onTall = false)
    {
      web::EventTarget &target =
        onTall ? static_cast<web::EventTarget &>(*view.Document().GetElementById(u8"tall")) : view.Document();
      handles.push_back(
        target.AddEventListener(web::DOMStringAtom(type),
                                Func<void(web::Event &)>([](web::Event &event) { event.PreventDefault(); })));
    };

    auto touch = [&](pal::PointerAction action, PointD point, uint32 id = 1)
    {
      pal::PointerInput input;
      input.Id = id;
      input.Type = pal::PointerType::Touch;
      input.Action = action;
      input.InContact = action == pal::PointerAction::Pressed || action == pal::PointerAction::Moved;
      (void)view.TouchInput(point, input);
    };
    auto tap = [&](PointD point)
    {
      touch(pal::PointerAction::Pressed, point);
      touch(pal::PointerAction::Released, point);
    };

    SECTION("a tap clicks, with its compatibility mouse events; two quickly, a double click")
    {
      tap({10, 10});
      CHECK(records
            == List<std::string> {"pointerdown:a/touch3", "pointerup:a/touch3", "mousedown:a", "mouseup:a",
                                  "click:a/touch3"});
      records.clear();
      tap({14, 12});
      CHECK(records
            == List<std::string> {"pointerdown:a/touch3", "pointerup:a/touch3", "mousedown:a", "mouseup:a",
                                  "click:a/touch3", "dblclick:a"});
    }

    SECTION("a cancelled pointerdown stops the tap's compatibility mouse events, not its click")
    {
      cancel(u8"pointerdown");
      tap({10, 10});
      CHECK(records == List<std::string> {"pointerdown:a/touch3", "pointerup:a/touch3", "click:a/touch3"});
    }

    SECTION("a cancelled touchend stops the click too")
    {
      cancel(u8"touchend");
      tap({10, 10});
      CHECK(records == List<std::string> {"pointerdown:a/touch3", "pointerup:a/touch3"});
    }

    SECTION("a long press asks for a context menu as it lifts, and doesn't tap")
    {
      touch(pal::PointerAction::Pressed, {10, 10});
      frame(std::chrono::milliseconds(400));
      CHECK(records == List<std::string> {"pointerdown:a/touch3"});
      frame(std::chrono::milliseconds(200));
      touch(pal::PointerAction::Released, {10, 10});
      CHECK(records
            == List<std::string> {"pointerdown:a/touch3", "pointerup:a/touch3", "contextmenu:a/touch3"});
    }

    SECTION("the right button asks for a context menu too, after its press")
    {
      view.MousePressed({10, 10}, pal::MouseButton::Right);
      view.MouseReleased({10, 10}, pal::MouseButton::Right);
      CHECK(records
            == List<std::string> {"pointerdown:a/mouse1", "mousedown:a", "contextmenu:a/mouse1",
                                  "pointerup:a/mouse1", "mouseup:a"});
    }

    SECTION("a pan scrolls what's under it, after pointercancel, then flings on")
    {
      touch(pal::PointerAction::Pressed, {100, 200});
      // Within the threshold, nothing scrolls.
      touch(pal::PointerAction::Moved, {100, 195});
      CHECK(view.ScrollPosition() == PointI());
      touch(pal::PointerAction::Moved, {100, 150});
      CHECK(records == List<std::string> {"pointerdown:tall/touch3", "pointercancel:tall/touch3"});
      CHECK(view.ScrollPosition() == PointI(0, 50));
      frame();
      touch(pal::PointerAction::Moved, {100, 100});
      CHECK(view.ScrollPosition() == PointI(0, 100));
      touch(pal::PointerAction::Released, {100, 100});
      // No pointerup or click follows the cancelled pointer.
      CHECK(records == List<std::string> {"pointerdown:tall/touch3", "pointercancel:tall/touch3"});

      // It flung at 100 pixels in 16ms, and slows as the frames go.
      frame();
      auto first = view.ScrollPosition().Y();
      CHECK(first > 100);
      frame();
      auto second = view.ScrollPosition().Y();
      CHECK(second - first > 0);
      CHECK(second - first < first - 100);
      frame(std::chrono::milliseconds(5'000));
      auto stopped = view.ScrollPosition();
      frame();
      CHECK(view.ScrollPosition() == stopped);
    }

    SECTION("a touch stops the fling, and doesn't tap")
    {
      touch(pal::PointerAction::Pressed, {100, 200});
      touch(pal::PointerAction::Moved, {100, 150});
      frame();
      touch(pal::PointerAction::Moved, {100, 100});
      touch(pal::PointerAction::Released, {100, 100});
      frame();
      records.clear();
      tap({100, 100});
      auto stopped = view.ScrollPosition();
      frame();
      CHECK(view.ScrollPosition() == stopped);
      CHECK(records == List<std::string> {"pointerdown:tall/touch3", "pointerup:tall/touch3"});
    }

    SECTION("touch-action: none leaves the touch to the page")
    {
      touch(pal::PointerAction::Pressed, {10, 60});
      touch(pal::PointerAction::Moved, {10, 160});
      touch(pal::PointerAction::Released, {10, 160});
      CHECK(view.ScrollPosition() == PointI());
      CHECK(records == List<std::string> {"pointerdown:none/touch3", "pointerup:none/touch3"});
    }

    SECTION("touch-action: pan-x pans sideways only")
    {
      // Upwards, it's the page's.
      touch(pal::PointerAction::Pressed, {100, 125});
      touch(pal::PointerAction::Moved, {100, 60});
      touch(pal::PointerAction::Moved, {40, 60});
      touch(pal::PointerAction::Released, {40, 60});
      CHECK(view.ScrollPosition() == PointI());

      // Sideways, it pans, along the one axis.
      touch(pal::PointerAction::Pressed, {100, 125});
      touch(pal::PointerAction::Moved, {40, 115});
      CHECK(view.ScrollPosition() == PointI(60, 0));
      touch(pal::PointerAction::Released, {40, 115});
    }

    SECTION("a cancelled touchmove takes the touch from the pan")
    {
      cancel(u8"touchmove", true);
      touch(pal::PointerAction::Pressed, {100, 200});
      touch(pal::PointerAction::Moved, {100, 150});
      touch(pal::PointerAction::Released, {100, 150});
      CHECK(view.ScrollPosition() == PointI());
      CHECK(records == List<std::string> {"pointerdown:tall/touch3", "pointerup:tall/touch3"});
    }

    SECTION("two touches pinch, scaling the page about the point between them")
    {
      touch(pal::PointerAction::Pressed, {100, 200}, 1);
      touch(pal::PointerAction::Pressed, {200, 200}, 2);
      CHECK(records
            == List<std::string> {"pointerdown:tall/touch3", "pointerdown:tall/touch4",
                                  "pointercancel:tall/touch3", "pointercancel:tall/touch4"});

      // Twice as far apart: twice the scale, with the document's (150, 200) between them at (200, 200).
      touch(pal::PointerAction::Moved, {300, 200}, 2);
      CHECK(view.Frame().PageScaleFactor() == 2);
      CHECK(view.ScrollPosition() == PointI(100, 200));

      // The scale has its limits.
      touch(pal::PointerAction::Moved, {1'000, 200}, 2);
      CHECK(view.Frame().PageScaleFactor() == 5);
      touch(pal::PointerAction::Moved, {110, 200}, 2);
      CHECK(view.Frame().PageScaleFactor() == 1);
      touch(pal::PointerAction::Released, {110, 200}, 2);
      touch(pal::PointerAction::Released, {100, 200}, 1);
      CHECK(view.Frame().PageScaleFactor() == 1);
    }

    SECTION("touch-action: pan-x doesn't pinch")
    {
      touch(pal::PointerAction::Pressed, {100, 125}, 1);
      touch(pal::PointerAction::Pressed, {200, 125}, 2);
      touch(pal::PointerAction::Moved, {300, 125}, 2);
      CHECK(view.Frame().PageScaleFactor() == 1);
      CHECK(records == List<std::string> {"pointerdown:panx/touch3", "pointerdown:panx/touch4"});
    }
  }

  TEST_CASE("View: a touch drags a slider's thumb along it, and pans across it", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } #r { margin: 0; width: 200px }</style>"
                  u8"<div style='height: 100px'></div><input type=range id=r>"
                  u8"<div style='height: 2000px'></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    auto &input = Downcast<web::HTMLInputElement>(*view.Document().GetElementById(u8"r"));
    auto rect = input.GetBoundingClientRect();
    auto y = rect->Y() + rect->Height() / 2;
    uint32 changes = 0;
    auto handle =
      input.AddEventListener(u8"change", Func<void(web::Event &)>([&](web::Event &) { ++changes; }));

    auto touch = [&](pal::PointerAction action, PointD point)
    {
      pal::PointerInput pointer;
      pointer.Id = 1;
      pointer.Type = pal::PointerType::Touch;
      pointer.Action = action;
      pointer.InContact = action == pal::PointerAction::Pressed || action == pal::PointerAction::Moved;
      (void)view.TouchInput(point, pointer);
    };

    SECTION("along the slider, the thumb follows the touch and the page doesn't pan")
    {
      touch(pal::PointerAction::Pressed, {20, y});
      CHECK(input.ValueAsNumber() < 20);
      touch(pal::PointerAction::Moved, {100, y + 5});
      touch(pal::PointerAction::Moved, {190, y + 30});
      CHECK(input.ValueAsNumber() > 90);
      CHECK(view.ScrollPosition() == PointI());
      CHECK(changes == 0);
      touch(pal::PointerAction::Released, {190, y + 30});
      CHECK(changes == 1);
    }

    SECTION("across the slider, the touch pans the page")
    {
      touch(pal::PointerAction::Pressed, {100, y});
      auto value = input.Value();
      touch(pal::PointerAction::Moved, {102, y - 10});
      touch(pal::PointerAction::Moved, {180, y - 60});
      CHECK(input.Value() == value);
      CHECK(view.ScrollPosition().Y() > 0);
      touch(pal::PointerAction::Released, {180, y - 60});
    }
  }

  TEST_CASE("View: a file input asks the host for files", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } input { margin: 0 }</style>"
                  u8"<input type=file id=f accept=image/*>");
    WaitForLoad(view);
    view.UpdateRendering();
    auto &input = Downcast<web::HTMLInputElement>(*view.Document().GetElementById(u8"f"));
    uint32 changes = 0;
    auto handle =
      input.AddEventListener(u8"change", Func<void(web::Event &)>([&](web::Event &) { ++changes; }));
    auto click = [&]
    {
      view.MousePressed({5, 5}, pal::MouseButton::Left);
      view.MouseReleased({5, 5}, pal::MouseButton::Left);
      web::html::EventLoop::Current().RunUntilIdle();
    };

    SECTION("without a handler, the choice is cancelled")
    {
      click();
      CHECK(input.Files()->IsEmpty());
      CHECK(changes == 0);
    }

    SECTION("a click on its button asks the handler, which answers later")
    {
      RefPtr<web::FileChooser> chooser;
      view.SetFileChooserHandler([&](Ref<web::FileChooser> request) { chooser = krys::move(request); });
      click();
      REQUIRE(chooser);
      CHECK(chooser->Settings().AcceptMimeTypes == List<utf8_string> {u8"image/*"});
      CHECK_FALSE(chooser->Settings().AllowsMultipleFiles);

      chooser->ChooseFiles({u8"C:/pictures/cat.png"});
      CHECK(changes == 1);
      REQUIRE(input.Files()->Length() == 1);
      CHECK(input.Files()->GetFile(0).Name() == u8"cat.png");
    }
  }

  TEST_CASE("View: a click focuses and the window's focus", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } div { height: 50px }</style>"
                  u8"<div id=a tabindex=0></div><div id=b></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    auto a = view.Document().GetElementById(u8"a");
    REQUIRE(a);

    view.MousePressed({10, 10}, pal::MouseButton::Left);
    view.MouseReleased({10, 10}, pal::MouseButton::Left);
    CHECK(view.Document().FocusedElement() == a.get());
    CHECK(view.Document().HasFocus());

    // The window losing focus keeps the focused element, but the page doesn't have focus.
    view.SetFocused(false);
    CHECK(view.Document().FocusedElement() == a.get());
    CHECK_FALSE(view.Document().HasFocus());
    // A page loaded meanwhile doesn't have focus either.
    view.LoadHTML(u8"<!DOCTYPE html><p>text</p>");
    WaitForLoad(view);
    CHECK_FALSE(view.Document().HasFocus());
    view.SetFocused(true);
    CHECK(view.Document().HasFocus());

    // A press on nothing focusable focuses the viewport.
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } div { height: 50px }</style>"
                  u8"<div id=a tabindex=0></div><div id=b></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    view.MousePressed({10, 10}, pal::MouseButton::Left);
    view.MouseReleased({10, 10}, pal::MouseButton::Left);
    REQUIRE(view.Document().FocusedElement());
    view.MousePressed({10, 60}, pal::MouseButton::Left);
    view.MouseReleased({10, 60}, pal::MouseButton::Left);
    CHECK_FALSE(view.Document().FocusedElement());
  }

  TEST_CASE("View: the keyboard selects and copies", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; font: 16px sans-serif }</style>"
                  u8"<p id=a>The quick brown fox</p>");
    WaitForLoad(view);
    view.UpdateRendering();

    auto &strategies = web::PlatformStrategies::Singleton();
    auto *systemClipboard = strategies.GetSystemClipboard();
    MemoryClipboard clipboard;
    strategies.SetSystemClipboard(&clipboard);

    auto &selection = view.Document().Selection();
    auto *text = view.Document().GetElementById(u8"a")->FirstChild();

    // Shift with the arrows extends a selection; without Shift, outside editable text, the arrows scroll.
    selection.MoveTo(web::CreateContainerOffsetPosition(ShareRefPtr(text), 4),
                     web::CreateContainerOffsetPosition(ShareRefPtr(text), 9), web::Affinity::Downstream);
    CHECK(view.KeyPressed(pal::Key::RightArrow, {pal::KeyModifier::Shift}));
    CHECK(selection.Selection().End().DeprecatedEditingOffset() == 10);
    CHECK(view.KeyPressed(pal::Key::RightArrow, {pal::KeyModifier::Shift, pal::KeyModifier::Control}));
    CHECK(selection.Selection().End().DeprecatedEditingOffset() == 16);
    CHECK(view.KeyPressed(pal::Key::Home, {pal::KeyModifier::Shift}));
    CHECK(selection.Selection().Start().DeprecatedEditingOffset() == 0);

    // Ctrl+C copies the selected text and its markup.
    selection.MoveTo(web::CreateContainerOffsetPosition(ShareRefPtr(text), 4),
                     web::CreateContainerOffsetPosition(ShareRefPtr(text), 15), web::Affinity::Downstream);
    CHECK(view.KeyPressed(pal::Key::C, {pal::KeyModifier::Control}, {u8"", u8"c"}));
    CHECK(clipboard.Writes == 1);
    CHECK(clipboard.Text == u8"quick brown");
    CHECK_FALSE(clipboard.Markup.empty());

    // Ctrl+A selects everything.
    CHECK(view.KeyPressed(pal::Key::A, {pal::KeyModifier::Control}, {u8"", u8"a"}));
    CHECK(selection.IsRange());
    CHECK(view.Document().GetEditor().SelectedText() == u8"The quick brown fox");

    strategies.SetSystemClipboard(systemClipboard);
  }

  TEST_CASE("View: Alt and a key run an access key", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><button id=b accesskey=d>d</button>");
    WaitForLoad(view);
    view.UpdateRendering();

    (void)view.KeyPressed(pal::Key::D, {pal::KeyModifier::Alt}, {u8"", u8"d"});
    CHECK(view.Document().FocusedElement() == view.Document().GetElementById(u8"b").get());
  }

  TEST_CASE("View: the keyboard types as soon as design mode is on", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; font: 16px sans-serif }</style>"
                  u8"<div id=e>abc</div>");
    WaitForLoad(view);
    view.UpdateRendering();
    CHECK_FALSE(view.AcceptsTextInput());

    view.Document().DesignMode(u8"on");
    view.UpdateRendering();
    CHECK(view.AcceptsTextInput());
    CHECK(view.Document().Selection().IsCaret());

    (void)view.KeyPressed(pal::Key::D, {}, {u8"d", u8"d"});
    CHECK(view.Document().GetElementById(u8"e")->TextContent() == u8"dabc");
  }

  TEST_CASE("View: the keyboard edits editable text", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; font: 16px sans-serif }</style>"
                  u8"<div id=e contenteditable>abc</div>");
    WaitForLoad(view);
    view.UpdateRendering();

    auto &strategies = web::PlatformStrategies::Singleton();
    auto *systemClipboard = strategies.GetSystemClipboard();
    MemoryClipboard clipboard;
    strategies.SetSystemClipboard(&clipboard);

    auto &root = *view.Document().GetElementById(u8"e");
    auto markup = [&]
    {
      auto html = web::SerializeFragment(root, web::SerializedNodes::SubtreesOfChildren);
      return std::string(reinterpret_cast<const char *>(html.data()), html.size());
    };
    auto caretAt = [&](uint32 offset)
    {
      view.Document().Selection().MoveTo(
        web::CreateContainerOffsetPosition(ShareRefPtr(root.FirstChild()), offset),
        web::Affinity::Downstream);
    };

    // Typed characters are inserted, Backspace deletes, and Enter starts a paragraph.
    caretAt(3);
    (void)view.KeyPressed(pal::Key::D, {}, {u8"d", u8"d"});
    CHECK(markup() == "abcd");
    CHECK(view.KeyPressed(pal::Key::Del));
    CHECK(markup() == "abc");
    (void)view.KeyPressed(pal::Key::Enter, {}, {u8"\r", u8"\r"});
    CHECK(markup() == "abc<div><br></div>");

    // Ctrl+Z undoes the paragraph, and Ctrl+Shift+Z redoes it.
    CHECK(view.KeyPressed(pal::Key::Z, {pal::KeyModifier::Control}, {u8"", u8"z"}));
    CHECK(markup() == "abc");
    CHECK(view.KeyPressed(pal::Key::Z, {pal::KeyModifier::Control, pal::KeyModifier::Shift}, {u8"", u8"Z"}));
    CHECK(markup() == "abc<div><br></div>");
    CHECK(view.KeyPressed(pal::Key::Z, {pal::KeyModifier::Control}, {u8"", u8"z"}));

    // Ctrl+X cuts, and Ctrl+V pastes.
    view.Document().Selection().MoveTo(web::CreateContainerOffsetPosition(ShareRefPtr(root.FirstChild()), 0),
                                       web::CreateContainerOffsetPosition(ShareRefPtr(root.FirstChild()), 1),
                                       web::Affinity::Downstream);
    CHECK(view.KeyPressed(pal::Key::X, {pal::KeyModifier::Control}, {u8"", u8"x"}));
    CHECK(clipboard.Text == u8"a");
    CHECK(markup() == "bc");
    caretAt(2);
    CHECK(view.KeyPressed(pal::Key::V, {pal::KeyModifier::Control}, {u8"", u8"v"}));
    CHECK(markup() == "bca");

    strategies.SetSystemClipboard(systemClipboard);
  }

  TEST_CASE("View: the page hears the system clipboard change", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><p>x</p>");
    WaitForLoad(view);

    auto &strategies = web::PlatformStrategies::Singleton();
    auto *systemClipboard = strategies.GetSystemClipboard();
    MemoryClipboard clipboard;
    strategies.SetSystemClipboard(&clipboard);
    clipboard.Text = u8"copied";

    auto &window = *view.Document().Window();
    int32 changes = 0;
    auto handle = window.AddEventListener(web::DOMStringAtom(web::event_names::ClipboardChange),
                                          Func<void(web::Event &)>([&](web::Event &) { ++changes; }));

    // Only a page the user has interacted with hears it.
    view.SystemClipboardChanged();
    CHECK(changes == 0);
    window.NotifyActivated();
    view.SystemClipboardChanged();
    CHECK(changes == 1);

    // While the window doesn't have focus, the page hears it once the window gets focus back.
    view.SetFocused(false);
    view.SystemClipboardChanged();
    CHECK(changes == 1);
    view.SetFocused(true);
    CHECK(changes == 2);

    strategies.SetSystemClipboard(systemClipboard);
  }

  TEST_CASE("View: typing into text fields", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; font: 16px sans-serif }"
                  u8"input, textarea { display: block; width: 200px; height: 40px }</style>"
                  u8"<input id=field value=ab><textarea id=area></textarea>");
    WaitForLoad(view);
    view.UpdateRendering();

    auto &field = Downcast<web::HTMLInputElement>(*view.Document().GetElementById(u8"field"));
    auto &area = Downcast<web::HTMLTextAreaElement>(*view.Document().GetElementById(u8"area"));

    // A click focuses the field and puts the caret at the end of its text; typing goes into its value.
    view.MousePressed({190, 20}, pal::MouseButton::Left);
    view.MouseReleased({190, 20}, pal::MouseButton::Left);
    CHECK(view.Document().FocusedElement() == &field);
    CHECK(field.SelectionStart() == 2);
    (void)view.KeyPressed(pal::Key::C, {}, {u8"c", u8"c"});
    CHECK(field.Value() == u8"abc");
    CHECK(view.KeyPressed(pal::Key::Del));
    CHECK(field.Value() == u8"ab");

    // Enter in a field doesn't add a line; in a text area it does.
    (void)view.KeyPressed(pal::Key::Enter, {}, {u8"\r", u8"\r"});
    CHECK(field.Value() == u8"ab");
    view.MousePressed({100, 60}, pal::MouseButton::Left);
    view.MouseReleased({100, 60}, pal::MouseButton::Left);
    CHECK(view.Document().FocusedElement() == &area);
    (void)view.KeyPressed(pal::Key::X, {}, {u8"x", u8"x"});
    (void)view.KeyPressed(pal::Key::Enter, {}, {u8"\r", u8"\r"});
    (void)view.KeyPressed(pal::Key::Y, {}, {u8"y", u8"y"});
    CHECK(area.Value() == u8"x\ny");

    // Ctrl+A selects only the focused control's text.
    CHECK(view.KeyPressed(pal::Key::A, {pal::KeyModifier::Control}, {u8"", u8"a"}));
    CHECK(area.SelectionStart() == 0);
    CHECK(area.SelectionEnd() == 3);
    CHECK(view.Document().GetEditor().SelectedText() == u8"x\ny");
  }

  TEST_CASE("View: keys", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><p>text</p>");
    WaitForLoad(view);
    view.UpdateRendering();
    List<std::string> records;
    Ref<web::EventListenerCallback> recorder = CreateRef<KeyRecorder>(records);
    for (auto type : {u8"keydown", u8"keypress", u8"keyup"})
    {
      view.Document().AddEventListener(web::DOMStringAtom(type), Ref {recorder}, false);
    }

    // A key that types text: its value is the text, and its release reports the same value.
    CHECK_FALSE(view.KeyPressed(pal::Key::A, {pal::KeyModifier::Shift}, {u8"A", u8"A"}));
    CHECK_FALSE(view.KeyReleased(pal::Key::A));
    CHECK(records
          == List<std::string> {"keydown:A/KeyA/65/0/0+shift", "keypress:A/KeyA/65/65/0+shift",
                                "keyup:A/KeyA/65/0/0"});
    records.clear();

    // A shortcut types nothing, but its value is the key's text without Ctrl.
    (void)view.KeyPressed(pal::Key::A, {pal::KeyModifier::Control}, {u8"", u8"a"});
    // Named keys have their names, even when they type text; modifiers and the keypad have locations.
    (void)view.KeyPressed(pal::Key::Enter, {}, {u8"\r", u8"\r"});
    (void)view.KeyPressed(pal::Key::RightShift, {pal::KeyModifier::Shift});
    (void)view.KeyPressed(pal::Key::Keypad7, {}, {u8"7", u8"7"});
    CHECK(records
          == List<std::string> {"keydown:a/KeyA/65/0/0+ctrl", "keydown:Enter/Enter/13/0/0",
                                "keypress:Enter/Enter/13/13/0", "keydown:Shift/ShiftRight/16/0/2+shift",
                                "keydown:7/Numpad7/103/0/3", "keypress:7/Numpad7/55/55/3"});
    records.clear();

    // The page can cancel a key.
    struct Canceller : web::EventListenerCallback
    {
      void HandleEvent(web::Event &event) noexcept override
      {
        event.PreventDefault();
      }
    };

    view.Document().AddEventListener(u8"keydown", CreateRef<Canceller>(), false);
    CHECK(view.KeyPressed(pal::Key::B, {}, {u8"b", u8"b"}));
    CHECK(records == List<std::string> {"keydown:b/KeyB/66/0/0"});
  }

  TEST_CASE("View: input conversions", "[UI]")
  {
    auto tab = input::Describe(pal::Key::Tab);
    CHECK(tab.Code == u8"Tab");
    CHECK(tab.NamedKey == u8"Tab");
    CHECK(tab.LegacyKeyCode == web::vk::Tab);
    CHECK(input::Describe(pal::Key::Num4).Code == u8"Digit4");
    CHECK(input::Describe(pal::Key::Num4).LegacyKeyCode == '4');
    CHECK(input::Describe(pal::Key::Z).Code == u8"KeyZ");
    CHECK(input::Describe(pal::Key::F12).NamedKey == u8"F12");
    CHECK(input::Describe(pal::Key::F12).LegacyKeyCode == web::vk::F1 + 11);
    CHECK(input::Describe(pal::Key::Del).NamedKey == u8"Backspace");
    CHECK(input::Describe(pal::Key::Option).LegacyKeyCode == web::vk::LMenu);
    CHECK(input::Describe(pal::Key::KeypadEnter).IsKeypad);
    auto contextMenu = input::Describe(pal::Key::ContextMenu);
    CHECK(contextMenu.Code == u8"ContextMenu");
    CHECK(contextMenu.NamedKey == u8"ContextMenu");
    CHECK(contextMenu.LegacyKeyCode == web::vk::Apps);
    CHECK(input::Describe(pal::Key::Insert).NamedKey == u8"Insert");
    CHECK(input::Describe(pal::Key::PrintScreen).LegacyKeyCode == web::vk::Snapshot);
    CHECK(input::Describe(pal::Key::Pause).Code == u8"Pause");
    CHECK(input::Describe(pal::Key::ScrollLock).NamedKey == u8"ScrollLock");
    CHECK(input::Describe(pal::Key::NumLock).Code == u8"NumLock");
    CHECK_FALSE(input::Describe(pal::Key::NumLock).IsKeypad);

    // A key that types text has that text as its key.
    auto a = input::KeyboardEvent(web::PlatformEvent::Type::KeyDown, pal::Key::A, {}, {u8"a", u8"a"}, false);
    CHECK(a.Key() == u8"a");

    // A dead key types nothing, so its key is "Dead", whatever the key would type unmodified; its release
    // keeps the key its press had.
    auto dead = input::KeyboardEvent(web::PlatformEvent::Type::KeyDown, pal::Key::Quote, {},
                                     {.Text = {}, .UnmodifiedText = u8"'", .DeadKey = true}, false);
    CHECK(dead.Key() == u8"Dead");
    CHECK(dead.Code() == u8"Quote");
    auto deadUp =
      input::KeyboardEvent(web::PlatformEvent::Type::KeyUp, pal::Key::Quote, {}, {}, false, u8"Dead");
    CHECK(deadUp.Key() == u8"Dead");

    CHECK(input::ToWeb(pal::MouseButton::Thumb1) == web::MouseButton::Back);
    auto modifiers = input::ToWeb({pal::KeyModifier::Alt, pal::KeyModifier::Meta});
    CHECK(modifiers.contains(web::PlatformEvent::Modifier::AltKey));
    CHECK(modifiers.contains(web::PlatformEvent::Modifier::MetaKey));
    CHECK_FALSE(modifiers.contains(web::PlatformEvent::Modifier::ShiftKey));
    CHECK(input::ToCursorShape(web::Cursor(web::Cursor::Type::Grab)) == pal::CursorShape::Hand);
  }

  TEST_CASE("View: Tab moves the focus", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><button id=a></button><button id=b></button>");
    WaitForLoad(view);
    view.UpdateRendering();
    auto a = view.Document().GetElementById(u8"a");
    auto b = view.Document().GetElementById(u8"b");

    CHECK(view.KeyPressed(pal::Key::Tab));
    CHECK(view.Document().FocusedElement() == a.get());
    CHECK(a->HasFocusVisible());
    CHECK(view.KeyPressed(pal::Key::Tab));
    CHECK(view.Document().FocusedElement() == b.get());
    CHECK(view.KeyPressed(pal::Key::Tab, {pal::KeyModifier::Shift}));
    CHECK(view.Document().FocusedElement() == a.get());
    CHECK_FALSE(view.KeyReleased(pal::Key::Tab));
  }

  TEST_CASE("View: scrolling", "[UI]")
  {
    View view({200, 100});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 }</style><div style='height: 470px'></div>"
                  u8"<div style='width: 40px; height: 30px; background: red'></div>");
    WaitForLoad(view);
    view.UpdateRendering();

    struct ScrollCounter : web::EventListenerCallback
    {
      int32 Count {0};

      void HandleEvent(web::Event &) noexcept override
      {
        ++Count;
      }
    };

    Ref<ScrollCounter> counter = CreateRef<ScrollCounter>();
    view.Document().AddEventListener(u8"scroll", counter, false);

    CHECK(view.ScrollPosition() == PointI());
    view.ScrollTo({0, 150});
    CHECK(view.ScrollPosition() == PointI(0, 150));
    // Clamped to the document, and `scroll` fires at the next rendering update.
    view.ScrollTo({0, 1'000});
    CHECK(view.ScrollPosition() == PointI(0, 400));
    CHECK(counter->Count == 0);
    view.UpdateRendering();
    CHECK(counter->Count == 1);

    // The recording is scrolled.
    if (view.Document().GetSettings().UsesBoxLayout)
    {
      // It's made where the page is, with only what shows: the end of the last box.
      CHECK(view.Record()->AsText({}).contains(u8R"((rect at (0,70) size 40x30)
  (color #FF0000))"));
      return;
    }
    CHECK(view.Record()->AsText({}).contains(u8R"((translate
  (x 0.00)
  (y -400.00)))"));
  }

  TEST_CASE("View: a touchpad's pan scrolls by the pixels the content follows", "[UI]")
  {
    View view({200, 100});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 }</style><div style='width: 400px; height: 500px'></div>");
    WaitForLoad(view);
    view.UpdateRendering();

    auto pan = [&](pal::TouchpadPanPhase phase, float deltaX, float deltaY)
    {
      return view.TouchpadPan({50, 50}, {.Phase = phase, .DeltaX = deltaX, .DeltaY = deltaY});
    };

    // The content moving up and left scrolls down and right, whatever the wheel's settings.
    CHECK_FALSE(pan(pal::TouchpadPanPhase::Began, 0, 0));
    CHECK(pan(pal::TouchpadPanPhase::Changed, 0, -7));
    CHECK(view.ScrollPosition() == PointI(0, 7));
    CHECK(pan(pal::TouchpadPanPhase::Changed, -12, 0));
    CHECK(view.ScrollPosition() == PointI(12, 7));
    CHECK(pan(pal::TouchpadPanPhase::MomentumChanged, 0, -5));
    CHECK(view.ScrollPosition() == PointI(12, 12));
    CHECK_FALSE(pan(pal::TouchpadPanPhase::MomentumEnded, 0, 0));
    CHECK(view.ScrollPosition() == PointI(12, 12));
  }

  TEST_CASE("View: the wheel scrolls", "[UI]")
  {
    View view({200, 100});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 }</style><div style='width: 400px; height: 500px'></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    pal::WheelScrollSettings threeLines {.Lines = 3u, .Chars = 3};
    // How far each notch goes, so at once rather than smoothly.
    auto &settings = view.Document().GetSettings();
    settings.ScrollAnimatorEnabled = false;
    auto restoreSettings = MakeScopeExit([&] { settings.ScrollAnimatorEnabled = true; });

    // A notch towards the user is three lines down, at 100 pixels per three lines.
    CHECK(view.MouseWheel({50, 50}, 0, -1, {}, threeLines));
    CHECK(view.ScrollPosition() == PointI(0, 100));
    // Fractions of a notch, from touchpads.
    CHECK(view.MouseWheel({50, 50}, 0, 0.5f, {}, threeLines));
    CHECK(view.ScrollPosition() == PointI(0, 50));

    // The horizontal wheel, and the vertical one with Shift, scroll sideways.
    CHECK(view.MouseWheel({50, 50}, 0.5f, 0, {}, threeLines));
    CHECK(view.ScrollPosition() == PointI(50, 50));
    CHECK(view.MouseWheel({50, 50}, 0, -0.5f, {pal::KeyModifier::Shift}, threeLines));
    CHECK(view.ScrollPosition() == PointI(100, 50));

    // A page per notch: four fifths of the 79 pixels in view, less the horizontal scrollbar.
    CHECK(view.MouseWheel({50, 50}, 0, -1, {}, {.Lines = null, .Chars = 3}));
    CHECK(view.ScrollPosition() == PointI(100, 113));

    // No turn, no event.
    CHECK_FALSE(view.MouseWheel({50, 50}, 0, 0, {}, threeLines));
  }

  TEST_CASE("View: Update runs the event loop with the host's time", "[UI]")
  {
    using namespace std::chrono_literals;
    View view({200, 100});
    view.LoadHTML(u8"<!DOCTYPE html><div id=box style='width: 10px; height: 10px'></div>");
    WaitForLoad(view);
    auto start = web::html::EventLoop::Current().Now() + 1s;
    view.Update(start);

    // Style and layout run on their timers.
    auto box = view.Document().GetElementById(u8"box");
    REQUIRE_FALSE(box->SetAttribute(u8"style", u8"width: 20px; height: 10px").HasException());
    CHECK(view.Document().HasPendingStyleRecalc());
    view.Update(start);
    CHECK_FALSE(view.Document().HasPendingStyleRecalc());

    // Timers follow the time the host passes.
    int32 fired = 0;
    Timer timer([&] { ++fired; });
    timer.StartOneShot(100ms);
    view.Update(start + 99ms);
    CHECK(fired == 0);
    view.Update(start + 100ms);
    CHECK(fired == 1);

    // Input is followed by a microtask checkpoint.
    struct MicrotaskQueuer : web::EventListenerCallback
    {
      int32 &Ran;

      explicit MicrotaskQueuer(int32 &ran) noexcept : Ran(ran)
      {
      }

      void HandleEvent(web::Event &) noexcept override
      {
        web::html::EventLoop::Current().QueueMicrotask([this] { ++Ran; });
      }
    };

    int32 ran = 0;
    view.Document().AddEventListener(
      u8"mousedown", Ref<web::EventListenerCallback> {CreateRef<MicrotaskQueuer>(ran)}, false);
    view.MousePressed({5, 5}, pal::MouseButton::Left);
    CHECK(ran == 1);
    view.MouseReleased({5, 5}, pal::MouseButton::Left);
  }

  TEST_CASE("View: Update runs the rendering update when the page changes", "[UI]")
  {
    using namespace std::chrono_literals;
    View view({200, 100});
    view.LoadHTML(
      u8"<!DOCTYPE html><div id=box autofocus tabindex=0 style='width: 10px; height: 10px'></div>");
    WaitForLoad(view);
    auto now = web::html::EventLoop::Current().Now() + 1s;

    // The new document needs one, which focuses the autofocus candidate.
    CHECK(view.Update(now));
    auto box = view.Document().GetElementById(u8"box");
    CHECK(view.Document().FocusedElement() == box.get());

    // Nothing changed, so nothing to update.
    CHECK_FALSE(view.Update(now));

    REQUIRE_FALSE(box->SetAttribute(u8"style", u8"width: 20px; height: 10px").HasException());
    CHECK(view.Update(now));
    CHECK_FALSE(view.Update(now));
  }

  TEST_CASE("View: loads file images relative to the page's file, in CSS and <img>", "[UI]")
  {
    const auto directory = std::filesystem::temp_directory_path() / "krystal-ui-image-test";
    std::filesystem::create_directories(directory / "images");
    {
      // A 2x1 24-bit BMP: red, then green.
      const unsigned char bmp[] = {
        // File header: the signature, the file's size and the offset of the pixels.
        'B', 'M', 62, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0,
        // Info header: its size, 2x1 pixels, one plane, 24 bits a pixel, no compression, 8 bytes of pixels.
        40, 0, 0, 0, 2, 0, 0, 0, 1, 0, 0, 0, 1, 0, 24, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0,
        // The row, blue-green-red, padded to 4 bytes.
        0, 0, 255, 0, 255, 0, 0, 0};
      std::ofstream image(directory / "images" / "pair.bmp", std::ios::binary);
      image.write(reinterpret_cast<const char *>(bmp), sizeof(bmp));
      std::ofstream page(directory / "page.html", std::ios::binary);
      page << "<!DOCTYPE html><style>body { margin: 0 }</style>"
              "<div id=box style='width: 40px; height: 20px; background: url(images/pair.bmp)'></div>"
              "<img id=img src=images/pair.bmp>";
    }

    View view({200, 100});
    REQUIRE(view.LoadFile(directory / "page.html").has_value());
    WaitForCommit(view);
    CHECK(view.Document().GetUrl().ProtocolIsFile());
    view.UpdateRendering();
    CHECK_FALSE(view.Record()->AsText({}).contains(u8"native-image"));

    // The load completes as a networking task, which asks for a rendering update.
    auto now = web::html::EventLoop::Current().Now();
    CHECK(view.Update(now));
    CHECK(view.Record()->AsText({}).contains(u8"draw-pattern-native-image"));
    // The <img> loads the same file, from the memory cache.
    CHECK(view.Record()->AsText({}).contains(u8"(draw-native-image"));
    auto &image = Downcast<web::HTMLImageElement>(*view.Document().GetElementById(u8"img"));
    CHECK(image.Complete());
    CHECK(image.NaturalWidth() == 2u);

    std::filesystem::remove_all(directory);
  }

  TEST_CASE("View: loads a file page's linked and imported sheets, and reloads them", "[UI]")
  {
    const auto directory = std::filesystem::temp_directory_path() / "krystal-ui-sheet-test";
    std::filesystem::create_directories(directory / "css");
    auto write = [&](const std::filesystem::path &path, std::string_view text)
    {
      std::ofstream file(directory / path, std::ios::binary);
      file << text;
    };
    write("page.html", "<!DOCTYPE html><link rel=stylesheet href=css/page.css><div id=box></div>");
    write("css/page.css", "@import url(sizes.css); #box { height: 10px }");
    write("css/sizes.css", "#box { width: 30px }");

    View view({200, 100});
    REQUIRE(view.LoadFile(directory / "page.html").has_value());
    WaitForLoad(view);
    (void)view.Update(web::html::EventLoop::Current().Now());
    CHECK(WidthOf(view, u8"box") == 30);

    // Loading the page again uses the cached sheets; revalidating loads the edited one.
    write("css/sizes.css", "#box { width: 50px }");
    REQUIRE(view.LoadFile(directory / "page.html").has_value());
    WaitForLoad(view);
    (void)view.Update(web::html::EventLoop::Current().Now());
    CHECK(WidthOf(view, u8"box") == 30);
    REQUIRE(view.LoadFile(directory / "page.html", web::CachePolicy::Reload).has_value());
    WaitForLoad(view);
    (void)view.Update(web::html::EventLoop::Current().Now());
    CHECK(WidthOf(view, u8"box") == 50);

    std::filesystem::remove_all(directory);
  }

  TEST_CASE("View: hands form submissions to the host", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } button { display: block; width: 100px; height: 40px }"
      u8"</style><form action=\"https://example.com/order\" method=post><input name=size value=large>"
      u8"<input name=empty required><button id=go name=go value=1>Order</button></form>");
    WaitForLoad(view);
    view.UpdateRendering();

    List<NavigationRequest> requests;
    view.SetNavigationHandler([&](const NavigationRequest &request) { requests.push_back(request); });

    // The required field is empty, so clicking the button doesn't submit.
    auto go = view.Document().GetElementById(u8"go");
    REQUIRE(go);
    REQUIRE(view.HitTest({10, 30}) == go.get());
    view.MousePressed({10, 30}, pal::MouseButton::Left);
    view.MouseReleased({10, 30}, pal::MouseButton::Left);
    CHECK(requests.empty());

    auto empty = view.Document().QuerySelector(u8"[name=empty]");
    REQUIRE_FALSE(empty.HasException());
    REQUIRE(empty.Value());
    empty.Value()->RemoveAttribute(u8"required");
    view.MousePressed({10, 30}, pal::MouseButton::Left);
    view.MouseReleased({10, 30}, pal::MouseButton::Left);
    // The submission is planned: it reaches the host on a later task.
    CHECK(requests.empty());
    (void)view.Update(web::html::EventLoop::Current().Now());
    REQUIRE(requests.size() == 1);
    CHECK(requests[0].IsFormSubmission);
    CHECK(requests[0].SourceElement.get() == view.Document().QuerySelector(u8"form").Value().get());
    CHECK(requests[0].Method == u8"POST");
    CHECK(requests[0].Url == u8"https://example.com/order");
    CHECK(requests[0].EncodingType == u8"application/x-www-form-urlencoded");
    REQUIRE(requests[0].Entries);
    List<utf8_string> entries;
    for (auto &item : requests[0].Entries->Items())
    {
      entries.push_back(item.Name + u8"=" + std::get<web::DOMString>(item.Data));
    }
    CHECK(entries == List<utf8_string> {u8"size=large", u8"empty=", u8"go=1"});
  }

  TEST_CASE("View: hands links to the host", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } a { display: block; height: 40px }</style>"
                  u8"<a id=away href=\"https://example.com/away\">Away</a><a id=here href=\"#here\">Here</a>",
                  net::Url(u8"https://example.com/page.html"));
    WaitForLoad(view);
    view.UpdateRendering();

    List<NavigationRequest> requests;
    view.SetNavigationHandler([&](const NavigationRequest &request) { requests.push_back(request); });

    // A link to another page: the host decides, and the page stays.
    view.MousePressed({10, 10}, pal::MouseButton::Left);
    view.MouseReleased({10, 10}, pal::MouseButton::Left);
    REQUIRE(requests.size() == 1);
    CHECK(requests[0].Url == u8"https://example.com/away");
    CHECK_FALSE(requests[0].IsFormSubmission);
    CHECK(requests[0].Button == web::MouseButton::Left);
    CHECK(requests[0].SourceElement.get() == view.Document().GetElementById(u8"away").get());
    CHECK_FALSE(view.IsLoading());

    // A link within the page scrolls to its fragment, without asking the host.
    view.MousePressed({10, 50}, pal::MouseButton::Left);
    view.MouseReleased({10, 50}, pal::MouseButton::Left);
    CHECK(requests.size() == 1);
    CHECK(view.Document().GetUrl().String() == u8"https://example.com/page.html#here");
  }

  TEST_CASE("View: a page opens at its URL's fragment", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } div { height: 2000px }</style><div></div>"
                  u8"<p id=far>Far</p><div></div>",
                  net::Url(u8"https://example.com/page.html#far"));
    WaitForLoad(view);
    view.UpdateRendering();

    auto far = view.Document().GetElementById(u8"far");
    REQUIRE(far);
    CHECK(view.Document().CSSTarget() == far.get());
    CHECK(view.Frame().View()->GetScrollPosition().Y() > 0);
    CHECK(far->GetBoundingClientRect()->Y() == 0);
  }

  TEST_CASE("View: a drop-down's popup", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; font: 16px sans-serif } select { margin: 10px }"
                  u8"</style><select id=s><option>Apple</option><option disabled>Banana</option>"
                  u8"<optgroup label=Fruit><option>Cherry</option><option>Date</option></optgroup></select>"
                  u8"<p id=after>After</p>");
    WaitForLoad(view);
    view.UpdateRendering();

    auto &select = Downcast<web::HTMLSelectElement>(*view.Document().GetElementById(u8"s"));
    auto box = select.GetBoundingClientRect();
    PointI inside(static_cast<int32>(box->X()) + 5, static_cast<int32>(box->Y()) + 5);
    auto changes = 0;

    struct Counter : public web::EventListenerCallback
    {
      int32 &Count;

      explicit Counter(int32 &count) noexcept : Count(count)
      {
      }

      void HandleEvent(web::Event &) noexcept override
      {
        ++Count;
      }
    };

    select.AddEventListener(u8"change", CreateRef<Counter>(changes), false);

    // Pressing the drop-down opens its popup below it, with the selected item highlighted; its release goes
    // to the page and leaves the popup open.
    view.MousePressed(inside, pal::MouseButton::Left);
    view.MouseReleased(inside, pal::MouseButton::Left);
    auto *popup = static_cast<PopupMenuOverlay *>(view.ShownOverlay());
    REQUIRE(popup);
    CHECK(popup->Rect().Y() == static_cast<int32>(box->Bottom()));
    CHECK(popup->Rect().X() == static_cast<int32>(box->X()));
    CHECK(popup->Rect().Width() >= static_cast<int32>(box->Width()));
    CHECK(popup->HighlightedIndex() == 0);

    // The popup's page lists the items: the disabled one and the optgroup's label can't be chosen.
    auto &items = popup->ContentView().Document();
    auto labels = items.QuerySelectorAll(u8".label");
    REQUIRE_FALSE(labels.HasException());
    CHECK(labels.Value()->Length() == 1uz);
    auto disabled = items.QuerySelectorAll(u8".disabled");
    REQUIRE_FALSE(disabled.HasException());
    CHECK(disabled.Value()->Length() == 1uz);

    // Down skips them; Enter chooses, firing change, and closes the popup.
    CHECK(view.KeyPressed(pal::Key::DownArrow));
    CHECK(popup->HighlightedIndex() == 3);
    CHECK(view.KeyPressed(pal::Key::Enter));
    CHECK_FALSE(view.ShownOverlay());
    CHECK(select.SelectedIndex() == 2);
    CHECK(changes == 1);

    // Escape closes it without choosing.
    view.MousePressed(inside, pal::MouseButton::Left);
    view.MouseReleased(inside, pal::MouseButton::Left);
    REQUIRE(view.ShownOverlay());
    CHECK(view.KeyPressed(pal::Key::Escape));
    CHECK_FALSE(view.ShownOverlay());
    CHECK(select.SelectedIndex() == 2);

    // Clicking an item chooses it.
    view.MousePressed(inside, pal::MouseButton::Left);
    view.MouseReleased(inside, pal::MouseButton::Left);
    popup = static_cast<PopupMenuOverlay *>(view.ShownOverlay());
    REQUIRE(popup);
    auto date = popup->ContentView().Document().QuerySelector(u8"[data-index='4']");
    REQUIRE_FALSE(date.HasException());
    REQUIRE(date.Value());
    auto dateBox = date.Value()->GetBoundingClientRect();
    PointI onDate(popup->Rect().X() + static_cast<int32>(dateBox->X()) + 5,
                  popup->Rect().Y() + static_cast<int32>(dateBox->Y()) + 3);
    view.MouseMoved(onDate);
    CHECK(popup->HighlightedIndex() == 4);
    view.MousePressed(onDate, pal::MouseButton::Left);
    view.MouseReleased(onDate, pal::MouseButton::Left);
    CHECK_FALSE(view.ShownOverlay());
    CHECK(select.SelectedIndex() == 3);
    CHECK(changes == 2);

    // Pressing outside closes it, and the press goes no further.
    view.MousePressed(inside, pal::MouseButton::Left);
    view.MouseReleased(inside, pal::MouseButton::Left);
    REQUIRE(view.ShownOverlay());
    view.MousePressed({390, 290}, pal::MouseButton::Left);
    view.MouseReleased({390, 290}, pal::MouseButton::Left);
    CHECK_FALSE(view.ShownOverlay());
    CHECK(view.Document().FocusedElement() == &select);

    // The recording shows the popup over the page.
    view.MousePressed(inside, pal::MouseButton::Left);
    view.MouseReleased(inside, pal::MouseButton::Left);
    REQUIRE(view.ShownOverlay());
    CHECK(!view.Record()->Items().empty());
  }

  namespace
  {
    /// @brief The middle of @p element, in its view's viewport offset by @p origin.
    KRYS_NODISCARD PointI CentreOf(web::Element &element, PointI origin = {}) noexcept
    {
      auto box = element.GetBoundingClientRect();
      return PointI(origin.X() + static_cast<int32>(box->X() + box->Width() / 2),
                    origin.Y() + static_cast<int32>(box->Y() + box->Height() / 2));
    }

    /// @brief The days since 1970-01-01 of the date @p date, as the date picker's cells name them.
    KRYS_NODISCARD utf8_string DayValue(utf8_stringview date)
    {
      auto components = web::DateComponents::FromParsingDate(date);
      REQUIRE(components);
      auto days = static_cast<int64>(components->MillisecondsSinceEpoch() / 86'400'000.0);
      auto text = std::to_string(days);
      return utf8_string(text.begin(), text.end());
    }

    struct EventCounter : public web::EventListenerCallback
    {
      int32 Count {0};

      void HandleEvent(web::Event &) noexcept override
      {
        ++Count;
      }
    };
  }

  TEST_CASE("View: a drop-down's popup at a device scale factor", "[UI]")
  {
    View view({400, 300});
    view.SetDeviceScaleFactor(2);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; font: 16px sans-serif } select { margin: 10px }"
      u8"</style><select id=s><option>Apple</option><option>Banana</option><option>Cherry</option>"
      u8"</select>");
    WaitForLoad(view);
    view.UpdateRendering();

    auto &select = Downcast<web::HTMLSelectElement>(*view.Document().GetElementById(u8"s"));
    auto box = select.GetBoundingClientRect();
    PointI inside((static_cast<int32>(box->X()) + 5) * 2, (static_cast<int32>(box->Y()) + 5) * 2);
    view.MousePressed(inside, pal::MouseButton::Left);
    view.MouseReleased(inside, pal::MouseButton::Left);
    auto *popup = static_cast<PopupMenuOverlay *>(view.ShownOverlay());
    REQUIRE(popup);

    // The popup is placed in CSS pixels, and lays out at the view's scale.
    CHECK(popup->Rect().Y() == static_cast<int32>(box->Bottom()));
    CHECK(popup->ContentView().DeviceScaleFactor() == 2);
    CHECK(popup->ContentView().ViewportSize() == popup->Rect().Size());

    // A release over an item, in the view's pixels, chooses it.
    auto item = popup->ContentView().Document().QuerySelector(u8"[data-index='2']");
    REQUIRE_FALSE(item.HasException());
    REQUIRE(item.Value());
    auto itemBox = item.Value()->GetBoundingClientRect();
    PointI onItem((popup->Rect().X() + static_cast<int32>(itemBox->X()) + 5) * 2,
                  (popup->Rect().Y() + static_cast<int32>(itemBox->Y()) + 5) * 2);
    view.MouseMoved(onItem);
    view.MousePressed(onItem, pal::MouseButton::Left);
    view.MouseReleased(onItem, pal::MouseButton::Left);
    CHECK_FALSE(view.ShownOverlay());
    CHECK(select.SelectedIndex() == 2);
  }

  TEST_CASE("View: a date input's picker", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; font: 16px sans-serif } input { margin: 10px }"
                  u8"</style><input type=date id=d value=2026-03-07 min=2026-03-02><p id=after>After</p>");
    WaitForLoad(view);
    view.UpdateRendering();

    auto &input = Downcast<web::HTMLInputElement>(*view.Document().GetElementById(u8"d"));
    auto box = input.GetBoundingClientRect();
    PointI inside(static_cast<int32>(box->X()) + 5, static_cast<int32>(box->Y()) + 5);
    auto changes = CreateRef<EventCounter>();
    input.AddEventListener(u8"change", changes, false);
    auto open = [&]
    {
      view.MousePressed(inside, pal::MouseButton::Left);
      view.MouseReleased(inside, pal::MouseButton::Left);
      return static_cast<DateTimeChooserOverlay *>(view.ShownOverlay());
    };

    // A click opens the picker below the input, on the value's month with its day highlighted.
    auto *picker = open();
    REQUIRE(picker);
    CHECK(picker->GetMode() == DateTimeChooserOverlay::Mode::Days);
    CHECK(picker->Rect().Y() == static_cast<int32>(box->Bottom()));
    CHECK(picker->HighlightedValue() == u8"2026-03-07");
    CHECK(input.IsPresentingAttachedView());

    // The arrow keys move the highlight, Page Down turns the page; Enter chooses, firing change, and closes
    // it.
    CHECK(view.KeyPressed(pal::Key::RightArrow));
    CHECK(view.KeyPressed(pal::Key::DownArrow));
    CHECK(picker->HighlightedValue() == u8"2026-03-15");
    CHECK(view.KeyPressed(pal::Key::PageDown));
    CHECK(picker->HighlightedValue() == u8"2026-04-15");
    CHECK(view.KeyPressed(pal::Key::Enter));
    CHECK_FALSE(view.ShownOverlay());
    CHECK_FALSE(input.IsPresentingAttachedView());
    CHECK(input.Value() == u8"2026-04-15");
    CHECK(changes->Count == 1);

    // Clicking a day chooses it; days before the minimum can't be chosen.
    (void)input.SetValue(u8"2026-03-07");
    picker = open();
    REQUIRE(picker);
    auto &days = picker->ContentView().Document();
    auto early = days.QuerySelector(u8"[data-value='" + DayValue(u8"2026-03-01") + u8"']");
    REQUIRE_FALSE(early.HasException());
    REQUIRE(early.Value());
    CHECK(early.Value()->GetAttribute(u8"class").value_or(utf8_string()).contains(u8"disabled"));
    auto onEarly = CentreOf(*early.Value(), picker->Rect().Location());
    view.MousePressed(onEarly, pal::MouseButton::Left);
    view.MouseReleased(onEarly, pal::MouseButton::Left);
    REQUIRE(view.ShownOverlay() == picker);
    // Hovering a day of the next month highlights it without turning the page.
    auto next = days.QuerySelector(u8"[data-value='" + DayValue(u8"2026-04-02") + u8"']");
    REQUIRE_FALSE(next.HasException());
    REQUIRE(next.Value());
    view.MouseMoved(CentreOf(*next.Value(), picker->Rect().Location()));
    CHECK(picker->HighlightedValue() == u8"2026-04-02");
    CHECK(days.QuerySelector(u8"[data-value='" + DayValue(u8"2026-03-01") + u8"']").Value());
    auto day = days.QuerySelector(u8"[data-value='" + DayValue(u8"2026-03-20") + u8"']");
    REQUIRE_FALSE(day.HasException());
    REQUIRE(day.Value());
    auto onDay = CentreOf(*day.Value(), picker->Rect().Location());
    view.MouseMoved(onDay);
    CHECK(picker->HighlightedValue() == u8"2026-03-20");
    view.MousePressed(onDay, pal::MouseButton::Left);
    view.MouseReleased(onDay, pal::MouseButton::Left);
    CHECK_FALSE(view.ShownOverlay());
    CHECK(input.Value() == u8"2026-03-20");

    // The previous month's button turns the page; Escape closes the picker without choosing.
    picker = open();
    REQUIRE(picker);
    auto previous = picker->ContentView().Document().QuerySelector(u8"[data-action='-1']");
    REQUIRE_FALSE(previous.HasException());
    REQUIRE(previous.Value());
    auto onPrevious = CentreOf(*previous.Value(), picker->Rect().Location());
    view.MousePressed(onPrevious, pal::MouseButton::Left);
    view.MouseReleased(onPrevious, pal::MouseButton::Left);
    CHECK(picker->HighlightedValue() == u8"2026-02-20");
    CHECK(view.KeyPressed(pal::Key::Escape));
    CHECK_FALSE(view.ShownOverlay());
    CHECK(input.Value() == u8"2026-03-20");

    // Pressing outside closes it; so does the window losing focus.
    REQUIRE(open());
    view.MousePressed({390, 290}, pal::MouseButton::Left);
    view.MouseReleased({390, 290}, pal::MouseButton::Left);
    CHECK_FALSE(view.ShownOverlay());
    REQUIRE(open());
    view.SetFocused(false);
    CHECK_FALSE(view.ShownOverlay());
    view.SetFocused(true);

    // Month inputs choose from a year's months.
    view.LoadHTML(u8"<!DOCTYPE html><input type=month id=m value=2026-09>");
    WaitForLoad(view);
    view.UpdateRendering();
    auto &month = Downcast<web::HTMLInputElement>(*view.Document().GetElementById(u8"m"));
    UserClick(month);
    auto *months = static_cast<DateTimeChooserOverlay *>(view.ShownOverlay());
    REQUIRE(months);
    CHECK(months->GetMode() == DateTimeChooserOverlay::Mode::Months);
    CHECK(months->HighlightedValue() == u8"2026-09");
    CHECK(view.KeyPressed(pal::Key::DownArrow));
    CHECK(view.KeyPressed(pal::Key::Enter));
    CHECK(month.Value() == u8"2026-12");

    // Week inputs choose a day's week.
    view.LoadHTML(u8"<!DOCTYPE html><input type=week id=w value=2026-W10>");
    WaitForLoad(view);
    view.UpdateRendering();
    auto &week = Downcast<web::HTMLInputElement>(*view.Document().GetElementById(u8"w"));
    UserClick(week);
    auto *weeks = static_cast<DateTimeChooserOverlay *>(view.ShownOverlay());
    REQUIRE(weeks);
    CHECK(weeks->GetMode() == DateTimeChooserOverlay::Mode::Weeks);
    CHECK(weeks->HighlightedValue() == u8"2026-W10");
    CHECK(view.KeyPressed(pal::Key::DownArrow));
    CHECK(view.KeyPressed(pal::Key::Space));
    CHECK(week.Value() == u8"2026-W11");
  }

  TEST_CASE("View: a colour input's picker", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0 } input { margin: 10px }</style>"
                  u8"<input type=color id=c value=#336699>");
    WaitForLoad(view);
    view.UpdateRendering();

    auto &input = Downcast<web::HTMLInputElement>(*view.Document().GetElementById(u8"c"));
    auto box = input.GetBoundingClientRect();
    PointI inside(static_cast<int32>(box->X()) + 5, static_cast<int32>(box->Y()) + 5);
    auto changes = CreateRef<EventCounter>();
    input.AddEventListener(u8"change", changes, false);
    auto open = [&]
    {
      view.MousePressed(inside, pal::MouseButton::Left);
      view.MouseReleased(inside, pal::MouseButton::Left);
      return static_cast<ColorChooserOverlay *>(view.ShownOverlay());
    };

    // A click opens the palette below the input; the value isn't in it, so the first colour is highlighted.
    auto *picker = open();
    REQUIRE(picker);
    CHECK(picker->Colors().size() == 40uz);
    CHECK(picker->Rect().Y() == static_cast<int32>(box->Bottom()));
    CHECK(picker->HighlightedIndex() == 0);

    // The arrow keys move the highlight; Enter chooses, firing change, and closes it.
    CHECK(view.KeyPressed(pal::Key::DownArrow));
    CHECK(view.KeyPressed(pal::Key::RightArrow));
    CHECK(picker->HighlightedIndex() == 9);
    CHECK(view.KeyPressed(pal::Key::Enter));
    CHECK_FALSE(view.ShownOverlay());
    CHECK(input.Value() == u8"#804000");
    CHECK(changes->Count == 1);

    // Opening it again highlights the value; clicking a colour chooses it.
    picker = open();
    REQUIRE(picker);
    CHECK(picker->HighlightedIndex() == 9);
    auto red = picker->ContentView().Document().QuerySelector(u8"[data-index='16']");
    REQUIRE_FALSE(red.HasException());
    REQUIRE(red.Value());
    auto onRed = CentreOf(*red.Value(), picker->Rect().Location());
    view.MouseMoved(onRed);
    CHECK(picker->HighlightedIndex() == 16);
    view.MousePressed(onRed, pal::MouseButton::Left);
    view.MouseReleased(onRed, pal::MouseButton::Left);
    CHECK_FALSE(view.ShownOverlay());
    CHECK(input.Value() == u8"#ff0000");
    CHECK(changes->Count == 2);

    // Escape closes it without choosing.
    REQUIRE(open());
    CHECK(view.KeyPressed(pal::Key::Escape));
    CHECK_FALSE(view.ShownOverlay());
    CHECK(input.Value() == u8"#ff0000");
  }

  TEST_CASE("View: datalist suggestions in pickers", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } input { margin: 10px }</style>"
      u8"<input type=date id=d list=dates value=2026-05-01><input type=color id=c list=colours>"
      u8"<datalist id=dates><option value=2026-05-01 label=Launch><option value=2026-06-15>"
      u8"<option value=nope></datalist>"
      u8"<datalist id=colours><option value=#123456><option value=red><option value=nope></datalist>");
    WaitForLoad(view);
    view.UpdateRendering();

    SECTION("A date input lists its valid suggestions, then Other for the calendar")
    {
      auto &input = Downcast<web::HTMLInputElement>(*view.Document().GetElementById(u8"d"));
      UserClick(input);
      auto *picker = static_cast<DateTimeChooserOverlay *>(view.ShownOverlay());
      REQUIRE(picker);
      CHECK(picker->GetMode() == DateTimeChooserOverlay::Mode::Suggestions);
      auto &list = picker->ContentView().Document();
      auto rows = list.QuerySelectorAll(u8".suggestion");
      REQUIRE_FALSE(rows.HasException());
      CHECK(rows.Value()->Length() == 3);
      auto label = list.QuerySelector(u8".label");
      REQUIRE_FALSE(label.HasException());
      REQUIRE(label.Value());
      CHECK(label.Value()->TextContent() == u8"Launch");

      // The value's suggestion is highlighted; Down and Enter choose the next.
      CHECK(picker->HighlightedValue() == u8"2026-05-01");
      CHECK(view.KeyPressed(pal::Key::DownArrow));
      CHECK(view.KeyPressed(pal::Key::Enter));
      CHECK_FALSE(view.ShownOverlay());
      CHECK(input.Value() == u8"2026-06-15");

      // Other shows the calendar.
      UserClick(input);
      picker = static_cast<DateTimeChooserOverlay *>(view.ShownOverlay());
      REQUIRE(picker);
      CHECK(view.KeyPressed(pal::Key::End));
      CHECK(view.KeyPressed(pal::Key::Enter));
      CHECK(view.ShownOverlay() == picker);
      CHECK(picker->GetMode() == DateTimeChooserOverlay::Mode::Days);
      CHECK(picker->HighlightedValue() == u8"2026-06-15");
      CHECK(view.KeyPressed(pal::Key::Escape));
    }

    SECTION("A colour input's palette starts with its colour suggestions")
    {
      auto &input = Downcast<web::HTMLInputElement>(*view.Document().GetElementById(u8"c"));
      UserClick(input);
      auto *picker = static_cast<ColorChooserOverlay *>(view.ShownOverlay());
      REQUIRE(picker);
      CHECK(picker->Colors().size() == 42uz);
      CHECK(picker->Colors()[0] == Colour(SRGBA<uint8> {0x12, 0x34, 0x56}));
      CHECK(picker->Colors()[1] == Colour(SRGBA<uint8> {255, 0, 0}));
      CHECK(view.KeyPressed(pal::Key::Escape));
    }
  }

  TEST_CASE("View: a text field's datalist suggestions", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; font: 16px sans-serif } input { margin: 10px }"
                  u8"</style><input id=t list=fruit><p id=after>After</p>"
                  u8"<datalist id=fruit><option value=Apple><option value=Banana label=Yellow>"
                  u8"<option value=Pineapple><option value=Cherry disabled></datalist>");
    WaitForLoad(view);
    view.UpdateRendering();

    auto &input = Downcast<web::HTMLInputElement>(*view.Document().GetElementById(u8"t"));
    auto box = input.GetBoundingClientRect();
    PointI inside(static_cast<int32>(box->X()) + 5, static_cast<int32>(box->Y()) + 5);
    auto changes = CreateRef<EventCounter>();
    input.AddEventListener(u8"change", changes, false);
    auto click = [&](PointI point)
    {
      view.MousePressed(point, pal::MouseButton::Left);
      view.MouseReleased(point, pal::MouseButton::Left);
    };

    // The field has a list button.
    REQUIRE(input.DataListButtonElement());
    CHECK(input.DataListButtonElement()->Renderer());

    // Clicking the focused field lists the enabled suggestions below it, with their labels.
    click(inside);
    click(inside);
    auto *list = static_cast<DataListSuggestionsOverlay *>(view.ShownOverlay());
    REQUIRE(list);
    CHECK_FALSE(list->IsModal());
    CHECK(input.Matches(u8":open").Value());
    CHECK(list->Suggestions().size() == 3uz);
    CHECK(list->Suggestions()[1].Label == u8"Yellow");
    CHECK(list->Rect().Y() == static_cast<int32>(box->Bottom()));
    CHECK(input.IsPresentingAttachedView());

    // Typing goes to the field, and narrows the list: those starting with the text, then those containing it.
    CHECK(view.InsertText(u8"app"));
    CHECK(input.Value() == u8"app");
    REQUIRE(view.ShownOverlay() == list);
    REQUIRE(list->Suggestions().size() == 2uz);
    CHECK(list->Suggestions()[0].Value == u8"Apple");
    CHECK(list->Suggestions()[1].Value == u8"Pineapple");

    // Down highlights, Enter chooses, firing change.
    CHECK(view.KeyPressed(pal::Key::DownArrow));
    CHECK(view.KeyPressed(pal::Key::DownArrow));
    CHECK(list->HighlightedIndex() == 1);
    CHECK(view.KeyPressed(pal::Key::Enter));
    CHECK_FALSE(view.ShownOverlay());
    CHECK(input.Value() == u8"Pineapple");
    CHECK(changes->Count == 1);
    CHECK_FALSE(input.IsPresentingAttachedView());
    CHECK_FALSE(input.Matches(u8":open").Value());

    // The list button opens it; Escape closes it.
    (void)input.SetValue(u8"");
    auto button = input.DataListButtonElement()->GetBoundingClientRect();
    click(PointI(static_cast<int32>(button->X() + button->Width() / 2),
                 static_cast<int32>(button->Y() + button->Height() / 2)));
    list = static_cast<DataListSuggestionsOverlay *>(view.ShownOverlay());
    REQUIRE(list);
    CHECK(list->Suggestions().size() == 3uz);
    CHECK(view.KeyPressed(pal::Key::Escape));
    CHECK_FALSE(view.ShownOverlay());

    // Clicking a suggestion chooses it; a press elsewhere closes the list and goes on to the page.
    click(inside);
    list = static_cast<DataListSuggestionsOverlay *>(view.ShownOverlay());
    REQUIRE(list);
    auto banana = list->ContentView().Document().QuerySelector(u8"[data-index='1']");
    REQUIRE_FALSE(banana.HasException());
    REQUIRE(banana.Value());
    click(CentreOf(*banana.Value(), list->Rect().Location()));
    CHECK_FALSE(view.ShownOverlay());
    CHECK(input.Value() == u8"Banana");
    click(inside);
    REQUIRE(view.ShownOverlay());
    click({390, 290});
    CHECK_FALSE(view.ShownOverlay());
    CHECK(view.Document().FocusedElement() != &input);
  }

  TEST_CASE("View: an invalid control's validation message", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; font: 16px sans-serif } input { margin: 10px }"
                  u8"</style><form id=f><input id=t required pattern=x><button id=go>Go</button></form>");
    WaitForLoad(view);
    view.UpdateRendering();

    auto &form = Downcast<web::HTMLFormElement>(*view.Document().GetElementById(u8"f"));
    auto &input = Downcast<web::HTMLInputElement>(*view.Document().GetElementById(u8"t"));
    auto box = input.GetBoundingClientRect();
    auto shown = [&]()
    {
      return static_cast<ValidationMessageOverlay *>(view.ShownOverlay());
    };

    // reportValidity() shows the message below the control, which keeps the keys.
    CHECK_FALSE(input.ReportValidity());
    auto *bubble = shown();
    REQUIRE(bubble);
    CHECK_FALSE(bubble->IsModal());
    CHECK(bubble->IsShownAt(input));
    CHECK(bubble->Message() == input.ValidationMessage());
    CHECK(bubble->Rect().Y() == static_cast<int32>(box->Bottom()));
    CHECK(bubble->Rect().X() == static_cast<int32>(box->X()));
    CHECK(bubble->Rect().Width() > 16);
    CHECK(bubble->Rect().Height() > 10);
    CHECK(input.IsShowingValidationMessage());

    // Typing hides it.
    CHECK(view.InsertText(u8"a"));
    CHECK_FALSE(view.ShownOverlay());
    CHECK_FALSE(input.IsShowingValidationMessage());

    // Submitting shows it again; Escape hides it.
    REQUIRE_FALSE(form.RequestSubmit().HasException());
    REQUIRE(shown() == bubble);
    CHECK(view.KeyPressed(pal::Key::Escape) == false);
    CHECK_FALSE(view.ShownOverlay());

    // A press elsewhere hides it, and goes on to the page.
    CHECK_FALSE(input.ReportValidity());
    REQUIRE(view.ShownOverlay());
    view.MousePressed({390, 290}, pal::MouseButton::Left);
    view.MouseReleased({390, 290}, pal::MouseButton::Left);
    CHECK_FALSE(view.ShownOverlay());
    CHECK(view.Document().FocusedElement() != &input);
  }

  TEST_CASE("View: animations run on the host's frames", "[UI]")
  {
    using namespace std::chrono_literals;
    // As a host's page: its style sheet loads from a file, as a networking task.
    const auto directory = std::filesystem::temp_directory_path() / "krystal-ui-animation-test";
    std::filesystem::create_directories(directory);
    {
      std::ofstream page(directory / "page.html", std::ios::binary);
      page << "<!DOCTYPE html><link rel=stylesheet href=page.css><div id=box></div>";
      std::ofstream sheet(directory / "page.css", std::ios::binary);
      sheet << "@keyframes fade { from { opacity: 0 } to { opacity: 1 } }"
               "#box { width: 10px; height: 10px; animation: fade 1s linear infinite }";
    }
    View view({200, 100});
    REQUIRE(view.LoadFile(directory / "page.html").has_value());
    WaitForLoad(view);
    // The animation runs on the box's layer, so its value is the renderer's animated style.
    auto opacity = [&]
    {
      auto box = view.Document().GetElementById(u8"box");
      REQUIRE(box);
      REQUIRE(box->Renderer());
      return box->Renderer()->AnimatedStyle()->Opacity().Value.Value;
    };

    // Frames at 60 Hz, longer than the timelines controller keeps its cached time: the animation still gets
    // its start time and runs.
    constexpr auto frame =
      std::chrono::duration_cast<MonotonicTime::duration>(std::chrono::microseconds {16'667});
    auto time = web::html::EventLoop::Current().Now() + 1s;
    for (int32 i = 0; i < 4; ++i)
    {
      time += frame;
      (void)view.Update(time);
      if (view.Document().GetSettings().UsesBoxLayout)
      {
        // As painting it does, which this doesn't.
        (void)view.Document().View()->UpdateFragmentLayers();
      }
    }
    auto &animation = *view.Document().GetElementById(u8"box")->Animations(null)->front();
    CHECK_FALSE(animation.Pending());
    auto before = opacity();
    for (int32 i = 0; i < 15; ++i)
    {
      time += frame;
      // The page's style doesn't change while the animation runs on its layer.
      CHECK_FALSE(view.Update(time));
    }
    CHECK(opacity() == Catch::Approx(before + 0.25f).margin(0.02f));
    std::filesystem::remove_all(directory);
  }

  TEST_CASE("View: the page's window asks the host to focus it", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html>");
    WaitForLoad(view);

    uint32 focusRequests = 0;
    auto &window = *view.Document().Window();

    // Without a handler, nothing happens.
    window.Focus();

    view.SetFocusRequestHandler([&] { ++focusRequests; });

    view.Document().Window()->Focus();
    CHECK(focusRequests == 1);
  }

  TEST_CASE("View: loads pages on a later task, and tells the host", "[UI]")
  {
    View view({400, 300});
    // A view starts with its initial empty document.
    CHECK(view.Document().GetUrl().String() == u8"about:blank");
    CHECK_FALSE(view.IsLoading());

    List<std::string> events;
    view.SetLoadHandler(
      [&](const LoadEvent &event)
      {
        switch (event.Type)
        {
          case LoadEventType::Started:   events.emplace_back("started"); break;
          case LoadEventType::Committed: events.emplace_back("committed"); break;
          case LoadEventType::Finished:  events.emplace_back("finished"); break;
          case LoadEventType::Failed:    events.emplace_back("failed"); break;
        }
      });

    view.LoadHTML(u8"<!DOCTYPE html><a id=next href=next.html>Next</a>",
                  net::Url(u8"https://example.com/page.html"));
    CHECK(view.IsLoading());
    CHECK(view.Document().GetUrl().String() == u8"about:blank");
    WaitForLoad(view);
    CHECK(view.Document().GetUrl().String() == u8"https://example.com/page.html");
    CHECK(events == List<std::string> {"started", "committed", "finished"});

    SECTION("stopping keeps the page")
    {
      events.clear();
      view.LoadHTML(u8"<!DOCTYPE html><p>Other</p>");
      view.Stop();
      WaitForLoad(view);
      CHECK(view.Document().GetUrl().String() == u8"https://example.com/page.html");
      CHECK(events == List<std::string> {"started", "failed"});
    }

    SECTION("a link the handler loads")
    {
      events.clear();
      List<std::string> asked;
      view.SetNavigationHandler(
        [&](const NavigationRequest &request)
        {
          asked.emplace_back(request.Url.begin(), request.Url.end());
          view.Load(net::Url(request.Url));
        });
      view.Document().GetElementById(u8"next")->DispatchSimulatedClick(nullptr);
      CHECK(asked == List<std::string> {"https://example.com/next.html"});
      // The file loader strategy can't load https: pages, so the load fails and the page stays.
      WaitForLoad(view);
      CHECK(events == List<std::string> {"started", "failed"});
      CHECK(view.Document().GetUrl().String() == u8"https://example.com/page.html");
    }
  }

  TEST_CASE("View: shows and hides its page", "[UI]")
  {
    View view({400, 300});
    view.LoadHTML(u8"<!DOCTYPE html><p>text</p>");
    WaitForLoad(view);
    CHECK(view.IsVisible());
    CHECK_FALSE(view.Document().Hidden());

    uint32 changes = 0;
    auto handle = view.Document().AddEventListener(web::DOMStringAtom(web::event_names::VisibilityChange),
                                                   [&](web::Event &) { ++changes; });
    view.SetVisible(false);
    CHECK_FALSE(view.IsVisible());
    CHECK(view.Document().Hidden());
    web::html::EventLoop::Current().RunUntilIdle();
    CHECK(changes == 1);

    // A hidden page's update waits, without asking the host to paint each frame.
    auto now = web::html::EventLoop::Current().Now();
    view.Frame().ScheduleRenderingUpdate();
    CHECK_FALSE(view.Update(now));
    CHECK(view.Frame().IsRenderingUpdateScheduled());

    view.SetVisible(true);
    CHECK_FALSE(view.Document().Hidden());
    web::html::EventLoop::Current().RunUntilIdle();
    CHECK(changes == 2);
    CHECK(view.Update(now));
    CHECK_FALSE(view.Frame().IsRenderingUpdateScheduled());
  }

  TEST_CASE("View: hands the host the icons the page names", "[UI]")
  {
    View view({400, 300});
    List<std::string> icons;
    view.SetIconHandler(
      [&](const PageIcon &icon)
      {
        icons.push_back(std::string(icon.Url.begin(), icon.Url.end()) + " "
                        + std::to_string(icon.Size.value_or(0)) + " "
                        + std::string(icon.Data.begin(), icon.Data.end()));
      });

    // "UE5H" is "PNG".
    view.LoadHTML(u8"<!DOCTYPE html><link rel=icon sizes=16x16 href=\"data:image/png;base64,UE5H\">",
                  net::Url(u8"https://example.com/page.html"));
    WaitForLoad(view);
    auto &eventLoop = web::html::EventLoop::Current();
    while (icons.empty() && eventLoop.RunNextTask())
    {
    }
    CHECK(icons == List<std::string> {"data:image/png;base64,UE5H 16 PNG"});
  }
}
