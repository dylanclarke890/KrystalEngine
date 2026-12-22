#include "Krystal.Web/Layout/FormattingContexts/Block/SliderLayout.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDataListElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLProgressElement.hpp"
#include "Krystal.Web/HTML/Forms/InputTypes/StepRange.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/ParserIdioms.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"

namespace krys::web::layout
{
  const HTMLInputElement *SliderOf(const Element *element) noexcept
  {
    const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    const auto *input = htmlElement ? DynamicDowncast<HTMLInputElement>(*htmlElement) : nullptr;
    return input && input->IsRangeControl() ? input : nullptr;
  }

  LayoutUnit SliderTrackLength(const css::ComputedStyle &style) noexcept
  {
    constexpr auto defaultTrackLength = 129;
    return LayoutUnit(defaultTrackLength * style.UsedZoom());
  }

  Maybe<LayoutUnit> SliderTicksHeight(const HTMLInputElement &slider,
                                      const css::ComputedStyle &style) noexcept
  {
    if (style.UsedAppearance() != css::computed::Appearance::SliderHorizontal || !slider.List())
    {
      return {};
    }
    // The track is centred, so the ticks above it need room above and below.
    auto &theme = RenderTheme::Singleton();
    auto offsetFromCenter = theme.SliderTickOffsetFromTrackCenter();
    LayoutUnit height(offsetFromCenter < 0 ? -2 * offsetFromCenter
                                           : 2 * (offsetFromCenter + theme.SliderTickSize().Height()));
    return LayoutUnit(height.ToFloat() * style.UsedZoom());
  }

  double SliderThumbFraction(const HTMLInputElement &slider) noexcept
  {
    const html::StepRange stepRange(slider.CreateStepRange(html::AnyStepHandling::Reject));
    const Decimal value = html::ParseToDecimalForNumberType(slider.Value(), stepRange.DefaultValue());
    return stepRange.ProportionFromValue(stepRange.ClampValue(value)).ToDouble();
  }

  const HTMLProgressElement *ThemedProgressBarOf(const Element *element,
                                                 const css::ComputedStyle &style) noexcept
  {
    const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    const auto *progress = htmlElement ? DynamicDowncast<HTMLProgressElement>(*htmlElement) : nullptr;
    return progress && css::computed::IsNativeAppearance(style.UsedAppearance()) ? progress : nullptr;
  }
}
