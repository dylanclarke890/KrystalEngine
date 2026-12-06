/*
 * Copyright (C) 2005-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2014 Google Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include "Krystal.Colour/ColourBlending.hpp"
#include "Krystal.Colour/ColourLuminance.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ContrastColorResolver.hpp"
#include "Krystal.Web/Css/Modules/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/Css/Modules/Selectors/UserAgentParts.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Graphics/Controls/ButtonPart.hpp"
#include "Krystal.Web/Graphics/Controls/ColorWellPart.hpp"
#include "Krystal.Web/Graphics/Controls/InnerSpinButtonPart.hpp"
#include "Krystal.Web/Graphics/Controls/MenuListButtonPart.hpp"
#include "Krystal.Web/Graphics/Controls/MenuListPart.hpp"
#include "Krystal.Web/Graphics/Controls/MeterPart.hpp"
#include "Krystal.Web/Graphics/Controls/ProgressBarPart.hpp"
#include "Krystal.Web/Graphics/Controls/SearchFieldCancelButtonPart.hpp"
#include "Krystal.Web/Graphics/Controls/SearchFieldPart.hpp"
#include "Krystal.Web/Graphics/Controls/SliderThumbPart.hpp"
#include "Krystal.Web/Graphics/Controls/SliderTrackPart.hpp"
#include "Krystal.Web/Graphics/Controls/TextAreaPart.hpp"
#include "Krystal.Web/Graphics/Controls/TextFieldPart.hpp"
#include "Krystal.Web/Graphics/Controls/ToggleButtonPart.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/TextRuns/StringTruncator.hpp"
#include "Krystal.Web/Html/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLDataListElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLFormControlElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLMeterElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLProgressElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/Html/Forms/ShadowControlParts/SliderThumbElement.hpp"
#include "Krystal.Web/Html/Forms/ShadowControlParts/SpinButtonElement.hpp"
#include "Krystal.Web/Html/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Platform/LocalizedStrings.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderMeter.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderProgress.hpp"
#include "Krystal.Web/Rendering/Painting/BorderShape.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderLayerModelObject.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include <cmath>

namespace krys::web
{
  using css::ValueId;

  RenderTheme::RenderTheme() noexcept = default;

  RenderTheme::~RenderTheme() noexcept = default;

  css::computed::Appearance
    RenderTheme::AdjustAppearanceForElement(RenderStyle &style, const RenderStyle &parentStyle,
                                            const web::Element *element,
                                            css::computed::Appearance autoAppearance) noexcept
  {
    if (!element)
    {
      style.SetUsedAppearance(css::computed::Appearance::None);
      return css::computed::Appearance::None;
    }

    // Each user agent part for input type='color' controls
    // should use Appearance::None if their parent is
    // using primitive appearance.

    if ((autoAppearance == css::computed::Appearance::ColorWellSwatch
         || autoAppearance == css::computed::Appearance::ColorWellSwatchOverlay
         || autoAppearance == css::computed::Appearance::ColorWellSwatchWrapper)
        && (parentStyle.UsedAppearance() == css::computed::Appearance::None))
    {
      style.SetUsedAppearance(css::computed::Appearance::None);
      return css::computed::Appearance::None;
    }

    auto appearance = style.UsedAppearance();
    if (appearance == autoAppearance)
    {
      return appearance;
    }

    // Everything but a drop-down box's select and its picker renders as for 'auto'.
    // https://drafts.csswg.org/css-ui-4/#appearance-switching
    if (appearance == css::computed::Appearance::BaseSelect)
    {
      auto *select = DynamicDowncast<HTMLSelectElement>(*element);
      if ((select && select->UsesMenuList())
          || (element->IsInUserAgentShadowTree()
              && element->UserAgentPart() == css::user_agent_parts::InternalSelectPicker()))
      {
        return appearance;
      }
      style.SetUsedAppearance(autoAppearance);
      return autoAppearance;
    }

    // Aliases of 'auto'.
    // https://drafts.csswg.org/css-ui-4/#typedef-appearance-compat-auto
    if (appearance == css::computed::Appearance::Auto || appearance == css::computed::Appearance::SearchField
        || appearance == css::computed::Appearance::TextArea
        || appearance == css::computed::Appearance::Checkbox || appearance == css::computed::Appearance::Radio
        || appearance == css::computed::Appearance::Listbox || appearance == css::computed::Appearance::Meter
        || appearance == css::computed::Appearance::ProgressBar
        || appearance == css::computed::Appearance::SquareButton
        || appearance == css::computed::Appearance::PushButton
        || appearance == css::computed::Appearance::SliderHorizontal
        || appearance == css::computed::Appearance::Menulist)
    {
      style.SetUsedAppearance(autoAppearance);
      return autoAppearance;
    }

    // The following keywords should work well for some element types
    // even if their default appearances are different from the keywords.
    if (appearance == css::computed::Appearance::Button)
    {
      if (autoAppearance == css::computed::Appearance::PushButton
          || autoAppearance == css::computed::Appearance::SquareButton)
      {
        return appearance;
      }
      style.SetUsedAppearance(autoAppearance);
      return autoAppearance;
    }

    if (appearance == css::computed::Appearance::MenulistButton)
    {
      if (autoAppearance == css::computed::Appearance::Menulist)
      {
        return appearance;
      }
      style.SetUsedAppearance(autoAppearance);
      return autoAppearance;
    }

    auto *inputElement = DynamicDowncast<web::HTMLInputElement>(element);

    if (appearance == css::computed::Appearance::TextField)
    {
      if (inputElement && inputElement->IsSearchField())
      {
        return appearance;
      }
      style.SetUsedAppearance(autoAppearance);
      return autoAppearance;
    }

    if (appearance == css::computed::Appearance::SliderVertical)
    {
      if (inputElement && inputElement->IsRangeControl())
      {
        return appearance;
      }
      style.SetUsedAppearance(autoAppearance);
      return autoAppearance;
    }

    return appearance;
  }

  bool RenderTheme::HasAppearanceForElementTypeFromUAStyle(const web::Element &element) noexcept
  {
    // NOTE: This is just a legacy hard-coded list of elements that have some appearance value in html.css
    // FIXME: Remove when devolvable widgets are universally enabled.
    if (element.IsInUserAgentShadowTree()
        && element.UserAgentPart() == css::user_agent_parts::WebkitListButton())
    {
      return true;
    }
    if (!Is<web::HTMLElement>(element))
    {
      return false;
    }
    switch (element.TagQualifiedName().TagName())
    {
      case TagName::input:
      case TagName::textarea:
      case TagName::button:
      case TagName::progress:
      case TagName::select:
      case TagName::meter:    return true;
      default:                return false;
    }
  }

  void RenderTheme::AdjustStyle(RenderStyle &style, const RenderStyle &parentStyle,
                                const web::Element *element) noexcept
  {
    auto autoAppearance = AutoAppearanceForElement(style, element);
    auto appearance = AdjustAppearanceForElement(style, parentStyle, element, autoAppearance);
    if (appearance == css::computed::Appearance::None || appearance == css::computed::Appearance::Base
        || appearance == css::computed::Appearance::BaseSelect)
    {
      return;
    }

    // Force inline and table display styles to be inline-block (except for table- which is block)
    auto display = style.Display();
    if (display == css::computed::Display::Inline || display == css::computed::Display::InlineTable
        || display == css::computed::Display::TableRowGroup
        || display == css::computed::Display::TableHeaderGroup
        || display == css::computed::Display::TableFooterGroup || display == css::computed::Display::TableRow
        || display == css::computed::Display::TableColumnGroup
        || display == css::computed::Display::TableColumn || display == css::computed::Display::TableCell
        || display == css::computed::Display::TableCaption)
    {
      style.SetEffectiveDisplay(css::computed::Display::InlineBlock);
    }
    else if (display == css::computed::Display::ListItem || display == css::computed::Display::Table)
    {
      style.SetEffectiveDisplay(css::computed::Display::Block);
    }

    bool hasAppearanceFromUAStyle = element && HasAppearanceForElementTypeFromUAStyle(*element);
    bool widgetHasNativeAppearanceDisabled = hasAppearanceFromUAStyle && IsControlStyled(style);

    if (widgetHasNativeAppearanceDisabled)
    {
      switch (appearance)
      {
        case css::computed::Appearance::Menulist:
          appearance = css::computed::Appearance::MenulistButton;
          break;
        default: appearance = css::computed::Appearance::None; break;
      }

      style.SetUsedAppearance(appearance);
    }

    if (appearance == css::computed::Appearance::SearchField
        && SearchFieldShouldAppearAsTextField(style, element->NodeDocument().GetSettings()))
    {
      appearance = css::computed::Appearance::TextField;
      style.SetUsedAppearance(appearance);
    }

    if (!hasAppearanceFromUAStyle && autoAppearance == css::computed::Appearance::None
        && !style.BorderAndBackgroundEqual(RenderStyle::DefaultStyleSingleton()))
    {
      style.SetUsedAppearance(css::computed::Appearance::None);
    }

    if (!style.HasUsedAppearance())
    {
      return;
    }

    if (!SupportsBoxShadow(style))
    {
      style.SetBoxShadow(css::keywords::None {});
    }

    switch (appearance)
    {
      case css::computed::Appearance::Checkbox:        return AdjustCheckboxStyle(style, element);
      case css::computed::Appearance::Radio:           return AdjustRadioStyle(style, element);
      case css::computed::Appearance::ColorWell:       return AdjustColorWellStyle(style, element);
      case css::computed::Appearance::ColorWellSwatch: return AdjustColorWellSwatchStyle(style, element);
      case css::computed::Appearance::ColorWellSwatchOverlay:
        return AdjustColorWellSwatchOverlayStyle(style, element);
      case css::computed::Appearance::ColorWellSwatchWrapper:
        return AdjustColorWellSwatchWrapperStyle(style, element);
      case css::computed::Appearance::PushButton:
      case css::computed::Appearance::SquareButton:
      case css::computed::Appearance::DefaultButton:
      case css::computed::Appearance::Button:                return AdjustButtonStyle(style, element);
      case css::computed::Appearance::InnerSpinButton:       return AdjustInnerSpinButtonStyle(style, element);
      case css::computed::Appearance::TextField:             return AdjustTextFieldStyle(style, element);
      case css::computed::Appearance::TextArea:              return AdjustTextAreaStyle(style, element);
      case css::computed::Appearance::Menulist:              return AdjustMenuListStyle(style, element);
      case css::computed::Appearance::MenulistButton:        return AdjustMenuListButtonStyle(style, element);
      case css::computed::Appearance::SliderHorizontal:
      case css::computed::Appearance::SliderVertical:        return AdjustSliderTrackStyle(style, element);
      case css::computed::Appearance::SliderThumbHorizontal:
      case css::computed::Appearance::SliderThumbVertical:   return AdjustSliderThumbStyle(style, element);
      case css::computed::Appearance::SearchField:           return AdjustSearchFieldStyle(style, element);
      case css::computed::Appearance::SearchFieldCancelButton:
        return AdjustSearchFieldCancelButtonStyle(style, element);
      case css::computed::Appearance::SearchFieldDecoration:
        return AdjustSearchFieldDecorationPartStyle(style, element);
      case css::computed::Appearance::SearchFieldResultsDecoration:
        return AdjustSearchFieldResultsDecorationPartStyle(style, element);
      case css::computed::Appearance::SearchFieldResultsButton:
        return AdjustSearchFieldResultsButtonStyle(style, element);
      case css::computed::Appearance::ProgressBar: return AdjustProgressBarStyle(style, element);
      case css::computed::Appearance::Meter:       return AdjustMeterStyle(style, element);
      case css::computed::Appearance::ListButton:  return AdjustListButtonStyle(style, element);
      default:                                     break;
    }
  }

  css::computed::Appearance RenderTheme::AutoAppearanceForElement(RenderStyle &style,
                                                                  const web::Element *elementPtr) noexcept
  {
    if (!elementPtr)
    {
      return css::computed::Appearance::None;
    }

    const auto &element = *elementPtr;

    if (const auto *input = DynamicDowncast<web::HTMLInputElement>(element))
    {
      if (input->IsTextButton())
      {
        return css::computed::Appearance::Button;
      }

      if (input->IsCheckbox())
      {
        return css::computed::Appearance::Checkbox;
      }

      if (input->IsRadioButton())
      {
        return css::computed::Appearance::Radio;
      }

      if (input->IsSearchField())
      {
        return css::computed::Appearance::SearchField;
      }

      if (input->IsDateField() || input->IsDateTimeLocalField() || input->IsMonthField()
          || input->IsTimeField() || input->IsWeekField())
      {
        return css::computed::Appearance::TextField;
      }

      if (input->IsColorControl())
      {
        return css::computed::Appearance::ColorWell;
      }

      if (input->IsRangeControl())
      {
        return style.GetWritingMode().IsHorizontal() ? css::computed::Appearance::SliderHorizontal
                                                     : css::computed::Appearance::SliderVertical;
      }

      if (input->IsTextField())
      {
        return css::computed::Appearance::TextField;
      }

      // <input type=hidden|image|file>
      return css::computed::Appearance::None;
    }

    if (Is<HTMLButtonElement>(element))
    {
      return css::computed::Appearance::Button;
    }

    if (const auto *select = DynamicDowncast<HTMLSelectElement>(element))
    {
      return select->UsesMenuList() ? css::computed::Appearance::Menulist
                                    : css::computed::Appearance::Listbox;
    }

    if (Is<HTMLTextAreaElement>(element))
    {
      return css::computed::Appearance::TextArea;
    }

    if (Is<HTMLMeterElement>(element))
    {
      return css::computed::Appearance::Meter;
    }

    if (Is<HTMLProgressElement>(element))
    {
      return css::computed::Appearance::ProgressBar;
    }

    if (element.IsInUserAgentShadowTree())
    {
      const auto &part = element.UserAgentPart();

      if (part == css::user_agent_parts::WebkitListButton())
      {
        return css::computed::Appearance::ListButton;
      }

      // FIXME: The colour swatch parts, with colour inputs (G14d4).

      if (part == css::user_agent_parts::WebkitSearchCancelButton())
      {
        return css::computed::Appearance::SearchFieldCancelButton;
      }

      if (const auto *button = DynamicDowncast<html::SearchFieldResultsButtonElement>(element))
      {
        if (!button->CanAdjustStyleForAppearance())
        {
          return css::computed::Appearance::None;
        }

        if (part == css::user_agent_parts::WebkitSearchDecoration())
        {
          return css::computed::Appearance::SearchFieldDecoration;
        }

        if (part == css::user_agent_parts::WebkitSearchResultsDecoration())
        {
          return css::computed::Appearance::SearchFieldResultsDecoration;
        }

        if (part == css::user_agent_parts::WebkitSearchResultsButton())
        {
          return css::computed::Appearance::SearchFieldResultsButton;
        }
      }

      if (part == css::user_agent_parts::WebkitSliderThumb())
      {
        return css::computed::Appearance::SliderThumbHorizontal;
      }

      if (part == css::user_agent_parts::WebkitInnerSpinButton())
      {
        return css::computed::Appearance::InnerSpinButton;
      }
    }

    return css::computed::Appearance::None;
  }

  namespace
  {
    void UpdateMeterPartForRenderer(MeterPart &meterPart, const RenderMeter &renderMeter) noexcept
    {
      auto &element = *renderMeter.MeterElement();
      MeterPart::GaugeRegion gaugeRegion {};

      switch (element.GetGaugeRegion())
      {
        case HTMLMeterElement::GaugeRegion::Optimum: gaugeRegion = MeterPart::GaugeRegion::Optimum; break;
        case HTMLMeterElement::GaugeRegion::Suboptimal:
          gaugeRegion = MeterPart::GaugeRegion::Suboptimal;
          break;
        case HTMLMeterElement::GaugeRegion::EvenLessGood:
          gaugeRegion = MeterPart::GaugeRegion::EvenLessGood;
          break;
      }

      meterPart.SetGaugeRegion(gaugeRegion);
      meterPart.SetValue(element.Value());
      meterPart.SetMinimum(element.Min());
      meterPart.SetMaximum(element.Max());
    }

    void UpdateProgressBarPartForRenderer(ProgressBarPart &progressBarPart,
                                          const RenderProgress &renderProgress) noexcept
    {
      progressBarPart.SetPosition(renderProgress.Position());
      progressBarPart.SetAnimationStartTime(renderProgress.AnimationStartTime());
    }

    void UpdateSliderTrackPartForRenderer(SliderTrackPart &sliderTrackPart,
                                          const RenderElement &renderer) noexcept
    {
      auto &input = Downcast<web::HTMLInputElement>(*renderer.GetElement());
      krys_debug_assert(input.IsRangeControl());

      SizeI thumbSize;
      if (auto *thumbRenderer = input.SliderThumbElement()->Renderer())
      {
        const auto &thumbStyle = thumbRenderer->Style();

        auto fixedWidth = thumbStyle.Width().TryFixed();
        auto fixedHeight = thumbStyle.Height().TryFixed();
        auto thumbWidth =
          fixedWidth ? static_cast<int32>(fixedWidth->ResolveZoom(thumbStyle.UsedZoomForLength())) : 0;
        auto thumbHeight =
          fixedHeight ? static_cast<int32>(fixedHeight->ResolveZoom(thumbStyle.UsedZoomForLength())) : 0;

        thumbSize = {thumbWidth, thumbHeight};
      }

      RectI trackBounds;
      if (auto *trackRenderer = input.SliderTrackElement()->Renderer())
      {
        trackBounds = trackRenderer->AbsoluteBoundingBoxRectIgnoringTransforms();

        // We can ignoring transforms because transform is handled by the graphics context.
        auto sliderBounds = renderer.AbsoluteBoundingBoxRectIgnoringTransforms();

        // Make position relative to the transformed ancestor element.
        trackBounds.MoveBy(-sliderBounds.Location());
      }

      double minimum = input.Minimum();
      double maximum = input.Maximum();
      double thumbPosition = 0;
      if (maximum > minimum)
      {
        thumbPosition = (input.ValueAsNumber() - minimum) / (maximum - minimum);
      }

      List<double> tickRatios;
      if (auto dataList = input.List())
      {
        for (auto &option : dataList->Suggestions())
        {
          if (auto optionValue = input.ListOptionValueAsDouble(*option))
          {
            tickRatios.push_back((*optionValue - minimum) / (maximum - minimum));
          }
        }
      }

      sliderTrackPart.SetThumbSize(thumbSize);
      sliderTrackPart.SetTrackBounds(trackBounds);
      sliderTrackPart.SetThumbPosition(thumbPosition);
      sliderTrackPart.SetTickRatios(krys::move(tickRatios));
    }
  }

  RefPtr<ControlPart> RenderTheme::CreateControlPart(const RenderElement &renderer) noexcept
  {
    auto appearance = renderer.Style().UsedAppearance();

    switch (appearance)
    {
      case css::computed::Appearance::None:
      case css::computed::Appearance::Auto:
      case css::computed::Appearance::Base:
      case css::computed::Appearance::BaseSelect:                   break;

      case css::computed::Appearance::Checkbox:
      case css::computed::Appearance::Radio:                        return ToggleButtonPart::Create(appearance);

      case css::computed::Appearance::PushButton:
      case css::computed::Appearance::SquareButton:
      case css::computed::Appearance::Button:
      case css::computed::Appearance::DefaultButton:                return ButtonPart::Create(appearance);

      case css::computed::Appearance::Menulist:                     return MenuListPart::Create();

      case css::computed::Appearance::MenulistButton:               return MenuListButtonPart::Create();

      case css::computed::Appearance::Meter:                        return MeterPart::Create();

      case css::computed::Appearance::ProgressBar:                  return ProgressBarPart::Create();

      case css::computed::Appearance::SliderHorizontal:
      case css::computed::Appearance::SliderVertical:               return SliderTrackPart::Create(appearance);

      case css::computed::Appearance::SearchField:                  return SearchFieldPart::Create();

      case css::computed::Appearance::Listbox:
      case css::computed::Appearance::TextArea:                     return TextAreaPart::Create(appearance);

      case css::computed::Appearance::TextField:                    return TextFieldPart::Create();

      case css::computed::Appearance::ColorWellSwatch:
      case css::computed::Appearance::ColorWellSwatchOverlay:
      case css::computed::Appearance::ColorWellSwatchWrapper:       break;

      case css::computed::Appearance::ColorWell:                    return ColorWellPart::Create();

      case css::computed::Appearance::InnerSpinButton:              return InnerSpinButtonPart::Create();

      // NOLINTNEXTLINE(bugprone-branch-clone): kept with their own appearances.
      // NOLINTNEXTLINE(bugprone-branch-clone): kept with their own appearances.
      // NOLINTNEXTLINE(bugprone-branch-clone): kept with their own appearances.
      case css::computed::Appearance::ListButton:                   break;

      case css::computed::Appearance::SearchFieldDecoration:        break;

      case css::computed::Appearance::SearchFieldResultsDecoration:
      case css::computed::Appearance::SearchFieldResultsButton:     break;

      case css::computed::Appearance::SearchFieldCancelButton:      return SearchFieldCancelButtonPart::Create();

      case css::computed::Appearance::SliderThumbHorizontal:
      case css::computed::Appearance::SliderThumbVertical:          return SliderThumbPart::Create(appearance);

      case css::computed::Appearance::Switch:
      case css::computed::Appearance::SwitchThumb:
      case css::computed::Appearance::SwitchTrack:                  break;
    }

    return nullptr;
  }

  void RenderTheme::UpdateControlPartForRenderer(ControlPart &part, const RenderElement &renderer) noexcept
  {
    if (auto *meterPart = DynamicDowncast<MeterPart>(part))
    {
      UpdateMeterPartForRenderer(*meterPart, Downcast<RenderMeter>(renderer));
      return;
    }

    if (auto *progressBarPart = DynamicDowncast<ProgressBarPart>(part))
    {
      UpdateProgressBarPartForRenderer(*progressBarPart, Downcast<RenderProgress>(renderer));
      return;
    }

    if (auto *sliderTrackPart = DynamicDowncast<SliderTrackPart>(part))
    {
      UpdateSliderTrackPartForRenderer(*sliderTrackPart, renderer);
      return;
    }
  }

  EnumSet<ControlStyle::State>
    RenderTheme::ExtractControlStyleStatesForRendererInternal(const RenderElement &renderer) const noexcept
  {
    EnumSet<ControlStyle::State> states;
    if (IsHovered(renderer))
    {
      states.Add(ControlStyle::State::Hovered);
      if (IsSpinUpButtonPartHovered(renderer))
      {
        states.Add(ControlStyle::State::SpinUp);
      }
    }
    if (IsPressed(renderer))
    {
      states.Add(ControlStyle::State::Pressed);
      if (IsSpinUpButtonPartPressed(renderer))
      {
        states.Add(ControlStyle::State::SpinUp);
      }
    }
    if (IsFocused(renderer) && renderer.Style().OutlineStyle() == css::computed::OutlineStyle::Auto)
    {
      states.Add(ControlStyle::State::Focused);
    }
    if (IsEnabled(renderer))
    {
      states.Add(ControlStyle::State::Enabled);
    }
    if (IsChecked(renderer))
    {
      states.Add(ControlStyle::State::Checked);
    }
    if (IsDefault(renderer))
    {
      states.Add(ControlStyle::State::Default);
    }
    if (IsWindowActive(renderer))
    {
      states.Add(ControlStyle::State::WindowActive);
    }
    if (IsIndeterminate(renderer))
    {
      states.Add(ControlStyle::State::Indeterminate);
    }
    if (IsPresenting(renderer))
    {
      states.Add(ControlStyle::State::Presenting);
    }
    if (UseFormSemanticContext())
    {
      states.Add(ControlStyle::State::FormSemanticContext);
    }
    if (renderer.UseDarkAppearance())
    {
      states.Add(ControlStyle::State::DarkAppearance);
    }
    if (renderer.GetWritingMode().IsInlineFlipped())
    {
      states.Add(ControlStyle::State::InlineFlippedWritingMode);
    }
    if (SupportsLargeFormControls())
    {
      states.Add(ControlStyle::State::LargeControls);
    }
    if (IsReadOnlyControl(renderer))
    {
      states.Add(ControlStyle::State::ReadOnly);
    }
    if (HasListButton(renderer))
    {
      states.Add(ControlStyle::State::ListButton);
      if (HasListButtonPressed(renderer))
      {
        states.Add(ControlStyle::State::ListButtonPressed);
      }
    }
    if (!renderer.GetWritingMode().IsHorizontal())
    {
      states.Add(ControlStyle::State::VerticalWritingMode);
    }
    return states;
  }

  namespace
  {
    KRYS_NODISCARD const RenderElement *
      EffectiveRendererForAppearance(const RenderObject &renderObject) noexcept
    {
      auto *renderer = DynamicDowncast<RenderElement>(renderObject);
      if (!renderer)
      {
        krys_debug_assert(false);
        return {};
      }

      auto type = renderer->Style().UsedAppearance();
      if (type == css::computed::Appearance::SearchFieldCancelButton)
      {
        auto *element = renderer->GetElement();
        Node *input = dom::TreeTraversal::ShadowHost(*element);
        if (!input)
        {
          input = element;
        }

        return DynamicDowncast<RenderBox>(input->Renderer());
      }
      return renderer;
    }
  }

  EnumSet<ControlStyle::State>
    RenderTheme::ExtractControlStyleStatesForRenderer(const RenderObject &renderObject) const noexcept
  {
    if (const auto *renderer = EffectiveRendererForAppearance(renderObject))
    {
      return ExtractControlStyleStatesForRendererInternal(*renderer);
    }
    return {};
  }

  ControlStyle RenderTheme::ExtractControlStyleForRenderer(const RenderElement &renderObject) const noexcept
  {
    const auto *renderer = EffectiveRendererForAppearance(renderObject);
    if (!renderer)
    {
      return {};
    }

    const auto &style = renderer->Style();
    return {
      ExtractControlStyleStatesForRendererInternal(*renderer),
      style.ComputedFontSize(),
      style.UsedZoom(),
      style.UsedAccentColor(renderObject.StyleColorOptions()),
      style.ColorResolvingCurrentColor(css::PropertyId::Color),
      style::Evaluate<FloatBoxExtent>(style.BorderWidth(), style::ZoomNeeded {}),
    };
  }

  bool RenderTheme::Paint(const RenderBox &box, ControlPart &part, const PaintInfo &paintInfo,
                          const LayoutRect &rect) noexcept
  {
    // If painting is disabled, but we aren't updating control tints, then just bail.
    // If we are updating control tints, just schedule a repaint if the theme supports tinting
    // for that control.
    if (paintInfo.Context().InvalidatingControlTints())
    {
      if (ControlSupportsTints(box))
      {
        box.Repaint();
      }
      return false;
    }

    if (paintInfo.Context().PaintingDisabled())
    {
      return false;
    }

    UpdateControlPartForRenderer(part, box);

    float deviceScaleFactor = box.GetDocument().DeviceScaleFactor();
    auto zoomedRect = SnapRectToDevicePixels(rect, deviceScaleFactor);
    auto borderShape = BorderShape::ShapeForBorderRect(box.Style(), LayoutRect(zoomedRect));
    auto controlStyle = ExtractControlStyleForRenderer(box);
    auto &context = paintInfo.Context();

    context.DrawControlPart(part, borderShape.DeprecatedPixelSnappedRoundedRect(deviceScaleFactor),
                            deviceScaleFactor, controlStyle);
    return false;
  }

  bool RenderTheme::Paint(const RenderBox &box, const PaintInfo &paintInfo, const LayoutRect &rect) noexcept
  {
    // If painting is disabled, but we aren't updating control tints, then just bail.
    // If we are updating control tints, just schedule a repaint if the theme supports tinting
    // for that control.
    if (paintInfo.Context().InvalidatingControlTints())
    {
      if (ControlSupportsTints(box))
      {
        box.Repaint();
      }
      return false;
    }
    if (paintInfo.Context().PaintingDisabled())
    {
      return false;
    }

    auto appearance = box.Style().UsedAppearance();

    if (!CanPaint(paintInfo, box.GetDocument().GetSettings(), appearance)) KRYS_UNLIKELY
    {
      return false;
    }

    float deviceScaleFactor = box.GetDocument().DeviceScaleFactor();
    RectF devicePixelSnappedRect = SnapRectToDevicePixels(rect, deviceScaleFactor);

    // FIXME: The media controls' parts, with media elements' default controls.
    switch (appearance)
    {
      case css::computed::Appearance::Checkbox: return PaintCheckbox(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::Radio:    return PaintRadio(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::ColorWell:
        return PaintColorWell(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::ColorWellSwatch:
        return PaintColorWellSwatch(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::PushButton:
      case css::computed::Appearance::SquareButton:
      case css::computed::Appearance::DefaultButton:
      case css::computed::Appearance::Button:        return PaintButton(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::Menulist:      return PaintMenuList(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::MenulistButton:
        return PaintMenuListButton(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::Meter: return PaintMeter(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::ProgressBar:
        return PaintProgressBar(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::SliderHorizontal:
      case css::computed::Appearance::SliderVertical:
        return PaintSliderTrack(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::SliderThumbHorizontal:
      case css::computed::Appearance::SliderThumbVertical:
        return PaintSliderThumb(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::TextField:
        return PaintTextField(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::TextArea: return PaintTextArea(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::Listbox:  return true;
      case css::computed::Appearance::InnerSpinButton:
        return PaintInnerSpinButton(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::SearchField:
        return PaintSearchField(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::SearchFieldCancelButton:
        return PaintSearchFieldCancelButton(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::SearchFieldDecoration:
        return PaintSearchFieldDecorationPart(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::SearchFieldResultsDecoration:
        return PaintSearchFieldResultsDecorationPart(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::SearchFieldResultsButton:
        return PaintSearchFieldResultsButton(box, paintInfo, devicePixelSnappedRect);
      case css::computed::Appearance::ListButton:
        return PaintListButton(box, paintInfo, devicePixelSnappedRect);
      default: break;
    }

    return true; // We don't support the appearance, so let the normal background/border paint.
  }

  bool RenderTheme::PaintBorderOnly(const RenderBox &box, const PaintInfo &paintInfo) noexcept
  {
    if (paintInfo.Context().PaintingDisabled())
    {
      return false;
    }

    // Call the appropriate paint method based off the appearance value.
    switch (box.Style().UsedAppearance())
    {
      case css::computed::Appearance::TextField:
      case css::computed::Appearance::Listbox:
      case css::computed::Appearance::TextArea:
      case css::computed::Appearance::MenulistButton:
      case css::computed::Appearance::SearchField:    return true;
      default:                                        break;
    }

    return false;
  }

  void RenderTheme::PaintDecorations(const RenderBox &box, const PaintInfo &paintInfo,
                                     const LayoutRect &rect) noexcept
  {
    if (paintInfo.Context().PaintingDisabled())
    {
      return;
    }

    RectF devicePixelSnappedRect = SnapRectToDevicePixels(rect, box.GetDocument().DeviceScaleFactor());

    // Call the appropriate paint method based off the appearance value.
    switch (box.Style().UsedAppearance())
    {
      case css::computed::Appearance::MenulistButton:
        PaintMenuListButtonDecorations(box, paintInfo, devicePixelSnappedRect);
        break;
      case css::computed::Appearance::TextField:
        PaintTextFieldDecorations(box, paintInfo, devicePixelSnappedRect);
        break;
      case css::computed::Appearance::TextArea:
        PaintTextAreaDecorations(box, paintInfo, devicePixelSnappedRect);
        break;
      case css::computed::Appearance::ColorWell:
        PaintColorWellDecorations(box, paintInfo, devicePixelSnappedRect);
        break;
      case css::computed::Appearance::Menulist:
        PaintMenuListDecorations(box, paintInfo, devicePixelSnappedRect);
        break;
      case css::computed::Appearance::SliderThumbHorizontal:
      case css::computed::Appearance::SearchField:
        PaintSearchFieldDecorations(box, paintInfo, devicePixelSnappedRect);
        break;
      default: break;
    }
  }

  Colour RenderTheme::ActiveSelectionBackgroundColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.ActiveSelectionBackgroundColor.IsValid())
    {
      cache.ActiveSelectionBackgroundColor =
        TransformSelectionBackgroundColor(PlatformActiveSelectionBackgroundColor(options), options);
    }
    return cache.ActiveSelectionBackgroundColor;
  }

  Colour RenderTheme::InactiveSelectionBackgroundColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.InactiveSelectionBackgroundColor.IsValid())
    {
      cache.InactiveSelectionBackgroundColor =
        TransformSelectionBackgroundColor(PlatformInactiveSelectionBackgroundColor(options), options);
    }
    return cache.InactiveSelectionBackgroundColor;
  }

  namespace
  {
    /// @brief WebKit's whitening of selection backgrounds: an opaque colour becomes the most transparent
    /// one (60% to 80%) that looks the same over white; other colours are left alone.
    KRYS_NODISCARD Colour BlendWithWhite(const Colour &color) noexcept
    {
      constexpr int32 startAlpha = 153; // 60%
      constexpr int32 endAlpha = 204;   // 80%;
      constexpr int32 alphaIncrement = 17;

      auto BlendComponent = [](int32 c, int32 a) -> int32
      {
        float alpha = a / 255.0f;
        int32 whiteBlend = 255 - a;
        c -= whiteBlend;
        return static_cast<int32>(c / alpha);
      };

      // If the color contains alpha already, we leave it alone.
      if (!color.IsOpaque())
      {
        return color;
      }

      auto [existingR, existingG, existingB, existingAlpha] =
        color.ToColourTypeLossy<SRGBA<uint8>>().Resolved();

      SRGBA<uint8> result;
      for (int32 alpha = startAlpha; alpha <= endAlpha; alpha += alphaIncrement)
      {
        // We have a solid color.  Convert to an equivalent color that looks the same when blended with white
        // at the current alpha.  Try using less transparency if the numbers end up being negative.
        int32 r = BlendComponent(existingR, alpha);
        int32 g = BlendComponent(existingG, alpha);
        int32 b = BlendComponent(existingB, alpha);

        result = CreateFromComponentsClamping<SRGBA<uint8>>(r, g, b, alpha);

        if (r >= 0 && g >= 0 && b >= 0)
        {
          break;
        }
      }

      // FIXME: Why is preserving the semantic bit desired and/or correct here?
      if (color.IsSemantic())
      {
        return {result, ColourFlag::Semantic};
      }

      return result;
    }
  }

  Colour RenderTheme::TransformSelectionBackgroundColor(const Colour &color,
                                                        style::ColorOptions) const noexcept
  {
    return BlendWithWhite(color);
  }

  Colour RenderTheme::ActiveSelectionForegroundColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.ActiveSelectionForegroundColor.IsValid() && SupportsSelectionForegroundColors(options))
    {
      cache.ActiveSelectionForegroundColor = PlatformActiveSelectionForegroundColor(options);
    }
    return cache.ActiveSelectionForegroundColor;
  }

  Colour RenderTheme::InactiveSelectionForegroundColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.InactiveSelectionForegroundColor.IsValid() && SupportsSelectionForegroundColors(options))
    {
      cache.InactiveSelectionForegroundColor = PlatformInactiveSelectionForegroundColor(options);
    }
    return cache.InactiveSelectionForegroundColor;
  }

  Colour RenderTheme::ActiveListBoxSelectionBackgroundColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.ActiveListBoxSelectionBackgroundColor.IsValid())
    {
      cache.ActiveListBoxSelectionBackgroundColor = PlatformActiveListBoxSelectionBackgroundColor(options);
    }
    return cache.ActiveListBoxSelectionBackgroundColor;
  }

  Colour RenderTheme::InactiveListBoxSelectionBackgroundColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.InactiveListBoxSelectionBackgroundColor.IsValid())
    {
      cache.InactiveListBoxSelectionBackgroundColor =
        PlatformInactiveListBoxSelectionBackgroundColor(options);
    }
    return cache.InactiveListBoxSelectionBackgroundColor;
  }

  Colour RenderTheme::ActiveListBoxSelectionForegroundColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.ActiveListBoxSelectionForegroundColor.IsValid()
        && SupportsListBoxSelectionForegroundColors(options))
    {
      cache.ActiveListBoxSelectionForegroundColor = PlatformActiveListBoxSelectionForegroundColor(options);
    }
    return cache.ActiveListBoxSelectionForegroundColor;
  }

  Colour RenderTheme::InactiveListBoxSelectionForegroundColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.InactiveListBoxSelectionForegroundColor.IsValid()
        && SupportsListBoxSelectionForegroundColors(options))
    {
      cache.InactiveListBoxSelectionForegroundColor =
        PlatformInactiveListBoxSelectionForegroundColor(options);
    }
    return cache.InactiveListBoxSelectionForegroundColor;
  }

  Colour RenderTheme::PlatformActiveSelectionBackgroundColor(style::ColorOptions) const noexcept
  {
    // Use a blue color by default if the platform theme doesn't define anything.
    return Colour::blue;
  }

  Colour RenderTheme::PlatformActiveSelectionForegroundColor(style::ColorOptions) const noexcept
  {
    // Use a white color by default if the platform theme doesn't define anything.
    return Colour::white;
  }

  Colour RenderTheme::PlatformInactiveSelectionBackgroundColor(style::ColorOptions) const noexcept
  {
    // Use a grey color by default if the platform theme doesn't define anything.
    // This color matches Firefox's inactive color.
    return SRGBA<uint8> {176, 176, 176};
  }

  Colour RenderTheme::PlatformInactiveSelectionForegroundColor(style::ColorOptions) const noexcept
  {
    // Use a black color by default.
    return Colour::black;
  }

  Colour
    RenderTheme::PlatformActiveListBoxSelectionBackgroundColor(style::ColorOptions options) const noexcept
  {
    return PlatformActiveSelectionBackgroundColor(options);
  }

  Colour
    RenderTheme::PlatformActiveListBoxSelectionForegroundColor(style::ColorOptions options) const noexcept
  {
    return PlatformActiveSelectionForegroundColor(options);
  }

  Colour
    RenderTheme::PlatformInactiveListBoxSelectionBackgroundColor(style::ColorOptions options) const noexcept
  {
    return PlatformInactiveSelectionBackgroundColor(options);
  }

  Colour
    RenderTheme::PlatformInactiveListBoxSelectionForegroundColor(style::ColorOptions options) const noexcept
  {
    return PlatformInactiveSelectionForegroundColor(options);
  }

  int32 RenderTheme::BaselinePosition(const RenderBox &box) const noexcept
  {
    return box.IsHorizontalWritingMode() ? box.Height().ToInt() : LayoutUnit(box.Width() / 2.0f).ToInt();
  }

  bool RenderTheme::IsControlContainer(css::computed::Appearance appearance) noexcept
  {
    // There are more leaves than this, but we'll patch this function as we add support for
    // more controls.
    return appearance != css::computed::Appearance::Checkbox
           && appearance != css::computed::Appearance::Radio;
  }

  bool RenderTheme::IsControlStyled(const RenderStyle &style) const noexcept
  {
    switch (style.UsedAppearance())
    {
      case css::computed::Appearance::PushButton:
      case css::computed::Appearance::SquareButton:
      case css::computed::Appearance::ColorWell:
      case css::computed::Appearance::DefaultButton:
      case css::computed::Appearance::Button:
      case css::computed::Appearance::Listbox:
      case css::computed::Appearance::Menulist:
      case css::computed::Appearance::ProgressBar:
      case css::computed::Appearance::Meter:
      // FIXME: SearchFieldPart should be included here when making search fields style-able.
      case css::computed::Appearance::TextField:
      case css::computed::Appearance::TextArea:
        // Test the style to see if the UA border and background match.
        return style.NativeAppearanceDisabled();
      default: return false;
    }
  }

  bool RenderTheme::SupportsFocusRing(const RenderElement &, const RenderStyle &style) const noexcept
  {
    return style.HasUsedAppearance() && style.UsedAppearance() != css::computed::Appearance::TextField
           && style.UsedAppearance() != css::computed::Appearance::TextArea
           && style.UsedAppearance() != css::computed::Appearance::MenulistButton
           && style.UsedAppearance() != css::computed::Appearance::Listbox;
  }

  bool RenderTheme::IsWindowActive(const RenderElement &renderer) noexcept
  {
    return renderer.GetDocument().IsFocusedAndActive();
  }

  bool RenderTheme::IsChecked(const RenderElement &renderer) noexcept
  {
    auto *element = DynamicDowncast<web::HTMLInputElement>(renderer.GetElement());
    return element && element->MatchesCheckedPseudoClass();
  }

  bool RenderTheme::IsIndeterminate(const RenderElement &renderer) noexcept
  {
    // This does not currently support multiple elements and therefore radio buttons are excluded.
    // FIXME: However, what about <progress>?
    auto *input = DynamicDowncast<web::HTMLInputElement>(renderer.GetElement());
    return input && input->IsCheckbox() && css::MatchesIndeterminatePseudoClass(*input);
  }

  bool RenderTheme::IsEnabled(const RenderElement &renderer) noexcept
  {
    auto *element = renderer.GetElement();
    return element && !element->IsDisabledFormControl();
  }

  bool RenderTheme::IsFocused(const RenderElement &renderer) noexcept
  {
    auto *element = renderer.GetElement();
    if (!element)
    {
      return false;
    }

    // FIXME: This should be part of RenderTheme::extractControlStyleForRenderer().
    web::Element *delegate = element;
    if (auto *sliderThumb = DynamicDowncast<html::SliderThumbElement>(element))
    {
      delegate = sliderThumb->HostInput();
    }

    auto &document = delegate->NodeDocument();
    return delegate == document.FocusedElement() && document.Selection().IsFocusedAndActive();
  }

  bool RenderTheme::IsPressed(const RenderElement &renderer) noexcept
  {
    auto *element = renderer.GetElement();
    return element && element->Active();
  }

  bool RenderTheme::IsSpinUpButtonPartPressed(const RenderElement &renderer) noexcept
  {
    if (auto *spinButton = DynamicDowncast<html::SpinButtonElement>(renderer.GetElement()))
    {
      return spinButton->Active() && spinButton->GetUpDownState() == html::SpinButtonElement::UpDownState::Up;
    }
    return false;
  }

  bool RenderTheme::IsReadOnlyControl(const RenderElement &renderer) noexcept
  {
    if (auto *element = renderer.GetElement())
    {
      return Is<HTMLFormControlElement>(*element) && !css::MatchesReadWritePseudoClass(*element);
    }
    return false;
  }

  bool RenderTheme::IsHovered(const RenderElement &renderer) noexcept
  {
    if (auto *spinButton = DynamicDowncast<html::SpinButtonElement>(renderer.GetElement()))
    {
      return spinButton->Hovered()
             && spinButton->GetUpDownState() != html::SpinButtonElement::UpDownState::Indeterminate;
    }
    if (auto *element = renderer.GetElement())
    {
      return element->Hovered();
    }
    return false;
  }

  bool RenderTheme::IsSpinUpButtonPartHovered(const RenderElement &renderer) noexcept
  {
    if (auto *spinButton = DynamicDowncast<html::SpinButtonElement>(renderer.GetElement()))
    {
      return spinButton->GetUpDownState() == html::SpinButtonElement::UpDownState::Up;
    }
    return false;
  }

  bool RenderTheme::IsPresenting(const RenderElement &) noexcept
  {
    // FIXME: Inputs presenting a picker (isPresentingAttachedView), with the pickers (G14d4).
    return false;
  }

  bool RenderTheme::IsDefault(const RenderElement &renderer) const noexcept
  {
    // A button should only have the default appearance if the page is active
    if (!IsWindowActive(renderer))
    {
      return false;
    }

    return renderer.Style().UsedAppearance() == css::computed::Appearance::DefaultButton;
  }

  bool RenderTheme::HasListButton(const RenderElement &renderer) noexcept
  {
    auto *input = DynamicDowncast<web::HTMLInputElement>(renderer.GeneratingElement());
    return input && input->List();
  }

  bool RenderTheme::HasListButtonPressed(const RenderElement &renderer) noexcept
  {
    auto *input = DynamicDowncast<web::HTMLInputElement>(renderer.GeneratingElement());
    if (!input)
    {
      return false;
    }
    auto *button = input->DataListButtonElement();
    return button && button->Active();
  }

  Maybe<FontCascadeDescription> RenderTheme::ControlFont(css::computed::Appearance, const FontCascade &,
                                                         float) const noexcept
  {
    return null;
  }

  css::computed::PaddingBox RenderTheme::ControlPadding(css::computed::Appearance appearance,
                                                        const css::computed::PaddingBox &padding,
                                                        float) const noexcept
  {
    switch (appearance)
    {
      case css::computed::Appearance::Menulist:
      case css::computed::Appearance::MenulistButton:
      case css::computed::Appearance::Checkbox:
      case css::computed::Appearance::Radio:
        return css::computed::PaddingBox {css::computed::PaddingEdge::Fixed {0}};
      default: return padding;
    }
  }

  css::computed::PreferredSizePair
    RenderTheme::ControlSize(css::computed::Appearance, const FontCascade &,
                             const css::computed::PreferredSizePair &zoomedSize, float) const noexcept
  {
    return zoomedSize;
  }

  css::computed::MinimumSizePair RenderTheme::MinimumControlSize(css::computed::Appearance,
                                                                 const FontCascade &,
                                                                 const css::computed::MinimumSizePair &,
                                                                 float) const noexcept
  {
    return {css::computed::MinimumSize::Fixed {0}, css::computed::MinimumSize::Fixed {0}};
  }

  css::computed::MinimumSizePair
    RenderTheme::MinimumControlSize(css::computed::Appearance appearance, const FontCascade &fontCascade,
                                    const css::computed::MinimumSizePair &minSize,
                                    const css::computed::PreferredSizePair &preferredSize,
                                    float zoom) const noexcept
  {
    auto minimumControlSize = MinimumControlSize(appearance, fontCascade, minSize, zoom);

    auto resultWidth = minimumControlSize.Width();
    auto resultHeight = minimumControlSize.Height();

    // Other appearances are composed controls with shadow subtree.
    if (appearance == css::computed::Appearance::Radio || appearance == css::computed::Appearance::Checkbox)
    {
      if (minSize.Width().IsIntrinsicOrAuto())
      {
        resultWidth = preferredSize.Width().AsMinimumSize();
      }
      if (minSize.Height().IsIntrinsicOrAuto())
      {
        resultHeight = preferredSize.Height().AsMinimumSize();
      }
    }

    return {krys::move(resultWidth), krys::move(resultHeight)};
  }

  css::computed::LineWidthBox RenderTheme::ControlBorder(css::computed::Appearance appearance,
                                                         const FontCascade &,
                                                         const css::computed::LineWidthBox &zoomedBox, float,
                                                         const web::Element *) const noexcept
  {
    switch (appearance)
    {
      case css::computed::Appearance::PushButton:
      case css::computed::Appearance::Menulist:
      case css::computed::Appearance::SearchField:
      case css::computed::Appearance::Checkbox:
      case css::computed::Appearance::Radio:
        return css::computed::LineWidthBox {css::computed::LineWidth {0_css_px}};
      default: return zoomedBox;
    }
  }

  float RenderTheme::UsedZoomForComputedStyle(const RenderStyle &renderStyle) noexcept
  {
    return renderStyle.EvaluationTimeZoomEnabled() ? 1.0f : renderStyle.UsedZoom();
  }

  namespace
  {
    // Raises a minimum size to the theme's, as the original code did; the comparisons between fixed and
    // percentage sizes make little sense but match the existing behaviour.
    // FIXME: The min-width/min-height value should use `calc-size()` when supported to make non-specified
    // overrides work.
    KRYS_NODISCARD bool ShouldOverrideMinimumSize(const css::computed::MinimumSize &override,
                                                  const css::computed::MinimumSize &original,
                                                  style::ZoomFactor usedZoomForLength) noexcept
    {
      if (auto fixedOverride = override.TryFixed())
      {
        if (auto fixedOriginal = original.TryFixed())
        {
          return fixedOverride->ResolveZoom(usedZoomForLength)
                 > fixedOriginal->ResolveZoom(usedZoomForLength);
        }
        if (auto percentageOriginal = original.TryPercentage())
        {
          return fixedOverride->ResolveZoom(usedZoomForLength) > percentageOriginal->Value;
        }
        return fixedOverride->IsPositive();
      }
      if (auto percentageOverride = override.TryPercentage())
      {
        if (auto fixedOriginal = original.TryFixed())
        {
          return percentageOverride->Value > fixedOriginal->ResolveZoom(usedZoomForLength);
        }
        if (auto percentageOriginal = original.TryPercentage())
        {
          return percentageOverride->Value > percentageOriginal->Value;
        }
        return percentageOverride->IsPositive();
      }
      return false;
    }
  }

  // FIXME: iOS does not use this so arguably this should be better abstracted. Or maybe we should
  // investigate if we can bring the various ports closer together.
  void RenderTheme::AdjustButtonOrCheckboxOrColorWellOrInnerSpinButtonOrRadioStyle(
    RenderStyle &style, const web::Element *element) const noexcept
  {
    auto appearance = style.UsedAppearance();
    const auto &fontCascade = style.GetFontCascade();

    auto borderBox = ControlBorder(appearance, fontCascade, style.BorderWidth(), style.UsedZoom(), element);

    auto supportsVerticalWritingMode = [](css::computed::Appearance appearance)
    {
      return appearance == css::computed::Appearance::Button
             || appearance == css::computed::Appearance::ColorWell
             || appearance == css::computed::Appearance::DefaultButton
             || appearance == css::computed::Appearance::SquareButton
             || appearance == css::computed::Appearance::PushButton;
    };
    // Transpose for vertical writing mode:
    if (!style.GetWritingMode().IsHorizontal() && supportsVerticalWritingMode(appearance))
    {
      borderBox = css::computed::LineWidthBox {borderBox.Left(), borderBox.Top(), borderBox.Right(),
                                               borderBox.Bottom()};
    }

    if (style::Evaluate<float>(borderBox.Top(), style::ZoomNeeded {})
        != style::Evaluate<int32>(style.BorderTopWidth(), style::ZoomNeeded {}))
    {
      if (!borderBox.Top().IsZero())
      {
        style.SetBorderTopWidth(borderBox.Top());
      }
      else
      {
        style.ResetBorderTop();
      }
    }
    if (style::Evaluate<float>(borderBox.Right(), style::ZoomNeeded {})
        != style::Evaluate<int32>(style.BorderRightWidth(), style::ZoomNeeded {}))
    {
      if (!borderBox.Right().IsZero())
      {
        style.SetBorderRightWidth(borderBox.Right());
      }
      else
      {
        style.ResetBorderRight();
      }
    }
    if (style::Evaluate<float>(borderBox.Bottom(), style::ZoomNeeded {})
        != style::Evaluate<int32>(style.BorderBottomWidth(), style::ZoomNeeded {}))
    {
      style.SetBorderBottomWidth(borderBox.Bottom());
      if (!borderBox.Bottom().IsZero())
      {
        style.SetBorderBottomWidth(borderBox.Bottom());
      }
      else
      {
        style.ResetBorderBottom();
      }
    }
    if (style::Evaluate<float>(borderBox.Left(), style::ZoomNeeded {})
        != style::Evaluate<int32>(style.BorderLeftWidth(), style::ZoomNeeded {}))
    {
      style.SetBorderLeftWidth(borderBox.Left());
      if (!borderBox.Left().IsZero())
      {
        style.SetBorderLeftWidth(borderBox.Left());
      }
      else
      {
        style.ResetBorderLeft();
      }
    }

    // Padding
    auto paddingBox = ControlPadding(appearance, style.GetPaddingBox(), style.UsedZoom());
    if (paddingBox != style.GetPaddingBox())
    {
      style.SetPaddingBox(krys::move(paddingBox));
    }

    // Whitespace
    if (ControlRequiresPreWhiteSpace(appearance))
    {
      style.SetWhiteSpaceCollapse(css::computed::WhiteSpaceCollapse::Preserve);
      style.SetTextWrapMode(css::computed::TextWrapMode::NoWrap);
    }

    // Width / Height
    // The width and height here are affected by the zoom.
    // FIXME: Check is flawed, since it doesn't take min-width/max-width into account.
    auto zoomForDeterminingControlSize = UsedZoomForComputedStyle(style);
    auto controlSize =
      ControlSize(appearance, fontCascade, {style.Width(), style.Height()}, zoomForDeterminingControlSize);
    if (controlSize.Width() != style.Width())
    {
      style.SetWidth(css::computed::PreferredSize {controlSize.Width()});
    }
    if (controlSize.Height() != style.Height())
    {
      style.SetHeight(css::computed::PreferredSize {controlSize.Height()});
    }

    // Min-Width / Min-Height
    auto minimumControlSize =
      MinimumControlSize(appearance, fontCascade, {style.MinWidth(), style.MinHeight()},
                         {style.Width(), style.Height()}, zoomForDeterminingControlSize);

    auto usedZoomForLength = style.UsedZoomForLength();
    if (ShouldOverrideMinimumSize(minimumControlSize.Width(), style.MinWidth(), usedZoomForLength))
    {
      style.SetMinWidth(css::computed::MinimumSize(minimumControlSize.Width()));
    }
    if (ShouldOverrideMinimumSize(minimumControlSize.Height(), style.MinHeight(), usedZoomForLength))
    {
      style.SetMinHeight(css::computed::MinimumSize(minimumControlSize.Height()));
    }

    // Font
    if (auto controlFont = ControlFont(appearance, fontCascade, style.UsedZoom()))
    {
      // If overriding the specified font with the theme font, also override the line height with the standard
      // line height.
      style.SetLineHeight(style::ComputedStyle::InitialLineHeight());
      style.SetFontDescription(krys::move(controlFont.value()));
    }

    // Special style that tells enabled default buttons in active windows to use the ActiveButtonText color.
    // The active window part of the test has to be done at paint time since it's not triggered by a style
    // change.
    style.SetInsideDefaultButton(appearance == css::computed::Appearance::DefaultButton && element
                                 && !element->IsDisabledFormControl());
  }

  void RenderTheme::AdjustCheckboxStyle(RenderStyle &style, const web::Element *element) const noexcept
  {
    AdjustButtonOrCheckboxOrColorWellOrInnerSpinButtonOrRadioStyle(style, element);
  }

  void RenderTheme::AdjustRadioStyle(RenderStyle &style, const web::Element *element) const noexcept
  {
    AdjustButtonOrCheckboxOrColorWellOrInnerSpinButtonOrRadioStyle(style, element);
  }

  void RenderTheme::AdjustColorWellStyle(RenderStyle &style, const web::Element *element) const noexcept
  {
    AdjustButtonOrCheckboxOrColorWellOrInnerSpinButtonOrRadioStyle(style, element);
  }

  void RenderTheme::AdjustButtonStyle(RenderStyle &style, const web::Element *element) const noexcept
  {
    AdjustButtonOrCheckboxOrColorWellOrInnerSpinButtonOrRadioStyle(style, element);
  }

  void RenderTheme::AdjustInnerSpinButtonStyle(RenderStyle &style, const web::Element *element) const noexcept
  {
    AdjustButtonOrCheckboxOrColorWellOrInnerSpinButtonOrRadioStyle(style, element);
  }

  void RenderTheme::AdjustMenuListStyle(RenderStyle &style, const web::Element *) const noexcept
  {
    style.SetOverflowX(css::computed::Overflow::Visible);
    style.SetOverflowY(css::computed::Overflow::Visible);
  }

  void RenderTheme::AdjustMeterStyle(RenderStyle &style, const web::Element *) const noexcept
  {
    style.SetBoxShadow(css::keywords::None {});
  }

  SizeF RenderTheme::MeterSizeForBounds(const RenderMeter &, const RectF &bounds) const noexcept
  {
    return bounds.Size();
  }

  void RenderTheme::PaintPlatformResizer(const RenderLayerModelObject &renderer, GraphicsContext &context,
                                         const LayoutRect &resizerCornerRect) noexcept
  {
    // The platform's resize corner image: two diagonal lines, each a dark line with a light one below it,
    // 8 pixels square, drawn a pixel at a time.
    // FIXME: The platform image (textAreaResizeCorner), and its 2x version, once the theme has images.
    constexpr float cornerResizerSize = 8;
    auto origin = PointF(resizerCornerRect.MaxXMaxYCorner()) - SizeF(cornerResizerSize, cornerResizerSize);
    bool flip = renderer.Style().ShouldPlaceVerticalScrollbarOnLeft();
    if (flip)
    {
      origin =
        PointF(resizerCornerRect.X().ToFloat(), resizerCornerRect.MaxY().ToFloat() - cornerResizerSize);
    }

    auto dark = Colour(SRGBA<uint8> {0, 0, 0, 0x99});
    auto light = Colour(SRGBA<uint8> {255, 255, 255, 0x99});
    auto pixel = [&](int32 x, int32 y, const Colour &color)
    {
      auto column = flip ? static_cast<int32>(cornerResizerSize) - 1 - x : x;
      context.FillRect(RectF(origin.X() + column, origin.Y() + y, 1, 1), color);
    };
    for (int32 y = 0; y < 7; ++y)
    {
      // The long line, from (6, 0) to (0, 6).
      pixel(6 - y, y, dark);
      if (6 - y + 1 < 7)
      {
        pixel(6 - y + 1, y, light);
      }
      // The short line, from (6, 4) to (4, 6).
      if (y >= 4)
      {
        pixel(10 - y, y, dark);
        if (10 - y + 1 < 7)
        {
          pixel(10 - y + 1, y, light);
        }
      }
    }
  }

  void RenderTheme::PaintPlatformResizerFrame(const RenderLayerModelObject &, GraphicsContext &context,
                                              const LayoutRect &resizerAbsRect) noexcept
  {
    // Clipping will exclude the right and bottom edges of this frame.
    GraphicsContextStateSaver stateSaver(context);
    context.Clip(RectF(resizerAbsRect));
    LayoutRect largerCorner = resizerAbsRect;
    largerCorner.SetSize(LayoutSize(largerCorner.Width() + 1_lu, largerCorner.Height() + 1_lu));
    context.SetStrokeColor(Colour(SRGBA<uint8> {217, 217, 217}));
    context.SetStrokeThickness(1.0f);
    context.SetFillColor(Colour::transparentBlack);
    context.DrawRect(RectF(SnappedRectI(largerCorner)));
  }

  bool RenderTheme::ShouldHaveSpinButton(const web::HTMLInputElement &inputElement) const noexcept
  {
    return inputElement.IsSteppable() && !inputElement.IsRangeControl();
  }

  void RenderTheme::SetColorWellSwatchBackground(web::HTMLElement &swatch, Colour color) noexcept
  {
    if (!color.IsOpaque())
    {
      color = BlendSourceOver(Colour::white, color);
    }
    (void)swatch.SetInlineStyleProperty(css::PropertyId::BackgroundColor, SerialisationForHtml(color));
  }

  void RenderTheme::AdjustSliderThumbStyle(RenderStyle &style, const web::Element *element) const noexcept
  {
    AdjustSliderThumbSize(style, element);
  }

  css::computed::PaddingBox RenderTheme::PopupInternalPaddingBox(const RenderStyle &) const noexcept
  {
    return css::computed::PaddingBox {css::computed::PaddingEdge::Fixed {0}};
  }

  void RenderTheme::PurgeCaches() noexcept
  {
    _colorCacheMap.clear();
  }

  void RenderTheme::PlatformColorsDidChange() noexcept
  {
    _colorCacheMap.clear();

    Frame::UpdateStyleForAllFramesAfterGlobalChangeInEnvironment();
  }

  RenderTheme::ColorCache &RenderTheme::GetColorCache(style::ColorOptions options) const noexcept
  {
    return _colorCacheMap[options.ToRaw()];
  }

  namespace
  {
    KRYS_NODISCARD Colour DefaultLinkColor(bool useDarkAppearance) noexcept
    {
      return useDarkAppearance ? SRGBA<uint8> {158, 158, 255} : SRGBA<uint8> {0, 0, 238};
    }

    KRYS_NODISCARD Colour DefaultVisitedLinkColor(bool useDarkAppearance) noexcept
    {
      return useDarkAppearance ? SRGBA<uint8> {208, 173, 240} : SRGBA<uint8> {85, 26, 139};
    }
  }

  Colour RenderTheme::SystemColor(ValueId cssValueId, style::ColorOptions options) const noexcept
  {
    auto useDarkAppearance = options.contains(style::ColorOption::UseDarkAppearance);

    // NOLINTBEGIN(bugprone-branch-clone): one documented case per system colour.
    // NOLINTBEGIN(bugprone-branch-clone): one documented case per system colour.
    // NOLINTBEGIN(bugprone-branch-clone): one documented case per system colour.
    switch (cssValueId)
    {
      // https://drafts.csswg.org/css-color-4/#valdef-system-color-canvas
      // Background of application content or documents.
      case ValueId::Canvas:      return Colour::white;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-canvastext
      // Text in application content or documents.
      case ValueId::Canvastext:  return Colour::black;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-linktext
      // Text in non-active, non-visited links. For light backgrounds, traditionally blue.
      case ValueId::Linktext:    return DefaultLinkColor(useDarkAppearance);

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-visitedtext
      // Text in visited links. For light backgrounds, traditionally purple.
      case ValueId::Visitedtext: return DefaultVisitedLinkColor(useDarkAppearance);

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-activetext
      // Text in active links. For light backgrounds, traditionally red.
      case ValueId::Activetext:
      case ValueId::WebkitActivelink: // Non-standard addition.
        return useDarkAppearance ? SRGBA<uint8> {255, 158, 158} : Colour::red;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-buttonface
      // The face background color for push buttons.
      case ValueId::Buttonface:          return Colour::lightGray;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-buttontext
      // Text on push buttons.
      case ValueId::Buttontext:          return Colour::black;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-buttonborder
      // The base border color for push buttons.
      case ValueId::Buttonborder:        return Colour::white;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-field
      // Background of input fields.
      case ValueId::Field:               return Colour::white;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-fieldtext
      // Text in input fields.
      case ValueId::Fieldtext:           return Colour::black;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-highlight
      // Background of selected text, for example from ::selection.
      case ValueId::Highlight:           return SRGBA<uint8> {181, 213, 255};

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-highlighttext
      // Text of selected text.
      case ValueId::Highlighttext:       return Colour::black;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-selecteditem
      // Background of selected items, for example a selected checkbox.
      case ValueId::Selecteditem:        return Colour::lightGray;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-selecteditemtext
      // Text of selected items.
      case ValueId::Selecteditemtext:    return Colour::black;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-mark
      // Background of text that has been specially marked (such as by the HTML mark element).
      case ValueId::Mark:                return Colour::yellow;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-marktext
      // Text that has been specially marked (such as by the HTML mark element).
      case ValueId::Marktext:            return Colour::black;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-graytext
      // Disabled text. (Often, but not necessarily, gray.)
      case ValueId::Graytext:            return Colour::darkGray;

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-accentcolor
      // Background of accented user interface controls.
      case ValueId::Accentcolor:         return SRGBA<uint8> {0, 122, 255};

      // https://drafts.csswg.org/css-color-4/#valdef-system-color-accentcolortext
      // Text of accented user interface controls.
      case ValueId::Accentcolortext:     return Colour::black;

      // Non-standard addition.
      case ValueId::Activebuttontext:    return Colour::black;

      // Non-standard addition.
      case ValueId::Text:                return Colour::black;

      // Non-standard addition.
      case ValueId::WebkitLink:          return DefaultLinkColor(useDarkAppearance);

      // Deprecated system-colors:
      // https://drafts.csswg.org/css-color-4/#deprecated-system-colors

      // https://drafts.csswg.org/css-color-4/#activeborder
      // DEPRECATED: Active window border.
      case ValueId::Activeborder:        return SystemColor(ValueId::Buttonborder, options);

      // https://drafts.csswg.org/css-color-4/#activecaption
      // DEPRECATED: Active window caption.
      case ValueId::Activecaption:       return SystemColor(ValueId::Canvastext, options);

      // https://drafts.csswg.org/css-color-4/#appworkspace
      // DEPRECATED: Background color of multiple document interface.
      case ValueId::Appworkspace:        return SystemColor(ValueId::Canvas, options);

      // https://drafts.csswg.org/css-color-4/#background
      // DEPRECATED: Desktop background.
      case ValueId::Background:          return SystemColor(ValueId::Canvas, options);

      // https://drafts.csswg.org/css-color-4/#buttonhighlight
      // DEPRECATED: The color of the border facing the light source for 3-D elements that
      // appear 3-D due to one layer of surrounding border.
      case ValueId::Buttonhighlight:     return SystemColor(ValueId::Buttonface, options);

      // https://drafts.csswg.org/css-color-4/#buttonshadow
      // DEPRECATED: The color of the border away from the light source for 3-D elements that
      // appear 3-D due to one layer of surrounding border.
      case ValueId::Buttonshadow:        return SystemColor(ValueId::Buttonface, options);

      // https://drafts.csswg.org/css-color-4/#captiontext
      // DEPRECATED: Text in caption, size box, and scrollbar arrow box.
      case ValueId::Captiontext:         return SystemColor(ValueId::Canvastext, options);

      // https://drafts.csswg.org/css-color-4/#inactiveborder
      // DEPRECATED: Inactive window border.
      case ValueId::Inactiveborder:      return SystemColor(ValueId::Buttonborder, options);

      // https://drafts.csswg.org/css-color-4/#inactivecaption
      // DEPRECATED: Inactive window caption.
      case ValueId::Inactivecaption:     return SystemColor(ValueId::Canvas, options);

      // https://drafts.csswg.org/css-color-4/#inactivecaptiontext
      // DEPRECATED: Color of text in an inactive caption.
      case ValueId::Inactivecaptiontext: return SystemColor(ValueId::Graytext, options);

      // https://drafts.csswg.org/css-color-4/#infobackground
      // DEPRECATED: Background color for tooltip controls.
      case ValueId::Infobackground:      return SystemColor(ValueId::Canvas, options);

      // https://drafts.csswg.org/css-color-4/#infotext
      // DEPRECATED: Text color for tooltip controls.
      case ValueId::Infotext:            return SystemColor(ValueId::Canvastext, options);

      // https://drafts.csswg.org/css-color-4/#menu
      // DEPRECATED: Menu background.
      case ValueId::Menu:                return SystemColor(ValueId::Canvas, options);

      // https://drafts.csswg.org/css-color-4/#menutext
      // DEPRECATED: Text in menus.
      case ValueId::Menutext:            return SystemColor(ValueId::Canvastext, options);

      // https://drafts.csswg.org/css-color-4/#scrollbar
      // DEPRECATED: Scroll bar gray area.
      case ValueId::Scrollbar:           return SystemColor(ValueId::Canvas, options);

      // https://drafts.csswg.org/css-color-4/#threeddarkshadow
      // DEPRECATED: The color of the darker (generally outer) of the two borders away from
      // thelight source for 3-D elements that appear 3-D due to two concentric layers of
      // surrounding border.
      case ValueId::Threeddarkshadow:    return SystemColor(ValueId::Buttonborder, options);

      // https://drafts.csswg.org/css-color-4/#threedface
      // DEPRECATED: The face background color for 3-D elements that appear 3-D due to two
      // concentric layers of surrounding border
      case ValueId::Threedface:          return SystemColor(ValueId::Buttonface, options);

      // https://drafts.csswg.org/css-color-4/#threedhighlight
      // DEPRECATED: The color of the lighter (generally outer) of the two borders facing
      // the light source for 3-D elements that appear 3-D due to two concentric layers of
      // surrounding border.
      case ValueId::Threedhighlight:     return SystemColor(ValueId::Buttonborder, options);

      // https://drafts.csswg.org/css-color-4/#threedlightshadow
      // DEPRECATED: The color of the darker (generally inner) of the two borders facing
      // the light source for 3-D elements that appear 3-D due to two concentric layers of
      // surrounding border
      case ValueId::Threedlightshadow:   return SystemColor(ValueId::Buttonborder, options);

      // https://drafts.csswg.org/css-color-4/#threedshadow
      // DEPRECATED: The color of the lighter (generally inner) of the two borders away
      // from the light source for 3-D elements that appear 3-D due to two concentric layers
      // of surrounding border.
      case ValueId::Threedshadow:        return SystemColor(ValueId::Buttonborder, options);

      // https://drafts.csswg.org/css-color-4/#window
      // DEPRECATED: Window background.
      case ValueId::Window:              return SystemColor(ValueId::Canvas, options);

      // https://drafts.csswg.org/css-color-4/#windowframe
      // DEPRECATED: Window frame.
      case ValueId::Windowframe:         return SystemColor(ValueId::Buttonborder, options);

      // https://drafts.csswg.org/css-color-4/#windowtext
      // DEPRECATED: Text in windows.
      case ValueId::Windowtext:          return SystemColor(ValueId::Canvastext, options);

      default:                           return {};
    }
    // NOLINTEND(bugprone-branch-clone)
    // NOLINTEND(bugprone-branch-clone)
    // NOLINTEND(bugprone-branch-clone)
  }

  Colour RenderTheme::TextSearchHighlightColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.TextSearchHighlightColor.IsValid())
    {
      cache.TextSearchHighlightColor = PlatformTextSearchHighlightColor(options);
    }
    return cache.TextSearchHighlightColor;
  }

  Colour RenderTheme::PlatformTextSearchHighlightColor(style::ColorOptions) const noexcept
  {
    return Colour::yellow;
  }

  Colour RenderTheme::AnnotationHighlightBackgroundColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.AnnotationHighlightBackgroundColor.IsValid())
    {
      cache.AnnotationHighlightBackgroundColor =
        TransformSelectionBackgroundColor(PlatformAnnotationHighlightBackgroundColor(options), options);
    }
    return cache.AnnotationHighlightBackgroundColor;
  }

  Colour RenderTheme::PlatformAnnotationHighlightBackgroundColor(style::ColorOptions) const noexcept
  {
    return Colour::yellow;
  }

  Colour RenderTheme::AnnotationHighlightForegroundColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.AnnotationHighlightForegroundColor.IsValid())
    {
      cache.AnnotationHighlightForegroundColor = css::specified::Resolve(
        css::specified::ContrastColorResolver {AnnotationHighlightBackgroundColor(options)});
    }
    return cache.AnnotationHighlightForegroundColor;
  }

  Colour RenderTheme::DefaultButtonTextColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.DefaultButtonTextColor.IsValid())
    {
      cache.DefaultButtonTextColor = PlatformDefaultButtonTextColor(options);
    }
    return cache.DefaultButtonTextColor;
  }

  Colour RenderTheme::PlatformDefaultButtonTextColor(style::ColorOptions options) const noexcept
  {
    return SystemColor(ValueId::Activebuttontext, options);
  }

  // Value chosen to return dark gray for both white on black and black on white.
  constexpr float DatePlaceholderColorLightnessAdjustmentFactor = 0.66f;

  Colour RenderTheme::DatePlaceholderTextColor(const Colour &textColor,
                                               const Colour &backgroundColor) noexcept
  {
    // FIXME: Consider using LCHA<float> rather than HSLA<float> for better perceptual results and to avoid
    // clamping to sRGB gamut, which is what HSLA does.
    auto hsla = textColor.ToColourTypeLossy<HSLA<float>>().Resolved();
    if (RelativeLuminance(textColor) < RelativeLuminance(backgroundColor))
    {
      hsla.Lightness += DatePlaceholderColorLightnessAdjustmentFactor * (100.0f - hsla.Lightness);
    }
    else
    {
      hsla.Lightness *= DatePlaceholderColorLightnessAdjustmentFactor;
    }

    // FIXME: Consider keeping color in LCHA (if that change is made) or converting back to the initial
    // underlying color type to avoid unnecessarily clamping colors outside of sRGB.
    return ConvertColour<SRGBA<float>>(hsla);
  }

  Colour RenderTheme::SpellingMarkerColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.SpellingMarkerColor.IsValid())
    {
      cache.SpellingMarkerColor = PlatformSpellingMarkerColor(options);
    }
    return cache.SpellingMarkerColor;
  }

  Colour RenderTheme::PlatformSpellingMarkerColor(style::ColorOptions) const noexcept
  {
    return Colour::red;
  }

  Colour RenderTheme::DictationAlternativesMarkerColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.DictationAlternativesMarkerColor.IsValid())
    {
      cache.DictationAlternativesMarkerColor = PlatformDictationAlternativesMarkerColor(options);
    }
    return cache.DictationAlternativesMarkerColor;
  }

  Colour RenderTheme::PlatformDictationAlternativesMarkerColor(style::ColorOptions) const noexcept
  {
    return Colour::green;
  }

  Colour RenderTheme::AutocorrectionReplacementMarkerColor(const RenderText &renderer) const noexcept
  {
    auto options = renderer.StyleColorOptions();
    auto &cache = GetColorCache(options);
    if (!cache.AutocorrectionReplacementMarkerColor.IsValid())
    {
      cache.AutocorrectionReplacementMarkerColor = PlatformAutocorrectionReplacementMarkerColor(options);
    }
    return cache.AutocorrectionReplacementMarkerColor;
  }

  Colour RenderTheme::PlatformAutocorrectionReplacementMarkerColor(style::ColorOptions) const noexcept
  {
    return Colour::green;
  }

  Colour RenderTheme::GrammarMarkerColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.GrammarMarkerColor.IsValid())
    {
      cache.GrammarMarkerColor = PlatformGrammarMarkerColor(options);
    }
    return cache.GrammarMarkerColor;
  }

  Colour RenderTheme::PlatformGrammarMarkerColor(style::ColorOptions) const noexcept
  {
    return Colour::green;
  }

  Colour RenderTheme::DocumentMarkerLineColor(const RenderText &renderer,
                                              DocumentMarkerLineStyleMode mode) const noexcept
  {
    auto options = renderer.StyleColorOptions();

    switch (mode)
    {
      case DocumentMarkerLineStyleMode::Spelling: return SpellingMarkerColor(options);
      case DocumentMarkerLineStyleMode::DictationAlternatives:
      case DocumentMarkerLineStyleMode::TextCheckingDictationPhraseWithAlternatives:
        return DictationAlternativesMarkerColor(options);
      case DocumentMarkerLineStyleMode::AutocorrectionReplacement:
        return AutocorrectionReplacementMarkerColor(renderer);
      case DocumentMarkerLineStyleMode::Grammar: return GrammarMarkerColor(options);
    }

    krys_debug_assert(false);
    return Colour::transparentBlack;
  }

  utf8_string RenderTheme::FileListDefaultLabel(bool multipleFilesAllowed) const noexcept
  {
    if (multipleFilesAllowed)
    {
      return FileButtonNoFilesSelectedLabel();
    }
    return FileButtonNoFileSelectedLabel();
  }

  utf8_string RenderTheme::FileListNameForWidth(const FileList *fileList, const FontCascade &font,
                                                int32 width, bool multipleFilesAllowed) const noexcept
  {
    if (width <= 0)
    {
      return {};
    }

    utf8_string string;
    if (fileList->IsEmpty())
    {
      string = FileListDefaultLabel(multipleFilesAllowed);
    }
    else if (fileList->Length() == 1)
    {
      string = fileList->Item(0)->Name();
    }
    else
    {
      return StringTruncator::RightTruncate(MultipleFileUploadText(fileList->Length()),
                                            static_cast<float>(width), font);
    }

    return StringTruncator::CenterTruncate(string, static_cast<float>(width), font);
  }

  Colour RenderTheme::FocusRingColor(style::ColorOptions options) const noexcept
  {
    auto &cache = GetColorCache(options);
    if (!cache.SystemFocusRingColor.IsValid())
    {
      cache.SystemFocusRingColor = PlatformFocusRingColor(options);
    }
    return cache.SystemFocusRingColor;
  }
}
