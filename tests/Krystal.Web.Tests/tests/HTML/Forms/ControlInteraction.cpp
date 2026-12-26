#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web.Tests/Input/InputTestUtils.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Geometry/DOMRect.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Forms/DOMFormData.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/SpinButtonElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Platform/Choosers/ColorChooser.hpp"
#include "Krystal.Web/Platform/Choosers/ColorChooserClient.hpp"
#include "Krystal.Web/Platform/Choosers/DataListSuggestionPicker.hpp"
#include "Krystal.Web/Platform/Choosers/DataListSuggestionsClient.hpp"
#include "Krystal.Web/Platform/Choosers/DateTimeChooser.hpp"
#include "Krystal.Web/Platform/Choosers/DateTimeChooserParameters.hpp"
#include "Krystal.Web/Platform/Events/PlatformMouseEvent.hpp"
#include <format>
#include <string>
#include <tuple>
#include <utility>

namespace krys::web::html::tests
{
  namespace
  {
    /// @brief What @p use gives of @p markup in each engine: the render tree's, then the box layout's.
    template <typename TUse>
    KRYS_NODISCARD std::pair<std::string, std::string> InBothEngines(const utf8_string &markup, TUse use)
    {
      auto in = [&](bool usesBoxLayout)
      {
        web::tests::EditorFixture fixture(u8"<style>body{margin:0;font:16px/20px 'Liberation Sans'}</style>"
                                          + markup);
        auto &settings = fixture.Document->GetSettings();
        auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
        settings.UsesBoxLayout = usesBoxLayout;
        (void)fixture.Document->UpdateLayout();
        REQUIRE((painting::PlacementOf(*fixture.Document->Body()) != nullptr) == usesBoxLayout);
        return use(fixture);
      };
      auto fromRenderTree = in(false);
      return {fromRenderTree, in(true)};
    }

    /// @brief Writes down where each picker it's asked for goes, and shows none.
    struct PickerRecordingClient final : WebClient
    {
      std::string Pickers;

      void AttachRootGraphicsLayer(web::Frame &, GraphicsLayer *) noexcept final
      {
      }

      void Add(const char *name, const RectI &rect, bool isRightToLeft) noexcept
      {
        Pickers += std::format("{} at {} {} {} {}{} | ", name, rect.X(), rect.Y(), rect.Width(),
                               rect.Height(), isRightToLeft ? " rtl" : "");
      }

      KRYS_NODISCARD RefPtr<ColorChooser> CreateColorChooser(ColorChooserClient &client,
                                                             const Colour &) noexcept final
      {
        Add("colour", client.ElementRectRelativeToRootView(), client.IsElementRTL());
        return nullptr;
      }

      KRYS_NODISCARD RefPtr<DataListSuggestionPicker>
        CreateDataListSuggestionPicker(DataListSuggestionsClient &client) noexcept final
      {
        Add("suggestions", client.ElementRectInRootViewCoordinates(), client.IsElementRTL());
        return nullptr;
      }

      struct DateChooser final : DateTimeChooser
      {
        PickerRecordingClient &Owner;

        explicit DateChooser(PickerRecordingClient &owner) noexcept : Owner(owner)
        {
        }

        void ShowChooser(const DateTimeChooserParameters &parameters) noexcept final
        {
          Owner.Add("date", parameters.AnchorRectInRootView, parameters.IsAnchorElementRTL);
        }

        void EndChooser() noexcept final
        {
        }
      };

      KRYS_NODISCARD RefPtr<DateTimeChooser> CreateDateTimeChooser(DateTimeChooserClient &) noexcept final
      {
        return CreateRef<DateChooser>(*this);
      }
    };

    KRYS_NODISCARD std::string InputValue(const HTMLInputElement &input)
    {
      return web::tests::Narrow(input.Value());
    }
  }

