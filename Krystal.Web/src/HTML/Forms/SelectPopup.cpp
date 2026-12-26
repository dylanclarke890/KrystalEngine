#include "Krystal.Web/HTML/Forms/SelectPopup.hpp"
#include "Krystal.Colour/ColourBlending.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Inline/Text/TextTransform.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/PseudoClassChangeInvalidation.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/UnicodeBidi.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHRElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptGroupElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/UsedValues.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderMenuList.hpp"
#include <utility>

namespace krys::web::html
{
  namespace
  {
    /// @brief The padding beside the items on the side of the control's arrow, whose own makes room for it.
    constexpr int32 PaddingAtArrow = 2;

    KRYS_NODISCARD bool HasThemeArrow(const css::ComputedStyle &style) noexcept
    {
      auto appearance = style.UsedAppearance();
      return appearance == css::computed::Appearance::Menulist
             || appearance == css::computed::Appearance::MenulistButton;
    }

    /// @brief The padding on the left and right of @p select's text: its own, and its content's.
    KRYS_NODISCARD std::pair<LayoutUnit, LayoutUnit>
      PaddingBesideText(const HTMLSelectElement &select) noexcept
    {
      if (painting::PlacementOf(select))
      {
        const auto *fragment = painting::PlacedBoxOf(select);
        if (!fragment)
        {
          return {};
        }
        auto padding = painting::UsedPaddingOf(*fragment);
        auto sides = std::pair {padding.Left(), padding.Right()};
        if (!fragment->Children.empty())
        {
          auto content = painting::UsedPaddingOf(fragment->Children.front());
          sides.first += content.Left();
          sides.second += content.Right();
        }
        return sides;
      }
      const auto *renderer = DynamicDowncast<RenderMenuList>(select.Renderer());
      const auto *content = renderer ? renderer->InnerRenderer() : nullptr;
      return content ? std::pair {renderer->PaddingLeft() + content->PaddingLeft(),
                                  renderer->PaddingRight() + content->PaddingRight()}
                     : std::pair<LayoutUnit, LayoutUnit> {};
    }

    /// @brief Where the menu of @p select goes, in the document: from the select's corner as it's
    /// transformed, but in its untransformed size.
    KRYS_NODISCARD RectI MenuAnchorOf(const HTMLSelectElement &select) noexcept
    {
      if (const auto *placement = painting::PlacementOf(select))
      {
        auto fragments = placement->FragmentsOf(select);
        if (fragments.empty())
        {
          return {};
        }
        const auto &placed = fragments.front();
        auto corner = placement->ToView(placed, placed.Rect).P1();
        corner.MoveBy(PointF(select.NodeDocument().View()->GetScrollPosition()));
        return RectI(RoundedPointI(corner), EnclosingRectI(RectF({}, placed.Rect.Size())).Size());
      }
      const auto *renderer = select.Renderer();
      if (!renderer)
      {
        return {};
      }
      return RectI(RoundedPointI(renderer->LocalToAbsolute(PointF(), {MapCoordinatesMode::UseTransforms})),
                   renderer->AbsoluteBoundingBoxRectIgnoringTransforms().Size());
    }
  }

  SelectPopup::SelectPopup(HTMLSelectElement &select) noexcept : _select(select)
  {
  }

  SelectPopup::~SelectPopup() noexcept
  {
    if (_menu)
    {
      _menu->DisconnectClient();
    }
  }

  void SelectPopup::Show() noexcept
  {
    Ref<HTMLSelectElement> protectedSelect = ShareRef(_select);
    (void)_select.NodeDocument().UpdateLayout();
    auto *frame = _select.NodeDocument().Frame();
    auto *view = _select.NodeDocument().View();
    if (_isVisible || !frame || !view || !RenderedStyleOf(_select))
    {
      return;
    }
    if (!_menu)
    {
      frame->NotifyPopupOpeningObservers();
      _menu = frame->GetWebClient().CreatePopupMenu(*this);
    }
    if (!_menu)
    {
      return;
    }
    auto anchor = MenuAnchorOf(_select);
    {
      css::PseudoClassChangeInvalidation styleInvalidation(_select, css::SelectorPseudoClass::Open, true);
      _isVisible = true;
    }
    // This may be gone once it's shown.
    RefPtr<PopupMenu> menu = _menu;
    menu->Show(anchor, *view, SelectedIndex());
  }

  void SelectPopup::Hide() noexcept
  {
    if (RefPtr<PopupMenu> menu = _menu)
    {
      menu->Hide();
    }
  }

  void SelectPopup::ItemsChanged() noexcept
  {
    if (RefPtr<PopupMenu> menu = _menu; menu && _isVisible)
    {
      menu->UpdateFromElement();
    }
  }

  HTMLElement *SelectPopup::ItemAt(uint32 listIndex) const noexcept
  {
    const auto &items = _select.ListItems();
    return listIndex < items.size() ? items[listIndex].get() : nullptr;
  }

#pragma region PopupMenuClient

  void SelectPopup::ValueChanged(uint32 listIndex, bool fireEvents) noexcept
  {
    // Another document may have been loaded while the menu was up.
    const auto &document = _select.NodeDocument();
    if (const auto *frame = document.Frame(); frame && frame->Document() == &document)
    {
      _select.OptionSelectedByUser(_select.ListToOptionIndex(static_cast<int32>(listIndex)), fireEvents);
    }
  }

  utf8_string SelectPopup::ItemText(uint32 listIndex) const noexcept
  {
    const auto *item = ItemAt(listIndex);
    const auto *option = item ? DynamicDowncast<HTMLOptionElement>(*item) : nullptr;
    const auto *group = item ? DynamicDowncast<HTMLOptGroupElement>(*item) : nullptr;
    auto text = option  ? utf8_string(option->TextIndentedToRespectGroupLabel())
                : group ? utf8_string(group->GroupLabelText())
                        : utf8_string();
    const auto *style = RenderedStyleOf(_select);
    return style ? ApplyTextTransform(*style, krys::move(text)) : text;
  }

