#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"

#include <algorithm>
#include <utility>

namespace krys::web::layout
{
  namespace
  {
    void AppendFragmentIndent(StringBuilder &builder, uint32 depth) noexcept
    {
      for (uint32 i = 0; i < depth; ++i)
      {
        builder.Append(u8"  ");
      }
    }

    void AppendFragmentRect(StringBuilder &builder, const LayoutRect &rect) noexcept
    {
      builder.Append(u8" at (");
      builder.Append(rect.X().ToFloat());
      builder.Append(u8",");
      builder.Append(rect.Y().ToFloat());
      builder.Append(u8") size ");
      builder.Append(rect.Width().ToFloat());
      builder.Append(u8"x");
      builder.Append(rect.Height().ToFloat());
      builder.Append(u8"\n");
    }

    void AppendBoxName(StringBuilder &builder, const Box *box, const BoxTree &tree) noexcept
    {
      if (auto *element = box ? tree.GeneratingElement(*box) : nullptr)
      {
        builder.Append(element->LocalName());
        if (auto id = element->Id(); !id.empty())
        {
          builder.Append(u8"#");
          builder.Append(id);
        }
        if (box->IsListMarkerBox())
        {
          builder.Append(u8"::marker");
        }
      }
      else if (box && box->IsAnonymous())
      {
        builder.Append(u8"(anonymous)");
      }
      else
      {
        builder.Append(u8"(initial containing block)");
      }
    }

    void AppendFragmentDump(StringBuilder &builder, const BoxFragment &fragment, const BoxTree &tree,
                            uint32 depth) noexcept
    {
      AppendFragmentIndent(builder, depth);
      AppendBoxName(builder, fragment.GeneratingBox.get(), tree);
      AppendFragmentRect(builder, fragment.BorderBoxRect);
      for (const auto &line : fragment.Lines)
      {
        AppendFragmentIndent(builder, depth + 1);
        builder.Append(u8"line");
        AppendFragmentRect(builder, line.LineBoxRect);
        for (const auto &item : line.Items)
        {
          AppendFragmentIndent(builder, depth + 2);
          if (auto *text = DynamicDowncast<InlineTextBox>(*item.GeneratingBox))
          {
            builder.Append(u8"\"");
            builder.Append(
              utf8_stringview(text->Content()).substr(item.TextStart, item.TextEnd - item.TextStart));
            builder.Append(u8"\"");
          }
          else
          {
            AppendBoxName(builder, item.GeneratingBox.get(), tree);
          }
          AppendFragmentRect(builder, item.Rect);
        }
      }
      for (const auto &child : fragment.Children)
      {
        AppendFragmentDump(builder, child, tree, depth + 1);
      }
    }
  }

  BoxFragment::SharedRareData::SharedRareData() noexcept = default;

  BoxFragment::SharedRareData::SharedRareData(const RareBoxFragmentData &value) noexcept : Value(value)
  {
  }

  BoxFragment::SharedRareData::~SharedRareData() noexcept = default;

  const RareBoxFragmentData &BoxFragment::NoRareData() noexcept
  {
    static const RareBoxFragmentData none;
    return none;
  }

  RareBoxFragmentData &BoxFragment::EnsureRareData() noexcept
  {
    if (!_rareData)
    {
      _rareData = CreateRefPtr<SharedRareData>();
    }
    else if (!_rareData->HasOneRef())
    {
      _rareData = CreateRefPtr<SharedRareData>(std::as_const(_rareData->Value));
    }
    return _rareData->Value;
  }

  void LineFragment::MoveBy(LayoutSize offset) noexcept
  {
    LineBoxRect.Move(offset);
    ContentTop += offset.Height();
    ContentBottom += offset.Height();
    RootInlineBoxRect.Move(offset);
    ScrollableOverflow.Move(offset);
    if (EllipsisRect)
    {
      EllipsisRect->Move(offset);
    }
    for (auto &item : Items)
    {
      item.Rect.Move(offset);
      item.InkOverflow.Move(offset);
      item.TextLeft += offset.Width().ToFloat();
      item.TextTop += offset.Height().ToFloat();
      item.LineLeft += offset.Width().ToFloat();
      item.LineRight += offset.Width().ToFloat();
    }
  }

  const css::ComputedStyle &InlineFragment::Style() const noexcept
  {
    return IsOnFirstLine ? GeneratingBox->FirstLineStyle() : GeneratingBox->Style();
  }

  utf8_stringview InlineFragment::RenderedText() const noexcept
  {
    if (!_ownText.empty())
    {
      return {_ownText.data(), _ownText.size()};
    }
    if (!_contentLength)
    {
      return {};
    }
    const auto content = utf8_stringview {Downcast<InlineTextBox>(*GeneratingBox).Content()};
    return content.substr(std::min<size_t>(_contentStart, content.size()), _contentLength);
  }

  void InlineFragment::ShowText(utf8_stringview text) noexcept
  {
    ShowContent(0, 0);
    _ownText.reserve(text.size());
    for (const auto character : text)
    {
      _ownText.push_back(character);
    }
  }

  TextRun InlineFragment::Run() const noexcept
  {
    const auto &textBox = Downcast<InlineTextBox>(*GeneratingBox);
    const auto &style = Style();
    return {.Text = textBox.IsCombined() ? utf8_stringview {textBox.Content()} : RenderedText(),
            .Direction = Direction,
            .XPos = TextLogicalLeft,
            .Expansion = Expansion,
            .ExpansionBehavior = ExpansionBehavior,
            .TabSize = css::UsedTabSize(style.TabSize(),
                                        css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()),
                                        style.UsedZoomForLength()),
            .CharacterScanForCodePath = !textBox.CanUseSimpleFontCodePath()};
  }

  TextRun InlineFragment::ShapedRun() const noexcept
  {
    if (!Shaped)
    {
      return Run();
    }
    return {.Text = utf8_stringview {Shaped->Text}, .Direction = Direction, .CharacterScanForCodePath = true};
  }

  utf8_string DumpFragmentTree(const BoxFragment &fragment, const BoxTree &tree) noexcept
  {
    StringBuilder builder;
    AppendFragmentDump(builder, fragment, tree, 0);
    return krys::move(builder).ToString();
  }
}