  TEST_CASE("Form controls: sliders drag the same in the box layout", "[HTML][FormControls]")
  {
    auto style = GENERATE(as<utf8_string> {}, u8"width:150px", u8"width:150px;direction:rtl",
                          u8"width:120px;padding:0 10px;border:3px solid;margin:7px",
                          u8"writing-mode:vertical-lr;height:90px", u8"width:80px;transform:scale(1.5)",
                          u8"writing-mode:vertical-lr;direction:rtl;height:90px");
    INFO(std::string(style.begin(), style.end()));
    auto [expected, found] =
      InBothEngines(u8"<input type=range id=i value=50 style='" + style + u8"'>",
                    [](web::tests::EditorFixture &fixture)
                    {
                      auto &input = Downcast<HTMLInputElement>(fixture.ById(u8"i"));
                      auto &handler = fixture.Frame->GetEventHandler();
                      auto bounds = input.GetBoundingClientRect();
                      auto at = [&](PlatformEvent::Type type, double part)
                      {
                        return web::tests::DragMouseEvent(
                          type, {static_cast<int32>(bounds->Left() + bounds->Width() * part),
                                 static_cast<int32>(bounds->Top() + bounds->Height() * part)});
                      };
                      (void)handler.HandleMousePressEvent(at(PlatformEvent::Type::MousePressed, .5));
                      auto values = InputValue(input);
                      for (auto part : {.25, .4, .7, .95, 1.5, -.5, .6})
                      {
                        (void)handler.MouseMoved(at(PlatformEvent::Type::MouseMoved, part));
                        (void)fixture.Document->UpdateLayout();
                        values += " " + InputValue(input);
                      }
                      (void)handler.HandleMouseReleaseEvent(at(PlatformEvent::Type::MouseReleased, .6));
                      return values;
                    });
    CHECK(found == expected);
  }

  TEST_CASE("Form controls: spin buttons press the same in the box layout", "[HTML][FormControls]")
  {
    auto style =
      GENERATE(as<utf8_string> {}, u8"width:90px", u8"width:90px;direction:rtl",
               u8"width:90px;font-size:30px;padding:5px", u8"width:90px;transform:translate(20px,9px)");
    INFO(std::string(style.begin(), style.end()));
    auto [expected, found] = InBothEngines(
      u8"<input type=number id=i value=5 style='" + style + u8"'>",
      [](web::tests::EditorFixture &fixture)
      {
        auto &input = Downcast<HTMLInputElement>(fixture.ById(u8"i"));
        auto &handler = fixture.Frame->GetEventHandler();
        auto width = input.OffsetWidth();
        auto bounds = input.InnerSpinButtonElement()->GetBoundingClientRect();
        std::string values = std::format("{} wide:", width);
        for (auto part : {.2, .8, .3, .9, .1})
        {
          auto point = PointI(static_cast<int32>(bounds->Left() + bounds->Width() / 2),
                              static_cast<int32>(bounds->Top() + bounds->Height() * part));
          (void)handler.MouseMoved(web::tests::DragMouseEvent(PlatformEvent::Type::MouseMoved, point));
          (void)handler.HandleMousePressEvent(
            web::tests::DragMouseEvent(PlatformEvent::Type::MousePressed, point));
          (void)handler.HandleMouseReleaseEvent(
            web::tests::DragMouseEvent(PlatformEvent::Type::MouseReleased, point));
          (void)fixture.Document->UpdateLayout();
          values += " " + InputValue(input);
        }
        return values;
      });
    CHECK(found == expected);
    // Each press stepped it.
    CHECK(expected.ends_with("6 5 6 5 6"));
  }

  TEST_CASE("Form controls: hard-wrapped text breaks at the same places in the box layout",
            "[HTML][FormControls][html:the-textarea-element]")
  {
    auto text =
      GENERATE(as<utf8_string> {}, u8"some words that wrap over a few lines of it",
               u8"one\ntwo wraps past the end here\n\nthree", u8"averylongwordthatbreaksanywhereitcan",
               u8"trailing spaces    then   more of them", u8"", u8"short\n");
    INFO(std::string(text.begin(), text.end()));
    auto [expected, found] =
      InBothEngines(u8"<form id=f><textarea name=t wrap=hard cols=12 rows=3>" + text + u8"</textarea></form>",
                    [](web::tests::EditorFixture &fixture)
                    {
                      // As it's submitted.
                      auto data =
                        DOMFormData::Create(&Downcast<HTMLFormElement>(fixture.ById(u8"f")), nullptr);
                      auto value = data.Value()->Get(u8"t");
                      return value ? web::tests::Narrow(std::get<DOMString>(*value)) : std::string("none");
                    });
    CHECK(found == expected);
  }

