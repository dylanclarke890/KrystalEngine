#include "Krystal.Web/Painting/FormControls/ListBoxPainter.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/UnicodeBidi.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include <algorithm>

namespace krys::web::painting
{
  namespace
  {
    KRYS_NODISCARD bool IsListBoxRowSelected(const HTMLElement &item) noexcept
    {
      const auto *option = DynamicDowncast<HTMLOptionElement>(item);
      return option && option->Selected();
    }

    /// @brief How far along a row @p rowWidth wide its text starts, @p textWidth wide, in @p itemStyle.
    KRYS_NODISCARD LayoutUnit ListBoxTextOffset(const css::ComputedStyle &itemStyle, LayoutUnit rowWidth,
                                                LayoutUnit textWidth) noexcept
    {
      using css::computed::TextAlign;
      auto alignment = itemStyle.TextAlign();
      if (alignment == TextAlign::Center || alignment == TextAlign::WebKitCenter)
      {
        return (rowWidth - textWidth) / 2;
      }
      auto isLtr = itemStyle.GetWritingMode().IsBidiLTR();
      auto isRight = alignment == TextAlign::Right || alignment == TextAlign::WebKitRight
                     || (alignment == TextAlign::End && isLtr)
                     || ((alignment == TextAlign::Start || alignment == TextAlign::Justify) && !isLtr);
      return isRight ? rowWidth - textWidth - LayoutUnit(layout::ListBoxRowInset)
                     : LayoutUnit(layout::ListBoxRowInset);
    }
  }

  ListBoxPainter::ListBoxPainter(GraphicsContext &context, const HTMLSelectElement &select,
                                 const css::ComputedStyle &style, const LayoutRect &contentBox,
                                 const LayoutRect &paddingBox, LayoutUnit scrolled) noexcept
      : _context(context), _select(select), _style(style), _contentBox(contentBox), _paddingBox(paddingBox),
        _scrolled(scrolled)
  {
  }

  void ListBoxPainter::PaintBackgrounds() const noexcept
  {
    const auto &theme = RenderTheme::Singleton();
    auto options = _select.NodeDocument().StyleColorOptions(&_style);
    ForEachVisibleRow(
      [&](int32 index)
      {
        auto &item = *_select.ListItems()[static_cast<size_t>(index)];
        const auto *itemStyle = item.ComputedStyle();
        if (!itemStyle || css::used::Visibility(*itemStyle) == css::computed::Visibility::Hidden)
        {
          return;
        }
        auto colour = !IsListBoxRowSelected(item)
                        ? itemStyle->ColorResolvingCurrentColor(css::PropertyId::BackgroundColor)
                      : IsActive() ? theme.ActiveListBoxSelectionBackgroundColor(options)
                                   : theme.InactiveListBoxSelectionBackgroundColor(options);
        _context.FillRect(RectF(SnappedRectI(RowRect(index))), colour);
      });
  }

  void ListBoxPainter::PaintText() const noexcept
  {
    const auto &theme = RenderTheme::Singleton();
    auto options = _select.NodeDocument().StyleColorOptions(&_style);
    ForEachVisibleRow(
      [&](int32 index)
      {
        auto &item = *_select.ListItems()[static_cast<size_t>(index)];
        const auto *itemStyle = item.ComputedStyle();
        auto text = layout::ListBoxRowText(item, _style);
        if (!itemStyle || text.empty()
            || css::used::Visibility(*itemStyle) == css::computed::Visibility::Hidden)
        {
          return;
        }
        auto colour = itemStyle->ColorResolvingCurrentColor(css::PropertyId::Color);
        if (IsListBoxRowSelected(item))
        {
          if (IsActive())
          {
            colour = theme.ActiveListBoxSelectionForegroundColor(options);
          }
          // A disabled option keeps its own.
          else if (!item.IsDisabledFormControl() && !_select.IsDisabledFormControl())
          {
            colour = theme.InactiveListBoxSelectionForegroundColor(options);
          }
        }
        auto font = layout::ListBoxRowFont(item, _style);
        auto run = TextRun {.Text = text,
                            .Direction = itemStyle->GetWritingMode().BidiDirection(),
                            .DirectionalOverride = IsOverride(itemStyle->UnicodeBidi()),
                            .ExpansionBehavior = ExpansionBehavior::AllowRightOnly()};
        auto origin = RowRect(index).Location();
        origin.Move(ListBoxTextOffset(*itemStyle, _contentBox.Width(), LayoutUnit(font.Width(run))),
                    LayoutUnit(font.MetricsOfPrimaryFont().RoundedAscent()));
        GraphicsContextStateSaver stateSaver(_context);
        _context.SetFillColor(colour);
        _context.DrawBidiText(font, run, PointF(RoundedPointI(origin)));
      });
  }

  Maybe<LayoutRect> ListBoxPainter::FocusedRow() const noexcept
  {
    if (!_select.AllowsNonContiguousSelection())
    {
      return {};
    }
    auto index = _select.ActiveSelectionEndListIndex();
    if (index < 0)
    {
      const auto &items = _select.ListItems();
      auto it =
        std::ranges::find_if(items, [](const auto &item)
                             { return Is<HTMLOptionElement>(*item) && !item->IsDisabledFormControl(); });
      if (it == items.end())
      {
        return {};
      }
      index = static_cast<int32>(it - items.begin());
    }
    return LayoutRect(SnappedRectI(RowRect(index)));
  }

  LayoutRect ListBoxPainter::RowRect(int32 index) const noexcept
  {
    auto height = layout::ListBoxRowHeight(_style);
    return {_contentBox.X(), _contentBox.Y() + height * index - _scrolled, _contentBox.Width(), height};
  }

  bool ListBoxPainter::IsActive() const noexcept
  {
    auto &document = _select.NodeDocument();
    return document.Selection().IsFocusedAndActive() && document.FocusedElement() == &_select;
  }

  template <typename TFunc>
  void ListBoxPainter::ForEachVisibleRow(TFunc &&paint) const noexcept
  {
    auto height = layout::ListBoxRowHeight(_style);
    auto top = _scrolled - (_contentBox.Y() - _paddingBox.Y());
    auto first = std::max(0, (top / height).Floor());
    auto end = std::min(static_cast<int32>(_select.ListItems().size()),
                        ((top + _paddingBox.Height()) / height).Floor() + 1);
    for (auto index = first; index < end; ++index)
    {
      paint(index);
    }
  }
}
