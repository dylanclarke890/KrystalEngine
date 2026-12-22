#include "Krystal.Web/Layout/FormattingContexts/Block/MenuListLayout.hpp"
#include "Krystal.Text/UnicodeHelpers.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/UnicodeBidi.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::layout
{
  namespace
  {
    KRYS_NODISCARD HTMLOptionElement *MenuListSelectedOption(const HTMLSelectElement &select) noexcept
    {
      const auto &items = select.ListItems();
      auto index = select.OptionToListIndex(select.SelectedIndex());
      return index >= 0 && index < static_cast<int32>(items.size())
               ? DynamicDowncast<HTMLOptionElement>(items[static_cast<size_t>(index)].get())
               : nullptr;
    }
  }

  const HTMLSelectElement *MenuListOf(const Element *element) noexcept
  {
    const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    const auto *select = htmlElement ? DynamicDowncast<HTMLSelectElement>(*htmlElement) : nullptr;
    const auto *style = select && select->UsesMenuList() ? select->ExistingComputedStyle() : nullptr;
    return style && style->UsedAppearance() != css::computed::Appearance::BaseSelect ? select : nullptr;
  }

  utf8_string MenuListText(const HTMLSelectElement &select) noexcept
  {
    const auto *option = MenuListSelectedOption(select);
    if (!option)
    {
      return u8"\n";
    }
    auto text = utf8_string(
      infra::StringAlgorithms::StripLeadingAndTrailingWhitespace(option->TextIndentedToRespectGroupLabel()));
    return text.empty() ? utf8_string(u8"\n") : text;
  }

  void AdjustMenuListContentStyle(const HTMLSelectElement &select, const css::ComputedStyle &style,
                                  utf8_stringview text, css::ComputedStyle &contentStyle) noexcept
  {
    contentStyle.SetFlexGrow(css::computed::FlexGrow {1.f});
    contentStyle.SetLogicalMinWidth(css::computed::MinimumSize::Fixed {0});
    if (style.AlignItems().IsCenter())
    {
      // Centred, or at the top if it's higher.
      contentStyle.SetMarginBefore(css::keywords::Auto {});
      contentStyle.SetMarginAfter(css::keywords::Auto {});
      contentStyle.SetAlignSelf(css::keywords::FlowStart {});
    }
    contentStyle.SetPaddingBox(RenderTheme::Singleton().PopupInternalPaddingBox(style));

    // A document without a page behaves as with the default client.
    auto *option = MenuListSelectedOption(select);
    const auto *optionStyle = option ? option->ComputedStyle() : nullptr;
    const auto *frame = select.NodeDocument().Frame();
    if (frame && frame->GetWebClient().SelectItemWritingDirectionIsNatural())
    {
      contentStyle.SetTextAlign(css::computed::TextAlign::Left);
      (void)contentStyle.SetDirection(text::BaseTextDirection(text) == text::TextDirection::RTL
                                        ? text::TextDirection::RTL
                                        : text::TextDirection::LTR);
    }
    else if (optionStyle
             && (!frame || frame->GetWebClient().SelectItemAlignmentFollowsMenuWritingDirection()))
    {
      contentStyle.SetTextAlign(style.GetWritingMode().IsBidiLTR() ? css::computed::TextAlign::Left
                                                                   : css::computed::TextAlign::Right);
      (void)contentStyle.SetDirection(optionStyle->GetWritingMode().BidiDirection());
      contentStyle.SetUnicodeBidi(optionStyle->UnicodeBidi());
    }
  }

  LayoutUnit MenuListOptionsWidth(const HTMLSelectElement &select, const css::ComputedStyle &style,
                                  bool sizeContained) noexcept
  {
    auto minimum = RenderTheme::Singleton().MinimumMenuListSize(style);
    if (sizeContained)
    {
      return LayoutUnit(minimum);
    }
    auto width = 0.f;
    for (const auto &item : select.ListItems())
    {
      if (const auto *option = DynamicDowncast<HTMLOptionElement>(item.get()))
      {
        auto text = ApplyTextTransform(style, option->TextIndentedToRespectGroupLabel());
        width = std::max(width, style.GetFontCascade().Width(RenderBlock::ConstructTextRun(text, style)));
      }
    }
    return LayoutUnit(std::max(static_cast<int32>(std::ceil(width)), minimum));
  }
}
