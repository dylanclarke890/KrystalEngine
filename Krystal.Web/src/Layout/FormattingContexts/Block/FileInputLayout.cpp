#include "Krystal.Web/Layout/FormattingContexts/Block/FileInputLayout.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/TextRuns/StringTruncator.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::layout
{
  const HTMLInputElement *FileInputOf(const Element *element) noexcept
  {
    const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    const auto *input = htmlElement ? DynamicDowncast<HTMLInputElement>(*htmlElement) : nullptr;
    return input && input->IsFileUpload() ? input : nullptr;
  }

  const Element *FileInputButton(const HTMLInputElement &input) noexcept
  {
    const auto *root = input.UserAgentShadowRoot();
    return root ? DynamicDowncast<Element>(root->FirstChild()) : nullptr;
  }

  LayoutUnit FileInputTextStart(LayoutUnit buttonWidth) noexcept
  {
    constexpr auto afterButtonSpacing = 4;
    return LayoutUnit(RoundToInt(buttonWidth) + afterButtonSpacing);
  }

  LayoutUnit FileInputContentWidth(const HTMLInputElement &input, const css::ComputedStyle &style,
                                   LayoutUnit buttonWidth) noexcept
  {
    constexpr auto defaultCharacters = 34;
    const auto &font = style.GetFontCascade();
    auto widthOf = [&](utf8_stringview text)
    {
      return font.Width(RenderBlock::ConstructTextRun(text, style, ExpansionBehavior::AllowRightOnly()));
    };
    auto labelWidth = widthOf(RenderTheme::Singleton().FileListDefaultLabel(input.Multiple()));
    return LayoutUnit(static_cast<int32>(std::ceil(
      std::max(defaultCharacters * widthOf(u8"0"), labelWidth + FileInputTextStart(buttonWidth).ToFloat()))));
  }

  utf8_string FileInputText(const HTMLInputElement &input, const css::ComputedStyle &style,
                            LayoutUnit width) noexcept
  {
    const auto *files = input.Files();
    if (!files || width <= 0)
    {
      return {};
    }
    const auto &font = style.GetFontCascade();
    auto name = input.DisplayString();
    if (files->IsEmpty() || name.empty())
    {
      return RenderTheme::Singleton().FileListNameForWidth(files, font, width.ToInt(), input.Multiple());
    }
    return files->Length() == 1 ? StringTruncator::CenterTruncate(name, width.ToFloat(), font)
                                : StringTruncator::RightTruncate(name, width.ToFloat(), font);
  }

  LayoutUnit FileInputLineBaseline(const css::ComputedStyle &style) noexcept
  {
    const auto &metrics = style.MetricsOfPrimaryFont();
    auto ascent = metrics.RoundedAscent();
    auto height = ascent + metrics.RoundedDescent();
    return LayoutUnit(std::floor(ascent + (style.ComputedLineHeight() - height) / 2));
  }
}
