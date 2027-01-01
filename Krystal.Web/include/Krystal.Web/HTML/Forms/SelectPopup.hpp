#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Platform/Choosers/PopupMenu.hpp"
#include "Krystal.Web/Platform/Choosers/PopupMenuClient.hpp"

namespace krys::web
{
  class HTMLSelectElement;
}

namespace krys::web::html
{
  /// @brief The popup of a drop-down select: gives the host's menu the select's items, and the select what
  /// the user chooses. The select owns it.
  class SelectPopup final : public PopupMenuClient
  {
    KRYS_NON_COPY_MOVABLE(SelectPopup);

  private:
    HTMLSelectElement &_select;
    RefPtr<PopupMenu> _menu;
    bool _isVisible {false};

  public:
    explicit SelectPopup(HTMLSelectElement &select) noexcept;

    ~SelectPopup() noexcept override;

    KRYS_NODISCARD bool IsVisible() const noexcept
    {
      return _isVisible;
    }

    /// @brief Shows the menu, if the select is rendered and the host has menus.
    void Show() noexcept;

    void Hide() noexcept;

    /// @brief Has the menu read the items again.
    void ItemsChanged() noexcept;

#pragma region PopupMenuClient

    void ValueChanged(uint32 listIndex, bool fireEvents = true) noexcept override;

    KRYS_NODISCARD utf8_string ItemText(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD utf8_string ItemToolTip(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD utf8_string ItemAccessibilityText(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD bool ItemIsEnabled(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD PopupMenuStyle ItemStyle(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD PopupMenuStyle MenuStyle() const noexcept override;

    KRYS_NODISCARD LayoutUnit ClientPaddingLeft() const noexcept override;

    KRYS_NODISCARD LayoutUnit ClientPaddingRight() const noexcept override;

    KRYS_NODISCARD int32 ListSize() const noexcept override;

    KRYS_NODISCARD int32 SelectedIndex() const noexcept override;

    void PopupDidHide() noexcept override;

    KRYS_NODISCARD bool ItemIsSeparator(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD bool ItemIsLabel(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD bool ItemIsSelected(uint32 listIndex) const noexcept override;

#pragma endregion

  private:
    /// @brief The list item at @p listIndex, or null if it's past the last.
    KRYS_NODISCARD HTMLElement *ItemAt(uint32 listIndex) const noexcept;
  };
}
