#include "Krystal.Web/HTML/Forms/SelectPopup.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include <format>
#include <string>

namespace krys::web::html::tests
{
  namespace
  {
    /// @brief A menu that writes down where it's shown.
    struct AnchorRecordingMenu final : PopupMenu
    {
      PopupMenuClient *Client;
      std::string ShownAt;

      explicit AnchorRecordingMenu(PopupMenuClient &client) noexcept : Client(&client)
      {
      }

      void Show(const RectI &rect, FrameView &, int32 selectedIndex) noexcept final
      {
        ShownAt =
          std::format("{} {} {} {} item {}", rect.X(), rect.Y(), rect.Width(), rect.Height(), selectedIndex);
      }

      void Hide() noexcept final
      {
        if (Client)
        {
          Client->PopupDidHide();
        }
      }

      void UpdateFromElement() noexcept final
      {
      }

      void DisconnectClient() noexcept final
      {
        Client = nullptr;
      }
    };

    struct AnchorRecordingClient final : WebClient
    {
      mutable RefPtr<AnchorRecordingMenu> Menu;

      void AttachRootGraphicsLayer(web::Frame &, GraphicsLayer *) noexcept final
      {
      }

      KRYS_NODISCARD RefPtr<PopupMenu> CreatePopupMenu(PopupMenuClient &client) const noexcept final
      {
        Menu = CreateRef<AnchorRecordingMenu>(client);
        return Menu;
      }
    };
  }

  TEST_CASE("SelectPopup: the menu is the same from the box layout", "[HTML][SelectPopup]")
  {
    auto style = GENERATE(as<utf8_string> {}, u8"", u8"margin:12.5px 20px", u8"direction:rtl",
                          u8"appearance:none;padding:3px 7px 5px 11px;border:2px solid",
                          u8"appearance:none;direction:rtl;padding:3px 7px",
                          u8"transform:translate(10px,20px) scale(2);transform-origin:0 0",
                          u8"text-transform:uppercase;color:red;background:rgb(0 0 255 / .5)",
                          u8"position:absolute;left:30px;top:200px;width:150px", u8"visibility:hidden",
                          u8"writing-mode:vertical-lr");
    INFO(std::string(style.begin(), style.end()));
    auto describe = [&](bool usesBoxLayout)
    {
      auto webClient = CreateUnique<AnchorRecordingClient>();
      auto &client = *webClient;
      web::tests::EditorFixture fixture(
        u8"<style>body{margin:0;height:1000px}</style><select id=s style='" + style
          + u8"'><option>one</option><option selected style='background:lime'>two</option>"
            u8"<optgroup label=group disabled><option>three</option></optgroup><hr></select>",
        krys::move(webClient));
      auto &document = *fixture.Document;
      auto &settings = document.GetSettings();
      auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
      settings.UsesBoxLayout = usesBoxLayout;
      (void)document.UpdateLayout();
      document.View()->SetScrollPosition({0, 15});
      (void)document.UpdateLayout();
      auto &select = Downcast<HTMLSelectElement>(fixture.ById(u8"s"));
      REQUIRE((painting::PlacementOf(select) != nullptr) == usesBoxLayout);
      select.ShowPopup();
      REQUIRE(client.Menu);
      CHECK(select.IsPopupVisible());
      (void)document.UpdateLayout();
      auto &popup = *client.Menu->Client;
      auto found = std::format("at {} padding {} {}", client.Menu->ShownAt,
                               popup.ClientPaddingLeft().ToFloat(), popup.ClientPaddingRight().ToFloat());
      auto describeStyle = [](const PopupMenuStyle &itemStyle)
      {
        return std::format(" [visible {} rtl {} custom {} native {} opaque {}]", itemStyle.IsVisible(),
                           itemStyle.GetTextDirection() == text::TextDirection::RTL,
                           itemStyle.GetBackgroundColorType()
                             == PopupMenuStyle::BackgroundColorType::CustomBackgroundColor,
                           itemStyle.HasDefaultAppearance(), itemStyle.BackgroundColor().IsOpaque());
      };
      found += describeStyle(popup.MenuStyle());
      for (uint32 index = 0; index < static_cast<uint32>(popup.ListSize()); ++index)
      {
        auto text = popup.ItemText(index);
        found +=
          std::format(" | {} enabled {}", std::string(text.begin(), text.end()), popup.ItemIsEnabled(index))
          + describeStyle(popup.ItemStyle(index));
      }
      select.HidePopup();
      CHECK_FALSE(select.IsPopupVisible());
      return found;
    };
    auto expected = describe(false);
    CHECK(describe(true) == expected);
  }

  TEST_CASE("SelectPopup: goes with the select's box", "[HTML][SelectPopup]")
  {
    auto webClient = CreateUnique<AnchorRecordingClient>();
    auto &client = *webClient;
    web::tests::EditorFixture fixture(u8"<select id=s><option>one</select>", krys::move(webClient));
    auto &select = Downcast<HTMLSelectElement>(fixture.ById(u8"s"));
    select.ShowPopup();
    REQUIRE(client.Menu);
    CHECK(select.Matches(u8":open").ReleaseValue());
    (void)select.SetAttribute(u8"style", DOMString(u8"display:none"));
    (void)fixture.Document->UpdateLayout();
    CHECK_FALSE(client.Menu->Client);
    CHECK_FALSE(select.IsPopupVisible());

    // It can't be shown without one.
    client.Menu = nullptr;
    select.ShowPopup();
    CHECK_FALSE(client.Menu);
  }
}
