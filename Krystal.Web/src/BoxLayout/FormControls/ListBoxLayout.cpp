#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Inline/Text/ConstructTextRun.hpp"
#include "Krystal.Web/BoxLayout/Inline/Text/TextTransform.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptGroupElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::layout
{
  namespace
  {
    constexpr int32 ListBoxRowSpacing = 1;

    /// @brief How many rows a list box without a size shows.
    constexpr uint32 ListBoxDefaultSize = 4;
  }

  const HTMLSelectElement *ListBoxOf(const Element *element) noexcept
  {
    const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    const auto *select = htmlElement ? DynamicDowncast<HTMLSelectElement>(*htmlElement) : nullptr;
    return select && !select->UsesMenuList() ? select : nullptr;
  }

  utf8_string ListBoxRowText(const HTMLElement &item, const css::ComputedStyle &style) noexcept
  {
    if (const auto *option = DynamicDowncast<HTMLOptionElement>(item))
    {
      return ApplyTextTransform(style, option->TextIndentedToRespectGroupLabel());
    }
    const auto *group = DynamicDowncast<HTMLOptGroupElement>(item);
    return group ? ApplyTextTransform(style, group->GroupLabelText()) : utf8_string {};
  }

  FontCascade ListBoxRowFont(HTMLElement &item, const css::ComputedStyle &style) noexcept
  {
    const auto &font = style.GetFontCascade();
    if (!Is<HTMLOptGroupElement>(item))
    {
      return font;
    }
    auto description = font.GetFontDescription();
    description.Selection.Weight = description.BolderWeight();
    FontCascade bolder(krys::move(description), font);
    bolder.Update(ShareRefPtr<FontSelector>(&item.NodeDocument().GetFontSelector()));
    return bolder;
  }

  LayoutUnit ListBoxRowHeight(const css::ComputedStyle &style) noexcept
  {
    return LayoutUnit(style.MetricsOfPrimaryFont().RoundedHeight() + ListBoxRowSpacing);
  }

  LayoutUnit ListBoxContentHeight(const HTMLSelectElement &select, const css::ComputedStyle &style) noexcept
  {
    return ListBoxRowHeight(style) * static_cast<int32>(select.ListItems().size())
           - LayoutUnit(ListBoxRowSpacing);
  }

  LayoutUnit ListBoxVisibleHeight(const HTMLSelectElement &select, const css::ComputedStyle &style) noexcept
  {
    auto rows = style.FieldSizing() == css::computed::FieldSizing::Content
                  ? static_cast<uint32>(select.ListItems().size())
                : select.Size() ? select.Size()
                                : ListBoxDefaultSize;
    return ListBoxRowHeight(style) * static_cast<int32>(rows) - LayoutUnit(ListBoxRowSpacing);
  }

  LayoutUnit ListBoxRowsWidth(const HTMLSelectElement &select, const css::ComputedStyle &style,
                              bool contained) noexcept
  {
    auto width = 0.f;
    if (!contained)
    {
      for (const auto &item : select.ListItems())
      {
        auto text = ListBoxRowText(*item, style);
        auto run = ConstructTextRun(text, style, ExpansionBehavior::AllowRightOnly());
        width = std::max(width, ListBoxRowFont(*item, style).Width(run));
      }
    }
    return LayoutUnit(2 * ListBoxRowInset + static_cast<int32>(std::ceil(width)));
  }
}