  TEST_CASE("Form controls: a field shows the start of its text again once it's blurred",
            "[HTML][FormControls]")
  {
    auto direction = GENERATE(as<utf8_string> {}, u8"ltr", u8"rtl");
    auto [expected, found] = InBothEngines(u8"<input id=i style=width:60px;direction:" + direction
                                             + u8" value='text that is far too long to fit'>",
                                           [](web::tests::EditorFixture &fixture)
                                           {
                                             auto &input = Downcast<HTMLInputElement>(fixture.ById(u8"i"));
                                             auto &inner = *input.InnerTextElement();
                                             input.Focus();
                                             (void)fixture.Document->UpdateLayout();
                                             auto isLeftToRight = input.ScrollLeft() >= 0;
                                             inner.SetScrollLeft(isLeftToRight ? 50 : -50);
                                             (void)fixture.Document->UpdateLayout();
                                             auto scrolled = inner.ScrollLeft();
                                             input.Blur();
                                             (void)fixture.Document->UpdateLayout();
                                             return std::format("{} then {}", scrolled, inner.ScrollLeft());
                                           });
    CHECK(found == expected);
    CHECK(found.ends_with("then 0"));
  }

  TEST_CASE("Form controls: pickers go to the same places in the box layout", "[HTML][FormControls]")
  {
    auto style = GENERATE(as<utf8_string> {}, u8"", u8"margin:9.5px 20px;width:120px", u8"direction:rtl",
                          u8"transform:translate(12px,20px) scale(1.5);transform-origin:0 0",
                          u8"position:relative;left:30px;top:12px");
    auto type = GENERATE(as<utf8_string> {}, u8"color", u8"date", u8"text");
    INFO(std::string(style.begin(), style.end()) << " " << std::string(type.begin(), type.end()));
    auto pick = [&](bool usesBoxLayout)
    {
      auto webClient = CreateUnique<PickerRecordingClient>();
      auto &client = *webClient;
      web::tests::EditorFixture fixture(u8"<style>body{margin:0;height:900px;font:16px/20px 'Liberation "
                                        u8"Sans'}</style><input id=i list=l type="
                                          + type + u8" style='" + style
                                          + u8"'><datalist id=l><option>one<option>two</datalist>",
                                        krys::move(webClient));
      auto &document = *fixture.Document;
      auto &settings = document.GetSettings();
      auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
      settings.UsesBoxLayout = usesBoxLayout;
      (void)document.UpdateLayout();
      document.View()->SetScrollPosition({0, 5});
      (void)document.UpdateLayout();
      auto &input = Downcast<HTMLInputElement>(fixture.ById(u8"i"));
      REQUIRE((painting::PlacementOf(input) != nullptr) == usesBoxLayout);
      auto bounds = input.GetBoundingClientRect();
      auto &handler = fixture.Frame->GetEventHandler();
      // Beside its text, where a date's fields aren't.
      auto point = PointI(static_cast<int32>(bounds->Left() + bounds->Width() / 2),
                          static_cast<int32>(bounds->Top() + bounds->Height() / 2));
      (void)handler.HandleMousePressEvent(
        web::tests::DragMouseEvent(PlatformEvent::Type::MousePressed, point));
      (void)handler.HandleMouseReleaseEvent(
        web::tests::DragMouseEvent(PlatformEvent::Type::MouseReleased, point));
      if (client.Pickers.empty())
      {
        (void)input.ShowPicker();
      }
      return client.Pickers;
    };
    auto expected = pick(false);
    CHECK_FALSE(expected.empty());
    CHECK(pick(true) == expected);
  }
}