  utf8_string SelectPopup::ItemToolTip(uint32 listIndex) const noexcept
  {
    const auto *item = ItemAt(listIndex);
    return item ? utf8_string(item->Title()) : utf8_string();
  }

  utf8_string SelectPopup::ItemAccessibilityText(uint32 listIndex) const noexcept
  {
    const auto *item = ItemAt(listIndex);
    return item ? utf8_string(item->GetAttribute(u8"aria-label").value_or(DOMString())) : utf8_string();
  }

  bool SelectPopup::ItemIsEnabled(uint32 listIndex) const noexcept
  {
    const auto *item = ItemAt(listIndex);
    if (!item || !Is<HTMLOptionElement>(*item) || item->IsDisabledFormControl())
    {
      return false;
    }
    const auto *parent = DynamicDowncast<HTMLElement>(item->ParentElement());
    const auto *group = parent ? DynamicDowncast<HTMLOptGroupElement>(*parent) : nullptr;
    return !group || !group->IsDisabledFormControl();
  }

  PopupMenuStyle SelectPopup::ItemStyle(uint32 listIndex) const noexcept
  {
    // Past the last item, it's the first's.
    auto *item = ItemAt(listIndex) ? ItemAt(listIndex) : ItemAt(0);
    const auto *style = item ? item->ComputedStyle() : nullptr;
    const auto *selectStyle = RenderedStyleOf(_select);
    if (!style || !selectStyle)
    {
      return MenuStyle();
    }
    // Its background is over the select's, and that's over white.
    auto own = style->ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
    auto background = own;
    if (!background.IsOpaque())
    {
      background = BlendSourceOver(selectStyle->ColorResolvingCurrentColor(css::PropertyId::BackgroundColor),
                                   background);
    }
    if (!background.IsOpaque())
    {
      background = BlendSourceOver(Colour::white, background);
    }
    using BackgroundType = PopupMenuStyle::BackgroundColorType;
    return PopupMenuStyle(style->ColorResolvingCurrentColor(css::PropertyId::Color), background,
                          style->GetFontCascade(), item->GetAttribute(u8"lang").value_or(DOMString()),
                          style->Visibility() == css::computed::Visibility::Visible,
                          style->Display() == css::computed::Display::None, true,
                          style->GetWritingMode().BidiDirection(), IsOverride(style->UnicodeBidi()),
                          own.IsValid() && own.IsVisible() ? BackgroundType::CustomBackgroundColor
                                                           : BackgroundType::DefaultBackgroundColor);
  }

  PopupMenuStyle SelectPopup::MenuStyle() const noexcept
  {
    const auto *style = RenderedStyleOf(_select);
    if (!style)
    {
      return PopupMenuStyle({}, {}, {}, {}, false, true, false, text::TextDirection::LTR, false);
    }
    // The select paints its background itself, so the menu's is the text's: none.
    auto anchor = MenuAnchorOf(_select);
    return PopupMenuStyle(
      style->ColorResolvingCurrentColor(css::PropertyId::Color), Colour::transparentBlack,
      style->GetFontCascade(), {}, css::used::Visibility(*style) == css::computed::Visibility::Visible, false,
      style->UsedAppearance() == css::computed::Appearance::Menulist, style->GetWritingMode().BidiDirection(),
      IsOverride(style->UnicodeBidi()), PopupMenuStyle::BackgroundColorType::DefaultBackgroundColor,
      PopupMenuStyle::PopupMenuType::SelectPopup, RenderTheme::Singleton().PopupMenuSize(*style, anchor));
  }

  LayoutUnit SelectPopup::ClientPaddingLeft() const noexcept
  {
    const auto *style = RenderedStyleOf(_select);
    return style && HasThemeArrow(*style) && style->GetWritingMode().IsBidiRTL()
             ? LayoutUnit(PaddingAtArrow)
             : PaddingBesideText(_select).first;
  }

  LayoutUnit SelectPopup::ClientPaddingRight() const noexcept
  {
    const auto *style = RenderedStyleOf(_select);
    return style && HasThemeArrow(*style) && style->GetWritingMode().IsBidiLTR()
             ? LayoutUnit(PaddingAtArrow)
             : PaddingBesideText(_select).second;
  }

  int32 SelectPopup::ListSize() const noexcept
  {
    return static_cast<int32>(_select.ListItems().size());
  }

  int32 SelectPopup::SelectedIndex() const noexcept
  {
    return _select.OptionToListIndex(_select.SelectedIndex());
  }

  void SelectPopup::PopupDidHide() noexcept
  {
    css::PseudoClassChangeInvalidation styleInvalidation(_select, css::SelectorPseudoClass::Open, false);
    _isVisible = false;
  }

  bool SelectPopup::ItemIsSeparator(uint32 listIndex) const noexcept
  {
    const auto *item = ItemAt(listIndex);
    return item && Is<HTMLHRElement>(*item);
  }

  bool SelectPopup::ItemIsLabel(uint32 listIndex) const noexcept
  {
    const auto *item = ItemAt(listIndex);
    return item && Is<HTMLOptGroupElement>(*item);
  }

  bool SelectPopup::ItemIsSelected(uint32 listIndex) const noexcept
  {
    const auto *item = ItemAt(listIndex);
    const auto *option = item ? DynamicDowncast<HTMLOptionElement>(*item) : nullptr;
    return option && option->Selected();
  }

#pragma endregion
}
