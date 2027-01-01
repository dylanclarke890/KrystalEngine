#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
#include "Krystal.Web/BoxLayout/Inline/Text/ConstructTextRun.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/Overflow.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include <cmath>

namespace krys::web::layout
{
  namespace
  {
    /// @brief The width of @p style's font's average character, or of `0` where it doesn't say.
    KRYS_NODISCARD float TextControlAverageCharacterWidth(const css::ComputedStyle &style) noexcept
    {
      const auto &font = style.GetFontCascade();
      auto width = 0.f;
      if (font.FastAverageCharWidthIfAvailable(width))
      {
        return width;
      }
      return font.Width(ConstructTextRun(u8"0", style, ExpansionBehavior::AllowRightOnly()));
    }
  }

  const HTMLTextFormControlElement *TextControlOf(const Element *element) noexcept
  {
    auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    if (!htmlElement)
    {
      return nullptr;
    }
    if (auto *input = DynamicDowncast<HTMLInputElement>(*htmlElement))
    {
      return input->IsTextField() ? input : nullptr;
    }
    return DynamicDowncast<HTMLTextAreaElement>(*htmlElement);
  }

  bool IsSingleLineTextControl(const HTMLTextFormControlElement &control) noexcept
  {
    return Is<HTMLInputElement>(control);
  }

  LayoutUnit TextControlContentWidth(const HTMLTextFormControlElement &control,
                                     const css::ComputedStyle &style, LayoutUnit caretWidth) noexcept
  {
    auto characterWidth = TextControlAverageCharacterWidth(style);
    auto width = 0_lu;
    if (auto *textArea = DynamicDowncast<HTMLTextAreaElement>(control))
    {
      auto textWidth = std::ceil(characterWidth * static_cast<float>(textArea->Cols()));
      // It makes room for the scrollbar its lines may need, whether or not that shows.
      auto overflow = style.GetWritingMode().IsHorizontal() ? style.OverflowY() : style.OverflowX();
      if (overflow == css::computed::Overflow::Scroll || overflow == css::computed::Overflow::Auto)
      {
        textWidth += static_cast<float>(ScrollbarTheme::Theme().ScrollbarThickness(
          css::ToPlatform<css::computed::ScrollbarWidth> {}(style.ScrollbarWidth()),
          OverlayScrollbarSizeRelevancy::IgnoreOverlayScrollbarSize));
      }
      width = LayoutUnit(textWidth);
    }
    else
    {
      const auto &input = Downcast<HTMLInputElement>(control);
      auto characters = int32 {0};
      auto includesDecoration = input.SizeShouldIncludeDecoration(characters);
      if (characters <= 0)
      {
        characters = 20;
      }
      width = LayoutUnit::FromFloatCeil(characterWidth * static_cast<float>(characters));
      // The last character may be as wide as the font's widest.
      const auto &font = style.GetFontCascade();
      auto widestCharacter =
        font.HasValidAverageCharWidth() ? std::round(font.PrimaryFont()->MaxCharWidth()) : 0.f;
      if (widestCharacter > 0.f)
      {
        width += widestCharacter - characterWidth;
      }
      if (includesDecoration)
      {
        width += input.DecorationWidth(width.ToFloat());
      }
      width += caretWidth;
    }
    return LayoutUnit(
      RenderTheme::Singleton().AdjustedMaximumLogicalWidthForControl(style, control, width.ToFloat()));
  }

  int32 TextControlLineCount(const HTMLTextFormControlElement &control) noexcept
  {
    auto *textArea = DynamicDowncast<HTMLTextAreaElement>(control);
    return textArea ? static_cast<int32>(textArea->Rows()) : 1;
  }
}
